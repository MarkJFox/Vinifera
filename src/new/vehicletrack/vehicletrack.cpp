/*******************************************************************************
/*                 O P E N  S O U R C E  --  V I N I F E R A                  **
/*******************************************************************************
 *  @brief  Aftermath: Fading track marks that vehicles leave on the ground.
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 *  Copyright (c) 2020-2026 Vinifera contributors
 ******************************************************************************/
#include "always.h"
#include "vehicletrack.h"

#include "building.h"
#include "cell.h"
#include "dsurface.h"
#include "extension.h"
#include "foot.h"
#include "house.h"
#include "mechlocomotion.h"
#include "mouse.h"
#include "options.h"
#include "scenario.h"
#include "tactical.h"
#include "technotype.h"
#include "technotypeext.h"
#include "tibsun_globals.h"
#include "tibsun_inline.h"
#include "unittype.h"
#include "zbuffer.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iterator>
#include <unordered_map>
#include <vector>


namespace
{

/**
 *  The most pieces kept at a time. The oldest are dropped first.
 */
constexpr unsigned MAX_PIECES = 16384;

/**
 *  A vehicle leaves a new pair of pieces after this distance in leptons.
 */
constexpr int STEP_DISTANCE = 48;

/**
 *  A larger jump within one frame is no driving (e.g. a teleport).
 */
constexpr int MAX_STEP_DISTANCE = 192;

/**
 *  A turn on the spot is divided into pieces of at most this angle (raw facing
 *  units, 65536 are a full circle).
 */
constexpr int TURN_STEP = 4096;

/**
 *  Vehicles that stand still are not updated. If one is still within this
 *  distance later, its marks continue where they ended.
 */
constexpr int MAX_IDLE_DISTANCE = 64;
constexpr int MAX_IDLE_FRAMES = 9000;

/**
 *  A piece on uneven ground is divided into this many parts, so that it bends
 *  where a ramp begins or ends.
 */
constexpr int RAMP_PARTS = 3;

/**
 *  Length in leptons of one tread bar plus the gap after it.
 */
constexpr float TREAD_PERIOD = 36.0f;

/**
 *  How far the marks lie in front of the zero plane in the depth buffer. The
 *  tiles themselves use 1 (their depth bytes run from 23 to 1, also on ramps),
 *  and a mark is drawn if it is at least as near. Flat overlays such as
 *  Tiberium use 2 and so cover the marks. On ramps the marks need some room for
 *  rounding where the ramp meets the higher cell.
 */
constexpr int FLAT_DEPTH_BIAS = 1;
constexpr int RAMP_DEPTH_BIAS = 4;

/**
 *  Size of a cell on the screen and the height of one level in pixels. TSpp has
 *  the addresses of ISO_TILE_PIXEL_W and ISO_TILE_PIXEL_H swapped (0x00748150 is
 *  the height), so do not use those here.
 */
constexpr int TILE_PIXEL_W = 48;
constexpr int TILE_PIXEL_H = 24;
constexpr int LEVEL_PIXELS = TILE_PIXEL_H / 2;


struct PointF
{
    float X;
    float Y;
};


/**
 *  One visible piece. The points are map pixels, so without the scroll position.
 */
struct TrackPiece
{
    PointF Corner[4];       // Start left, start right, end right, end left.
    float StartHeight;      // Height of the ground in pixels.
    float EndHeight;
    float StartDistance;    // Driven distance, for the tread pattern.
    float Length;
    int Birth;
    int Duration;
    Cell Ground;            // Cell below the piece and its shape back then.
    unsigned char GroundHeight;
    unsigned char GroundRamp;
    unsigned char Color[3];
    unsigned char Opacity;  // Percent.
    unsigned char DepthBias;
    bool IsTreads;
};


/**
 *  Cross section of both tracks at one position of a vehicle.
 */
struct TrackSection
{
    Coord Center;
    unsigned short Facing;
    Coord Edge[2][2];       // [track][left/right edge]
};


struct VehicleState
{
    int ID;
    int LastFrame;
    float Distance;
    Coord Center;           // Position and facing in the last update.
    unsigned short Facing;
    bool IsTurning;         // Did it turn on the spot since it stopped?
    TrackSection Last;      // Where the marks end so far.
};


std::vector<TrackPiece> Pieces;     // Ring buffer once it is full.
unsigned FirstPiece = 0;
unsigned PieceCount = 0;

/**
 *  The pointer is only a key and never dereferenced. A new unit at the same
 *  address is recognised by its ID.
 */
std::unordered_map<const FootClass*, VehicleState> Vehicles;
int LastPruneFrame = 0;


/**
 *  Where each foot of a walking unit left its last print.
 */
struct WalkerState
{
    int ID;
    int LastFrame;
    bool IsPrinted[TechnoTypeClassExtension::MAX_TRACK_MARK_LEGS];
    Coord Print[TechnoTypeClassExtension::MAX_TRACK_MARK_LEGS];
};

std::unordered_map<const FootClass*, WalkerState> Walkers;


void Add_Piece(const TrackPiece& piece)
{
    if (Pieces.empty()) {
        Pieces.resize(MAX_PIECES);
    }
    if (PieceCount == MAX_PIECES) {
        FirstPiece = (FirstPiece + 1) % MAX_PIECES;
        --PieceCount;
    }
    Pieces[(FirstPiece + PieceCount) % MAX_PIECES] = piece;
    ++PieceCount;
}


/**
 *  Forgets vehicles that are gone or did not drive for a long time.
 */
void Prune_Vehicles()
{
    if (Frame >= LastPruneFrame && Frame - LastPruneFrame < 300) {
        return;
    }
    LastPruneFrame = Frame;

    const auto is_outdated = [](const auto& entry) {
        return Frame - entry.second.LastFrame > MAX_IDLE_FRAMES || Frame < entry.second.LastFrame;
    };
    std::erase_if(Vehicles, is_outdated);
    std::erase_if(Walkers, is_outdated);
}


float Height_To_Pixel(float height)
{
    return height * LEVEL_PIXELS / static_cast<float>(LEVEL_LEPTON_H);
}


/**
 *  Same projection as Tactical::Coord_To_Pixel, but without rounding, as the
 *  marks are only a few pixels wide.
 */
PointF Project(const Coord& coord)
{
    const float half_w = TILE_PIXEL_W / 2.0f / CELL_LEPTON_W;
    const float half_h = TILE_PIXEL_H / 2.0f / CELL_LEPTON_H;
    return PointF {
        (coord.X - coord.Y) * half_w,
        (coord.X + coord.Y) * half_h - Height_To_Pixel(static_cast<float>(coord.Z))
    };
}


TrackSection Make_Section(const Coord& center, unsigned short facing, const TechnoTypeClassExtension* ext)
{
    /**
     *  Raw facings count clockwise from north, which is -Y on the map.
     */
    const double angle = facing * (6.283185307179586 / 65536.0);
    const double right_x = std::cos(angle);
    const double right_y = std::sin(angle);
    const double half_width = ext->TrackMarkWidth / 2.0;

    TrackSection section;
    section.Center = center;
    section.Facing = facing;

    for (int track = 0; track < 2; ++track) {
        const double middle = track == 0 ? -ext->TrackMarkOffset : ext->TrackMarkOffset;
        for (int edge = 0; edge < 2; ++edge) {
            const double side = middle + (edge == 0 ? -half_width : half_width);
            Coord& point = section.Edge[track][edge];
            point = Coord(section.Center.X + static_cast<int>(std::lround(right_x * side)),
                section.Center.Y + static_cast<int>(std::lround(right_y * side)), 0);
            point.Z = Map.Get_Height_GL(point);
        }
    }
    return section;
}


Coord Middle(const Coord& a, const Coord& b)
{
    return Coord((a.X + b.X) / 2, (a.Y + b.Y) / 2, (a.Z + b.Z) / 2);
}


/**
 *  Can the ground here show marks at all?
 */
bool Is_Markable(const Coord& coord, const TechnoTypeClassExtension* ext)
{
    if (!Map.In_Radar(coord)) {
        return false;
    }

    const CellClass& cell = Map[coord];
    if (cell.Cell_Building() != nullptr) {
        return false;
    }

    switch (cell.Land_Type()) {
        case LAND_CLEAR:
        case LAND_ROUGH:
        case LAND_BEACH:
        case LAND_TIBERIUM:
        case LAND_WEEDS:
            return true;
        case LAND_ROAD:
            return ext->IsTrackMarkOnRoads;
        default:
            return false;
    }
}


/**
 *  Marks must not give away movement the player did not see.
 */
bool Is_Seen_By_Player(const FootClass* foot)
{
    if (foot->House == nullptr || PlayerPtr == nullptr) {
        return false;
    }
    if (foot->House == PlayerPtr || foot->House->Is_Ally(PlayerPtr)) {
        return true;
    }
    if (Map.Is_Shrouded(foot->PositionCoord)) {
        return false;
    }
    return !Scen->Special.IsFogOfWar || !Map.Is_Fogged(foot->PositionCoord);
}


/**
 *  Leaves one mark between two cross sections (left and right edge).
 */
void Lay_Mark(const Coord (&start)[2], const Coord (&end)[2], float distance, float length, bool is_treads, const TechnoTypeClassExtension* ext)
{
    const Coord middle = Middle(Middle(start[0], start[1]), Middle(end[0], end[1]));

    if (!Is_Markable(middle, ext)) {
        return;
    }

    const CellClass& ground = Map[middle];
    const bool is_uneven = ground.Ramp != 0 || start[0].Z != start[1].Z || start[0].Z != end[0].Z || start[0].Z != end[1].Z;
    const int parts = is_uneven ? RAMP_PARTS : 1;

    Coord section[2] = { start[0], start[1] };
    for (int part = 1; part <= parts; ++part) {
        Coord next[2];
        for (int edge = 0; edge < 2; ++edge) {
            next[edge] = Coord(start[edge].X + (end[edge].X - start[edge].X) * part / parts,
                start[edge].Y + (end[edge].Y - start[edge].Y) * part / parts, 0);
            next[edge].Z = Map.Get_Height_GL(next[edge]);
        }

        /**
         *  A track that reaches over a cliff would be drawn down its face.
         */
        const auto heights = std::minmax({ section[0].Z, section[1].Z, next[0].Z, next[1].Z });
        if (heights.second - heights.first <= LEVEL_LEPTON_H / 2) {
            TrackPiece piece;
            piece.Corner[0] = Project(section[0]);
            piece.Corner[1] = Project(section[1]);
            piece.Corner[2] = Project(next[1]);
            piece.Corner[3] = Project(next[0]);
            piece.StartHeight = Height_To_Pixel((section[0].Z + section[1].Z) / 2.0f);
            piece.EndHeight = Height_To_Pixel((next[0].Z + next[1].Z) / 2.0f);
            piece.StartDistance = distance + length * (part - 1) / parts;
            piece.Length = length / parts;
            piece.Birth = Frame;
            piece.Duration = ext->TrackMarkDuration;
            piece.Ground = middle.As_Cell();
            piece.GroundHeight = static_cast<unsigned char>(ground.Height);
            piece.GroundRamp = ground.Ramp;
            piece.Color[0] = static_cast<unsigned char>(ext->TrackMarkColor.Get_Red());
            piece.Color[1] = static_cast<unsigned char>(ext->TrackMarkColor.Get_Green());
            piece.Color[2] = static_cast<unsigned char>(ext->TrackMarkColor.Get_Blue());
            piece.Opacity = static_cast<unsigned char>(ext->TrackMarkOpacity);
            piece.DepthBias = is_uneven ? RAMP_DEPTH_BIAS : FLAT_DEPTH_BIAS;
            piece.IsTreads = is_treads;
            Add_Piece(piece);
        }

        section[0] = next[0];
        section[1] = next[1];
    }
}


/**
 *  A unit leaves no marks where it does not touch the ground, or is hidden. A
 *  cloaked one must not be given away. Between two steps the height of a unit
 *  lags behind on a ramp, so allow some difference.
 */
bool Is_Leaving_Marks(const FootClass* foot)
{
    return !foot->IsInLimbo && !foot->IsOnBridge && !foot->IsFalling && std::abs(foot->HeightAGL) <= LEVEL_LEPTON_H / 2
        && foot->Cloak == UNCLOAKED && Is_Seen_By_Player(foot);
}


/**
 *  One foot of a walking unit: the walk frame in which it comes down, and where
 *  this is in leptons, seen from the unit.
 */
struct FootStep
{
    int WalkFrame;          // -1 if there is no such foot.
    int Side;               // Negative is left.
    int Ahead;
};


/**
 *  Has this unit its own list of legs ("TrackMarkLeg1=" etc.)?
 */
bool Has_Leg_List(const TechnoTypeClassExtension* ext)
{
    return std::any_of(std::begin(ext->TrackMarkLegs), std::end(ext->TrackMarkLegs), [](const auto& leg) { return leg.X >= 0; });
}


/**
 *  Does this unit leave footprints instead of tracks?
 */
bool Is_Walker(const FootClass* foot, const TechnoTypeClassExtension* ext)
{
    return (ext->TrackMarkStepFrames.X >= 0 && ext->TrackMarkStepFrames.Y >= 0)
        || foot->TClass->Locomotor == __uuidof(MechLocomotionClass) || Has_Leg_List(ext);
}


FootStep Get_Foot_Step(const TechnoTypeClassExtension* ext, bool has_leg_list, int walk_frames, int index)
{
    if (has_leg_list) {
        const auto& leg = ext->TrackMarkLegs[index];
        return FootStep { leg.X, leg.Y, leg.Z };
    }

    /**
     *  Two feet, first the left one.
     */
    if (index >= 2) {
        return FootStep { -1, 0, 0 };
    }
    Point2D steps = ext->TrackMarkStepFrames;
    if (steps.X < 0 || steps.Y < 0) {
        steps = Point2D(0, walk_frames / 2);
    }
    return FootStep { index == 0 ? steps.X : steps.Y, index == 0 ? -ext->TrackMarkOffset : ext->TrackMarkOffset, ext->TrackMarkStepAhead };
}


void Lay_Pieces(const TrackSection& from, const TrackSection& to, float distance, float length, const TechnoTypeClassExtension* ext)
{
    for (int track = 0; track < 2; ++track) {
        Lay_Mark(from.Edge[track], to.Edge[track], distance, length, ext->IsTrackMarkTreads, ext);
    }
}


double Distance_Between(const Coord& a, const Coord& b)
{
    const double dx = a.X - b.X;
    const double dy = a.Y - b.Y;
    return std::sqrt(dx * dx + dy * dy);
}


/**
 *  Continues the marks of a vehicle up to this section.
 */
void Continue_Marks(VehicleState& state, const TrackSection& section, double length, const TechnoTypeClassExtension* ext)
{
    if (length > 0 && length <= MAX_STEP_DISTANCE) {
        Lay_Pieces(state.Last, section, state.Distance, static_cast<float>(length), ext);
        state.Distance = std::fmod(state.Distance + static_cast<float>(length), TREAD_PERIOD);
    }
    state.Last = section;
}


/**
 *  Joins the marks after a turn on the spot. Each track drags along an arc
 *  around the middle of the vehicle.
 */
void Lay_Turn(VehicleState& state, unsigned short facing, const TechnoTypeClassExtension* ext)
{
    const unsigned short start = state.Last.Facing;
    const int turn = static_cast<short>(facing - start);
    const int parts = (std::abs(turn) + TURN_STEP - 1) / TURN_STEP;

    /**
     *  A single track in the middle only turns around itself.
     */
    const bool is_arc = ext->TrackMarkOffset * 2 >= ext->TrackMarkWidth;

    for (int part = 1; part <= parts; ++part) {
        const int angle = turn * part / parts;
        const double length = is_arc ? std::abs(turn) / static_cast<double>(parts) * (6.283185307179586 / 65536.0) * ext->TrackMarkOffset : 0.0;
        Continue_Marks(state, Make_Section(state.Last.Center, static_cast<unsigned short>(start + angle), ext), length, ext);
    }
}


/**
 *  Direct access to the pixels and their depth. Fetched once per frame, as the
 *  marks consist of thousands of very short pixel rows.
 */
struct CanvasType
{
    Rect Clip;

    char* Pixels;
    int PixelStride;

    unsigned FirstDepth;    // Address of the depth of the first row, as a number.
    unsigned DepthEnd;
    unsigned DepthSize;
    int DepthStride;
    int DepthTop;
    int Scroll;

    unsigned RedMask;
    unsigned GreenMask;
    unsigned BlueMask;
};


/**
 *  Factors (0-256) that tint a pixel. The marks multiply the ground instead of
 *  painting over it, so they keep its lighting, and the shroud stays black.
 */
struct TintType
{
    unsigned Factor[3];

    TintType(const unsigned char (&color)[3], float strength)
    {
        for (int i = 0; i < 3; ++i) {
            Factor[i] = static_cast<unsigned>(256.0f - strength * (255 - color[i]) * (256.0f / 255.0f));
        }
    }

    /**
     *  Works on the color channels in place, without unpacking them.
     */
    unsigned short Apply(unsigned pixel, const CanvasType& canvas) const
    {
        return static_cast<unsigned short>(
            ((pixel & canvas.RedMask) * Factor[0] >> 8 & canvas.RedMask)
            | ((pixel & canvas.GreenMask) * Factor[1] >> 8 & canvas.GreenMask)
            | ((pixel & canvas.BlueMask) * Factor[2] >> 8 & canvas.BlueMask));
    }
};


/**
 *  std::ceil is a library call in this build.
 */
int Ceiling(float value)
{
    const int whole = static_cast<int>(value);
    return whole + (value > static_cast<float>(whole) ? 1 : 0);
}


/**
 *  Draws one piece. "origin" is the position of map pixel 0,0 on the surface.
 *
 *  A pixel belongs to the piece if its center does, with half-open borders, so
 *  neighboring pieces neither overlap nor leave a gap.
 */
void Draw_Piece(const TrackPiece& piece, const PointF& origin, const CanvasType& canvas, float strength)
{
    const Rect& clip = canvas.Clip;

    PointF corner[4];
    float min_y = 1e9f;
    float max_y = -1e9f;
    for (int i = 0; i < 4; ++i) {
        corner[i].X = piece.Corner[i].X + origin.X;
        corner[i].Y = piece.Corner[i].Y + origin.Y;
        min_y = std::min(min_y, corner[i].Y);
        max_y = std::max(max_y, corner[i].Y);
    }

    const int first_row = std::max(clip.Y, Ceiling(min_y - 0.5f));
    const int last_row = std::min(clip.Y + clip.Height, Ceiling(max_y - 0.5f));
    if (first_row >= last_row) {
        return;
    }

    /**
     *  How far along the piece (0-1) a pixel is: along = X * along_x + Y * along_y + along_0.
     */
    const PointF side = { corner[1].X - corner[0].X, corner[1].Y - corner[0].Y };
    const PointF end = { (corner[2].X + corner[3].X) / 2 - corner[0].X, (corner[2].Y + corner[3].Y) / 2 - corner[0].Y };
    const float area = side.X * end.Y - side.Y * end.X;
    if (std::fabs(area) < 0.01f) {
        return;
    }
    const float along_x = -side.Y / area;
    const float along_y = side.X / area;
    const float along_0 = -(corner[0].X * along_x + corner[0].Y * along_y);

    const TintType bar_tint(piece.Color, strength);
    const TintType gap_tint(piece.Color, piece.IsTreads ? strength * 0.45f : strength);

    /**
     *  The pixel loop only uses integers, as floating point is slow in this
     *  build. "Along" has 16 fractional bits, heights and tread periods have 8.
     */
    const int along_step = static_cast<int>(std::clamp(along_x, -100.0f, 100.0f) * 65536.0f);
    const int start_height = static_cast<int>(piece.StartHeight * 256.0f + 0.5f) + 128;
    const int rise = static_cast<int>((piece.EndHeight - piece.StartHeight) * 256.0f);
    const int first_period = static_cast<int>(piece.StartDistance * (256.0f / TREAD_PERIOD));
    const int periods = static_cast<int>(piece.Length * (256.0f / TREAD_PERIOD));

    for (int row = first_row; row < last_row; ++row) {
        const float y = row + 0.5f;
        float left = 1e9f;
        float right = -1e9f;
        for (int i = 0; i < 4; ++i) {
            const PointF& a = corner[i];
            const PointF& b = corner[(i + 1) & 3];
            if ((a.Y <= y) != (b.Y <= y)) {
                const float x = a.X + (y - a.Y) * (b.X - a.X) / (b.Y - a.Y);
                left = std::min(left, x);
                right = std::max(right, x);
            }
        }

        const int first = std::max(clip.X, Ceiling(left - 0.5f));
        const int last = std::min(clip.X + clip.Width, Ceiling(right - 0.5f));
        if (first >= last) {
            continue;
        }

        const int depth_row = row - canvas.DepthTop;
        const int row_depth = canvas.Scroll - depth_row - piece.DepthBias;
        int along_sum = static_cast<int>(std::clamp((first + 0.5f) * along_x + y * along_y + along_0, -100.0f, 100.0f) * 65536.0f);

        auto pixel = reinterpret_cast<unsigned short*>(canvas.Pixels + row * canvas.PixelStride) + first;
        unsigned depth = canvas.FirstDepth + depth_row * canvas.DepthStride + first * sizeof(unsigned short);

        for (int x = first; x < last; ++x, ++pixel, depth += sizeof(unsigned short), along_sum += along_step) {
            /**
             *  The depth buffer is a ring.
             */
            if (depth >= canvas.DepthEnd) {
                depth -= canvas.DepthSize;
            }

            const int along = along_sum < 0 ? 0 : (along_sum > 65536 ? 65536 : along_sum);
            const int height = (start_height + (rise * along >> 16)) >> 8;

            if (static_cast<unsigned short>(row_depth - height) <= *reinterpret_cast<const unsigned short*>(depth)) {
                const bool is_bar = ((first_period + (periods * along >> 16)) & 255) < 128;
                *pixel = (is_bar ? bar_tint : gap_tint).Apply(*pixel, canvas);
            }
        }
    }
}

} // namespace


bool VehicleTrackClass::IsEnabled = true;


/**
 *  Records the way of a vehicle and leaves marks behind it.
 */
void VehicleTrackClass::Update(const FootClass* foot)
{
    if (!IsEnabled || foot == nullptr || foot->RTTI != RTTI_UNIT) {
        return;
    }

    const TechnoTypeClassExtension* ext = Extension::Fetch(foot->TClass);
    if (!ext->IsTrackMarks || Is_Walker(foot, ext)) {
        return;
    }

    Prune_Vehicles();

    if (!Is_Leaving_Marks(foot)) {
        Vehicles.erase(foot);
        return;
    }

    const int id = foot->Fetch_ID();
    const Coord center = foot->PositionCoord;
    const auto facing = static_cast<unsigned short>(foot->PrimaryFacing.Current().Get_Raw());

    const auto found = Vehicles.find(foot);
    if (found == Vehicles.end() || found->second.ID != id || Frame < found->second.LastFrame
        || (Frame - found->second.LastFrame > 2 && Distance_Between(center, found->second.Center) > MAX_IDLE_DISTANCE)) {
        Vehicles[foot] = VehicleState { id, static_cast<int>(Frame), 0.0f, center, facing, false, Make_Section(center, facing, ext) };
        return;
    }

    VehicleState& state = found->second;
    const Coord last_center = state.Center;
    const unsigned short last_facing = state.Facing;
    state.LastFrame = Frame;
    state.Center = center;
    state.Facing = facing;

    /**
     *  The last frame of a turn is not always seen here, so a sudden change of
     *  the facing counts as a turn as well.
     */
    const bool is_moved = center.X != last_center.X || center.Y != last_center.Y;
    const int turn = std::abs(static_cast<short>(facing - last_facing));
    if (!state.IsTurning && (is_moved ? turn > TURN_STEP : turn != 0)) {
        state.IsTurning = true;

        /**
         *  The marks end up to one step behind the vehicle. Finish them first.
         */
        const double rest = Distance_Between(last_center, state.Last.Center);
        if (rest > 0) {
            Continue_Marks(state, Make_Section(last_center, last_facing, ext), rest, ext);
        }
    }

    if (!is_moved) {
        return;
    }

    /**
     *  Only lay the arc when the vehicle drives on. Otherwise one that keeps
     *  turning to aim would darken the ground more and more.
     */
    if (state.IsTurning) {
        state.IsTurning = false;
        Lay_Turn(state, facing, ext);
    }

    const double length = Distance_Between(center, state.Last.Center);
    if (length >= STEP_DISTANCE) {
        Continue_Marks(state, Make_Section(center, facing, ext), length, ext);
    }
}


/**
 *  Leaves a footprint if a foot comes down in the new walk frame.
 */
void VehicleTrackClass::Update_Walk(const FootClass* foot)
{
    if (!IsEnabled || foot == nullptr || foot->RTTI != RTTI_UNIT) {
        return;
    }

    const TechnoTypeClassExtension* ext = Extension::Fetch(foot->TClass);
    const int walk_frames = static_cast<const UnitTypeClass*>(foot->TClass)->WalkFrames;
    if (!ext->IsTrackMarks || walk_frames <= 0 || !Is_Walker(foot, ext)) {
        return;
    }

    const int walk_frame = foot->TotalFramesWalked % walk_frames;
    const bool has_leg_list = Has_Leg_List(ext);
    WalkerState* state = nullptr;

    for (int index = 0; index < TechnoTypeClassExtension::MAX_TRACK_MARK_LEGS; ++index) {
        const FootStep step = Get_Foot_Step(ext, has_leg_list, walk_frames, index);
        if (step.WalkFrame < 0 || step.WalkFrame % walk_frames != walk_frame) {
            continue;
        }

        if (state == nullptr) {
            if (!Is_Leaving_Marks(foot)) {
                return;
            }
            Prune_Vehicles();

            const int id = foot->Fetch_ID();
            state = &Walkers[foot];
            if (state->ID != id || Frame < state->LastFrame) {
                *state = WalkerState { id };
            }
            state->LastFrame = Frame;
        }

        /**
         *  Shape units may stand a few pixels below their position. One pixel
         *  down the screen is the same distance along both map axes.
         */
        const double angle = static_cast<unsigned short>(foot->PrimaryFacing.Current().Get_Raw()) * (6.283185307179586 / 65536.0);
        const double down = ext->TrackMarkPixelShift * static_cast<double>(CELL_LEPTON_H) / TILE_PIXEL_H;
        const auto point_at = [&](double side, double ahead) {
            Coord point(foot->PositionCoord.X + static_cast<int>(std::lround(std::cos(angle) * side + std::sin(angle) * ahead + down)),
                foot->PositionCoord.Y + static_cast<int>(std::lround(std::sin(angle) * side - std::cos(angle) * ahead + down)), 0);
            point.Z = Map.Get_Height_GL(point);
            return point;
        };

        const double half_width = ext->TrackMarkWidth / 2.0;
        const double half_length = ext->TrackMarkLength / 2.0;
        const Coord heel[2] = { point_at(step.Side - half_width, step.Ahead - half_length), point_at(step.Side + half_width, step.Ahead - half_length) };
        const Coord toe[2] = { point_at(step.Side - half_width, step.Ahead + half_length), point_at(step.Side + half_width, step.Ahead + half_length) };

        /**
         *  A unit that steps on the spot must not darken the ground more and more.
         */
        const Coord print = Middle(Middle(heel[0], heel[1]), Middle(toe[0], toe[1]));
        if (state->IsPrinted[index] && Distance_Between(print, state->Print[index]) < half_length) {
            continue;
        }
        state->IsPrinted[index] = true;
        state->Print[index] = print;
        Lay_Mark(heel, toe, 0.0f, static_cast<float>(ext->TrackMarkLength), false, ext);
    }
}


/**
 *  Draws all marks in view and drops expired ones.
 */
void VehicleTrackClass::Draw_All()
{
    while (PieceCount > 0) {
        const TrackPiece& oldest = Pieces[FirstPiece];
        if (Frame >= oldest.Birth && Frame - oldest.Birth < oldest.Duration) {
            break;
        }
        FirstPiece = (FirstPiece + 1) % MAX_PIECES;
        --PieceCount;
    }

    if (!IsEnabled || PieceCount == 0 || Options.DetailLevel <= 0 || LogicalSurface == nullptr || DepthBuffer == nullptr
        || LogicalSurface->Bytes_Per_Pixel() != 2) {
        return;
    }

    Point2D scroll;
    TacticalMap->Coord_To_Pixel(Coord(0, 0, 0), scroll);
    const PointF origin = { static_cast<float>(scroll.X + TacticalRect.X), static_cast<float>(scroll.Y + TacticalRect.Y) };
    const Rect clip = Intersect(Intersect(TacticalRect, DepthBuffer->Get_Bounds()), LogicalSurface->Get_Rect());
    if (!clip.Is_Valid()) {
        return;
    }

    CanvasType canvas;
    canvas.Clip = clip;
    canvas.PixelStride = LogicalSurface->Stride();
    canvas.FirstDepth = DepthBuffer->Get_Buffer_Offset(Point2D(0, 0));
    canvas.DepthEnd = DepthBuffer->Get_Buffer_End();
    canvas.DepthSize = DepthBuffer->BufferSize;
    canvas.DepthStride = DepthBuffer->Get_Surface()->Stride();
    canvas.DepthTop = DepthBuffer->Get_Bounds().Y;
    canvas.Scroll = DepthBuffer->Get_Scroll();
    canvas.RedMask = DSurface::Build_Hicolor_Pixel(255, 0, 0);
    canvas.GreenMask = DSurface::Build_Hicolor_Pixel(0, 255, 0);
    canvas.BlueMask = DSurface::Build_Hicolor_Pixel(0, 0, 255);

    canvas.Pixels = static_cast<char*>(LogicalSurface->Lock());
    if (canvas.Pixels == nullptr) {
        return;
    }

    /**
     *  No piece is larger than this, so its first corner tells if it is in view.
     */
    constexpr float margin = 64.0f;

    for (unsigned i = 0; i < PieceCount; ++i) {
        const TrackPiece& piece = Pieces[(FirstPiece + i) % MAX_PIECES];

        const float x = piece.Corner[0].X + origin.X;
        const float y = piece.Corner[0].Y + origin.Y;
        if (x < clip.X - margin || x > clip.X + clip.Width + margin
            || y < clip.Y - margin || y > clip.Y + clip.Height + margin) {
            continue;
        }

        const int age = Frame - piece.Birth;
        if (age < 0 || age >= piece.Duration) {
            continue;
        }

        /**
         *  An explosion may have deformed the ground since.
         */
        const CellClass& ground = Map[piece.Ground];
        if (static_cast<unsigned char>(ground.Height) != piece.GroundHeight || ground.Ramp != piece.GroundRamp) {
            continue;
        }

        /**
         *  Full strength for the first half of the time, then fade out.
         */
        const float remaining = 1.0f - static_cast<float>(age) / piece.Duration;
        const float strength = std::min(1.0f, remaining * 2.0f) * piece.Opacity / 100.0f;
        Draw_Piece(piece, origin, canvas, strength);
    }

    LogicalSurface->Unlock();
}


void VehicleTrackClass::Clear_All()
{
    FirstPiece = 0;
    PieceCount = 0;
    LastPruneFrame = 0;
    Vehicles.clear();
    Walkers.clear();
}

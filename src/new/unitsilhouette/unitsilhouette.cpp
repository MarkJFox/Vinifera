/*******************************************************************************
/*                 O P E N  S O U R C E  --  V I N I F E R A                  **
/*******************************************************************************
 *  @brief  Aftermath: Shows the hidden parts of units in their house color.
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 *  Copyright (c) 2020-2026 Vinifera contributors
 ******************************************************************************/
#include "always.h"
#include "unitsilhouette.h"

#include "abuffer.h"
#include "blit.h"
#include "blitter.h"
#include "bsurface.h"
#include "building.h"
#include "cell.h"
#include "colorscheme.h"
#include "convert.h"
#include "drawshape.h"
#include "dsurface.h"
#include "extension_globals.h"
#include "hooker.h"
#include "house.h"
#include "infantry.h"
#include "infantrytype.h"
#include "mouse.h"
#include "rgb.h"
#include "rleblitter.h"
#include "rulesext.h"
#include "shapeset.h"
#include "tactical.h"
#include "tibsun_functions.h"
#include "tibsun_globals.h"
#include "unit.h"
#include "zbuffer.h"

#include <algorithm>
#include <vector>


namespace
{

/**
 *  A pixel only counts as hidden if it is this far behind, in depth units (about
 *  one pixel of height). Less comes from rounding where a unit touches the ground.
 */
constexpr int MIN_DEPTH = 4;

/**
 *  Pixels this dark in the alpha buffer are shroud (127 is normal light).
 */
constexpr int SHROUD_ALPHA = 32;

/**
 *  A unit that is hidden less than the first value (percent) gets no silhouette.
 *  It fades in up to the second value, so that it does not pop up.
 */
constexpr int FADE_START = 15;
constexpr int FADE_END = 40;

/**
 *  Strength of the house color (0-256). The outline is two pixels wide: one around
 *  the unit, and the outermost pixel of the unit itself.
 */
constexpr int OPACITY = 140;
constexpr int INNER_OUTLINE_OPACITY = 200;
constexpr int OUTER_OUTLINE_OPACITY = 240;

/**
 *  Darker house colors would not be visible on a dark map.
 */
constexpr int MIN_COLOR_VALUE = 176;


/**
 *  Flags of an entry in BodyPixels. The rest is the index of the pixel on the surface.
 */
constexpr unsigned PIXEL_HIDDEN = 1u << 31;
constexpr unsigned PIXEL_SHROUDED = 1u << 30;
constexpr unsigned PIXEL_INDEX = PIXEL_SHROUDED - 1;


/**
 *  One unit. Its pixels are BodyPixels[First] up to, but not including, Last.
 */
struct SilhouetteType
{
    const TechnoClass* Techno;
    unsigned Serial;
    unsigned First;
    unsigned Last;
    unsigned Color;
    unsigned OutlineColor;
    bool IsDrawn;
};


std::vector<SilhouetteType> Silhouettes; // In the order they were drawn.
std::vector<unsigned> BodyPixels;

/**
 *  For each pixel of the surface, the last pass that touched it. This way parts
 *  that overlap count once, without clearing the buffer for each unit.
 */
std::vector<unsigned> Stamps;
unsigned CurrentStamp = 0;

/**
 *  For each pixel of the surface, the last unit that was already drawn when a part
 *  of a building was painted there. The animations, turrets and doors of buildings
 *  are not in the depth buffer, they just paint over the units.
 */
std::vector<unsigned> Covers;
unsigned UnitSerial = 0;

/**
 *  For each pixel of the surface, whether a unit in front already claimed it.
 */
std::vector<unsigned char> Claimed;

bool IsInFrame = false;
bool IsAnyHidden = false;

/**
 *  State of the unit being drawn.
 */
bool IsCapturing = false;
bool IsVoxelBody = false;
const Surface* CaptureSurface = nullptr;
const char* CapturePixels = nullptr;

/**
 *  Set while a part of a building is drawn that may cover units.
 */
bool IsCovering = false;


void Next_Stamp()
{
    if (++CurrentStamp == 0) {
        std::fill(Stamps.begin(), Stamps.end(), 0);
        CurrentStamp = 1;
    }
}


unsigned Pixel_Index(const unsigned short* dest)
{
    return static_cast<unsigned>(reinterpret_cast<const char*>(dest) - CapturePixels) / sizeof(unsigned short);
}


/**
 *  Collects a pixel of a unit.
 */
void Add_Body_Pixel(const unsigned short* dest, int depth, unsigned depth_address, unsigned alpha_address)
{
    const unsigned index = Pixel_Index(dest);
    if (index >= Stamps.size() || Stamps[index] == CurrentStamp) {
        return;
    }
    Stamps[index] = CurrentStamp;

    /**
     *  Nothing may shine through the shroud. A depth of zero is ground covered by fog.
     */
    const int covered = *reinterpret_cast<const unsigned short*>(depth_address);
    unsigned flags = 0;
    if (covered == 0 || *reinterpret_cast<const unsigned short*>(alpha_address) < SHROUD_ALPHA) {
        flags = PIXEL_SHROUDED;
    } else if (depth - covered >= MIN_DEPTH) {
        flags = PIXEL_HIDDEN;
        IsAnyHidden = true;
    }
    BodyPixels.push_back(index | flags);
}


/**
 *  Notes that a building paints over the units that were drawn so far.
 */
void Add_Cover_Pixel(const unsigned short* dest, int depth, unsigned depth_address, unsigned)
{
    const unsigned index = Pixel_Index(dest);
    if (index < Covers.size() && depth < *reinterpret_cast<const unsigned short*>(depth_address)) {
        Covers[index] = UnitSerial;
        IsAnyHidden = true;
    }
}


using PixelFunction = void (*)(const unsigned short* dest, int depth, unsigned depth_address, unsigned alpha_address);


template<PixelFunction Add_Pixel>
class SilhouetteBlitter : public Blitter
{
public:
    virtual void BlitForward(void* dest, void const* source, int length, int z_min, void* z_buff, void* a_buff, int, int) const override
    {
        if (z_buff == nullptr || a_buff == nullptr) {
            return;
        }

        auto pixel = static_cast<const unsigned short*>(dest);
        auto color = static_cast<const unsigned char*>(source);
        unsigned depth = reinterpret_cast<unsigned>(z_buff);
        unsigned alpha = reinterpret_cast<unsigned>(a_buff);

        for (; length > 0; --length, ++pixel, ++color) {
            if (*color != 0) {
                Add_Pixel(pixel, z_min, depth, alpha);
            }
            depth = DepthBuffer->Wrap_Overflow(depth + sizeof(unsigned short));
            alpha = AlphaBuffer->Wrap_Overflow(alpha + sizeof(unsigned short));
        }
    }

    virtual void BlitBackward(void* dest, void const* source, int length, int z_min, void* z_buff, void* a_buff, int alpha_level) const override
    {
        BlitForward(dest, source, length, z_min, z_buff, a_buff, alpha_level, 0);
    }
};


template<PixelFunction Add_Pixel>
class SilhouetteRLEBlitter : public RLEBlitter
{
public:
    virtual void Blit(void* dest, void const* source, int length, int leadskip, int z_min, void* z_buff, void* a_buff, int, int, void const*) const override
    {
        if (z_buff == nullptr || a_buff == nullptr) {
            return;
        }

        auto pixel = static_cast<const unsigned short*>(dest);
        auto data = static_cast<const unsigned char*>(source);
        unsigned depth = reinterpret_cast<unsigned>(z_buff);
        unsigned alpha = reinterpret_cast<unsigned>(a_buff);

        const auto advance = [&](int count) {
            pixel += count;
            length -= count;
            depth = DepthBuffer->Wrap_Overflow(depth + count * sizeof(unsigned short));
            alpha = AlphaBuffer->Wrap_Overflow(alpha + count * sizeof(unsigned short));
        };

        /**
         *  Skip what is clipped on the left. A transparent run (a zero and its
         *  length) may reach into the visible part.
         */
        while (leadskip > 0) {
            leadskip -= *data++ != 0 ? 1 : *data++;
        }
        advance(-leadskip);

        while (length > 0) {
            if (*data++ != 0) {
                Add_Pixel(pixel, z_min, depth, alpha);
                advance(1);
            } else {
                advance(*data++);
            }
        }
    }
};


const SilhouetteBlitter<Add_Body_Pixel> BodyBlitter;
const SilhouetteRLEBlitter<Add_Body_Pixel> BodyRLEBlitter;
const SilhouetteBlitter<Add_Cover_Pixel> CoverBlitter;
const SilhouetteRLEBlitter<Add_Cover_Pixel> CoverRLEBlitter;


/**
 *  Silhouettes only show what the player would see without the obstacle.
 */
bool Is_Showing_Silhouette(const FootClass* foot)
{
    if (foot->House == nullptr || PlayerPtr == nullptr || foot->IsSinking) {
        return false;
    }

    /**
     *  The ripple of a cloaking unit is not worth a silhouette.
     */
    const VisualType visual = foot->Visual_Character();
    if (visual == VISUAL_HIDDEN || visual == VISUAL_RIPPLE) {
        return false;
    }

    if (!RuleExtension->IsEnemySilhouettes && foot->House != PlayerPtr && !foot->House->Is_Ally(PlayerPtr)) {
        return false;
    }

    /**
     *  Burrowing units are hidden by the ground itself. On ramps the height lags
     *  behind, so allow some difference.
     */
    if (foot->HeightAGL < -LEVEL_LEPTON_H / 2) {
        return false;
    }

    /**
     *  Within the foundation of a building (war factory, refinery, gate) the
     *  building is supposed to cover the unit.
     */
    return Map[foot->PositionCoord].Cell_Building() == nullptr;
}


unsigned Silhouette_Color(const FootClass* foot, int min_value)
{
    /**
     *  The game draws disguised infantry of others in the color of the player.
     */
    const HouseClass* house = foot->House;
    if (foot->RTTI == RTTI_INFANTRY && !foot->IsOwnedByPlayer && static_cast<const InfantryClass*>(foot)->Class->IsDisguised) {
        house = PlayerPtr;
    }

    HSVClass hsv = ColorSchemes[house->Scheme]->HSV;
    hsv.Value = static_cast<unsigned char>(std::max<int>(hsv.Value, min_value));
    RGBClass rgb = hsv;
    return DSurface::Build_Hicolor_Pixel(rgb);
}


/**
 *  Prepares to collect the pixels of this unit.
 */
bool Begin_Unit(const FootClass* foot)
{
    if (!IsInFrame || IsCapturing || LogicalSurface == nullptr || !Is_Showing_Silhouette(foot)) {
        return false;
    }

    CapturePixels = static_cast<const char*>(LogicalSurface->Lock());
    if (CapturePixels == nullptr) {
        return false;
    }
    LogicalSurface->Unlock(); // The caller keeps the surface locked.

    const unsigned size = LogicalSurface->Stride() / sizeof(unsigned short) * LogicalSurface->Get_Height();
    if (Stamps.size() != size) {
        Stamps.assign(size, 0);
        Covers.assign(size, 0);
        CurrentStamp = 0;
    }
    Next_Stamp();
    ++UnitSerial;

    CaptureSurface = LogicalSurface;
    IsCapturing = true;
    return true;
}


void End_Unit(const FootClass* foot, unsigned first)
{
    IsCapturing = false;

    const unsigned last = BodyPixels.size();
    if (last > first) {
        Silhouettes.push_back(SilhouetteType { foot, UnitSerial, first, last,
            Silhouette_Color(foot, MIN_COLOR_VALUE), Silhouette_Color(foot, 255), false });
    }
}


/**
 *  Replaces Draw_It in the virtual tables. "T::Draw_It" is the original.
 */
template<class T>
void __fastcall Draw_Unit(const T* unit, void*, Point2D& point, Rect& bounds)
{
    /**
     *  A factory draws the vehicle that leaves it as one of its parts.
     */
    const bool was_covering = IsCovering;
    IsCovering = false;

    const unsigned first = BodyPixels.size();
    const bool is_capturing = Begin_Unit(unit);
    unit->T::Draw_It(point, bounds);
    if (is_capturing) {
        End_Unit(unit, first);
    }

    IsCovering = was_covering;
}


/**
 *  Replaces BuildingClass::Draw_Extras in the virtual table. It draws the door of a
 *  factory and voxel turrets.
 */
void __fastcall Draw_Building_Extras(BuildingClass* building, void*, Point2D& point, Rect& bounds)
{
    using DrawExtras = void (__fastcall*)(BuildingClass*, void*, Point2D&, Rect&);

    IsCovering = IsInFrame;
    reinterpret_cast<DrawExtras>(0x00427B60)(building, nullptr, point, bounds);
    IsCovering = false;
}


/**
 *  Bit_Blit of the game. TSpp declares this variant with a const blitter, but
 *  defines it without, so it cannot be linked.
 */
bool Game_Bit_Blit(Surface& dest, const Rect& dcliprect, const Rect& ddrect, const Surface& source, const Rect& scliprect, const Rect& ssrect,
    const Blitter& blitter, int z_val, ZGradientType z_gradient, int alpha_level, int warp_val)
{
    using BitBlit = bool (__fastcall*)(Surface&, const Rect&, const Rect&, const Surface&, const Rect&, const Rect&, const Blitter&, int, ZGradientType, int, int);
    return reinterpret_cast<BitBlit>(0x00423530)(dest, dcliprect, ddrect, source, scliprect, ssrect, blitter, z_val, z_gradient, alpha_level, warp_val);
}


/**
 *  Fetches the blitter to repeat a blit with, if any.
 */
const Blitter* Get_Blitter(const Surface& surface)
{
    if (&surface != CaptureSurface) {
        return nullptr;
    }
    return IsCapturing ? static_cast<const Blitter*>(&BodyBlitter) : IsCovering ? &CoverBlitter : nullptr;
}


const RLEBlitter* Get_RLE_Blitter(const Surface& surface)
{
    if (&surface != CaptureSurface) {
        return nullptr;
    }
    return IsCapturing ? static_cast<const RLEBlitter*>(&BodyRLEBlitter) : IsCovering ? &CoverRLEBlitter : nullptr;
}


/**
 *  Voxel vehicle put together on another surface (UnitClass::Unit_Blit_Voxel).
 */
bool __fastcall Blit_Composite_Unit(Surface& dest, const Rect& dcliprect, const Rect& ddrect, const Surface& source, const Rect& scliprect,
    const Rect& ssrect, const Blitter& blitter, int z_val, ZGradientType z_gradient, int alpha_level, int warp_val)
{
    const bool result = Game_Bit_Blit(dest, dcliprect, ddrect, source, scliprect, ssrect, blitter, z_val, z_gradient, alpha_level, warp_val);
    if (const Blitter* const collector = Get_Blitter(dest)) {
        Game_Bit_Blit(dest, dcliprect, ddrect, source, scliprect, ssrect, *collector, z_val, z_gradient, alpha_level, warp_val);
    }
    return result;
}


/**
 *  Voxel that was just rendered (TechnoClass::Techno_Render_Voxel_Object).
 */
void __fastcall Blit_Rendered_Voxel(Surface& surface, ConvertClass& convert, const Surface& source, const Rect& sourcerect, const Point2D& point,
    const Rect& window, const unsigned char* remap, const Blitter* blitter, int height_offset, ZGradientType zgrad, int intensity, int warp_val)
{
    Blit_Block(surface, convert, source, sourcerect, point, window, remap, blitter, height_offset, zgrad, intensity, warp_val);
    if (const Blitter* const collector = Get_Blitter(surface)) {
        Game_Bit_Blit(surface, window, Rect(point.X, point.Y, sourcerect.Width, sourcerect.Height), source, source.Get_Rect(), sourcerect,
            *collector, height_offset, zgrad, intensity, warp_val);
    }
}


/**
 *  Voxel from the cache (TechnoClass::Techno_Blit_Voxel). Used for shadows as
 *  well, which must not count.
 */
bool __fastcall Blit_Cached_Voxel(Surface& dest, const Rect& dcliprect, const Rect& ddrect, const Surface& source, const Rect& scliprect,
    const Rect& ssrect, const RLEBlitter& blitter, int z_val, ZGradientType z_gradient, int alpha_level, int warp_val, Surface* z_shape, Point2D zoff)
{
    const bool result = RLE_Blit(dest, dcliprect, ddrect, source, scliprect, ssrect, blitter, z_val, z_gradient, alpha_level, warp_val, z_shape, zoff);
    const RLEBlitter* const collector = IsVoxelBody ? Get_RLE_Blitter(dest) : nullptr;
    if (collector != nullptr) {
        RLE_Blit(dest, dcliprect, ddrect, source, scliprect, ssrect, *collector, z_val, z_gradient, alpha_level, warp_val, z_shape, zoff);
    }
    return result;
}


/**
 *  The call of Techno_Blit_Voxel in TechnoClass::Draw_Voxel, so not for a shadow.
 */
void __fastcall Blit_Voxel_Body(const TechnoClass* techno, void*, const void* entry, const Point2D& point, const Rect& cliprect, int flags, int brightness)
{
    using BlitVoxel = void (__fastcall*)(const TechnoClass*, void*, const void*, const Point2D&, const Rect&, int, int);

    IsVoxelBody = true;
    reinterpret_cast<BlitVoxel>(0x00635FA0)(techno, nullptr, entry, point, cliprect, flags, brightness);
    IsVoxelBody = false;
}

} // namespace


bool UnitSilhouetteClass::IsEnabled = true;


void UnitSilhouetteClass::Begin_Frame()
{
    Silhouettes.clear();
    BodyPixels.clear();
    CaptureSurface = nullptr;
    IsAnyHidden = false;
    if (UnitSerial >= PIXEL_HIDDEN) {
        std::fill(Covers.begin(), Covers.end(), 0);
        UnitSerial = 0;
    }
    IsInFrame = IsEnabled && LogicalSurface != nullptr && LogicalSurface->Bytes_Per_Pixel() == 2 && DepthBuffer != nullptr && AlphaBuffer != nullptr;
}


/**
 *  Places the shape like Draw_Shape does.
 */
void UnitSilhouetteClass::Add_Shape(Surface& surface, const ShapeSet* shapefile, int shapenum, const Point2D& point, const Rect& window,
    ShapeFlags_Type flags, int height_offset, ZGradientType zgrad)
{
    const Blitter* const blitter = Get_Blitter(surface);
    const RLEBlitter* const rle_blitter = Get_RLE_Blitter(surface);
    if (blitter == nullptr || rle_blitter == nullptr || (flags & SHAPE_DARKEN) != 0) {
        return;
    }

    void* const data = shapefile->Get_Data(shapenum);
    const Rect frame = shapefile->Get_Rect(shapenum);
    if (data == nullptr || !frame.Is_Valid()) {
        return;
    }

    Rect dest(point.X + frame.X, point.Y + frame.Y, frame.Width, frame.Height);
    if ((flags & SHAPE_CENTER) != 0) {
        dest.X -= shapefile->Get_Width() / 2;
        dest.Y -= shapefile->Get_Height() / 2;
    }

    const Rect source(0, 0, frame.Width, frame.Height);
    const BSurface shape(frame.Width, frame.Height, 1, data);
    if (shapefile->Is_RLE_Compressed(shapenum)) {
        RLE_Blit(surface, window, dest, shape, source, source, *rle_blitter, height_offset, zgrad);
    } else {
        Game_Bit_Blit(surface, window, dest, shape, source, source, *blitter, height_offset, zgrad, 1000, 0);
    }
}


/**
 *  Units still show through an animation that is at least half transparent.
 */
void UnitSilhouetteClass::Add_Building_Anim(Surface& surface, const ShapeSet* shapefile, int shapenum, const Point2D& point, const Rect& window,
    ShapeFlags_Type flags, int height_offset, ZGradientType zgrad)
{
    if (!IsInFrame || IsCapturing || (flags & SHAPE_TRANS50) != 0) {
        return;
    }

    IsCovering = true;
    Add_Shape(surface, shapefile, shapenum, point, window, flags, height_offset, zgrad);
    IsCovering = false;
}


void UnitSilhouetteClass::Draw_All()
{
    IsInFrame = false;
    if (Silhouettes.empty() || !IsAnyHidden || LogicalSurface != CaptureSurface) {
        return;
    }

    const auto pixels = static_cast<unsigned short*>(LogicalSurface->Lock());
    if (pixels == nullptr) {
        return;
    }

    const unsigned masks[3] = {
        DSurface::Build_Hicolor_Pixel(255, 0, 0),
        DSurface::Build_Hicolor_Pixel(0, 255, 0),
        DSurface::Build_Hicolor_Pixel(0, 0, 255)
    };
    const auto tint = [&](unsigned index, unsigned color, int strength) {
        const unsigned pixel = pixels[index];
        unsigned result = 0;
        for (const unsigned mask : masks) {
            result |= ((pixel & mask) * (256 - strength) + (color & mask) * strength) >> 8 & mask;
        }
        pixels[index] = static_cast<unsigned short>(result);
    };

    const int pitch = LogicalSurface->Stride() / sizeof(unsigned short);
    const Rect area = Intersect(TacticalRect, LogicalSurface->Get_Rect());

    /**
     *  From front to back, and each pixel only once. So the colors of a group do not
     *  add up, and a unit in front of the building is not tinted by one behind it.
     */
    Claimed.assign(Stamps.size(), 0);
    for (auto it = Silhouettes.rbegin(); it != Silhouettes.rend(); ++it) {
        Next_Stamp();
        int body = 0;
        int hidden = 0;
        for (unsigned i = it->First; i < it->Last; ++i) {
            unsigned& entry = BodyPixels[i];
            const unsigned index = entry & PIXEL_INDEX;
            Stamps[index] = CurrentStamp;
            if ((entry & PIXEL_SHROUDED) != 0) {
                continue;
            }
            if (Covers[index] >= it->Serial) {
                entry |= PIXEL_HIDDEN;
            }
            ++body;
            if ((entry & PIXEL_HIDDEN) != 0) {
                ++hidden;
            } else {
                Claimed[index] = 1;
            }
        }

        const int percent = body > 0 ? hidden * 100 / body : 0;
        if (percent <= FADE_START) {
            continue;
        }
        it->IsDrawn = true;

        const int fade = std::min(percent, FADE_END) - FADE_START;
        const auto faded = [fade](int opacity) { return opacity * fade / (FADE_END - FADE_START); };
        const int fill_strength = faded(OPACITY);
        const int inner_strength = faded(INNER_OUTLINE_OPACITY);
        const int outer_strength = faded(OUTER_OUTLINE_OPACITY);

        for (unsigned i = it->First; i < it->Last; ++i) {
            if ((BodyPixels[i] & PIXEL_HIDDEN) == 0) {
                continue;
            }

            /**
             *  The outline follows the unit, not the edge of what covers it. What is
             *  cut off by the edge of the map view has none either.
             */
            const int index = BodyPixels[i] & PIXEL_INDEX;
            const int x = index % pitch;
            const int y = index / pitch;
            bool is_outline = false;
            const auto check_neighbor = [&](bool is_inside, int neighbor) {
                if (!is_inside || Stamps[neighbor] == CurrentStamp) {
                    return;
                }
                is_outline = true;
                if (!Claimed[neighbor]) {
                    Claimed[neighbor] = 1;
                    tint(neighbor, it->OutlineColor, outer_strength);
                }
            };
            check_neighbor(x > area.X, index - 1);
            check_neighbor(x + 1 < area.X + area.Width, index + 1);
            check_neighbor(y > area.Y, index - pitch);
            check_neighbor(y + 1 < area.Y + area.Height, index + pitch);

            if (!Claimed[index]) {
                Claimed[index] = 1;
                tint(index, is_outline ? it->OutlineColor : it->Color, is_outline ? inner_strength : fill_strength);
            }
        }
    }
    LogicalSurface->Unlock();

    /**
     *  The health bars of selected units are now below the color. Draw them again.
     */
    for (const SilhouetteType& silhouette : Silhouettes) {
        Point2D point;
        if (silhouette.IsDrawn && silhouette.Techno->IsSelected && TacticalMap->Coord_To_Pixel(silhouette.Techno->Center_Coord(), point)) {
            Rect rect = TacticalRect;
            silhouette.Techno->entry_FC(point, rect);
        }
    }

    Silhouettes.clear();
    BodyPixels.clear();
}


void UnitSilhouette_Hooks()
{
    Change_Virtual_Address(0x006D8C6C, reinterpret_cast<uintptr_t>(&Draw_Unit<UnitClass>));     // UnitClass::Draw_It
    Change_Virtual_Address(0x006D221C, reinterpret_cast<uintptr_t>(&Draw_Unit<InfantryClass>)); // InfantryClass::Draw_It
    Change_Virtual_Address(0x006CC668, reinterpret_cast<uintptr_t>(&Draw_Building_Extras));      // BuildingClass::Draw_Extras

    Patch_Call(0x006355E0, &Blit_Voxel_Body);       // TechnoClass::Draw_Voxel
    Patch_Call(0x0063625E, &Blit_Cached_Voxel);     // TechnoClass::Techno_Blit_Voxel
    Patch_Call(0x00635DEB, &Blit_Rendered_Voxel);   // TechnoClass::Techno_Render_Voxel_Object
    Patch_Call(0x0065221B, &Blit_Composite_Unit);   // UnitClass::Unit_Blit_Voxel, upper part below a bridge
    Patch_Call(0x006522AA, &Blit_Composite_Unit);   // As above, lower part
    Patch_Call(0x00652303, &Blit_Composite_Unit);   // As above, in one piece
}

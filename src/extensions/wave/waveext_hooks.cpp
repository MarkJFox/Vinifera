/*******************************************************************************
/*                 O P E N  S O U R C E  --  V I N I F E R A                  **
/*******************************************************************************
 *  @brief  Contains the hooks for the extended WaveClass.
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 *  Copyright (c) 2020-2026 Vinifera contributors
 ******************************************************************************/

#include "always.h"

#include "waveext_hooks.h"

#include "dsurface.h"
#include "extension.h"
#include "hooker.h"
#include "syringe.h"
#include "techno.h"
#include "technoext.h"
#include "tibsun_globals.h"
#include "wave.h"
#include "waveext.h"
#include "waveext_init.h"
#include "weapontype.h"
#include "weapontypeext.h"

#include <algorithm>
#include <cmath>


/**
 *  How a sonic or magnetic beam is drawn. Set up for each beam before its
 *  pixels are drawn.
 */
static struct BeamDrawStruct
{
    static constexpr int SINE_COUNT = 2048;

    /**
     *  The picture and the part of it that is visible.
     */
    unsigned short *Buffer;
    int Pitch;
    Rect Clip;

    /**
     *  The look of the beam.
     */
    bool IsMagnetic;
    bool IsClear;
    bool IsColored;
    RGBStruct Color;
    double Alpha;
    BeamSurfacePatternType Surface;

    /**
     *  The ripples as an amplitude of 0 to 9, and what they were built from.
     */
    double Duration;
    double Amplitude;
    double Offset;
    BeamSinePatternType Sine;
    unsigned char Ripples[SINE_COUNT];

    void Build_Ripples(double duration, double amplitude, double offset, BeamSinePatternType sine);
} BeamDraw;


/**
 *  Builds the table of the ripples. This happens only if the beam looks
 *  different from the last one that was drawn.
 *
 *  @author: CCHyper, Aftermath
 */
void BeamDrawStruct::Build_Ripples(double duration, double amplitude, double offset, BeamSinePatternType sine)
{
    if (duration == Duration && amplitude == Amplitude && offset == Offset && sine == Sine) {
        return;
    }

    Duration = duration;
    Amplitude = amplitude;
    Offset = offset;
    Sine = sine;

    for (int i = 0; i < SINE_COUNT; ++i) {
        const double angle = i * duration;
        const double turn = angle / DEG_TO_RAD(360.0);
        const double sawtooth = 2.0 * (turn - std::floor(turn + 0.5));

        double value;
        switch (sine) {
            default:
            case BEAM_SINE_CIRCLE:
                value = std::sin(angle);
                break;
            case BEAM_SINE_SQUARE:
                value = std::sin(angle) < 0.0 ? -1.0 : 1.0;
                break;
            case BEAM_SINE_SAWTOOTH:
                value = sawtooth;
                break;
            case BEAM_SINE_TRIANGLE:
                value = 2.0 * std::abs(sawtooth) - 1.0;
                break;
        }

        /**
         *  The game crashes with more than 9 (#issue-540).
         */
        Ripples[i] = static_cast<unsigned char>(std::min(std::abs(static_cast<int>(value * amplitude + offset)), 9));
    }
}


/**
 *  A fake class for implementing new member functions which allow
 *  access to the "this" pointer of the intended class.
 *
 *  @note: This must not contain a constructor or destructor.
 *
 *  @note: All functions must not be virtual and must also be prefixed
 *         with "_" to prevent accidental virtualization.
 */
class WaveClassExt : public WaveClass
{
public:
    void _Set_Sonic_Pixel(int x, int xoff, int y, unsigned short *buffer);
};


/**
 *  Draws one pixel of a sonic or magnetic beam: Takes a pixel from a bit
 *  further along the beam and tints it.
 *
 *  A pixel that would come from outside of the picture is not taken. The game
 *  does it, which crashes at the edge of the screen.
 *
 *  @author: CCHyper, tomsons26, Aftermath
 */
void WaveClassExt::_Set_Sonic_Pixel(int x, int xoff, int y, unsigned short *buffer)
{
    static const int stride_counts[10] = { 0, 0, 1, 1, 1, 1, 1, 2, 2, 2 };
    static const int row_steps[FACING_COUNT] = { -1, -1, 0, 1, 1, 1, 0, -1 };
    static const int col_steps[FACING_COUNT] = { 0, 1, 1, 1, 0, -1, -1, -1 };

    const int row = static_cast<int>((buffer - BeamDraw.Buffer) / BeamDraw.Pitch);
    if (!BeamDraw.Clip.Is_Point_Within(Point2D(x, row))) {
        return;
    }

    /**
     *  The distance from the start of the beam gives the ripple.
     */
    const int dx = std::abs(x - field_6C.X - xoff);
    const int dy = std::abs(y);
    int radius;
    switch (BeamDraw.Surface) {
        default:
        case BEAM_SURFACE_CIRCLE:
            radius = static_cast<int>(std::sqrt(static_cast<float>(dx * dx + dy * dy)));
            break;
        case BEAM_SURFACE_ELLIPSE:
            radius = static_cast<int>(std::sqrt(static_cast<float>(dx * dx) / 4.0f + static_cast<float>(dy * dy)));
            break;
        case BEAM_SURFACE_RHOMBUS:
            radius = dx + dy;
            break;
        case BEAM_SURFACE_SQUARE:
            radius = std::max(dx, dy);
            break;
    }

    const int amplitude = BeamDraw.Ripples[std::clamp(SonicEC + radius, 0, BeamDrawStruct::SINE_COUNT - 1)];
    const int mult = 110 + amplitude * 8;

    const int count = stride_counts[amplitude];
    const Point2D from(x + count * col_steps[field_14C], row + count * row_steps[field_14C]);
    const unsigned pixel = BeamDraw.Clip.Is_Point_Within(from) ? BeamDraw.Buffer[from.Y * BeamDraw.Pitch + from.X] : *buffer;

    if (BeamDraw.IsClear) {
        *buffer = static_cast<unsigned short>(pixel);
        return;
    }

    unsigned r;
    unsigned g;
    unsigned b;
    DSurface::Build_Locolor_Pixel(pixel, &r, &g, &b);
    int red = r;
    int green = g;
    int blue = b;

    if (BeamDraw.IsColored) {

        /**
         *  Mix in the color, the crests of the ripples stronger than the rest.
         */
        const int alpha = static_cast<int>(BeamDraw.Alpha * 256.0 * mult / (110 + 9 * 8));
        red += ((BeamDraw.Color.R - red) * alpha) / 256;
        green += ((BeamDraw.Color.G - green) * alpha) / 256;
        blue += ((BeamDraw.Color.B - blue) * alpha) / 256;

    } else if (BeamDraw.IsMagnetic) {
        red += (red * (mult / 2)) >> 8;
        blue += (blue * mult * 4) >> 8;

    } else {
        green += (green * mult) >> 8;
        blue += (blue * mult) >> 8;
    }

    *buffer = static_cast<unsigned short>(DSurface::Build_Hicolor_Pixel(
        std::clamp(red, 0, 255), std::clamp(green, 0, 255), std::clamp(blue, 0, 255)));
}


/**
 *  Aftermath: WaveClass::Sonic_Draw_It has locked the picture. Prepares the
 *  look of this beam for _Set_Sonic_Pixel.
 *
 *  @author: Aftermath
 */
DEFINE_HOOK(0x00670F34, _WaveClass_Sonic_Draw_It_Setup_Patch, 6)
{
    GET(WaveClass *, this_ptr, ESI);
    GET(unsigned short *, buffer, EAX);
    GET_STACK(Rect *, cliprect, 0x4C);

    if (buffer == nullptr) {
        return 0;
    }

    const auto wave_ext = Extension::Fetch(this_ptr);

    BeamDraw.Buffer = buffer;
    BeamDraw.Pitch = LogicalSurface->Stride() / 2;

    const int left = std::max(cliprect->X, 0);
    const int top = std::max(cliprect->Y, 0);
    const int right = std::min(cliprect->X + cliprect->Width, LogicalSurface->Get_Width());
    const int bottom = std::min(cliprect->Y + cliprect->Height, LogicalSurface->Get_Height());
    BeamDraw.Clip = Rect(left, top, right - left, bottom - top);

    BeamDraw.IsMagnetic = wave_ext->IsMagneticBeam;
    if (wave_ext->Weapon != nullptr) {
        const auto weapon_ext = Extension::Fetch(wave_ext->Weapon);
        BeamDraw.IsClear = weapon_ext->SonicBeamIsClear;
        BeamDraw.IsColored = weapon_ext->IsSonicBeamColored;
        BeamDraw.Color = weapon_ext->SonicBeamColor;
        BeamDraw.Alpha = weapon_ext->SonicBeamAlpha;
        BeamDraw.Surface = weapon_ext->SonicBeamSurfacePattern;
        BeamDraw.Build_Ripples(weapon_ext->SonicBeamSineDuration, weapon_ext->SonicBeamSineAmplitude,
            weapon_ext->SonicBeamOffset, weapon_ext->SonicBeamSinePattern);
    } else {
        BeamDraw.IsClear = false;
        BeamDraw.IsColored = false;
        BeamDraw.Surface = BEAM_SURFACE_CIRCLE;
        BeamDraw.Build_Ripples(0.125, 12.0, 0.49, BEAM_SINE_CIRCLE);
    }

    return 0;
}


/**
 *  Sets the size of the wave from the pins of its weapon. The game has one
 *  fixed size per kind of wave, which it sets up here once.
 *
 *  @author: CCHyper, Aftermath
 */
DEFINE_HOOK(0x00672171, _WaveClass_Build_Wave_Shape_Size_Patch, 6)
{
    GET(WaveClass *, this_ptr, EDI);

    const auto set_size = [](WaveType type, float length, float width) {
        Wave_SizeVectors[type][0] = Vector3(-length, -width, 0.0f); // End left.
        Wave_SizeVectors[type][1] = Vector3(-length, width, 0.0f);  // End right.
        Wave_SizeVectors[type][2] = Vector3(length, -width, 0.0f);  // Start left.
        Wave_SizeVectors[type][3] = Vector3(length, width, 0.0f);   // Start right.
    };

    set_size(WAVE_SONIC, 30.0f, 100.0f);
    set_size(WAVE_BIG_LASER, 34.0f, 44.0f);
    set_size(WAVE_LASER, 27.0f, 34.0f);

    if (this_ptr->Type == WAVE_SONIC) {
        const WeaponTypeClass *weapon = Extension::Fetch(this_ptr)->Weapon;
        if (weapon != nullptr) {
            const auto weapon_ext = Extension::Fetch(weapon);
            const auto to_vector = [](const TPoint3D<float> &pin) { return Vector3(pin.X, pin.Y, pin.Z); };
            Wave_SizeVectors[WAVE_SONIC][0] = to_vector(weapon_ext->SonicBeamEndPinLeft);
            Wave_SizeVectors[WAVE_SONIC][1] = to_vector(weapon_ext->SonicBeamEndPinRight);
            Wave_SizeVectors[WAVE_SONIC][2] = to_vector(weapon_ext->SonicBeamStartPinLeft);
            Wave_SizeVectors[WAVE_SONIC][3] = to_vector(weapon_ext->SonicBeamStartPinRight);
        }
    }

    return 0x00672414;
}


/**
 *  Aftermath: WaveClass::AI. A magnetic beam has its own logic.
 *
 *  @author: Aftermath
 */
DEFINE_HOOK(0x00671B00, _WaveClass_AI_Magnetic_Patch, 6)
{
    GET(WaveClass *, this_ptr, ECX);

    if (this_ptr->Type == WAVE_SONIC) {
        const auto extension = Extension::Fetch(this_ptr);
        if (extension->IsMagneticBeam) {
            extension->Magnetic_AI();
            return 0x00671BA5; // ret
        }
    }

    return 0;
}


/**
 *  Aftermath: WaveClass::Wave_Shape_AI, which the constructor calls too.
 *
 *  @author: Aftermath
 */
DEFINE_HOOK(0x00672AA0, _WaveClass_Wave_Shape_AI_Magnetic_Patch, 6)
{
    GET(WaveClass *, this_ptr, ECX);

    if (this_ptr->Type == WAVE_SONIC) {
        const auto extension = Extension::Fetch(this_ptr);
        if (extension->IsMagneticBeam) {
            extension->Magnetic_Shape_AI();
            return 0x00671BA5; // ret
        }
    }

    return 0;
}


/**
 *  TechnoClass::Fire_At, before the sonic beam is created: Hands the weapon to
 *  the beam, or creates the magnetic beam.
 *
 *  @author: CCHyper, Aftermath
 */
DEFINE_HOOK(0x00631193, _TechnoClass_Fire_At_Beam_Weapon_Patch, 6)
{
    GET(TechnoClass *, this_ptr, ESI);
    GET(const WeaponTypeClass *, weapon, EBX);
    GET_BASE(AbstractClass *, target, 0x8);
    GET_BASE(WeaponSlotType, slot, 0xC);

    if (weapon->IsSonic) {
        WaveClassExtension::PendingWeapon = weapon;
        WaveClassExtension::PendingSlot = slot;
    } else if (Extension::Fetch(weapon)->IsMagBeam && target != nullptr) {
        Extension::Fetch(this_ptr)->Magnetic_Beam(target, weapon, slot);
    }

    return 0;
}


/**
 *  Main function for patching the hooks.
 */
void WaveClassExtension_Hooks()
{
    /**
     *  Initialises the extended class.
     */
    WaveClassExtension_Init();

    Patch_Jump(0x00670370, &WaveClassExt::_Set_Sonic_Pixel);
}

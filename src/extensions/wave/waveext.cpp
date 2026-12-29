/*******************************************************************************
/*                 O P E N  S O U R C E  --  V I N I F E R A                  **
/*******************************************************************************
 *  @brief  Extended WaveClass class.
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 *  Copyright (c) 2020-2026 Vinifera contributors
 ******************************************************************************/

#include "always.h"

#include "waveext.h"

#include "extension.h"
#include "technoext.h"
#include "techno.h"
#include "tibsun_globals.h"
#include "vinifera_saveload.h"
#include "wave.h"
#include "weapontype.h"
#include "weapontypeext.h"
#include "wwcrc.h"

#include <cmath>


/**
 *  A magnetic beam is not drawn closer than this [in leptons], as in Yuri's Revenge.
 */
static constexpr double MAGNETIC_BEAM_MIN_LENGTH = 240.0;

/**
 *  Growth and fading of a wave per frame.
 */
static constexpr double WAVE_STEP = 0.05;

const WeaponTypeClass *WaveClassExtension::PendingWeapon = nullptr;
WeaponSlotType WaveClassExtension::PendingSlot = WEAPON_SLOT_PRIMARY;
bool WaveClassExtension::IsPendingMagnetic = false;


/**
 *  Class constructor.
 *
 *  @author: CCHyper
 */
WaveClassExtension::WaveClassExtension(const WaveClass *this_ptr) :
    ObjectClassExtension(this_ptr),
    Weapon(PendingWeapon),
    WeaponSlot(PendingSlot),
    IsMagneticBeam(IsPendingMagnetic),
    IsHolding(false)
{
    PendingWeapon = nullptr;
    PendingSlot = WEAPON_SLOT_PRIMARY;
    IsPendingMagnetic = false;

    WaveExtensions.Add(this);
}


/**
 *  Class no-init constructor.
 *  
 *  @author: CCHyper
 */
WaveClassExtension::WaveClassExtension(const NoInitClass &noinit) :
    ObjectClassExtension(noinit)
{
}


/**
 *  Class destructor.
 *  
 *  @author: CCHyper
 */
WaveClassExtension::~WaveClassExtension()
{
    WaveExtensions.Delete(this);
}


/**
 *  Retrieves the class identifier (CLSID) of the object.
 *  
 *  @author: CCHyper
 */
HRESULT WaveClassExtension::GetClassID(CLSID *lpClassID)
{
    if (lpClassID == nullptr) {
        return E_POINTER;
    }

    *lpClassID = __uuidof(this);

    return S_OK;
}


/**
 *  Initializes an object from the stream where it was saved previously.
 *  
 *  @author: CCHyper
 */
HRESULT WaveClassExtension::Load(IStream *pStm)
{
    HRESULT hr = ObjectClassExtension::Load(pStm);
    if (FAILED(hr)) {
        return E_FAIL;
    }

    new (this) WaveClassExtension(NoInitClass());

    VINIFERA_SWIZZLE_REQUEST_POINTER_REMAP(Weapon, "Weapon");
    
    return hr;
}


/**
 *  Saves an object to the specified stream.
 *  
 *  @author: CCHyper
 */
HRESULT WaveClassExtension::Save(IStream *pStm, BOOL fClearDirty)
{
    HRESULT hr = ObjectClassExtension::Save(pStm, fClearDirty);
    if (FAILED(hr)) {
        return hr;
    }

    return hr;
}


/**
 *  Return the raw size of class data for save/load purposes.
 *  
 *  @author: CCHyper
 */
int WaveClassExtension::Get_Object_Size() const
{
    return sizeof(*this);
}




/**
 *  Compute a unique crc value for this instance.
 *  
 *  @author: CCHyper
 */
void WaveClassExtension::Object_CRC(CRCEngine &crc) const
{
    crc(IsMagneticBeam);
    crc(IsHolding);
}


/**
 *  Interpolates between two screen points.
 */
static Point2D Lerp_Point(const Point2D &a, const Point2D &b, double t)
{
    return Point2D(static_cast<int>(a.X + (b.X - a.X) * t), static_cast<int>(a.Y + (b.Y - a.Y) * t));
}


/**
 *  The two ends of a magnetic beam. It runs from a vehicle to the firer,
 *  but from the firer to everything else, as in Yuri's Revenge.
 */
static bool Magnetic_Beam_Ends(const TechnoClass *source, const AbstractClass *target, WeaponSlotType slot, Coord &from, Coord &to)
{
    from = source->Fire_Coord(slot);
    to = target->Center_Coord();
    if (target->Fetch_RTTI() == RTTI_UNIT) {
        std::swap(from, to);
    }

    const double dx = to.X - from.X;
    const double dy = to.Y - from.Y;
    return std::sqrt(dx * dx + dy * dy) >= MAGNETIC_BEAM_MIN_LENGTH;
}


/**
 *  Aftermath: Creates the magnetic beam of a weapon with IsMagBeam=yes, unless
 *  the two are too close to each other.
 *
 *  @author: Aftermath
 */
WaveClass *WaveClassExtension::Create_Magnetic_Beam(TechnoClass *source, AbstractClass *target, const WeaponTypeClass *weapon, WeaponSlotType slot)
{
    Coord from;
    Coord to;
    if (!Magnetic_Beam_Ends(source, target, slot, from, to)) {
        return nullptr;
    }

    PendingWeapon = weapon;
    PendingSlot = slot;
    IsPendingMagnetic = true;

    WaveClass *wave = new WaveClass(from, to, source, WAVE_SONIC, target);

    PendingWeapon = nullptr;
    PendingSlot = WEAPON_SLOT_PRIMARY;
    IsPendingMagnetic = false;

    return wave;
}


/**
 *  Aftermath: Does the firer still have the beam on its target? A beam that
 *  lifted a vehicle lasts as long as the vehicle is held, any other as long as
 *  the firer attacks the target and it is in range.
 *
 *  @author: Aftermath
 */
bool WaveClassExtension::Is_Magnetic_Beam_Linked()
{
    const WaveClass *wave = This();
    const auto source = static_cast<TechnoClass *>(wave->xObject);
    AbstractClass *target = wave->xTarget;

    if (source == nullptr || target == nullptr || source->IsInLimbo) {
        return false;
    }

    if (Extension::Fetch(source)->MagnetTarget == target) {
        IsHolding = true;
        return true;
    }

    return !IsHolding && source->TarCom == target && !source->Is_Immobilized() && source->In_Range_Of(target, WeaponSlot);
}


/**
 *  Aftermath: Keeps the magnetic beam between the firer and its target, lets it
 *  grow and fades it out at the end.
 *
 *  @author: Aftermath
 */
void WaveClassExtension::Magnetic_Shape_AI()
{
    WaveClass *wave = This();

    if (wave->field_CC && !Is_Magnetic_Beam_Linked()) {
        wave->field_CC = false;
    }

    /**
     *  The outline of a wave: end left, end, end right, start right, start, start left.
     */
    if (wave->field_CC) {
        Coord from;
        Coord to;
        if (Magnetic_Beam_Ends(static_cast<TechnoClass *>(wave->xObject), wave->xTarget, WeaponSlot, from, to)) {
            wave->func_672160(from, to);

            /**
             *  The ripples follow a beam that turns. Facing_Between_Points.
             */
            const auto facing_between_points = reinterpret_cast<int (__fastcall *)(const Point2D *, const Point2D *)>(0x00670740);
            wave->field_14C = static_cast<FacingType>(facing_between_points(&wave->field_6C, &wave->field_84));
        }

        if (wave->field_D8 < 1.0) {
            wave->field_D8 += WAVE_STEP;
            if (wave->field_D8 > 0.98) {
                wave->field_D8 = 1.0;
            }
        }

        wave->field_E8.Points[0] = Lerp_Point(wave->field_8C, wave->field_7C, wave->field_D8);
        wave->field_E8.Points[1] = Lerp_Point(wave->field_6C, wave->field_74, wave->field_D8);
        wave->field_E8.Points[2] = Lerp_Point(wave->field_94, wave->field_84, wave->field_D8);
        return;
    }

    wave->field_E0 += WAVE_STEP;
    if (wave->field_E0 >= wave->field_D8) {
        wave->Delete_Me();
        return;
    }

    wave->field_E8.Points[3] = Lerp_Point(wave->field_94, wave->field_84, wave->field_E0);
    wave->field_E8.Points[4] = Lerp_Point(wave->field_6C, wave->field_74, wave->field_E0);
    wave->field_E8.Points[5] = Lerp_Point(wave->field_8C, wave->field_7C, wave->field_E0);
}


/**
 *  Aftermath: The frame logic of a magnetic beam. It does no damage on its way.
 *
 *  @author: Aftermath
 */
void WaveClassExtension::Magnetic_AI()
{
    WaveClass *wave = This();

    Magnetic_Shape_AI();

    /**
     *  The counter moves the ripples. It goes back by whole ripples, so the beam
     *  runs without a jump for as long as it is needed.
     */
    if (--wave->SonicEC <= 20) {
        const double duration = Weapon != nullptr ? Extension::Fetch(Weapon)->SonicBeamSineDuration : 0.1;
        wave->SonicEC += std::max(1, static_cast<int>(std::lround(DEG_TO_RAD(360.0) / duration)));
    }

    wave->ObjectClass::AI();
}

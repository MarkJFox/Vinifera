/*******************************************************************************
/*                 O P E N  S O U R C E  --  V I N I F E R A                  **
/*******************************************************************************
 *  @brief  Voxel turret and barrel shadows for units and buildings.
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 *  Copyright (c) 2020-2026 Vinifera contributors
 ******************************************************************************/
#include "voxelshadow.h"

#include "building.h"
#include "buildingtype.h"
#include "extension.h"
#include "foot.h"
#include "hooker.h"
#include "ilocomotion.h"
#include "rulesext.h"
#include "syringe.h"
#include "technotype.h"
#include "technotypeext.h"
#include "tibsun_functions.h"
#include "tibsun_globals.h"
#include "unit.h"
#include "unittype.h"
#include "voxelinit.h"
#include "voxelobj.h"


namespace
{
    /**
     *  The native shadow-record array at 0x00832740 holds 64 records.
     */
    constexpr int MAX_PARTS = 64;

    struct ShadowPart {
        VoxelLibraryClass* Library;
        int Section;
        Matrix3D Transform;
    };

    struct CompositeShadow {
        const TechnoClass* Techno = nullptr;
        const VoxelObject* Voxel = nullptr; // The voxel passed to the native function.
        bool IsObjectZGradient = false;
        int Count = 0;
        ShadowPart Parts[MAX_PARTS];
    };

    /**
     *  Only used while one shadow is drawn, never nested.
     */
    CompositeShadow Composite;


    bool Is_Usable(const VoxelObject& voxel)
    {
        return voxel.VoxelLibrary && !voxel.VoxelLibrary->Load_Failed() && voxel.VoxelLibrary->Get_Layer_Count() > 0
            && voxel.MotionLibrary && !voxel.MotionLibrary->Load_Failed()
            && voxel.MotionLibrary->Get_Layer_Count() > 0 // Returns the frames.
            && voxel.MotionLibrary->Get_Section_Count() >= voxel.VoxelLibrary->Get_Layer_Count();
    }


    void Add_Section(const VoxelObject& voxel, int section, const Matrix3D& matrix)
    {
        if (Composite.Count >= MAX_PARTS || section < 0 || section >= voxel.VoxelLibrary->Get_Layer_Count()) {
            return;
        }

        ShadowPart& part = Composite.Parts[Composite.Count++];
        part.Library = voxel.VoxelLibrary;
        part.Section = section;
        part.Transform = matrix * (&voxel.MotionLibrary->Get_Layer_Matrices())[section]; // First frame.
    }


    void Add_Voxel(const VoxelObject& voxel, const Matrix3D& matrix)
    {
        for (int section = 0; section < voxel.VoxelLibrary->Get_Layer_Count(); ++section) {
            Add_Section(voxel, section, matrix);
        }
    }


    void Begin(const TechnoClass* techno, const VoxelObject& voxel, bool object_z_gradient)
    {
        Composite.Techno = techno;
        Composite.Voxel = &voxel;
        Composite.IsObjectZGradient = object_z_gradient;
        Composite.Count = 0;
    }


    void End()
    {
        Composite.Techno = nullptr;
        Composite.Voxel = nullptr;
        Composite.Count = 0;
    }


    /**
     *  TurretShadow= on the type wins, then UseTurretShadow=, then the global default.
     */
    bool Has_Turret_Shadow(const TechnoTypeClass* type)
    {
        const auto typeext = Extension::Fetch(type);
        if (typeext->TurretShadow != -1) {
            return typeext->TurretShadow != 0;
        }
        return typeext->IsUseTurretShadow || RuleExtension->IsDrawTurretShadow;
    }


    /**
     *  The facing angle as the voxel drawing code computes it (32 steps).
     */
    float Facing_Radian(const FacingClass& facing)
    {
        return static_cast<float>(facing.Current().Get_Radian<32>());
    }


    /**
     *  Draws the shadow of a unit. Replaces the shadow of the hull with one
     *  silhouette of hull, turret and barrel, so that overlapping parts are
     *  not darkened twice.
     */
    void __fastcall Unit_Draw_Voxel_Shadow(UnitClass* unit, void*, const VoxelObject& voxel, int layer, int key,
        VoxelIndexClass* cache, const Rect& cliprect, const Point2D& point, const Matrix3D& matrix, bool force_cache)
    {
        const UnitTypeClass* type = unit->Class;
        const bool turret = type->IsTurretEquipped && Is_Usable(type->AuxVoxel);
        const bool barrel = Is_Usable(type->AuxVoxel2);

        if ((!turret && !barrel) || !Is_Usable(voxel) || !Has_Turret_Shadow(type)) {
            unit->Draw_Voxel_Shadow(voxel, layer, key, cache, cliprect, point, matrix, force_cache);
            return;
        }

        Begin(unit, voxel, true);

        if (!turret || !Extension::Fetch(static_cast<const TechnoTypeClass*>(type))->IsUseTurretShadow) {
            Add_Section(voxel, layer, matrix);
        }

        /**
         *  Same steps as UnitClass::Unit_Draw_Voxel, on the shadow matrix.
         */
        int temp_key = 0;
        Matrix3D main_matrix = unit->Locomotion->Shadow_Matrix(&temp_key);
        const Matrix3D view = Get_Voxel_Draw_Matrix();
        const float pitch = Facing_Radian(unit->BarrelFacing);
        const TPoint3D<int>& fireflh = unit->Get_Weapon(WEAPON_SLOT_PRIMARY)->FireFLH;
        const Vector3 flh(static_cast<float>(fireflh.X / 8), 0.0f, static_cast<float>(fireflh.Z / 8));
        const float turn = Facing_Radian(unit->SecondaryFacing) - Facing_Radian(unit->PrimaryFacing);

        if (turret) {
            main_matrix.Translate_X(static_cast<float>(type->TurretOffset / 8));
            main_matrix.Rotate_Z(turn);
            if (unit->IsInRecoilState) {
                main_matrix.Translate_X(-2.0f);
            }
            Add_Voxel(type->AuxVoxel, view * main_matrix);

            if (barrel) {
                const Vector3 origin = main_matrix.Get_Translation();
                Matrix3D barrel_matrix = main_matrix;
                barrel_matrix.Translate(-origin);
                barrel_matrix.Translate(flh);
                barrel_matrix.Rotate_Y(-pitch);
                barrel_matrix.Translate(-flh);
                barrel_matrix.Translate(origin);
                Add_Voxel(type->AuxVoxel2, view * barrel_matrix);
            }
        } else {
            main_matrix.Rotate_Y(-(pitch - main_matrix.Get_Y_Rotation()));
            main_matrix.Translate(flh);
            Add_Voxel(type->AuxVoxel2, view * main_matrix);
        }

        /**
         *  The shadow at rest only depends on the hull facing and the slope, as
         *  the native key does, and goes to the cache. The extra bit keeps it
         *  apart from native hull-only entries. Anything else is drawn directly.
         */
        const bool at_rest = key != -1
            && (!turret || (turn == 0.0f && !unit->IsInRecoilState))
            && (!barrel || pitch == 0.0f);

        unit->Draw_Voxel_Shadow(voxel, layer, at_rest ? (key | 0x40000000) : -1, cache, cliprect, point, matrix, force_cache);

        End();
    }


    /**
     *  Draws the shadow of the voxel turret and/or barrel of a building.
     *  Must run before the parts themselves are drawn. The building's own
     *  shadow is part of its shape file.
     */
    void Building_Draw_Turret_Shadow(const BuildingClass* building, const Point2D& xy, const Rect& cliprect,
        const Matrix3D* turret_matrix, const Matrix3D* barrel_matrix)
    {
        const BuildingTypeClass* type = building->Class;
        const bool turret = turret_matrix && Is_Usable(type->AuxVoxel);
        const bool barrel = barrel_matrix && Is_Usable(type->AuxVoxel2);

        if ((!turret && !barrel) || !Has_Turret_Shadow(type)) {
            return;
        }

        const VoxelObject& voxel = turret ? type->AuxVoxel : type->AuxVoxel2;
        const Matrix3D view = Get_Voxel_Draw_Matrix();

        Begin(building, voxel, false);
        if (turret) {
            Add_Voxel(type->AuxVoxel, view * *turret_matrix);
        }
        if (barrel) {
            Add_Voxel(type->AuxVoxel2, view * *barrel_matrix);
        }

        // TurretAnimX/Y, at the offsets the native turret drawing reads.
        const auto location = reinterpret_cast<const int*>(reinterpret_cast<const char*>(type) + 0x72C);
        const Point2D point(xy.X + location[0], xy.Y + location[1]);

        // TechnoClass::Draw_Voxel_Shadow; FootClass's version adds the locomotor offset.
        using DrawShadow = void (__fastcall*)(const TechnoClass*, void*, const VoxelObject&, int, int, VoxelIndexClass*,
            const Rect&, const Point2D&, const Matrix3D&, bool);
        reinterpret_cast<DrawShadow>(0x00635860)(building, nullptr, voxel, 0, -1, nullptr, cliprect, point, view, true);

        End();
    }
}


bool VoxelShadow::Prepare_Parts(const TechnoClass* techno, const VoxelObject* voxel)
{
    if (!Composite.Techno || Composite.Techno != techno || Composite.Voxel != voxel || Composite.Count == 0) {
        return false;
    }

    // VoxelDrawSystem::Prep_For_Shadow and the voxel camera.
    using PrepareShadow = void (__fastcall*)(VoxelLibraryClass*, int, int, const Matrix3D&, const Matrix3D&, const Vector3&);
    const auto& camera = *reinterpret_cast<const Matrix3D*>(0x0074C6F8);

    for (int i = 0; i < Composite.Count; ++i) {
        const ShadowPart& part = Composite.Parts[i];
        reinterpret_cast<PrepareShadow>(0x006661C0)(part.Library, part.Section, 0, camera, part.Transform, VoxelShadowLightSource);
    }

    return true;
}


bool VoxelShadow::Is_Object_Z_Gradient(const TechnoClass* techno, const VoxelObject* voxel)
{
    return Composite.Techno && Composite.Techno == techno && Composite.Voxel == voxel && Composite.IsObjectZGradient;
}


/**
 *  BuildingClass::Draw_It, voxel turret: turret and barrel matrix are complete,
 *  the facing decides next which one is drawn first.
 *  8B 8D 20 02 00 00 (6): EBP=building, EBX=xy.
 */
DEFINE_HOOK(0x0042816E, _BuildingClass_Draw_It_Voxel_Turret_Shadow_Patch, 6)
{
    GET(const BuildingClass*, this_ptr, EBP);
    GET(const Point2D*, xy, EBX);
    GET_STACK(const Rect*, cliprect, 0x12C);
    LEA_STACK(const Matrix3D*, turret_matrix, 0x64);
    LEA_STACK(const Matrix3D*, barrel_matrix, 0x94);

    Building_Draw_Turret_Shadow(this_ptr, *xy, *cliprect, turret_matrix, barrel_matrix);
    return 0;
}


/**
 *  As above, TurretAnimIsVoxel=yes with only a barrel voxel.
 *  8B 8D 20 02 00 00 (6)
 */
DEFINE_HOOK(0x004285B6, _BuildingClass_Draw_It_Voxel_Barrel_Only_Shadow_Patch, 6)
{
    GET(const BuildingClass*, this_ptr, EBP);
    GET(const Point2D*, xy, EBX);
    GET_STACK(const Rect*, cliprect, 0x12C);
    LEA_STACK(const Matrix3D*, barrel_matrix, 0x64);

    Building_Draw_Turret_Shadow(this_ptr, *xy, *cliprect, nullptr, barrel_matrix);
    return 0;
}


/**
 *  As above, BarrelAnimIsVoxel=yes: voxel barrel with a shape turret, whose
 *  own shadow comes from Shadow=yes on the animation.
 *  8D 4C 24 10 51 (5)
 */
DEFINE_HOOK(0x004286C3, _BuildingClass_Draw_It_Voxel_Barrel_Shadow_Patch, 5)
{
    GET(const BuildingClass*, this_ptr, EBP);
    GET(const Point2D*, xy, EBX);
    GET_STACK(const Rect*, cliprect, 0x12C);
    LEA_STACK(const Matrix3D*, barrel_matrix, 0x94);

    Building_Draw_Turret_Shadow(this_ptr, *xy, *cliprect, nullptr, barrel_matrix);
    return 0;
}


void VoxelShadow_Hooks()
{
    Patch_Call(0x0065260D, &Unit_Draw_Voxel_Shadow); // UnitClass::Unit_Draw_Voxel
}

/*******************************************************************************
/*                 O P E N  S O U R C E  --  V I N I F E R A                  **
/*******************************************************************************
 *  @brief  Contains the hooks for the extended TerrainClass.
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 *  Copyright (c) 2020-2026 Vinifera contributors
 ******************************************************************************/

#include "always.h"

#include "terrainext_hooks.h"

#include "asserthandler.h"
#include "cell.h"
#include "custompalette.h"
#include "extension.h"
#include "fatal.h"
#include "hooker.h"
#include "lightsource.h"
#include "mouse.h"
#include "rules.h"
#include "scenario.h"
#include "syringe.h"
#include "terrain.h"
#include "terrainext.h"
#include "terrainext_init.h"
#include "terraintype.h"
#include "terraintypeext.h"


/**
 *  A fake class for implementing new member functions which allow
 *  access to the "this" pointer of the intended class.
 *
 *  @note: This must not contain a constructor or destructor!
 *  @note: All functions must be prefixed with "_" to prevent accidental virtualization.
 */
static DECLARE_EXTENDING_CLASS_AND_PAIR(TerrainClass)
{
public:
    void _AI();
};


/**
 *  Replacement for TerrainClass::AI.
 *
 *  @author: ZivDero
 */
void TerrainClassExt::_AI()
{
    ObjectClass::AI();

    if (Class->IsAnimated) {
        if (Fetch_Rate() == 0) {
            if (Probability_Of(Class->AnimationProbability)) {
                Set_Stage(0);
                Set_Rate(Class->AnimationRate);
            }
        }
    }

    if (StageClass::Graphic_Logic()) {

        /**
         *  If the terrain object is in the process of crumbling, then when at the
         *  last stage of the crumbling animation, delete the terrain object.
         */
        if (IsCrumbling && Fetch_Stage() == (((ShapeSet const*)Class->Get_Image_Data())->Get_Count()) - 1) {
            Delete_Me();
            return;
        }

        if (Class->IsTiberiumSpawn && Class->IsAnimated && Fetch_Stage() == (((ShapeSet const*)Class->Get_Image_Data())->Get_Count() / 2)) {
            Set_Stage(0);
            Set_Rate(0);
            Extension::Fetch(this)->Spread_Tiberium();
        }
    }

    if (IsOnFire) {
        if (abs(Scen->RandomNumber()) % 100 == 0) {
            CellClass& cellptr = Map[Get_Coord()];
            for (FacingType facing = FACING_FIRST; facing < FACING_COUNT; facing++) {
                TerrainClass* terrain = cellptr.Adjacent_Cell(facing).Cell_Terrain();
                if (terrain && !terrain->IsOnFire && Probability_Of2(Rule->TreeFlammability)) {
                    terrain->Catch_Fire();
                }
            }
        }
    }
}


/**
 *  Create a light source instances for terrain object.
 * 
 *  @author: CCHyper
 */
static LightSourceClass *Terrain_New_LightSource(TerrainClass *this_ptr)
{
    if (!this_ptr) {
        return nullptr;
    }
    
    TerrainClassExtension *terrainext;
    TerrainTypeClassExtension *terraintypeext;
    LightSourceClass *light;

    /**
     *  Fetch the extension instance.
     */
    terrainext = Extension::Fetch(this_ptr);
    terraintypeext = Extension::Fetch(this_ptr->Class);

    /**
     *  Create the light source object at the terrain coord.
     */
    light = new LightSourceClass(
                    this_ptr->Center_Coord(),
                    terraintypeext->LightVisibility,
                    terraintypeext->LightIntensity,
                    terraintypeext->LightRedTint,
                    terraintypeext->LightGreenTint,
                    terraintypeext->LightBlueTint
                );
    ASSERT(light != nullptr);

    return light;
}


/**
 *  #issue-452
 * 
 *  Create the light source object when the terrain is placed
 *  into the game world.
 * 
 *  @author: CCHyper
 */
DEFINE_HOOK(0x006409C3, _TerrainClass_Unlimbo_LightSource_Patch, 7)
{
    GET(TerrainClass *, this_ptr, EDI);

    TerrainTypeClass* terraintype = this_ptr->Class;

    /**
     *  Fetch the extension instances.
     */
    TerrainClassExtension* terrainext = Extension::Fetch(this_ptr);
    TerrainTypeClassExtension* terraintypeext = Extension::Fetch(terraintype);

    if (terraintypeext->IsLightEnabled && terraintypeext->LightIntensity > 0) {

        if (!terrainext->LightSource) {

            /**
             *  Create the light source object.
             */
            LightSourceClass* light = Terrain_New_LightSource(this_ptr);

            if (light) {
                terrainext->LightSource = light;

                /**
                 *  Enable the light source.
                 */
                terrainext->LightSource->Enable();
            }

        }

    }

function_return:
    return 0;
}


/**
 *  #issue-452
 * 
 *  Disable the light source object when the terrain object is destroyed.
 * 
 *  #NOTE: This patch is within and at the end of the RESULT_DESTROYED (4) branch
 *         returned from ObjectClass::Take_Damage().
 * 
 *  @author: CCHyper
 */
DEFINE_HOOK(0x0063F4D9, _TerrainClass_Take_Damage_LightSource_Patch, 6)
{
    GET(TerrainClass *, this_ptr, ESI);

    /**
     *  Fetch the extension instance.
     */
    TerrainClassExtension* terrainext = Extension::Fetch(this_ptr);
    if (terrainext->LightSource) {

        /**
         *  This terrain object was destroyed, disable the attached lighting.
         */
        terrainext->LightSource->Disable();
    }

    /**
     *  Stolen bytes/code
     */
    this_ptr->Detach_All(true);
    this_ptr->Delete_Me();

    /**
     *  Function return.
     */
    return 0x0063F4EF;
}


/**
 *  Aftermath: Draws terrain objects that have their own palette (ART.INI
 *  "Palette=") with it, lit like the cell they stand on. Tiberium spawning
 *  terrain is drawn by another branch, see the patch below. The shadow is
 *  drawn with the cell drawer as before.
 *
 *  @author: Aftermath
 */
DEFINE_HOOK(0x0063FB54, _TerrainClass_Draw_It_Custom_Palette_Patch, 7)
{
    GET(TerrainClass *, this_ptr, ESI);
    GET(CellClass *, cellptr, EDI);
    GET(int, tile_brightness, EAX);

    ConvertClass *drawer = CustomPalette::Terrain_Converter(this_ptr->Class, cellptr->Drawer);
    if (drawer == nullptr) {
        return 0;
    }

    /**
     *  Stolen bytes: the brightness goes to [ESP+0x28], the converter to EDX.
     */
    R->Stack(0x28, tile_brightness);
    R->EDX(drawer);

    return 0x0063FB5B;
}


/**
 *  Aftermath: Same for Tiberium spawning terrain (SpawnsTiberium=yes), which
 *  the game draws with TiberiumDrawer. That is just another name for
 *  ObjectDrawer, a plain converter without cell or ion storm tint, so the
 *  custom palette gets a plain converter too. The brightness still comes from
 *  the cell.
 *
 *  @author: Aftermath
 */
DEFINE_HOOK(0x0063FB2E, _TerrainClass_Draw_It_Tiberium_Custom_Palette_Patch, 6)
{
    GET(TerrainClass *, this_ptr, ESI);

    const TerrainTypeClassExtension *typeext = Extension::Fetch(this_ptr->Class);
    ConvertClass *drawer = CustomPalette::Plain_Converter(typeext->PaletteName.c_str());
    if (drawer == nullptr) {
        return 0;
    }

    R->EDX(drawer);

    return 0x0063FB34;
}


/**
 *  Main function for patching the hooks.
 */
void TerrainClassExtension_Hooks()
{
    /**
     *  Initialises the extended class.
     */
    TerrainClassExtension_Init();

    Patch_Jump(0x0063FFB0, &TerrainClassExt::_AI);
}

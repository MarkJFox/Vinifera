/*******************************************************************************
/*                 O P E N  S O U R C E  --  V I N I F E R A                  **
/*******************************************************************************
 *  @brief  Extended UnitClass class.
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 *  Copyright (c) 2020-2026 Vinifera contributors
 ******************************************************************************/

#pragma once

#include "building.h"
#include "detach_listener.h"
#include "footext.h"
#include "unit.h"


class DECLSPEC_UUID(UUID_UNIT_EXTENSION)
UnitClassExtension final : public FootClassExtension,
                           public Vinifera::Detach::Listener<BuildingClass>
{
    public:
        /**
         *  IPersist
         */
        IFACEMETHOD(GetClassID)(CLSID *pClassID);

        /**
         *  IPersistStream
         */
        IFACEMETHOD(Load)(IStream *pStm);
        IFACEMETHOD(Save)(IStream *pStm, BOOL fClearDirty);

    public:
        UnitClassExtension(const UnitClass *this_ptr = nullptr);
        UnitClassExtension(const NoInitClass &noinit);
        virtual ~UnitClassExtension();

        virtual int Get_Object_Size() const override;
        virtual void Object_CRC(CRCEngine &crc) const override;

        void On_Detach(BuildingClass *target, bool all) override;

        virtual UnitClass *This() const override { return reinterpret_cast<UnitClass *>(FootClassExtension::This()); }
        virtual const UnitClass *This_Const() const override { return reinterpret_cast<const UnitClass *>(FootClassExtension::This_Const()); }
        virtual RTTIType Fetch_RTTI() const override { return RTTI_UNIT; }

        void Dock_Wait_AI();
        static bool Has_Ready_Dock(const UnitClass *unit);
        static void Player_Order(TechnoClass *techno, MissionType mission);

    public:
        /**
        *  #issue-203
        *
        *  The building that this unit last docked with.
        *  Used by harvesters for considering the distance to their last refinery
        *  when picking a tiberium cell to harvest from.
        */
        BuildingClass *LastDockedBuilding;

        /**
         *  Aftermath: The harvester stopped (guard) because its house had no
         *  dock left. It resumes harvesting once a finished dock exists again.
         *  Any other order clears this.
         */
        bool IsWaitingForDock;

        /**
         *  Aftermath: The last order of this harvester came from its player
         *  (network event), so it must not resume harvesting on its own. Ends
         *  as soon as the harvester is harvesting again.
         */
        bool IsPlayerOrdered;

        /**
         *  Aftermath: The leftover fraction (in 1/100 leptons) of the sinking
         *  movement per axis when SinkingSpeed= slows sinking down.
         */
        int SinkRemainder[3];
};

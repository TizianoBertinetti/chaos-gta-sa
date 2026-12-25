#include "util/EffectBase.h"
#include "util/GenericUtil.h"
#include "util/Teleportation.h"

#include <algorithm>
#include <deque>
#include <vector>

#include <ePedBones.h>

class ItsRewindTimeEffect : public EffectBase
{
    struct RewindData
    {
        CVector location;
        float   playerHealth;
        int     currArea;

        bool     wasInVehicle;
        float    vehicleHealth;
        CVector  moveSpeed;
        CVector  turnSpeed;
        RwMatrix matrix;
    };

    int                    wait              = 0;
    int                    startStoring      = 0;
    bool                   isTeleportingBack = false;
    unsigned int           currentRewindID   = 0;
    std::deque<RewindData> rewindDataList    = {};

    struct SavedCollision
    {
        CPhysical *entity;
        bool       collidable;
        bool       canBeCollidedWith;
    };
    std::vector<SavedCollision> savedCollisions = {};

    void
    DisableCollision (CPhysical *entity)
    {
        bool known = std::any_of (savedCollisions.begin (),
                                  savedCollisions.end (),
                                  [entity] (const SavedCollision &saved)
                                  { return saved.entity == entity; });
        if (!known)
        {
            savedCollisions.push_back ({ entity, (bool) entity->bCollidable,
                                         (bool) entity->bCanBeCollidedWith });
        }

        entity->bCollidable        = false;
        entity->bCanBeCollidedWith = false;
    }

    void
    RestoreCollisions ()
    {
        for (auto &saved : savedCollisions)
        {
            bool exists
                = saved.entity == FindPlayerPed ()
                  || IsVehiclePointerValid ((CVehicle *) saved.entity);
            if (!exists) continue;

            saved.entity->bCollidable        = saved.collidable;
            saved.entity->bCanBeCollidedWith = saved.canBeCollidedWith;
        }

        savedCollisions.clear ();
    }

public:
    void
    OnStart (EffectInstance *inst) override
    {
        wait         = inst->Random (1000 * 5, 1000 * 10);
        startStoring = inst->Random (1000, 1000 * 3);

        isTeleportingBack = false;
        currentRewindID   = 0;
        rewindDataList.clear ();
        savedCollisions.clear ();
    }

    void
    OnEnd (EffectInstance *inst) override
    {
        RestoreCollisions ();
    }

    void
    OnTick (EffectInstance *inst) override
    {
        wait -= (int) GenericUtil::CalculateTick ();
        if (wait > 0)
        {
            if (wait <= startStoring) StoreLocationData ();

            return;
        }

        TeleportToNextLocation ();

        if (!isTeleportingBack)
        {
            wait         = inst->Random (1000 * 5, 1000 * 10);
            startStoring = inst->Random (1000, 1000 * 3);

            RestoreCollisions ();
        }
    }

    void
    TeleportToNextLocation ()
    {
        if (rewindDataList.empty ()) return;

        isTeleportingBack = true;

        RewindData rewindData = rewindDataList[currentRewindID];

        CGame::currArea = rewindData.currArea;

        CVehicle *vehicle = FindPlayerVehicle (-1, false);
        if (vehicle && rewindData.wasInVehicle)
        {
            vehicle->m_fHealth   = rewindData.vehicleHealth;
            vehicle->m_nAreaCode = rewindData.currArea;
            vehicle->SetPosn (rewindData.location);
            vehicle->m_vecMoveSpeed = rewindData.moveSpeed;
            vehicle->m_vecTurnSpeed = rewindData.turnSpeed;

            CallMethod<0x59AD20, CMatrix *, RwMatrix *> (&vehicle->GetMatrix (),
                                                         &rewindData.matrix);

            DisableCollision (vehicle);
        }

        CPlayerPed *player = FindPlayerPed ();
        if (player)
        {
            player->m_fHealth   = rewindData.playerHealth;
            player->m_nAreaCode = rewindData.currArea;

            if (!vehicle)
            {
                player->SetPosn (rewindData.location);
                player->m_vecMoveSpeed = rewindData.moveSpeed;
                player->m_vecTurnSpeed = rewindData.turnSpeed;
            }

            DisableCollision (player);
        }

        currentRewindID += 3;
        if (currentRewindID >= rewindDataList.size ())
        {
            isTeleportingBack = false;
            currentRewindID   = 0;
            rewindDataList.clear ();
        }
    }

    void
    StoreLocationData ()
    {
        RewindData rewindData;

        rewindData.currArea = CGame::currArea;

        CVehicle *vehicle = FindPlayerVehicle (-1, false);
        if (vehicle)
        {
            rewindData.wasInVehicle  = true;
            rewindData.vehicleHealth = vehicle->m_fHealth;
            rewindData.location      = vehicle->GetPosition ();
            rewindData.moveSpeed     = vehicle->m_vecMoveSpeed;
            rewindData.turnSpeed     = vehicle->m_vecTurnSpeed;
            vehicle->GetMatrix ().CopyToRwMatrix (&rewindData.matrix);
        }

        CPlayerPed *player = FindPlayerPed ();
        if (player)
        {
            rewindData.playerHealth = player->m_fHealth;

            if (!vehicle)
            {
                rewindData.wasInVehicle = false;
                rewindData.location     = player->GetPosition ();
                rewindData.moveSpeed    = player->m_vecMoveSpeed;
                rewindData.turnSpeed    = player->m_vecTurnSpeed;
            }
        }

        rewindDataList.push_front (rewindData);
    }
};

DEFINE_EFFECT (ItsRewindTimeEffect, "effect_its_rewind_time", 0);

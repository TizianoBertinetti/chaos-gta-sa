#include "util/EffectBase.h"
#include "util/EffectInstance.h"
#include "util/GameUtil.h"

class SpawnVehicleEffect : public EffectBase
{
public:
    bool
    CanActivate () override
    {
        CPlayerPed *player = FindPlayerPed ();

        return player && !player->m_nAreaCode;
    }

    void
    OnStart (EffectInstance *instance)
    {
        instance->SetIsOneTimeEffect ();
    }

    void
    OnTick (EffectInstance *inst)
    {
        if (!CanActivate ()) return;

        CPlayerPed *player = FindPlayerPed ();
        CVector     position
            = player->TransformFromObjectSpace (CVector (0.0f, 5.0f, 0.0f));

        CVehicle *vehicle = GameUtil::CreateVehicle (
            inst->GetCustomData ().value ("vehicleID", 400), position,
            player->m_fHeadingCurrent + 1.5707964f, true);

        if (vehicle) vehicle->bHasBeenOwnedByPlayer = true;

        inst->Disable ();
    }
};

DEFINE_EFFECT (SpawnVehicleEffect, "effect_spawn_vehicle", 0);

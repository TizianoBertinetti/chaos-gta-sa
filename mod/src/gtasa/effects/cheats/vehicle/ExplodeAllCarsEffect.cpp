#include "util/EffectBase.h"
#include "util/GameUtil.h"

class ExplodeAllCarsEffect : public EffectBase
{
public:
    bool
    CanActivate () override
    {
        return GameUtil::IsPlayerSafe ();
    }

    void
    OnStart (EffectInstance *inst) override
    {
        inst->SetIsOneTimeEffect ();
    }

    void
    OnTick (EffectInstance *inst) override
    {
        if (!CanActivate ()) return;

        for (CVehicle *vehicle : CPools::ms_pVehiclePool)
        {
            vehicle->bExplosionProof = false;
            vehicle->BlowUpCar (nullptr, false);
        }

        inst->Disable ();
    }
};

DEFINE_EFFECT (ExplodeAllCarsEffect, "effect_explode_all_cars", 0);
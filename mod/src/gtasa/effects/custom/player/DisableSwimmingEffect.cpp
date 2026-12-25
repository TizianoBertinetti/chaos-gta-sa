// Effect created by gromcheck

#include "util/ControlsLock.h"
#include "util/EffectBase.h"

class DisableSwimmingEffect : public EffectBase
{
    ControlsLock controls;

public:
    void
    OnEnd (EffectInstance *inst) override
    {
        controls.Set (false);
    }

    void
    OnTick (EffectInstance *inst) override
    {
        CPlayerPed *player = FindPlayerPed ();
        if (!player) return;

        controls.Set (!FindPlayerVehicle (-1, false)
                      && player->m_pIntelligence->GetTaskSwim ());
    }
};

DEFINE_EFFECT (DisableSwimmingEffect, "effect_disable_swimming",
               GROUP_CONTROLS);
// Effect created by gromcheck

#include "util/ControlsLock.h"
#include "util/EffectBase.h"
#include "util/GenericUtil.h"

// TODO: Maybe disable in Amphibious Assault and
// The Da Nang Thang missions?

class SwimLikeTommyEffect : public EffectBase
{
    int          wait = 0;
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

        bool cond = !FindPlayerVehicle (-1, false)
                    && player->m_pIntelligence->GetTaskSwim ();

        controls.Set (cond);

        if (cond) DrainPlayerHealth (player);
    }

    void
    DrainPlayerHealth (CPlayerPed *player)
    {
        wait -= (int) GenericUtil::CalculateTick ();
        if (wait > 0) return;

        player->m_fHealth -= player->m_fMaxHealth * 0.01f;
        player->m_fHealth = std::max (0.0f, player->m_fHealth);

        wait = 50;
    }
};

DEFINE_EFFECT (SwimLikeTommyEffect, "effect_swim_like_tommy",
               GROUP_HEALTH | GROUP_CONTROLS);
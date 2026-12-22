#include "util/EffectBase.h"
#include "util/GenericUtil.h"

// Un matecito: CJ se va recuperando solo
class MateEffect : public EffectBase
{
public:
    void
    OnTick (EffectInstance *inst) override
    {
        CPlayerPed *player = FindPlayerPed ();
        if (!player || !player->IsAlive ()) return;

        float dt = float (GenericUtil::CalculateTick ());

        // 8 de vida por segundo
        player->m_fHealth
            = std::min (player->m_fMaxHealth, player->m_fHealth + dt * 0.008f);
    }
};

DEFINE_EFFECT (MateEffect, "effect_mate", GROUP_HEALTH);

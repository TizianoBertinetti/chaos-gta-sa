#include "util/EffectBase.h"
#include "util/GenericUtil.h"

#include <CPlayerInfo.h>

// La plata pierde valor: cada segundo se esfuma un porcentaje de lo que tenga CJ
class InflacionEffect : public EffectBase
{
    int timer = 0;

public:
    void
    OnStart (EffectInstance *inst) override
    {
        timer = 0;
    }

    void
    OnTick (EffectInstance *inst) override
    {
        CPlayerPed *player = FindPlayerPed ();
        if (!player) return;

        CPlayerInfo *playerInfo = player->GetPlayerInfoForThisPlayerPed ();
        if (!playerInfo) return;

        timer += int (GenericUtil::CalculateTick ());
        if (timer < 1000) return;
        timer -= 1000;

        int money = playerInfo->m_nMoney;
        if (money <= 0) return;

        int lost = std::max (1, money / 50); // 2% por segundo
        playerInfo->m_nMoney = std::max (0, money - lost);
    }
};

DEFINE_EFFECT (InflacionEffect, "effect_inflacion", 0);

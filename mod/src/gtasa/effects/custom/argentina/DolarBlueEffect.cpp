#include "util/EffectBase.h"

#include <CPlayerInfo.h>

// El dolar blue sube o baja: la plata de CJ se duplica o se parte a la mitad
class DolarBlueEffect : public EffectBase
{
public:
    void
    OnStart (EffectInstance *inst) override
    {
        inst->SetIsOneTimeEffect ();
    }

    void
    OnTick (EffectInstance *inst) override
    {
        CPlayerPed *player = FindPlayerPed ();
        if (!player) return;

        CPlayerInfo *playerInfo = player->GetPlayerInfoForThisPlayerPed ();
        if (!playerInfo) return;

        long long money = std::max (0, playerInfo->m_nMoney);
        if (inst->Random (0, 99) < 50)
            money = std::min (money * 2, 99999999ll);
        else
            money /= 2;

        playerInfo->m_nMoney = (int) money;
        inst->Disable ();
    }
};

DEFINE_EFFECT (DolarBlueEffect, "effect_dolar_blue", 0);

#include "util/EffectBase.h"
#include "util/GenericUtil.h"

#include <CFireManager.h>

// Piquete: cubiertas quemadas cruzadas en el camino, siempre un poco adelante de CJ
class PiqueteEffect : public EffectBase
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
        if (!player || player->m_nAreaCode || !GameUtil::IsPlayerSafe ())
            return;

        timer += int (GenericUtil::CalculateTick ());
        if (timer < 2500) return;
        timer -= 2500;

        float distance = inst->Random (18.0f, 26.0f);
        for (float side = -4.5f; side <= 4.5f; side += 3.0f)
        {
            CVector p = player->TransformFromObjectSpace (
                CVector (side, distance, 0.0f));
            p.z = CWorld::FindGroundZForCoord (p.x, p.y);
            gFireManager.StartFire (p, 1.0f, 0, nullptr, 9000, 0, 1);
        }
    }
};

DEFINE_EFFECT (PiqueteEffect, "effect_piquete", 0);

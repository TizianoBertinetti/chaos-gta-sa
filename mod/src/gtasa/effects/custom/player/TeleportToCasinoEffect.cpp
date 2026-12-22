#include "util/EffectBase.h"
#include "util/Teleportation.h"

class TeleportToCasinoEffect : public EffectBase
{
public:
    bool
    CanActivate () override
    {
        return Teleportation::CanTeleport ();
    }

    void
    OnStart (EffectInstance *inst) override
    {
        inst->SetIsOneTimeEffect ();
    }

    void
    OnTick (EffectInstance *inst) override
    {
        if (!CanActivate ())
        {
            inst->ResetTimer ();
            return;
        }

        CPlayerPed *player = FindPlayerPed ();
        if (player)
        {
            // Coordenadas de The Four Dragons Casino y el Interior 10
            CVector fakeLocation = { 2016.2699f, 1017.779f, 996.875f };
            Teleportation::Teleport (fakeLocation, 10);
            
            inst->Disable ();
        }
    }
};

DEFINE_EFFECT (TeleportToCasinoEffect, "effect_ir_con_repolz", GROUP_TELEPORT);

#include "util/EffectBase.h"
#include "util/GameUtil.h"

#include <extensions/ScriptCommands.h>

using namespace plugin;

// Aparece un colectivo y CJ es el chofer
class ColectivoEffect : public EffectBase
{
public:
    bool
    CanActivate () override
    {
        CPlayerPed *player = FindPlayerPed ();

        return player && !player->m_nAreaCode;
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

        CPlayerPed *player = FindPlayerPed ();
        CVector     position
            = player->TransformFromObjectSpace (CVector (0.0f, 6.0f, 0.0f));

        CVehicle *bus = GameUtil::CreateVehicle (431, position,
                                                 player->m_fHeadingCurrent
                                                     + 1.5707964f,
                                                 true);
        if (bus)
        {
            bus->bHasBeenOwnedByPlayer = true;
            Command<eScriptCommands::COMMAND_WARP_CHAR_INTO_CAR> (player, bus);
            Command<eScriptCommands::COMMAND_RESTORE_CAMERA_JUMPCUT> ();
        }

        inst->Disable ();
    }
};

DEFINE_EFFECT (ColectivoEffect, "effect_colectivo", 0);

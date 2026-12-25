#pragma once

#include <CPad.h>
#include <CPlayerPed.h>
#include <common.h>

/// Bloqueo de los controles que puso un efecto. Solo suelta el suyo: una
/// mision o una cinematica pueden tener los controles bloqueados por su cuenta.
class ControlsLock
{
    bool locked = false;

public:
    void
    Set (bool lock)
    {
        if (!lock && !locked) return;

        CPlayerPed *player = FindPlayerPed ();
        CPad       *pad    = player ? player->GetPadFromPlayer () : nullptr;
        if (!pad) return;

        pad->DisablePlayerControls = lock;
        locked                     = lock;
    }
};

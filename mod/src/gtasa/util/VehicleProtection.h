#pragma once

#include <CPools.h>
#include <CVehicle.h>
#include <common.h>

#include <map>

/// Vuelve indestructibles a los vehiculos y despues los deja como estaban.
class VehicleProtection
{
    struct Flags
    {
        bool invulnerable, bullet, collision, explosion, fire, melee;
    };

    std::map<CVehicle *, Flags> saved;

    static void
    Apply (CVehicle *vehicle, const Flags &flags)
    {
        vehicle->bInvulnerable   = flags.invulnerable;
        vehicle->bBulletProof    = flags.bullet;
        vehicle->bCollisionProof = flags.collision;
        vehicle->bExplosionProof = flags.explosion;
        vehicle->bFireProof      = flags.fire;
        vehicle->bMeleeProof     = flags.melee;
    }

public:
    void
    Protect (CVehicle *vehicle)
    {
        // Si ya lo es, lo protegimos antes o es de una mision
        if (vehicle->bInvulnerable) return;

        saved[vehicle]
            = { (bool) vehicle->bInvulnerable,   (bool) vehicle->bBulletProof,
                (bool) vehicle->bCollisionProof, (bool) vehicle->bExplosionProof,
                (bool) vehicle->bFireProof,      (bool) vehicle->bMeleeProof };

        Apply (vehicle, { true, true, true, true, true, true });
    }

    void
    Restore ()
    {
        for (auto &[vehicle, flags] : saved)
        {
            if (IsVehiclePointerValid (vehicle)) Apply (vehicle, flags);
        }

        saved.clear ();
    }
};

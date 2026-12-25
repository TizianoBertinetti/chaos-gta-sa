#include "util/Config.h"
#include "util/EffectBase.h"
#include "util/GenericUtil.h"

class VehicleOneHitKOEffect : public EffectBase
{
    // Por referencia del pool: las direcciones se reusan
    static inline std::map<int, float> vehicleHealthMap = {};

public:
    void
    OnStart (EffectInstance *inst) override
    {
        vehicleHealthMap.clear ();
    }

    void
    OnTick (EffectInstance *inst) override
    {
        bool shouldExplode
            = CONFIG ("Effects.VehicleOneHitKO.ExplodeVehicles", false);

        for (auto vehicle : CPools::ms_pVehiclePool)
        {
            int ref = CPools::GetVehicleRef (vehicle);

            if (!vehicleHealthMap.contains (ref)
                && vehicle->m_nStatus != STATUS_WRECKED
                && vehicle->CanBeDriven () && vehicle->m_fHealth > 0.0f)
            {
                vehicleHealthMap[ref] = vehicle->m_fHealth;
            }

            if (vehicleHealthMap.contains (ref)
                && vehicle->m_fHealth < vehicleHealthMap[ref])
            {
                if (shouldExplode)
                {
                    vehicle->bExplosionProof = false;
                    vehicle->BlowUpCar (nullptr, false);
                }
                else
                {
                    vehicle->m_fHealth = 0.0f;
                }

                vehicleHealthMap.erase (ref);
            }
        }
    }
};

DEFINE_EFFECT (VehicleOneHitKOEffect, "effect_vehicle_one_hit_ko", 0);
#include "util/Config.h"
#include "util/EffectBase.h"

using namespace plugin;

class YourCarFloatsAwayWhenHitEffect : public EffectBase
{
    static inline ThiscallEvent<
        AddressList<0x54BDB2, H_CALL, 0x54BF78, H_CALL, 0x54C23A, H_CALL,
                    0x54C435, H_CALL, 0x54D17E, H_CALL, 0x54D27E, H_CALL,
                    0x54D3FE, H_CALL, 0x54D4D2, H_CALL>,
        PRIORITY_AFTER,
        ArgPick<ArgTypes<CPhysical *, CPhysical *, int, float *, int>, 0, 1, 2,
                3, 4>,
        void (CPhysical *, CPhysical *, int, float *, int)>
        applyCollisionEvent;

    static inline bool      collisionHappened = false;
    static inline CVehicle *floatingVehicle   = nullptr;

public:
    void
    OnStart (EffectInstance *inst) override
    {
        collisionHappened = false;
        floatingVehicle   = nullptr;

        applyCollisionEvent += ApplyCollision;
    }

    void
    OnEnd (EffectInstance *inst) override
    {
        applyCollisionEvent -= ApplyCollision;

        // El que choco, aunque el jugador ya se haya bajado
        if (floatingVehicle && IsVehiclePointerValid (floatingVehicle))
        {
            floatingVehicle->bApplyGravity = true;
        }
        floatingVehicle = nullptr;
    }

    void
    OnTick (EffectInstance *inst) override
    {
        if (!collisionHappened) return;

        applyCollisionEvent -= ApplyCollision;
        collisionHappened = false;

        if (CONFIG_CC_ENABLED) return;

        inst->SetDuration (std::min (inst->GetEffectRemaining (), 1000 * 30));
    }

    static void
    ApplyCollision (CPhysical *thisEntity, CPhysical *otherEntity, int a3,
                    float *a4, int a5)
    {
        if (thisEntity->m_nType != ENTITY_TYPE_VEHICLE
            || otherEntity->m_nType != ENTITY_TYPE_VEHICLE)
        {
            return;
        }

        CVehicle *playerVehicle = FindPlayerVehicle (-1, false);
        if (!playerVehicle) return;

        if (playerVehicle == thisEntity || playerVehicle == otherEntity)
        {
            playerVehicle->bApplyGravity = false;
            collisionHappened            = true;
            floatingVehicle              = playerVehicle;
        }
    }
};

DEFINE_EFFECT (YourCarFloatsAwayWhenHitEffect,
               "effect_your_car_floats_away_when_hit", 0);
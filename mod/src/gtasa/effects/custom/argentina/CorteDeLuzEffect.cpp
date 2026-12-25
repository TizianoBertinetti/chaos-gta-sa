#include "util/EffectBase.h"

#include <CClock.h>
#include <CWeather.h>

// Apagon: noche cerrada y niebla mientras dura
class CorteDeLuzEffect : public EffectBase
{
    int hours   = 12;
    int minutes = 0;

public:
    void
    OnStart (EffectInstance *inst) override
    {
        hours   = CClock::ms_nGameClockHours;
        minutes = CClock::ms_nGameClockMinutes;
    }

    void
    OnEnd (EffectInstance *inst) override
    {
        CClock::ms_nGameClockHours   = hours;
        CClock::ms_nGameClockMinutes = minutes;
        CClock::ms_nGameClockSeconds = 0;

        CWeather::ReleaseWeather ();
    }

    void
    OnTick (EffectInstance *inst) override
    {
        CClock::ms_nGameClockHours   = 1;
        CClock::ms_nGameClockMinutes = 0;
        CClock::ms_nGameClockSeconds = 0;

        CWeather::ForceWeatherNow (WEATHER_FOGGY_SF);
    }
};

DEFINE_EFFECT (CorteDeLuzEffect, "effect_corte_de_luz",
               GROUP_TIME | GROUP_WEATHER);

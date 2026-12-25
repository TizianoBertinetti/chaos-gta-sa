#pragma once

#include "util/EffectBase.h"

class OneTimeEffect : public EffectBase
{
public:
    bool
    IsOneTime () const override
    {
        return true;
    }

    virtual void
    OnTick (EffectInstance *instance) final
    {
        instance->Disable ();
        instance->SetIsOneTimeEffect ();
    }
};

#pragma once

#include "util/GenericUtil.h"

#include <CTheScripts.h>

#include <string>

/// Vehiculos que no se pueden agrandar ni girar: hay misiones que dependen de
/// su forma (enganchar un acoplado, levantar cajas).
class MissionVehicles
{
    static inline bool isOnTruckingMission = false;
    static inline bool isOnForkliftMission = false;

public:
    static void
    Update ()
    {
        isOnTruckingMission = false;
        isOnForkliftMission = false;

        for (auto i = CTheScripts::pActiveScripts; i; i = i->m_pNext)
        {
            if (!i->m_bIsMission || !i->m_bIsActive) continue;

            std::string missionName
                = GenericUtil::ToUpper (std::string (i->m_szName));

            if (missionName == "CAT3" || missionName == "TRUCK"
                || missionName == "TORENO2")
            {
                isOnTruckingMission = true;
            }

            if (missionName == "RYDER2") isOnForkliftMission = true;
        }
    }

    static bool
    MustKeepShape (int modelId)
    {
        switch (modelId)
        {
            case 403: // Linerunner
            case 514: // Tanker
            case 515: // Roadtrain
            case 584: // Trailer (Tanker Commander)
            case 435: // Trailer 1
            case 450: // Trailer 2
            case 591: // Trailer 3
                return isOnTruckingMission;

            case 530: // Forklift
                return isOnForkliftMission;

            default: return false;
        }
    }
};

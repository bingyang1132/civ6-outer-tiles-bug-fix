#pragma once
#include "PlotEffects.h"

namespace plotfix {

struct EngineSwitches {
    bool patronageCost, specialistCount, capturedCity, effectStacking, farResource, greatWorkEffects, adjacencyRefresh,
        pillagedDistrict, tourismScaling, pillagedPurchase;
};

EngineSwitches InstallEngineFixes(const EffectsHost& host, const EngineSwitches& want, int maxRing);
const EngineSwitches& GetEngineState();
void ForgetDefinitions();
bool EngineHooked();

struct EngineStats {
    long long flushes, rounds, asked, frozen;
    double adjacencyMs;
    long long farScans, farFound;
    long long worksAttached, worksDetached, worksLeft;
    long long repairs, putBack, leftAlone;
};
EngineStats GetEngineStats();

}

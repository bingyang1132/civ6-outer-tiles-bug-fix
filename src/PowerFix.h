#pragma once
#include "PlotEffects.h"

namespace plotfix {

bool InstallPowerFix(const EffectsHost& host, bool want);
bool PowerOn();

struct PowerScope { PowerScope(); ~PowerScope(); };

struct PowerStats { long long asked, scans, topUps, passes, settled; double ms, maxMs; };
PowerStats GetPowerStats();

}

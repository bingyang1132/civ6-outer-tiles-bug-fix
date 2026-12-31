#pragma once
#include "PlotEffects.h"

namespace plotfix {

bool InstallPercentFixes(const EffectsHost& host, bool want);
bool PercentsOn();

bool InstallRepair(const EffectsHost& host);
struct RepairStats { long long loads, effects, repaired, unexplained; int most; };
RepairStats GetRepairStats();

}

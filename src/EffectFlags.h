#pragma once
#include "PlotEffects.h"

namespace plotfix {
bool InstallEffectFlags(const EffectsHost& host);
bool SharedEffectsOn();
void EffectFlagsTurnStart();
void ForgetEffectFlags();
struct FlagStats { long long removals, scanned, resolved, reapplied, entriesTaken, repaired, repairSkipped, rebuilds, entriesBack, yieldsBack, limited; double removeUs, maxUs, repairMs; };
FlagStats GetFlagStats();
void DescribeShared();
void DescribeLists();
}

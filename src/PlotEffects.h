#pragma once
#include <stddef.h>
#include <stdint.h>

namespace plotfix {

struct EffectsHost {
    unsigned char* base;
    size_t size;
    bool (*hook)(void* target, void* detour, void** original);
    void (*log)(const char* text);
    bool (*patch)(void* site, const void* bytes, size_t size);
    bool (*unpatch)(void* site);
};
struct EffectsWanted { bool ownerChange, plotRefresh, annexSingle, resourceCount, monopoly, greatPersonOverflow; };
struct EffectsState { bool ownerChange, plotRefresh, annexSingle, resourceCount, monopoly, greatPersonOverflow, marker, anyHook; };

struct OtherFixes { bool tourismOverflow, farTourism, farAppeal; };
EffectsState InstallPlotEffects(const EffectsHost& host, const EffectsWanted& want, int version, const OtherFixes& others);

struct RefreshStats { long long flushes, plots, requirements, rebuilt, reopened; double lastMs, maxMs, totalMs; };
RefreshStats GetRefreshStats();
void RefreshPlotNow(void* plot);
void WriteMarkerRows(void* databaseConnection);

}

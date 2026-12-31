#include <algorithm>
#include "EngineFixes.h"
#include "PowerFix.h"
#include "GameCode.h"
#include "PowerPatterns.h"

namespace plotfix {
namespace {

const CodeRef kCodeTurnActivate = {"TurnActivate", 0x3442f0, ""};
bool g_powerOn = false;
PowerStats g_stats{};
int g_depth = 0;
unsigned long long g_changed = 0;
unsigned long long g_starting = 0;
bool g_topUp = false, g_flushing = false, g_quiet = false;

const size_t kCityPower = 0x1848, kCityPowerVariable = 0x1838, kCityBuildQueueOwner = 0x1e8;
struct Burned { int amount, resource, fuel, unused; short player, kind; int city, x, y; };

P PlayerOf(int id) { return id < 0 || id > 62 ? nullptr : Fn<P(__fastcall*)(int)>(kCodeEditPlayer)(id); }
template <typename F> void Cities(P player, F&& f) {
    P cities = At<P>(player, 0x6d0);
    for (P* node = cities ? At<P*>(cities, 0xd0) : nullptr; node; node = reinterpret_cast<P*>(node[2]))
        if (node[0] && !f(node[0])) return;
}
bool Powered(P city) { return Fn<char(__fastcall*)(P)>(kCodeIsPowered)(city + kCityPower) != 0; }
bool AnyUnpowered(P player) {
    bool found = false;
    Cities(player, [&](P city) { found = !Powered(city); return !found; });
    return found;
}
bool Ready() { P game = Game(); return game && !At<char>(game, 0x2a6) && At<P>(game, 0x280); }
void Mark(int player) {
    if (player >= 0 && player < 63 && Ready()) { ++g_stats.asked; g_changed |= 1ull << player; }
}

void(__fastcall* g_supplement)(P);
void(__fastcall* g_recalculate)(P);
void(__fastcall* g_reset)(P);
int*(__fastcall* g_convert)(P, int*, P, P, int*, int, int*);

void TopUp(int id) {
    P player = PlayerOf(id);
    if (!player || !At<P>(player, 0x700) || !Fn<char(__fastcall*)(P)>(kCodeIsMajor)(player)) return;
    ++g_stats.scans;
    if (!AnyUnpowered(player)) return;
    ++g_stats.topUps;

    for (int pass = 0; pass < 16; ++pass) {
        g_changed &= ~(1ull << id);
        ++g_stats.passes;
        g_topUp = true;
        g_supplement(At<P>(player, 0x700));
        g_topUp = false;
        if (!(g_changed >> id & 1) || !AnyUnpowered(player)) break;
    }
}
void Flush() {
    if (g_flushing || !g_changed || !Ready()) return;
    LARGE_INTEGER frequency, start, end;
    QueryPerformanceFrequency(&frequency);
    QueryPerformanceCounter(&start);
    g_flushing = true;
    for (int round = 0; round < 4 && (g_changed & ~g_starting); ++round)
        for (int id = 0; id < 63; ++id)
            if ((g_changed & ~g_starting) >> id & 1) {
                g_changed &= ~(1ull << id);
                TopUp(id);
            }
    g_changed = 0;
    g_flushing = false;
    QueryPerformanceCounter(&end);
    const double ms = (end.QuadPart - start.QuadPart) * 1e3 / frequency.QuadPart;
    g_stats.ms += ms;
    g_stats.maxMs = (std::max)(g_stats.maxMs, ms);
}
void Recalculate(P city) {
    if (city && Ready()) Fn<void(__fastcall*)(P)>(kCodeRecalculate)(Fn<P(__fastcall*)(P)>(kCodeEditVariable)(city + kCityPowerVariable));
}

void __fastcall DetourRecalculate(P power) {
    PowerScope scope;
    g_recalculate(power);
    if (g_powerOn && !g_quiet && At<P>(power, 0)) Mark(At<int>(At<P>(power, 0), 0xd8));
}

unsigned long long(__fastcall* g_buildingDone)(P, P, void*);
unsigned long long __fastcall DetourBuildingDone(P queue, P definition, void* at) {
    PowerScope scope;
    const unsigned long long answer = g_buildingDone(queue, definition, at);
    if (g_powerOn) Recalculate(At<P>(queue, kCityBuildQueueOwner));
    return answer;
}
void(__fastcall* g_removeBuilding)(P, unsigned);
void __fastcall DetourRemoveBuilding(P buildings, unsigned type) {
    PowerScope scope;
    g_removeBuilding(buildings, type);
    if (g_powerOn) Recalculate(At<P>(buildings, 0));
}
void(__fastcall* g_pillageBuilding)(P, unsigned, unsigned char, char, int);
void __fastcall DetourPillageBuilding(P buildings, unsigned type, unsigned char pillaged, char force, int by) {
    PowerScope scope;
    g_pillageBuilding(buildings, type, pillaged, force, by);
    if (g_powerOn) Recalculate(At<P>(buildings, 0));
}

unsigned char(__fastcall* g_newFront)(P);
unsigned char __fastcall DetourNewFront(P queue) {
    PowerScope scope;
    const unsigned char answer = g_newFront(queue);
    if (g_powerOn) Recalculate(At<P>(queue, kCityBuildQueueOwner));
    return answer;
}

void(__fastcall* g_changeAmount)(P, int, unsigned, int);
void __fastcall DetourChangeAmount(P resources, int resource, unsigned owner, int change) {
    PowerScope scope;
    g_changeAmount(resources, resource, owner, change);
    if (g_powerOn && change > 0 && At<P>(resources, 0x360)) Mark(At<int>(At<P>(resources, 0x360), 0xd8));
}
int PowerPerUnit(int resource, P city) {
    P* list = Fn<P*(__fastcall*)()>(kCodeResourceDefs)();
    if (resource < 0 || resource >= (list[1] - list[0]) / 8) return 0;
    P use = Fn<P(__fastcall*)(void*, unsigned)>(kCodeTourismFind)(Fn<void*(__fastcall*)()>(kCodeConsumptionDefs)(), At<unsigned>(reinterpret_cast<P*>(list[0])[resource], 0x1c));
    if (!use) return 0;
    P player = PlayerOf(At<int>(city, 0xd8));
    P governor = player ? Fn<P(__fastcall*)(P, P)>(kCodeCityGovernor)(Fn<P(__fastcall*)(P)>(kCodeGovernors)(player), city) : nullptr;
    return (At<int>(use, 0x28) + (governor ? At<int>(governor, 0xcc) : 0)) * 256;
}

int LeftOver(P plantCity, const int* at, int resource) {
    long long left = 0;
    P power = plantCity + kCityPower;
    for (Burned* b = At<Burned*>(power, 0x80); b != At<Burned*>(power, 0x88); ++b) {
        if (b->resource != resource || b->x != at[0] || b->y != at[1] || (!b->fuel && !b->amount)) continue;
        struct { short player, kind; int id; } id{b->player, b->kind, b->city};
        P city = Fn<P(__fastcall*)(void*)>(kCodeGetCity)(&id);
        left += (city ? static_cast<long long>(b->fuel / 256) * PowerPerUnit(resource, city) : 0) - b->amount;
    }
    return static_cast<int>((std::max)(0ll, (std::min)(left, 0x3fffffffll)));
}
int* __fastcall DetourConvert(P resources, int* result, P city, P plantCity, int* at, int resource, int* left) {
    if (g_topUp && city == plantCity) *left = LeftOver(plantCity, at, resource);
    return g_convert(resources, result, city, plantCity, at, resource, left);
}
void __fastcall DetourReset(P power) { if (!g_topUp) g_reset(power); }

void(__fastcall* g_turnStart)(P);
void __fastcall DetourTurnStart(P player) {
    const int id = At<int>(player, 0xd8);
    const unsigned long long bit = g_powerOn && id >= 0 && id < 63 && Fn<char(__fastcall*)(P)>(kCodeIsMajor)(player) ? 1ull << id : 0;
    g_starting |= bit;
    g_turnStart(player);
    g_starting &= ~bit;
}
void __fastcall DetourSupplement(P resources) {
    P player = At<P>(resources, 0x360);
    const int id = player ? At<int>(player, 0xd8) : -1;
    if (!g_powerOn || id < 0 || id > 62 || !Fn<char(__fastcall*)(P)>(kCodeIsMajor)(player)) return g_supplement(resources);
    PowerScope scope;
    g_starting |= 1ull << id;
    g_supplement(resources);
    g_quiet = true;
    Cities(player, [](P city) {
        if (!Powered(city)) { ++g_stats.settled; Recalculate(city); }
        return true;
    });
    g_quiet = false;
    g_changed &= ~(1ull << id);
    g_starting &= ~(1ull << id);
}

bool Setup() {
    static const char kName[] = "PowerRefresh";
    static const CodeRef* const codes[] = {
        &kCodeRecalculate, &kCodeSupplement, &kCodeConvert, &kCodeResetPower, &kCodeIsPowered, &kCodeTemporaryPower, &kCodeGeneratedPower,
        &kCodeMaintenance, &kCodeTurnStart, &kCodeBuildingDone, &kCodeRemoveBuilding, &kCodePillageBuilding, &kCodeNewFront,
        &kCodeChangeAmount, &kCodeIsMajor, &kCodeResourceDefs, &kCodeConsumptionDefs, &kCodeTourismFind, &kCodeGovernors, &kCodeCityGovernor,
        &kCodeEditPlayer, &kCodeEditMap, &kCodeEditVariable, &kCodeGetCity};
    if (!AllMatch(kName, codes)) return false;

    if (!CommonCode() || !ReturnSite(kCodeSupplement, 0x67, kCodeResetPower) || !ReturnSite(kCodeSupplement, 0x3b9, kCodeConvert) ||
        !ReturnSite(kCodeSupplement, 0x4ae, kCodeConvert) || !ReturnSite(kCodeConvert, 0x1f1, kCodeGovernors) ||
        !ReturnSite(kCodeConvert, 0x1fc, kCodeCityGovernor) || !ReturnSite(kCodeConvert, 0x89, kCodeTourismFind) ||
        !ReturnSite(kCodeTemporaryPower, 0x1e1, kCodeGeneratedPower) || !ReturnSite(kCodeTemporaryPower, 0x1e9, kCodeRecalculate) ||
        !ReturnSite(kCodeTurnStart, 0x4d, kCodeTurnActivate)) {
        Log("%s: call sites differ - this fix is not installed", kName);
        return false;
    }
    return HookEffectScope(kName) && Hook(kName, kCodeRecalculate, Any(&DetourRecalculate), reinterpret_cast<void**>(&g_recalculate)) &&
           Hook(kName, kCodeSupplement, Any(&DetourSupplement), reinterpret_cast<void**>(&g_supplement)) &&
           Hook(kName, kCodeResetPower, Any(&DetourReset), reinterpret_cast<void**>(&g_reset)) &&
           Hook(kName, kCodeConvert, Any(&DetourConvert), reinterpret_cast<void**>(&g_convert)) &&
           Hook(kName, kCodeTurnStart, Any(&DetourTurnStart), reinterpret_cast<void**>(&g_turnStart)) &&
           Hook(kName, kCodeBuildingDone, Any(&DetourBuildingDone), reinterpret_cast<void**>(&g_buildingDone)) &&
           Hook(kName, kCodeRemoveBuilding, Any(&DetourRemoveBuilding), reinterpret_cast<void**>(&g_removeBuilding)) &&
           Hook(kName, kCodePillageBuilding, Any(&DetourPillageBuilding), reinterpret_cast<void**>(&g_pillageBuilding)) &&
           Hook(kName, kCodeNewFront, Any(&DetourNewFront), reinterpret_cast<void**>(&g_newFront)) &&
           Hook(kName, kCodeChangeAmount, Any(&DetourChangeAmount), reinterpret_cast<void**>(&g_changeAmount));
}

}

PowerScope::PowerScope() { ++g_depth; }
PowerScope::~PowerScope() { if (--g_depth == 0 && g_changed && g_powerOn) Flush(); }
bool InstallPowerFix(const EffectsHost& host, bool want) {
    g_host = host;
    g_changed = g_starting = 0;
    return g_powerOn = want && Setup();
}
bool PowerOn() { return g_powerOn; }
PowerStats GetPowerStats() { return g_stats; }

}

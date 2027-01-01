#include <stdlib.h>
#include <map>
#include <string>
#include "Exact.h"
#include "Fractions.h"
#include "PercentFixes.h"

namespace plotfix {
namespace {

const char kRepair[] = "percentages on load";
const int kMostLost = 256;
const int kPlayers = 64;
RepairStats g_stats{};

void Record() {
    P game = Game(), effects = game ? Fn<P(__fastcall*)(void*)>(kCodeEffects)(game) : nullptr;
    P system = effects ? At<P>(effects, 0) : nullptr;
    if (!system) return;
    std::map<std::pair<std::string, void*>, int> copies;
    P head = At<P>(system, 0x60);
    for (P node = At<P>(head, 0); node != head; node = Next(node)) {
        P modifier = At<P>(node, 0x28);
        if (!IsTable(modifier, kVtDynamicModifier) || At<char>(modifier, 0x130)) continue;
        P effect = At<P>(modifier, 0x1b8), definition = At<P>(modifier, 0x168);
        if (!effect || !definition || !IsStart(effect)) continue;
        const int limit = Slot<unsigned short(__fastcall*)(void*)>(definition, 0x40)(definition);
        for (Ref* subject = At<Ref*>(modifier, 0x188); subject != At<Ref*>(modifier, 0x190); ++subject) {
            if (!*subject) continue;
            if (limit && ++copies[{*Slot<const std::string*(__fastcall*)(void*)>(definition, 8)(definition), subject->get()}] > limit) continue;
            Slot<char(__fastcall*)(void*, Ref*, int)>(effect, 0x28)(effect, subject, At<int>(modifier, 0xe8));
            ++g_stats.effects;
        }
    }
}
void PutRight(P owner, bool player) {
    for (const Place* place : g_repair.places) {
        if (place->ofPlayer != player) continue;
        const Span list = place->find(owner);
        for (unsigned i = 0; i < list.count; ++i) {
            const auto found = g_repair.sum.find(&list.data[i]);
            const int halves = found == g_repair.sum.end() ? 0 : static_cast<int>(found->second), value = list.data[i] - place->base;
            const long long lost = static_cast<long long>(StoredHalves(halves)) - value;
            if (!lost) continue;
            if (lost < -place->off || lost > (place->off ? place->off : kMostLost) || g_repair.odd.count(&list.data[i])) {
                ++g_stats.unexplained;

                if (place->percents && ((Halves(value) ^ halves) & 1)) list.data[i] = place->base + StoredHalves(NearestHalves(value, halves));
                continue;
            }
            list.data[i] += static_cast<int>(lost);
            ++g_stats.repaired;
            if (abs(lost) > g_stats.most) g_stats.most = static_cast<int>(abs(lost));
        }
    }
}
void RepairPercents() {
    const long long repaired = g_stats.repaired, unexplained = g_stats.unexplained;
    g_stats.most = 0;
    g_repair.sum.clear(), g_repair.odd.clear();
    ForgetCities();
    g_repair.recording = true;
    Record();
    g_repair.recording = false;
    CitiesCounted();
    for (int id = 0; id < kPlayers; ++id) {
        P player = Fn<P(__fastcall*)(int)>(kCodeEditPlayer)(id);
        if (!player) continue;
        PutRight(player, true);
        P cities = At<P>(player, 0x6d0);
        for (P* node = cities ? At<P*>(cities, 0xd0) : nullptr; node; node = reinterpret_cast<P*>(node[2]))
            if (node[0]) PutRight(node[0], false);
    }
    ++g_stats.loads;
    g_repair.sum.clear(), g_repair.odd.clear();
    Log("save loaded: %lld percentages brought back to what their effects give (at most %d/256), %lld that do not follow from the effects left as they are",
        g_stats.repaired - repaired, g_stats.most, g_stats.unexplained - unexplained);
}

void(__fastcall* g_afterLoad)();
void __fastcall DetourAfterLoad() {
    if (Game()) RepairPercents();
    g_afterLoad();
}

}

bool InstallRepair(const EffectsHost& host) {
    g_host = host;
    UseFractions(false);
    if (g_repair.places.empty()) return false;
    static const CodeRef* const codes[] = {&kCodeAfterLoad, &kCodeEffects, &kCodeEditPlayer, &kCodeIgnored, &kCodeAllModifiers};
    if (!AllMatch(kRepair, codes) || !Hook(kRepair, kCodeAfterLoad, Any(&DetourAfterLoad), reinterpret_cast<void**>(&g_afterLoad))) return false;
    UseFractions(true);
    return true;
}
RepairStats GetRepairStats() { return g_stats; }

}

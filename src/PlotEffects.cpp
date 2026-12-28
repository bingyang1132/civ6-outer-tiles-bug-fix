#include <windows.h>
#include <intrin.h>
#include <stdio.h>
#include <string.h>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>
#include "PlotEffects.h"
#include "PlotEffectsPatterns.h"

namespace plotfix {
namespace {

typedef unsigned char* P;
struct XY { int x, y; };
struct CityRef { short player, component; int id; };
struct ImprovementRef { CityRef city; int plot, type, owner; };

EffectsHost g_host;
EffectsState g_state;
int g_version = 0;
OtherFixes g_others{};
RefreshStats g_stats;

template <typename T> T& At(void* p, size_t offset) { return *reinterpret_cast<T*>(static_cast<P>(p) + offset); }
template <typename F> F Slot(void* object, size_t offset) { return *reinterpret_cast<F*>(At<P>(object, 0) + offset); }
template <typename F> F Fn(const CodeRef& code) { return reinterpret_cast<F>(g_host.base + code.rva); }

void Log(const char* format, ...) {
    char text[400];
    va_list args;
    va_start(args, format);
    vsnprintf(text, sizeof(text), format, args);
    va_end(args);
    g_host.log(text);
}

int Nibble(char c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1; }

bool Matches(const CodeRef& code) {
    if (code.rva >= g_host.size) return false;
    const unsigned char* at = g_host.base + code.rva;
    for (const char* p = code.bytes; *p; ++at) {
        if (*p == ' ') ++p;
        if (*p == '?') { p += 2; continue; }
        if (at >= g_host.base + g_host.size || *at != Nibble(p[0]) * 16 + Nibble(p[1])) return false;
        p += 2;
    }
    return true;
}
template <size_t N> bool AllMatch(const char* fix, const CodeRef* const (&codes)[N]) {
    for (const CodeRef* code : codes)
        if (!Matches(*code)) {
            Log("%s: code mismatch in %s (rva 0x%llx) - this fix is not installed", fix, code->name,
                static_cast<unsigned long long>(code->rva));
            return false;
        }
    return true;
}

void* ReturnSite(const CodeRef& from, size_t next, const CodeRef& to) {
    P site = g_host.base + from.rva + next;
    int32_t distance;
    memcpy(&distance, site - 4, sizeof(distance));
    return site[-5] == 0xE8 && site + distance == g_host.base + to.rva ? site : nullptr;
}
bool Hook(const char* fix, const CodeRef& code, void* detour, void** original) {
    if (g_host.hook(g_host.base + code.rva, detour, original) && *original) return g_state.anyHook = true;
    Log("%s: could not hook %s - this fix is not installed", fix, code.name);
    return false;
}
template <typename F> void* Any(F f) { return reinterpret_cast<void*>(f); }

const uintptr_t kRvaGame = 0xb8aa68;
const uintptr_t kVtDynamicModifier = 0xaa3ec8, kVtPlotYields = 0xab68c0, kFnPlotRequirementTest = 0x7edde0;

P PlotAttributes(void* plot) { return Slot<P(__fastcall*)(void*)>(plot, 0x30)(plot); }
P EditPlotAttributes(void* plot) { return Slot<P(__fastcall*)(void*)>(plot, 0x38)(plot); }
int Owner(void* plot) { return At<signed char>(PlotAttributes(plot), 0x1c); }
int OwnerCity(void* plot) { return At<int>(PlotAttributes(plot), 0xc); }
int YieldsId(void* plot) { return At<int>(PlotAttributes(plot), 0x18); }
XY Coord(void* plot) { return XY{At<short>(plot, 0x28), At<short>(plot, 0x2a)}; }
int Improvement(void* plot) { return At<short>(plot, 0x44); }
int ImprovementOwner(void* plot) { return At<signed char>(plot, 0x46); }
bool Pillaged(void* plot) { return (At<unsigned char>(plot, 0x4d) & 1) != 0; }

P Map() { return Fn<P(__fastcall*)()>(kCodeEditMap)(); }
P Effects() {
    P game = At<P>(g_host.base, kRvaGame);
    return game ? Fn<P(__fastcall*)(void*)>(kCodeEffects)(game) : nullptr;
}
P Registry(P effects) { return Fn<P(__fastcall*)(void*)>(kCodeRegistry)(effects); }
P City(int player, int id) {
    if (player < 0 || player > 63 || id == -1) return nullptr;
    CityRef ref{static_cast<short>(player), 2, id};
    return Fn<P(__fastcall*)(CityRef*)>(kCodeGetCity)(&ref);
}
bool HasDistrict(void* plot) { return Fn<int(__fastcall*)(void*)>(kCodeDistrictType)(PlotAttributes(plot)) != -1; }

void DetachImprovement(P effects, void* plot) {
    if (Improvement(plot) != -1)
        Fn<void(__fastcall*)(void*, void*, int, int)>(kCodeDetach)(effects + 0x20, plot, ImprovementOwner(plot), Improvement(plot));
}
void AttachImprovement(P effects, void* plot) {
    if (Improvement(plot) == -1 || Pillaged(plot)) return;
    const XY at = Coord(plot);
    ImprovementRef ref{{static_cast<short>(Owner(plot)), 2, OwnerCity(plot)}, At<int>(Map(), 0x28) * at.y + at.x,
                       Improvement(plot), ImprovementOwner(plot)};
    Fn<void(__fastcall*)(void*, ImprovementRef*)>(kCodeAttach)(effects + 0x20, &ref);
}

void* g_ownerCallers[3];
void(__fastcall* g_origSetOwner)(void*, int, int);

bool ImprovementFollowsOwner(int type) {
    P* list = Fn<P*(__fastcall*)()>(kCodeImprDefs)();
    if (type < 0 || type >= (list[1] - list[0]) / 8) return false;
    P definition = At<P>(list[0], static_cast<size_t>(type) * 8);
    return definition && (At<unsigned char>(definition, 0x108) & 0x80);
}
void Unregister(P effects, void* plot) {
    if (!YieldsId(plot)) return;
    int& id = At<int>(EditPlotAttributes(plot), 0x18);
    Fn<void(__fastcall*)(void*, int)>(kCodeRemoveYields)(Registry(effects), id);
    id = 0;
}
void ChangeOwner(P effects, void* plot, int player, int city) {
    const bool clear = player < 0;
    const bool same = Owner(plot) == player && (clear || OwnerCity(plot) == city);
    if (same && (clear || YieldsId(plot))) return;
    if (!same) DetachImprovement(effects, plot);
    Unregister(effects, plot);
    if (clear) {
        g_origSetOwner(plot, player, city);
    } else {
        P cityPlots = Fn<P(__fastcall*)(void*)>(kCodeCityPlots)(Map());
        XY at = Coord(plot);
        Fn<void(__fastcall*)(void*, XY*, int, int)>(kCodeSetPurchased)(cityPlots, &at, player, city);
        Fn<void(__fastcall*)(void*, XY*, int, int)>(kCodeSetWorking)(cityPlots, &at, player, city);
        if (!same && ImprovementFollowsOwner(Improvement(plot)))
            Fn<void(__fastcall*)(void*, int)>(kCodeSetImprOwner)(plot, player);
    }
    if (!same) AttachImprovement(effects, plot);
}
void __fastcall DetourSetOwner(void* plot, int player, int city) {
    void* from = _ReturnAddress();
    if (g_state.ownerChange && plot && (from == g_ownerCallers[0] || from == g_ownerCallers[1] || from == g_ownerCallers[2])) {
        P effects = Effects();

        if (effects && !HasDistrict(plot) && (player < 0 || City(player, city))) {
            ChangeOwner(effects, plot, player < 0 ? -1 : player, city);
            return;
        }
    }
    g_origSetOwner(plot, player, city);
}

void(__fastcall* g_origAnnex)(void*, XY*);
void(__fastcall* g_origOnAnnexed)(void*, void*, void*, void*, void*);

void __fastcall DetourAnnex(void* culture, XY* at) {
    if (g_state.annexSingle && culture && at) {
        P map = Map(), effects = Effects();
        void* plot = map ? Slot<void*(__fastcall*)(void*, XY*)>(map, 0x38)(map, at) : nullptr;

        if (plot && effects && ImprovementOwner(plot) != At<int>(At<P>(culture, 0), 0xd8)) DetachImprovement(effects, plot);
    }
    g_origAnnex(culture, at);
}
void __fastcall DetourOnAnnexed(void* handler, void* a, void* city, void* plot, void* oldCity) {
    P effects = Effects();
    if (g_state.annexSingle && plot && effects) DetachImprovement(effects, plot);
    g_origOnAnnexed(handler, a, city, plot, oldCity);
}

typedef std::shared_ptr<void> Ref;
typedef std::weak_ptr<void> WeakRef;

const struct { uintptr_t table; const char* type; } kTerrainRequirements[] = {
    {0xa86578, "REQUIREMENT_PLOT_FEATURE_TAG_MATCHES"}, {0xaa3030, "REQUIREMENT_PLOT_FEATURE_TYPE_MATCHES"},
    {0xa9cd78, "REQUIREMENT_PLOT_HAS_ANY_FEATURE"}, {0xa71148, "REQUIREMENT_PLOT_HAS_ANY_RESOURCE"},
    {0xa20be8, "REQUIREMENT_PLOT_IMPROVED_RESOURCE_CLASS_TYPE_MATCHES"}, {0xa73b30, "REQUIREMENT_PLOT_IS_COAST"},
    {0xa764a0, "REQUIREMENT_PLOT_IS_COASTAL_LAND"}, {0xa79900, "REQUIREMENT_PLOT_IS_FRESH_WATER"},
    {0xa7c7e8, "REQUIREMENT_PLOT_IS_HILLS"}, {0xa96cc8, "REQUIREMENT_PLOT_IS_IMPASSABLE"},
    {0xa7f588, "REQUIREMENT_PLOT_IS_LAKE"}, {0xa99f58, "REQUIREMENT_PLOT_IS_MOUNTAIN"},
    {0xa84eb8, "REQUIREMENT_PLOT_RESOURCE_CLASS_TYPE_MATCHES"}, {0xa786a0, "REQUIREMENT_PLOT_RESOURCE_TAG_MATCHES"},
    {0xa88af8, "REQUIREMENT_PLOT_RESOURCE_TYPE_MATCHES"}, {0xa7d640, "REQUIREMENT_PLOT_RESOURCE_VISIBLE"},
    {0xa9a1f8, "REQUIREMENT_PLOT_TERRAIN_CLASS_MATCHES"}, {0xa72fb8, "REQUIREMENT_PLOT_TERRAIN_TYPE_MATCHES"},
    {0xa7deb0, "REQUIREMENT_PLOT_ADJACENT_FEATURE_TYPE_MATCHES"},
    {0xa6e248, "REQUIREMENT_PLOT_ADJACENT_RESOURCE_CLASS_TYPE_MATCHES"},
    {0xa72d48, "REQUIREMENT_PLOT_ADJACENT_TERRAIN_TYPE_MATCHES"}, {0xa8e750, "REQUIREMENT_PLOT_ADJACENT_TO_COAST"},
    {0xa91350, "REQUIREMENT_PLOT_ADJACENT_TO_LAKE"}, {0xa94338, "REQUIREMENT_PLOT_ADJACENT_TO_MOUNTAIN"},
    {0xa978e8, "REQUIREMENT_PLOT_ADJACENT_TO_NATURAL_WONDER"}, {0xa808a8, "REQUIREMENT_PLOT_ANY_ADJACENT_RESOURCE"}};
const uintptr_t kVtRequirementSetIsMet = 0xa9bd38,
                kVtTestAll = 0xa901c8, kVtTestAny = 0xa99eb0;
const int kReach = 2;

int g_depth = 0;
bool g_flushing = false;
std::vector<XY>* g_dirty = nullptr;

bool IsTable(void* object, uintptr_t rva) { return At<P>(object, 0) == g_host.base + rva; }
bool IsTerrainRequirement(void* requirement) {
    for (const auto& known : kTerrainRequirements)
        if (IsTable(requirement, known.table)) return true;
    return false;
}

void CollectObjects(P map, P registry, const std::vector<XY>& dirty, std::vector<Ref>* out) {
    std::vector<int> ids;
    for (const XY& c : dirty)
        for (int dq = -kReach; dq <= kReach; ++dq)
            for (int dr = -kReach; dr <= kReach; ++dr) {
                if (dq + dr > kReach || dq + dr < -kReach) continue;
                const int y = c.y + dr, x = c.x - (c.y >> 1) + dq + (y >> 1);
                void* plot = Slot<void*(__fastcall*)(void*, int, int)>(map, 0x58)(map, x, y);
                if (plot && Owner(plot) >= 0 && YieldsId(plot)) ids.push_back(YieldsId(plot));
            }
    unsigned* first = At<unsigned*>(registry, 0x28);
    const size_t count = At<unsigned*>(registry, 0x30) - first;
    Ref* objects = At<Ref*>(registry, 0x40);
    std::vector<char> seen(count, 0);
    for (int id : ids) {
        size_t lo = 0, hi = count;
        while (lo < hi) { const size_t mid = (lo + hi) / 2; if (first[mid] < static_cast<unsigned>(id)) lo = mid + 1; else hi = mid; }
        if (lo == count || first[lo] != static_cast<unsigned>(id) || seen[lo]) continue;
        seen[lo] = 1;
        if (objects[lo] && IsTable(objects[lo].get(), kVtPlotYields)) out->push_back(objects[lo]);
    }
}

P Next(P node) {
    P right = At<P>(node, 0x10);
    if (!At<char>(right, 0x19)) {
        while (!At<char>(At<P>(right, 0), 0x19)) right = At<P>(right, 0);
        return right;
    }
    P up = At<P>(node, 8);
    while (!At<char>(up, 0x19) && node == At<P>(up, 0x10)) { node = up; up = At<P>(up, 8); }
    return up;
}
bool Flag(void* definition, size_t slot) { return Slot<char(__fastcall*)(void*)>(definition, slot)(definition) != 0; }

P ShelvedEntry(void* modifier, Ref* object) {
    P head = At<P>(modifier, 0x200);
    P node = Fn<P(__fastcall*)(void*, Ref*)>(kCodeLowerBound)(static_cast<P>(modifier) + 0x200, object);
    if (node == head || !At<char>(node, 0x71) || At<char>(node, 0x70) || At<P>(node, 0x50)) return nullptr;
    void* key = At<void*>(node, 0x20);
    return key && !Slot<char(__fastcall*)(void*, void*)>(object->get(), 0xb0)(object->get(), key) ? node : nullptr;
}

struct SetParameters { P effects; Ref definition, owner, subject; };

struct SetKind { bool terrain, nested; };
const SetKind& KindOf(P requirements, const std::string& id) {
    static std::unordered_map<std::string, SetKind>* known = new std::unordered_map<std::string, SetKind>();
    static std::vector<int>* types = nullptr;
    static int nestedType = 0;
    if (!types) {
        auto hash = Fn<int(__fastcall*)(const char*)>(kCodeMakeHash);
        types = new std::vector<int>();
        for (const auto& r : kTerrainRequirements) types->push_back(hash(r.type));
        nestedType = hash("REQUIREMENT_REQUIREMENTSET_IS_MET");
    }
    const auto found = known->find(id);
    if (found != known->end()) return found->second;
    SetKind& kind = (*known)[id];
    SetKind result{};
    Ref set;
    Fn<Ref*(__fastcall*)(void*, Ref*, const std::string*)>(kCodeSetDef)(requirements, &set, &id);
    if (set) {
        std::string** ids = Slot<std::string**(__fastcall*)(void*)>(set.get(), 0x18)(set.get());
        for (const std::string* one = ids[0]; one != ids[1]; ++one) {
            Ref requirement;
            Fn<Ref*(__fastcall*)(void*, Ref*, const std::string*)>(kCodeRequirementDef)(requirements, &requirement, one);
            if (!requirement) continue;
            const int type = Slot<int(__fastcall*)(void*)>(requirement.get(), 0x10)(requirement.get());
            for (int t : *types) result.terrain |= t == type;
            if (type != nestedType) continue;
            result.nested = true;
            P* arguments = Slot<P*(__fastcall*)(void*)>(requirement.get(), 0x18)(requirement.get());
            for (P a = arguments[0]; a != arguments[1]; a += 0xa0)
                if (At<std::string>(a, 0) == "RequirementSetId") result.terrain |= KindOf(requirements, At<std::string>(a, 0x20)).terrain;
        }
    }
    return kind = result;
}

void(__fastcall* g_dispatch)(void* signal, void* set, int before, int after);
bool Rebuild(P effects, P set) {
    std::vector<Ref> kept(At<Ref*>(set, 0x70), At<Ref*>(set, 0x78));
    SetParameters parameters{effects, At<Ref>(set, 0x20), At<Ref>(set, 0x30), At<Ref>(set, 0x40)};
    const int before = At<int>(set, 0x50);
    Fn<void(__fastcall*)(void*)>(kCodeSetRemoveAll)(set);
    Fn<char(__fastcall*)(void*, SetParameters*)>(kCodeSetInit)(set, &parameters);
    if (At<int>(set, 0x50) == before) return false;

    g_dispatch(set + 0x58, set, before, At<int>(set, 0x50));
    return true;
}
void RebuildSets(P effects, const std::vector<Ref>& objects) {
    std::vector<Ref> plain, nested;
    for (const Ref& object : objects) {
        P end = At<P>(object.get(), 0x98);
        std::vector<Ref> sets;
        for (P node = At<P>(end, 0); node != end; node = At<P>(node, 0)) {
            Ref set = At<WeakRef>(node, 0x40).lock();
            if (set && (IsTable(set.get(), kVtTestAll) || IsTable(set.get(), kVtTestAny))) sets.push_back(set);
        }
        for (const Ref& set : sets) {
            P s = static_cast<P>(set.get());
            void* definition = At<void*>(s, 0x20);
            if (!definition) continue;
            P* ids = Slot<P*(__fastcall*)(void*)>(definition, 0x18)(definition);
            if (At<Ref*>(s, 0x78) - At<Ref*>(s, 0x70) >= (ids[1] - ids[0]) / 0x20) continue;
            const SetKind& kind = KindOf(At<P>(effects, 8), *Slot<const std::string*(__fastcall*)(void*)>(definition, 8)(definition));
            if (kind.terrain) (kind.nested ? nested : plain).push_back(set);
        }
    }
    g_stats.rebuilt += static_cast<long long>(plain.size() + nested.size());
    for (const Ref& set : plain) Rebuild(effects, static_cast<P>(set.get()));
    bool changed = true;
    for (int round = 0; round < 3 && changed; ++round) {
        changed = false;
        for (const Ref& set : nested) changed |= Rebuild(effects, static_cast<P>(set.get()));
    }
}

void RefreshPlots(P effects, P map, const std::vector<XY>& dirty) {
    std::vector<Ref> objects;
    CollectObjects(map, Registry(effects), dirty, &objects);
    if (objects.empty()) return;
    g_stats.plots += static_cast<long long>(objects.size());

    std::vector<Ref> requirements;
    for (const Ref& object : objects) {
        P end = At<P>(object.get(), 0x58);
        for (P node = At<P>(end, 0); node != end; node = At<P>(node, 0)) {
            Ref requirement = At<WeakRef>(node, 0x40).lock();
            if (requirement && IsTerrainRequirement(requirement.get()) && !Flag(At<void*>(requirement.get(), 0x20), 0x58))
                requirements.push_back(requirement);
        }
    }
    g_stats.requirements += static_cast<long long>(requirements.size());
    for (const Ref& requirement : requirements) Fn<void(__fastcall*)(void*)>(kCodeInvalidate)(requirement.get());

    RebuildSets(effects, objects);

    struct Entry { Ref modifier; size_t object; };
    std::vector<Entry> shelved;
    P head = At<P>(At<P>(effects, 0), 0x60);
    for (P node = At<P>(head, 0); node != head; node = Next(node)) {
        Ref& modifier = At<Ref>(node, 0x28);
        if (!modifier || !IsTable(modifier.get(), kVtDynamicModifier) || !At<size_t>(modifier.get(), 0x208)) continue;
        void* key = At<void*>(At<P>(At<P>(modifier.get(), 0x200), 0), 0x20);
        void* definition = At<void*>(modifier.get(), 0x168);
        if (!key || !definition || !IsTable(key, kVtPlotYields)) continue;
        if (Flag(definition, 0x18) || Flag(definition, 0x20) || Flag(definition, 0x28)) continue;
        const std::string* set = Slot<const std::string*(__fastcall*)(void*)>(definition, 0x60)(definition);
        if (!set || set->empty() || !KindOf(At<P>(effects, 8), *set).terrain) continue;
        for (size_t i = 0; i < objects.size(); ++i)
            if (ShelvedEntry(modifier.get(), &objects[i])) shelved.push_back(Entry{modifier, i});
    }
    g_stats.reopened += static_cast<long long>(shelved.size());
    for (Entry& entry : shelved) {
        P node = ShelvedEntry(entry.modifier.get(), &objects[entry.object]);
        if (!node || !At<char>(entry.modifier.get(), 0x100) || At<char>(entry.modifier.get(), 0x130)) continue;
        At<char>(node, 0x71) = 0;
        Fn<void(__fastcall*)(void*, Ref*, char)>(kCodeItemAdded)(entry.modifier.get(), &objects[entry.object], 1);
    }
}

void FlushDirty() {
    if (g_flushing || !g_dirty) return;
    g_flushing = true;
    LARGE_INTEGER f, a, b;
    QueryPerformanceFrequency(&f);
    QueryPerformanceCounter(&a);
    for (int round = 0; round < 8 && !g_dirty->empty(); ++round) {
        std::vector<XY> batch;
        batch.swap(*g_dirty);
        P effects = Effects(), map = Map();
        if (effects && map) RefreshPlots(effects, map, batch);
    }
    g_dirty->clear();
    QueryPerformanceCounter(&b);
    g_stats.lastMs = (b.QuadPart - a.QuadPart) * 1000.0 / f.QuadPart;
    g_stats.totalMs += g_stats.lastMs;
    if (g_stats.lastMs > g_stats.maxMs) g_stats.maxMs = g_stats.lastMs;
    ++g_stats.flushes;
    g_flushing = false;
}

struct ChangeScope {
    void* plot;
    short terrain, feature, resource;
    explicit ChangeScope(void* p) : plot(g_state.plotRefresh ? p : nullptr), terrain(0), feature(0), resource(0) {
        if (!plot) return;
        ++g_depth;
        terrain = At<short>(plot, 0x2c); feature = At<short>(plot, 0x3c); resource = At<short>(plot, 0x40);
    }
    ~ChangeScope() {
        if (!plot) return;
        if (terrain != At<short>(plot, 0x2c) || feature != At<short>(plot, 0x3c) || resource != At<short>(plot, 0x40))
            g_dirty->push_back(Coord(plot));
        if (--g_depth == 0 && !g_dirty->empty()) FlushDirty();
    }
};
char(__fastcall* g_origSetResource)(void*, void*, int, int);
unsigned long long(__fastcall* g_origSetFeature)(void*, void*, unsigned long long, unsigned);
unsigned long long(__fastcall* g_origSetTerrain)(void*, void*, unsigned);
void(__fastcall* g_origRemoveFeature)(void*, void*, unsigned);

void* g_resourceCallers[2];

bool CountsResource(void* plot, void* from, int type, int count) {
    if (!g_state.resourceCount || !plot || (from != g_resourceCallers[0] && from != g_resourceCallers[1])) return false;
    if (Improvement(plot) == -1 && (Owner(plot) < 0 || !HasDistrict(plot))) return false;
    return Owner(plot) >= 0 && (type != At<short>(plot, 0x40) || count != At<unsigned short>(plot, 0x42));
}

int Extractable(P resources, void* plot) { return Fn<int(__fastcall*)(void*, void*)>(kCodeExtractable)(resources, plot); }
void Book(P resources, void* plot, int before, int after) {
    if (before != after) Fn<void(__fastcall*)(void*, void*, int, int)>(kCodeResourceOnTile)(resources, plot, before, after);
}
char __fastcall DetourSetResource(void* builder, void* plot, int type, int count) {
    void* from = _ReturnAddress();
    ChangeScope scope(plot);
    P resources = nullptr;
    if (CountsResource(plot, from, type, count)) {
        P player = Fn<P(__fastcall*)(int)>(kCodeEditPlayer)(Owner(plot));
        if (player) resources = At<P>(player, 0x700);
    }
    if (!resources) return g_origSetResource(builder, plot, type, count);
    Book(resources, plot, Extractable(resources, plot), -1);
    const char result = g_origSetResource(builder, plot, type, count);
    Book(resources, plot, -1, Extractable(resources, plot));
    return result;
}
unsigned long long __fastcall DetourSetFeature(void* builder, void* plot, unsigned long long type, unsigned part) {
    ChangeScope scope(plot);
    return g_origSetFeature(builder, plot, type, part);
}
unsigned long long __fastcall DetourSetTerrain(void* builder, void* plot, unsigned type) {
    ChangeScope scope(plot);
    return g_origSetTerrain(builder, plot, type);
}
void __fastcall DetourRemoveFeature(void* builder, void* plot, unsigned part) {
    ChangeScope scope(plot);
    g_origRemoveFeature(builder, plot, part);
}

const uintptr_t kRvaParameters = 0xb8aa70;
const size_t kRequiredPercentage = 0x4f4;
void(__fastcall* g_origCalcMonopolies)(void*);
bool(__fastcall* g_origHasMonopoly)(void*, unsigned, unsigned);

void __fastcall DetourCalcMonopolies(void* manager) {
    P map = g_state.monopoly && Fn<bool(__fastcall*)()>(kCodeEconomyActive)() ? Map() : nullptr;
    if (map) {
        const int resources = At<int>(manager, 0x190);
        for (int i = 0; i < resources; ++i) {
            const int now = Slot<int(__fastcall*)(void*, int)>(map, 0x128)(map, i);
            if (At<int*>(manager, 0xe0)[i] == now) continue;
            P totals = static_cast<P>(manager) + 0xd0;
            (*Fn<int**(__fastcall*)(void*)>(kCodeEditVariable)(totals))[i] = now;
        }
    }
    g_origCalcMonopolies(manager);
}

bool __fastcall DetourHasMonopoly(void* manager, unsigned player, unsigned resource) {
    if (!g_origHasMonopoly(manager, player, resource)) return false;
    if (!g_state.monopoly || At<int*>(manager, 0xe0)[resource] != 1) return true;
    const int percentage = At<int>(At<P>(g_host.base, kRvaParameters), kRequiredPercentage);
    return percentage <= 100 || At<int*>(At<P>(manager, 0x110), player * size_t{0x20})[resource] >= percentage / 100 + (percentage % 100 != 0);
}

bool TablesMatch() {
    auto slot = [](uintptr_t table, size_t offset) -> uintptr_t {
        if (table + offset + 8 > g_host.size) return 0;
        return reinterpret_cast<uintptr_t>(At<P>(g_host.base, table + offset)) - reinterpret_cast<uintptr_t>(g_host.base);
    };
    for (const auto& known : kTerrainRequirements)
        if (slot(known.table, 0xb0) != kFnPlotRequirementTest) return false;
    return slot(kVtDynamicModifier, 0x30) == kCodeIgnored.rva && slot(kVtPlotYields, 0x88) == kCodeCachedReq.rva &&
           slot(kVtPlotYields, 0xb0) == 0x93ec40 && slot(kVtPlotYields, 0x90) == kCodeCachedSet.rva &&
           slot(kVtTestAll, 8) == kCodeSetInit.rva && slot(kVtTestAll, 0xa0) == kCodeTestAll.rva &&
           slot(kVtTestAny, 8) == kCodeSetInit.rva && slot(kVtTestAny, 0xa0) == 0x8c69f0 &&
           slot(kVtRequirementSetIsMet, 0xb0) == 0x8cef90;
}

char(__fastcall* g_origInitDb)(void*, void*);

bool Execute(void* db, const char* sql) {
    void* statement = Slot<void*(__fastcall*)(void*, const char*, int)>(db, 0x18)(db, sql, -1);
    if (!statement) return false;
    Slot<bool(__fastcall*)(void*)>(statement, 0x20)(statement);
    Slot<void(__fastcall*)(void*)>(statement, 8)(statement);
    return true;
}

char __fastcall DetourInitDb(void* context, void* db) {
    const char result = g_origInitDb(context, db);
    if (db) WriteMarkerRows(db);
    return result;
}

bool CommonCode() {
    P operand = g_host.base + kCodeEditMap.rva + 7;
    int32_t distance;
    memcpy(&distance, operand - 4, sizeof(distance));
    return operand + distance == g_host.base + kRvaGame;
}

bool SetupOwnerChange() {
    static const char kName[] = "OwnerChange";
    static const CodeRef* const codes[] = {
        &kCodeSetOwner, &kCodeLuaSetOwner, &kCodeWbApply, &kCodeSetPurchased, &kCodeSetWorking, &kCodeSetImprOwner,
        &kCodeDetach, &kCodeAttach, &kCodeEditMap, &kCodeCityPlots, &kCodeEffects, &kCodeRegistry, &kCodeGetCity,
        &kCodeDistrictType, &kCodeRemoveYields, &kCodeImprDefs};
    if (!AllMatch(kName, codes)) return false;
    g_ownerCallers[0] = ReturnSite(kCodeLuaSetOwner, 0x4b, kCodeSetOwner);
    g_ownerCallers[1] = ReturnSite(kCodeWbApply, 0x8a, kCodeSetOwner);
    g_ownerCallers[2] = ReturnSite(kCodeWbApply, 0xc6, kCodeSetOwner);
    if (!CommonCode() || !g_ownerCallers[0] || !g_ownerCallers[1] || !g_ownerCallers[2]) {
        Log("%s: call sites differ - this fix is not installed", kName);
        return false;
    }
    return Hook(kName, kCodeSetOwner, Any(&DetourSetOwner), reinterpret_cast<void**>(&g_origSetOwner));
}
bool SetupAnnexSingle() {
    static const char kName[] = "AnnexSingle";
    static const CodeRef* const codes[] = {&kCodeAnnex, &kCodeOnAnnexed, &kCodeDetach, &kCodeEditMap, &kCodeEffects};
    if (!AllMatch(kName, codes) || !CommonCode()) return false;
    return Hook(kName, kCodeAnnex, Any(&DetourAnnex), reinterpret_cast<void**>(&g_origAnnex)) &&
           Hook(kName, kCodeOnAnnexed, Any(&DetourOnAnnexed), reinterpret_cast<void**>(&g_origOnAnnexed));
}

bool HookSetResource(const char* fix) {
    return g_origSetResource || Hook(fix, kCodeSetResource, Any(&DetourSetResource), reinterpret_cast<void**>(&g_origSetResource));
}
bool SetupPlotRefresh() {
    static const char kName[] = "PlotRefresh";
    static const CodeRef* const codes[] = {
        &kCodeSetResource, &kCodeSetFeature, &kCodeSetTerrain, &kCodeRemoveFeature, &kCodeEditMap, &kCodeEffects,
        &kCodeRegistry, &kCodeItemAdded, &kCodeLowerBound, &kCodeInvalidate, &kCodeIgnored, &kCodeCachedReq,
        &kCodeYieldsById, &kCodeAllModifiers, &kCodeSetState, &kCodeRequirementDef, &kCodeSetDef, &kCodeMakeHash,
        &kCodeSetInit, &kCodeSetRemoveAll, &kCodeSetChanged, &kCodeTestAll, &kCodeCachedSet};
    if (!AllMatch(kName, codes)) return false;
    if (!CommonCode() || !TablesMatch()) {
        Log("%s: object tables differ - this fix is not installed", kName);
        return false;
    }

    P changed = g_host.base + kCodeSetChanged.rva;
    int32_t first, second;
    memcpy(&first, changed + 0x51, 4);
    memcpy(&second, changed + 0xc7, 4);
    if (changed + 0x55 + first != changed + 0xcb + second) {
        Log("%s: signal calls differ - this fix is not installed", kName);
        return false;
    }
    g_dispatch = reinterpret_cast<decltype(g_dispatch)>(changed + 0x55 + first);
    if (!g_dirty) g_dirty = new std::vector<XY>();
    return HookSetResource(kName) &&
           Hook(kName, kCodeSetFeature, Any(&DetourSetFeature), reinterpret_cast<void**>(&g_origSetFeature)) &&
           Hook(kName, kCodeSetTerrain, Any(&DetourSetTerrain), reinterpret_cast<void**>(&g_origSetTerrain)) &&
           Hook(kName, kCodeRemoveFeature, Any(&DetourRemoveFeature), reinterpret_cast<void**>(&g_origRemoveFeature));
}
bool SetupResourceCount() {
    static const char kName[] = "ResourceCount";
    static const CodeRef* const target[] = {&kCodeSetResource};
    static const CodeRef* const codes[] = {&kCodeLuaSetResource, &kCodeWbSetResource, &kCodeEditPlayer, &kCodeExtractable,
                                           &kCodeResourceOnTile, &kCodeResourceVisible, &kCodeDistrictType};

    if ((!g_origSetResource && !AllMatch(kName, target)) || !AllMatch(kName, codes)) return false;
    g_resourceCallers[0] = ReturnSite(kCodeLuaSetResource, 0x6f, kCodeSetResource);
    g_resourceCallers[1] = ReturnSite(kCodeWbSetResource, 0x59, kCodeSetResource);
    if (!g_resourceCallers[0] || !g_resourceCallers[1]) {
        Log("%s: call sites differ - this fix is not installed", kName);
        return false;
    }
    return HookSetResource(kName);
}
bool SetupMonopoly() {
    static const char kName[] = "Monopoly";
    static const CodeRef* const codes[] = {&kCodeCalcMonopolies, &kCodeHasMonopoly, &kCodeEconomyActive, &kCodeEditVariable,
                                           &kCodeMonopolyTotals, &kCodeEditMap};
    if (!AllMatch(kName, codes) || !CommonCode()) return false;
    P next = g_host.base + kCodeHasMonopoly.rva + 0xa4;
    int32_t distance;
    memcpy(&distance, next - 4, sizeof(distance));
    if (next + distance != g_host.base + kRvaParameters || !ReturnSite(kCodeMonopolyTotals, 0x9d, kCodeEditVariable)) {
        Log("%s: operands differ - this fix is not installed", kName);
        return false;
    }
    return Hook(kName, kCodeCalcMonopolies, Any(&DetourCalcMonopolies), reinterpret_cast<void**>(&g_origCalcMonopolies)) &&
           Hook(kName, kCodeHasMonopoly, Any(&DetourHasMonopoly), reinterpret_cast<void**>(&g_origHasMonopoly));
}
bool SetupMarker() {
    static const char kName[] = "Marker";
    static const CodeRef* const codes[] = {&kCodeInitDb};
    return AllMatch(kName, codes) && Hook(kName, kCodeInitDb, Any(&DetourInitDb), reinterpret_cast<void**>(&g_origInitDb));
}

}

EffectsState InstallPlotEffects(const EffectsHost& host, const EffectsWanted& want, int version, const OtherFixes& others) {
    g_host = host;
    g_version = version;
    g_others = others;
    g_state = EffectsState{};

    g_state.ownerChange = want.ownerChange && SetupOwnerChange();
    g_state.annexSingle = want.annexSingle && SetupAnnexSingle();
    g_state.plotRefresh = want.plotRefresh && SetupPlotRefresh();
    g_state.resourceCount = want.resourceCount && SetupResourceCount();
    g_state.monopoly = want.monopoly && SetupMonopoly();
    g_state.marker = SetupMarker();
    return g_state;
}

RefreshStats GetRefreshStats() { return g_stats; }
void RefreshPlotNow(void* plot) {
    if (!g_state.plotRefresh || !plot) return;
    g_dirty->push_back(Coord(plot));
    FlushDirty();
}
void WriteMarkerRows(void* db) {
    const struct { const char* name; int value; } rows[] = {
        {"BASEGAMEFIX_VERSION", g_version},
        {"BASEGAMEFIX_PLOT_OWNER", g_state.ownerChange ? 1 : 0},
        {"BASEGAMEFIX_PLOT_REFRESH", g_state.plotRefresh ? 1 : 0},
        {"BASEGAMEFIX_ANNEX_SINGLE", g_state.annexSingle ? 1 : 0},
        {"BASEGAMEFIX_RESOURCE_COUNT", g_state.resourceCount ? 1 : 0},
        {"BASEGAMEFIX_MONOPOLY", g_state.monopoly ? 1 : 0},
        {"BASEGAMEFIX_TOURISM_OVERFLOW", g_others.tourismOverflow ? 1 : 0},
        {"BASEGAMEFIX_FAR_TOURISM", g_others.farTourism ? 1 : 0},
        {"BASEGAMEFIX_FAR_APPEAL", g_others.farAppeal ? 1 : 0}};
    int written = 0;
    for (const auto& row : rows) {
        char sql[200];
        snprintf(sql, sizeof(sql), "INSERT OR REPLACE INTO GlobalParameters (Name, Value) VALUES ('%s', '%d');", row.name, row.value);

        if (!row.value) {
            Log("  %s: no row (this fix is off or not installed)", row.name);
        } else if (Execute(db, sql)) {
            ++written;
            Log("  %s = %d", row.name, row.value);
        } else {
            Log("  %s: could not be written", row.name);
        }
    }
    Log("GlobalParameters: %d marker rows written, see the names above", written);
}

}

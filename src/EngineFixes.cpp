#include <algorithm>
#include <map>
#include <string>
#include <unordered_map>
#include <vector>
#include "EngineFixes.h"
#include "GameCode.h"
#include "HexRings.h"

namespace plotfix {
namespace {

EngineSwitches g_on{};
EngineStats g_count{};
RingTable g_rings;
int g_maxRing = 8;

const std::string& DefinitionId(void* definition) { return *Slot<const std::string*(__fastcall*)(void*)>(definition, 8)(definition); }

struct CodeChange { uintptr_t rva; size_t size; unsigned char before[7], after[7]; };
template <size_t N> bool Change(const char* fix, const CodeChange (&changes)[N]) {
    if (!g_host.patch || (N > 1 && !g_host.unpatch)) {
        Log("%s: the loader has no Patch - this fix is not installed", fix);
        return false;
    }
    for (const CodeChange& c : changes)
        if (memcmp(g_host.base + c.rva, c.before, c.size) != 0) {
            Log("%s: code differs at 0x%llx - this fix is not installed", fix, static_cast<unsigned long long>(c.rva));
            return false;
        }
    for (size_t i = 0; i < N; ++i) {
        if (g_host.patch(g_host.base + changes[i].rva, changes[i].after, changes[i].size)) continue;
        while (i--) g_host.unpatch(g_host.base + changes[i].rva);
        Log("%s: a code change was refused (another plugin changed this place?) - this fix is not installed", fix);
        return false;
    }
    return true;
}

const int kMostGold = 0x7fffff;
const CodeChange kPatronageCode[] = {

    {0x20d172, 7, {0x8B, 0xC7, 0xC1, 0xE0, 0x08, 0x48, 0x98}, {0x48, 0x63, 0xC7, 0x48, 0xC1, 0xE0, 0x08}},

    {0x20d180, 7, {0x48, 0xC1, 0xF9, 0x08, 0xC1, 0xF9, 0x08}, {0x48, 0xC1, 0xF9, 0x10, 0x0F, 0x1F, 0x00}}};
char(__fastcall* g_canPatronize)(void*, unsigned, unsigned, int);
char __fastcall DetourCanPatronize(void* people, unsigned player, unsigned person, int yield) {
    if (!g_canPatronize(people, player, person, yield)) return 0;
    return !g_on.patronageCost ||
           Fn<int(__fastcall*)(void*, unsigned, unsigned, int)>(kCodePatronizeCost)(people, player, person, yield) <= kMostGold;
}
bool SetupPatronageCost() {
    static const char kName[] = "PatronageCost";
    static const CodeRef* const codes[] = {&kCodePatronizeCost, &kCodeCanPatronize};
    return AllMatch(kName, codes) &&
           Hook(kName, kCodeCanPatronize, Any(&DetourCanPatronize), reinterpret_cast<void**>(&g_canPatronize)) &&
           Change(kName, kPatronageCode);
}

const CodeChange kSpecialistCode[] = {
    {0x2e2303, 5, {0xE8, 0xA8, 0xDC, 0xE2, 0xFF}, {0x31, 0xC0, 0x90, 0x90, 0x90}},
    {0x110e0f, 2, {0x2B, 0xC6}, {0x66, 0x90}}};
bool SetupSpecialistCount() {
    static const char kName[] = "SpecialistCount";
    static const CodeRef* const codes[] = {&kCodeSpecialistPoints, &kCodeFreeSlots, &kCodeForcedWorkers, &kCodePlotWorkers};
    if (!AllMatch(kName, codes)) return false;
    if (Target(kCodeSpecialistPoints, 0x58) != g_host.base + kCodeForcedWorkers.rva ||
        Target(kCodeSpecialistPoints, 0x46) != g_host.base + kCodePlotWorkers.rva) {
        Log("%s: call sites differ - this fix is not installed", kName);
        return false;
    }
    return Change(kName, kSpecialistCode);
}

struct Array { void* data; int capacity, a, count, b; };
void(__fastcall* g_copyBuildings)(P, P);

void __fastcall DetourCopyBuildings(P to, P from) {
    if (g_on.capturedCity && to && from)
        for (const size_t list : {0x68, 0x80}) std::swap(At<Array>(to, list), At<Array>(from, list));
    g_copyBuildings(to, from);
}
bool SetupCapturedCity() {
    static const char kName[] = "CapturedCity";
    static const CodeRef* const codes[] = {&kCodeCopyBuildings};
    return AllMatch(kName, codes) &&
           Hook(kName, kCodeCopyBuildings, Any(&DetourCopyBuildings), reinterpret_cast<void**>(&g_copyBuildings));
}

struct WorkBonus { int object, yield, change, scale; };
int(__fastcall* g_workYieldChange)(P, int, int);
int __fastcall DetourWorkYieldChange(P culture, int object, int yield) {
    if (!g_on.effectStacking) return g_workYieldChange(culture, object, yield);
    int sum = 0;
    for (WorkBonus* b = At<WorkBonus*>(culture, 0x68); b != At<WorkBonus*>(culture, 0x70); ++b)
        if (b->object == object && b->yield == yield && b->change > 0) sum += b->change;
    return sum;
}
void(__fastcall* g_changeWorkYield)(P, int, int, int, int);
void __fastcall DetourChangeWorkYield(P culture, int object, int yield, int change, int scale) {

    if (g_on.effectStacking && change <= 0 && scale <= 0 && (change || scale)) {
        WorkBonus*& end = At<WorkBonus*>(culture, 0x70);
        for (WorkBonus* b = At<WorkBonus*>(culture, 0x68); b != end; ++b)
            if (b->object == object && b->yield == yield && b->change == -change && b->scale == -scale) {
                memmove(b, b + 1, reinterpret_cast<P>(end) - reinterpret_cast<P>(b + 1));
                --end;
                return;
            }
        return;
    }
    g_changeWorkYield(culture, object, yield, change, scale);
}
struct Mirror { int from, grant, count; };
int(__fastcall* g_baseYield)(P, int);
int __fastcall DetourBaseYield(P district, int yield) {
    int sum = g_baseYield(district, yield);
    if (!g_on.effectStacking || At<char>(district, 0x458)) return sum;
    for (Mirror* m = At<Mirror*>(district, 0x198); m != At<Mirror*>(district, 0x1a0); ++m)
        if (m->grant == yield && m->count > 1)
            sum += (m->count - 1) * Fn<int(__fastcall*)(P, int, char)>(kCodeAdjacencyYield)(district, m->from, 1);
    return sum;
}

bool AlreadySums() {
    WorkBonus list[2] = {{1, 1, 1, 0}, {1, 1, 2, 0}};
    unsigned char culture[0x100] = {};
    At<WorkBonus*>(culture, 0x68) = list;
    At<WorkBonus*>(culture, 0x70) = list + 2;
    return Fn<int(__fastcall*)(P, int, int)>(kCodeWorkYieldChange)(culture, 1, 1) == 3;
}
bool SetupEffectStacking() {
    static const char kName[] = "EffectStacking";
    static const CodeRef* const codes[] = {&kCodeChangeWorkYield, &kCodeBaseYield, &kCodeAdjacencyYield};
    static const CodeRef* const reader[] = {&kCodeWorkYieldChange};
    if (!AllMatch(kName, codes)) return false;
    const unsigned char first = g_host.base[kCodeWorkYieldChange.rva];
    if ((first == 0xE9 || first == 0xFF) && AlreadySums()) {
        Log("%s: great work bonuses are already added up by another plugin, left as is", kName);
    } else if (!AllMatch(kName, reader) || !Hook(kName, kCodeWorkYieldChange, Any(&DetourWorkYieldChange),
                                                 reinterpret_cast<void**>(&g_workYieldChange))) {
        return false;
    }
    return Hook(kName, kCodeChangeWorkYield, Any(&DetourChangeWorkYield), reinterpret_cast<void**>(&g_changeWorkYield)) &&
           Hook(kName, kCodeBaseYield, Any(&DetourBaseYield), reinterpret_cast<void**>(&g_baseYield));
}

P Player(int id) { return id < 0 || id > 63 ? nullptr : Fn<P(__fastcall*)(int)>(kCodeEditPlayer)(id); }
template <typename F> void ForCities(P player, F&& f) {
    P cities = At<P>(player, 0x6d0);
    for (P* node = cities ? At<P*>(cities, 0xd0) : nullptr; node; node = reinterpret_cast<P*>(node[2]))
        if (node[0] && !f(node[0])) return;
}

P Behind(void* object, P id) {
    if (!object) return nullptr;
    unsigned char copy[16];
    memcpy(copy, id, sizeof(copy));
    P found = Slot<P(__fastcall*)(void*, void*, char)>(object, 0x10)(object, copy, 1);
    return found && found != reinterpret_cast<P>(8) ? Slot<P(__fastcall*)(void*)>(found - 8, 8)(found - 8) : nullptr;
}

P g_cityInterface, g_playerInterface;

bool FarImprovedResource(P city, int type) {
    ++g_count.farScans;
    P map = Map(), player = Player(At<int>(city, 0xd8));
    if (!map || !player) return false;
    const MapShape shape{At<int>(map, 0x28), At<int>(map, 0x2c), At<char>(map, 0x40) != 0, At<char>(map, 0x41) != 0};
    for (int i = g_rings.start[4]; i < g_rings.start[g_maxRing + 1]; ++i) {
        int at[2];
        if (!OffsetToPlot(shape, At<int>(city, 0xc0), At<int>(city, 0xc4), g_rings.off[i].dq, g_rings.off[i].dr, &at[0], &at[1])) continue;
        void* plot = Slot<void*(__fastcall*)(void*, int*)>(map, 0x38)(map, at);
        if (!plot || At<short>(plot, 0x40) == -1 || Improvement(plot) == -1 || Pillaged(plot)) continue;
        if (Owner(plot) != At<int>(city, 0xd8) || OwnerCity(plot) != At<int>(city, 0xa8)) continue;
        if (Fn<int(__fastcall*)(void*, int)>(kCodeVisibleResource)(At<void*>(player, 0x700), At<short>(plot, 0x40)) != type) continue;
        ++g_count.farFound;
        return true;
    }
    return false;
}
const int kMet = 0, kUnmet = 1;
int(__fastcall* g_cityHasResource)(P);
int(__fastcall* g_playerHasResource)(P);
int __fastcall DetourCityHasResource(P requirement) {
    const int answer = g_cityHasResource(requirement);
    if (!g_on.farResource || answer != kUnmet) return answer;
    P city = Behind(At<void*>(requirement, 0x40), g_cityInterface);
    return city && FarImprovedResource(city, At<int>(requirement, 0x90)) ? kMet : answer;
}
int __fastcall DetourPlayerHasResource(P requirement) {
    int answer = g_playerHasResource(requirement);
    if (!g_on.farResource || answer != kUnmet) return answer;
    if (P player = Behind(At<void*>(requirement, 0x30), g_playerInterface))
        ForCities(player, [&](P city) {
            if (FarImprovedResource(city, At<int>(requirement, 0x90))) answer = kMet;
            return answer != kMet;
        });
    return answer;
}
bool SetupFarResource() {
    static const char kName[] = "FarResource";
    static const CodeRef* const codes[] = {&kCodeCityHasResource, &kCodePlayerHasResource, &kCodeVisibleResource, &kCodeEditPlayer, &kCodeEditMap};
    if (!AllMatch(kName, codes)) return false;
    g_cityInterface = Target(kCodeCityHasResource, 0xd);
    g_playerInterface = Target(kCodePlayerHasResource, 0xd);
    return Hook(kName, kCodeCityHasResource, Any(&DetourCityHasResource), reinterpret_cast<void**>(&g_cityHasResource)) &&
           Hook(kName, kCodePlayerHasResource, Any(&DetourPlayerHasResource), reinterpret_cast<void**>(&g_playerHasResource));
}

const uintptr_t kRvaObjectPool = 0xb90570, kVtCityObject = 0xab4ff8;
const size_t kWorkAdded = 0x19b0, kWorkRemoved = 0x19c8;
const int kGreatWorkPart = 2;

P EditCityBuildings(P city) { return Fn<P(__fastcall*)(void*)>(kCodeEditVariable)(city + 0xca0); }
P WorkRecords() { return Fn<P(__fastcall*)()>(kCodeGameCulture)(); }
int WorkCount() { P c = WorkRecords(); return static_cast<int>((At<P>(c, 0x120) - At<P>(c, 0x118)) / 0x18); }
int WorkType(int index) { return index < 0 || index >= WorkCount() ? -1 : At<int>(At<P>(WorkRecords(), 0x118), index * size_t{0x18}); }
int WorkDefinitions() { P* list = Fn<P*(__fastcall*)()>(kCodeWorkDefs)(); return static_cast<int>((list[1] - list[0]) / 8); }
P WorkDefinition(int type) {
    return type < 0 || type >= WorkDefinitions() ? nullptr : At<P>(*Fn<P*(__fastcall*)()>(kCodeWorkDefs)(), type * size_t{8});
}

std::vector<int> WorksIn(P buildings, int building) {
    std::vector<int> found;
    P b = At<P>(buildings, 0xc8);
    for (unsigned i = 0; i < At<unsigned>(buildings, 0xd8); ++i, b += 0x20)
        for (unsigned k = 0; (building < 0 || At<int>(b, 0) == building) && k < At<unsigned>(b, 0x18); ++k)
            if (const int work = At<int*>(b, 8)[k * 2 + 1]; work >= 0) found.push_back(work);
    return found;
}
int CopiesInSlots(P city, int type) {
    int copies = 0;
    for (const int work : WorksIn(city + 0xcb0, -1)) copies += WorkType(work) == type;
    return copies;
}
bool InSlot(P buildings, int index) {
    const std::vector<int> works = WorksIn(buildings, -1);
    return std::find(works.begin(), works.end(), index) != works.end();
}
void SendWork(size_t signal, P city, int type) {
    if (P game = Game(); game && city && type >= 0) Fn<void(__fastcall*)(P, P, int)>(kCodeSendWork)(At<P>(game, 0x280) + signal, city, type);
}

enum class WorkKind { None, Plain, Once };
struct WorkRule {
    WorkKind kind = WorkKind::None;
    std::vector<std::pair<std::string, int>> modifiers;
};
std::unordered_map<int, WorkRule>* g_workRules = new std::unordered_map<int, WorkRule>();
const WorkRule& RuleOf(P effects, int type) {
    const auto found = g_workRules->find(type);
    if (found != g_workRules->end()) return found->second;
    WorkRule& rule = (*g_workRules)[type];
    P definition = WorkDefinition(type);
    Ref* list[3] = {};
    if (definition)
        Fn<void*(__fastcall*)(void*, void*, const char*, const char*)>(kCodeWorkModifierDefs)(
            effects + 0x10, list, "SELECT ModifierId from GreatWorkModifiers where GreatWorkType = ? ORDER BY ModifierId;", At<const char*>(definition, 0x30));
    for (Ref* d = list[0]; d != list[1]; ++d) {
        if (!*d) continue;
        if (Flag(d->get(), 0x18) || Flag(d->get(), 0x20)) rule.kind = WorkKind::Once;
        else if (rule.kind == WorkKind::None) rule.kind = WorkKind::Plain;
        rule.modifiers.push_back({DefinitionId(d->get()), Slot<unsigned short(__fastcall*)(void*)>(d->get(), 0x38)(d->get())});
    }
    if (list[0]) {
        Fn<void(__fastcall*)(void*, void*, void*)>(kCodeDestroyRefs)(list[0], list[1], list);
        Fn<void(__fastcall*)(void*)>(kCodeFree)(list[0]);
    }
    return rule;
}

template <typename F> void ForAttachedWorks(int player, F&& f) {
    struct Entry { P object, control; long long extra; };
    P pool = g_host.base + kRvaObjectPool;
    for (Entry* e = At<Entry*>(pool, 0x18); e != At<Entry*>(pool, 0x20); ++e) {
        if (!e->object || !e->control || At<int>(e->control, 8) == 0 || !IsTable(e->object, kVtCityObject)) continue;
        if (At<short>(e->object, 0x138) != player || At<int>(e->object, 0x140) != kGreatWorkPart) continue;
        int** owned = Slot<int**(__fastcall*)(void*)>(e->object, 0x60)(e->object);
        if (owned[0] != owned[1]) f(At<int>(e->object, 0x13c), At<int>(e->object, 0x144), owned[0], owned[1]);
    }
}
std::vector<int> AttachedTo(P city, int type) {
    std::vector<int> all;
    if (P definition = WorkDefinition(type))
        ForAttachedWorks(At<int>(city, 0xd8), [&](int id, int hash, int* begin, int* end) {
            if (id == At<int>(city, 0xa8) && hash == At<int>(definition, 0x1c)) all.insert(all.end(), begin, end);
        });
    return all;
}

struct Difference { int missing; std::vector<int> surplus; };
Difference Compare(P effects, const WorkRule& rule, const std::vector<int>& attached, int copies) {
    P head = At<P>(At<P>(effects, 0), 0x60);
    std::map<std::string, std::vector<int>> have;
    for (const int number : attached) {
        P at = head;
        for (P node = At<P>(head, 8); !At<char>(node, 0x19);)
            if (At<int>(node, 0x20) >= number) { at = node; node = At<P>(node, 0); } else node = At<P>(node, 0x10);
        if (at != head && At<int>(at, 0x20) == number && At<void*>(at, 0x28))
            have[DefinitionId(*Slot<void**(__fastcall*)(void*)>(At<void*>(at, 0x28), 0x18)(At<void*>(at, 0x28)))].push_back(number);
    }

    int free = -1, limited = -1;
    Difference d{};
    for (const auto& m : rule.modifiers) {
        std::vector<int>& numbers = have[m.first];
        const int n = static_cast<int>(numbers.size());
        if (!m.second) free = (std::max)(free, n);
        else limited = (std::max)(limited, n >= m.second ? copies : n);
        std::sort(numbers.begin(), numbers.end());
        for (int i = copies; i < n; ++i) d.surplus.push_back(numbers[i]);
    }
    const int sets = (std::max)(free >= 0 ? free : limited, 0);
    d.missing = sets == 0 && !attached.empty() ? copies - 1 : copies - sets;
    if (d.missing < 0) d.missing = 0;
    if (!copies) d.surplus = attached;
    return d;
}
void WorkArrived(P buildings, int index) {
    if (g_on.greatWorkEffects && InSlot(buildings, index)) SendWork(kWorkAdded, At<P>(buildings, 0), WorkType(index));
}
void WorkLeft(P buildings, int index) {
    if (g_on.greatWorkEffects) SendWork(kWorkRemoved, At<P>(buildings, 0), WorkType(index));
}

void(__fastcall* g_workAdded)(P, P, unsigned);
void __fastcall DetourWorkAdded(P handler, P city, unsigned type) {
    if (!g_on.greatWorkEffects || !city || !WorkDefinition(static_cast<int>(type))) return g_workAdded(handler, city, type);
    P effects = At<P>(handler, 0);
    const int work = static_cast<int>(type);
    for (int n = Compare(effects, RuleOf(effects, work), AttachedTo(city, work), CopiesInSlots(city, work)).missing; n > 0; --n) g_workAdded(handler, city, type);
}
void(__fastcall* g_workRemoved)(P, P, unsigned);
void __fastcall DetourWorkRemoved(P handler, P city, unsigned type) {
    const int work = static_cast<int>(type), copies = g_on.greatWorkEffects && city && WorkDefinition(work) ? CopiesInSlots(city, work) : 0;
    if (!copies) return g_workRemoved(handler, city, type);
    P effects = At<P>(handler, 0);
    for (const int number : Compare(effects, RuleOf(effects, work), AttachedTo(city, work), copies).surplus)
        Fn<char(__fastcall*)(P, int)>(kCodeClearModifier)(At<P>(effects, 0), number);
}
void(__fastcall* g_addWork)(P, unsigned);
void __fastcall DetourAddWork(P buildings, unsigned index) {
    g_addWork(buildings, index);
    WorkArrived(buildings, static_cast<int>(index));
}
void(__fastcall* g_addWorkToSlot)(P, unsigned, int, int);
void __fastcall DetourAddWorkToSlot(P buildings, unsigned index, int building, int slot) {
    g_addWorkToSlot(buildings, index, building, slot);
    WorkArrived(buildings, static_cast<int>(index));
}
int(__fastcall* g_removeWork)(P, int);
int __fastcall DetourRemoveWork(P buildings, int index) {
    const int slot = g_removeWork(buildings, index);
    if (slot >= 0) WorkLeft(buildings, index);
    return slot;
}
void(__fastcall* g_addWorkToTile)(P, P, unsigned, int*);
void __fastcall DetourAddWorkToTile(P records, P unit, unsigned type, int* at) {
    const int before = g_on.greatWorkEffects ? WorkCount() : 0;
    g_addWorkToTile(records, unit, type, at);
    if (!g_on.greatWorkEffects || WorkCount() == before) return;
    P map = Map();
    void* plot = map ? Slot<void*(__fastcall*)(void*, int*)>(map, 0x50)(map, at) : nullptr;
    if (P player = plot ? Player(Owner(plot)) : nullptr)
        ForCities(player, [&](P city) {
            if (At<int>(city, 0xa8) != OwnerCity(plot)) return true;
            WorkArrived(city + 0xcb0, WorkCount() - 1);
            return false;
        });
}
void(__fastcall* g_removeWorkSlots)(P, int);
void __fastcall DetourRemoveWorkSlots(P buildings, int building) {
    const std::vector<int> works = g_on.greatWorkEffects ? WorksIn(buildings, building) : std::vector<int>();
    g_removeWorkSlots(buildings, building);
    for (const int work : works) if (!InSlot(buildings, work)) WorkLeft(buildings, work);
}
P(__fastcall* g_cityTransfer)(P, int, int);
P __fastcall DetourCityTransfer(P city, int player, int how) {
    P taken = g_cityTransfer(city, player, how);
    if (taken && g_on.greatWorkEffects) for (const int work : WorksIn(taken + 0xcb0, -1)) WorkArrived(taken + 0xcb0, work);
    return taken;
}

void CheckWorks(P player) {
    P game = Game();
    P effects = game ? Fn<P(__fastcall*)(void*)>(kCodeEffects)(game) : nullptr;
    if (!effects) return;
    std::map<std::pair<int, int>, std::vector<int>> attached;
    ForAttachedWorks(At<int>(player, 0xd8), [&](int city, int hash, int* begin, int* end) {
        std::vector<int>& all = attached[{city, hash}];
        all.insert(all.end(), begin, end);
    });
    struct Step { size_t signal; P city; int type; };
    std::vector<Step> steps;
    ForCities(player, [&](P city) {
        std::map<int, int> copies;
        for (const int work : WorksIn(city + 0xcb0, -1)) if (WorkDefinition(WorkType(work))) ++copies[WorkType(work)];
        for (const auto& a : attached)
            for (int type = 0; a.first.first == At<int>(city, 0xa8) && type < WorkDefinitions(); ++type)
                if (P d = WorkDefinition(type); d && At<int>(d, 0x1c) == a.first.second) copies.insert({type, 0});
        for (const auto& c : copies) {
            const WorkRule& rule = RuleOf(effects, c.first);
            if (rule.kind == WorkKind::None) continue;
            const Difference d = Compare(effects, rule, attached[{At<int>(city, 0xa8), At<int>(WorkDefinition(c.first), 0x1c)}], c.second);
            if (rule.kind == WorkKind::Once) { g_count.worksLeft += d.missing > 0; continue; }
            if (d.missing) steps.push_back({kWorkAdded, city, c.first});
            if (!d.surplus.empty()) steps.push_back({kWorkRemoved, city, c.first});
        }
        return true;
    });
    for (const Step& s : steps) {
        ++(s.signal == kWorkAdded ? g_count.worksAttached : g_count.worksDetached);
        SendWork(s.signal, s.city, s.type);
    }
}
bool HookTurnStart(const char* fix);
bool SetupGreatWorkEffects() {
    static const char kName[] = "GreatWorkEffects";
    static const CodeRef* const codes[] = {
        &kCodeWorkAdded, &kCodeAddWork, &kCodeAddWorkToSlot, &kCodeRemoveWork, &kCodeAddWorkToTile, &kCodeRemoveWorkSlots, &kCodeCityTransfer,
        &kCodeWorkSignals, &kCodeSendWork, &kCodeGameCulture, &kCodeWorkDefs, &kCodeWorkModifierDefs, &kCodeDestroyRefs, &kCodeFree,
        &kCodeCityObject, &kCodeOwnedModifiers, &kCodeEffects, &kCodeEditPlayer, &kCodeEditMap,
        &kCodeWorkRemoved, &kCodeClearModifier, &kCodeClearModifiers, &kCodeOwnedCount, &kCodeAttachModifier};
    if (!AllMatch(kName, codes)) return false;
    if (!CommonCode() || !ReturnSite(kCodeWorkRemoved, 0x265, kCodeClearModifiers) || !ReturnSite(kCodeClearModifiers, 0x6e, kCodeClearModifier) ||
        !ReturnSite(kCodeAttachModifier, 0x64, kCodeOwnedCount) || !ReturnSite(kCodeWorkSignals, 0x34, kCodeSendWork) || !ReturnSite(kCodeWorkSignals, 0x46, kCodeSendWork) ||
        Target(kCodeWorkAdded, 0x162) != g_host.base + kRvaObjectPool || TableEntry(kVtCityObject, 0x60) != kCodeOwnedModifiers.rva) {
        Log("%s: call sites or object tables differ - this fix is not installed", kName);
        return false;
    }
    return HookTurnStart(kName) &&
           Hook(kName, kCodeWorkAdded, Any(&DetourWorkAdded), reinterpret_cast<void**>(&g_workAdded)) &&
           Hook(kName, kCodeWorkRemoved, Any(&DetourWorkRemoved), reinterpret_cast<void**>(&g_workRemoved)) &&
           Hook(kName, kCodeAddWork, Any(&DetourAddWork), reinterpret_cast<void**>(&g_addWork)) &&
           Hook(kName, kCodeAddWorkToSlot, Any(&DetourAddWorkToSlot), reinterpret_cast<void**>(&g_addWorkToSlot)) &&
           Hook(kName, kCodeRemoveWork, Any(&DetourRemoveWork), reinterpret_cast<void**>(&g_removeWork)) &&
           Hook(kName, kCodeAddWorkToTile, Any(&DetourAddWorkToTile), reinterpret_cast<void**>(&g_addWorkToTile)) &&
           Hook(kName, kCodeRemoveWorkSlots, Any(&DetourRemoveWorkSlots), reinterpret_cast<void**>(&g_removeWorkSlots)) &&
           Hook(kName, kCodeCityTransfer, Any(&DetourCityTransfer), reinterpret_cast<void**>(&g_cityTransfer));
}

const uintptr_t kVtAdjacencyListener = 0xabb1f8;
int g_depth = 0;
bool g_dirty = false, g_asking = false;

std::vector<Ref> AdjacencyRequirements() {
    std::vector<Ref> all;
    P game = Game(), signals = game ? At<P>(game, 0x280) : nullptr;
    P head = signals ? At<P>(signals, 0x530) : nullptr;
    if (head)
        for (P node = At<P>(head, 8); node != head; node = At<P>(node, 8))
            if (P listener = At<P>(node, 0x48); IsTable(listener, kVtAdjacencyListener))
                if (Ref requirement = At<WeakRef>(At<P>(listener, 8), 8).lock()) all.push_back(requirement);
    return all;
}

void AskAdjacency() {
    if (g_asking) return;
    g_asking = true;
    LARGE_INTEGER frequency, start, end;
    QueryPerformanceFrequency(&frequency);
    QueryPerformanceCounter(&start);
    std::map<void*, int> changes;
    for (int round = 0; round < 16 && g_dirty; ++round) {
        g_dirty = false;
        ++g_count.rounds;
        for (const Ref& requirement : AdjacencyRequirements()) {
            const auto known = changes.find(requirement.get());
            if (known != changes.end() && known->second >= 2) continue;
            const int before = At<int>(requirement.get(), 0x68);
            Fn<void(__fastcall*)(void*)>(kCodeInvalidate)(requirement.get());
            ++g_count.asked;
            if (At<int>(requirement.get(), 0x68) != before && ++changes[requirement.get()] == 2) ++g_count.frozen;
        }
    }
    g_dirty = false;
    QueryPerformanceCounter(&end);
    ++g_count.flushes;
    g_count.adjacencyMs += (end.QuadPart - start.QuadPart) * 1e3 / frequency.QuadPart;
    g_asking = false;
}

struct AdjacencyScope {
    ~AdjacencyScope() { if (--g_depth == 0 && g_dirty && g_on.adjacencyRefresh) AskAdjacency(); }
    AdjacencyScope() { ++g_depth; }
};
char(__fastcall* g_baseApply)(void*, void*, int);
char(__fastcall* g_baseRemove)(void*, void*, int);
void(__fastcall* g_setPillaged)(void*, void*, char, int, int);
void(__fastcall* g_activate)(void*);
void(__fastcall* g_deactivate)(void*);
void(__fastcall* g_doResearch)(void*);
char __fastcall DetourBaseApply(void* effect, void* district, int owner) {
    AdjacencyScope scope;
    g_dirty = true;
    return g_baseApply(effect, district, owner);
}
char __fastcall DetourBaseRemove(void* effect, void* district, int owner) {
    AdjacencyScope scope;
    g_dirty = true;
    return g_baseRemove(effect, district, owner);
}
void __fastcall DetourSetPillaged(void* districts, void* district, char pillaged, int by, int quiet) {
    AdjacencyScope scope;
    g_dirty = true;
    g_setPillaged(districts, district, pillaged, by, quiet);
}
void __fastcall DetourActivate(void* modifier) { AdjacencyScope scope; g_activate(modifier); }
void __fastcall DetourDeactivate(void* modifier) { AdjacencyScope scope; g_deactivate(modifier); }

void __fastcall DetourDoResearch(void* techs) {
    if (P player = At<P>(techs, 0x90)) {
        if (g_on.greatWorkEffects) CheckWorks(player);
        if (g_on.adjacencyRefresh && g_depth == 0) { g_dirty = true; AskAdjacency(); }
    }
    g_doResearch(techs);
}
bool HookTurnStart(const char* fix) {
    static const CodeRef* const codes[] = {&kCodeDoResearch};
    return g_doResearch || (AllMatch(fix, codes) && Hook(fix, kCodeDoResearch, Any(&DetourDoResearch), reinterpret_cast<void**>(&g_doResearch)));
}
bool SetupAdjacencyRefresh() {
    static const char kName[] = "AdjacencyRefresh";
    static const CodeRef* const codes[] = {&kCodeBaseYieldApply, &kCodeBaseYieldRemove, &kCodeSetPillaged, &kCodeActivate, &kCodeDeactivate,
                                           &kCodeAdjacencyInit, &kCodeAdjacencyTest, &kCodeInvalidate, &kCodeSetState, &kCodeEditMap};
    if (!AllMatch(kName, codes)) return false;
    if (!CommonCode() || Target(kCodeAdjacencyInit, 0x178) != g_host.base + kVtAdjacencyListener) {
        Log("%s: object tables differ - this fix is not installed", kName);
        return false;
    }
    return HookTurnStart(kName) &&
           Hook(kName, kCodeBaseYieldApply, Any(&DetourBaseApply), reinterpret_cast<void**>(&g_baseApply)) &&
           Hook(kName, kCodeBaseYieldRemove, Any(&DetourBaseRemove), reinterpret_cast<void**>(&g_baseRemove)) &&
           Hook(kName, kCodeSetPillaged, Any(&DetourSetPillaged), reinterpret_cast<void**>(&g_setPillaged)) &&
           Hook(kName, kCodeActivate, Any(&DetourActivate), reinterpret_cast<void**>(&g_activate)) &&
           Hook(kName, kCodeDeactivate, Any(&DetourDeactivate), reinterpret_cast<void**>(&g_deactivate));
}

const uintptr_t kVtAttachEffect = 0xa8ec00, kVtDistrictObject = 0xab51d8;
struct Parent { Ref modifier, district; std::string child; };

std::map<std::string, bool>* g_takenBack = new std::map<std::string, bool>;
bool TakenBack(P system, Ref* owner, const std::string& id) {
    const auto found = g_takenBack->find(id);
    if (found != g_takenBack->end()) return found->second;
    bool& answer = (*g_takenBack)[id];
    Ref definition, factory, trial;
    Fn<Ref*(__fastcall*)(void*, Ref*, const std::string*)>(kCodeModifierDef)(system, &definition, &id);
    if (!definition || Flag(definition.get(), 0x18) || Flag(definition.get(), 0x20)) return answer;
    Fn<Ref*(__fastcall*)(void*, Ref*, unsigned)>(kCodeFactoryFind)(system + 0x18, &factory,
        Slot<unsigned(__fastcall*)(void*)>(definition.get(), 0x10)(definition.get()));
    if (!factory) return answer;
    Slot<Ref*(__fastcall*)(void*, Ref*, Ref*, Ref*)>(factory.get(), 8)(factory.get(), &trial, owner, &definition);
    if (!IsTable(trial.get(), kVtDynamicModifier) || !At<P>(trial.get(), 0x1b8)) return answer;
    P remove = Slot<P>(At<P>(trial.get(), 0x1b8), 0x30);
    return answer = !(remove[0] == 0x32 && remove[1] == 0xC0 && remove[2] == 0xC3);
}

void FindParents(P system, const long long (&id)[2], std::vector<Parent>* parents, std::map<std::string, int>* have) {
    P head = At<P>(system, 0x60);
    for (P node = At<P>(head, 0); node != head; node = Next(node)) {
        const Ref& modifier = At<Ref>(node, 0x28);
        if (!IsTable(modifier.get(), kVtDynamicModifier) || !IsTable(At<P>(modifier.get(), 0x1b8), kVtAttachEffect)) continue;
        for (Ref* o = At<Ref*>(modifier.get(), 0x188); o != At<Ref*>(modifier.get(), 0x190); ++o)
            if (IsTable(o->get(), kVtDistrictObject) && !memcmp(static_cast<P>(o->get()) + 0x148, id, sizeof(id)))
                parents->push_back({modifier, *o, At<std::string>(At<P>(modifier.get(), 0x1b8), 0x10)});
    }
    if (parents->empty()) return;
    int** owned = Slot<int**(__fastcall*)(void*)>((*parents)[0].district.get(), 0x60)((*parents)[0].district.get());
    for (P node = At<P>(head, 0); node != head && owned[0] != owned[1]; node = Next(node))
        if (At<Ref>(node, 0x28) && std::find(owned[0], owned[1], At<int>(node, 0x20)) != owned[1])
            ++(*have)[DefinitionId(At<void*>(At<P>(node, 0x28), 0x168))];
}
void(__fastcall* g_districtRepaired)(P, void**);
void __fastcall DetourDistrictRepaired(P handler, void** district) {
    if (!g_on.pillagedDistrict || !*district) return g_districtRepaired(handler, district);
    P system = At<P>(At<P>(handler, 0), 0);
    long long id[2] = {};
    Fn<void*(__fastcall*)(void*, void*)>(kCodeDistrictId)(*district, id);
    std::vector<Parent> parents;
    std::map<std::string, int> have, stacked;
    FindParents(system, id, &parents, &have);
    g_districtRepaired(handler, district);
    ++g_count.repairs;
    for (Parent& p : parents) {
        void* definition = At<void*>(p.modifier.get(), 0x168);
        const int limit = Slot<unsigned short(__fastcall*)(void*)>(definition, 0x40)(definition);
        if (limit && ++stacked[DefinitionId(definition)] > limit) continue;
        if (have[p.child]-- > 0) continue;
        if (!TakenBack(system, &p.district, p.child)) { ++g_count.leftAlone; continue; }
        P effect = At<P>(p.modifier.get(), 0x1b8);
        Slot<char(__fastcall*)(void*, Ref*, int)>(effect, 0x28)(effect, &p.district, At<int>(p.modifier.get(), 0xe8));
        ++g_count.putBack;
    }
}
bool SetupPillagedDistrict() {
    static const char kName[] = "PillagedDistrict";
    static const CodeRef* const codes[] = {&kCodeDistrictRepaired, &kCodeModifierDef, &kCodeFactoryFind, &kCodeDistrictId, &kCodeAttachApply,
                                           &kCodeOwnedModifiers, &kCodeAllModifiers, &kCodeIgnored};
    if (!AllMatch(kName, codes)) return false;
    if (TableEntry(kVtAttachEffect, 0x28) != kCodeAttachApply.rva || TableEntry(kVtDistrictObject, 0x60) != kCodeOwnedModifiers.rva ||
        TableEntry(kVtDynamicModifier, 0x30) != kCodeIgnored.rva) {
        Log("%s: object tables differ - this fix is not installed", kName);
        return false;
    }
    return Hook(kName, kCodeDistrictRepaired, Any(&DetourDistrictRepaired), reinterpret_cast<void**>(&g_districtRepaired));
}

void* g_planning[2];
int(__fastcall* g_improvementOnPlot)(int, void*, int);
int __fastcall DetourImprovementOnPlot(int source, void* plot, int percentage) {
    void* from = _ReturnAddress();
    if (g_on.tourismScaling && plot && from != g_planning[0] && from != g_planning[1]) {
        P* list = Fn<P*(__fastcall*)()>(kCodeImprDefs)();
        const int type = Improvement(plot);
        P improvement = type >= 0 && type < (list[1] - list[0]) / 8 ? At<P>(list[0], type * size_t{8}) : nullptr;
        P row = improvement ? Fn<P(__fastcall*)(void*, unsigned)>(kCodeTourismFind)(Fn<void*(__fastcall*)()>(kCodeTourismDefs)(), At<unsigned>(improvement, 0x1c)) : nullptr;
        if (row) percentage = (std::max)(0, percentage + At<int>(row, 0x20) - 100);
    }
    return g_improvementOnPlot(source, plot, percentage);
}
bool SetupTourismScaling() {
    static const char kName[] = "TourismScaling";
    static const CodeRef* const codes[] = {&kCodeImprovementOnPlot, &kCodeTourismDefs, &kCodeTourismFind, &kCodeImprDefs, &kCodeAiTourismA, &kCodeAiTourismB};
    if (!AllMatch(kName, codes)) return false;
    g_planning[0] = ReturnSite(kCodeAiTourismA, 0x14, kCodeImprovementOnPlot);
    g_planning[1] = ReturnSite(kCodeAiTourismB, 0x13, kCodeImprovementOnPlot);
    if (!g_planning[0] || !g_planning[1]) {
        Log("%s: call sites differ - this fix is not installed", kName);
        return false;
    }
    return Hook(kName, kCodeImprovementOnPlot, Any(&DetourImprovementOnPlot), reinterpret_cast<void**>(&g_improvementOnPlot));
}

void* g_faithQuestion;
char(__fastcall* g_canZone)(P, int, char, void*, void*);
char __fastcall DetourCanZone(P queue, int type, char testOnly, void* at, void* results) {
    void* from = _ReturnAddress();
    const char answer = g_canZone(queue, type, testOnly, at, results);
    if (!answer || from != g_faithQuestion || !g_on.pillagedPurchase) return answer;
    P districts = At<P>(queue, 0x1e8) + 0xb58;
    P district = Fn<P(__fastcall*)(P, int, char)>(kCodeDistrictOfType)(districts, type, 0);
    return district && Fn<char(__fastcall*)(P, P)>(kCodeDistrictPillaged)(districts, district) ? 0 : answer;
}
bool SetupPillagedPurchase() {
    static const char kName[] = "PillagedPurchase";
    static const CodeRef* const codes[] = {&kCodeCanZone, &kCodePurchaseFaith, &kCodePurchaseGold, &kCodeDistrictOfType, &kCodeDistrictPillaged};
    if (!AllMatch(kName, codes)) return false;
    g_faithQuestion = ReturnSite(kCodePurchaseFaith, 0x79, kCodeCanZone);
    if (!g_faithQuestion || !ReturnSite(kCodePurchaseGold, 0x3c, kCodeCanZone) || !ReturnSite(kCodePurchaseGold, 0x58, kCodeDistrictOfType) ||
        !ReturnSite(kCodePurchaseGold, 0x6c, kCodeDistrictPillaged)) {
        Log("%s: call sites differ - this fix is not installed", kName);
        return false;
    }
    return Hook(kName, kCodeCanZone, Any(&DetourCanZone), reinterpret_cast<void**>(&g_canZone));
}

}

EngineSwitches InstallEngineFixes(const EffectsHost& host, const EngineSwitches& want, int maxRing) {
    g_host = host;
    g_maxRing = maxRing < 4 ? 4 : maxRing > kRingCap ? kRingCap : maxRing;
    BuildRingTable(&g_rings);
    g_on = EngineSwitches{};
    g_on.patronageCost = want.patronageCost && SetupPatronageCost();
    g_on.specialistCount = want.specialistCount && SetupSpecialistCount();
    g_on.capturedCity = want.capturedCity && SetupCapturedCity();
    g_on.effectStacking = want.effectStacking && SetupEffectStacking();
    g_on.farResource = want.farResource && SetupFarResource();
    g_on.greatWorkEffects = want.greatWorkEffects && SetupGreatWorkEffects();
    g_on.adjacencyRefresh = want.adjacencyRefresh && SetupAdjacencyRefresh();
    g_on.pillagedDistrict = want.pillagedDistrict && SetupPillagedDistrict();
    g_on.tourismScaling = want.tourismScaling && SetupTourismScaling();
    g_on.pillagedPurchase = want.pillagedPurchase && SetupPillagedPurchase();
    return g_on;
}
void ForgetDefinitions() {
    g_workRules->clear();
    g_takenBack->clear();
}
const EngineSwitches& GetEngineState() { return g_on; }
bool EngineHooked() { return g_anyHook; }
EngineStats GetEngineStats() { return g_count; }

}

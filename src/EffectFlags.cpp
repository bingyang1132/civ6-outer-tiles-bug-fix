#include <algorithm>
#include <map>
#include <string>
#include <unordered_map>
#include <vector>
#include "GameCode.h"
#include "EngineFixes.h"
#include "EffectFlags.h"
#include "EffectFlagsPatterns.h"

namespace plotfix {
namespace {

const char kName[] = "SharedEffects";
bool g_flagsOn = false, g_repairDue = true;
FlagStats g_flagCount{};
std::unordered_map<P, const SetEffect*>* g_set = new std::unordered_map<P, const SetEffect*>();
struct OwnEnd { const char* name; uintptr_t table, base, apply, remove; char(__fastcall* end)(P effect, P target); };
struct Replaced { const OwnEnd* effect; void* slots[17]; };
std::unordered_map<P, Replaced>* g_ends = new std::unordered_map<P, Replaced>();
std::unordered_map<P, bool>* g_forRepair = new std::unordered_map<P, bool>();
bool g_repairing = false;

struct Index { P system = nullptr; int last = 0, turn = -1; std::unordered_map<P, std::vector<int>> byTable; };
Index* g_index = new Index();

P Effect(P modifier) { return At<P>(modifier, 0x1b8); }
P SystemOf(P modifier) { P holder = At<P>(modifier, 0x1a0); return holder ? At<P>(holder, 0) : nullptr; }
P Previous(P node) {
    P left = At<P>(node, 0);
    if (!At<char>(left, 0x19)) {
        while (!At<char>(At<P>(left, 0x10), 0x19)) left = At<P>(left, 0x10);
        return left;
    }
    P up = At<P>(node, 8);
    while (!At<char>(up, 0x19) && node == At<P>(up, 0)) { node = up; up = At<P>(up, 8); }
    return up;
}
void Refresh(P system) {
    Index& x = *g_index;
    const int next = At<int>(system, 0xb0);
    const int turn = At<int>(Game(), 0xc0);
    if (x.system != system || x.last > next || x.turn != turn) { x = Index(); x.system = system; x.turn = turn; ++g_flagCount.rebuilds; }
    if (x.last == next) return;
    P head = At<P>(system, 0x60);
    std::vector<P> fresh;
    for (P n = At<P>(head, 0x10); n != head && !At<char>(n, 0x19) && At<int>(n, 0x20) >= x.last; n = Previous(n)) fresh.push_back(n);
    for (size_t i = fresh.size(); i--;) {
        P modifier = At<P>(fresh[i], 0x28);
        P effect = IsTable(modifier, kVtDynamicModifier) ? Effect(modifier) : nullptr;
        if (effect && (g_set->count(At<P>(effect, 0)) || (g_repairing && g_forRepair->count(At<P>(effect, 0)))))
            x.byTable[At<P>(effect, 0)].push_back(At<int>(fresh[i], 0x20));
    }
    x.last = next;
}
P Find(P system, int id) {
    P head = At<P>(system, 0x60), found = nullptr;
    for (P n = At<P>(head, 8); !At<char>(n, 0x19);) {
        if (At<int>(n, 0x20) < id) n = At<P>(n, 0x10);
        else { found = n; n = At<P>(n, 0); }
    }
    return found && At<int>(found, 0x20) == id ? At<P>(found, 0x28) : nullptr;
}
bool Running(P modifier) { return At<char>(modifier, 0x100) && !At<char>(modifier, 0x130); }

struct Asking { void** table; P target; };
char __fastcall Told(Asking* self, P target) { self->target = target; return 1; }
P Target(uintptr_t base, void* ref) {
    static void* table[16] = {};
    table[0x60 / 8] = Any(&Told);
    Asking ask{table, nullptr};
    ++g_flagCount.resolved;
    reinterpret_cast<char(__fastcall*)(void*, void*, int)>(g_host.base + base)(&ask, ref, 0);
    return ask.target;
}
bool ApplyAgain(P modifier, Ref& object) {
    return Slot<char(__fastcall*)(void*, void*, int)>(Effect(modifier), 0x28)(Effect(modifier), &object, At<int>(modifier, 0xe8)) != 0;
}

void SetAgain(P ended, const SetEffect& effect, void* object) {
    P system = SystemOf(ended);
    P target = system ? Target(effect.base, object) : nullptr;
    if (!target) return;
    Refresh(system);
    const auto all = g_index->byTable.find(At<P>(Effect(ended), 0));
    if (all == g_index->byTable.end()) return;
    std::vector<std::pair<P, Ref>> others;
    size_t kept = 0;
    for (const int id : all->second) {
        P modifier = Find(system, id);
        if (!modifier || !Effect(modifier) || At<P>(Effect(modifier), 0) != At<P>(Effect(ended), 0)) continue;
        all->second[kept++] = id;
        ++g_flagCount.scanned;
        if (modifier == ended || !Running(modifier)) continue;
        for (Ref* s = At<Ref*>(modifier, 0x188); s != At<Ref*>(modifier, 0x190); ++s)
            if (*s && Target(effect.base, s) == target) others.push_back({modifier, *s});
    }
    all->second.resize(kept);
    for (auto& o : others) g_flagCount.reapplied += ApplyAgain(o.first, o.second);
}
P g_ending = nullptr;
void* g_endingFor = nullptr;
void(__fastcall* g_removeEffect)(P, void*);
void __fastcall DetourRemoveEffect(P modifier, void* object) {
    P effect = Effect(modifier);
    P table = effect ? At<P>(effect, 0) : nullptr;
    const auto found = g_set->find(table);
    const auto own = g_flagsOn ? g_ends->find(table) : g_ends->end();
    P before = g_ending;
    void* beforeFor = g_endingFor;
    g_ending = modifier;
    g_endingFor = object;
    if (own != g_ends->end()) At<P>(effect, 0) = reinterpret_cast<P>(own->second.slots + 1);
    g_removeEffect(modifier, object);
    if (own != g_ends->end()) At<P>(effect, 0) = table;
    g_ending = before;
    g_endingFor = beforeFor;
    if (found == g_set->end() || !g_flagsOn) return;
    LARGE_INTEGER frequency, start, end;
    QueryPerformanceFrequency(&frequency);
    QueryPerformanceCounter(&start);
    SetAgain(modifier, *found->second, object);
    QueryPerformanceCounter(&end);
    const double us = (end.QuadPart - start.QuadPart) * 1e6 / frequency.QuadPart;
    ++g_flagCount.removals;
    g_flagCount.removeUs += us;
    g_flagCount.maxUs = (std::max)(g_flagCount.maxUs, us);
}

struct List { P begin, end, capacity; };
List* Edit(P variable) { return Fn<List*(__fastcall*)(P)>(kCodeEditVariable)(variable); }
void Rotate(P from, P to, size_t size) {
    unsigned char keep[0x30];
    memcpy(keep, from, size);
    memmove(from, from + size, to - from - size);
    memcpy(to - size, keep, size);
}
void RotateBack(P from, P to, size_t size) {
    unsigned char keep[0x30];
    memcpy(keep, to - size, size);
    memmove(from + size, from, to - from - size);
    memcpy(from, keep, size);
}

template <typename F, typename S> bool TakeOne(List* list, size_t size, F&& game, S&& same) {
    const P begin = list->begin, end = list->end;
    for (P at = begin; at != end; at += size) {
        if (!same(at)) continue;
        Rotate(at, end, size);
        list->begin = end - size;
        game();
        list->begin = begin;
        if (list->end != end) { ++g_flagCount.entriesTaken; return true; }
        RotateBack(at, end, size);
    }
    return false;
}
const auto kAnyEntry = [](P) { return true; };

void(__fastcall* g_changeInitiation)(P, int, int);
void __fastcall DetourChangeInitiation(P religion, int yield, int change) {
    if (!g_flagsOn || change >= 0) return g_changeInitiation(religion, yield, change);
    TakeOne(&At<List>(religion, 0x40), 8, [&] { g_changeInitiation(religion, yield, change); }, kAnyEntry);
}
void(__fastcall* g_removeTerrainYield)(P, int, int, void*);
void __fastcall DetourRemoveTerrainYield(P city, int a, int b, void* amount) {
    if (!g_flagsOn) return g_removeTerrainYield(city, a, b, amount);
    TakeOne(Edit(city + 0x830), 0xc, [&] { g_removeTerrainYield(city, a, b, amount); }, kAnyEntry);
}

const size_t kAdjacencySize = 0x30;
bool SameAdjacency(P a, P b) { return !memcmp(a, b, 0x12) && !memcmp(a + 0x14, b + 0x14, 0x10); }
template <typename F> void TakeAdjacency(P city, F&& game) {
    const size_t before = Edit(city + 0x800)->end - Edit(city + 0x800)->begin;
    P effect = g_ending ? Effect(g_ending) : nullptr;
    if (effect && g_endingFor) Slot<char(__fastcall*)(void*, void*, int)>(effect, 0x28)(effect, g_endingFor, At<int>(g_ending, 0xe8));
    List* list = Edit(city + 0x800);
    if (static_cast<size_t>(list->end - list->begin) != before + kAdjacencySize) { TakeOne(list, kAdjacencySize, game, kAnyEntry); return; }
    unsigned char wanted[kAdjacencySize];
    memcpy(wanted, list->end - kAdjacencySize, kAdjacencySize);
    for (int i = 0; i < 2; ++i) TakeOne(Edit(city + 0x800), kAdjacencySize, game, [&](P e) { return SameAdjacency(e, wanted); });
}
void(__fastcall* g_removeAdjacency)(P, int, int, int, char, int, char, int);
void __fastcall DetourRemoveAdjacency(P city, int a, int b, int c, char d, int e, char f, int g) {
    if (!g_flagsOn) return g_removeAdjacency(city, a, b, c, d, e, f, g);
    TakeAdjacency(city, [&] { g_removeAdjacency(city, a, b, c, d, e, f, g); });
}
void(__fastcall* g_removeImprovementAdjacency)(P, int, int, int);
void __fastcall DetourRemoveImprovementAdjacency(P city, int a, int b, int c) {
    if (!g_flagsOn) return g_removeImprovementAdjacency(city, a, b, c);
    TakeAdjacency(city, [&] { g_removeImprovementAdjacency(city, a, b, c); });
}

template <typename E, typename S> bool TakeNumber(P list, S&& same) {
    E* data = At<E*>(list, 0);
    int& count = At<int>(list, 0x10);
    for (int i = 0; i < count; ++i) {
        if (!same(data[i])) continue;
        memmove(data + i, data + i + 1, (count - i - 1) * sizeof(E));
        --count;
        return true;
    }
    return false;
}
struct Pair { int a, b; };
void(__fastcall* g_removeFeatureDistrict)(P, int, int);
void __fastcall DetourRemoveFeatureDistrict(P queue, int feature, int district) {
    if (!g_flagsOn) return g_removeFeatureDistrict(queue, feature, district);
    TakeNumber<Pair>(queue + 0x378, [&](const Pair& p) { return p.a == feature && p.b == district; });
}
void(__fastcall* g_removeUnitUnlock)(P, int);
void __fastcall DetourRemoveUnitUnlock(P units, int type) {
    if (!g_flagsOn) return g_removeUnitUnlock(units, type);
    TakeNumber<int>(reinterpret_cast<P>(Edit(units + 0x278)), [&](int t) { return t == type; });
}

enum ListKind { kAdjacency, kValidTerrain, kTerrainYield, kFeatureDistrict, kUnitUnlock, kHappiness, kNextToImprovement, kTerrainClass, kInitiation, kChop,
                kPersonBoost, kTourismFavor, kBannedAction, kDiplomaticYield, kCounterSpy, kListKinds };
const struct { size_t part, variable, inside, size; bool numbers; } kLists[kListKinds] = {
    {0, 0x800, 0, 0x30, false}, {0, 0x770, 0, 8, false}, {0, 0x830, 0, 0xc, false}, {0, 0x10c0, 0x378, 8, true}, {0x6c8, 0x278, 0, 4, true}, {0, 0x710, 0, 0x14, false},
    {0, 0x740, 0, 0x10, false}, {0, 0x7a0, 0, 0xc, false}, {0, 0x9e8, 0x40, 8, false}, {0, 0x5b0, 0, 0x10, false}, {0x740, 0x238, 0, 8, false},
    {0x6f0, 0x6a8, 0, 8, false}, {0x6e0, 0x1fb8, 0, 8, false}, {0x6e0, 0x1ef8, 0, 0x14, false}, {0x6f8, 0x1b8, 0, 0xc, false}};
bool Same(ListKind kind, const void* a, const void* b) {
    const P x = static_cast<P>(const_cast<void*>(a)), y = static_cast<P>(const_cast<void*>(b));
    switch (kind) {
    case kAdjacency: return SameAdjacency(x, y);
    case kPersonBoost: return !memcmp(x, y, 6);
    case kDiplomaticYield: return !memcmp(x, y, 0x11);
    case kChop: return !memcmp(x, y, 5) && (x[4] || !memcmp(x + 8, y + 8, 8));
    default: return !memcmp(x, y, kLists[kind].size);
    }
}
bool TakeOut(ListKind kind, List* list, const void* wanted) {
    const size_t size = kLists[kind].size;
    for (P e = list->begin; e != list->end; e += size) {
        if (!Same(kind, e, wanted)) continue;
        memmove(e, e + size, list->end - e - size);
        list->end -= size;
        ++g_flagCount.entriesTaken;
        return true;
    }
    return false;
}
void(__fastcall* g_removeHappiness)(P, int, int, int, int, int);
void __fastcall DetourRemoveHappiness(P city, int happiness, int yield, int person, int amount, int points) {
    if (!g_flagsOn) return g_removeHappiness(city, happiness, yield, person, amount, points);
    const int wanted[] = {happiness, person, yield, amount, points};
    TakeOut(kHappiness, Edit(city + 0x710), wanted);
}
void(__fastcall* g_removeValidTerrain)(P, int, int);
void __fastcall DetourRemoveValidTerrain(P city, int improvement, int terrain) {
    if (!g_flagsOn) return g_removeValidTerrain(city, improvement, terrain);
    const int wanted[] = {terrain, improvement};
    TakeOut(kValidTerrain, Edit(city + 0x770), wanted);
}
void(__fastcall* g_removeNextToImprovement)(P, int, int, int, int);
void __fastcall DetourRemoveNextToImprovement(P city, int a, int b, int c, int amount) {
    if (!g_flagsOn) return g_removeNextToImprovement(city, a, b, c, amount);
    const int wanted[] = {a, b, c, amount};
    TakeOut(kNextToImprovement, Edit(city + 0x740), wanted);
}
void(__fastcall* g_removeTerrainClass)(P, int, int, int);
void __fastcall DetourRemoveTerrainClass(P city, int yield, int improvement, int minusAmount) {
    if (!g_flagsOn) return g_removeTerrainClass(city, yield, improvement, minusAmount);
    const int wanted[] = {improvement, yield, -minusAmount};
    TakeOut(kTerrainClass, Edit(city + 0x7a0), wanted);
}
void(__fastcall* g_removeChop)(P, int, char, int);
void __fastcall DetourRemoveChop(P player, int feature, char ban, int yield) {
    if (!g_flagsOn || !g_ending) return g_removeChop(player, feature, ban, yield);
    const int wanted[] = {feature, ban, yield, At<int>(Effect(g_ending), 8)};
    TakeOut(kChop, Edit(player + 0x5b0), wanted);
}
void(__fastcall* g_removePersonBoost)(P, int, char, char);
void __fastcall DetourRemovePersonBoost(P points, int person, char tech, char others) {
    if (!g_flagsOn) return g_removePersonBoost(points, person, tech, others);
    const struct { int person; char tech, others; } wanted = {person, tech, others};
    TakeOut(kPersonBoost, Edit(points + 0x238), &wanted);
}
void(__fastcall* g_removeGrievance)(P, int, int);
void __fastcall DetourRemoveGrievance(P governor, int a, int b) {
    if (!g_flagsOn) return g_removeGrievance(governor, a, b);
    const int wanted[] = {a, b};
    TakeOut(kTourismFavor, &At<List>(governor, 0xa0), wanted);
}
void(__fastcall* g_removeTourismFavor)(P, int, int);
void __fastcall DetourRemoveTourismFavor(P culture, int a, int b) {
    if (!g_flagsOn) return g_removeTourismFavor(culture, a, b);
    const int wanted[] = {a, b};
    TakeOut(kTourismFavor, Edit(culture + 0x6a8), wanted);
}
void(__fastcall* g_removeBannedAction)(P, int, int);
void __fastcall DetourRemoveBannedAction(P diplomacy, int a, int b) {
    if (!g_flagsOn) return g_removeBannedAction(diplomacy, a, b);
    const int wanted[] = {a, b};
    TakeOut(kBannedAction, Edit(diplomacy + 0x1fb8), wanted);
}
void(__fastcall* g_removeDiplomaticYield)(P, int, int, int, int, char);
void __fastcall DetourRemoveDiplomaticYield(P diplomacy, int a, int b, int c, int d, char stacks) {
    if (!g_flagsOn) return g_removeDiplomaticYield(diplomacy, a, b, c, d, stacks);
    const int wanted[] = {a, b, c, d, stacks};
    TakeOut(kDiplomaticYield, Edit(diplomacy + 0x1ef8), wanted);
}
void(__fastcall* g_removeCounterSpy)(P, int, int, int);
void __fastcall DetourRemoveCounterSpy(P espionage, int yield, int amount, int levels) {
    if (!g_flagsOn) return g_removeCounterSpy(espionage, yield, amount, levels);
    const int wanted[] = {yield, amount, levels};
    TakeOut(kCounterSpy, Edit(espionage + 0x1b8), wanted);
}

char Number(P object, size_t variable, size_t offset, int change) { At<int>(reinterpret_cast<P>(Edit(object + variable)), offset) += change; return 1; }
char __fastcall EndFreshWater(P, P city) { return Number(city, 0x960, 0x98, -1); }
char __fastcall EndPromotion(P, P unit) { return Number(unit, 0x960, 0x18, -1); }
char __fastcall EndFlanking(P effect, P unit) { return Number(unit, 0x790, 0xc, -At<int>(effect, 8)); }
char __fastcall EndSupport(P effect, P unit) { return Number(unit, 0x790, 0x10, -At<int>(effect, 8)); }
template <typename T> char With(P effect, size_t offset, T value, uintptr_t code, P target) {
    T& at = At<T>(effect, offset);
    const T was = at;
    at = value;
    const char answer = reinterpret_cast<char(__fastcall*)(P, P)>(g_host.base + code)(effect, target);
    at = was;
    return answer;
}
char __fastcall EndEmergency(P effect, P player) { return With(effect, 0xc, -At<int>(effect, 0xc), 0x888900, player); }
char __fastcall EndPersonYield(P effect, P player) {
    const int wanted[] = {At<int>(effect, 0x10), At<int>(effect, 8), At<int>(effect, 0xc), At<int>(effect, 0x14)};
    return TakeOut(kNextToImprovement, Edit(At<P>(player, 0x740) + 0x1d8), wanted);
}
char __fastcall EndProgress(P effect, P player) { return With(effect, 8, 0, 0x83dee0, player); }
char __fastcall EndTerrainCost(P effect, P unit) { return With<char>(effect, 8, !At<char>(effect, 8), 0x80d600, unit); }
char __fastcall EndPopulation(P, P player) {
    int none = 0;
    Fn<void(__fastcall*)(P, int*, char)>(kCodeAssignNumber)(At<P>(player, 0x6d0) + 0x1b0, &none, 0);
    return 1;
}

struct Numbers { int* data; P unused; int count; };
int*(__fastcall* g_delegationYield)(P, int, int);
int*(__fastcall* g_embassyYield)(P, int, int);
int* AddYield(int*(__fastcall* game)(P, int, int), P diplomacy, size_t variable, int amount, int yield) {
    Numbers* cells = reinterpret_cast<Numbers*>(Edit(diplomacy + variable));
    const std::vector<int> before(cells->data, cells->data + cells->count);
    int* cell = game(diplomacy, amount, yield);
    const size_t place = cell ? static_cast<size_t>(cell - cells->data) : before.size();
    if (place < before.size()) *cell = before[place] + amount;
    return cell;
}
int* __fastcall DetourDelegationYield(P d, int amount, int yield) { return g_flagsOn ? AddYield(g_delegationYield, d, 0x10d0, amount, yield) : g_delegationYield(d, amount, yield); }
int* __fastcall DetourEmbassyYield(P d, int amount, int yield) { return g_flagsOn ? AddYield(g_embassyYield, d, 0x1100, amount, yield) : g_embassyYield(d, amount, yield); }

struct ListEffect { const char* name; uintptr_t table, base, apply, remove; ListKind kind; };
struct DiplomacyEffect { const char* name; uintptr_t table, base, apply, remove; size_t variable; };
#include "EffectFlagsTables.inc"

int ValueOf(P effect, ValueKind kind) {
    return kind == kByte8 ? At<unsigned char>(effect, 8) : kind == kByte12 ? At<unsigned char>(effect, 0xc) : kind == kInt8 ? At<int>(effect, 8) : 1;
}
struct Source { P modifier; Ref object; int value; };
struct Sources { std::vector<P> order; std::unordered_map<P, std::vector<Source>> of; };
template <typename V> void Gather(P system, uintptr_t table, uintptr_t base, Sources& into, V&& value) {
    const auto all = g_index->byTable.find(g_host.base + table);
    if (all == g_index->byTable.end()) return;
    for (const int id : all->second) {
        P modifier = Find(system, id);
        if (!modifier || !Effect(modifier) || At<P>(Effect(modifier), 0) != all->first || !Running(modifier)) continue;
        for (Ref* s = At<Ref*>(modifier, 0x188); s != At<Ref*>(modifier, 0x190); ++s) {
            P target = *s ? Target(base, s) : nullptr;
            if (!target) continue;
            std::vector<Source>& list = into.of[target];
            if (list.empty()) into.order.push_back(target);
            list.push_back({modifier, *s, value(modifier)});
        }
    }
}
template <typename F> void ForTargets(P system, const SetEffect& effect, F&& f) {
    Sources all;
    Gather(system, effect.table, effect.base, all, [&](P m) { return ValueOf(Effect(m), effect.value); });
    for (P target : all.order) f(all.of[target]);
}
bool Agree(const std::vector<Source>& list) {
    return std::all_of(list.begin(), list.end(), [&](const Source& s) { return s.value == list[0].value; });
}

void RepairValues(P system) {
    for (const SetEffect& effect : kSetEffects)
        ForTargets(system, effect, [](std::vector<Source>& list) {
            if (!Agree(list)) { ++g_flagCount.repairSkipped; return; }
            for (Source& s : list) g_flagCount.repaired += ApplyAgain(s.modifier, s.object);
        });
}

bool Limited(P modifier) {
    P definition = At<P>(modifier, 0x168);
    return definition && Slot<unsigned short(__fastcall*)(P)>(definition, 0x40)(definition) != 0;
}
List* ListOf(ListKind kind, P target) {
    const auto& where = kLists[kind];
    return reinterpret_cast<List*>(reinterpret_cast<P>(Edit((where.part ? At<P>(target, where.part) : target) + where.variable)) + where.inside);
}
struct Entries { P data; size_t count; };
Entries Look(ListKind kind, List* list) {
    const size_t size = kLists[kind].size;
    return kLists[kind].numbers ? Entries{list->begin, At<unsigned>(list, 0x10)} : Entries{list->begin, static_cast<size_t>(list->end - list->begin) / size};
}
void DropLast(ListKind kind, List* list) {
    if (kLists[kind].numbers) --At<int>(list, 0x10);
    else if (kind == kAdjacency) Fn<P(__fastcall*)(List*, P, P)>(kCodeEraseAdjacency)(list, list->end - kAdjacencySize, list->end);
    else list->end -= kLists[kind].size;
}
template <typename F> void ForLists(P system, F&& f) {
    for (int k = 0; k < kListKinds; ++k) {
        const ListKind kind = static_cast<ListKind>(k);
        const size_t size = kLists[kind].size;
        Sources all;
        for (const ListEffect& e : kListEffects)
            if (e.kind == kind) Gather(system, e.table, e.base, all, [](P) { return 0; });
        for (P target : all.order) {
            std::vector<Source>& sources = all.of[target];
            std::stable_sort(sources.begin(), sources.end(), [](const Source& a, const Source& b) { return At<int>(a.modifier, 0xe8) < At<int>(b.modifier, 0xe8); });
            std::vector<unsigned char> wanted;
            std::vector<Source> who;
            for (Source& s : sources) {
                if (Limited(s.modifier)) { ++g_flagCount.limited; continue; }
                List* list = ListOf(kind, target);
                const size_t before = Look(kind, list).count;
                ApplyAgain(s.modifier, s.object);
                const Entries now = Look(kind, list);
                if (now.count != before + 1) continue;
                wanted.insert(wanted.end(), now.data + before * size, now.data + now.count * size);
                who.push_back(s);
                DropLast(kind, list);
            }
            f(kind, target, who, wanted);
        }
    }
}

std::vector<size_t> Missing(ListKind kind, P target, const std::vector<unsigned char>& wanted) {
    const size_t size = kLists[kind].size, n = wanted.size() / size;
    const Entries there = Look(kind, ListOf(kind, target));
    std::vector<size_t> missing;
    std::vector<bool> used(there.count);
    for (size_t i = 0; i < n; ++i) {
        size_t e = 0;
        while (e < there.count && (used[e] || !Same(kind, there.data + e * size, wanted.data() + i * size))) ++e;
        if (e < there.count) used[e] = true; else missing.push_back(i);
    }
    return missing;
}
void RepairLists(P system) {
    ForLists(system, [](ListKind kind, P target, std::vector<Source>& sources, const std::vector<unsigned char>& wanted) {
        for (const size_t i : Missing(kind, target, wanted)) g_flagCount.entriesBack += ApplyAgain(sources[i].modifier, sources[i].object);
    });
}
void RepairDiplomacy(P system) {
    for (const DiplomacyEffect& e : kDiplomacyEffects) {
        Sources all;
        Gather(system, e.table, e.base, all, [](P) { return 0; });
        for (int i = 0; i < 64; ++i) {
            P player = Fn<P(__fastcall*)(int)>(kCodeEditPlayer)(i);
            if (!player || !At<P>(player, 0x6e0)) continue;
            const auto found = all.of.find(player);
            const bool some = found != all.of.end();
            if (some && std::any_of(found->second.begin(), found->second.end(), [](const Source& s) { return Limited(s.modifier); })) continue;
            Numbers* cells = reinterpret_cast<Numbers*>(Edit(At<P>(player, 0x6e0) + e.variable));
            const std::vector<int> before(cells->data, cells->data + cells->count);
            for (int c = 0; c < cells->count; ++c) if (some || cells->data[c] < 0) cells->data[c] = 0;
            if (some) for (Source& s : found->second) ApplyAgain(s.modifier, s.object);
            for (int c = 0; c < cells->count; ++c) g_flagCount.yieldsBack += cells->data[c] != before[c];
        }
    }
}
P System() {
    P game = g_flagsOn ? Game() : nullptr;
    P effects = game ? Fn<P(__fastcall*)(void*)>(kCodeEffects)(game) : nullptr;
    return effects ? At<P>(effects, 0) : nullptr;
}

}

void EffectFlagsTurnStart() {
    P system = System();
    if (!system || !g_repairDue) return;
    g_repairDue = false;
    LARGE_INTEGER frequency, start, end;
    QueryPerformanceFrequency(&frequency);
    QueryPerformanceCounter(&start);
    g_repairing = true;
    *g_index = Index();
    Refresh(system);
    RepairValues(system);
    RepairLists(system);
    RepairDiplomacy(system);
    g_repairing = false;
    *g_index = Index();
    QueryPerformanceCounter(&end);
    g_flagCount.repairMs = (end.QuadPart - start.QuadPart) * 1e3 / frequency.QuadPart;
}
void ForgetEffectFlags() { *g_index = Index(); g_repairDue = true; }
void DescribeShared() {
    if (P system = System()) {
        Refresh(system);
        for (const SetEffect& effect : kSetEffects) {
            int targets = 0, shared = 0, differ = 0;
            ForTargets(system, effect, [&](std::vector<Source>& l) { ++targets; shared += l.size() > 1; differ += !Agree(l); });
            if (targets) Log("SHARED %s targets %d with several sources %d of which differ %d", effect.name, targets, shared, differ);
        }
    }
}
void DescribeLists() {
    P system = System();
    if (!system) return;
    g_repairing = true;
    *g_index = Index();
    Refresh(system);
    int n[kListKinds][5] = {};
    ForLists(system, [&](ListKind kind, P target, std::vector<Source>& sources, const std::vector<unsigned char>& wanted) {
        const size_t missing = Missing(kind, target, wanted).size(), there = Look(kind, ListOf(kind, target)).count;
        const int add[] = {1, static_cast<int>(sources.size()), static_cast<int>(there), static_cast<int>(missing), static_cast<int>(there + missing - sources.size())};
        for (int i = 0; i < 5; ++i) n[kind][i] += add[i];
        for (const size_t i : Missing(kind, target, wanted)) if (n[kind][3] < 12) { P d = At<P>(sources[i].modifier, 0x168); Log("MISSING kind %d modifier %d %s", kind, At<int>(sources[i].modifier, 0xe8), d ? Slot<const std::string&(__fastcall*)(P)>(d, 8)(d).c_str() : "?"); }
    });
    for (int k = 0; k < kListKinds; ++k) if (n[k][0]) Log("ENTRIES kind %d targets %d sources %d there %d missing %d without source %d (limited sources so far %lld)", k, n[k][0], n[k][1], n[k][2], n[k][3], n[k][4], g_flagCount.limited);
    g_repairing = false;
    *g_index = Index();
}
FlagStats GetFlagStats() { return g_flagCount; }

bool InstallEffectFlags(const EffectsHost& host) {
    g_host = host;
    g_flagsOn = false;
    static const CodeRef* const codes[] = {
        &kCodeCityApply, &kCodeUnitApply, &kCodePlayerApply, &kCodeRemoveEffect, &kCodeRemoveEffects, &kCodeNextModifierId,
        &kCodeAddAdjacency, &kCodeRemoveAdjacency, &kCodeRemoveImprovementAdjacency, &kCodeRemoveTerrainYield, &kCodeRemoveFeatureDistrict,
        &kCodeRemoveUnitUnlock, &kCodeChangeInitiation, &kCodeRemoveHappiness, &kCodeRemoveValidTerrain, &kCodeEraseAdjacency,
        &kCodeEraseTerrainYield, &kCodeEditVariable, &kCodeEffects, &kCodeEditMap, &kCodeEditPlayer, &kCodeRemoveNextToImprovement, &kCodeRemoveTerrainClass, &kCodeRemoveChop,
        &kCodeRemovePersonBoost, &kCodeRemoveGrievance, &kCodeRemoveTourismFavor, &kCodeRemoveBannedAction, &kCodeRemoveDiplomaticYield, &kCodeRemoveCounterSpy,
        &kCodeDelegationYield, &kCodeEmbassyYield, &kCodeAssignNumber};
    if (!AllMatch(kName, codes) || !CommonCode()) return false;
    for (const CodeRef& code : kSetEffectCode)
        if (!Matches(code)) { Log("%s: code mismatch at 0x%llx - this fix is not installed", kName, static_cast<unsigned long long>(code.rva)); return false; }
    const auto fits = [](const auto& e) {
        if (TableEntry(e.table, 0x28) == e.base && TableEntry(e.table, 0x60) == e.apply && TableEntry(e.table, 0x68) == e.remove) return true;
        Log("%s: table of %s differs - this fix is not installed", kName, e.name);
        return false;
    };
    for (const SetEffect& e : kSetEffects) if (fits(e)) (*g_set)[g_host.base + e.table] = &e; else return false;
    for (const ListEffect& e : kListEffects) if (fits(e)) (*g_forRepair)[g_host.base + e.table] = true; else return false;
    for (const DiplomacyEffect& e : kDiplomacyEffects) if (fits(e)) (*g_forRepair)[g_host.base + e.table] = true; else return false;
    for (const OwnEnd& e : kOwnEnds) {
        if (!fits(e)) return false;
        Replaced& r = (*g_ends)[g_host.base + e.table];
        r.effect = &e;
        memcpy(r.slots, g_host.base + e.table - 8, sizeof(r.slots));
        r.slots[1 + 0x68 / 8] = Any(e.end);
    }
    const struct { const CodeRef& code; void* detour; void** original; } hooks[] = {
        {kCodeRemoveEffect, Any(&DetourRemoveEffect), reinterpret_cast<void**>(&g_removeEffect)},
        {kCodeRemoveAdjacency, Any(&DetourRemoveAdjacency), reinterpret_cast<void**>(&g_removeAdjacency)},
        {kCodeRemoveImprovementAdjacency, Any(&DetourRemoveImprovementAdjacency), reinterpret_cast<void**>(&g_removeImprovementAdjacency)},
        {kCodeRemoveTerrainYield, Any(&DetourRemoveTerrainYield), reinterpret_cast<void**>(&g_removeTerrainYield)},
        {kCodeRemoveFeatureDistrict, Any(&DetourRemoveFeatureDistrict), reinterpret_cast<void**>(&g_removeFeatureDistrict)},
        {kCodeRemoveUnitUnlock, Any(&DetourRemoveUnitUnlock), reinterpret_cast<void**>(&g_removeUnitUnlock)},
        {kCodeChangeInitiation, Any(&DetourChangeInitiation), reinterpret_cast<void**>(&g_changeInitiation)},
        {kCodeRemoveHappiness, Any(&DetourRemoveHappiness), reinterpret_cast<void**>(&g_removeHappiness)},
        {kCodeRemoveValidTerrain, Any(&DetourRemoveValidTerrain), reinterpret_cast<void**>(&g_removeValidTerrain)},
        {kCodeRemoveNextToImprovement, Any(&DetourRemoveNextToImprovement), reinterpret_cast<void**>(&g_removeNextToImprovement)},
        {kCodeRemoveTerrainClass, Any(&DetourRemoveTerrainClass), reinterpret_cast<void**>(&g_removeTerrainClass)},
        {kCodeRemoveChop, Any(&DetourRemoveChop), reinterpret_cast<void**>(&g_removeChop)},
        {kCodeRemovePersonBoost, Any(&DetourRemovePersonBoost), reinterpret_cast<void**>(&g_removePersonBoost)},
        {kCodeRemoveGrievance, Any(&DetourRemoveGrievance), reinterpret_cast<void**>(&g_removeGrievance)},
        {kCodeRemoveTourismFavor, Any(&DetourRemoveTourismFavor), reinterpret_cast<void**>(&g_removeTourismFavor)},
        {kCodeRemoveBannedAction, Any(&DetourRemoveBannedAction), reinterpret_cast<void**>(&g_removeBannedAction)},
        {kCodeRemoveDiplomaticYield, Any(&DetourRemoveDiplomaticYield), reinterpret_cast<void**>(&g_removeDiplomaticYield)},
        {kCodeRemoveCounterSpy, Any(&DetourRemoveCounterSpy), reinterpret_cast<void**>(&g_removeCounterSpy)},
        {kCodeDelegationYield, Any(&DetourDelegationYield), reinterpret_cast<void**>(&g_delegationYield)},
        {kCodeEmbassyYield, Any(&DetourEmbassyYield), reinterpret_cast<void**>(&g_embassyYield)}};
    for (const auto& h : hooks) if (!Hook(kName, h.code, h.detour, h.original)) return false;
    return g_flagsOn = HookTurnStart(kName);
}
bool SharedEffectsOn() { return g_flagsOn; }

}

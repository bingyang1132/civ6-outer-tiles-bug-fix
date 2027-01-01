#include <functional>
#include <vector>
#include "Exact.h"
#include "Fractions.h"
#include "PrecisionFixes.h"

namespace plotfix {
namespace {

const char kFix[] = "ProductionPrecision";
bool g_on = false;

const size_t kQueue = 0x10d0;
const size_t kUnits = 0x2c0, kBuildings = 0x2a8, kDistricts = 0x2d8, kProjects = 0x2f0,
             kDistrictFeature = 0x330, kWonderFeature = 0x348,
             kWonders = 0x308, kRiverWonder = 0x30c, kRiverDistrict = 0x310,
             kAllBuildings = 0x314, kNotWonders = 0x318,
             kAllUnits = 0x31c, kAllDistricts = 0x320,
             kNearRiverBuilding = 0x324, kNearRiverDistrict = 0x328;
bool IsList(size_t field) { return field < kWonders || field >= kDistrictFeature; }
Span Field(P queue, size_t field) {
    if (IsList(field)) return {At<int*>(queue, field), At<unsigned>(queue, field + 0x10)};
    return {&At<int>(queue, field), field == kAllBuildings ? 2u : 1u};
}
int Base(size_t field) { return field == kUnits ? 0 : 256; }

int Given(P queue, size_t field, int index = 0) { return Halves(Field(queue, field).data[index] - Base(field)); }
template <size_t F> const Place kInQueue = {[](P city) { return Field(city + kQueue, F); }, F == kUnits ? 0 : 256, false};

struct Production {
    static constexpr const char* kName = kFix;
    static bool On() { return g_on; }
    static const StoredEffect kEffects[20];
};
const StoredEffect Production::kEffects[20] = {
    {&kCodeUnitClassOn, &kCodeUnitClassOff, &kInQueue<kUnits>, 0x28}, {&kCodeMilitaryOn, &kCodeMilitaryOff, &kInQueue<kUnits>, 8},
    {&kCodeUnitTagOn, &kCodeUnitTagOff, &kInQueue<kUnits>, 0x2c},
    {&kCodeBuildingsOn, &kCodeBuildingsOff, &kInQueue<kBuildings>, 0x20}, {&kCodeWonderEraOn, &kCodeWonderEraOff, &kInQueue<kBuildings>, 8},
    {&kCodeEachDistrictOn, &kCodeEachDistrictOff, &kInQueue<kDistricts>, 8}, {&kCodeOneDistrictOn, &kCodeOneDistrictOff, &kInQueue<kDistricts>, 0xc},
    {&kCodeProjectsOn, &kCodeProjectsOff, &kInQueue<kProjects>, 8}, {&kCodeSpaceRaceOn, &kCodeSpaceRaceOff, &kInQueue<kProjects>, 8},
    {&kCodeProjectEffectOn, &kCodeProjectEffectOff, &kInQueue<kProjects>, 0xc},
    {&kCodeDistrictNatureOn, &kCodeDistrictNatureOff, &kInQueue<kDistrictFeature>, 0xc}, {&kCodeWonderNatureOn, &kCodeWonderNatureOff, &kInQueue<kWonderFeature>, 0xc},
    {&kCodeWondersOn, &kCodeWondersOff, &kInQueue<kWonders>, 8}, {&kCodeRiverWonderOn, &kCodeRiverWonderOff, &kInQueue<kRiverWonder>, 8},
    {&kCodeRiverDistrictOn, &kCodeRiverDistrictOff, &kInQueue<kRiverDistrict>, 0xc}, {&kCodeAllBuildingsOn, &kCodeAllBuildingsOff, &kInQueue<kAllBuildings>, 8},
    {&kCodeAllUnitsOn, &kCodeAllUnitsOff, &kInQueue<kAllUnits>, 8}, {&kCodeAllDistrictsOn, &kCodeAllDistrictsOff, &kInQueue<kAllDistricts>, 8},
    {&kCodeRiverBuildingOn, &kCodeRiverBuildingOff, &kInQueue<kNearRiverBuilding>, 8}, {&kCodeNearRiverDistrictOn, &kCodeNearRiverDistrictOff, &kInQueue<kNearRiverDistrict>, 8}};

EffectCode g_activeBuilding[2];
template <bool End> long long __fastcall DetourActiveBuilding(P effect, P city) {
    if (!g_on || !effect || !city) return g_activeBuilding[End](effect, city);
    const int building = At<int>(effect, 8), halves = 2 * At<int>(effect, 0xc) + Half(effect);
    if (building < 0 || static_cast<unsigned>(building) >= Field(city + kQueue, kBuildings).count) return 1;
    const int before = Field(city + kQueue, kBuildings).data[building];
    const long long answer = g_activeBuilding[End](effect, city);
    Settle(Field(city + kQueue, kBuildings).data[building], before, 256, End ? -halves : halves);
    return answer;
}

const size_t kPlayerUnits = 0x210;
const Place kOfPlayer = {[](P player) { P units = At<P>(player, 0x6c8); return Span{At<int*>(units, kPlayerUnits), At<unsigned>(units, kPlayerUnits + 0x10)}; }, 256, true};
EffectCode g_unitList[2][2];
template <bool Player, bool End> long long __fastcall DetourUnitList(P effect, P owner) {
    if (!g_on || !effect || !owner) return g_unitList[Player][End](effect, owner);
    const Place& place = Player ? kOfPlayer : kInQueue<kUnits>;
    Span list = place.find(owner);
    const std::vector<int> before(list.data, list.data + list.count);
    const long long answer = g_unitList[Player][End](effect, owner);
    const unsigned given = At<unsigned>(effect, 0x30);
    if (!given) return answer;
    list = place.find(owner);
    std::vector<int> halves(before.size());
    P player = Player ? owner : Fn<P(__fastcall*)(int)>(kCodeEditPlayer)(At<int>(owner, 0xd8));
    const int* own = At<const int*>(At<P>(player, 0x6c8), 0x128);
    for (unsigned i = 0; i < At<unsigned>(effect, 0x18); ++i) {
        const int type = At<const int*>(effect, 8)[i], unit = type < 0 ? -1 : own[type];
        if (unit < 0 || static_cast<size_t>(unit) >= halves.size()) continue;
        const unsigned at = i < given ? i : 0;
        const int amount = 2 * At<const int*>(effect, 0x20)[at] + Half(effect, at);
        halves[unit] += End ? -amount : amount;
    }
    for (size_t i = 0; i < halves.size() && i < list.count; ++i)
        if (halves[i] || list.data[i] != before[i]) Settle(list.data[i], before[i], place.base, halves[i]);
    return answer;
}

const size_t kDistrictBuildings = 0x3b8;
EffectCode g_districtBuildings[2];
template <bool End> long long __fastcall DetourDistrictBuildings(P effect, P city) {
    if (!g_on || !effect || !city) return g_districtBuildings[End](effect, city);
    const int district = At<int>(effect, 8), rest = Fraction(effect, 0);
    if (district >= 0 && rest) AddToCity(city, kDistrictSlot + district, End ? -rest : rest);
    return g_repair.recording ? 1 : g_districtBuildings[End](effect, city);
}

P City(P queue) { return At<P>(queue, 0x1e8); }
P Player(P queue) { return Fn<P(__fastcall*)(int)>(kCodeEditPlayer)(At<int>(City(queue), 0xd8)); }
const unsigned kBonusAll = 0xc1a005d2, kBonusWonder = 0x5953bf98, kBonusDistrict = 0x112d393, kBonusUnit = 0x3d5ff1a2;
int FlatBonus(P player, unsigned kind) {
    return 2 * Fn<int(__fastcall*)(P, unsigned)>(kCodeFlatBonus)(Fn<P(__fastcall*)(P)>(kCodeBonuses)(player), kind);
}
P Row(const CodeRef& definitions, int index) {
    P* rows = Fn<P*(__fastcall*)()>(definitions)();
    return index >= 0 && index < reinterpret_cast<P*>(rows[1]) - reinterpret_cast<P*>(rows[0]) ? reinterpret_cast<P*>(rows[0])[index] : nullptr;
}
bool AtRiver(P queue, const CodeRef& question, int index) { return Fn<char(__fastcall*)(P, int)>(question)(queue, index) != 0; }

void Nature(Share& share, P queue, int index, size_t places, size_t field) {
    if (index < 0 || static_cast<unsigned>(index) >= At<unsigned>(queue, places + 0x10)) return;
    P map = Map();
    P plot = map ? Slot<P(__fastcall*)(P, int)>(map, 0x60)(map, At<const short*>(queue, places)[index]) : nullptr;
    if (!plot) return;
    const Span list = Field(queue, field);
    std::function<void(const void*)> visit = [&share, list](const void* at) {
        const int feature = At<short>(const_cast<void*>(at), 0x3c);
        if (feature >= 0 && static_cast<unsigned>(feature) < list.count && list.data[feature] > 256) share.Halves(Halves(list.data[feature] - 256));
    };
    Fn<void(__fastcall*)(P, P, int, std::function<void(const void*)>)>(kCodeNeighbours)(map, plot, 1, visit);
}

Share BuildingShare(P queue, int building, P row, int extra) {
    Share share;
    P player = Player(queue);
    int flat = FlatBonus(player, kBonusAll);
    if (At<unsigned char>(row, 0x158) & 0x40) {
        share.Halves(Given(queue, kWonders));
        if (AtRiver(queue, kCodeWonderAtRiver, building)) share.Halves(Given(queue, kRiverWonder));
        Nature(share, queue, building, 0x290, kWonderFeature);
        flat += FlatBonus(player, kBonusWonder);
    } else {
        int river = 256;
        Fn<int*(__fastcall*)(P, int*, int)>(kCodeRiverBuilding)(queue, &river, building);
        if (river > 256) share.Halves(Halves(river - 256));
        share.Halves(Given(queue, kNotWonders));
    }
    share.Halves(static_cast<long long>(Given(queue, kBuildings, building)) + extra);
    share.Halves(flat);
    if (At<char>(row, 0xf8) && At<P>(row, 0x100)) {
        const int district = At<int>(At<P>(row, 0x218), 0x14);
        long long hundredths = district < 0 ? 0 : HundredthsOf(City(queue), kDistrictSlot + district);
        for (const int* e = At<const int*>(queue, kDistrictBuildings); e != At<const int*>(queue, kDistrictBuildings + 8); e += 2) if (e[0] == district) hundredths += 100ll * e[1];
        share.Times(10000 + hundredths, 10000);
    }
    return share;
}
Share DistrictShare(P queue, int district, P plot) {
    Share share;
    P player = Player(queue);
    share.Halves(Given(queue, kDistricts, district));
    share.Halves(static_cast<long long>(FlatBonus(player, kBonusDistrict)) + FlatBonus(player, kBonusAll));
    if (AtRiver(queue, kCodeDistrictAtRiver, district)) share.Halves(Given(queue, kRiverDistrict));
    Nature(share, queue, district, 0x278, kDistrictFeature);
    int river = 256;
    Fn<int*(__fastcall*)(P, int*, int, P)>(kCodeNearRiverDistrict)(queue, &river, district, plot);
    if (river > 256) share.Halves(Halves(river - 256));
    return share;
}
Share ProjectShare(P queue, int project) {
    Share share;
    share.Halves(Given(queue, kProjects, project));
    if (P row = Fn<P(__fastcall*)(void*, int)>(kCodeProjectFind)(Fn<void*(__fastcall*)()>(kCodeProjectDefs)(), project))
        if (P more = Fn<P(__fastcall*)(void*, unsigned)>(kCodeTourismFind)(Fn<void*(__fastcall*)()>(kCodeProjectXp2Defs)(), At<unsigned>(row, 0x1c)))
            if (P building = At<P>(more, 0x80))
                if (const int b = At<int>(building, 0x14); b != -1) share.Halves(Given(queue, kBuildings, b));
    share.Halves(FlatBonus(Player(queue), kBonusAll));
    return share;
}
Share UnitShare(P queue, int unit, int extra) {
    Share share;
    P player = Player(queue), units = At<P>(player, 0x6c8);

    long long halves = static_cast<long long>(Given(queue, kUnits, unit)) + extra;
    halves += static_cast<unsigned>(unit) < At<unsigned>(units, kPlayerUnits + 0x10) ? Halves(At<int*>(units, kPlayerUnits)[unit] - 256) : -200;
    share.Halves(halves);
    share.Halves(static_cast<long long>(FlatBonus(player, kBonusUnit)) + FlatBonus(player, kBonusAll));
    return share;
}

typedef void(__fastcall* ProgressCode)(P queue, P node, int* work);
ProgressCode g_progress[4];
bool Kind(P node, int kind) { return At<int>(node, 0x30) == kind && At<int>(node, 0x10 + kind * 4) >= 0; }
void __fastcall DetourUnitProgress(P queue, P node, int* work) {
    if (g_on && Kind(node, 0)) {
        int unit = At<int>(node, 0x10);

        if (!Fn<char(__fastcall*)(P, int, void*, void*, int, char, char)>(kCodeCanTrain)(queue, unit, nullptr, nullptr, At<int>(node, 0x20), 0, 1)) {
            P row = Row(kCodeUnitDefs, unit);
            unit = Fn<int(__fastcall*)(void*, P*, P)>(kCodeUnitUpgrade)(Fn<void*(__fastcall*)()>(kCodeUnitRules)(), &row, Player(queue));
        }
        if (unit >= 0) work[1] = UnitShare(queue, unit, 0).Of(work[0]);
    }
    g_progress[0](queue, node, work);
}
void __fastcall DetourBuildingProgress(P queue, P node, int* work) {
    if (g_on && Kind(node, 1))
        if (P row = Row(kCodeBuildingDefs, At<int>(node, 0x14))) work[1] = BuildingShare(queue, At<int>(node, 0x14), row, 0).Of(work[0]);
    g_progress[1](queue, node, work);
}
void __fastcall DetourDistrictProgress(P queue, P node, int* work) {
    if (g_on && Kind(node, 2)) work[1] = DistrictShare(queue, At<int>(node, 0x18), nullptr).Of(work[0]);
    g_progress[2](queue, node, work);
}
void __fastcall DetourProjectProgress(P queue, P node, int* work) {
    if (g_on && Kind(node, 3)) work[1] = ProjectShare(queue, At<int>(node, 0x1c)).Of(work[0]);
    g_progress[3](queue, node, work);
}
const CodeChange kProgressCode[] = {

    {0x12f7b9, 18, {0xC1, 0xF9, 0x08, 0xA8, 0x80, 0x48, 0x89, 0x75, 0xCF, 0x8D, 0x41, 0x01, 0x0F, 0x44, 0xC1, 0xC1, 0xE0, 0x08},
                   {0x83, 0xC0, 0x40, 0x66, 0x90, 0x48, 0x89, 0x75, 0xCF, 0x83, 0xE0, 0x80, 0x0F, 0x1F, 0x00, 0x0F, 0x1F, 0x00}},
    {0x12f8a7, 18, {0xC1, 0xF9, 0x08, 0xA8, 0x80, 0x48, 0x89, 0x75, 0xCF, 0x8D, 0x41, 0x01, 0x0F, 0x44, 0xC1, 0xC1, 0xE0, 0x08},
                   {0x83, 0xC0, 0x40, 0x66, 0x90, 0x48, 0x89, 0x75, 0xCF, 0x83, 0xE0, 0x80, 0x0F, 0x1F, 0x00, 0x0F, 0x1F, 0x00}},
    {0x12f995, 18, {0xC1, 0xF9, 0x08, 0xA8, 0x80, 0x48, 0x89, 0x75, 0xCF, 0x8D, 0x41, 0x01, 0x0F, 0x44, 0xC1, 0xC1, 0xE0, 0x08},
                   {0x83, 0xC0, 0x40, 0x66, 0x90, 0x48, 0x89, 0x75, 0xCF, 0x83, 0xE0, 0x80, 0x0F, 0x1F, 0x00, 0x0F, 0x1F, 0x00}},

    {0x104d6a, 8, {0x48, 0x0F, 0xAF, 0xC8, 0x48, 0xC1, 0xF9, 0x08}, {0x41, 0x8B, 0x4C, 0x24, 0x04, 0x0F, 0x1F, 0x00}},
    {0x10515d, 4, {0x48, 0x0F, 0xAF, 0xC8}, {0x41, 0x8B, 0x4E, 0x04}},
    {0x10516c, 4, {0x48, 0xC1, 0xF9, 0x08}, {0x0F, 0x1F, 0x40, 0x00}},
    {0x1054ed, 8, {0x48, 0x0F, 0xAF, 0xC8, 0x48, 0xC1, 0xF9, 0x08}, {0x41, 0x8B, 0x4E, 0x04, 0x0F, 0x1F, 0x40, 0x00}},
    {0x105ad7, 8, {0x48, 0x0F, 0xAF, 0xC8, 0x48, 0xC1, 0xF9, 0x08}, {0x8B, 0x4E, 0x04, 0x0F, 0x1F, 0x44, 0x00, 0x00}},
    {0x105c8f, 4, {0x48, 0x0F, 0xAF, 0xC8}, {0x8B, 0x4E, 0x04, 0x90}},
    {0x105c98, 4, {0x48, 0xC1, 0xF9, 0x08}, {0x0F, 0x1F, 0x40, 0x00}}};

int(__fastcall* g_buildingTurns)(P, int, const int*, int, int);
int(__fastcall* g_districtTurns)(P, int, int, int, const int*, P);
int(__fastcall* g_projectTurns)(P, int, const int*);
int(__fastcall* g_unitTurns)(P, int, int, const int*);
const unsigned kForUnits = 0x15d11e18, kForBuildings = 0xd8a30267, kForDistricts = 0x80d3734, kForNothing = 0xffffffff;

bool Plain(P city, unsigned kind) {
    const struct { unsigned kind; size_t flat, all; } kinds[] = {{kForUnits, 0x450, kAllUnits}, {kForBuildings, 0x468, kAllBuildings}, {kForDistricts, 0x480, kAllDistricts}};
    for (const auto& k : kinds) if (k.kind == kind) return At<int>(city, k.flat) == 0 && At<int>(city + kQueue, k.all) == 256;
    return true;
}
int ProductionFor(P queue, unsigned kind) {
    P city = City(queue);
    const unsigned built = Fn<unsigned(__fastcall*)(P)>(kCodeBuiltKind)(queue);
    int production = 0;
    if (built == kind || (Plain(city, built) && Plain(city, kind)))
        Fn<int*(__fastcall*)(P, int*, int)>(kCodeCityYieldNow)(city, &production, At<int>(queue, 0x1f0));
    else
        Fn<int*(__fastcall*)(P, int*, int, unsigned)>(kCodeCityYield)(city, &production, At<int>(queue, 0x1f0), kind);
    return production;
}

int Turns(P queue, const Share& share, unsigned kind, int cost, size_t progress, int index) {
    const int production = ProductionFor(queue, kind);
    const long long turn = share.Of(production), first = share.Of(static_cast<long long>(production) + At<int>(queue, 0x1f4)),
                    left = static_cast<long long>(cost) * 256 - At<const int*>(queue, progress)[index];
    if (turn < 1) return -1;
    if (left <= first || left <= 0) return 1;
    return static_cast<int>((left - first + turn - 1) / turn) + 1;
}
int __fastcall DetourBuildingTurns(P queue, int building, const int* extra, int feature, int resource) {
    P row = g_on ? Row(kCodeBuildingDefs, building) : nullptr;
    if (!row) return g_buildingTurns(queue, building, extra, feature, resource);
    return Turns(queue, BuildingShare(queue, building, row, 2 * Percent(*extra)), kForBuildings,
                 Fn<int(__fastcall*)(P, int, int, int)>(kCodeBuildingCost)(queue, building, feature, resource), 0x218, building);
}
int __fastcall DetourDistrictTurns(P queue, int district, int a, int b, const int* extra, P plot) {
    if (!g_on || district < 0) return g_districtTurns(queue, district, a, b, extra, plot);
    Share share = DistrictShare(queue, district, plot);
    if (*extra) share.Times(Percent(*extra), 100);
    return Turns(queue, share, kForDistricts, Fn<int(__fastcall*)(P, int, int, int)>(kCodeDistrictCost)(queue, district, a, b), 0x248, district);
}
int __fastcall DetourProjectTurns(P queue, int project, const int* extra) {
    if (!g_on || project < 0) return g_projectTurns(queue, project, extra);
    Share share = ProjectShare(queue, project);
    share.Percent(Percent(*extra));

    return Turns(queue, share, kForNothing, Fn<int(__fastcall*)(P, int)>(kCodeProjectCost)(queue, project), 0x260, project);
}
int __fastcall DetourUnitTurns(P queue, int unit, int formation, const int* extra) {
    if (!g_on || unit < 0) return g_unitTurns(queue, unit, formation, extra);
    return Turns(queue, UnitShare(queue, unit, 2 * Percent(*extra)), kForUnits, Fn<int(__fastcall*)(P, int, int)>(kCodeUnitCost)(queue, unit, formation), 0x230, unit);
}

bool Setup() {
    static const CodeRef* const codes[] = {
        &kCodeUnitListOn, &kCodeUnitListOff, &kCodeActiveBuildingOn, &kCodeActiveBuildingOff, &kCodeUnitListPlayerOn, &kCodeUnitListPlayerOff, &kCodeDistrictBuildingsOn, &kCodeDistrictBuildingsOff, &kCodeOneProject, &kCodePlayerUnit, &kCodeAddProgress, &kCodeUnitProgress, &kCodeBuildingProgress,
        &kCodeDistrictProgress, &kCodeProjectProgress, &kCodeBuildingTurns, &kCodeDistrictTurns, &kCodeProjectTurns, &kCodeUnitTurns,
        &kCodeBuildingCost, &kCodeDistrictCost, &kCodeProjectCost, &kCodeUnitCost, &kCodeCityYield, &kCodeCityYieldNow, &kCodeKindYield, &kCodeBuiltKind, &kCodeRiverBuilding, &kCodeNearRiverDistrict,
        &kCodeWonderAtRiver, &kCodeDistrictAtRiver, &kCodeWonderAtNature, &kCodeDistrictAtNature, &kCodeNeighbours, &kCodeDistrictBuildings,
        &kCodeCanTrain, &kCodeUnitRules, &kCodeUnitUpgrade, &kCodeBonuses, &kCodeFlatBonus, &kCodeBuildingDefs, &kCodeUnitDefs, &kCodeProjectDefs,
        &kCodeProjectXp2Defs, &kCodeProjectFind, &kCodeTourismFind, &kCodeEditPlayer, &kCodeEditMap};
    if (!AllMatch(kFix, codes)) return false;
    if (!Effects<Production>::Match()) return false;
    if (!ReturnSite(kCodeAddProgress, 0xb8, kCodeUnitProgress) || !ReturnSite(kCodeAddProgress, 0xcf, kCodeBuildingProgress) ||
        !ReturnSite(kCodeAddProgress, 0xe6, kCodeDistrictProgress) || !ReturnSite(kCodeAddProgress, 0xfd, kCodeProjectProgress)) {
        Log("%s: call sites differ - this fix is not installed", kFix);
        return false;
    }
    if (!g_host.patch || !g_host.unpatch) {
        Log("%s: the loader has no Patch - this fix is not installed", kFix);
        return false;
    }

    const struct { const CodeRef& code; void* detour; void** game; } hooks[] = {
        {kCodeUnitListOn, Any(&DetourUnitList<false, false>), reinterpret_cast<void**>(&g_unitList[0][0])}, {kCodeUnitListOff, Any(&DetourUnitList<false, true>), reinterpret_cast<void**>(&g_unitList[0][1])},
        {kCodeActiveBuildingOn, Any(&DetourActiveBuilding<false>), reinterpret_cast<void**>(&g_activeBuilding[0])}, {kCodeActiveBuildingOff, Any(&DetourActiveBuilding<true>), reinterpret_cast<void**>(&g_activeBuilding[1])},
        {kCodeUnitListPlayerOn, Any(&DetourUnitList<true, false>), reinterpret_cast<void**>(&g_unitList[1][0])}, {kCodeUnitListPlayerOff, Any(&DetourUnitList<true, true>), reinterpret_cast<void**>(&g_unitList[1][1])},
        {kCodeDistrictBuildingsOn, Any(&DetourDistrictBuildings<false>), reinterpret_cast<void**>(&g_districtBuildings[0])}, {kCodeDistrictBuildingsOff, Any(&DetourDistrictBuildings<true>), reinterpret_cast<void**>(&g_districtBuildings[1])},
        {kCodeUnitProgress, Any(&DetourUnitProgress), reinterpret_cast<void**>(&g_progress[0])}, {kCodeBuildingProgress, Any(&DetourBuildingProgress), reinterpret_cast<void**>(&g_progress[1])},
        {kCodeDistrictProgress, Any(&DetourDistrictProgress), reinterpret_cast<void**>(&g_progress[2])}, {kCodeProjectProgress, Any(&DetourProjectProgress), reinterpret_cast<void**>(&g_progress[3])},
        {kCodeBuildingTurns, Any(&DetourBuildingTurns), reinterpret_cast<void**>(&g_buildingTurns)}, {kCodeDistrictTurns, Any(&DetourDistrictTurns), reinterpret_cast<void**>(&g_districtTurns)},
        {kCodeProjectTurns, Any(&DetourProjectTurns), reinterpret_cast<void**>(&g_projectTurns)}, {kCodeUnitTurns, Any(&DetourUnitTurns), reinterpret_cast<void**>(&g_unitTurns)}};
    for (const auto& h : hooks) if (!Hook(kFix, h.code, h.detour, h.game)) return false;
    if (!Effects<Production>::Install() || !Change(kFix, kProgressCode)) return false;
    HookFractions();
    g_repair.places.insert(g_repair.places.end(), {&kInQueue<kUnits>, &kInQueue<kBuildings>, &kInQueue<kDistricts>, &kInQueue<kProjects>, &kInQueue<kDistrictFeature>,
        &kInQueue<kWonderFeature>, &kInQueue<kWonders>, &kInQueue<kRiverWonder>, &kInQueue<kRiverDistrict>, &kInQueue<kAllBuildings>, &kInQueue<kAllUnits>,
        &kInQueue<kAllDistricts>, &kInQueue<kNearRiverBuilding>, &kInQueue<kNearRiverDistrict>, &kOfPlayer});
    Effects<Production>::Repairable();
    for (const CodeRef* start : {&kCodeActiveBuildingOn, &kCodeUnitEffectOn, &kCodeDistrictBuildingsOn}) g_repair.starts.push_back(start->rva);
    return true;
}

}

bool InstallPrecisionFixes(const EffectsHost& host, bool want) {
    g_host = host;
    ResetFractions();
    return g_on = want && Setup();
}
bool PrecisionOn() { return g_on; }

}

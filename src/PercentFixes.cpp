#include "Exact.h"
#include "PercentFixes.h"

namespace plotfix {
namespace {

const char kFix[] = "PercentPrecision";
bool g_on = false;

long long Down(long long n, long long by) { return n >= 0 ? n / by : -((-n + by - 1) / by); }
P City(P part) { return At<P>(part, 0); }
int Citizens(P city) { return At<int>(city, 0x268); }
P Rules() { return Fn<P(__fastcall*)()>(kCodeEconomyRules)(); }
int FlatBonus(P player, unsigned kind) { return Fn<int(__fastcall*)(P, unsigned)>(kCodeFlatBonus)(Fn<P(__fastcall*)(P)>(kCodeBonuses)(player), kind); }

const size_t kGrowth = 0x970, kQueue = 0x10d0;
const size_t kGrowthPercent = 0x84, kFormation = 0x390, kStrategic = 0x3b0;
const size_t kUpgrade = 0x5c0;
const size_t kPerCitizen = 0x690;
const Place kGrowthPlace = {[](P city) { return Span{&At<int>(city, kGrowth + kGrowthPercent), 1}; }, 0, false};
const Place kFormationPlace = {[](P city) { return Span{At<int*>(city, kQueue + kFormation), At<unsigned>(city, kQueue + kFormation + 0x10)}; }, 0, false};
const Place kStrategicPlace = {[](P city) { return Span{&At<int>(city, kQueue + kStrategic), 1}; }, 0, false};
const Place kUpgradePlace = {[](P player) { return Span{&At<int>(At<P>(player, 0x6c8), kUpgrade), 1}; }, 0, true};
const Place kPerCitizenPlace = {[](P city) { return Span{At<int*>(city, kPerCitizen), At<unsigned>(city, kPerCitizen + 0x10)}; }, 0, false};

struct Others {
    static constexpr const char* kName = kFix;
    static bool On() { return g_on; }
    static const StoredEffect kEffects[4];
};
const StoredEffect Others::kEffects[4] = {
    {&kCodeGrowthOn, &kCodeGrowthOff, &kGrowthPlace, 8}, {&kCodeFormationOn, &kCodeFormationOff, &kFormationPlace, 8},
    {&kCodeStrategicOn, &kCodeStrategicOff, &kStrategicPlace, 8}, {&kCodeUpgradeOn, &kCodeUpgradeOff, &kUpgradePlace, 8}};

bool Hundredths(int cut, int* percent) {
    *percent = static_cast<int>(-Down(-static_cast<long long>(cut) * 100, 256));
    return Down(static_cast<long long>(*percent) * 256, 100) == cut;
}
bool Whole(int stored) { return Stored(Percent(stored)) == stored; }
EffectCode g_perCitizen[2];
template <bool End> long long __fastcall DetourPerCitizen(P effect, P city) {
    if (!g_on || !effect || !city) return g_perCitizen[End](effect, city);
    const int yield = At<int>(effect, 8), cut = static_cast<int>(floorf(At<float>(effect, 0xc) * 256.0f));
    if (yield < 0 || static_cast<unsigned>(yield) >= kPerCitizenPlace.find(city).count) return g_perCitizen[End](effect, city);
    const int before = kPerCitizenPlace.find(city).data[yield];
    const long long answer = g_perCitizen[End](effect, city);
    int& value = kPerCitizenPlace.find(city).data[yield];
    int percent;
    const bool known = Hundredths(cut, &percent);
    if (g_repair.recording && !known) g_repair.odd.insert(&value);
    if (g_repair.recording || (known && Whole(before))) Settle(value, before, 0, End ? -percent : percent);
    else if (known) value = before + (End ? -Stored(percent) : Stored(percent));
    return answer;
}
int*(__fastcall* g_populationYield)(P city, int* out, int yield);
int* __fastcall DetourPopulationYield(P city, int* out, int yield) {
    int* answer = g_populationYield(city, out, yield);
    if (!g_on) return answer;
    const Span list = kPerCitizenPlace.find(city);
    if (yield < 0 || static_cast<unsigned>(yield) >= list.count) return answer;
    const long long each = list.data[yield], people = Citizens(city);
    if (each && Whole(list.data[yield])) *answer += static_cast<int>(Down(people * Percent(list.data[yield]) * 256, 100) - each * people);
    return answer;
}

int Ask(const CodeRef& getter, P growth) {
    int value = 0;
    return *Fn<int*(__fastcall*)(P, int*)>(getter)(growth, &value);
}
int OtherPercent(P growth) { return Fn<int(__fastcall*)(P)>(kCodeGrowthRate)(At<P>(Target(kCodeOtherGrowth, 0x19), 0)) + Percent(At<int>(growth, kGrowthPercent)); }
bool GrowthShare(P growth, Share* share) {
    const long long sum = 256ll * (100 + OtherPercent(growth)) + Ask(kCodeHappinessGrowth, growth);
    if (sum <= 0) return false;
    share->Times(sum, 25600);
    share->Times(Ask(kCodeHousingGrowth, growth), 256);
    share->Times(Ask(kCodeLoyaltyGrowth, growth), 256);
    return true;
}
int GrowthOfTurn(P growth) {
    int food = 0;
    P city = City(growth);
    Fn<int*(__fastcall*)(P, int*, int)>(kCodeWholeYield)(city, &food, At<int>(Target(kCodeTurnsToGrow, 0x31), 0));
    food -= Fn<int(__fastcall*)(P, int)>(kCodeFoodNeeded)(Rules(), Citizens(city)) * 256;
    if (food <= 0) return food;
    Share share;
    return GrowthShare(growth, &share) ? share.Of(food) : 0;
}
int*(__fastcall* g_overallGrowth)(P, int*);
int* __fastcall DetourOverallGrowth(P growth, int* out) {
    if (!g_on) return g_overallGrowth(growth, out);
    Share share;
    *out = GrowthShare(growth, &share) ? (share.Of(512) + 1) >> 1 : 0;
    return out;
}
int*(__fastcall* g_otherGrowth)(P, int*);
int* __fastcall DetourOtherGrowth(P growth, int* out) {
    if (!g_on) return g_otherGrowth(growth, out);
    *out = Stored(OtherPercent(growth));
    return out;
}
struct { P growth; int amount; } g_turn;
void(__fastcall* g_addGrowth)(P, int*);
void __fastcall DetourAddGrowth(P growth, int* amount) {
    if (g_turn.growth == growth && growth) *amount = g_turn.amount, g_turn.growth = nullptr;
    g_addGrowth(growth, amount);
}
void(__fastcall* g_cityGrowth)(P);
void __fastcall DetourCityGrowth(P growth) {
    if (g_on) g_turn = {growth, GrowthOfTurn(growth)};
    g_cityGrowth(growth);
    g_turn.growth = nullptr;
}
int(__fastcall* g_turnsToGrow)(P);
int __fastcall DetourTurnsToGrow(P growth) {
    if (!g_on) return g_turnsToGrow(growth);
    const long long turn = GrowthOfTurn(growth);
    if (turn <= 0) return -1;
    const long long left = 256ll * Fn<int(__fastcall*)(P, int)>(kCodeGrowthNeeded)(Rules(), Citizens(City(growth))) - At<int>(growth, 0x80);
    return static_cast<int>(-Down(-left, turn));
}

int*(__fastcall* g_influence)(P, int*);
int* __fastcall DetourInfluence(P influence, int* out) {
    P player = At<P>(influence, 0x498);
    if (!g_on || !At<int>(At<P>(player, 0x6d0), 0xb8) || At<char>(influence, 0xe8)) return g_influence(influence, out);
    int allies = 0;
    const long long points = static_cast<long long>(At<int>(influence, 0xd0)) + *Fn<int*(__fastcall*)(P, int*)>(kCodeAllyEnvoys)(At<P>(player, 0x6e0), &allies);
    *out = static_cast<int>(Down(points * (100 + FlatBonus(player, 0xe96ca959)), 100));
    return out;
}
const size_t kCulturePercent = 0x2988, kTourismPercent = 0x2970;
template <typename F> int FromAlly(P diplomacy, size_t field, F&& ofCity) {
    const int percent = At<int>(diplomacy, field);
    const int ally = Fn<int(__fastcall*)(P, int)>(kCodeAlly)(diplomacy, Fn<int(__fastcall*)(unsigned)>(kCodeAllianceType)(0x40c39831));
    P player = ally >= 0 && ally < 64 && percent ? Fn<P(__fastcall*)(int)>(kCodeEditPlayer)(ally) : nullptr;
    P cities = player ? At<P>(player, 0x6d0) : nullptr;
    long long sum = 0;
    for (P* node = cities ? At<P*>(cities, 0xd0) : nullptr; node; node = reinterpret_cast<P*>(node[2])) sum += ofCity(node[0] + 0xb90);
    return static_cast<int>(Down(sum * percent, 100));
}
int*(__fastcall* g_allyCulture)(P, int*);
int* __fastcall DetourAllyCulture(P diplomacy, int* out) {
    if (!g_on) return g_allyCulture(diplomacy, out);
    *out = FromAlly(diplomacy, kCulturePercent, [](P culture) { return static_cast<long long>(Ask(kCodeCityCulture, culture)); });
    return out;
}
int*(__fastcall* g_allyTourism)(P, int*);
int* __fastcall DetourAllyTourism(P diplomacy, int* out) {
    if (!g_on) return g_allyTourism(diplomacy, out);
    *out = FromAlly(diplomacy, kTourismPercent, [](P culture) { return Fn<int(__fastcall*)(P)>(kCodeCityTourism)(culture) * 256ll; });
    return out;
}

int FormationCost(P queue, int unit, int units) {
    unit = Fn<int(__fastcall*)(int)>(kCodeUnitType)(unit);
    if (unit == -1) return -1;
    P player = Fn<P(__fastcall*)(int)>(kCodeEditPlayer)(At<int>(At<P>(queue, 0x1e8), 0xd8));
    const long long cost = static_cast<long long>(units) * Fn<int(__fastcall*)(P, int)>(kCodeUnitPrice)(At<P>(player, 0x6c8), unit);
    return static_cast<int>(cost - Down(cost * Percent(At<int*>(queue, kFormation)[unit]), 100));
}
int(__fastcall* g_oneCost[2])(P, int);
template <int Units> int __fastcall DetourOneCost(P queue, int unit) {
    return g_on ? FormationCost(queue, unit, Units) : g_oneCost[Units - 2](queue, unit);
}
void(__fastcall* g_allCosts[2])(P, int*, unsigned);
template <int Units> void __fastcall DetourAllCosts(P queue, int* costs, unsigned count) {
    if (!g_on || !costs) return g_allCosts[Units - 2](queue, costs, count);
    for (unsigned i = 0; i < count && i < At<unsigned>(queue, 0x240); ++i) costs[i] = FormationCost(queue, static_cast<int>(i), Units);
}

const CodeChange kPeopleCode[] = {

    {0x2e25ce, 6, {0xC1, 0xE0, 0x08, 0x48, 0x63, 0xC8}, {0x48, 0x63, 0xC8, 0x48, 0x63, 0xF6}},
    {0x2e25de, 4, {0x48, 0xC1, 0xE1, 0x08}, {0x48, 0x0F, 0xAF, 0xCE}},
    {0x2e25e8, 4, {0x48, 0xC1, 0xFA, 0x0E}, {0x48, 0xC1, 0xFA, 0x06}},
    {0x2e25fc, 8, {0x48, 0x0F, 0xAF, 0xC8, 0x48, 0xC1, 0xF9, 0x08}, {0x0F, 0x1F, 0x84, 0x00, 0x00, 0x00, 0x00, 0x00}},

    {0x2e322c, 6, {0xC1, 0xE0, 0x08, 0x48, 0x63, 0xC8}, {0x48, 0x63, 0xC8, 0x0F, 0x1F, 0x00}},
    {0x2e323c, 4, {0x48, 0xC1, 0xE1, 0x08}, {0x49, 0x0F, 0xAF, 0xC8}},
    {0x2e3246, 4, {0x48, 0xC1, 0xFA, 0x0E}, {0x48, 0xC1, 0xFA, 0x06}},
    {0x2e3257, 8, {0x49, 0x0F, 0xAF, 0xC8, 0x48, 0xC1, 0xF9, 0x08}, {0x0F, 0x1F, 0x84, 0x00, 0x00, 0x00, 0x00, 0x00}},

    {0x20d14a, 40, {0xC1, 0xE0, 0x08, 0x48, 0x63, 0xC8, 0x48, 0xB8, 0x0B, 0xD7, 0xA3, 0x70, 0x3D, 0x0A, 0xD7, 0xA3, 0x48, 0xC1, 0xE1, 0x08,
                    0x48, 0xF7, 0xE9, 0x48, 0x03, 0xD1, 0x48, 0xC1, 0xFA, 0x0E, 0x48, 0x8B, 0xC2, 0x48, 0xC1, 0xE8, 0x3F, 0x48, 0x03, 0xD0},
                   {0x48, 0x63, 0xC0, 0x48, 0x63, 0xCF, 0x48, 0x0F, 0xAF, 0xC1, 0xB9, 0x64, 0x00, 0x00, 0x00, 0x48, 0x99, 0x48, 0xF7, 0xF9,
                    0x29, 0xC7, 0x31, 0xD2, 0x0F, 0x1F, 0x84, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0F, 0x1F, 0x84, 0x00, 0x00, 0x00, 0x00, 0x00}}};

bool Setup() {
    static const CodeRef* const codes[] = {
        &kCodePerCitizenOn, &kCodePerCitizenOff, &kCodePopulationYield, &kCodeOverallGrowth, &kCodeOtherGrowth, &kCodeCityGrowth, &kCodeAddGrowth,
        &kCodeTurnsToGrow, &kCodeHappinessGrowth, &kCodeHousingGrowth, &kCodeLoyaltyGrowth, &kCodeGrowthRate, &kCodeEconomyRules, &kCodeFoodNeeded,
        &kCodeGrowthNeeded, &kCodeWholeYield, &kCodeInfluence, &kCodeAllyEnvoys, &kCodeAllyCulture, &kCodeAllyTourism, &kCodeAlly, &kCodeAllianceType,
        &kCodeCityCulture, &kCodeCityTourism, &kCodeCorpsCost, &kCodeArmyCost, &kCodeCorpsCosts, &kCodeArmyCosts, &kCodeUnitType, &kCodeUnitPrice,
        &kCodePersonPercent, &kCodePersonPercent2, &kCodePersonDiscount, &kCodeBonuses, &kCodeFlatBonus, &kCodeEditPlayer};
    if (!AllMatch(kFix, codes) || !Effects<Others>::Match()) return false;
    if (!ReturnSite(kCodeCityGrowth, 0x82, kCodeAddGrowth)) {
        Log("%s: call sites differ - this fix is not installed", kFix);
        return false;
    }
    if (!g_host.patch || !g_host.unpatch) {
        Log("%s: the loader has no Patch - this fix is not installed", kFix);
        return false;
    }
    const struct { const CodeRef& code; void* detour; void** game; } hooks[] = {
        {kCodePerCitizenOn, Any(&DetourPerCitizen<false>), reinterpret_cast<void**>(&g_perCitizen[0])}, {kCodePerCitizenOff, Any(&DetourPerCitizen<true>), reinterpret_cast<void**>(&g_perCitizen[1])},
        {kCodePopulationYield, Any(&DetourPopulationYield), reinterpret_cast<void**>(&g_populationYield)}, {kCodeOverallGrowth, Any(&DetourOverallGrowth), reinterpret_cast<void**>(&g_overallGrowth)},
        {kCodeOtherGrowth, Any(&DetourOtherGrowth), reinterpret_cast<void**>(&g_otherGrowth)}, {kCodeAddGrowth, Any(&DetourAddGrowth), reinterpret_cast<void**>(&g_addGrowth)},
        {kCodeCityGrowth, Any(&DetourCityGrowth), reinterpret_cast<void**>(&g_cityGrowth)}, {kCodeTurnsToGrow, Any(&DetourTurnsToGrow), reinterpret_cast<void**>(&g_turnsToGrow)},
        {kCodeInfluence, Any(&DetourInfluence), reinterpret_cast<void**>(&g_influence)}, {kCodeAllyCulture, Any(&DetourAllyCulture), reinterpret_cast<void**>(&g_allyCulture)},
        {kCodeAllyTourism, Any(&DetourAllyTourism), reinterpret_cast<void**>(&g_allyTourism)}, {kCodeCorpsCost, Any(&DetourOneCost<2>), reinterpret_cast<void**>(&g_oneCost[0])},
        {kCodeArmyCost, Any(&DetourOneCost<3>), reinterpret_cast<void**>(&g_oneCost[1])}, {kCodeCorpsCosts, Any(&DetourAllCosts<2>), reinterpret_cast<void**>(&g_allCosts[0])},
        {kCodeArmyCosts, Any(&DetourAllCosts<3>), reinterpret_cast<void**>(&g_allCosts[1])}};
    for (const auto& h : hooks) if (!Hook(kFix, h.code, h.detour, h.game)) return false;
    if (!Effects<Others>::Install() || !Change(kFix, kPeopleCode)) return false;
    g_repair.places.insert(g_repair.places.end(), {&kGrowthPlace, &kFormationPlace, &kStrategicPlace, &kUpgradePlace, &kPerCitizenPlace});
    Effects<Others>::Repairable();
    g_repair.starts.push_back(kCodePerCitizenOn.rva);
    return true;
}

}

bool InstallPercentFixes(const EffectsHost& host, bool want) {
    g_host = host;
    return g_on = want && Setup();
}
bool PercentsOn() { return g_on; }

}

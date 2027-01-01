#include "Exact.h"
#include "Fractions.h"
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
const Place kPerCitizenPlace = {[](P city) { return Span{At<int*>(city, kPerCitizen), At<unsigned>(city, kPerCitizen + 0x10)}; }, 0, false, false};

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
    if (g_repair.recording || (known && Whole(before))) Settle(value, before, 0, End ? -2 * percent : 2 * percent);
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
int OtherHalves(P growth) { return 2 * Fn<int(__fastcall*)(P)>(kCodeGrowthRate)(At<P>(Target(kCodeOtherGrowth, 0x19), 0)) + Halves(At<int>(growth, kGrowthPercent)); }
bool GrowthShare(P growth, Share* share) {
    const long long sum = 128ll * (200 + OtherHalves(growth)) + Ask(kCodeHappinessGrowth, growth);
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
    *out = StoredHalves(OtherHalves(growth));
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
    return static_cast<int>(cost - Down(cost * Halves(At<int*>(queue, kFormation)[unit]), 200));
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

bool g_cityYields = false;
EffectCode g_cityYield[2];
template <bool End> long long __fastcall DetourCityYield(P effect, P city) {
    if (!g_cityYields || !effect || !city) return g_cityYield[End](effect, city);
    for (unsigned i = 0; i < At<unsigned>(effect, 0x18) && i < At<unsigned>(effect, 0x30); ++i) {
        const int yield = At<const int*>(effect, 8)[i], rest = yield < 0 ? 0 : Fraction(effect, i);
        if (rest) AddToCity(city, yield, End ? -rest : rest);
    }
    return g_repair.recording ? 1 : g_cityYield[End](effect, city);
}
int __fastcall CityPercent(P city, int yield) {
    const int own = yield >= 0 && yield < At<int>(city, 0x4c0) ? At<const int*>(city, 0x4b0)[yield] : At<int>(city, 0x4c8);
    P player = Fn<P(__fastcall*)(int)>(kCodeEditPlayer)(At<int>(city, 0xd8));
    return (own + Fn<int(__fastcall*)(P, int)>(kCodeDiplomaticYield)(At<P>(player, 0x6e0), yield)) * 256 + OfCity(city, yield);
}
CodeChange g_cityPercentCode[] = {
    {0x130b4f, 38, {0x8B, 0x8E, 0xD8, 0x00, 0x00, 0x00, 0x8B, 0x1A, 0xE8, 0xA4, 0x43, 0xF1, 0xFF, 0x41, 0x8B, 0xD6, 0x48, 0x8B, 0x88, 0xE0,
                    0x06, 0x00, 0x00, 0xE8, 0xD5, 0x42, 0x17, 0x00, 0x03, 0xC3, 0xC6, 0x44, 0x24, 0x30, 0x00, 0xC1, 0xE0, 0x08},

                   {0x48, 0x8B, 0xCE, 0x41, 0x8B, 0xD6, 0x48, 0xB8, 0, 0, 0, 0, 0, 0, 0, 0, 0xFF, 0xD0, 0xC6, 0x44, 0x24, 0x30, 0x00,
                    0x0F, 0x1F, 0x84, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0F, 0x1F, 0x80, 0x00, 0x00, 0x00, 0x00}}};

bool SetupCityYields() {
    static const CodeRef* const codes[] = {&kCodeCityYieldOn, &kCodeCityYieldOff, &kCodeCityPercent, &kCodeDiplomaticYield, &kCodeYieldModifier, &kCodeCityYieldNow, &kCodeEditPlayer};
    if (!AllMatch(kDecimals, codes) || !Hook(kDecimals, kCodeCityYieldOn, Any(&DetourCityYield<false>), reinterpret_cast<void**>(&g_cityYield[0])) ||
        !Hook(kDecimals, kCodeCityYieldOff, Any(&DetourCityYield<true>), reinterpret_cast<void**>(&g_cityYield[1]))) return false;
    void* const cityPercent = Any(&CityPercent);
    memcpy(g_cityPercentCode[0].after + 8, &cityPercent, sizeof cityPercent);
    if (!Change(kDecimals, g_cityPercentCode)) return false;
    g_repair.starts.push_back(kCodeCityYieldOn.rva);
    return true;
}

EffectCode g_person[2][2];
template <bool Discount, bool End> long long __fastcall DetourPerson(P effect, P player) {
    if (!g_on || !effect || !player) return g_person[Discount][End](effect, player);
    const int index = At<int>(effect, 8), rest = Fraction(effect, 0);
    if (index >= 0 && rest) AddToPlayer(player, (Discount ? kDiscountSlot : kPersonSlot) + index, End ? -rest : rest);
    return g_repair.recording ? 0 : g_person[Discount][End](effect, player);
}
int PartOf(P points, int slot, int percent, int amount, long long most) {
    long long hundredths = 100ll * percent + HundredthsOfPlayer(At<P>(points, 0x298), slot);
    if (hundredths > most) hundredths = most;
    return hundredths > 0 ? static_cast<int>(amount * hundredths / 10000) : 0;
}
int __fastcall MorePoints(P points, int person, int percent, int amount) { return PartOf(points, kPersonSlot + person, percent, amount, 1ll << 31); }
int __fastcall Discount(P points, int yield, int percent, int price) { return PartOf(points, kDiscountSlot + yield, percent, price, 10000); }
CodeChange g_peopleCode[] = {

    {0x2e25c8, 62, {0x03, 0xC3, 0x85, 0xC0, 0x7E, 0x38, 0xC1, 0xE0, 0x08, 0x48, 0x63, 0xC8, 0x48, 0xB8, 0x0B, 0xD7, 0xA3, 0x70, 0x3D, 0x0A,
                    0xD7, 0xA3, 0x48, 0xC1, 0xE1, 0x08, 0x48, 0xF7, 0xE9, 0x48, 0x03, 0xD1, 0x48, 0xC1, 0xFA, 0x0E, 0x48, 0x8B, 0xC2, 0x48,
                    0xC1, 0xE8, 0x3F, 0x48, 0x03, 0xD0, 0x48, 0x63, 0xC6, 0x48, 0x63, 0xCA, 0x48, 0x0F, 0xAF, 0xC8, 0x48, 0xC1, 0xF9, 0x08,
                    0x03, 0xF1},
                   {0x49, 0x8B, 0xCD, 0x41, 0x8B, 0xD7, 0x44, 0x8D, 0x04, 0x18, 0x44, 0x8B, 0xCE, 0x48, 0xB8, 0x00, 0x00, 0x00, 0x00, 0x00,
                    0x00, 0x00, 0x00, 0xFF, 0xD0, 0x03, 0xF0, 0x0F, 0x1F, 0x84, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0F, 0x1F, 0x84, 0x00, 0x00,
                    0x00, 0x00, 0x00, 0x0F, 0x1F, 0x84, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0F, 0x1F, 0x84, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0F,
                    0x1F, 0x00}},

    {0x2e3223, 65, {0x03, 0xC3, 0x85, 0xC0, 0x7E, 0x3B, 0x4C, 0x63, 0x07, 0xC1, 0xE0, 0x08, 0x48, 0x63, 0xC8, 0x48, 0xB8, 0x0B, 0xD7, 0xA3,
                    0x70, 0x3D, 0x0A, 0xD7, 0xA3, 0x48, 0xC1, 0xE1, 0x08, 0x48, 0xF7, 0xE9, 0x48, 0x03, 0xD1, 0x48, 0xC1, 0xFA, 0x0E, 0x48,
                    0x8B, 0xC2, 0x48, 0xC1, 0xE8, 0x3F, 0x48, 0x03, 0xD0, 0x48, 0x63, 0xCA, 0x49, 0x0F, 0xAF, 0xC8, 0x48, 0xC1, 0xF9, 0x08,
                    0x41, 0x03, 0xC8, 0x89, 0x0F},
                   {0x49, 0x8B, 0xCF, 0x8B, 0xD5, 0x44, 0x8D, 0x04, 0x18, 0x44, 0x8B, 0x0F, 0x48, 0xB8, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                    0x00, 0x00, 0xFF, 0xD0, 0x01, 0x07, 0x0F, 0x1F, 0x84, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0F, 0x1F, 0x84, 0x00, 0x00, 0x00,
                    0x00, 0x00, 0x0F, 0x1F, 0x84, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0F, 0x1F, 0x84, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0F, 0x1F,
                    0x80, 0x00, 0x00, 0x00, 0x00}},

    {0x20d13a, 2, {0x7E, 0x4D}, {0x66, 0x90}},

    {0x20d14a, 40, {0xC1, 0xE0, 0x08, 0x48, 0x63, 0xC8, 0x48, 0xB8, 0x0B, 0xD7, 0xA3, 0x70, 0x3D, 0x0A, 0xD7, 0xA3, 0x48, 0xC1, 0xE1, 0x08,
                    0x48, 0xF7, 0xE9, 0x48, 0x03, 0xD1, 0x48, 0xC1, 0xFA, 0x0E, 0x48, 0x8B, 0xC2, 0x48, 0xC1, 0xE8, 0x3F, 0x48, 0x03, 0xD0},
                   {0x49, 0x8B, 0x8F, 0x40, 0x07, 0x00, 0x00, 0x8B, 0xD6, 0x44, 0x8B, 0xC0, 0x44, 0x8B, 0xCF, 0x48, 0xB8, 0x00, 0x00, 0x00,
                    0x00, 0x00, 0x00, 0x00, 0x00, 0xFF, 0xD0, 0x2B, 0xF8, 0x31, 0xD2, 0x0F, 0x1F, 0x84, 0x00, 0x00, 0x00, 0x00, 0x00, 0x90}}};
const struct { int change; size_t at; void* target; } kPeopleCalls[] = {{0, 15, Any(&MorePoints)}, {1, 14, Any(&MorePoints)}, {3, 17, Any(&Discount)}};
bool SetupPeople() {
    for (const auto& call : kPeopleCalls) memcpy(g_peopleCode[call.change].after + call.at, &call.target, sizeof call.target);
    return Change(kFix, g_peopleCode);
}

const char kTrade[] = "trade route percentages";
const size_t kTradeAbroad = 0x5c8, kTradeOrigin = 0x5f8, kTradeDestination = 0x628;
Span TradeList(P trade, size_t field) { return {At<int*>(trade, field), static_cast<unsigned>(At<int*>(trade, field + 8) - At<int*>(trade, field))}; }
const int kMostSources = 8;
template <size_t F> const Place kTradePlace = {[](P player) { return TradeList(At<P>(player, 0x6c0), F); }, 256, true, true, kMostSources};
template <bool End, class List> long long ChangeTrade(P effect, P player, EffectCode game, List&& list) {
    long long answer = 1;
    std::vector<int> before[3];
    const size_t fields[] = {kTradeAbroad, kTradeOrigin, kTradeDestination};
    P trade = At<P>(player, 0x6c0);
    if (!g_repair.recording) {
        for (int i = 0; i < 3; ++i) { const Span now = TradeList(trade, fields[i]); before[i].assign(now.data, now.data + now.count); }
        answer = game(effect, player);
        for (int i = 0; i < 3; ++i) { const Span now = TradeList(trade, fields[i]); for (unsigned y = 0; y < now.count && y < before[i].size(); ++y) now.data[y] = before[i][y]; }
    }
    list([&](size_t field, int yield, int halves) {
        const Span now = TradeList(trade, field);
        if (yield >= 0 && static_cast<unsigned>(yield) < now.count) Settle(now.data[yield], now.data[yield], 256, End ? -halves : halves);
    });
    return answer;
}
EffectCode g_trade[2][2];
bool g_tradeOn = false;
template <bool End> long long __fastcall DetourTrade(P effect, P player) {
    if (!g_tradeOn || !effect || !player) return g_trade[0][End](effect, player);
    return ChangeTrade<End>(effect, player, g_trade[0][End], [effect](auto&& change) {
        const int halves = 2 * At<int>(effect, 8) + Half(effect);
        if (At<char>(effect, 0xc)) change(kTradeOrigin, At<int>(effect, 0x10), halves);
        if (At<char>(effect, 0xd)) change(kTradeDestination, At<int>(effect, 0x10), halves);
    });
}
template <bool End> long long __fastcall DetourTradeAbroad(P effect, P player) {
    if (!g_tradeOn || !effect || !player) return g_trade[1][End](effect, player);
    return ChangeTrade<End>(effect, player, g_trade[1][End], [effect](auto&& change) {
        for (unsigned i = 0; i < At<unsigned>(effect, 0x18) && i < At<unsigned>(effect, 0x30); ++i)
            change(kTradeAbroad, At<const int*>(effect, 8)[i], 2 * (At<const int*>(effect, 0x20)[i] >> 8) + Half(effect, i));
    });
}

thread_local bool t_plain = false;
struct Plain { bool before = t_plain; Plain() { t_plain = true; } ~Plain() { t_plain = before; } };
int*(__fastcall* g_tradeGetter[3])(P, int*, unsigned);
template <int I> int* __fastcall DetourTradeGetter(P trade, int* out, unsigned yield) {
    if (!t_plain) return g_tradeGetter[I](trade, out, yield);
    *out = 256;
    return out;
}

void Pay(const short* of, const short* other, size_t field, unsigned yield, int& amount) {
    if (!amount || *of < 0) return;
    P player = Fn<P(__fastcall*)(int)>(kCodeEditPlayer)(*of);
    P trade = player ? At<P>(player, 0x6c0) : nullptr;
    if (!trade) return;
    const Span own = TradeList(trade, field), abroad = TradeList(trade, kTradeAbroad);
    const int a = yield < own.count ? own.data[yield] : 256, b = *of != *other && yield < abroad.count ? abroad.data[yield] : 256;
    if (a == 256 && b == 256) return;
    Share share;
    share.Halves(Halves(a - 256)), share.Halves(Halves(b - 256));
    amount = share.Of(amount);
}
typedef int*(__fastcall* RouteCode)(P, int*, const short*, const short*, unsigned, unsigned, char);
typedef void(__fastcall* RoutesCode)(P, const short*, const short*, P, unsigned, char);
RouteCode g_route[2];
RoutesCode g_routes[2];
template <bool To> int* __fastcall DetourRoute(P rules, int* out, const short* from, const short* to, unsigned yield, unsigned a, char b) {
    if (!g_tradeOn) return g_route[To](rules, out, from, to, yield, a, b);
    int* answer;
    { const Plain plain; answer = g_route[To](rules, out, from, to, yield, a, b); }
    if (To) Pay(to, from, kTradeDestination, yield, *answer);
    else Pay(from, to, kTradeOrigin, yield, *answer);
    return answer;
}
template <bool To> void __fastcall DetourRoutes(P rules, const short* from, const short* to, P yields, unsigned a, char b) {
    if (!g_tradeOn) return g_routes[To](rules, from, to, yields, a, b);
    { const Plain plain; g_routes[To](rules, from, to, yields, a, b); }
    for (unsigned i = 0; i < At<unsigned>(yields, 0x18); ++i) {
        if (To) Pay(to, from, kTradeDestination, i, At<int*>(yields, 0x10)[i]);
        else Pay(from, to, kTradeOrigin, i, At<int*>(yields, 0x10)[i]);
    }
}

int(__fastcall* g_luaTradeAbroad)(P lua);
int __fastcall DetourLuaTradeAbroad(P lua) {
    const int answers = g_luaTradeAbroad(lua);
    P top = At<P>(lua, 0x48);
    if (g_tradeOn && answers == 1 && At<int>(top - 0x10, 0) == 3) {
        double& number = At<double>(top - 0x10, 8);
        number = 1 + Halves(static_cast<int>(floor(number * 256 + 0.5)) - 256) / 200.0;
    }
    return answers;
}
bool SetupTrade() {
    static const CodeRef* const codes[] = {&kCodeTradeOn, &kCodeTradeOff, &kCodeTradeAbroadOn, &kCodeTradeAbroadOff, &kCodeTradeOrigin, &kCodeTradeDestination, &kCodeTradeAbroad,
        &kCodeRouteOrigin, &kCodeRouteDestination, &kCodeRouteOrigins, &kCodeRouteDestinations, &kCodeLuaTradeAbroad, &kCodeLuaTradeNumber, &kCodeEditPlayer};
    if (!AllMatch(kTrade, codes)) return false;
    const struct { const CodeRef& code; void* detour; void** game; } hooks[] = {
        {kCodeTradeOn, Any(&DetourTrade<false>), reinterpret_cast<void**>(&g_trade[0][0])}, {kCodeTradeOff, Any(&DetourTrade<true>), reinterpret_cast<void**>(&g_trade[0][1])},
        {kCodeTradeAbroadOn, Any(&DetourTradeAbroad<false>), reinterpret_cast<void**>(&g_trade[1][0])}, {kCodeTradeAbroadOff, Any(&DetourTradeAbroad<true>), reinterpret_cast<void**>(&g_trade[1][1])},
        {kCodeTradeOrigin, Any(&DetourTradeGetter<0>), reinterpret_cast<void**>(&g_tradeGetter[0])}, {kCodeTradeDestination, Any(&DetourTradeGetter<1>), reinterpret_cast<void**>(&g_tradeGetter[1])},
        {kCodeTradeAbroad, Any(&DetourTradeGetter<2>), reinterpret_cast<void**>(&g_tradeGetter[2])},
        {kCodeRouteOrigin, Any(&DetourRoute<false>), reinterpret_cast<void**>(&g_route[0])}, {kCodeRouteDestination, Any(&DetourRoute<true>), reinterpret_cast<void**>(&g_route[1])},
        {kCodeRouteOrigins, Any(&DetourRoutes<false>), reinterpret_cast<void**>(&g_routes[0])}, {kCodeRouteDestinations, Any(&DetourRoutes<true>), reinterpret_cast<void**>(&g_routes[1])},
        {kCodeLuaTradeAbroad, Any(&DetourLuaTradeAbroad), reinterpret_cast<void**>(&g_luaTradeAbroad)}};
    for (const auto& h : hooks) if (!Hook(kTrade, h.code, h.detour, h.game)) return false;
    g_repair.places.insert(g_repair.places.end(), {&kTradePlace<kTradeAbroad>, &kTradePlace<kTradeOrigin>, &kTradePlace<kTradeDestination>});
    for (const CodeRef* start : {&kCodeTradeOn, &kCodeTradeAbroadOn}) g_repair.starts.push_back(start->rva);
    return true;
}

bool Setup() {
    static const CodeRef* const codes[] = {
        &kCodePerCitizenOn, &kCodePerCitizenOff, &kCodePopulationYield, &kCodeOverallGrowth, &kCodeOtherGrowth, &kCodeCityGrowth, &kCodeAddGrowth,
        &kCodeTurnsToGrow, &kCodeHappinessGrowth, &kCodeHousingGrowth, &kCodeLoyaltyGrowth, &kCodeGrowthRate, &kCodeEconomyRules, &kCodeFoodNeeded,
        &kCodeGrowthNeeded, &kCodeWholeYield, &kCodeInfluence, &kCodeAllyEnvoys, &kCodeAllyCulture, &kCodeAllyTourism, &kCodeAlly, &kCodeAllianceType,
        &kCodeCityCulture, &kCodeCityTourism, &kCodeCorpsCost, &kCodeArmyCost, &kCodeCorpsCosts, &kCodeArmyCosts, &kCodeUnitType, &kCodeUnitPrice,
        &kCodePersonPercent, &kCodePersonPercent2, &kCodePersonDiscount, &kCodePersonOn, &kCodePersonOff, &kCodeDiscountOn, &kCodeDiscountOff, &kCodeBonuses, &kCodeFlatBonus, &kCodeEditPlayer};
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
        {kCodePersonOn, Any(&DetourPerson<false, false>), reinterpret_cast<void**>(&g_person[0][0])}, {kCodePersonOff, Any(&DetourPerson<false, true>), reinterpret_cast<void**>(&g_person[0][1])},
        {kCodeDiscountOn, Any(&DetourPerson<true, false>), reinterpret_cast<void**>(&g_person[1][0])}, {kCodeDiscountOff, Any(&DetourPerson<true, true>), reinterpret_cast<void**>(&g_person[1][1])},
        {kCodePopulationYield, Any(&DetourPopulationYield), reinterpret_cast<void**>(&g_populationYield)}, {kCodeOverallGrowth, Any(&DetourOverallGrowth), reinterpret_cast<void**>(&g_overallGrowth)},
        {kCodeOtherGrowth, Any(&DetourOtherGrowth), reinterpret_cast<void**>(&g_otherGrowth)}, {kCodeAddGrowth, Any(&DetourAddGrowth), reinterpret_cast<void**>(&g_addGrowth)},
        {kCodeCityGrowth, Any(&DetourCityGrowth), reinterpret_cast<void**>(&g_cityGrowth)}, {kCodeTurnsToGrow, Any(&DetourTurnsToGrow), reinterpret_cast<void**>(&g_turnsToGrow)},
        {kCodeInfluence, Any(&DetourInfluence), reinterpret_cast<void**>(&g_influence)}, {kCodeAllyCulture, Any(&DetourAllyCulture), reinterpret_cast<void**>(&g_allyCulture)},
        {kCodeAllyTourism, Any(&DetourAllyTourism), reinterpret_cast<void**>(&g_allyTourism)}, {kCodeCorpsCost, Any(&DetourOneCost<2>), reinterpret_cast<void**>(&g_oneCost[0])},
        {kCodeArmyCost, Any(&DetourOneCost<3>), reinterpret_cast<void**>(&g_oneCost[1])}, {kCodeCorpsCosts, Any(&DetourAllCosts<2>), reinterpret_cast<void**>(&g_allCosts[0])},
        {kCodeArmyCosts, Any(&DetourAllCosts<3>), reinterpret_cast<void**>(&g_allCosts[1])}};
    for (const auto& h : hooks) if (!Hook(kFix, h.code, h.detour, h.game)) return false;
    if (!Effects<Others>::Install() || !SetupPeople()) return false;
    g_repair.places.insert(g_repair.places.end(), {&kGrowthPlace, &kFormationPlace, &kStrategicPlace, &kUpgradePlace, &kPerCitizenPlace});
    Effects<Others>::Repairable();
    for (const CodeRef* start : {&kCodePerCitizenOn, &kCodePersonOn, &kCodeDiscountOn}) g_repair.starts.push_back(start->rva);
    HookFractions();
    g_tradeOn = SetupTrade();
    g_cityYields = SetupCityYields();
    return true;
}

}

bool InstallPercentFixes(const EffectsHost& host, bool want) {
    g_host = host;
    g_cityYields = g_tradeOn = false;
    return g_on = want && Setup();
}
bool PercentsOn() { return g_on; }

}

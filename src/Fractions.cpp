#include <math.h>
#include <stdlib.h>
#include <string>
#include <unordered_map>
#include <vector>
#include "Exact.h"
#include "Fractions.h"

namespace plotfix {
namespace {

bool g_use = false;

std::unordered_map<P, std::vector<int>>* g_ofEffect = new std::unordered_map<P, std::vector<int>>();
struct Rest { P city; std::vector<int> slots; };
std::unordered_map<unsigned long long, Rest>* g_ofCity = new std::unordered_map<unsigned long long, Rest>();
P g_game = nullptr;

unsigned long long Key(P city) { return static_cast<unsigned long long>(At<unsigned>(city, 0xd8)) << 32 | At<unsigned>(city, 0xa8); }

bool Read(const std::string& text, int* hundredths) {
    char* end = nullptr;
    const float x = strtof(text.c_str(), &end);
    if (end == text.c_str() || !(fabsf(x) < 1e6f)) return false;
    while (*end == ' ') ++end;
    if (*end) return false;
    const int cut = static_cast<int>((x - floorf(x)) * 256.0f) & 0xff, all = (cut * 100 + 255) >> 8;
    *hundredths = (all * 256) / 100 == cut ? all : 0;
    return true;
}
std::vector<int> Rests(P definition) {
    std::vector<int> found;
    if (Flag(definition, 0x18) || Flag(definition, 0x20)) return found;
    P* arguments = Slot<P*(__fastcall*)(P)>(definition, 0x48)(definition);
    for (P a = arguments[0]; a != arguments[1]; a += 0xa0) {
        if (At<std::string>(a, 0) != "Amount") continue;
        if (const std::string& scale = At<std::string>(a, 0x40); !scale.empty() && scale != "ARGTYPE_IDENTITY") return found;
        const std::string& text = At<std::string>(a, 0x20);
        bool any = false;
        for (size_t from = 0; from <= text.size();) {
            const size_t to = text.find(',', from) == std::string::npos ? text.size() : text.find(',', from);
            int hundredths = 0;
            if (Read(text.substr(from, to - from), &hundredths)) found.push_back(hundredths), any |= hundredths != 0;
            from = to + 1;
        }
        if (!any) found.clear();
        return found;
    }
    return found;
}
void Look(P effect, P definition) {
    if (!effect || !definition || !IsStart(effect)) return;
    std::vector<int> rests = Rests(definition);
    if (rests.empty()) g_ofEffect->erase(effect);
    else (*g_ofEffect)[effect] = std::move(rests);
}

typedef P(__fastcall* ModifierCode)(P self, P effects, P* owner, P* definition, P* collection, P* effect);
ModifierCode g_modifier = nullptr;
P __fastcall DetourModifier(P self, P effects, P* owner, P* definition, P* collection, P* effect) {
    if (g_use && definition && effect) Look(*effect, *definition);
    return g_modifier(self, effects, owner, definition, collection, effect);
}

}

bool IsStart(P effect) {
    for (const size_t slot : {size_t{0x28}, size_t{0x60}}) {
        const uintptr_t at = reinterpret_cast<uintptr_t>(At<P>(At<P>(effect, 0), slot)) - reinterpret_cast<uintptr_t>(g_host.base);
        for (const uintptr_t start : g_repair.starts) if (at == start) return true;
    }
    return false;
}

void ResetFractions() { g_use = false, g_modifier = nullptr; g_ofEffect->clear(), g_ofCity->clear(); }
void HookFractions() {
    static const CodeRef* const codes[] = {&kCodeNewModifier};
    if (!g_modifier && AllMatch(kDecimals, codes)) Hook(kDecimals, kCodeNewModifier, Any(&DetourModifier), reinterpret_cast<void**>(&g_modifier));
}
void UseFractions(bool on) { g_use = on && g_modifier; }
bool ReadsFractions() { return g_use; }
int Fraction(P effect, unsigned index) {
    if (g_ofEffect->empty()) return 0;
    const auto found = g_ofEffect->find(effect);
    if (found == g_ofEffect->end()) return 0;
    return found->second[index < found->second.size() ? index : 0];
}

static void Add(unsigned long long key, P city, int slot, int hundredths) {
    if (g_game != Game()) g_ofCity->clear(), g_game = Game();
    Rest& rest = (*g_ofCity)[key];
    rest.city = city;
    if (rest.slots.size() <= static_cast<size_t>(slot)) rest.slots.resize(slot + 1);
    rest.slots[slot] += hundredths;
}
static int Of(unsigned long long key, int slot) {
    const auto found = g_ofCity->find(key);
    if (found == g_ofCity->end() || g_game != Game() || static_cast<size_t>(slot) >= found->second.slots.size()) return 0;
    return found->second.slots[slot];
}
void AddToCity(P city, int slot, int hundredths) { Add(Key(city), city, slot, hundredths); }
void AddToPlayer(P player, int slot, int hundredths) { Add(reinterpret_cast<unsigned long long>(player), nullptr, slot, hundredths); }
int HundredthsOf(P city, int slot) { return g_ofCity->empty() ? 0 : Of(Key(city), slot); }
int HundredthsOfPlayer(P player, int slot) { return g_ofCity->empty() ? 0 : Of(reinterpret_cast<unsigned long long>(player), slot); }
int OfCity(P city, int yield) {
    return Stored(HundredthsOf(city, yield));
}
void ForgetCities() { g_ofCity->clear(), g_game = nullptr; }
void CitiesCounted() {
    for (const auto& c : *g_ofCity)
        if (c.second.city) for (size_t yield = 0; yield < c.second.slots.size() && yield < At<unsigned>(c.second.city, 0x4c0); ++yield)
            At<char>(At<P>(c.second.city, 0x1950), yield * 8 + 4) = 0;
}
long long FractionsInCities() {
    long long sum = 0;
    for (const auto& c : *g_ofCity) for (const int n : c.second.slots) sum += n;
    return sum;
}

}

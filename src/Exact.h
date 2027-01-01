#pragma once
#include <math.h>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>
#include "GameCode.h"

namespace plotfix {

inline int Percent(int stored) { return static_cast<int>((static_cast<long long>(stored) * 100 + 128) >> 8); }
inline int Stored(int percent) {
    const long long n = static_cast<long long>(percent) * 256 + 50;
    return static_cast<int>(n >= 0 ? n / 100 : -((99 - n) / 100));
}
inline int Halves(int stored) { return static_cast<int>((static_cast<long long>(stored) * 200 + 128) >> 8); }
inline int StoredHalves(int halves) {
    const long long n = static_cast<long long>(halves) * 256 + 100;
    return static_cast<int>(n >= 0 ? n / 200 : -((199 - n) / 200));
}
inline int NearestHalves(int stored, int like) {
    const int odd = like & 1;
    return static_cast<int>((static_cast<long long>(stored) * 200 - odd * 256 + 256) >> 9) * 2 + odd;
}
inline int GameStored(int percent) {
    const float x = static_cast<float>(percent) * 0.01f, whole = floorf(x);
    return (static_cast<int>((x - whole) * 256.0f) & 0xff) | static_cast<int>(whole) * 256;
}

class Share {
    unsigned long long m_over = 1, m_under = 1;
    bool m_negative = false;
    static unsigned long long Common(unsigned long long a, unsigned long long b) {
        while (b) { const unsigned long long rest = a % b; a = b; b = rest; }
        return a;
    }
public:
    void Percent(long long percent) { Times(100 + percent, 100); }
    void Halves(long long halves) { Times(200 + halves, 200); }
    void Times(long long factor, unsigned long long under) {
        if (factor < 0) { m_negative = !m_negative; factor = -factor; }
        unsigned long long over = static_cast<unsigned long long>(factor);
        unsigned long long c = Common(over, under);
        over /= c, under /= c;
        c = Common(over, m_under), over /= c, m_under /= c;
        c = Common(m_over, under), m_over /= c, under /= c;

        while (over && m_over > ~0ull / over) m_over >>= 1, m_under = m_under > 1 ? m_under >> 1 : 1;
        while (m_under > ~0ull / under) m_over >>= 1, m_under >>= 1;
        m_over *= over, m_under *= under;
    }
    int Of(long long amount) const {
        const bool negative = (amount < 0) != m_negative;
        unsigned long long high, rest = 0;
        const unsigned long long low = _umul128(static_cast<unsigned long long>(amount < 0 ? -amount : amount), m_over, &high);
        unsigned long long n = high >= m_under ? ~0ull : _udiv128(high, low, m_under, &rest);
        if (negative && rest) ++n;
        if (n > 0x7fffffff) n = 0x7fffffff;
        return negative ? -static_cast<int>(n) : static_cast<int>(n);
    }
};

struct Span { int* data; unsigned count; };
struct Place {
    Span (*find)(P owner);
    int base;
    bool ofPlayer;
    bool percents = true;
    int off = 0;
};
struct StoredEffect { const CodeRef *start, *end; const Place* place; size_t percent; };
typedef long long(__fastcall* EffectCode)(P effect, P owner);

struct Repair {
    std::vector<const Place*> places;
    std::vector<uintptr_t> starts;
    bool recording = false;
    std::unordered_map<const int*, long long> sum;
    std::unordered_set<const int*> odd;
};
inline Repair g_repair;
bool IsStart(P effect);
int Fraction(P effect, unsigned index);

inline void Settle(int& value, int before, int base, long long halves) {
    if (g_repair.recording) {
        g_repair.sum[&value] += halves;
        value = before;
        return;
    }
    value = base + StoredHalves(static_cast<int>(Halves(before - base) + halves));
}

inline void Correct(int& value, int before, int base, int percent, int halves) {
    const int change = value - before, step = GameStored(percent);
    if (change) Settle(value, before, base, step && change % step == 0 ? static_cast<long long>(change / step) * halves : 2 * Percent(change));
}

template <class Fix> struct Effects {
    static constexpr size_t kCount = sizeof(Fix::kEffects) / sizeof(Fix::kEffects[0]);
    static inline EffectCode game[kCount][2];
    template <size_t I, bool End> static long long __fastcall Detour(P effect, P owner) {
        if (!Fix::On() || !effect || !owner) return game[I][End](effect, owner);
        const StoredEffect& e = Fix::kEffects[I];
        Span list = e.place->find(owner);
        const std::vector<int> before(list.data, list.data + list.count);
        int& whole = At<int>(effect, e.percent);
        const int percent = whole, halves = 2 * percent + (Fraction(effect, 0) == 50), step = percent || !halves ? percent : 1;
        whole = step;
        const long long answer = game[I][End](effect, owner);
        whole = percent;
        list = e.place->find(owner);
        for (unsigned i = 0; i < list.count && i < before.size(); ++i)
            Correct(list.data[i], before[i], e.place->base, End ? -step : step, End ? -halves : halves);
        return answer;
    }
    static bool Match() {
        for (const StoredEffect& e : Fix::kEffects) {
            const CodeRef* const pair[] = {e.start, e.end};
            if (!AllMatch(Fix::kName, pair)) return false;
        }
        return true;
    }
    template <size_t... I> static bool HookAll(std::index_sequence<I...>) {
        return ((Hook(Fix::kName, *Fix::kEffects[I].start, Any(&Detour<I, false>), reinterpret_cast<void**>(&game[I][0])) &&
                 Hook(Fix::kName, *Fix::kEffects[I].end, Any(&Detour<I, true>), reinterpret_cast<void**>(&game[I][1]))) && ...);
    }
    static bool Install() { return HookAll(std::make_index_sequence<kCount>()); }
    static void Repairable() {
        for (const StoredEffect& e : Fix::kEffects) g_repair.starts.push_back(e.start->rva);
    }
};

}

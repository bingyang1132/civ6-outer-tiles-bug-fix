#pragma once
#include <windows.h>
#include <intrin.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <memory>
#include "PlotEffects.h"
#include "PlotEffectsPatterns.h"

namespace plotfix {

typedef unsigned char* P;

typedef std::shared_ptr<void> Ref;
typedef std::weak_ptr<void> WeakRef;

inline EffectsHost g_host{};
inline bool g_anyHook = false;

const uintptr_t kRvaGame = 0xb8aa68;
const uintptr_t kVtDynamicModifier = 0xaa3ec8;

template <typename T> T& At(void* p, size_t offset) { return *reinterpret_cast<T*>(static_cast<P>(p) + offset); }
template <typename F> F Slot(void* object, size_t offset) { return *reinterpret_cast<F*>(At<P>(object, 0) + offset); }
template <typename F> F Fn(const CodeRef& code) { return reinterpret_cast<F>(g_host.base + code.rva); }
template <typename F> void* Any(F f) { return reinterpret_cast<void*>(f); }
inline bool IsTable(void* object, uintptr_t rva) { return object && At<P>(object, 0) == g_host.base + rva; }
inline bool Flag(void* definition, size_t slot) { return Slot<char(__fastcall*)(void*)>(definition, slot)(definition) != 0; }

inline void Log(const char* format, ...) {
    char text[400];
    va_list args;
    va_start(args, format);
    vsnprintf(text, sizeof(text), format, args);
    va_end(args);
    g_host.log(text);
}

inline int Nibble(char c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1; }
inline bool Matches(const CodeRef& code) {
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

inline P Target(const CodeRef& from, size_t next) {
    P end = g_host.base + from.rva + next;
    int32_t distance;
    memcpy(&distance, end - 4, sizeof(distance));
    return end + distance;
}

inline void* ReturnSite(const CodeRef& from, size_t next, const CodeRef& to) {
    P site = g_host.base + from.rva + next;
    return site[-5] == 0xE8 && Target(from, next) == g_host.base + to.rva ? site : nullptr;
}

inline uintptr_t TableEntry(uintptr_t table, size_t offset) {
    if (table + offset + 8 > g_host.size) return 0;
    return reinterpret_cast<uintptr_t>(At<P>(g_host.base, table + offset)) - reinterpret_cast<uintptr_t>(g_host.base);
}
inline bool CommonCode() { return Target(kCodeEditMap, 7) == g_host.base + kRvaGame; }
inline bool Hook(const char* fix, const CodeRef& code, void* detour, void** original) {
    if (g_host.hook(g_host.base + code.rva, detour, original) && *original) return g_anyHook = true;
    Log("%s: could not hook %s - this fix is not installed", fix, code.name);
    return false;
}

struct CodeChange { uintptr_t rva; size_t size; unsigned char before[65], after[65]; };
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

inline P Game() { return At<P>(g_host.base, kRvaGame); }
inline P Map() { return Fn<P(__fastcall*)()>(kCodeEditMap)(); }
inline P PlotAttributes(void* plot) { return Slot<P(__fastcall*)(void*)>(plot, 0x30)(plot); }
inline int Owner(void* plot) { return At<signed char>(PlotAttributes(plot), 0x1c); }
inline int OwnerCity(void* plot) { return At<int>(PlotAttributes(plot), 0xc); }
inline int Improvement(void* plot) { return At<short>(plot, 0x44); }
inline bool Pillaged(void* plot) { return (At<unsigned char>(plot, 0x4d) & 1) != 0; }

inline P Next(P node) {
    P right = At<P>(node, 0x10);
    if (!At<char>(right, 0x19)) {
        while (!At<char>(At<P>(right, 0), 0x19)) right = At<P>(right, 0);
        return right;
    }
    P up = At<P>(node, 8);
    while (!At<char>(up, 0x19) && node == At<P>(up, 0x10)) { node = up; up = At<P>(up, 8); }
    return up;
}

}

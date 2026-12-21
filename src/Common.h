#pragma once

#ifndef CIV6_PLUGIN_GAMECORE
#define CIV6_PLUGIN_GAMECORE
#endif
#include "HookAPI.h"

namespace plotfix {

struct Field { size_t at, next; };

struct Pattern {
    static constexpr size_t kMax = 1024;
    unsigned char bytes[kMax];
    bool          wild[kMax];
    size_t        len;
};

static inline int HexNibble(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    return -1;
}

static inline bool ParsePattern(const char* text, Pattern* out) {
    out->len = 0;
    for (const char* p = text; *p;) {
        if (*p == ' ') { ++p; continue; }
        if (out->len >= Pattern::kMax || !p[1]) return false;
        if (p[0] == '?' && p[1] == '?') {
            out->bytes[out->len] = 0;
            out->wild[out->len] = true;
        } else {
            const int hi = HexNibble(p[0]), lo = HexNibble(p[1]);
            if (hi < 0 || lo < 0) return false;
            out->bytes[out->len] = static_cast<unsigned char>(hi * 16 + lo);
            out->wild[out->len] = false;
        }
        ++out->len;
        p += 2;
    }
    return out->len > 0;
}

static inline bool MatchPattern(const void* at, const Pattern& pat) {
    const unsigned char* b = static_cast<const unsigned char*>(at);
    for (size_t i = 0; i < pat.len; ++i)
        if (!pat.wild[i] && b[i] != pat.bytes[i]) return false;
    return true;
}

static inline const unsigned char* RelTarget(const void* fn, size_t at, size_t next) {
    const unsigned char* b = static_cast<const unsigned char*>(fn);
    int32_t disp;
    memcpy(&disp, b + at, sizeof(disp));
    return b + next + disp;
}

static inline void* ResolveVerified(HookAPI* api, const char* plugin, const char* label, uintptr_t rva,
                                    const Pattern& pat) {
    void* raw = api->ResolveByRvaEx(kHookImageGameCoreXP2, rva, kSectionImage);
    if (raw && MatchPattern(raw, pat)) return raw;
    void* mapped = api->ResolveByRva(kHookImageGameCoreXP2, rva);
    if (mapped && mapped != raw && MatchPattern(mapped, pat)) {
        api->Log("[%s] %s: matched via loader remapping at %p (rva 0x%llx)", plugin, label, mapped,
                 static_cast<unsigned long long>(rva));
        return mapped;
    }
    api->Log("[%s] %s: code mismatch (raw %p, remapped %p, rva 0x%llx) - unsupported game build", plugin,
             label, raw, mapped, static_cast<unsigned long long>(rva));
    return nullptr;
}

}

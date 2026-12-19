#pragma once
#include <stdint.h>

namespace plotfix {

static const int kRingCap = 15;
static const int kOffsetCount = 1 + 3 * kRingCap * (kRingCap + 1);

struct HexOffset { int8_t dq, dr; };

struct RingTable {
    HexOffset off[kOffsetCount];
    int start[kRingCap + 2];
};

static inline int HexDistance(int dq, int dr) {
    const int a = dq < 0 ? -dq : dq, b = dr < 0 ? -dr : dr, s = dq + dr, c = s < 0 ? -s : s;
    return (a + b + c) / 2;
}

static inline int PlotCountForRadius(int r) { return r < 0 ? 0 : 1 + 3 * r * (r + 1); }

static inline int RadiusForPlotCount(int n) {
    for (int r = 0; r <= kRingCap; ++r)
        if (PlotCountForRadius(r) == n) return r;
    return -1;
}

static inline void BuildRingTable(RingTable* t) {
    int n = 0;
    for (int r = 0; r <= kRingCap; ++r) {
        t->start[r] = n;
        for (int dq = -r; dq <= r; ++dq)
            for (int dr = -r; dr <= r; ++dr)
                if (HexDistance(dq, dr) == r) {
                    t->off[n].dq = static_cast<int8_t>(dq);
                    t->off[n].dr = static_cast<int8_t>(dr);
                    ++n;
                }
    }
    t->start[kRingCap + 1] = n;
}

static inline int FloorHalf(int v) { return v >= 0 ? v >> 1 : (v - 1) / 2; }

struct MapShape { int width, height; bool wrapX, wrapY; };

static inline bool OffsetToPlot(const MapShape& m, int x, int y, int dq, int dr, int* outX, int* outY) {
    int ny = y + dr;
    int nx = (x - FloorHalf(y)) + dq + FloorHalf(ny);
    if (m.wrapX && m.width > 0) { nx %= m.width; if (nx < 0) nx += m.width; }
    if (m.wrapY && m.height > 0) { ny %= m.height; if (ny < 0) ny += m.height; }
    if (nx < 0 || nx >= m.width || ny < 0 || ny >= m.height) return false;
    *outX = nx;
    *outY = ny;
    return true;
}

}

#include "Common.h"
#include "HexRings.h"
#include "EngineFixes.h"
#include "PlotEffects.h"
#include "PrecisionFixes.h"
#include "PercentFixes.h"
#include "PowerFix.h"
#include "EffectFlags.h"
#include <stdio.h>
#include <wchar.h>
#include <vector>

using namespace plotfix;

static const char* const kPlugin  = "PlotFix";
static const char* const kVersion = "1.4.0";
static const int kVersionNumber = 10400;
static HookAPI* g_api = nullptr;
static bool g_overflowFixed = false;

static const uintptr_t kRvaRecImpr = 0x11d3c0;
static const char kPatRecImpr[] =
    "40 53 55 56 41 54 41 55 41 56 41 57 48 83 EC 20 48 8B 01 4C 8B F1 48 63 98 D8 00 00 00 E8 ?? ?? ?? ?? 48 8B 40 "
    "20 48 8B 14 D8 48 8B 82 F0 06 00 00 48 89 44 24 70 E8 ?? ?? ?? ?? 4C 8B E0 E8 ?? ?? ?? ?? 4D 8B 3E 48 8B F0 48 "
    "89 44 24 68 49 63 9F D8 00 00 00 E8 ?? ?? ?? ?? 48 8B 48 20 4C 8B 2C D9 B9 02 00 00 00 E8 ?? ?? ?? ?? 83 C0 12 "
    "33 ED 89 44 24 60 85 C0 0F 8E 34 01 00 00 48 89 7C 24 78 8B D5 49 8B CF E8 ?? ?? ?? ?? 48 8B F8 48 85 C0 0F 84 "
    "08 01 00 00 48 8B 10 48 8B C8 FF 52 30 49 8B 0E 0F BE 50 1C 3B 91 D8 00 00 00 0F 85 EC 00 00 00 48 8B 17 48 8B "
    "CF FF 52 30 41 8B 8F A8 00 00 00 39 48 0C 0F 85 D3 00 00 00 0F BF 5F 44 83 FB FF 0F 84 C6 00 00 00 49 8B 0C 24 "
    "49 8B 44 24 08 48 2B C1 8B D3 48 C1 F8 03 48 3B D0 73 06 48 8B 04 D9 EB 02 33 C0 8B 50 1C 48 8B CE E8 ?? ?? ?? "
    "?? 48 8B F0 48 85 C0 0F 84 8B 00 00 00 48 8B 40 60 48 85 C0 74 13 8B 50 14 49 8B 8D F0 06 00 00 E8 ?? ?? ?? ?? "
    "84 C0 74 6F 48 8B 46 68 48 85 C0 74 13 8B 50 14 49 8B 8D 18 07 00 00 E8 ?? ?? ?? ?? 84 C0 74 53 8B 4E 1C E8 ?? "
    "?? ?? ?? 4D 8B 4E 38 41 B8 64 00 00 00 49 8B 4E 30 49 3B C9 74 15 39 19 75 08 41 83 C0 9C 44 03 41 0C 48 83 C1 "
    "14 49 3B C9 75 EB 48 8B D7 8B C8 E8 ?? ?? ?? ?? 48 8B CF 8B D8 E8 ?? ?? ?? ?? 48 8B 4C 24 70 8B D0 44 8B C3 E8 "
    "?? ?? ?? ?? 48 8B 74 24 68 FF C5 3B 6C 24 60 0F 8C D6 FE FF FF 48 8B 7C 24 78 48 83 C4 20 41 5F 41 5E 41 5D 41 "
    "5C 5E 5D 5B C3";
static const Field kFPlayerMgr[]   = { {0x01e, 0x022}, {0x056, 0x05a} };
static const Field kFImprDefs[]    = { {0x037, 0x03b} };
static const Field kFTourDefs[]    = { {0x03f, 0x043} };
static const Field kFPlotCount[]   = { {0x068, 0x06c} };
static const Field kFFind[]        = { {0x100, 0x104} };
static const Field kFHasCivic[]    = { {0x124, 0x128} };
static const Field kFHasTech[]     = { {0x140, 0x144} };
static const Field kFSourceType[]  = { {0x14c, 0x150} };
static const Field kFOnPlot[]      = { {0x17e, 0x182} };
static const Field kFPlotIndex[]   = { {0x188, 0x18c} };
static const Field kFAddTourism[]  = { {0x197, 0x19b} };

static const uintptr_t kRvaGetImpr = 0x11cd40;
static const char kPatGetImpr[] =
    "40 53 55 41 54 41 55 41 56 41 57 48 83 EC 28 4C 8B E1 45 33 F6 E8 ?? ?? ?? ?? 48 8B D8 48 89 44 24 60 E8 ?? ?? "
    "?? ?? 4D 8B 3C 24 48 89 44 24 70 41 8B 8F D8 00 00 00 E8 ?? ?? ?? ?? 41 8D 4E 02 48 89 44 24 68 E8 ?? ?? ?? ?? "
    "33 ED 44 8D 68 12 45 85 ED 0F 8E 3B 01 00 00 48 89 74 24 78 48 89 7C 24 20 8B D5 49 8B CF E8 ?? ?? ?? ?? 48 8B "
    "F0 48 85 C0 0F 84 06 01 00 00 48 8B 00 48 8B CE FF 50 30 0F BE 48 1C 49 8B 04 24 3B 88 D8 00 00 00 0F 85 E9 00 "
    "00 00 48 8B 06 48 8B CE FF 50 30 48 8B C8 41 8B 87 A8 00 00 00 39 41 0C 0F 85 CD 00 00 00 0F BF 7E 44 83 FF FF "
    "0F 84 C0 00 00 00 48 8B 0B 48 8B 43 08 48 2B C1 8B D7 48 C1 F8 03 48 3B D0 73 06 48 8B 04 F9 EB 02 33 C0 8B 50 "
    "1C 48 8B 4C 24 70 E8 ?? ?? ?? ?? 48 8B D8 48 85 C0 0F 84 85 00 00 00 48 8B 40 60 48 85 C0 74 18 8B 50 14 48 8B "
    "44 24 68 48 8B 88 F0 06 00 00 E8 ?? ?? ?? ?? 84 C0 74 64 48 8B 43 68 48 85 C0 74 18 8B 50 14 48 8B 44 24 68 48 "
    "8B 88 18 07 00 00 E8 ?? ?? ?? ?? 84 C0 74 43 8B 4B 1C E8 ?? ?? ?? ?? 49 8B 54 24 38 44 8B C8 49 8B 44 24 30 41 "
    "B8 64 00 00 00 48 3B C2 74 15 39 38 75 08 41 83 C0 9C 44 03 40 0C 48 83 C0 14 48 3B C2 75 EB 48 8B D6 41 8B C9 "
    "E8 ?? ?? ?? ?? 44 03 F0 48 8B 5C 24 60 FF C5 41 3B ED 0F 8C D9 FE FF FF 48 8B 7C 24 20 48 8B 74 24 78 41 8B C6 "
    "48 83 C4 28 41 5F 41 5E 41 5D 41 5C 5D 5B C3";
static const Field kGImprDefs[]   = { {0x016, 0x01a} };
static const Field kGTourDefs[]   = { {0x023, 0x027} };
static const Field kGPlotCount[]  = { {0x046, 0x04a} };
static const Field kGFind[]       = { {0x0e5, 0x0e9} };
static const Field kGHasCivic[]   = { {0x10e, 0x112} };
static const Field kGHasTech[]    = { {0x12f, 0x133} };
static const Field kGSourceType[] = { {0x13b, 0x13f} };
static const Field kGOnPlot[]     = { {0x173, 0x177} };

static const uintptr_t kRvaGetFeat = 0x11cb80;
static const char kPatGetFeat[] =
    "48 89 6C 24 10 48 89 74 24 18 57 41 56 41 57 48 83 EC 20 48 8B 29 4C 8B F9 33 F6 8B 8D D8 00 00 00 E8 ?? ?? ?? "
    "?? 8D 4E 02 E8 ?? ?? ?? ?? 33 FF 44 8D 70 12 45 85 F6 7E 68 48 89 5C 24 40 66 90 8B D7 48 8B CD E8 ?? ?? ?? ?? "
    "48 8B D8 48 85 C0 74 43 48 8B 00 48 8B CB FF 50 30 0F BE 48 1C 49 8B 07 3B 88 D8 00 00 00 75 2B 48 8B 03 48 8B "
    "CB FF 50 30 48 8B C8 8B 85 A8 00 00 00 39 41 0C 75 14 66 83 7B 3C FF 74 0D 41 8B 4F 20 33 D2 85 C9 0F 4F D1 03 "
    "F2 FF C7 41 3B FE 7C A4 48 8B 5C 24 40 48 8B 6C 24 48 8B C6 48 8B 74 24 50 48 83 C4 20 41 5F 41 5E 5F C3";
static const Field kHPlotCount[] = { {0x02a, 0x02e} };

static const uintptr_t kRvaRecFeat = 0x11d2d0;
static const char kPatRecFeat[] =
    "48 89 5C 24 20 41 54 41 56 41 57 48 83 EC 20 48 8B 01 4C 8B F9 48 63 98 D8 00 00 00 E8 ?? ?? ?? ?? 4D 8B 37 48 "
    "8B 40 20 41 83 BE B0 0B 00 00 00 48 8B 14 D8 4C 8B A2 F0 06 00 00 0F 8E 9D 00 00 00 48 89 6C 24 40 B9 02 00 00 "
    "00 48 89 74 24 48 E8 ?? ?? ?? ?? 33 F6 8D 68 12 85 ED 7E 76 48 89 7C 24 50 8B D6 49 8B CE E8 ?? ?? ?? ?? 48 8B "
    "D8 48 85 C0 74 54 48 8B 00 48 8B CB FF 50 30 0F BE 48 1C 49 8B 07 3B 88 D8 00 00 00 75 3C 48 8B 03 48 8B CB FF "
    "50 30 41 8B 8E A8 00 00 00 39 48 0C 75 27 66 83 7B 3C FF 74 20 41 8B 47 20 33 FF 85 C0 48 8B CB 0F 4F F8 E8 ?? "
    "?? ?? ?? 8B D0 44 8B C7 49 8B CC E8 ?? ?? ?? ?? FF C6 3B F5 7C 94 48 8B 7C 24 50 48 8B 6C 24 40 48 8B 74 24 48 "
    "48 8B 5C 24 58 48 83 C4 20 41 5F 41 5E 41 5C C3";
static const Field kRPlayerMgr[]  = { {0x01d, 0x021} };
static const Field kRPlotCount[]  = { {0x051, 0x055} };
static const Field kRPlotIndex[]  = { {0x0b8, 0x0bc} };
static const Field kRAddTourism[] = { {0x0c5, 0x0c9} };

static const uintptr_t kRvaAssign = 0x110ba0;
static const char kPatAssign[] =
    "48 8B C4 88 50 10 55 53 56 57 41 54 41 55 41 56 41 57 48 8D 68 A8 48 81 EC 18 01 00 00 4C 8B F9 0F 29 70 A8 48 "
    "8B 09 48 8D 55 60 0F 29 78 98 48 81 C1 70 09 00 00 44 0F 29 40 88 E8 ?? ?? ?? ?? 33 C9 48 89 4C 24 40 44 8B F1 "
    "89 4D 78 8B F9 44 8B 00 8B F1 8B C1 41 C1 F8 08 41 F7 D8 48 89 4C 24 38 45 85 C0 89 4C 24 34 B9 02 00 00 00 41 "
    "0F 4F C0 89 44 24 50 49 8B 07 44 0F B7 A0 D8 00 00 00 44 8B A8 A8 00 00 00 66 44 89 65 60 44 89 6C 24 30 E8 ?? "
    "?? ?? ?? 83 C0 12 89 45 70 0F 84 F8 03 00 00 0F 10 74 24 38 8B D8 66 0F 1F 44 00 00 49 8B 0F 8B D6 E8 ?? ?? ?? "
    "?? B9 10 00 00 00 48 89 44 24 70 48 8B F0 48 C7 45 D8 00 00 00 00 E8 ?? ?? ?? ?? 48 85 C0 0F 84 F1 03 00 00 48 "
    "8D 0D ?? ?? ?? ?? 48 89 08 B9 02 00 00 00 66 89 48 0A 66 44 89 60 08 44 89 68 0C 48 89 45 D8 E8 ?? ?? ?? ?? 48 "
    "8B C8 4C 8D 45 A0 48 8B D6 E8 ?? ?? ?? ??";
static const Field kAPlotCount[]  = { {0x093, 0x097} };
static const Field kAAppealGet[]  = { {0x0fe, 0x102} };
static const Field kAUpdAdj[]     = { {0x10d, 0x111} };

static const char kPatAppealGet[] = "48 8B 05 ?? ?? ?? ?? C3";

static const char kPatUpdAdj[] =
    "48 89 5C 24 08 55 56 57 41 54 41 55 41 56 41 57 48 83 EC 20 4D 8B F8 4C 8B E1 48 85 D2 0F 84 45 01 00 00 44 0F "
    "BF 6A 28 44 0F BF 72 2A 44 89 6C 24 68 44 89 74 24 6C E8 ?? ?? ?? ?? 48 8B 5C 24 68 48 8B F0 33 ED 4C 8D 05 ?? "
    "?? ?? ?? 48 83 FD FF 75 11 48 89 5C 24 68 8B CB 44 8B 44 24 6C E9 9C 00 00 00 45 85 F6 78 07 41 8B C6 D1 F8 EB "
    "09 41 8D 46 FF 99 2B C2 D1 F8 41 8B 8C A8 70 16 B6 00 45 8B 84 A8 88 16 B6 00 2B C8 41 03 CD 45 03 C6 78 07 41 "
    "8B C0 D1 F8 EB 09 41 8D 40 FF 99 2B C2 D1 F8 44 8B 4E 28 03 C8 80 7E 40 00 74 1D 85 C9 79 0C 8B C1 99 41 F7 F9 "
    "41 8D 0C 11 EB 0D 41 3B C9 7C 08 8B C1 99 41 F7 F9 8B CA 80 7E 41 00 44 8B 4E 2C 74 21 45 85 C0 79 0D 41 8B C0 "
    "99 41 F7 F9 45 8D 04 11 EB 0F 45 3B C1 7C 0A 41 8B C0 99 41 F7 F9 44 8B C2 89 4C 24 68 44 89 44 24 6C 81 F9 F1 "
    "D8 FF FF 7E 53 41 81 F8 F1 D8 FF FF 7E 4A 48 8B 06 48 8D 54 24 68 48 8B CE FF 50 38 48 8B F8 48 85 C0 74 34 48 "
    "8B D0 49 8B CC E8 ?? ?? ?? ?? 49 8B 4F 38 48 89 7C 24 78 48 85 C9 74 5A 4C 8B 01 48 8D 54 24 78 41 FF 50 10 84 "
    "C0 74 0B 48 8B D7 49 8B CC E8 ?? ?? ?? ?? 48 FF C5 48 83 FD 06 0F 8C DE FE FF FF 49 8B 4F 38 48 85 C9 74 14 48 "
    "8B 01 49 3B CF 0F 95 C2 FF 50 20 49 C7 47 38 00 00 00 00 48 8B 5C 24 60 48 83 C4 20 41 5F 41 5E 41 5D 41 5C 5F "
    "5E 5D C3";
static const Field kUEditMap[]    = { {0x038, 0x03c} };
static const Field kUUpdateOnly[] = { {0x12e, 0x132}, {0x157, 0x15b} };

static const char kPatUpdateOnly[] =
    "48 85 D2 74 7C 53 48 83 EC 30 48 8B DA 48 89 7C 24 40 E8 ?? ?? ?? ?? 48 8B CB 8B F8 E8 ?? ?? ?? ?? 3B F8 74 52 "
    "8B D7 48 8B CB E8 ?? ?? ?? ?? 48 8B 0D ?? ?? ?? ?? 44 8B C7 48 8B D3 48 8B 89 80 02 00 00 48 81 C1 B0 10 00 00 "
    "E8 ?? ?? ?? ?? 0F BF 43 28 48 8D 54 24 48 89 44 24 48 0F BF 43 2A 48 C7 44 24 20 A2 03 97 35 48 8B 4C 24 20 89 "
    "44 24 4C E8 ?? ?? ?? ?? 48 8B 7C 24 40 48 83 C4 30 5B C3";

static const uintptr_t kRvaTourOn = 0x27d164;
static const char kPatTourOn[] =
    "41 8B D8 4C 8B F2 4C 8B E9 E8 ?? ?? ?? ?? 4D 8B 8D 90 00 00 00 45 33 FF 4C 8B E0 48 89 44 24 78 45 89 3E 49 8B "
    "89 20 07 00 00 E8 ?? ?? ?? ?? 8B CB 48 63 F8 E8 ?? ?? ?? ?? 48 8B E8 48 89 44 24 60 48 8B 88 20 07 00 00 E8 ?? "
    "?? ?? ?? 49 8B 8D 90 00 00 00 48 8B 99 D0 06 00 00 48 8B 9B D0 00 00 00 48 85 DB 0F 84 76 01 00 00 48 63 F0 4C "
    "8B E7 48 89 74 24 68 66 0F 1F 44 00 00 48 8B 0B 48 81 C1 90 0B 00 00 E8 ?? ?? ?? ?? 8B F8 85 C0 7E 70 48 8B 8D "
    "F0 06 00 00 8B 81 50 05 00 00 85 C0 7E 26 45 39 BD 80 05 00 00 75 1D B9 64 00 00 00 2B C8 B8 1F 85 EB 51 0F AF "
    "CF F7 E9 8B FA C1 FF 05 8B C7 C1 E8 1F 03 F8 49 83 FC FF 74 33 48 83 FE FF 74 2D 4C 3B E6 74 28 48 8B 05 ?? ?? "
    "?? ?? B9 64 00 00 00 2B 88 D4 06 00 00 B8 1F 85 EB 51 0F AF CF F7 E9 8B FA C1 FF 05 8B C7 C1 E8 1F 03 F8 48 8B "
    "0B 48 81 C1 90 0B 00 00 E8 ?? ?? ?? ?? 8D 34 07 85 F6 0F 8E AF 00 00 00 48 8B 0B 83 B9 E0 0B 00 00 FF 0F 84 99 "
    "00 00 00 48 8B 8D 38 07 00 00 8B B9 A8 00 00 00 E8 ?? ?? ?? ?? 48 8B 28 48 8B 48 08 48 2B CD 48 C1 F9 03 48 3B "
    "F9 73 07 48 8B 6C FD 00 EB 03 49 8B EF 48 8B 03 8B B8 E0 0B 00 00 E8 ?? ?? ?? ?? 48 8B 10 48 8B 48 08 48 2B CA "
    "48 C1 F9 03 48 3B F9 73 06 48 8B 04 FA EB 03 49 8B C7 48 85 ED 74 36 48 85 C0 74 31 8B 40 1C 39 45 1C 48 8B 6C "
    "24 60 7C 29 48 8B 03 8B 88 E4 0B 00 00 B8 1F 85 EB 51 83 C1 64 0F AF CE F7 E9 8B F2 C1 FE 05 8B C6 C1 E8 1F 03 "
    "F0 EB 05 48 8B 6C 24 60 C1 E6 08 41 01 36 48 8B 5B 10 48 8B 74 24 68 48 85 DB 0F 85 A0 FE FF FF 4C 8B 64 24 78 "
    "45 39 3E 0F 8E 68 01 00 00 49 8B 85 90 00 00 00 41 8B F7 8B BD D8 00 00 00 8B 98 D8 00 00 00 E8 ?? ?? ?? ?? 48 "
    "8B C8 44 8B C7 8B D3 E8 ?? ?? ?? ?? 84 C0 74 14 48 8B 05 ?? ?? ?? ?? 8B B0 E4 06 00 00 41 03 B5 28 06 00 00 49 "
    "8B 85 90 00 00 00 8B 95 D8 00 00 00 48 8B 88 E0 06 00 00 E8 ?? ?? ?? ?? 4C 8B 0D ?? ?? ?? ?? 84 C0 74 07 41 03 "
    "B1 DC 06 00 00 49 8B 85 90 00 00 00 48 8B 88 F0 06 00 00 48 8B 85 F0 06 00 00 8B 91 C0 00 00 00 44 8B 80 C0 00 "
    "00 00 41 3B D0 74 47 83 FA FF 74 42 41 83 F8 FF 74 3C 49 8B 0C 24 49 8B 44 24 08 48 2B C1 48 C1 F8 03 48 3B D0 "
    "73 06 48 8B 14 D1 EB 03 49 8B D7 44 8B 52 28 4C 3B C0 73 04 4E 8B 3C C1 41 8B 47 28 41 03 C2 41 0F AF 81 CC 06 "
    "00 00 03 F0 E8 ?? ?? ?? ?? 49 8B 8D 90 00 00 00 48 8B D8 8B 91 D8 00 00 00 48 8B C8 E8 ?? ?? ?? ?? 84 C0 74 1B "
    "49 8B 8D 90 00 00 00 8B 91 D8 00 00 00 48 8B CB E8 ?? ?? ?? ?? 85 C0 7E 02 03 F0 48 8B 85 F0 06 00 00 2B B0 68 "
    "05 00 00 B8 9C FF FF FF 3B F0 0F 4C F0 8D 46 64 C1 E0 08 48 63 C8 49 63 06 48 0F AF C8 48 B8 0B D7 A3 70 3D 0A "
    "D7 A3 48 C1 F9 08 4C 63 C1 49 C1 E0 08 49 F7 E8 49 03 D0 48 C1 FA 0E 48 8B C2 48 C1 E8 3F 48 03 D0 41 89 16 41 "
    "8B 85 20 05 00 00 41 01 06 49 8B C6 48 8B 5C 24 70 48 83 C4 20 41 5F 41 5E 41 5D 41 5C 5F 5E 5D C3";
static const size_t kTourOnCut = 0x334;
static const unsigned char kCutOrig[3]  = {0x4C, 0x63, 0xC1};
static const unsigned char kCutFixed[3] = {0x49, 0x89, 0xC8};

static const size_t kCityId        = 0xa8;
static const size_t kCityX         = 0xc0;
static const size_t kCityY         = 0xc4;
static const size_t kCityOwner     = 0xd8;
static const size_t kCityFeatGate  = 0xbb0;
static const size_t kCultFeatTour  = 0x20;
static const size_t kCultScaleBeg  = 0x30;
static const size_t kCultScaleEnd  = 0x38;
static const size_t kScaleImpr     = 0x00;
static const size_t kScalePct      = 0x0c;
static const size_t kScaleSize     = 0x14;
static const size_t kMgrPlayers    = 0x20;
static const size_t kPlayerCulture = 0x6f0;
static const size_t kPlayerTechs   = 0x718;
static const size_t kDefTypeHash   = 0x1c;
static const size_t kTourCivic     = 0x60;
static const size_t kTourTech      = 0x68;
static const size_t kRefIndex      = 0x14;
static const size_t kPlotX         = 0x28;
static const size_t kPlotY         = 0x2a;
static const size_t kPlotFeature   = 0x3c;
static const size_t kPlotImpr      = 0x44;
static const size_t kPlotVtAttrs   = 0x30;
static const size_t kAttrCityId    = 0x0c;
static const size_t kAttrOwner     = 0x1c;
static const size_t kMapWidth      = 0x28;
static const size_t kMapHeight     = 0x2c;
static const size_t kMapWrapX      = 0x40;
static const size_t kMapWrapY      = 0x41;
static const size_t kMapVtEditPlot = 0x38;

typedef int   (__fastcall* FnTourGet)(void* culture);
typedef void  (__fastcall* FnTourRec)(void* culture);
typedef uint64_t (__fastcall* FnAssign)(void* citizens, char flag);
typedef void* (__fastcall* FnNoArg)();
typedef int   (__fastcall* FnPlotCount)(int radius);
typedef void* (__fastcall* FnFind)(void* collection, uint32_t hash);
typedef bool  (__fastcall* FnHas)(void* owner, int index);
typedef int   (__fastcall* FnSourceType)(uint32_t hash);
typedef int   (__fastcall* FnOnPlot)(int source, void* plot, int percent);
typedef int   (__fastcall* FnPlotIndex)(void* plot);
typedef void  (__fastcall* FnAddTourism)(void* playerCulture, int plotIndex, int amount);
typedef void* (__fastcall* FnEditPlot)(void* map, const int* coord);
typedef void* (__fastcall* FnAttrs)(void* plot);
typedef void  (__fastcall* FnUpdateOnly)(void* appeal, void* plot);

static FnTourGet    g_origGetImpr = nullptr, g_origGetFeat = nullptr;
static FnTourRec    g_origRecImpr = nullptr, g_origRecFeat = nullptr;
static FnAssign     g_origAssign = nullptr;
static FnNoArg      g_playerMgr = nullptr, g_imprDefs = nullptr, g_tourDefs = nullptr, g_editMap = nullptr,
                    g_appealGet = nullptr;
static FnPlotCount  g_plotCount = nullptr;
static FnFind       g_find = nullptr;
static FnHas        g_hasCivic = nullptr, g_hasTech = nullptr;
static FnSourceType g_sourceType = nullptr;
static FnOnPlot     g_onPlot = nullptr;
static FnPlotIndex  g_plotIndex = nullptr;
static FnAddTourism g_addTourism = nullptr;
static FnUpdateOnly g_updateOnly = nullptr;

static RingTable g_rings;
static int  g_maxRing = 8;
static bool g_wantTourism = true, g_wantAppeal = true, g_wantOverflow = true;
static unsigned char* g_cutSite = nullptr;
static const wchar_t* g_configPathOverride = nullptr;

template <typename T> static inline T Read(const void* base, size_t off) {
    T v;
    memcpy(&v, static_cast<const char*>(base) + off, sizeof(T));
    return v;
}
template <typename F> static inline F VSlot(void* obj, size_t slot) {
    void** vt = *static_cast<void***>(obj);
    return reinterpret_cast<F>(vt[slot / sizeof(void*)]);
}

static int WorkRadius() {
    const int r = RadiusForPlotCount(g_plotCount(2) + 0x12);
    return r < 0 ? 3 : r;
}

template <typename Fn> static void ForOwnedOuterPlots(void* city, int firstRing, Fn&& fn) {
    if (!city || firstRing > g_maxRing) return;
    void* map = g_editMap();
    if (!map) return;
    MapShape m;
    m.width = Read<int>(map, kMapWidth);
    m.height = Read<int>(map, kMapHeight);
    m.wrapX = Read<uint8_t>(map, kMapWrapX) != 0;
    m.wrapY = Read<uint8_t>(map, kMapWrapY) != 0;
    const int cx = Read<int>(city, kCityX), cy = Read<int>(city, kCityY);
    if (cx < 0 || cy < 0 || cx >= m.width || cy >= m.height) return;
    const int owner = Read<int>(city, kCityOwner), cityId = Read<int>(city, kCityId);
    FnEditPlot editPlot = VSlot<FnEditPlot>(map, kMapVtEditPlot);
    for (int i = g_rings.start[firstRing]; i < g_rings.start[g_maxRing + 1]; ++i) {
        int coord[2];
        if (!OffsetToPlot(m, cx, cy, g_rings.off[i].dq, g_rings.off[i].dr, &coord[0], &coord[1])) continue;
        void* plot = editPlot(map, coord);
        if (!plot) continue;
        void* attrs = VSlot<FnAttrs>(plot, kPlotVtAttrs)(plot);
        if (!attrs) continue;
        if (Read<int8_t>(attrs, kAttrOwner) != owner || Read<int>(attrs, kAttrCityId) != cityId) continue;
        fn(plot);
    }
}

static void* PlayerOf(void* city) {
    void* mgr = g_playerMgr();
    if (!mgr) return nullptr;
    void** players = Read<void**>(mgr, kMgrPlayers);
    return players ? players[Read<int>(city, kCityOwner)] : nullptr;
}

static bool ImprovementTourism(void* culture, void* player, void* plot, int* out) {
    const int16_t impr = Read<int16_t>(plot, kPlotImpr);
    if (impr == -1) return false;
    void* defs = g_imprDefs();
    void** beg = Read<void**>(defs, 0);
    void** end = Read<void**>(defs, 8);
    const size_t idx = static_cast<uint16_t>(impr);
    void* def = idx < static_cast<size_t>(end - beg) ? beg[idx] : nullptr;
    if (!def) return false;
    void* tour = g_find(g_tourDefs(), Read<uint32_t>(def, kDefTypeHash));
    if (!tour) return false;
    void* civic = Read<void*>(tour, kTourCivic);
    if (civic && !g_hasCivic(Read<void*>(player, kPlayerCulture), Read<int>(civic, kRefIndex))) return false;
    void* tech = Read<void*>(tour, kTourTech);
    if (tech && !g_hasTech(Read<void*>(player, kPlayerTechs), Read<int>(tech, kRefIndex))) return false;
    const int source = g_sourceType(Read<uint32_t>(tour, kDefTypeHash));
    int pct = 100;
    const char* e = Read<const char*>(culture, kCultScaleBeg);
    const char* eEnd = Read<const char*>(culture, kCultScaleEnd);
    for (; e && e != eEnd; e += kScaleSize)
        if (Read<int>(e, kScaleImpr) == static_cast<int>(static_cast<int16_t>(impr))) pct += Read<int>(e, kScalePct) - 100;
    *out = g_onPlot(source, plot, pct);
    return true;
}

static int __fastcall Detour_GetImpr(void* culture) {
    int total = g_origGetImpr(culture);
    void* city = culture ? Read<void*>(culture, 0) : nullptr;
    void* player = city ? PlayerOf(city) : nullptr;
    if (!player) return total;
    ForOwnedOuterPlots(city, WorkRadius() + 1, [&](void* plot) {
        int t;
        if (ImprovementTourism(culture, player, plot, &t)) total += t;
    });
    return total;
}

static void __fastcall Detour_RecImpr(void* culture) {
    g_origRecImpr(culture);
    void* city = culture ? Read<void*>(culture, 0) : nullptr;
    void* player = city ? PlayerOf(city) : nullptr;
    if (!player) return;
    void* pc = Read<void*>(player, kPlayerCulture);
    ForOwnedOuterPlots(city, WorkRadius() + 1, [&](void* plot) {
        int t;
        if (ImprovementTourism(culture, player, plot, &t)) g_addTourism(pc, g_plotIndex(plot), t);
    });
}

static int __fastcall Detour_GetFeat(void* culture) {
    int total = g_origGetFeat(culture);
    void* city = culture ? Read<void*>(culture, 0) : nullptr;
    if (!city) return total;
    const int per = Read<int>(culture, kCultFeatTour);
    if (per <= 0) return total;
    ForOwnedOuterPlots(city, WorkRadius() + 1, [&](void* plot) {
        if (Read<int16_t>(plot, kPlotFeature) != -1) total += per;
    });
    return total;
}

static void __fastcall Detour_RecFeat(void* culture) {
    g_origRecFeat(culture);
    void* city = culture ? Read<void*>(culture, 0) : nullptr;
    if (!city || Read<int>(city, kCityFeatGate) <= 0) return;
    void* player = PlayerOf(city);
    if (!player) return;
    void* pc = Read<void*>(player, kPlayerCulture);
    int per = Read<int>(culture, kCultFeatTour);
    if (per < 0) per = 0;
    ForOwnedOuterPlots(city, WorkRadius() + 1, [&](void* plot) {
        if (Read<int16_t>(plot, kPlotFeature) != -1) g_addTourism(pc, g_plotIndex(plot), per);
    });
}

static uint64_t __fastcall Detour_Assign(void* citizens, char flag) {
    const uint64_t r = g_origAssign(citizens, flag);
    void* city = citizens ? Read<void*>(citizens, 0) : nullptr;
    if (!city) return r;
    void* appeal = g_appealGet();
    if (!appeal) return r;
    ForOwnedOuterPlots(city, WorkRadius() + 2, [&](void* plot) { g_updateOnly(appeal, plot); });
    return r;
}

static void ConfigPath(wchar_t* out, size_t cap) {
    out[0] = 0;
    if (g_configPathOverride) { wcsncpy_s(out, cap, g_configPathOverride, _TRUNCATE); return; }
    HMODULE self = nullptr;
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                            reinterpret_cast<LPCWSTR>(&ConfigPath), &self))
        return;
    const DWORD n = GetModuleFileNameW(self, out, static_cast<DWORD>(cap));
    if (n == 0 || n >= cap) { out[0] = 0; return; }
    wchar_t* slash = wcsrchr(out, L'\\');
    if (!slash) { out[0] = 0; return; }
    *(slash + 1) = 0;
    wcsncat_s(out, cap, L"PlotFix.ini", _TRUNCATE);
}

static EffectsWanted g_wantEffects = {true, true, true, true, true, true};
static EngineSwitches g_wantEngine = {true, true, true, true, true, true, true, true, true, true};
static bool g_wantPrecision = true, g_wantPercents = true, g_wantPower = true, g_wantShared = true;

static const struct { const wchar_t* key; bool* wanted; } kSwitches[] = {
    {L"Tourism", &g_wantTourism}, {L"Appeal", &g_wantAppeal}, {L"TourismOverflow", &g_wantOverflow},
    {L"OwnerChange", &g_wantEffects.ownerChange}, {L"PlotRefresh", &g_wantEffects.plotRefresh},
    {L"AnnexSingle", &g_wantEffects.annexSingle}, {L"ResourceCount", &g_wantEffects.resourceCount},
    {L"Monopoly", &g_wantEffects.monopoly}, {L"GreatPersonOverflow", &g_wantEffects.greatPersonOverflow},
    {L"PatronageCost", &g_wantEngine.patronageCost}, {L"SpecialistCount", &g_wantEngine.specialistCount},
    {L"CapturedCity", &g_wantEngine.capturedCity}, {L"EffectStacking", &g_wantEngine.effectStacking},
    {L"FarResource", &g_wantEngine.farResource}, {L"GreatWorkEffects", &g_wantEngine.greatWorkEffects},
    {L"AdjacencyRefresh", &g_wantEngine.adjacencyRefresh}, {L"PillagedDistrict", &g_wantEngine.pillagedDistrict},
    {L"TourismScaling", &g_wantEngine.tourismScaling}, {L"PillagedPurchase", &g_wantEngine.pillagedPurchase},
    {L"ProductionPrecision", &g_wantPrecision}, {L"PercentPrecision", &g_wantPercents},
    {L"PowerRefresh", &g_wantPower}, {L"SharedEffects", &g_wantShared}};
static void LoadConfig() {
    wchar_t path[MAX_PATH * 2];
    ConfigPath(path, sizeof(path) / sizeof(path[0]));
    const bool exists = path[0] && GetFileAttributesW(path) != INVALID_FILE_ATTRIBUTES;
    char line[600] = "";
    size_t used = 0;
    for (const auto& s : kSwitches) {
        *s.wanted = !exists || GetPrivateProfileIntW(L"PlotFix", s.key, 1, path) != 0;
        used += snprintf(line + used, sizeof(line) - used, " %ls=%d", s.key, *s.wanted ? 1 : 0);
    }
    if (exists) {
        int m = static_cast<int>(GetPrivateProfileIntW(L"PlotFix", L"MaxRing", 8, path));
        if (m < 4) m = 4;
        if (m > kRingCap) m = kRingCap;
        g_maxRing = m;
    }
    g_api->Log("[%s] config %s:%s MaxRing=%d", kPlugin, exists ? "read" : "not found (defaults)", line, g_maxRing);
}

static bool InImage(const HookImageInfo& img, const void* p) {
    const uintptr_t a = reinterpret_cast<uintptr_t>(p);
    return a >= img.base && a < img.base + img.imageSize;
}
template <size_t N> static const unsigned char* Derive(const void* fn, const Field (&sites)[N], const HookImageInfo& img) {
    if (!fn) return nullptr;
    const unsigned char* t = RelTarget(fn, sites[0].at, sites[0].next);
    for (size_t i = 1; i < N; ++i)
        if (RelTarget(fn, sites[i].at, sites[i].next) != t) return nullptr;
    return InImage(img, t) ? t : nullptr;
}
static void* ResolveWhole(const char* label, uintptr_t rva, const char* text) {
    static Pattern pat;
    if (!ParsePattern(text, &pat)) return nullptr;
    return ResolveVerified(g_api, kPlugin, label, rva, pat);
}
static bool CheckAt(const void* at, const char* text) {
    static Pattern pat;
    return at && ParsePattern(text, &pat) && MatchPattern(at, pat);
}
template <typename F> static F As(const unsigned char* p) { return reinterpret_cast<F>(const_cast<unsigned char*>(p)); }

static bool SetupTourism(const HookImageInfo& img, int* hooked) {
    void* recImpr = ResolveWhole("RecordTourismFromImprovements", kRvaRecImpr, kPatRecImpr);
    void* getImpr = ResolveWhole("GetTourismFromImprovements", kRvaGetImpr, kPatGetImpr);
    void* getFeat = ResolveWhole("GetTourismFromFeatures", kRvaGetFeat, kPatGetFeat);
    void* recFeat = ResolveWhole("RecordTourismFromFeatures", kRvaRecFeat, kPatRecFeat);
    if (!recImpr || !getImpr || !getFeat || !recFeat) return false;
    const unsigned char* mgr = Derive(recImpr, kFPlayerMgr, img);
    const unsigned char* imprDefs = Derive(recImpr, kFImprDefs, img);
    const unsigned char* tourDefs = Derive(recImpr, kFTourDefs, img);
    const unsigned char* count = Derive(recImpr, kFPlotCount, img);
    const unsigned char* find = Derive(recImpr, kFFind, img);
    const unsigned char* civic = Derive(recImpr, kFHasCivic, img);
    const unsigned char* tech = Derive(recImpr, kFHasTech, img);
    const unsigned char* source = Derive(recImpr, kFSourceType, img);
    const unsigned char* onPlot = Derive(recImpr, kFOnPlot, img);
    const unsigned char* index = Derive(recImpr, kFPlotIndex, img);
    const unsigned char* add = Derive(recImpr, kFAddTourism, img);
    if (!mgr || !imprDefs || !tourDefs || !count || !find || !civic || !tech || !source || !onPlot || !index || !add)
        return false;

    if (Derive(getImpr, kGImprDefs, img) != imprDefs || Derive(getImpr, kGTourDefs, img) != tourDefs ||
        Derive(getImpr, kGPlotCount, img) != count || Derive(getImpr, kGFind, img) != find ||
        Derive(getImpr, kGHasCivic, img) != civic || Derive(getImpr, kGHasTech, img) != tech ||
        Derive(getImpr, kGSourceType, img) != source || Derive(getImpr, kGOnPlot, img) != onPlot ||
        Derive(getFeat, kHPlotCount, img) != count || Derive(recFeat, kRPlayerMgr, img) != mgr ||
        Derive(recFeat, kRPlotCount, img) != count || Derive(recFeat, kRPlotIndex, img) != index ||
        Derive(recFeat, kRAddTourism, img) != add)
        return false;
    g_playerMgr = As<FnNoArg>(mgr);
    g_imprDefs = As<FnNoArg>(imprDefs);
    g_tourDefs = As<FnNoArg>(tourDefs);
    g_plotCount = As<FnPlotCount>(count);
    g_find = As<FnFind>(find);
    g_hasCivic = As<FnHas>(civic);
    g_hasTech = As<FnHas>(tech);
    g_sourceType = As<FnSourceType>(source);
    g_onPlot = As<FnOnPlot>(onPlot);
    g_plotIndex = As<FnPlotIndex>(index);
    g_addTourism = As<FnAddTourism>(add);
    struct { void* fn; void* detour; void** orig; } hooks[] = {
        {recImpr, reinterpret_cast<void*>(&Detour_RecImpr), reinterpret_cast<void**>(&g_origRecImpr)},
        {getImpr, reinterpret_cast<void*>(&Detour_GetImpr), reinterpret_cast<void**>(&g_origGetImpr)},
        {getFeat, reinterpret_cast<void*>(&Detour_GetFeat), reinterpret_cast<void**>(&g_origGetFeat)},
        {recFeat, reinterpret_cast<void*>(&Detour_RecFeat), reinterpret_cast<void**>(&g_origRecFeat)},
    };
    for (auto& h : hooks) {
        if (!g_api->InstallHook(h.fn, h.detour, h.orig) || !*h.orig) {
            g_api->Log("[%s] InstallHook failed at %p (tourism fix partly installed)", kPlugin, h.fn);
            return false;
        }
        ++*hooked;
    }
    return true;
}

static bool SetupAppeal(const HookImageInfo& img, int* hooked) {
    void* assign = ResolveWhole("TryAssignAllWorkers", kRvaAssign, kPatAssign);
    if (!assign) return false;
    const unsigned char* count = Derive(assign, kAPlotCount, img);
    const unsigned char* get = Derive(assign, kAAppealGet, img);
    const unsigned char* updAdj = Derive(assign, kAUpdAdj, img);
    if (!count || !get || !updAdj || !CheckAt(get, kPatAppealGet) || !CheckAt(updAdj, kPatUpdAdj)) return false;
    const unsigned char* editMap = Derive(updAdj, kUEditMap, img);
    const unsigned char* updOnly = Derive(updAdj, kUUpdateOnly, img);
    if (!editMap || !updOnly || !CheckAt(updOnly, kPatUpdateOnly)) return false;
    if (g_plotCount && As<FnPlotCount>(count) != g_plotCount) return false;
    g_plotCount = As<FnPlotCount>(count);
    g_appealGet = As<FnNoArg>(get);
    g_editMap = As<FnNoArg>(editMap);
    g_updateOnly = As<FnUpdateOnly>(updOnly);
    if (!g_api->InstallHook(assign, reinterpret_cast<void*>(&Detour_Assign), reinterpret_cast<void**>(&g_origAssign)) ||
        !g_origAssign)
        return false;
    ++*hooked;
    return true;
}

static bool ResolveMapOnly(const HookImageInfo& img) {
    void* assign = ResolveWhole("TryAssignAllWorkers", kRvaAssign, kPatAssign);
    const unsigned char* updAdj = assign ? Derive(assign, kAUpdAdj, img) : nullptr;
    if (!updAdj || !CheckAt(updAdj, kPatUpdAdj)) return false;
    const unsigned char* editMap = Derive(updAdj, kUEditMap, img);
    if (!editMap) return false;
    g_editMap = As<FnNoArg>(editMap);
    return true;
}

static const char* SetupOverflow() {
    if (!g_api->Patch) return "NOT installed (the loader has no Patch)";
    static Pattern pat, done;
    if (!ParsePattern(kPatTourOn, &pat) || pat.len <= kTourOnCut + sizeof(kCutOrig)) return "NOT installed (bad pattern)";
    done = pat;
    memcpy(done.bytes + kTourOnCut, kCutFixed, sizeof(kCutFixed));
    void* raw = g_api->ResolveByRvaEx(kHookImageGameCoreXP2, kRvaTourOn, kSectionImage);
    if (raw && MatchPattern(raw, done)) {
        g_api->Log("[%s] ComputeTourismOn: already carries the same 3-byte change (another plugin?), left as is", kPlugin);
        g_overflowFixed = true;
        return "already fixed by someone else";
    }
    void* fn = ResolveVerified(g_api, kPlugin, "ComputeTourismOn", kRvaTourOn, pat);
    if (!fn) return "NOT installed (code mismatch)";
    unsigned char* site = static_cast<unsigned char*>(fn) + kTourOnCut;
    if (memcmp(site, kCutOrig, sizeof(kCutOrig)) != 0) return "NOT installed (code mismatch)";
    if (!g_api->Patch(site, kCutFixed, sizeof(kCutFixed))) {
        g_api->Log("[%s] ComputeTourismOn: the loader refused the patch at %p (another plugin patched or hooked this "
                   "range?)", kPlugin, site);
        return "NOT installed (patch refused)";
    }
    if (memcmp(site, kCutFixed, sizeof(kCutFixed)) != 0) {
        if (g_api->Unpatch) g_api->Unpatch(site);
        g_api->Log("[%s] ComputeTourismOn: patched bytes at %p read back differently", kPlugin, site);
        return "NOT installed (patch read back differently)";
    }
    g_cutSite = site;
    g_overflowFixed = true;
    return "ON";
}

static bool HookForEffects(void* target, void* detour, void** original) { return g_api->InstallHook(target, detour, original); }
static std::vector<void*> g_patches;
static bool UnpatchForEffects(void* site) {
    for (size_t i = 0; i < g_patches.size(); ++i)
        if (g_patches[i] == site) { g_patches.erase(g_patches.begin() + i); break; }
    return g_api->Unpatch && g_api->Unpatch(site);
}
static bool PatchForEffects(void* site, const void* bytes, size_t size) {
    if (!g_api->Patch(site, bytes, size)) return false;
    if (memcmp(site, bytes, size) == 0) { g_patches.push_back(site); return true; }
    if (g_api->Unpatch) g_api->Unpatch(site);
    return false;
}
static void LogForEffects(const char* text) { g_api->Log("[%s] %s", kPlugin, text); }
static const char* State(bool on, bool wanted) { return on ? "ON" : wanted ? "NOT installed" : "off"; }

extern "C" __declspec(dllexport) int OnLoad(HookContext* ctx) {
    if (!HookContext_IsCompatible(ctx)) return 0;
    g_api = HookAPI_Resolve(ctx);
    if (!HookAPI_RequireAll(g_api, &HookAPI::Log, &HookAPI::InstallHook, &HookAPI::ResolveByRva,
                            &HookAPI::ResolveByRvaEx, &HookAPI::IsImageLoaded, &HookAPI::GetImageInfo))
        return 0;
    if (!g_api->IsImageLoaded(kHookImageGameCoreXP2)) {
        g_api->Log("[%s] %s NOT hooking - GameCore XP2 is not the loaded ruleset", kPlugin, kVersion);
        return 0;
    }
    HookImageInfo img{};
    img.structSize = sizeof(img);
    if (!g_api->GetImageInfo(kHookImageGameCoreXP2, &img) || !img.base || !img.imageSize) return 0;
    BuildRingTable(&g_rings);
    LoadConfig();
    int hooked = 0;

    const bool appeal = g_wantAppeal && SetupAppeal(img, &hooked);
    if (!appeal && g_wantTourism && !g_editMap) ResolveMapOnly(img);
    const bool tourism = g_wantTourism && g_editMap && SetupTourism(img, &hooked);
    const char* overflow = g_wantOverflow ? SetupOverflow() : "off";
    g_api->Log("[%s] %s loaded: tourism fix %s, appeal fix %s, tourism overflow fix %s, %d hooks, work radius now %d, "
               "scanning to ring %d",
               kPlugin, kVersion, tourism ? "ON" : (g_wantTourism ? "NOT installed (code mismatch)" : "off"),
               appeal ? "ON" : (g_wantAppeal ? "NOT installed (code mismatch)" : "off"), overflow, hooked,
               g_plotCount ? WorkRadius() : -1, g_maxRing);
    const EffectsHost host = {reinterpret_cast<unsigned char*>(img.base), img.imageSize, &HookForEffects, &LogForEffects,
                              g_api->Patch ? &PatchForEffects : nullptr, g_api->Unpatch ? &UnpatchForEffects : nullptr};
    const EffectsState effects = InstallPlotEffects(host, g_wantEffects, kVersionNumber,
                                                   {g_overflowFixed, tourism, appeal});
    g_api->Log("[%s] tile owner fix %s, tile refresh fix %s, single improvement effect fix %s, resource count fix %s, "
               "monopoly fix %s, great person overflow fix %s, marker for other mods %s", kPlugin,
               State(effects.ownerChange, g_wantEffects.ownerChange), State(effects.plotRefresh, g_wantEffects.plotRefresh),
               State(effects.annexSingle, g_wantEffects.annexSingle),
               State(effects.resourceCount, g_wantEffects.resourceCount),
               State(effects.monopoly, g_wantEffects.monopoly),
               State(effects.greatPersonOverflow, g_wantEffects.greatPersonOverflow), State(effects.marker, true));
    const EngineSwitches engine = InstallEngineFixes(host, g_wantEngine, g_maxRing);
    g_api->Log("[%s] patronage cost fix %s, specialist count fix %s, captured city fix %s, effect stacking fix %s, far resource "
               "fix %s, great work effect fix %s, adjacency refresh fix %s, pillaged district fix %s, tourism scaling fix %s, "
               "pillaged purchase fix %s", kPlugin,
               State(engine.patronageCost, g_wantEngine.patronageCost), State(engine.specialistCount, g_wantEngine.specialistCount),
               State(engine.capturedCity, g_wantEngine.capturedCity), State(engine.effectStacking, g_wantEngine.effectStacking),
               State(engine.farResource, g_wantEngine.farResource), State(engine.greatWorkEffects, g_wantEngine.greatWorkEffects),
               State(engine.adjacencyRefresh, g_wantEngine.adjacencyRefresh), State(engine.pillagedDistrict, g_wantEngine.pillagedDistrict),
               State(engine.tourismScaling, g_wantEngine.tourismScaling), State(engine.pillagedPurchase, g_wantEngine.pillagedPurchase));
    const bool precision = InstallPrecisionFixes(host, g_wantPrecision);
    g_api->Log("[%s] production precision fix %s", kPlugin, State(precision, g_wantPrecision));
    const bool percents = InstallPercentFixes(host, g_wantPercents);
    const bool power = InstallPowerFix(host, g_wantPower);
    const bool shared = g_wantShared && InstallEffectFlags(host);
    g_api->Log("[%s] power refresh fix %s, shared effects fix %s", kPlugin, State(power, g_wantPower), State(shared, g_wantShared));
    const bool repair = InstallRepair(host);
    g_api->Log("[%s] percent precision fix %s, repair of percentages in saves %s", kPlugin, State(percents, g_wantPercents), State(repair, precision || percents));

    return (hooked > 0 || g_cutSite || EngineHooked() || !g_patches.empty()) ? 1 : 0;
}

extern "C" __declspec(dllexport) void OnUnload() {
    if (g_cutSite && g_api && g_api->Unpatch) g_api->Unpatch(g_cutSite);
    g_cutSite = nullptr;
    if (g_api && g_api->Unpatch) for (void* site : g_patches) g_api->Unpatch(site);
    g_patches.clear();
}

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) DisableThreadLibraryCalls(module);
    return TRUE;
}

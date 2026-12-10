// Better Gore - corpses keep reacting to gore like a ped that just died (GTA VI, ScriptHook VI plugin).
// GPL-3.0-or-later, see LICENSE. Copyright (C) 2026 the Better Gore contributors. Built on ScriptHook VI (modpapi, GPL-3.0-or-later).
//
// WHAT THE GAME DOES (read in game_scarlett_master.exe build 1794606036, details + addresses: recherche-sperre.md)
//   Every hit runs through the gore decision 0x1426D7BA0 and, if a part comes off, through 0x1433A8E00. Before it
//   applies anything it asks the gate 0x1433AB0B0:
//       if (gore switched off globally)                                   return no;
//       if (ped kind normal && ped state == 6 (dead) && msSince(ped) > 10000) return no;   <- the corpse lock
//       return !PedAttr(ped, 0xB2F35C25);
//   So a corpse can lose parts for 10 s, then never again. Kevin's tests (10.12.2026, log): legs off at 0.3 s and 4.3 s
//   after death, hands at 24.8 s and 28.3 s stayed on; a hand at 4.8 s came off, nothing after.
//
// WHAT THIS MOD DOES
//   It changes only the number in that one comparison - `cmp eax, 10000` - to the corpse window from the ini
//   (default: no limit). One write of 4 bytes at start, nothing per frame: the game's own gore code does the rest,
//   for every corpse, every weapon, explosions included. On unload the original 10000 is written back.
//   Safety: the code is found by a byte signature that must match exactly once in the game's code, and the old value
//   must read 10000; otherwise the mod changes nothing and says so in the log. Any mix of old/new bytes is a valid
//   `cmp eax, imm32` (same length), so a thread running the instruction during the write cannot crash.
//
// Building blocks (with source):
//   module walk (Toolhelp32) + PE header timestamp = build key    - shvi title_finder.cpp (headers check), shvi log
//       "build key (PE timestamp) 1794606036"; Toolhelp32: Microsoft docs (CreateToolhelp32Snapshot / Module32First)
//   masked byte signature, must be unique                         - ThirteenAG/Hooking.Patterns (GTA IV/V mods),
//       shvi gta6_profile.cpp (signature set); signature checked unique offline (1 hit in .text, 10.12.2026)
//   VirtualProtect -> write -> restore + FlushInstructionCache    - shvi gta6_profile.cpp:759-762, larp-loader detour.rs
//   shvi_plugin_unload export                                     - shvi plugin_loader.cpp:116
//   Measurement (ini log=1) only:
//     world_get_all(SHVI_ENTITY_PED, ...), IS_ENTITY_DEAD          - notwehr.cpp (in game)
//     IS_PED_SHOOTING every frame                                  - notwehr / polizei-hilft v0.2.2 (in game)
//     IS_PLAYER_FREE_AIMING_AT_ENTITY(GET_PLAYER_INDEX(), corpse)  - better-gore v0.2: 5 of 5 corpse shots recognised
//     GET_CURRENT_PED_WEAPON / GET_WEAPONTYPE_GROUP                - polizei_hilft.cpp, better-gore v0.1 (in game)
//
// Dropped after the lab builds v0.1-v0.3 (log-proven): EXPLODE_PED_HEAD only deals damage, no gore; the damage record
// of a corpse never changes; GET_PED_BONE_COORDS(31086) is not the head in VI.
//
// Off switch: delete better_gore.asi, or put "enabled=0" into <game>\shvi\better-gore.ini.
#include <shvi/natives_full.hpp>
#include <shvi/platform.h>
#include <shvi/shvi.hpp>

#include <windows.h>
#include <tlhelp32.h>

#include <chrono>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cwchar>
#include <fstream>
#include <string>
#include <vector>

#ifndef MOD_VERSION
#define MOD_VERSION "?"
#endif

namespace {

namespace N = shvi::nativedb::all;
using Ref = shvi_entity_ref;

// ---------------------------------------------------------------- settings (<game>\shvi\better-gore.ini)
struct Settings {
    bool enabled = true;
    int windowS = -1;  // leichen_fenster_s: -1 = no limit, 10 = game original
    bool log = true;   // log: corpse shots / deaths / balance (measurement), 0 = mod does nothing per frame
};
Settings g_set;

void Log(const char* fmt, ...) {
    const shvi_api* a = shvi::api();
    if (!a || !a->log) return;
    char body[900];
    va_list ap;
    va_start(ap, fmt);
    std::vsnprintf(body, sizeof(body), fmt, ap);
    va_end(ap);
    char line[920];
    std::snprintf(line, sizeof(line), "better-gore: %s", body);
    a->log(line);
}

void ReadIni(const std::string& path) {
    std::ifstream f(path);
    if (!f) {
        std::ofstream o(path);
        o << "# Better Gore - wird beim Spielstart gelesen\n"
             "enabled=1\n"
             "# Wie lange eine Leiche nach dem Tod noch Koerperteile verlieren kann, in Sekunden.\n"
             "# -1 = immer (Standard), 10 = wie im Originalspiel\n"
             "leichen_fenster_s=-1\n"
             "# log=1: Schuesse auf Leichen, Tode und eine Bilanz ins shvi.log schreiben (Messung). 0 = aus, kostet dann nichts.\n"
             "log=1\n";
        return;
    }
    std::string line;
    while (std::getline(f, line)) {
        if (line.rfind("enabled=", 0) == 0) g_set.enabled = line.substr(8, 1) != "0";
        else if (line.rfind("leichen_fenster_s=", 0) == 0) g_set.windowS = std::atoi(line.c_str() + 18);
        else if (line.rfind("log=", 0) == 0) g_set.log = line.substr(4, 1) != "0";
    }
    if (g_set.windowS < -1) g_set.windowS = -1;
    if (g_set.windowS > 2000000) g_set.windowS = -1;  // > ~23 days: same as no limit
}

// ---------------------------------------------------------------- the corpse window patch
// `mov ecx,edi; call msSince; cmp eax,10000; jg <no>; mov rcx,rsi; call` inside 0x1433AB0B0 (build 1794606036).
constexpr int kSigLen = 18;
constexpr std::uint8_t kSig[kSigLen] = {0x89, 0xF9, 0xE8, 0, 0, 0, 0, 0x3D, 0x10, 0x27, 0x00, 0x00, 0x7F, 0, 0x48, 0x89, 0xF1, 0xE8};
constexpr bool kMask[kSigLen] = {1, 1, 1, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1, 1};
constexpr int kImmOffset = 8;                 // the 4 bytes after 0x3D
constexpr std::int32_t kGameWindowMs = 10000;  // what the game ships with

struct Patch {
    std::uint8_t* imm = nullptr;  // address of the imm32 while patched
    std::int32_t original = 0;
};
Patch g_patch;

struct Module {
    std::uint8_t* base = nullptr;
    wchar_t name[MAX_MODULE_NAME32 + 1] = {};
};

// The game image is a module of this process (under larp: "larp-image-<hash>.dll"); its PE timestamp is the build key.
bool FindGameModule(std::uint32_t buildKey, Module* out) {
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE, GetCurrentProcessId());
    if (snap == INVALID_HANDLE_VALUE) return false;
    MODULEENTRY32W me{};
    me.dwSize = sizeof(me);
    bool found = false;
    for (BOOL ok = Module32FirstW(snap, &me); ok && !found; ok = Module32NextW(snap, &me)) {
        auto* base = me.modBaseAddr;
        const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
        if (dos->e_magic != IMAGE_DOS_SIGNATURE) continue;
        const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(base + dos->e_lfanew);
        if (nt->Signature != IMAGE_NT_SIGNATURE || nt->FileHeader.TimeDateStamp != buildKey) continue;
        out->base = base;
        std::swprintf(out->name, MAX_MODULE_NAME32 + 1, L"%ls", me.szModule);
        found = true;
    }
    CloseHandle(snap);
    return found;
}

// All places in the module's executable sections where kSig matches; stops counting at 2 (we need exactly 1).
int ScanCode(std::uint8_t* base, std::uint8_t** hit) {
    const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(base + dos->e_lfanew);
    const IMAGE_SECTION_HEADER* sec = IMAGE_FIRST_SECTION(nt);
    int hits = 0;
    for (unsigned s = 0; s < nt->FileHeader.NumberOfSections && hits < 2; ++s) {
        if (!(sec[s].Characteristics & IMAGE_SCN_MEM_EXECUTE)) continue;
        std::uint8_t* p = base + sec[s].VirtualAddress;
        const std::size_t size = sec[s].Misc.VirtualSize;
        for (std::size_t i = 0; i + kSigLen <= size && hits < 2; ++i) {
            if (p[i] != kSig[0]) continue;
            int k = 1;
            while (k < kSigLen && (!kMask[k] || p[i + k] == kSig[k])) ++k;
            if (k == kSigLen) {
                *hit = p + i;
                ++hits;
            }
        }
    }
    return hits;
}

bool WriteImm(std::uint8_t* at, std::int32_t value) {
    DWORD old = 0;
    if (!VirtualProtect(at, 4, PAGE_EXECUTE_READWRITE, &old)) return false;
    std::memcpy(at, &value, 4);
    DWORD dummy = 0;
    VirtualProtect(at, 4, old, &dummy);
    FlushInstructionCache(GetCurrentProcess(), at, 4);
    return true;
}

std::int32_t ReadImm(const std::uint8_t* at) {
    std::int32_t v = 0;
    std::memcpy(&v, at, 4);
    return v;
}

void ApplyCorpseWindow() {
    const std::int32_t want = g_set.windowS < 0 ? 0x7FFFFFFF : g_set.windowS * 1000;  // cmp is signed (jg): INT_MAX = never
    if (want == kGameWindowMs) {
        Log("leichen-fenster: 10 s wie im Original (ini) - nichts geaendert");
        return;
    }
    const std::uint32_t build = shvi::api()->game_build ? shvi::api()->game_build() : 0;
    Module mod;
    if (!FindGameModule(build, &mod)) {
        Log("leichen-fenster: FEHLER spiel-modul mit build %u nicht gefunden - nichts geaendert", build);
        return;
    }
    std::uint8_t* hit = nullptr;
    const int hits = ScanCode(mod.base, &hit);
    if (hits != 1) {
        Log("leichen-fenster: FEHLER signatur %d mal gefunden (erwartet 1) in %ls - nichts geaendert", hits, mod.name);
        return;
    }
    std::uint8_t* imm = hit + kImmOffset;
    const std::int32_t before = ReadImm(imm);
    if (before != kGameWindowMs) {
        Log("leichen-fenster: FEHLER wert %d statt %d an %ls+0x%llX - nichts geaendert", before, kGameWindowMs, mod.name,
            static_cast<unsigned long long>(hit - mod.base));
        return;
    }
    if (!WriteImm(imm, want)) {
        Log("leichen-fenster: FEHLER schreiben nicht erlaubt (VirtualProtect %lu) - nichts geaendert", GetLastError());
        return;
    }
    g_patch.imm = imm;
    g_patch.original = before;
    Log("leichen-fenster: %ls+0x%llX (build %u) %d ms -> %d ms, gelesen %d %s", mod.name,
        static_cast<unsigned long long>(hit - mod.base), build, before, want, ReadImm(imm),
        g_set.windowS < 0 ? "(keine grenze)" : "");
}

void RestoreCorpseWindow() {
    if (!g_patch.imm) return;
    WriteImm(g_patch.imm, g_patch.original);
    g_patch.imm = nullptr;
}

// ---------------------------------------------------------------- measurement (ini log=1)
std::uint32_t NowMs() {
    using namespace std::chrono;
    return static_cast<std::uint32_t>(duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count());
}
bool Valid(const Ref& r) { return r.lo != 0 || r.hi != 0; }
bool Same(const Ref& a, const Ref& b) { return a.lo == b.lo && a.hi == b.hi; }
const char* Id(const Ref& r) {  // hi:lo, lo alone is not unique
    static char buf[2][40];
    static int n = 0;
    char* b = buf[n++ % 2];
    std::snprintf(b, 40, "%llX:%llX", static_cast<unsigned long long>(r.hi), static_cast<unsigned long long>(r.lo));
    return b;
}
float Dist2(const Ref& a, const Ref& b) {
    const auto p = N::GET_ENTITY_COORDS(a, false), q = N::GET_ENTITY_COORDS(b, false);
    const float dx = p.x - q.x, dy = p.y - q.y, dz = p.z - q.z;
    return dx * dx + dy * dy + dz * dz;
}
std::uint32_t CurrentWeapon(const Ref& p) {
    alignas(16) std::uint64_t out[2] = {};
    N::GET_CURRENT_PED_WEAPON(p, reinterpret_cast<std::uint64_t>(out), 0, false);
    return static_cast<std::uint32_t>(out[0]);
}

constexpr std::uint32_t kTickMs = 250;  // deaths: a quarter second is precise enough for "seconds since death"
constexpr float kRadius = 80.0f;
struct Corpse {
    Ref ped{};
    std::uint32_t deadMs = 0, seenMs = 0;
    int shots = 0;
};
std::vector<Corpse> g_corpses;
std::vector<Ref> g_alive, g_buf(512);
int g_deaths = 0, g_shots = 0, g_corpseShots = 0, g_lateShots = 0;
std::uint32_t g_lastShotMs = 0, g_statMs = 0;

void TrackDeaths(const Ref& me, std::uint32_t now) {
    int n = shvi::world_get_all(SHVI_ENTITY_PED, g_buf.data(), static_cast<int>(g_buf.size()));
    if (n < 0) n = 0;
    std::vector<Ref> alive;
    for (int i = 0; i < n; ++i) {
        const Ref p = g_buf[static_cast<std::size_t>(i)];
        if (!Valid(p) || Same(p, me) || Dist2(p, me) > kRadius * kRadius) continue;
        if (!N::IS_ENTITY_DEAD(p)) {
            alive.push_back(p);
            continue;
        }
        bool known = false;
        for (Corpse& c : g_corpses)
            if (Same(c.ped, p)) c.seenMs = now, known = true;
        if (known) continue;
        bool wasAlive = false;  // only peds we saw alive get a death time; older corpses are not measured
        for (const Ref& a : g_alive)
            if (Same(a, p)) wasAlive = true;
        if (!wasAlive) continue;
        g_corpses.push_back({p, now, now, 0});
        ++g_deaths;
        Log("tod ped=%s", Id(p));
    }
    g_alive.swap(alive);
    for (std::size_t i = 0; i < g_corpses.size();)
        if (now - g_corpses[i].seenMs > 5000) g_corpses.erase(g_corpses.begin() + static_cast<std::ptrdiff_t>(i));
        else ++i;
    if (now - g_statMs >= 60000) {
        g_statMs = now;
        Log("bilanz: tode=%d schuesse=%d auf_leichen=%d davon_nach_10s=%d", g_deaths, g_shots, g_corpseShots, g_lateShots);
    }
}

void OnShot(const Ref& me, std::uint32_t now) {
    if (now - g_lastShotMs < 60) {  // IS_PED_SHOOTING can hold for 2 frames
        g_lastShotMs = now;
        return;
    }
    g_lastShotMs = now;
    ++g_shots;
    const std::int32_t player = N::GET_PLAYER_INDEX();
    for (Corpse& c : g_corpses) {
        if (!N::IS_PLAYER_FREE_AIMING_AT_ENTITY(player, c.ped)) continue;
        const float since = (now - c.deadMs) / 1000.0f;
        ++c.shots;
        ++g_corpseShots;
        if (since > 10.0f) ++g_lateShots;
        const std::uint32_t w = CurrentWeapon(me);
        Log("schuss auf leiche ped=%s tot_seit=%.1fs schuss_nr=%d waffe=%08X gruppe=%08X %s", Id(c.ped), since, c.shots, w,
            N::GET_WEAPONTYPE_GROUP(w), since > 10.0f ? "(ohne mod gesperrt)" : "");
        return;
    }
}

const char* const kNeeds[] = {"PLAYER_PED_ID", "GET_ENTITY_COORDS", "IS_ENTITY_DEAD", "IS_PED_SHOOTING", "GET_PLAYER_INDEX",
                              "IS_PLAYER_FREE_AIMING_AT_ENTITY", "GET_CURRENT_PED_WEAPON", "GET_WEAPONTYPE_GROUP"};

void MeasureLoop() {
    for (bool reported = false;;) {
        const char* missing = nullptr;
        for (const char* nm : kNeeds)
            if (!shvi::native_exists(nm)) missing = nm;
        if (!missing) break;
        if (!reported) Log("messung wartet auf native %s", missing), reported = true;
        shvi::wait(2000);
    }
    Log("messung an (radius %.0f m)", kRadius);
    std::uint32_t lastTick = 0;
    for (;;) {
        const Ref me = N::PLAYER_PED_ID();
        const std::uint32_t now = NowMs();
        if (Valid(me)) {
            if (now - lastTick >= kTickMs) lastTick = now, TrackDeaths(me, now);
            if (N::IS_PED_SHOOTING(me)) OnShot(me, now);  // only true in the frame of the shot
        }
        shvi::wait(0);
    }
}

void ScriptMain(void*) {
    char dir[1024] = {};
    shvi_mod_data_dir(dir, sizeof(dir));
    ReadIni(std::string(dir) + "better-gore.ini");
    if (!g_set.enabled) {
        Log("aus (better-gore.ini enabled=0)");
        for (;;) shvi::wait(1000);
    }
    Log("gestartet (leichen_fenster_s=%d, log=%d)", g_set.windowS, g_set.log ? 1 : 0);
    ApplyCorpseWindow();
    if (!g_set.log) {
        for (;;) shvi::wait(1000);
    }
    MeasureLoop();
}

}  // namespace

extern "C" SHVI_PLUGIN_EXPORT int shvi_plugin_load(const shvi_api* a) {
    if (!a || a->abi_major != SHVI_ABI_MAJOR || !a->log || !a->script_register || !a->script_wait) return SHVI_E_ABI_MISMATCH;
    shvi::api() = a;
    Log("geladen v%s (ABI %u.%u)", MOD_VERSION, a->abi_major, a->abi_minor);  // REGELN 3.9: first line
    return a->script_register(SHVI_THIS_MODULE, ScriptMain, nullptr);
}

extern "C" SHVI_PLUGIN_EXPORT void shvi_plugin_unload(void) {
    RestoreCorpseWindow();  // the game gets its original 10 s back
}

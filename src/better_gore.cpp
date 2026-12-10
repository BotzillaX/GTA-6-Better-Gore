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
//   Gore strength (v0.5): a limb piece comes off when its counter reaches 100; each hit adds a gain from the weapon's
//   gore table. Explosions only added ~1/3 per blast (Kevin: 3rd grenade took the leg). The mod multiplies the gains of
//   tables used only by explosive weapons (ini gore_explosion, default 4) and only by guns (gore_kugeln, default 1).
//   Data only, no code change; checked every 30 s, restored on unload. See "gore strength per weapon class" below.
//   Open top (v0.5.1): 0x1417AB9F0 returns the gain of the first stage whose limit is ABOVE the damage and 0 if none is
//   (read 10.12.2026). The explosion table ends at 70 - a grenade at the body (more damage) gave no gore at all. The mod
//   sets the top limit of explosion tables to 1e9 (ini obergrenze_offen_explosion; guns: obergrenze_offen_kugeln, off).
//   Same switch, v0.5.2: gains in explosion tables never fall with more damage (each stage gets at least the gain of the
//   weaker stages). The game's explosion table 4EE33BD6 is [<5: 100] [<15: 20] - a blast at the body gave 20 or nothing.
//   Explosion = damage type 7 (all variants of 4EE33BD6, grenade C24E18BF included; v0.5.0 had missed it as "mixed").
//   Blasts hit limbs (v0.7): a blast whose ray misses the body gets the part "skel_root" from the game, which never comes
//   off - lab v0.6.0 proved it (only counter 4 rose). The mod swaps that bone hash for an arm/leg bone, changing every
//   100 ms (ini explosion_glieder). See "explosions hit a limb" below.
//   v0.8 (Kevin: grenade 1 m away often did nothing; vehicles never): explosion tables get their stage limits x3
//   (explosion_reichweite) and chances x2 (explosion_chance), gain x8. Vehicle hits (damage type 17) have no gore
//   profile at all; from 40 km/h on (fahrzeug_ab_kmh) the mod lends them one. See "Vehicles (v0.8)" below.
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
//   Limb counter lab v0.6 (ini messung_glieder=1, read only):
//     component C + counters C+0x118                               - game routine 0x144EDA820 / 0x1426D86F9, read
//         10.12.2026 (recherche-sperre.md "4. Lesung"); rebuilt with ReadProcessMemory instead of calling the game
//     ped address shvi entity_ptr                                  - shvi.h:145 (ABI 1.2)
//     IS_EXPLOSION_IN_SPHERE(-1 = any type), IS_PED_RAGDOLL        - SDK natives_full.hpp:6989 / 15875; -1 = any type
//         is the GTA V convention [Vermutung for VI, the lab log shows whether it fires]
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
#include <cmath>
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
    float boomFactor = 8.0f;    // gore_explosion: gore counter gain of throwables / heavy weapons (1 = game original)
    float boomRange = 3.0f;     // explosion_reichweite: stage limits of explosion tables x this (1 = game original)
    float boomChance = 2.0f;    // explosion_chance: stage chances of explosion tables x this, at most 1.0
    bool carGore = true;        // fahrzeug_gore: the player's vehicle hits with gore from carKmh on
    float carKmh = 40.0f;       // fahrzeug_ab_kmh
    float bulletFactor = 1.0f;  // gore_kugeln: gore counter gain of all other guns (1 = game original)
    bool dumpTables = true;     // tabellen_log: write every gore table into the log once
    bool openTopBoom = true;    // obergrenze_offen_explosion: top stage of explosion tables has no damage limit
    bool openTopGun = false;    // obergrenze_offen_kugeln: same for gun tables
    bool blastLimbs = true;     // explosion_glieder: blasts that miss the body hit an arm/leg instead of the body root
    bool limbLab = false;       // messung_glieder: log the limb counters of peds nearby (lab v0.6, needs log=1)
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
             "log=1\n"
             "# Gore-Staerke je Waffenart: Faktor auf den Gore-Zaehler, den ein Treffer aufbaut (1 = Original).\n"
             "# Ein Glied geht ab, wenn sein Zaehler 100 erreicht. 4 = viermal so schnell.\n"
             "gore_explosion=8\n"
             "# Explosionen: Reichweite der Gore-Stufen mal X und Chance je Stufe mal X (hoechstens 100 %). 1 = Original.\n"
             "explosion_reichweite=3\n"
             "explosion_chance=2\n"
             "# Fahrzeuge: Wer mit dem eigenen Fahrzeug ab fahrzeug_ab_kmh jemanden trifft, kann Glieder abreissen. 0 = aus.\n"
             "fahrzeug_gore=1\n"
             "fahrzeug_ab_kmh=40\n"
             "gore_kugeln=1\n"
             "# Obergrenze: Jede Gore-Stufe gilt nur bis zu einem Schaden. Ist ein Treffer staerker als die hoechste Stufe,\n"
             "# gibt das Spiel GAR KEIN Gore (Granate direkt am Koerper!). 1 = hoechste Stufe gilt auch fuer staerkere Treffer.\n"
             "obergrenze_offen_explosion=1\n"
             "obergrenze_offen_kugeln=0\n"
             "# tabellen_log=1: alle Gore-Tabellen aller Waffen einmal beim Start ins shvi.log schreiben\n"
             "tabellen_log=1\n"
             "# explosion_glieder=1: Explosionen treffen Arme/Beine statt nur die Koerpermitte (die kann nicht abgehen).\n"
             "# 0 = wie im Originalspiel\n"
             "explosion_glieder=1\n"
             "# messung_glieder=1: Glied-Zaehler der NPCs im Umkreis ins shvi.log (Labor, braucht log=1)\n"
             "messung_glieder=0\n";
        return;
    }
    std::string line;
    while (std::getline(f, line)) {
        if (line.rfind("enabled=", 0) == 0) g_set.enabled = line.substr(8, 1) != "0";
        else if (line.rfind("leichen_fenster_s=", 0) == 0) g_set.windowS = std::atoi(line.c_str() + 18);
        else if (line.rfind("log=", 0) == 0) g_set.log = line.substr(4, 1) != "0";
        else if (line.rfind("gore_explosion=", 0) == 0) g_set.boomFactor = static_cast<float>(std::atof(line.c_str() + 15));
        else if (line.rfind("gore_kugeln=", 0) == 0) g_set.bulletFactor = static_cast<float>(std::atof(line.c_str() + 12));
        else if (line.rfind("tabellen_log=", 0) == 0) g_set.dumpTables = line.substr(13, 1) != "0";
        else if (line.rfind("obergrenze_offen_explosion=", 0) == 0) g_set.openTopBoom = line.substr(27, 1) != "0";
        else if (line.rfind("obergrenze_offen_kugeln=", 0) == 0) g_set.openTopGun = line.substr(24, 1) != "0";
        else if (line.rfind("explosion_reichweite=", 0) == 0) g_set.boomRange = static_cast<float>(std::atof(line.c_str() + 21));
        else if (line.rfind("explosion_chance=", 0) == 0) g_set.boomChance = static_cast<float>(std::atof(line.c_str() + 17));
        else if (line.rfind("fahrzeug_gore=", 0) == 0) g_set.carGore = line.substr(14, 1) != "0";
        else if (line.rfind("fahrzeug_ab_kmh=", 0) == 0) g_set.carKmh = static_cast<float>(std::atof(line.c_str() + 16));
        else if (line.rfind("explosion_glieder=", 0) == 0) g_set.blastLimbs = line.substr(18, 1) != "0";
        else if (line.rfind("messung_glieder=", 0) == 0) g_set.limbLab = line.substr(16, 1) != "0";
    }
    auto clampFactor = [](float f) { return (f > 0.0f && f <= 50.0f) ? f : 1.0f; };
    g_set.boomFactor = clampFactor(g_set.boomFactor);
    g_set.bulletFactor = clampFactor(g_set.bulletFactor);
    g_set.boomRange = (g_set.boomRange >= 0.5f && g_set.boomRange <= 10.0f) ? g_set.boomRange : 1.0f;
    g_set.boomChance = (g_set.boomChance > 0.0f && g_set.boomChance <= 10.0f) ? g_set.boomChance : 1.0f;
    if (g_set.carKmh < 0.0f || g_set.carKmh > 400.0f) g_set.carKmh = 40.0f;
    if (g_set.windowS < -1) g_set.windowS = -1;
    if (g_set.windowS > 2000000) g_set.windowS = -1;  // > ~23 days: same as no limit
}

// ---------------------------------------------------------------- the corpse window patch
// `mov ecx,edi; call msSince; cmp eax,10000; jg <no>; mov rcx,rsi; call` inside 0x1433AB0B0 (build 1794606036).
constexpr const char* kSigCorpse = "89 F9 E8 ?? ?? ?? ?? 3D 10 27 00 00 7F ?? 48 89 F1 E8";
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

Module g_mod;  // found once in ScriptMain

// "48 8B ?? 01" -> bytes, -1 = any byte
std::vector<int> ParseSig(const char* s) {
    std::vector<int> out;
    while (*s) {
        if (*s == ' ') { ++s; continue; }
        if (s[0] == '?') { out.push_back(-1); s += (s[1] == '?') ? 2 : 1; continue; }
        out.push_back(static_cast<int>(std::strtol(std::string(s, 2).c_str(), nullptr, 16)));
        s += 2;
    }
    return out;
}

// All places in the game's executable sections where the signature matches; stops counting at 2 (we need exactly 1).
int FindSig(const char* text, std::uint8_t** hit) {
    const std::vector<int> sig = ParseSig(text);
    std::uint8_t* base = g_mod.base;
    const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(base + dos->e_lfanew);
    const IMAGE_SECTION_HEADER* sec = IMAGE_FIRST_SECTION(nt);
    int hits = 0;
    for (unsigned s = 0; s < nt->FileHeader.NumberOfSections && hits < 2; ++s) {
        if (!(sec[s].Characteristics & IMAGE_SCN_MEM_EXECUTE)) continue;
        std::uint8_t* p = base + sec[s].VirtualAddress;
        const std::size_t size = sec[s].Misc.VirtualSize;
        for (std::size_t i = 0; i + sig.size() <= size && hits < 2; ++i) {
            if (p[i] != sig[0]) continue;
            std::size_t k = 1;
            while (k < sig.size() && (sig[k] < 0 || p[i + k] == sig[k])) ++k;
            if (k == sig.size()) {
                *hit = p + i;
                ++hits;
            }
        }
    }
    return hits;
}

// RIP-relative operand: target = address of the next instruction + disp32
std::uint8_t* RipTarget(std::uint8_t* dispAt, int bytesToInsnEnd) {
    std::int32_t d = 0;
    std::memcpy(&d, dispAt, 4);
    return dispAt + bytesToInsnEnd + d;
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
    const Module& mod = g_mod;
    const std::uint32_t build = shvi::api()->game_build ? shvi::api()->game_build() : 0;
    std::uint8_t* hit = nullptr;
    const int hits = FindSig(kSigCorpse, &hit);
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

// ---------------------------------------------------------------- explosions hit a limb (v0.7, ini explosion_glieder)
// Read 10.12.2026 (recherche-sperre.md "5. Lesung"): in 0x144BBD8D0 (explosion path 0x140253310 -> 0x1418B0290 ->
// tail jump) the game takes the part the blast ray hit (info+0x1C8). If the ray missed the ped's body (the usual case),
// it asks 0x14016A100(out, ped, joaat("skel_root")) for a part and uses that: the body root, which cannot come off.
// Lab v0.6.0 (21:47-21:50): every blast raised only limb counter 4, never arms/legs 0-3, nothing came off.
// The mod changes only the bone hash in that call (`mov r8d, 0x6686685C`) to an arm or leg bone. It rotates the bone
// every 100 ms, so each blast picks another limb. Bone names = joaat("skel_l_calf") etc., all found as constants in
// the game code (e.g. 0x1417A4E1C). The imm32 is 4-byte aligned -> one aligned 32-bit store, readers see old or new.
// [eigene Lösung] - no mod for VI does this yet; built from the corpse-window patch (same write) + the game's own call.
constexpr const char* kSigBlastBone =
    "48 B9 00 00 00 00 FF FF 00 00 C4 E2 F8 F5 C5 48 39 C8 75 ?? 48 8D AC 24 ?? ?? ?? ?? 4C 89 FA 41 B8 5C 68 86 66";
constexpr int kBlastBoneOffset = 33;
constexpr std::uint32_t kSkelRoot = 0x6686685Cu;
// legs twice as often as arms (a grenade lies on the ground) - design choice, not from the game
constexpr std::uint32_t kLimbBones[] = {0xAF6F89C0u /*skel_l_calf*/, 0xD1BD2D01u /*skel_r_calf*/, 0x3314F242u /*skel_l_thigh*/,
                                        0x364E7F26u /*skel_r_thigh*/, 0xAF6F89C0u, 0xD1BD2D01u, 0x3314F242u, 0x364E7F26u,
                                        0x052EA8FAu /*skel_l_forearm*/, 0xB409B89Du /*skel_r_forearm*/,
                                        0x3363E579u /*skel_l_upperarm*/, 0x0295D8F8u /*skel_r_upperarm*/};
std::uint32_t NowMs();
volatile LONG* g_blastBone = nullptr;
DWORD g_blastBoneProt = 0;
std::uint32_t g_blastBoneMs = 0, g_rng = 0x9E3779B9u;

void ApplyBlastLimbs() {
    std::uint8_t* hit = nullptr;
    const int hits = FindSig(kSigBlastBone, &hit);
    if (hits != 1) return Log("explosion-glieder: FEHLER signatur %d mal gefunden (erwartet 1) - nichts geaendert", hits);
    std::uint8_t* imm = hit + kBlastBoneOffset;
    if (static_cast<std::uint32_t>(ReadImm(imm)) != kSkelRoot || (reinterpret_cast<std::uintptr_t>(imm) & 3))
        return Log("explosion-glieder: FEHLER wert %08X / ausrichtung an +0x%llX - nichts geaendert",
                   static_cast<std::uint32_t>(ReadImm(imm)), static_cast<unsigned long long>(imm - g_mod.base));
    if (!VirtualProtect(imm, 4, PAGE_EXECUTE_READWRITE, &g_blastBoneProt))
        return Log("explosion-glieder: FEHLER VirtualProtect %lu - nichts geaendert", GetLastError());
    g_blastBone = reinterpret_cast<volatile LONG*>(imm);
    g_rng ^= NowMs();
    Log("explosion-glieder: an, %ls+0x%llX skel_root -> arme/beine im wechsel", g_mod.name,
        static_cast<unsigned long long>(imm - g_mod.base));
}

// every 100 ms another limb bone (xorshift32, Marsaglia 2003)
void RotateBlastLimb(std::uint32_t now) {
    if (!g_blastBone || now - g_blastBoneMs < 100) return;
    g_blastBoneMs = now;
    g_rng ^= g_rng << 13, g_rng ^= g_rng >> 17, g_rng ^= g_rng << 5;
    const std::uint32_t bone = kLimbBones[g_rng % (sizeof(kLimbBones) / sizeof(kLimbBones[0]))];
    InterlockedExchange(g_blastBone, static_cast<LONG>(bone));
    FlushInstructionCache(GetCurrentProcess(), const_cast<LONG*>(g_blastBone), 4);
}

void RestoreBlastLimbs() {
    if (!g_blastBone) return;
    InterlockedExchange(g_blastBone, static_cast<LONG>(kSkelRoot));
    FlushInstructionCache(GetCurrentProcess(), const_cast<LONG*>(g_blastBone), 4);
    DWORD dummy = 0;
    VirtualProtect(const_cast<LONG*>(g_blastBone), 4, g_blastBoneProt, &dummy);
    g_blastBone = nullptr;
}

// ---------------------------------------------------------------- gore strength per weapon class
// Every weapon variant W points at a gore profile ([W+0x68], a store entry). Its data GD holds stages
// {float damage limit, float probability, int counter gain} (12 bytes). A hit adds the gain of the first stage whose
// limit is above the damage to the limb's counter; at 100 the limb piece comes off (0x1417AB9F0, 0x1426D871E).
// Bullets and explosions use the same code - the difference is only in these tables. So the mod scales the GAIN of
// tables that only explosive weapons use, and (optionally) of tables that only guns use. Shared or unclear tables
// stay untouched and are logged. All reads go through ReadProcessMemory: a wrong pointer gives "no", never a crash.
// Layout + signatures: recherche-sperre.md "Waffen-Gore-Tabellen (Laufzeit)" (read 10.12.2026).
template <class T>
T Rd(std::uintptr_t a) {
    T v{};
    SIZE_T got = 0;
    if (a < 0x10000 || !ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<LPCVOID>(a), &v, sizeof(T), &got) || got != sizeof(T))
        return T{};
    return v;
}
bool WriteInt(std::uintptr_t a, std::int32_t v) {
    SIZE_T done = 0;
    return WriteProcessMemory(GetCurrentProcess(), reinterpret_cast<LPVOID>(a), &v, 4, &done) && done == 4;
}

constexpr const char* kSigWeaponStore = "48 8B 15 ?? ?? ?? ?? 48 85 D2 0F 84 ?? ?? ?? ?? 80 7A 20 01 89 CE";
constexpr const char* kSigGoreStore =
    "48 8B 35 ?? ?? ?? ?? 48 85 F6 74 ?? 48 83 C6 10 8B 56 04 48 85 D2 74 ?? 4C 8B 46 08 4C 8B 0D ?? ?? ?? ??";
constexpr std::uint32_t kTypeWeapons = 0xE3F5F1A0u, kTypeGore = 0xA2D991F8u;
// weapon group hashes = joaat("group_...") (checked: group_shotgun 0x33431399 and group_unarmed 0xA00FC1E4 seen in v0.1 log)
constexpr std::uint32_t kGroupThrown = 0x5C4C5883u, kGroupHeavy = 0xA27A4F9Fu;
constexpr std::uint32_t kDamageExplosion = 7;  // [[W+0x10]+0x1C]; the gore code itself tests == 7 (0x141700F30)
constexpr std::uint32_t kGunGroups[] = {0x18D5FA97u /*pistol*/, 0x33431399u /*shotgun*/, 0x39D5C192u /*rifle*/, 0xC6E9A5C5u /*smg*/,
                                        0x451B04BCu /*mg*/, 0xB7BBD827u /*sniper*/};

std::uintptr_t g_weaponGlobal = 0, g_goreGlobal = 0, g_poolGlobal = 0;

// Vehicles (v0.8): the weapon variants with damage type 17 (2335D2E1 = cause of death of every run-over ped in the v0.7
// log, and CEF2385B) have NO gore profile ([W+0x68] -> table 0), so the gain lookup 0x1417AB9F0 returns 0 (it tests the
// profile for null first). The mod lends them the profile of table FC160F9A ([10 1.0 100] [20 0.7 75] [60 0.35 34]
// [120 0.1 34], used by 3 guns) while the player drives at fahrzeug_ab_kmh or faster, and gives the original back below.
// [eigene Lösung] - one aligned pointer per variant, through WriteProcessMemory. Which key the stages use (distance or
// damage) is not read yet [Vermutung]: the lab log shows it.
constexpr std::uint32_t kDamageVehicle = 17, kCarTable = 0xFC160F9Au;
struct CarWeapon { std::uintptr_t w, original; };
std::vector<CarWeapon> g_carWeapons;
std::uintptr_t g_carProfile = 0;
bool g_carOn = false;
bool WritePtr(std::uintptr_t a, std::uintptr_t v) {
    SIZE_T done = 0;
    return WriteProcessMemory(GetCurrentProcess(), reinterpret_cast<LPVOID>(a), &v, 8, &done) && done == 8;
}
void SetCarGore(bool on) {
    if (on == g_carOn || !g_carProfile) return;
    for (const CarWeapon& c : g_carWeapons) WritePtr(c.w + 0x68, on ? g_carProfile : c.original);
    g_carOn = on;
}

struct Scaled {
    std::uintptr_t at;  // address of a 4-byte table value we changed
    std::uint32_t original, ours;
};
std::vector<Scaled> g_scaled;
std::uint32_t Bits(float f) {
    std::uint32_t b = 0;
    std::memcpy(&b, &f, 4);
    return b;
}
// The game's value at `at` as it was before we touched it.
std::uint32_t Current(std::uintptr_t at, std::uint32_t* original) {
    const auto now = Rd<std::uint32_t>(at);
    *original = now;
    for (const Scaled& k : g_scaled)
        if (k.at == at) *original = k.original;
    return now;
}
// Make `at` hold `want`; remembers the original once. Returns 1 if it wrote now (first time or after the game reset it).
int Keep(std::uintptr_t at, std::uint32_t want) {
    std::uint32_t original = 0;
    const auto now = Current(at, &original);
    if (now == want) return 0;
    Scaled* known = nullptr;
    for (Scaled& k : g_scaled)
        if (k.at == at) known = &k;
    if (known && now != known->ours && now != known->original) return 0;  // someone else changed it: leave it
    if (!WriteInt(at, static_cast<std::int32_t>(want))) return 0;
    if (!known) g_scaled.push_back({at, original, want});
    return 1;
}

bool ResolveStores() {
    std::uint8_t* hit = nullptr;
    int n = FindSig(kSigWeaponStore, &hit);
    if (n != 1) return Log("gore-tabellen: FEHLER waffen-signatur %d mal gefunden - nichts geaendert", n), false;
    g_weaponGlobal = reinterpret_cast<std::uintptr_t>(RipTarget(hit + 3, 4));
    n = FindSig(kSigGoreStore, &hit);
    if (n != 1) return Log("gore-tabellen: FEHLER gore-signatur %d mal gefunden - nichts geaendert", n), false;
    g_goreGlobal = reinterpret_cast<std::uintptr_t>(RipTarget(hit + 3, 4));
    g_poolGlobal = reinterpret_cast<std::uintptr_t>(RipTarget(hit + 0x1F, 4));
    return true;
}

// Calls f(entry) for every used entry of a store; false if the store is not (yet) what we expect.
template <class F>
bool ForEachEntry(std::uintptr_t global, std::uint32_t type, F f) {
    const auto store = Rd<std::uintptr_t>(global);
    const auto pool = Rd<std::uintptr_t>(g_poolGlobal);
    if (!store || !pool || Rd<std::uint32_t>(store + 8) != type) return false;
    const auto count = Rd<std::uint32_t>(store + 0x14);
    const auto offsets = Rd<std::uintptr_t>(store + 0x18);
    if (!offsets || count > 100000) return false;
    for (std::uint32_t i = 0; i < count; ++i)
        if (const auto off = Rd<std::uint32_t>(offsets + 4ull * i)) f(pool + off);
    return true;
}

enum Use : std::uint8_t { kBoom = 1, kGun = 2, kOther = 4 };
std::uint8_t ClassOf(std::uint32_t weapon, std::uint32_t* group) {
    *group = N::GET_WEAPONTYPE_GROUP(weapon);
    if (*group == kGroupThrown || *group == kGroupHeavy) return kBoom;
    for (std::uint32_t g : kGunGroups)
        if (*group == g) return kGun;
    return kOther;
}

// One pass: which classes use each table, then scale the gains of single-class tables. dump=true logs everything.
int ApplyGoreFactors(bool dump) {
    if (!g_goreGlobal) return 0;
    struct Users { std::uintptr_t gd; std::uint8_t use = 0; int weapons = 0; };
    std::vector<Users> users;
    auto userOf = [&](std::uintptr_t gd) -> Users& {
        for (Users& u : users)
            if (u.gd == gd) return u;
        users.push_back({gd, 0, 0});
        return users.back();
    };
    int weapons = 0;
    const bool okW = ForEachEntry(g_weaponGlobal, kTypeWeapons, [&](std::uintptr_t e) {
        const auto hash = Rd<std::uint32_t>(e + 0x20);
        const auto x = Rd<std::uintptr_t>(e + 0x28);
        if (!hash || !x) return;
        ++weapons;
        std::uint32_t group = 0;
        const std::uint8_t groupCls = ClassOf(hash, &group);
        const auto list = Rd<std::uintptr_t>(x + 0x110);
        const auto n = Rd<std::uint16_t>(x + 0x118);
        for (std::uint16_t i = 0; i < n && i < 64; ++i) {
            const auto w = Rd<std::uintptr_t>(list + 8ull * i);
            const auto gd = Rd<std::uintptr_t>(Rd<std::uintptr_t>(w + 0x68) + 0x10);
            // damage type 7 = explosion: all 12 variants of the shared table 4EE33BD6 have it, among them the grenade
            // C24E18BF (group_thrown) and 27F25C0E (cause of the multi-deaths in the v0.1 log). Test v0.5.0 log, 21:16.
            const std::uint8_t cls = Rd<std::uint32_t>(Rd<std::uintptr_t>(w + 0x10) + 0x1C) == kDamageExplosion ? kBoom : groupCls;
            if (dump)
                Log("waffe %08X variante %08X gruppe=%08X art=%u tabelle=%08X", hash, Rd<std::uint32_t>(w + 0x20), group,
                    Rd<std::uint32_t>(Rd<std::uintptr_t>(w + 0x10) + 0x1C), gd ? Rd<std::uint32_t>(gd + 8) : 0u);
            const auto profile = Rd<std::uintptr_t>(w + 0x68);
            if (gd && Rd<std::uint32_t>(gd + 8) == kCarTable) g_carProfile = profile;
            if (!gd && Rd<std::uint32_t>(Rd<std::uintptr_t>(w + 0x10) + 0x1C) == kDamageVehicle) {
                bool known = false;
                for (const CarWeapon& c : g_carWeapons)
                    if (c.w == w) known = true;
                if (!known) g_carWeapons.push_back({w, profile});
            }
            if (!gd) continue;
            Users& u = userOf(gd);
            u.use |= cls;
            ++u.weapons;
        }
    });
    int tables = 0, scaledNow = 0;
    const bool okG = ForEachEntry(g_goreGlobal, kTypeGore, [&](std::uintptr_t e) {
        const auto gd = Rd<std::uintptr_t>(e + 0x10);
        if (!gd) return;
        ++tables;
        const auto name = Rd<std::uint32_t>(gd + 8);
        const auto count = Rd<std::uint32_t>(gd + 0x1C);
        const auto stages = Rd<std::uintptr_t>(gd + 0x20);
        Users none{gd, 0, 0};
        const Users* u = &none;
        for (const Users& x : users)
            if (x.gd == gd) u = &x;
        const float factor = u->use == kBoom ? g_set.boomFactor : u->use == kGun ? g_set.bulletFactor : 1.0f;
        const bool openTop = (u->use == kBoom && g_set.openTopBoom) || (u->use == kGun && g_set.openTopGun);
        char text[600];
        int len = 0;
        std::int32_t strongest = 0;  // explosions: a stronger blast never gives less gore than a weaker one
        for (std::uint32_t i = 0; i < count && i < 16 && stages; ++i) {
            const std::uintptr_t s = stages + 12ull * i;
            std::uint32_t gainOrig = 0, limitOrig = 0;
            const std::int32_t gain0 = static_cast<std::int32_t>(Current(s + 8, &gainOrig));
            Current(s, &limitOrig);
            const std::int32_t origGain = static_cast<std::int32_t>(gainOrig);
            std::int32_t base = origGain;
            if (u->use == kBoom && g_set.openTopBoom) base = strongest = origGain > strongest ? origGain : strongest;
            const auto wantGain = static_cast<std::int32_t>(base * factor + 0.5f);
            if (wantGain != origGain) scaledNow += Keep(s + 8, static_cast<std::uint32_t>(wantGain));
            float limit = 0;
            std::memcpy(&limit, &limitOrig, 4);
            if (openTop && i + 1 == count) scaledNow += Keep(s, Bits(1.0e9f));  // top stage: no damage is "too strong" for gore
            else if (u->use == kBoom && g_set.boomRange != 1.0f) scaledNow += Keep(s, Bits(limit * g_set.boomRange));
            if (u->use == kBoom && g_set.boomChance != 1.0f) {  // chance x factor, at most 1.0
                std::uint32_t chanceOrig = 0;
                Current(s + 4, &chanceOrig);
                float chance = 0;
                std::memcpy(&chance, &chanceOrig, 4);
                const float want = chance * g_set.boomChance > 1.0f ? 1.0f : chance * g_set.boomChance;
                if (want != chance) scaledNow += Keep(s + 4, Bits(want));
            }
            if (dump && len < 520)
                len += std::snprintf(text + len, sizeof(text) - len, " [%.0f%s %.2f %d%s]", limit, openTop && i + 1 == count ? "+" : "",
                                     Rd<float>(s + 4), origGain, Rd<std::int32_t>(s + 8) != origGain ? "*" : "");
            (void)gain0;
        }        if (dump)
            Log("tabelle %08X waffen=%d klasse=%s alle_teile=%u faktor=%.1f stufen(grenze chance zuwachs):%s", name, u->weapons,
                u->use == kBoom ? "explosion" : u->use == kGun ? "kugel" : u->use == 0 ? "-" : "gemischt", Rd<std::uint8_t>(gd + 0xC),
                factor, len ? text : " -");
    });
    if (dump || scaledNow)
        Log("gore-tabellen: waffen=%d (%s) tabellen=%d (%s) geaendert=%d (explosion x%.1f, kugeln x%.1f)", weapons,
            okW ? "ok" : "FEHLT", tables, okG ? "ok" : "FEHLT", scaledNow, g_set.boomFactor, g_set.bulletFactor);
    return okW && okG ? weapons : 0;
}

// Tables are re-checked every 30 s: a reloaded table (new memory) gets the factor again, cost ~1 ms.
bool g_dumped = false;
std::uint32_t g_tablesMs = 0;
void KeepGoreFactors(std::uint32_t now) {
    if (g_tablesMs && now - g_tablesMs < 30000) return;
    g_tablesMs = now ? now : 1;
    const bool dump = !g_dumped && g_set.dumpTables;
    if (ApplyGoreFactors(dump) > 0) g_dumped = true;
}

void RestoreGoreFactors() {
    for (const Scaled& s : g_scaled)
        if (Rd<std::uint32_t>(s.at) == s.ours) WriteInt(s.at, static_cast<std::int32_t>(s.original));
    g_scaled.clear();
}

// every 100 ms: player's vehicle fast enough? (IS_PED_IN_ANY_VEHICLE / GET_VEHICLE_PED_IS_USING / GET_ENTITY_SPEED in m/s:
// polizei_hilft.cpp:269/684/271, in game). The natives are checked once in ScriptMain (g_carNatives).
std::uint32_t g_carMs = 0;
float g_carKmhNow = 0;
bool g_carNatives = false;
void CarTick(const Ref& me, std::uint32_t now) {
    if (!g_set.carGore || !g_carNatives || g_carWeapons.empty() || now - g_carMs < 100) return;
    g_carMs = now;
    g_carKmhNow = N::IS_PED_IN_ANY_VEHICLE(me, false, false, false)
                      ? N::GET_ENTITY_SPEED(N::GET_VEHICLE_PED_IS_USING(me, false)) * 3.6f : 0.0f;
    const bool want = g_carKmhNow >= g_set.carKmh;
    if (want != g_carOn && g_set.log) Log("fahrzeug-gore %s bei %.0f km/h", want ? "an" : "aus", g_carKmhNow);
    SetCarGore(want);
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
        const std::uint32_t cause = N::GET_PED_CAUSE_OF_DEATH(p);
        Log("tod ped=%s ursache=%08X gruppe=%08X", Id(p), cause, cause ? N::GET_WEAPONTYPE_GROUP(cause) : 0u);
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

// ---------------------------------------------------------------- limb counter lab (v0.6, ini messung_glieder=1)
// Question (recherche-sperre.md, "4. Lesung"): does a grenade raise the limb counters 0-3 (arms/legs) at all, or only
// when the blast ray hits the ped's ragdoll? The counters live in the ped's component C (int32 C+0x118 + i*4, i=0..6).
// C is found like the game's own read routine 0x144EDA820 does it, rebuilt with ReadProcessMemory (no game call):
//   id = u32[ped+0x9C]; (id & 0x3E0000) != 0x60000 -> none; row = (id & 0x1FFFF) * u32[stride] + 0x20;
//   slot = u16[u64[table] + row*2]; 0xFFFF -> none; P = u64[pool]; C = [P+0x200] + slot * [P+0x208]
// Ped address: shvi entity_ptr (shvi.h:145). Log only, writes nothing.
constexpr const char* kSigComponent =
    "89 C8 25 00 00 3E 00 3D 00 00 06 00 75 ?? 81 E1 FF FF 01 00 0F AF 0D ?? ?? ?? ?? 48 8B 05 ?? ?? ?? ?? 83 C1 20 0F B7 "
    "04 48 48 3D FF FF 00 00 74 ?? 48 8B 0D ?? ?? ?? ?? 48 0F AF 81 08 02 00 00 48 03 81 00 02 00 00 C3";
std::uintptr_t g_cStride = 0, g_cTable = 0, g_cPool = 0;
bool g_limbLab = false;  // ini messung_glieder

void ResolveComponent() {
    std::uint8_t* hit = nullptr;
    const int n = FindSig(kSigComponent, &hit);
    if (n != 1) return Log("glieder-labor: FEHLER signatur %d mal gefunden - messung aus", n), void(g_limbLab = false);
    g_cStride = reinterpret_cast<std::uintptr_t>(RipTarget(hit + 0x17, 4));  // imul ecx, [rip+x]  -> u32
    g_cTable = reinterpret_cast<std::uintptr_t>(RipTarget(hit + 0x1E, 4));   // mov rax, [rip+x]   -> u64 table
    g_cPool = reinterpret_cast<std::uintptr_t>(RipTarget(hit + 0x34, 4));    // mov rcx, [rip+x]   -> u64 P
    Log("glieder-labor: an, routine %ls+0x%llX", g_mod.name, static_cast<unsigned long long>(hit - g_mod.base));
}

// 0 = no component (logged as "keins")
std::uintptr_t LimbBlock(const Ref& ped, std::uint32_t* idOut) {
    const auto p = reinterpret_cast<std::uintptr_t>(shvi::entity_ptr(ped));
    *idOut = 0;
    if (!p || !g_cPool) return 0;
    const auto id = Rd<std::uint32_t>(p + 0x9C);
    *idOut = id;
    if ((id & 0x3E0000u) != 0x60000u) return 0;
    const std::uint64_t row = static_cast<std::uint64_t>(id & 0x1FFFFu) * Rd<std::uint32_t>(g_cStride) + 0x20;
    const auto slot = Rd<std::uint16_t>(Rd<std::uintptr_t>(g_cTable) + row * 2);
    if (slot == 0xFFFF) return 0;
    const auto P = Rd<std::uintptr_t>(g_cPool);
    if (!P) return 0;
    return Rd<std::uintptr_t>(P + 0x200) + slot * Rd<std::uint64_t>(P + 0x208);
}

struct LimbState {
    Ref ped{};
    std::int32_t c[7] = {};
    std::int32_t before[7] = {};  // at the explosion
    int health = 0;
    bool dead = false, known = false;
    std::uint32_t seenMs = 0, blastMs = 0;
};
std::vector<LimbState> g_limbs;
std::uint32_t g_blastMs = 0;
bool g_blastWas = false;
int g_noBlock = 0;

void Counters(std::uintptr_t C, std::int32_t* out) {
    for (int i = 0; i < 7; ++i) out[i] = Rd<std::int32_t>(C + 0x118 + 4ull * i);
}
const char* Row(const std::int32_t* c) {
    static char buf[2][80];
    static int n = 0;
    char* b = buf[n++ % 2];
    std::snprintf(b, 80, "%d %d %d %d %d %d %d", c[0], c[1], c[2], c[3], c[4], c[5], c[6]);
    return b;
}

constexpr float kLabRadius = 40.0f;
void LimbLab(const Ref& me, std::uint32_t now, bool scan) {
    // explosion within 25 m of the player: rising edge of IS_EXPLOSION_IN_SPHERE(-1 = any type), checked every frame
    const auto mp = N::GET_ENTITY_COORDS(me, false);
    const bool blast = N::IS_EXPLOSION_IN_SPHERE(-1, mp, 25.0f);
    const bool rising = blast && !g_blastWas;
    g_blastWas = blast;
    if (rising) {
        g_blastMs = now;
        Log("explosion: knochen gerade %08X", g_blastBone ? static_cast<std::uint32_t>(*g_blastBone) : kSkelRoot);
        for (LimbState& s : g_limbs) {
            if (!Valid(s.ped)) continue;
            std::uint32_t id = 0;
            const std::uintptr_t C = LimbBlock(s.ped, &id);
            if (!C) continue;
            Counters(C, s.before);
            s.blastMs = now;
            Log("explosion nahe ped=%s dist=%.1f tot=%d ragdoll=%d leben=%d zaehler %s", Id(s.ped), std::sqrt(Dist2(s.ped, me)),
                N::IS_ENTITY_DEAD(s.ped) ? 1 : 0, N::IS_PED_RAGDOLL(s.ped) ? 1 : 0, N::GET_ENTITY_HEALTH(s.ped), Row(s.before));
        }
    }
    for (LimbState& s : g_limbs)
        if (s.blastMs && now - s.blastMs >= 1500) {
            std::uint32_t id = 0;
            const std::uintptr_t C = Valid(s.ped) ? LimbBlock(s.ped, &id) : 0;
            std::int32_t after[7] = {};
            if (C) Counters(C, after);
            Log("explosion danach ped=%s tot=%d ragdoll=%d leben=%d zaehler %s -> %s", Id(s.ped), N::IS_ENTITY_DEAD(s.ped) ? 1 : 0,
                N::IS_PED_RAGDOLL(s.ped) ? 1 : 0, N::GET_ENTITY_HEALTH(s.ped), Row(s.before), C ? Row(after) : "(keins)");
            s.blastMs = 0;
        }
    if (!scan) return;
    // every 100 ms: all peds within 40 m, one line whenever a counter changes
    int n = shvi::world_get_all(SHVI_ENTITY_PED, g_buf.data(), static_cast<int>(g_buf.size()));
    if (n < 0) n = 0;
    for (int i = 0; i < n; ++i) {
        const Ref p = g_buf[static_cast<std::size_t>(i)];
        if (!Valid(p) || Same(p, me) || Dist2(p, me) > kLabRadius * kLabRadius) continue;
        std::uint32_t id = 0;
        const std::uintptr_t C = LimbBlock(p, &id);
        if (!C) {
            if (g_noBlock++ < 5) Log("glieder: ped=%s ohne komponente (id=%08X)", Id(p), id);
            continue;
        }
        LimbState* st = nullptr;
        for (LimbState& s : g_limbs)
            if (Same(s.ped, p)) st = &s;
        if (!st) {
            g_limbs.push_back({});
            st = &g_limbs.back();
            st->ped = p;
        }
        st->seenMs = now;
        std::int32_t c[7] = {};
        Counters(C, c);
        if (!st->known) {
            std::memcpy(st->c, c, sizeof(c));
            st->known = true;
            continue;
        }
        if (std::memcmp(c, st->c, sizeof(c)) == 0) continue;
        char reset[32] = {};
        int len = 0;
        for (int k = 0; k < 7; ++k)
            if (c[k] < st->c[k]) len += std::snprintf(reset + len, sizeof(reset) - len, "%d ", k);
        Log("glieder ped=%s %s -> %s tot=%d ragdoll=%d leben=%d dist=%.1f schuss_vor_ms=%u explosion_vor_ms=%u fahrzeug_kmh=%.0f zurueckgesetzt(=abgetrennt?): %s",
            Id(p), Row(st->c), Row(c), N::IS_ENTITY_DEAD(p) ? 1 : 0, N::IS_PED_RAGDOLL(p) ? 1 : 0, N::GET_ENTITY_HEALTH(p),
            std::sqrt(Dist2(p, me)), g_lastShotMs ? now - g_lastShotMs : 0u, g_blastMs ? now - g_blastMs : 0u, g_carKmhNow, len ? reset : "-");
        std::memcpy(st->c, c, sizeof(c));
    }
    for (std::size_t i = 0; i < g_limbs.size();)
        if (now - g_limbs[i].seenMs > 5000 && !g_limbs[i].blastMs) g_limbs.erase(g_limbs.begin() + static_cast<std::ptrdiff_t>(i));
        else ++i;
}

const char* const kNeeds[] = {"PLAYER_PED_ID", "GET_ENTITY_COORDS", "IS_ENTITY_DEAD", "IS_PED_SHOOTING", "GET_PLAYER_INDEX",
                              "IS_PLAYER_FREE_AIMING_AT_ENTITY", "GET_CURRENT_PED_WEAPON", "GET_WEAPONTYPE_GROUP",
                              "GET_PED_CAUSE_OF_DEATH", "IS_PED_RAGDOLL", "IS_EXPLOSION_IN_SPHERE", "GET_ENTITY_HEALTH"};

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
    std::uint32_t lastTick = 0, lastLab = 0;
    for (;;) {
        const Ref me = N::PLAYER_PED_ID();
        const std::uint32_t now = NowMs();
        if (Valid(me)) {
            if (now - lastTick >= kTickMs) lastTick = now, TrackDeaths(me, now);
            if (N::IS_PED_SHOOTING(me)) OnShot(me, now);  // only true in the frame of the shot
            if (g_limbLab) {
                const bool scan = now - lastLab >= 100;
                if (scan) lastLab = now;
                LimbLab(me, now, scan);
            }
        }
        KeepGoreFactors(now);
        RotateBlastLimb(now);
        if (Valid(me)) CarTick(me, now);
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
    Log("gestartet (leichen_fenster_s=%d, log=%d, gore_explosion=%.1f, gore_kugeln=%.1f, explosion_reichweite=%.1f, "
        "explosion_chance=%.1f, fahrzeug_gore=%d ab %.0f km/h)", g_set.windowS, g_set.log ? 1 : 0, g_set.boomFactor,
        g_set.bulletFactor, g_set.boomRange, g_set.boomChance, g_set.carGore ? 1 : 0, g_set.carKmh);
    const std::uint32_t build = shvi::api()->game_build ? shvi::api()->game_build() : 0;
    if (!FindGameModule(build, &g_mod)) {
        Log("FEHLER spiel-modul mit build %u nicht gefunden - nichts geaendert", build);
        for (;;) shvi::wait(1000);
    }
    ApplyCorpseWindow();
    const bool tables = (g_set.boomFactor != 1.0f || g_set.bulletFactor != 1.0f || g_set.dumpTables || g_set.openTopBoom ||
                         g_set.openTopGun || g_set.boomRange != 1.0f || g_set.boomChance != 1.0f || g_set.carGore) &&
                        ResolveStores();
    g_carNatives = shvi::native_exists("IS_PED_IN_ANY_VEHICLE") && shvi::native_exists("GET_VEHICLE_PED_IS_USING") &&
                   shvi::native_exists("GET_ENTITY_SPEED");
    if (g_set.carGore && !g_carNatives) Log("fahrzeug-gore: FEHLER natives fehlen - aus");
    if (g_set.blastLimbs) ApplyBlastLimbs();
    if (!g_set.log) {
        for (;;) {
            const std::uint32_t now = NowMs();
            if (tables) KeepGoreFactors(now);
            RotateBlastLimb(now);
            const Ref me = N::PLAYER_PED_ID();
            if (Valid(me)) CarTick(me, now);
            shvi::wait(g_blastBone || g_set.carGore ? 100 : 1000);
        }
    }
    g_limbLab = g_set.limbLab;
    if (g_limbLab) ResolveComponent();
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
    RestoreGoreFactors();   // and its original gore tables
    RestoreBlastLimbs();    // and skel_root for blasts
    SetCarGore(false);      // and the vehicles' empty gore profile
}

// Better Gore - Leichen sollen auf Schrotflinte und Explosionen wieder mit Gore reagieren (Labor: messen + Kopf platzen lassen) (GTA VI, ScriptHook VI plugin). GPL-3.0-or-later, see LICENSE.
// Copyright (C) 2026 the Better Gore contributors. Built on ScriptHook VI (modpapi, GPL-3.0-or-later).
//
// Kevin's wishes (10.12.2026):
//   * ...
//
// Building blocks (every native / pattern with its source: repo + file:line, "in game" if confirmed there):
//   NATIVE_NAME(args)                                       - <repo> <file>:<line>
// [eigene Loesung]: name everything that has no source, and why nothing ready-made fits.
//
// Template sources (vorlagen\shvi-plugin, derived 10.12.2026; delete this block once the mod has its own):
//   includes, namespace N, Ref                 - gta6-mods\fertig\notwehr\src\notwehr.cpp:35-51
//   Log() with prefix                          - notwehr.cpp:74-85
//   NowMs / Valid / Same                       - notwehr.cpp:87-93
//   ini: create on first start, enabled=0 off  - notwehr.cpp:301-312, polizei_hilft.cpp:388-406 (key=value lines)
//   kNeeds + wait until every native exists    - notwehr.cpp:314-338, polizei_hilft.cpp:408-436
//   ScriptMain loop with tick gate + player    - notwehr.cpp:341-358
//   shvi_plugin_load (ABI check, register)     - notwehr.cpp:363-368, SDK samples/trainer/trainer_main.cpp:368-374
//   shvi_mod_data_dir = <game>\shvi\           - SDK sdk/include/shvi/platform.h:8-12
//
// Off switch: delete better_gore.asi, or put "enabled=0" into <game>\shvi\better-gore.ini.
#include <shvi/natives_full.hpp>
#include <shvi/platform.h>
#include <shvi/shvi.hpp>

#include <chrono>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <string>

#ifndef MOD_VERSION
#define MOD_VERSION "?"
#endif

namespace {

namespace N = shvi::nativedb::all;
using Ref = shvi_entity_ref;

// ---------------------------------------------------------------- tuning
constexpr std::uint32_t kTickMs = 500;  // how often the mod looks at the world (notwehr: 250, polizei-hilft: 500)
constexpr bool kDefaultEnabled = true;  // value written into a new ini (notwehr.cpp:305 writes enabled=1)

// ---------------------------------------------------------------- helpers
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

std::uint32_t NowMs() {
    using namespace std::chrono;
    return static_cast<std::uint32_t>(duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count());
}

bool Valid(const Ref& r) { return r.lo != 0 || r.hi != 0; }
[[maybe_unused]] bool Same(const Ref& a, const Ref& b) { return a.lo == b.lo && a.hi == b.hi; }

// ---------------------------------------------------------------- ini (<game>\shvi\better-gore.ini)
bool ReadIni(const std::string& path) {
    std::ifstream f(path);
    if (!f) {
        std::ofstream o(path);
        o << "# Better Gore: enabled=1 an, enabled=0 aus (wird beim Spielstart gelesen)\nenabled="
          << (kDefaultEnabled ? 1 : 0) << "\n";
        return kDefaultEnabled;
    }
    bool enabled = kDefaultEnabled;
    std::string line;
    while (std::getline(f, line)) {
        if (line.rfind("enabled=", 0) == 0) enabled = line.substr(8, 1) != "0";
        // more settings: else if (line.rfind("radius=", 0) == 0) g_radius = std::atof(line.c_str() + 7);
    }
    return enabled;
}

// Every native the mod calls. The host binds its native table once the game is ready.
const char* const kNeeds[] = {"PLAYER_PED_ID"};

// ---------------------------------------------------------------- the mod
void OnPlayerAppeared(const Ref& me) {
    // log both halves: lo alone is not unique (WISSEN 10.12.2026, shvi.log: two peds with the same lo; shvi.h:90)
    Log("spieler da ped=%016llX:%016llX", static_cast<unsigned long long>(me.hi), static_cast<unsigned long long>(me.lo));
}

void OnTick(const Ref& me, std::uint32_t now) {
    (void)me;
    (void)now;
    // the mod's work goes here
}

void OnPlayerGone() {
    Log("kein spieler - zurueckgesetzt");
    // undo everything the mod changed in the game (restore caps, release peds, remove blips)
}

void ScriptMain(void*) {
    char dir[1024] = {};
    shvi_mod_data_dir(dir, sizeof(dir));
    if (!ReadIni(std::string(dir) + "better-gore.ini")) {
        Log("aus (better-gore.ini enabled=0)");
        for (;;) shvi::wait(1000);
    }
    for (bool reported = false;;) {
        const char* missing = nullptr;
        for (const char* nm : kNeeds)
            if (!shvi::native_exists(nm)) {
                missing = nm;
                break;
            }
        if (!missing) break;
        if (!reported) Log("warte auf native %s", missing), reported = true;
        shvi::wait(2000);
    }
    Log("gestartet");

    std::uint32_t lastTick = 0;
    bool hadPed = false;
    for (;;) {
        const std::uint32_t now = NowMs();
        if (now - lastTick >= kTickMs) {
            lastTick = now;
            const Ref me = N::PLAYER_PED_ID();
            if (Valid(me)) {
                if (!hadPed) OnPlayerAppeared(me);
                hadPed = true;
                OnTick(me, now);
            } else if (hadPed) {
                hadPed = false;
                OnPlayerGone();
            }
        }
        shvi::wait(0);
    }
}

}  // namespace

extern "C" SHVI_PLUGIN_EXPORT int shvi_plugin_load(const shvi_api* a) {
    if (!a || a->abi_major != SHVI_ABI_MAJOR || !a->log || !a->script_register || !a->script_wait) return SHVI_E_ABI_MISMATCH;
    shvi::api() = a;
    Log("geladen v%s (ABI %u.%u)", MOD_VERSION, a->abi_major, a->abi_minor);  // REGELN 3.9: first line
    return a->script_register(SHVI_THIS_MODULE, ScriptMain, nullptr);
}

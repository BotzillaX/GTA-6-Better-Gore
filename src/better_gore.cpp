// Better Gore - Leichen sollen auf Schrotflinte und Explosionen wieder mit Gore reagieren (GTA VI, ScriptHook VI plugin).
// GPL-3.0-or-later, see LICENSE. Copyright (C) 2026 the Better Gore contributors. Built on ScriptHook VI (modpapi, GPL-3.0-or-later).
//
// Kevin's wishes (10.12.2026):
//   * Living ped + shotgun to the head: the head bursts (about 100 %). A corpse: almost never, from any side, any number
//     of shots. Grenades on a corpse: nothing more comes off once it lies there. Wanted: corpses react again.
//   * v0.1 is a LAB build: it measures (one line per event) and tries the one ready-made building block for the head.
//
// Building blocks (native / pattern with its source):
//   world_get_all(SHVI_ENTITY_PED, ...)                         - notwehr.cpp:182 (in game, Kevin)
//   IS_PED_SHOOTING(ped) read every frame                       - notwehr / polizei-hilft v0.2.2 (in game, Kevin)
//   HAS_ENTITY_BEEN_DAMAGED_BY_ENTITY(victim, attacker, 1, 0)   - Kerosene src/engine_vicehook.cpp:125, notwehr.cpp:204 (in game)
//   GET_CURRENT_PED_WEAPON(ped, &out, 0, 0)                     - polizei_hilft.cpp CurrentWeapon (in game)
//   IS_ENTITY_DEAD, GET_ENTITY_COORDS, GET_ENTITY_HEALTH        - notwehr / polizei-hilft (in game)
//   GET_PED_LAST_DAMAGE_BONE(ped, &bone)                        - SDK natives_full.hpp:15320 (corroborated) [not yet used by a mod]
//   GET_PED_CAUSE_OF_DEATH(ped)                                 - SDK :15219 (corroborated) [not yet used by a mod]
//   CLEAR_ENTITY_LAST_DAMAGE_ENTITY(entity)                     - SDK :3977 (corroborated) [not yet used by a mod]
//   GET_WEAPONTYPE_GROUP(weapon)                                - SDK :35972 (corroborated), named in Chiev script_hashes.tsv
//   IS_EXPLOSION_IN_SPHERE(type, pos, r)                        - SDK :6988 (corroborated); type -1 = any is GTA V usage [Vermutung]
//   EXPLODE_PED_HEAD(ped, weapon)                               - SDK :14999; handler exe 0x144BCF150 -> 0x144BE85F0 builds a
//       weapon hit on the head and sends it through the damage system (read 10.12.2026). No game script and no mod calls it:
//       [Vermutung] that it works on a corpse - that is what this lab build shows.
// Only corpses get their damage record cleared: notwehr reads "passer-by damaged by player" of living peds (notwehr.cpp:204).
//
// Off switch: delete better_gore.asi, or put "enabled=0" into <game>\shvi\better-gore.ini.
#include <shvi/natives_full.hpp>
#include <shvi/platform.h>
#include <shvi/shvi.hpp>

#include <chrono>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <vector>
#include <string>

#ifndef MOD_VERSION
#define MOD_VERSION "?"
#endif

namespace {

namespace N = shvi::nativedb::all;
using Ref = shvi_entity_ref;
using Vec3 = shvi::nativedb::Vec3;

// ---------------------------------------------------------------- tuning
constexpr std::uint32_t kTickMs = 100;  // corpses are checked 10x a second (a hit must be seen before the next one)
constexpr bool kDefaultEnabled = true;
float g_radius = 60.0f;     // ini radius
bool g_headOnCorpse = true; // ini kopf_bei_leiche
bool g_logLiving = true;    // ini log_lebende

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
bool Same(const Ref& a, const Ref& b) { return a.lo == b.lo && a.hi == b.hi; }
const char* Id(const Ref& r) {  // hi:lo, lo alone is not unique (WISSEN fallstricke)
    static char buf[4][40];
    static int n = 0;
    char* b = buf[n++ % 4];
    std::snprintf(b, 40, "%llX:%llX", static_cast<unsigned long long>(r.hi), static_cast<unsigned long long>(r.lo));
    return b;
}
Vec3 Pos(const Ref& e) { return N::GET_ENTITY_COORDS(e, false); }
float Dist(const Vec3& p, const Vec3& q) {
    const float dx = p.x - q.x, dy = p.y - q.y, dz = p.z - q.z;
    return std::sqrt(dx * dx + dy * dy + dz * dz);
}
std::uint32_t CurrentWeapon(const Ref& p) {
    alignas(16) std::uint64_t out[2] = {};
    N::GET_CURRENT_PED_WEAPON(p, reinterpret_cast<std::uint64_t>(out), 0, false);
    return static_cast<std::uint32_t>(out[0]);
}
int LastBone(const Ref& p, bool* ok) {
    alignas(16) std::uint64_t out[2] = {};
    *ok = N::GET_PED_LAST_DAMAGE_BONE(p, reinterpret_cast<std::uint64_t>(out));
    return static_cast<int>(static_cast<std::uint32_t>(out[0]));
}

// ---------------------------------------------------------------- ini (<game>\shvi\better-gore.ini)
bool ReadIni(const std::string& path) {
    std::ifstream f(path);
    if (!f) {
        std::ofstream o(path);
        o << "# Better Gore (Labor v0.1): enabled=1 an, enabled=0 aus (wird beim Spielstart gelesen)\nenabled=1\n"
             "# kopf_bei_leiche=1: trifft der Spieler eine Leiche, laesst der Mod ihren Kopf platzen (EXPLODE_PED_HEAD), einmal je Leiche\n"
             "kopf_bei_leiche=1\n# radius in m, in dem Leichen beobachtet werden\nradius=60\n"
             "# log_lebende=1: auch Treffer/Tod lebender Peds loggen (Knochen beim Kopfschuss lernen)\nlog_lebende=1\n";
        return kDefaultEnabled;
    }
    bool enabled = kDefaultEnabled;
    std::string line;
    while (std::getline(f, line)) {
        if (line.rfind("enabled=", 0) == 0) enabled = line.substr(8, 1) != "0";
        else if (line.rfind("kopf_bei_leiche=", 0) == 0) g_headOnCorpse = line.substr(16, 1) != "0";
        else if (line.rfind("radius=", 0) == 0) g_radius = static_cast<float>(std::atof(line.c_str() + 7));
        else if (line.rfind("log_lebende=", 0) == 0) g_logLiving = line.substr(12, 1) != "0";
    }
    if (g_radius < 5.0f || g_radius > 200.0f) g_radius = 60.0f;
    return enabled;
}

const char* const kNeeds[] = {"PLAYER_PED_ID", "GET_ENTITY_COORDS", "IS_ENTITY_DEAD", "IS_PED_SHOOTING",
                              "HAS_ENTITY_BEEN_DAMAGED_BY_ENTITY", "GET_CURRENT_PED_WEAPON", "DOES_ENTITY_EXIST"};
bool g_hasBone = false, g_hasClear = false, g_hasHead = false, g_hasGroup = false, g_hasCause = false, g_hasExpl = false,
     g_hasAnyPed = false, g_hasAnyObj = false, g_hasHealth = false;

// ---------------------------------------------------------------- the mod
struct Body {
    Ref ped{};
    bool dead = false;
    std::uint32_t deadMs = 0, seenMs = 0;
    int hits = 0, heads = 0, lastBone = -1;
};
std::vector<Body> g_bodies;
std::vector<Ref> g_buf(512);
std::uint32_t g_lastShotMs = 0, g_shotWeapon = 0;
int g_shots = 0, g_corpseHits = 0, g_corpseHitsOther = 0, g_headCalls = 0, g_deaths = 0;
std::uint32_t g_statMs = 0;

Body* Find(const Ref& p) {
    for (Body& b : g_bodies)
        if (Same(b.ped, p)) return &b;
    return nullptr;
}

void OnPlayerAppeared(const Ref& me) {
    Log("spieler da ped=%s", Id(me));
}

// every frame: IS_PED_SHOOTING only holds in the frame of the shot (polizei-hilft v0.2.2 finding)
void OnFrame(const Ref& me, std::uint32_t now) {
    if (!N::IS_PED_SHOOTING(me)) return;
    if (now - g_lastShotMs < 60) {
        g_lastShotMs = now;
        return;
    }
    g_lastShotMs = now;
    ++g_shots;
    g_shotWeapon = CurrentWeapon(me);
    Log("schuss waffe=%08X gruppe=%08X", g_shotWeapon, g_hasGroup ? N::GET_WEAPONTYPE_GROUP(g_shotWeapon) : 0u);
}

void OnTick(const Ref& me, std::uint32_t now) {
    const Vec3 mp = Pos(me);
    int n = shvi::world_get_all(SHVI_ENTITY_PED, g_buf.data(), static_cast<int>(g_buf.size()));
    if (n < 0) n = 0;
    if (n > static_cast<int>(g_buf.size())) n = static_cast<int>(g_buf.size());
    for (int i = 0; i < n; ++i) {
        const Ref p = g_buf[static_cast<std::size_t>(i)];
        if (!Valid(p) || Same(p, me)) continue;
        const Vec3 pp = Pos(p);
        const float d = Dist(pp, mp);
        if (d > g_radius) continue;
        const bool dead = N::IS_ENTITY_DEAD(p);
        Body* b = Find(p);
        if (!b) {
            if (!dead && !g_logLiving) continue;
            if (g_bodies.size() >= 400) continue;
            Body nb;
            nb.ped = p;
            nb.dead = dead;
            nb.deadMs = dead ? now : 0;
            g_bodies.push_back(nb);
            b = &g_bodies.back();
            if (dead) {  // already dead when first seen: its old damage record must not count as a new hit
                if (g_hasClear) N::CLEAR_ENTITY_LAST_DAMAGE_ENTITY(p);
                b->seenMs = now;
                continue;
            }
        }
        b->seenMs = now;
        if (!b->dead && dead) {  // just died
            b->dead = true;
            b->deadMs = now;
            ++g_deaths;
            bool ok = false;
            const int bone = g_hasBone ? LastBone(p, &ok) : -1;
            if (g_logLiving)
                Log("tod ped=%s dist=%.1f durch_spieler=%d knochen=%d (ok=%d) ursache=%08X schuss_vor_ms=%u waffe=%08X", Id(p), d,
                    N::HAS_ENTITY_BEEN_DAMAGED_BY_ENTITY(p, me, true, false) ? 1 : 0, bone, ok ? 1 : 0,
                    g_hasCause ? N::GET_PED_CAUSE_OF_DEATH(p) : 0u, now - g_lastShotMs, g_shotWeapon);
            if (g_hasClear) N::CLEAR_ENTITY_LAST_DAMAGE_ENTITY(p);  // from here on each new damage record is a hit on the corpse
            continue;
        }
        if (!dead) continue;
        // a corpse: did anything damage it since the last look?
        const bool byMe = N::HAS_ENTITY_BEEN_DAMAGED_BY_ENTITY(p, me, true, false);
        const bool byPed = !byMe && g_hasAnyPed && N::HAS_ENTITY_BEEN_DAMAGED_BY_ANY_PED(p);
        const bool byObj = !byMe && g_hasAnyObj && N::HAS_ENTITY_BEEN_DAMAGED_BY_ANY_OBJECT(p);
        if (!byMe && !byPed && !byObj) continue;
        bool ok = false;
        const int bone = g_hasBone ? LastBone(p, &ok) : -1;
        const bool expl = g_hasExpl && N::IS_EXPLOSION_IN_SPHERE(-1, pp, 8.0f);
        ++b->hits;
        if (byMe) ++g_corpseHits; else ++g_corpseHitsOther;
        const std::uint32_t w = (now - g_lastShotMs < 400) ? g_shotWeapon : CurrentWeapon(me);
        bool called = false;
        if (byMe && g_headOnCorpse && g_hasHead && b->heads == 0) {
            N::EXPLODE_PED_HEAD(p, w);
            ++b->heads;
            ++g_headCalls;
            called = true;
        }
        Log("leiche getroffen ped=%s tot_seit=%.1fs treffer_nr=%d von=%s knochen=%d (ok=%d, vorher %d) explosion_nah=%d dist=%.1f "
            "schuss_vor_ms=%u waffe=%08X gruppe=%08X hp=%d -> kopf_platzen=%s", Id(p), (now - b->deadMs) / 1000.0f, b->hits,
            byMe ? "spieler" : byPed ? "anderer_ped" : "objekt", bone, ok ? 1 : 0, b->lastBone, expl ? 1 : 0, d, now - g_lastShotMs, w,
            g_hasGroup ? N::GET_WEAPONTYPE_GROUP(w) : 0u, g_hasHealth ? N::GET_ENTITY_HEALTH(p) : -1,
            called ? "aufgerufen" : b->heads ? "schon_einmal" : !g_headOnCorpse ? "aus(ini)" : !byMe ? "nein(nicht_spieler)" : "native_fehlt");
        b->lastBone = bone;
        if (g_hasClear) N::CLEAR_ENTITY_LAST_DAMAGE_ENTITY(p);
    }
    for (std::size_t i = 0; i < g_bodies.size();) {  // forget peds that are gone or long out of range
        Body& b = g_bodies[i];
        if (now - b.seenMs > 5000 || !N::DOES_ENTITY_EXIST(b.ped)) {
            g_bodies.erase(g_bodies.begin() + static_cast<std::ptrdiff_t>(i));
        } else {
            ++i;
        }
    }
    if (now - g_statMs >= 60000) {
        g_statMs = now;
        Log("bilanz: schuesse=%d tode=%d leichen_treffer_spieler=%d leichen_treffer_andere=%d kopf_aufrufe=%d beobachtet=%d", g_shots,
            g_deaths, g_corpseHits, g_corpseHitsOther, g_headCalls, static_cast<int>(g_bodies.size()));
    }
}

void OnPlayerGone() {
    Log("kein spieler - zurueckgesetzt");
    g_bodies.clear();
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
    g_hasBone = shvi::native_exists("GET_PED_LAST_DAMAGE_BONE");
    g_hasClear = shvi::native_exists("CLEAR_ENTITY_LAST_DAMAGE_ENTITY");
    g_hasHead = shvi::native_exists("EXPLODE_PED_HEAD");
    g_hasGroup = shvi::native_exists("GET_WEAPONTYPE_GROUP");
    g_hasCause = shvi::native_exists("GET_PED_CAUSE_OF_DEATH");
    g_hasExpl = shvi::native_exists("IS_EXPLOSION_IN_SPHERE");
    g_hasAnyPed = shvi::native_exists("HAS_ENTITY_BEEN_DAMAGED_BY_ANY_PED");
    g_hasAnyObj = shvi::native_exists("HAS_ENTITY_BEEN_DAMAGED_BY_ANY_OBJECT");
    g_hasHealth = shvi::native_exists("GET_ENTITY_HEALTH");
    Log("gestartet (radius %.0f m, kopf_bei_leiche=%d, log_lebende=%d) natives: knochen=%d loeschen=%d kopf=%d gruppe=%d ursache=%d "
        "explosion=%d any_ped=%d any_obj=%d hp=%d", g_radius, g_headOnCorpse ? 1 : 0, g_logLiving ? 1 : 0, g_hasBone, g_hasClear, g_hasHead,
        g_hasGroup, g_hasCause, g_hasExpl, g_hasAnyPed, g_hasAnyObj, g_hasHealth);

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
        if (hadPed) {
            const Ref me = N::PLAYER_PED_ID();
            if (Valid(me)) OnFrame(me, NowMs());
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

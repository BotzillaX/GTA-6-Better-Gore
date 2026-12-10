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
// Test v0.1 (10.12.2026 20:05-20:13, log): 58 shots, 31 deaths, but 0 corpse hits - neither by player, ped nor object.
// So the damage record of a corpse never changes; EXPLODE_PED_HEAD was never called. v0.2 therefore:
//   * finds "shot at a corpse" WITHOUT the damage system: on the shot frame, the camera ray (GET_GAMEPLAY_CAM_COORD /
//     GET_GAMEPLAY_CAM_ROT(2), forward = (-sin yaw cos pitch, cos yaw cos pitch, sin pitch): trainer.hpp:819-831, in game)
//     passing close to a corpse; and IS_PLAYER_FREE_AIMING_AT_ENTITY(GET_PLAYER_INDEX(), corpse) (index as trainer.hpp:786,
//     native SDK :21550 corroborated) is logged next to it as a second opinion;
//   * logs per corpse GET_ENTITY_CAN_BE_DAMAGED (trainer.hpp:2399, in game) and health at death and on every change -
//     [Vermutung] the game makes corpses undamageable;
//   * GET_PED_BONE_COORDS(ped, 31086) - 31086 is SKEL_Head in GTA V [Vermutung for VI]; logged against the body position.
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
bool g_testLiving = true;   // ini gegenprobe_lebende (v0.3 control test)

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
             "# log_lebende=1: auch Treffer/Tod lebender Peds loggen (Knochen beim Kopfschuss lernen)\nlog_lebende=1\n"
             "# gegenprobe_lebende=1: Schuss auf einen LEBENDEN, auf den gezielt wird, laesst einmal seinen Kopf platzen (Labor)\n"
             "gegenprobe_lebende=1\n";
        return kDefaultEnabled;
    }
    bool enabled = kDefaultEnabled;
    std::string line;
    while (std::getline(f, line)) {
        if (line.rfind("enabled=", 0) == 0) enabled = line.substr(8, 1) != "0";
        else if (line.rfind("kopf_bei_leiche=", 0) == 0) g_headOnCorpse = line.substr(16, 1) != "0";
        else if (line.rfind("radius=", 0) == 0) g_radius = static_cast<float>(std::atof(line.c_str() + 7));
        else if (line.rfind("log_lebende=", 0) == 0) g_logLiving = line.substr(12, 1) != "0";
        else if (line.rfind("gegenprobe_lebende=", 0) == 0) g_testLiving = line.substr(19, 1) != "0";
    }
    if (g_radius < 5.0f || g_radius > 200.0f) g_radius = 60.0f;
    return enabled;
}

const char* const kNeeds[] = {"PLAYER_PED_ID", "GET_ENTITY_COORDS", "IS_ENTITY_DEAD", "IS_PED_SHOOTING",
                              "HAS_ENTITY_BEEN_DAMAGED_BY_ENTITY", "GET_CURRENT_PED_WEAPON", "DOES_ENTITY_EXIST"};
bool g_hasBone = false, g_hasClear = false, g_hasHead = false, g_hasGroup = false, g_hasCause = false, g_hasExpl = false,
     g_hasAnyPed = false, g_hasAnyObj = false, g_hasHealth = false, g_hasCam = false, g_hasAim = false, g_hasCanDmg = false,
     g_hasBoneCo = false;
constexpr int kHeadBone = 31086;  // SKEL_Head (GTA V) [Vermutung for VI]
constexpr float kRayBody = 1.0f;  // camera ray this close to the body position counts as "shot at the corpse"

// ---------------------------------------------------------------- the mod
struct Body {
    Ref ped{};
    bool dead = false;
    std::uint32_t deadMs = 0, seenMs = 0;
    int hits = 0, heads = 0, lastBone = -1;
    int hp = -999, canDmg = -1;  // last logged state of the corpse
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

float RayDist(const Vec3& o, const Vec3& f, const Vec3& p, float* along) {  // distance of p from the ray o + t*f (|f| = 1)
    const float vx = p.x - o.x, vy = p.y - o.y, vz = p.z - o.z;
    const float t = vx * f.x + vy * f.y + vz * f.z;
    *along = t;
    const float cx = vx - t * f.x, cy = vy - t * f.y, cz = vz - t * f.z;
    return std::sqrt(cx * cx + cy * cy + cz * cz);
}

// on the shot frame: which corpse lies on the camera ray? (the damage system reports nothing for corpses - test v0.1)
void ShotAtCorpses(std::uint32_t now) {
    if (!g_hasCam) return;
    const Vec3 o = N::GET_GAMEPLAY_CAM_COORD();
    const Vec3 r = N::GET_GAMEPLAY_CAM_ROT(2);
    constexpr float kDeg = 3.14159265f / 180.0f;
    const float yaw = r.z * kDeg, pitch = r.x * kDeg;
    Vec3 f = o;
    f.x = -std::sin(yaw) * std::cos(pitch);
    f.y = std::cos(yaw) * std::cos(pitch);
    f.z = std::sin(pitch);
    const std::int32_t pidx = g_hasAim ? N::GET_PLAYER_INDEX() : -1;
    Body* best = nullptr;
    float bestT = 1e9f, bestBody = 0, bestHead = 0, bestHeadOff = -1;
    bool bestAim = false;
    for (Body& b : g_bodies) {
        if (!b.dead || !N::DOES_ENTITY_EXIST(b.ped)) continue;
        const Vec3 pos = Pos(b.ped);
        float t = 0, th = 0;
        const float dBody = RayDist(o, f, pos, &t);
        float dHead = 99.0f, headOff = -1.0f;
        if (g_hasBoneCo) {
            Vec3 zero = o;
            zero.x = zero.y = zero.z = 0.0f;
            const Vec3 h = N::GET_PED_BONE_COORDS(b.ped, kHeadBone, zero);
            dHead = RayDist(o, f, h, &th);
            headOff = Dist(h, pos);
        }
        const bool aim = g_hasAim && N::IS_PLAYER_FREE_AIMING_AT_ENTITY(pidx, b.ped);
        if (t < 0.0f || t > 80.0f) continue;
        if (!(dBody < kRayBody || dHead < 0.6f || aim)) continue;
        if (t < bestT) best = &b, bestT = t, bestBody = dBody, bestHead = dHead, bestHeadOff = headOff, bestAim = aim;
    }
    if (!best) return;
    const Ref p = best->ped;
    ++best->hits;
    ++g_corpseHits;
    bool called = false;
    if (g_headOnCorpse && g_hasHead && best->heads == 0) {
        N::EXPLODE_PED_HEAD(p, g_shotWeapon);
        ++best->heads;
        ++g_headCalls;
        called = true;
    }
    Log("schuss auf leiche ped=%s abstand=%.1f strahl_koerper=%.2f strahl_kopf=%.2f kopf_ab_koerper=%.2f zielt=%d tot_seit=%.1fs "
        "treffer_nr=%d kann_schaden=%d hp=%d -> kopf_platzen=%s", Id(p), bestT, bestBody, bestHead, bestHeadOff, bestAim ? 1 : 0,
        (now - best->deadMs) / 1000.0f, best->hits, g_hasCanDmg ? (N::GET_ENTITY_CAN_BE_DAMAGED(p) ? 1 : 0) : -1,
        g_hasHealth ? N::GET_ENTITY_HEALTH(p) : -1,
        called ? "aufgerufen" : best->heads ? "schon_einmal" : !g_headOnCorpse ? "aus(ini)" : "native_fehlt");
}

// v0.3 control test (ini gegenprobe_lebende=1): does EXPLODE_PED_HEAD work on a LIVING ped at all?
// Test v0.2 (20:19): on a corpse 4.8 s dead the call did nothing visible. Target = IS_PLAYER_FREE_AIMING_AT_ENTITY
// (v0.2: recognised 5 of 5 shots at a corpse). Once per ped; Kevin shoots a leg with a pistol, the head must not burst by itself.
void ShotAtLiving(std::uint32_t now) {
    if (!g_testLiving || !g_hasAim || !g_hasHead) return;
    const std::int32_t pidx = N::GET_PLAYER_INDEX();
    for (Body& b : g_bodies) {
        if (b.dead || b.heads > 0 || !N::DOES_ENTITY_EXIST(b.ped)) continue;
        if (N::IS_ENTITY_DEAD(b.ped) || !N::IS_PLAYER_FREE_AIMING_AT_ENTITY(pidx, b.ped)) continue;
        const int hpBefore = g_hasHealth ? N::GET_ENTITY_HEALTH(b.ped) : -1;
        N::EXPLODE_PED_HEAD(b.ped, g_shotWeapon);
        ++b.heads;
        ++g_headCalls;
        Log("gegenprobe lebend ped=%s hp_vorher=%d hp_nachher=%d tot_nachher=%d waffe=%08X -> kopf_platzen=aufgerufen", Id(b.ped), hpBefore,
            g_hasHealth ? N::GET_ENTITY_HEALTH(b.ped) : -1, N::IS_ENTITY_DEAD(b.ped) ? 1 : 0, g_shotWeapon);
        (void)now;
        return;  // one ped per shot
    }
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
    ShotAtCorpses(now);
    ShotAtLiving(now);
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
            b->hp = g_hasHealth ? N::GET_ENTITY_HEALTH(p) : -1;
            b->canDmg = g_hasCanDmg ? (N::GET_ENTITY_CAN_BE_DAMAGED(p) ? 1 : 0) : -1;
            if (g_logLiving)
                Log("tod ped=%s dist=%.1f durch_spieler=%d knochen=%d (ok=%d) ursache=%08X schuss_vor_ms=%u waffe=%08X kann_schaden=%d hp=%d",
                    Id(p), d, N::HAS_ENTITY_BEEN_DAMAGED_BY_ENTITY(p, me, true, false) ? 1 : 0, bone, ok ? 1 : 0,
                    g_hasCause ? N::GET_PED_CAUSE_OF_DEATH(p) : 0u, now - g_lastShotMs, g_shotWeapon, b->canDmg, b->hp);
            if (g_hasClear) N::CLEAR_ENTITY_LAST_DAMAGE_ENTITY(p);  // from here on each new damage record is a hit on the corpse
            continue;
        }
        if (!dead) continue;
        {  // corpse state: does the game switch damage off, or does health still move?
            const int hp = g_hasHealth ? N::GET_ENTITY_HEALTH(p) : -1;
            const int cd = g_hasCanDmg ? (N::GET_ENTITY_CAN_BE_DAMAGED(p) ? 1 : 0) : -1;
            if (b->hp != -999 && (hp != b->hp || cd != b->canDmg))
                Log("leiche zustand ped=%s tot_seit=%.1fs hp %d->%d kann_schaden %d->%d schuss_vor_ms=%u", Id(p), (now - b->deadMs) / 1000.0f,
                    b->hp, hp, b->canDmg, cd, now - g_lastShotMs);
            b->hp = hp;
            b->canDmg = cd;
        }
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
    g_hasCam = shvi::native_exists("GET_GAMEPLAY_CAM_COORD") && shvi::native_exists("GET_GAMEPLAY_CAM_ROT");
    g_hasAim = shvi::native_exists("IS_PLAYER_FREE_AIMING_AT_ENTITY") && shvi::native_exists("GET_PLAYER_INDEX");
    g_hasCanDmg = shvi::native_exists("GET_ENTITY_CAN_BE_DAMAGED");
    g_hasBoneCo = shvi::native_exists("GET_PED_BONE_COORDS");
    Log("gestartet (radius %.0f m, kopf_bei_leiche=%d, log_lebende=%d) natives: knochen=%d loeschen=%d kopf=%d gruppe=%d ursache=%d "
        "explosion=%d any_ped=%d any_obj=%d hp=%d kamera=%d zielen=%d kann_schaden=%d knochen_pos=%d", g_radius, g_headOnCorpse ? 1 : 0,
        g_logLiving ? 1 : 0, g_hasBone, g_hasClear, g_hasHead, g_hasGroup, g_hasCause, g_hasExpl, g_hasAnyPed, g_hasAnyObj, g_hasHealth,
        g_hasCam, g_hasAim, g_hasCanDmg, g_hasBoneCo);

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

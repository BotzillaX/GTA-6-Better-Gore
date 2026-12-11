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
//   v0.8 (Kevin: grenade 1 m away often did nothing): explosion tables get their stage limits x3 (explosion_reichweite;
//   the limit is the distance in m to the blast centre, 6. Lesung) and chances x2 (explosion_chance), gain x8.
//   v0.9 vehicles: run-over limbs come from the game's own vehicle roll in the gore decision (p 0.25 .. 0.95 by impact,
//   6. Lesung). The mod makes that roll 3x easier (ini fahrzeug_x3). The v0.8 idea (lend vehicles a gore table) did
//   nothing in the game (log 22:13-22:15) and is gone.
//   v0.10 vehicles (Kevin 11.12.2026: ~80 km/h sometimes tears a leg off, sometimes nothing; wish: a deadly impact from
//   about 60 km/h should practically always take a limb; bullets and blasts unchanged). Two findings in the machine code:
//   (1) the game's vehicle chance is 0 unless the ped was ALREADY in state 3-6 (on the ground) when hit (7. Lesung) -
//       ini fahrzeug_immer drops that one condition (1 byte);
//   (2) the chance itself is 0.25 when everything else passes (0.5 .. 0.95 only for info+0x324 > 35, which the collision
//       path builds as 0), so the x3 roll of v0.9 gives 76 % - ini fahrzeug_wurf=voll lets the roll read the game's
//       1e-6 constant instead (roll 0 .. 0.033 < 0.25: always). See "vehicle limb roll" / "vehicle chance" below.
//   v0.11 vehicles (Kevin's test 11.12.2026 14:37-14:38: v0.10 on, NPCs hit at up to ~340 km/h, 4 deaths, not one limb;
//   Kevin's decision: go after the second lock). 9. Lesung: collisions have their OWN tear, outside the gore decision
//   v0.9/v0.10 changed. The collision handler prepares it at the first impact, but the order worker 0x144BC489D throws it
//   away unless the ped was already in state 5/6 (dying/dead) when hit. ini fahrzeug_aufprall drops that one condition
//   (1 byte, mask 02 -> 12). ini messung_fahrzeug logs per death the player speed, the ped state before the hit and
//   whether the game prepared a tear (comp+0xA60) - one run shows which of the two locks it was. See
//   "the collision's own limb tear" and "vehicle lab" below.
//   v0.12 vehicles (Kevin's test 11.12.2026 15:05-15:08, v0.11 on: 10 tears prepared at ~340 km/h, 4 deaths, no limb off,
//   twice bones sticking out of a body part). 10. Lesung: the collision picks WHICH piece to tear by a roll of its own
//   (0x14382AF4B): 20 % the whole limb (0x141A99A80 mode 1, pieces 0xF..0x16 - the same mode the gore decision uses for
//   its vehicle roll, 0x1426D8506, which gave Kevin "a whole leg off" with v0.9.1), 80 % only the hit section (pieces
//   3..14), then shifted along the limb by a second roll (0x145ECB060 -> 0x145874BB0). ini fahrzeug_ganzes_glied=immer
//   lets that compare read the game's 1.0 instead of 0.2 (one disp32, like fahrzeug_wurf), =halb reads 0.5.
//   The vehicle lab now also reads the ped's "missing parts" mask (D+0x180, written by 0x145CEEFC0 at the end of
//   0x1433A8E00) and logs per prepared tear which pieces were really applied. See "whole limb on impact" below.
//   v0.13 (Kevin 11.12.2026 15:30: a corpse needs more than 10 grenades until all limbs are off, wish: 2-3; and the
//   v0.12 run 15:27 booked "whole limb" bits 17/19/21 while Kevin saw all limbs on 2 of 3 NPCs). No new byte patch in
//   the game code - measurement plus proposal A of recherche-explosion.md:
//   (1) explosion lab (ini messung_explosion): per blast and per ped/corpse within 12 m one line "explosion-teile ..."
//       with the bone the patch held, the missing-parts mask before/after, limb counter 4 before/after.
//   (2) aimed blast bone (ini explosion_gezielt) [eigene Loesung]: the bone at the existing patch 0x144BBDA14 no longer
//       changes by a 100-ms clock (the random pick often aimed at a limb that was already gone: about 20 blasts per
//       corpse by calculation, 11. Lesung). It stays fixed until a blast was seen and evaluated, then moves on round
//       robin over thigh L/R, upper arm L/R. See "aimed blast bone" below for the blocks and what is NOT assumed.
//   (3) impact lab extended (recherche-aufprall-anzeige.md point 5): piece numbers, class abschnitt/glied, the ped's
//       entry in the gore keeper [0x14AB56D88] (bone count, part mask), distance player-ped.
//   v0.14 (Kevin 11.12.2026 after the v0.13 run 16:15-16:22: 13 grenades on one corpse, 6 without effect, the pieces
//   that came off belonged to the part the blast really hit, not to our bone; decision "Weg 2": a code cave for blasts
//   only, and it has to work). 12. Lesung (recherche-explosion.md) before building:
//   (1) the gore decision reaches 0x1426D8B14 whenever the roll is won and 0x144E72540(ped) is false - also when the hit
//       part was the torso and nothing came off. There the game adds the limb bits of H+0xA (always 0 for blasts) to the
//       piece mask R+0x60 (R = rsp+0xE0) with 0x141B77B50 = `or [R+0x60], 1 << n`.
//   (2) pieces 3/6/9/12 are the FAR end of each limb (hand / foot), 4/7/10/13 the middle, 5/8/11/14 the piece next to
//       the body: 0x1426D8D8A-0x1426D9733 maps "only bit 3" to SKEL_L_HAND, bit 4 to skel_l_forearm, "only bit 6" to
//       SKEL_R_HAND, bit 7 to skel_r_forearm, "only bit 9" to skel_l_foot, bit 10 to skel_l_calf. So proposal C as written
//       (`or sil, byte`) would only take hands and feet. The cave therefore ORs a 64-bit mask straight into R+0x60 - the
//       inline form of the game's own 0x141B77B50 - with all three pieces of each chosen limb (ini explosion_glied_teile).
//   (3) after the block the game cuts the mask by weapon class (0x1426D8B9B-0x1426D8BDD): blast-class weapons whose
//       weapon data lacks flag 0x40 at +0x16E lose pieces 5/8/11/14 (`and 0xFFFFB6DF`). That fits v0.9 / v0.13 (thigh /
//       upper arm bone: nothing came off). ini explosion_ansatz turns that one mask into "keep all" (imm32, like the
//       other value patches). The table dump prints the flag per weapon variant (glied_ansatz=).
//   See "limb cave for blasts" below. [eigene Loesung]
//   v0.15 (Kevin 11.12.2026: grenades are solved with v0.14 - "funktioniert eindeutig"; open: ramming. Split run
//   17:04-17:14 with fahrzeug_immer=0 / fahrzeug_x3=0: the open fractures still come, never a limb off, also at 337 km/h).
//   13. Lesung (recherche-quetsch-stufen.md): the crush function 0x142D8AEE0 keeps a value per contact entry that grows
//   only while a WHEEL of a vehicle lies on the body part from above; fracture stage at 10.0 (mode 1), tear stage at
//   80 / 100 / 220 / 350 by body part (0x141A10520, mode 0 = the hit piece). A bumper hit never makes it grow. Which
//   of the game's mode-1 callers sets the fractures when ramming (fracture stage 0x142D8BE37 or the gore decision's
//   vehicle roll 0x1426D8506) could not be decided from the code -> NO new change to the game code in this version.
//   (1) vehicle lab reads the crush entries of every ped nearby (line "quetsch ..."), logs every new piece bit with
//       the traces seen right before it (line "teile-neu ... spur=..."), and no longer counts the crush function's
//       stamp reset (comp+0xA60 = now - 500, 0x142D8CD1C) as a prepared tear (line "quetsch-ruecksetzer").
//   (2) defaults back to the game's original for everything the runs showed to do nothing for ramming:
//       fahrzeug_x3, fahrzeug_immer, fahrzeug_ganzes_glied, fahrzeug_aufprall = 0. The switches stay.
//   v0.16 (Kevin 11.12.2026 after the v0.15 run 17:36-17:41: ramming = the vehicle roll of the gore decision, 7 new
//   fracture bits without any crush trace; decision "Weg H": a code cave at that roll, fast ramming shall visibly take
//   a whole limb, fractures shall still happen ("beides"), bullets unchanged). 14. / 15. Lesung
//   (recherche-quetsch-stufen.md):
//   (1) the roll (0x1426D8506 mode 1, side branch 0x1426D86DB) only sets fracture pieces 0xF..0x16; a section piece
//       set there would be cut by the weapon-class cut 0x1426D8B90-0x1426D8BDD (only 3/6/9/12 survive for a non-blast
//       weapon) -> the cave sits BEHIND the cut (v0.16.1: right at the joining point), where every way through the function joins again
//       (0x1426D8BE2) before the mask goes to 0x1433A8E00 (the very call the grenade pieces of v0.14 take).
//   (2) it recognises the vehicle roll by what only that roll leaves: a fracture bit in the mask R+0x60, and the
//       impact "weapon" hash in [E+0x7C] (the game's own test 0x1426E0055). Then it ORs the three section pieces of
//       the limb the fracture bit belongs to into the mask and drops the fracture bits (0xF/0x10 -> 3,4,5; 0x11/0x12
//       -> 6,7,8; 0x13/0x14 -> 9,10,11; 0x15/0x16 -> 12,13,14: the same pairs share one ped tag in 0x1433A9730).
//   (3) ini fahrzeug_wurf_glied=halb lets every second event stay a fracture (counter in the cave);
//       fahrzeug_abriss_ab_kmh: the cave acts only while the plugin's "armed" byte is set = the player's vehicle was
//       faster than that within the last 2 s. Below it everything stays the game's fracture.
//   (4) measurement: "teile-neu" also for the first bits of a ped whose mask was not readable before, keeper bones
//       before/after in that line, the cave's counters in "bilanz-fahrzeug".
//   See "whole limb on the vehicle roll" below. [eigene Loesung]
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
//   Vehicle lab v0.11 (ini messung_fahrzeug=1, read only):
//     GET_VEHICLE_PED_IS_USING(ped, false), GET_ENTITY_SPEED       - gta6-mods verworfen\polizei-hilft polizei_hilft.cpp:271,
//         684 (used there, natives checked with native_exists); SDK natives_full.hpp:4279 / 15455
//     impact component, comp+0xA60, game ms, ped state table       - game routines 0x1450F21C0, 0x14382AFD4, 0x144DC06C0,
//         0x144E23950 (recherche-sperre.md "9. Lesung"), rebuilt with ReadProcessMemory like the limb lab
//     missing-parts mask D+0x180 (v0.12)                           - game routines 0x144DB7B80 / 0x141328020 / 0x145CEEFC0
//         (recherche-sperre.md "10. Lesung"), rebuilt with ReadProcessMemory
//   Explosion lab + aimed blast bone v0.13 (ini messung_explosion / explosion_gezielt) [eigene Loesung], blocks:
//     blast seen = rising edge of IS_EXPLOSION_IN_SPHERE(-1, ...)  - limb lab v0.6 (in game 10.12. 21:47: ~20 blasts logged)
//     distance ped-blast = smallest test sphere around the ped      - same native, radii 1/2/3/5/8/12 m (a step, not exact)
//     missing-parts mask D+0x180 (PartsMask)                        - v0.12, in game 11.12. 15:27 (teile=0x2A0000 ...)
//     limb counter 4 = C+0x128 (LimbBlock)                          - v0.6, in game (every blast +400 on index 4)
//     bone write at 0x144BBDA14 (InterlockedExchange)               - v0.7, in game (Kevin 10.12. 21:57 "daneben geht gut")
//     one piece per blast and ped, "still on?" check per piece      - recherche-explosion.md (11. Lesung): 0x1426D8AAB,
//         0x1433A8D00, 0x1433A9730 (0x1433A9A93-0x1433A9B3E)
//     NOT assumed: which piece number a bone gives (runtime data, 11. Lesung "Vermutung"). The pick is round robin; a
//     bone is skipped only after the lab itself saw twice that this bone added exactly this one piece bit.
//   Limb cave for blasts v0.14 (ini explosion_mehrere_glieder / explosion_ansatz) [eigene Loesung], blocks:
//     memory within +-2 GB of the patch: VirtualQuery walk + VirtualAlloc - shvi src/core/trampoline.cpp:32-58 (GPL-3.0-
//         or-later, commit bfb9a3e; shvi hooks the game with it under larp)
//     5-byte jmp rel32 + NOPs, original instructions first in the cave, jump back behind them - MinHook src/hook.c /
//         trampoline.c (TsudaKageyu/minhook, BSD-2-Clause), same layout
//     other threads stopped while the 9 bytes are written, retry while one of them is inside the range - MinHook
//         src/hook.c Freeze / ProcessThreadIPs (pattern only, no code copied)
//     "is this a blast": mov ecx,[r14+0x78]; mov edx,[r14+0x7C]; xor r8d,r8d; xor r9d,r9d; call 0x1452F70D0; cmp eax,7
//         - the game's own sequence at 0x141700F81-0x141700F92; the call target is taken from that very call
//     add pieces: or qword [rsp+0x140], mask - what the game's 0x141B77B50 does (0x1426D8B23-0x1426D8B30)
//     VirtualProtect -> write -> restore + FlushInstructionCache - as for every other patch of this mod
//   Limb cave at the vehicle roll v0.16 (ini fahrzeug_wurf_glied / fahrzeug_abriss_ab_kmh) [eigene Loesung], blocks:
//     memory within +-2 GB, jmp rel32 + NOPs, threads stopped while writing, restore on unload - the v0.14 cave above
//         (shvi trampoline.cpp, MinHook layout / Freeze pattern), in game since 11.12.2026 ("funktioniert eindeutig")
//     site since v0.16.1: 0x1426D8BE2 `mov eax,[rip+x]` (6 bytes; the cave runs it as mov rax,imm64 ; mov eax,[rax]
//         and uses rax + flags only) - 16. Lesung. v0.16.0 never went in: it sat on the gs: instruction behind it, which
//         the emulator replaces in the loaded image (the lines below describe that first site)
//     site 0x1426D8BE8 `mov rcx, gs:[0x58]` (9 bytes, one instruction, nothing RIP-relative, no jump target inside;
//         rcx is written by that very instruction, the flags are set anew at 0x1426D8BF5) - 15. Lesung
//     "vehicle roll ran": fracture bits 0xF..0x16 in R+0x60 - set in this function only by 0x1426D8506 (mode 1) and
//         0x1426D86DB (0x13 / 0x15), both behind the won vehicle roll (all callers of 0x1433A8D00 / 0x141B77B50 read)
//     impact weapon: cmp [E+0x7C] with CEF2385B / 2335D2E1 / 4C9EF866 - the game's own test 0x1426E0055-0x1426E0071
//         (its 0x140019DA0 only copies the hash); E = [rsp+0x48] (0x1426D7D93, one writer)
//     add pieces: or qword [rsp+0x140], mask - the inline form of the game's 0x141B77B50, as in the v0.14 cave
//     limb of a fracture piece: tag pairs in 0x1433A9730 (0x1433A996D-0x1433A9A37) and the bone tests
//         0x1426D8D6D-0x1426D9733 (12. Lesung)
//     ped of the decision: [rsp+0x58] (0x1426D7FAE, one writer; the game reloads r13 from it at 0x1426D8CD9 and reads
//         the id at +0x9C) = shvi entity_ptr - the player's own ped is skipped like in the v0.14 cave
//     speed: GET_VEHICLE_PED_IS_USING + GET_ENTITY_SPEED, highest value of the last 2 s - the vehicle lab (v0.11)
//   Impact lab v0.13 (read only):
//     gore keeper V = [0x14AB56D88], entries [V+0x10], count u16 [V+0x18], 0x38 bytes each: +0 ped pointer, +0xC bone
//         count (u32), +0x10 bone list, +0x28 part mask (u64)       - recherche-aufprall-anzeige.md (11. Lesung): read
//         sites 0x14582EA17 / 0x144BC49B2, search 0x140456DE0, use 0x1433A9A9D-0x1433A9B1E (checked again 11.12.2026);
//         key = the ped object whose +0x9C is the id (0x1433A9741), i.e. shvi entity_ptr
//     impact comp +0x10 bit 0x40, +0x4F0                            - same Lesung (0x1433AA58A / 0x1433AA592)
//   Crush lab v0.15 (read only):
//     contact entries of the crush function: list [comp+0xA70], block count u32 [comp+0xA68] & 0x0FFFFFFF, block =
//         16 control bytes (0x80 = free) + 16 entries of 0x40 bytes; entry +0 body part number, +0x30 f32, +0x34 f32
//         value, +0x38 u8 fracture mark                              - recherche-quetsch-stufen.md (13. Lesung): game code
//         0x142D8B4AB-0x142D8B4FE (walk), 0x142D8B428-0x142D8B44B (new entry), 0x142D8BDDD-0x142D8BE4D (stages);
//         rebuilt with ReadProcessMemory like the keeper read of v0.13
//     stamp reset: comp+0xA60 = now - 500 at 0x142D8CD1C              - same Lesung / 12. Lesung (three writers)
//   [Vermutung] marked in the code: the meaning of order+0x568 bit 4 (second way into the tear) is not known; that the
//   bones Kevin saw are the 80 % "hit section" branch is not proven (v0.12 lab shows it, see "whole limb on impact");
//   the piece numbers used for "glied_vorher_dran" before the lab has learned them (thigh L/R = 9/12, upper arm L/R =
//   3/6) are only printed, never used for a decision; pieces 0xF..0x16 may be "limb broken", not "limb off" (v0.12 run).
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
#include <initializer_list>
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
    bool carX3 = true;          // fahrzeug_x3: change the game's vehicle limb roll at all (0 = game original; default on again since v0.16)
    bool carFull = true;        // fahrzeug_wurf: voll = roll always won (x30.5), 3 = x3.05 like v0.9
    bool carAlways = false;     // fahrzeug_immer: vehicle chance also for peds still standing when hit (default off since v0.15)
    bool carImpact = false;     // fahrzeug_aufprall: the collision's own limb tear also for peds still standing (v0.11; default off since v0.15)
    bool carLab = true;         // messung_fahrzeug: one line per impact tear / death with speed + state (needs log=1)
    int carWhole = 0;           // fahrzeug_ganzes_glied: 2 = immer (1.0), 1 = halb (0.5), 0 = game original (0.2) (v0.12; default 0 since v0.15)
    float bulletFactor = 1.0f;  // gore_kugeln: gore counter gain of all other guns (1 = game original)
    bool dumpTables = true;     // tabellen_log: write every gore table into the log once
    bool openTopBoom = true;    // obergrenze_offen_explosion: top stage of explosion tables has no damage limit
    bool openTopGun = false;    // obergrenze_offen_kugeln: same for gun tables
    bool blastLimbs = true;     // explosion_glieder: blasts that miss the body hit an arm/leg instead of the body root
    bool wholeLimbs = false;    // explosion_ganze_glieder: only thigh / upper arm (whole limb) instead of calf / forearm too
    bool limbLab = false;       // messung_glieder: log the limb counters of peds nearby (lab v0.6, needs log=1)
    bool blastAimed = false;    // explosion_gezielt: blast bone fixed until a blast was seen, then round robin (v0.13); 0 = 100-ms clock
    int caveLimbs = -1;         // explosion_mehrere_glieder: -1 = wechsel (0x05 / 0x0A in turn), 0 = off, 1..15 = limb bits (v0.14)
    bool caveAllPieces = true;  // explosion_glied_teile: alle = all three pieces of a limb, ansatz = only the piece next to the body
    bool blastAttach = true;    // explosion_ansatz: blast-class weapons may tear the pieces next to the body (5/8/11/14) (v0.14)
    bool blastLab = true;       // messung_explosion: one line per blast and ped nearby (v0.13, needs log=1)
    int rollLimb = 2;           // fahrzeug_wurf_glied: 0 = game original, 1 = always the whole limb, 2 = halb (every second event stays a fracture) (v0.16)
    int rollKmh = 60;           // fahrzeug_abriss_ab_kmh: the cave acts only above this player-vehicle speed, 0 = no limit (v0.16)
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
             "# Fahrzeuge (Rammen), v0.16: beim Rammen wuerfelt das Spiel je Treffer an einem NPC am Boden (Chance 25 %) und\n"
             "# setzt dann nur einen offenen Bruch. fahrzeug_wurf_glied macht aus diesem Bruch ein ganzes Glied ab:\n"
             "# halb = jedes zweite Ereignis bleibt ein Bruch (Standard, \"beides\"), 1 = immer ganzes Glied, 0 = Original.\n"
             "fahrzeug_wurf_glied=halb\n"
             "# fahrzeug_abriss_ab_kmh: das Glied geht nur ab, wenn das eigene Fahrzeug in den letzten 2 Sekunden schneller\n"
             "# war als dieser Wert. Darunter bleibt es beim Bruch wie im Original. 0 = keine Tempo-Grenze.\n"
             "fahrzeug_abriss_ab_kmh=60\n"
             "# fahrzeug_x3=1: der Wurf des Spiels wird leichter gemacht (siehe fahrzeug_wurf). 0 = Wurf wie im Original\n"
             "# (Chance 25 % je Treffer). Preis von 1: auch unter der Tempo-Grenze gibt es dann bei jedem solchen Treffer\n"
             "# einen Bruch statt nur bei jedem vierten.\n"
             "fahrzeug_x3=1\n"
             "# fahrzeug_wurf=voll: der Wurf gelingt immer (100 %), =3: dreimal so leicht wie im Original (76 %).\n"
             "# Gilt nur, wenn fahrzeug_x3=1.\n"
             "fahrzeug_wurf=voll\n"
             "# fahrzeug_immer=1: der Wurf gilt auch, wenn der NPC beim Aufprall noch steht oder laeuft (Anfahren).\n"
             "# 0 = wie im Original: nur wenn er schon am Boden liegt (beim Rammen ist er das nach dem ersten Kontakt).\n"
             "fahrzeug_immer=0\n"
             "# Die naechsten zwei Schalter (v0.11 / v0.12) haben beim Rammen nie ein Glied abgetrennt und stehen auf 0.\n"
             "# fahrzeug_aufprall=1: der Abriss, den das Spiel beim Zusammenstoss selbst vorbereitet, wird auch ausgefuehrt,\n"
             "# wenn der NPC beim Aufprall noch steht oder laeuft (v0.11). 0 = wie im Original: nur wenn er schon am Boden liegt.\n"
             "fahrzeug_aufprall=0\n"
             "# fahrzeug_ganzes_glied: was der Aufprall-Abriss abtrennt. immer = immer das ganze Glied (v0.12),\n"
             "# halb = halbe-halbe ganzes Glied / nur das getroffene Stueck, 0 = wie im Original (20 % ganzes Glied)\n"
             "fahrzeug_ganzes_glied=0\n"
             "# messung_fahrzeug=1: Fahrzeug-Messung ins shvi.log (braucht log=1): je Tod, je vorbereitetem Aufprall-Abriss,\n"
             "# je Quetsch-Kontakt (Rad auf dem Koerperteil: Wert, Bruch-Merker) und je neu fehlendem Stueck eine Zeile (v0.15)\n"
             "messung_fahrzeug=1\n"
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
             "# explosion_ganze_glieder=1: nur Oberschenkel/Oberarm (ganzes Glied ab), 0 = auch Unterschenkel/Unterarm\n"
             "explosion_ganze_glieder=0\n"
             "# explosion_gezielt=1: der Knochen wechselt nicht mehr alle 100 ms per Zufall, sondern bleibt stehen, bis eine\n"
             "# Explosion gesehen wurde, und geht dann reihum weiter: Oberschenkel links/rechts, Oberarm links/rechts (v0.13).\n"
             "# Nie nur Unterschenkel/Unterarm. 0 = Zufall per Uhr (Standard seit v0.14: die Hoehle trennt die Glieder)\n"
             "explosion_gezielt=0\n"
             "# explosion_mehrere_glieder: wie viele Glieder eine Explosion zusaetzlich abtrennt (v0.14, Code-Hoehle, nur\n"
             "# Explosionen). wechsel = abwechselnd linker Arm + linkes Bein (5) und rechter Arm + rechtes Bein (10): zwei\n"
             "# Granaten fuer alle vier. 15 = alle vier bei jeder Explosion. Sonst Bitmaske 1..15: 1 linker Arm, 2 rechter Arm,\n"
             "# 4 linkes Bein, 8 rechtes Bein. 0 = aus (Original)\n"
             "explosion_mehrere_glieder=wechsel\n"
             "# explosion_glied_teile: alle = Hand + Unterarm + Oberarm bzw. Fuss + Unterschenkel + Oberschenkel (Standard),\n"
             "# ansatz = nur das Stueck am Rumpf (das Glied bleibt in einem Stueck)\n"
             "explosion_glied_teile=alle\n"
             "# explosion_ansatz=1: Explosionen duerfen auch die Stuecke am Rumpf abtrennen (Oberarm/Oberschenkel). Im Original\n"
             "# streicht das Spiel sie fuer Explosions-Waffen ohne Sonder-Kennzeichen. 0 = wie im Original\n"
             "explosion_ansatz=1\n"
             "# messung_explosion=1: je Explosion und je NPC/Leiche im Umkreis von 12 m eine Zeile ins shvi.log (braucht log=1)\n"
             "messung_explosion=1\n"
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
        else if (line.rfind("fahrzeug_x3=", 0) == 0) g_set.carX3 = line.substr(12, 1) != "0";
        else if (line.rfind("fahrzeug_wurf=", 0) == 0) g_set.carFull = line.substr(14, 1) != "3";  // "3" or "voll"
        else if (line.rfind("fahrzeug_immer=", 0) == 0) g_set.carAlways = line.substr(15, 1) != "0";
        else if (line.rfind("fahrzeug_aufprall=", 0) == 0) g_set.carImpact = line.substr(18, 1) != "0";
        else if (line.rfind("messung_fahrzeug=", 0) == 0) g_set.carLab = line.substr(17, 1) != "0";
        else if (line.rfind("fahrzeug_ganzes_glied=", 0) == 0) {
            const std::string v = line.substr(22, 1);  // "i"mmer, "h"alb, "0"
            g_set.carWhole = v == "0" ? 0 : v == "h" ? 1 : 2;
        }
        else if (line.rfind("explosion_glieder=", 0) == 0) g_set.blastLimbs = line.substr(18, 1) != "0";
        else if (line.rfind("explosion_ganze_glieder=", 0) == 0) g_set.wholeLimbs = line.substr(24, 1) != "0";
        else if (line.rfind("messung_glieder=", 0) == 0) g_set.limbLab = line.substr(16, 1) != "0";
        else if (line.rfind("explosion_gezielt=", 0) == 0) g_set.blastAimed = line.substr(18, 1) != "0";
        else if (line.rfind("messung_explosion=", 0) == 0) g_set.blastLab = line.substr(18, 1) != "0";
        else if (line.rfind("explosion_mehrere_glieder=", 0) == 0) {
            const int v = std::atoi(line.c_str() + 26);  // "wechsel" (or anything that is no number 0..15) = -1
            g_set.caveLimbs = line.substr(26, 1) == "0" ? 0 : (v >= 1 && v <= 15) ? v : -1;
        }
        else if (line.rfind("explosion_glied_teile=", 0) == 0) g_set.caveAllPieces = line.substr(22, 2) != "an";  // "ansatz"
        else if (line.rfind("explosion_ansatz=", 0) == 0) g_set.blastAttach = line.substr(17, 1) != "0";
        else if (line.rfind("fahrzeug_wurf_glied=", 0) == 0) {
            const std::string v = line.substr(20, 1);  // "0", "1" (or "i"mmer), "h"alb
            g_set.rollLimb = v == "0" ? 0 : v == "h" ? 2 : 1;
        }
        else if (line.rfind("fahrzeug_abriss_ab_kmh=", 0) == 0) g_set.rollKmh = std::atoi(line.c_str() + 23);
    }
    auto clampFactor = [](float f) { return (f > 0.0f && f <= 50.0f) ? f : 1.0f; };
    g_set.boomFactor = clampFactor(g_set.boomFactor);
    g_set.bulletFactor = clampFactor(g_set.bulletFactor);
    g_set.boomRange = (g_set.boomRange >= 0.5f && g_set.boomRange <= 10.0f) ? g_set.boomRange : 1.0f;
    g_set.boomChance = (g_set.boomChance > 0.0f && g_set.boomChance <= 10.0f) ? g_set.boomChance : 1.0f;
    if (g_set.windowS < -1) g_set.windowS = -1;
    if (g_set.windowS > 2000000) g_set.windowS = -1;  // > ~23 days: same as no limit
    if (g_set.rollKmh < 0 || g_set.rollKmh > 1000) g_set.rollKmh = 60;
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
// v0.9 "whole limbs" (ini explosion_ganze_glieder, Kevin: grenade effect x2): only the limb bones next to the body
// (thigh / upper arm). The game's own limb pieces 3/6/9/12 are "the first piece of each limb next to the torso"
// (table 0x141A99A80, 6. Lesung) - what comes off at the thigh is the whole leg [Vermutung, the test shows it].
constexpr std::uint32_t kWholeLimbBones[] = {0x3314F242u /*skel_l_thigh*/, 0x364E7F26u /*skel_r_thigh*/,
                                             0x3314F242u, 0x364E7F26u, 0x3363E579u /*skel_l_upperarm*/,
                                             0x0295D8F8u /*skel_r_upperarm*/};
// v0.13: the bones by name. The first four are the limb bones next to the body - the round-robin order of
// explosion_gezielt (legs first: a grenade lies on the ground - design choice). `piece` is the section number the 6. /
// 11. Lesung expects for the bone [Vermutung: the bone -> piece mapping is runtime data]; it is only printed
// ("abbildung=vermutet") until the explosion lab has seen the real one twice.
struct LimbBone {
    std::uint32_t hash;
    const char* name;
    int piece;
};
constexpr LimbBone kBoneInfo[] = {{0x3314F242u, "skel_l_thigh", 9},    {0x364E7F26u, "skel_r_thigh", 12},
                                  {0x3363E579u, "skel_l_upperarm", 3}, {0x0295D8F8u, "skel_r_upperarm", 6},
                                  {0xAF6F89C0u, "skel_l_calf", 10},    {0xD1BD2D01u, "skel_r_calf", 13},
                                  {0x052EA8FAu, "skel_l_forearm", 4},  {0xB409B89Du, "skel_r_forearm", 7}};
constexpr int kBoneCount = 8, kAimBones = 4;
int BoneIndex(std::uint32_t hash) {  // -1 = not a limb bone (skel_root)
    for (int i = 0; i < kBoneCount; ++i)
        if (kBoneInfo[i].hash == hash) return i;
    return -1;
}
std::uint32_t NowMs();
volatile LONG* g_blastBone = nullptr;
DWORD g_blastBoneProt = 0;
std::uint32_t g_blastBoneMs = 0, g_rng = 0x9E3779B9u;
bool g_aimOn = false;  // explosion_gezielt and the patch is in
int g_aimIdx = 0;      // index into kBoneInfo of the bone the patch holds (aimed mode)
void SetBlastBone(std::uint32_t bone) {  // same write as RotateBlastLimb (v0.7)
    if (!g_blastBone) return;
    InterlockedExchange(g_blastBone, static_cast<LONG>(bone));
    FlushInstructionCache(GetCurrentProcess(), const_cast<LONG*>(g_blastBone), 4);
}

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
    if (g_set.blastAimed) {  // v0.13: fixed bone from the start, moved on only by the blast tracker ("aimed blast bone")
        g_aimOn = true;
        g_aimIdx = 0;
        SetBlastBone(kBoneInfo[0].hash);
        return Log("explosion-glieder: an (gezielt), %ls+0x%llX skel_root -> oberschenkel/oberarm reihum, wechsel nach jeder "
                   "explosion, jetzt %08X (%s)",
                   g_mod.name, static_cast<unsigned long long>(imm - g_mod.base), kBoneInfo[0].hash, kBoneInfo[0].name);
    }
    Log("explosion-glieder: an, %ls+0x%llX skel_root -> arme/beine im wechsel", g_mod.name,
        static_cast<unsigned long long>(imm - g_mod.base));
}

// every 100 ms another limb bone (xorshift32, Marsaglia 2003); not in aimed mode (v0.13)
void RotateBlastLimb(std::uint32_t now) {
    if (!g_blastBone || g_aimOn || now - g_blastBoneMs < 100) return;
    g_blastBoneMs = now;
    g_rng ^= g_rng << 13, g_rng ^= g_rng >> 17, g_rng ^= g_rng << 5;
    const std::uint32_t bone = g_set.wholeLimbs ? kWholeLimbBones[g_rng % (sizeof(kWholeLimbBones) / sizeof(kWholeLimbBones[0]))]
                                                : kLimbBones[g_rng % (sizeof(kLimbBones) / sizeof(kLimbBones[0]))];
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

// ---------------------------------------------------------------- limb cave for blasts (v0.14, ini explosion_mehrere_glieder)
// Read 11.12.2026 (recherche-explosion.md "12. Lesung"). Gore decision 0x1426D7BA0, after the roll is won:
//   0x1426D8AFB  call 0x144E72540(ped) ; test al,al ; je 0x1426D8B14     (true -> the block below is skipped)
//   0x1426D8B14  mov edi,esi ; mov sil,[r15+0xA] ; mov r12,rbp           <- 9 bytes, replaced by jmp cave + 4 nop
//   0x1426D8B1D  test sil,1 ; je ; lea rcx,[rsp+0xE0] ; mov edx,3 ; call 0x141B77B50 ...  (limb bits of H+0xA)
// 0x141B77B50(R, n) is `or [R+0x60], 1 << n`. For blasts H+0xA is always 0, so a blast tears at most the one piece of
// the part it hit. The cave runs the three instructions, asks the game for the damage type of the weapon in r14 with the
// game's own sequence (0x141700F81) and, for type 7 only, ORs our mask into R+0x60 = [rsp+0x140] - not for the player's
// own ped (cmp r13 with the pointer the plugin stores, see SetCavePlayer). Then back to
// 0x1426D8B1D. Everything behind it is the game's own way for several pieces in one event (mask cut by weapon class,
// 0x1433A8E00 checks and applies every bit on its own, a refused bit does not disturb the others).
// Why the cave may clobber rax/rcx/rdx/r8-r11/xmm0-5 and the flags: 0x1426D8B14 has one way in, the `je` right behind
// a call - nothing volatile can be alive there, and the code behind loads rcx/rdx anew before every use and sets the
// flags with `test sil,1`. rsp is the function's body rsp, the same the game calls with at 0x1426D8B30 (16-aligned,
// home space free), so the cave calls without touching the stack. No jump in the game's code targets the bytes
// 0x1426D8B15-0x1426D8B1C (all rel32 of .text and the function's rel8 checked), the 9 bytes have no RIP-relative part.
// The cave page holds its own counters and the mask and refers to nothing in this plugin: it stays valid without us.
// Pieces (12. Lesung, 0x1426D8D8A-0x1426D9733): 3/4/5 = left hand / forearm / upper arm, 6/7/8 right arm,
// 9/10/11 = left foot / calf / thigh, 12/13/14 right leg.
constexpr const char* kSigCave =
    "84 C0 74 10 49 89 EC 48 8B AC 24 D0 02 00 00 40 B6 01 EB 7C 89 F7 41 8A 77 0A 49 89 EC 40 F6 C6 01 74 12 48 8D 8C 24 "
    "E0 00 00 00 BA 03 00 00 00";
constexpr int kCaveSiteOffset = 20;  // 0x1426D8B14 inside the signature (which starts at 0x1426D8B00)
constexpr std::uint8_t kCaveOriginal[9] = {0x89, 0xF7, 0x41, 0x8A, 0x77, 0x0A, 0x49, 0x89, 0xEC};
// the game's own "damage type of this weapon" call (inside 0x141700F30); the call target comes from its rel32
constexpr const char* kSigDamageType = "8B 4E 78 8B 56 7C 45 31 C0 45 31 C9 E8 ?? ?? ?? ?? 83 F8 07 0F 94 C0";
constexpr std::uint8_t kDamageTypeHead[] = {0x56, 0x48, 0x83, 0xEC, 0x20, 0x41, 0xF6, 0xC1, 0x02, 0x75, 0x1C, 0x44, 0x89, 0xC6, 0xE8};
constexpr std::size_t kCaveSize = 0x1000, kCavePass = 0x80, kCaveBoom = 0x88, kCaveMask = 0x90, kCavePlayer = 0x98;  // data behind the code
constexpr std::uint64_t kLimbAll[4] = {0x38, 0x1C0, 0xE00, 0x7000};                            // left arm, right arm, left leg, right leg
constexpr std::uint64_t kLimbAttach[4] = {1ull << 5, 1ull << 8, 1ull << 11, 1ull << 14};        // only the piece next to the body
std::uint8_t* g_caveSite = nullptr;
std::uint8_t* g_cave = nullptr;
std::uint8_t* g_roll = nullptr;  // v0.16: the second cave (vehicle roll), see "whole limb on the vehicle roll"
bool g_caveAlt = false;  // wechsel: 0x05 / 0x0A in turn, moved on by the blast tracker
int g_caveNow = 0;       // limb bits the cave adds right now (0 = cave not in)

std::uint64_t PieceMask(int limbs) {
    std::uint64_t m = 0;
    for (int i = 0; i < 4; ++i)
        if (limbs >> i & 1) m |= g_set.caveAllPieces ? kLimbAll[i] : kLimbAttach[i];
    return m;
}
void SetCaveLimbs(int limbs) {  // one aligned 64-bit store, the cave reads it with one mov
    if (!g_cave) return;
    g_caveNow = limbs;
    InterlockedExchange64(reinterpret_cast<volatile LONG64*>(g_cave + kCaveMask), static_cast<LONG64>(PieceMask(limbs)));
}
// The player's ped object (shvi entity_ptr = the object whose +0x9C is the id, same pointer the game holds in r13 at
// the block, 0x1426D8AF2). The cave skips it: what a blast does to the player stays exactly as in the game. Refreshed
// every tick (respawn, character switch). 0 until the first tick = nobody is skipped.
void SetCavePlayer(const Ref& me) {
    if (!g_cave) return;
    InterlockedExchange64(reinterpret_cast<volatile LONG64*>(g_cave + kCavePlayer),
                          static_cast<LONG64>(reinterpret_cast<std::uintptr_t>(shvi::entity_ptr(me))));
}
std::uint64_t CaveCount(std::size_t off) {
    return g_cave ? static_cast<std::uint64_t>(*reinterpret_cast<volatile LONG64*>(g_cave + off)) : 0;
}

// One free 64-KiB granule within +-0x70000000 of `near` (walk as in shvi trampoline.cpp NewBlock).
std::uint8_t* AllocNear(const std::uint8_t* nearAt) {
    SYSTEM_INFO si;
    GetSystemInfo(&si);
    const std::uintptr_t g = si.dwAllocationGranularity, mid = reinterpret_cast<std::uintptr_t>(nearAt), span = 0x70000000;
    const std::uintptr_t lo = ((mid > span + g ? mid - span : g) + g - 1) / g * g, hi = mid + span;
    for (std::uintptr_t at = lo; at + kCaveSize <= hi;) {
        MEMORY_BASIC_INFORMATION mbi{};
        if (!VirtualQuery(reinterpret_cast<void*>(at), &mbi, sizeof mbi)) return nullptr;
        const std::uintptr_t begin = reinterpret_cast<std::uintptr_t>(mbi.BaseAddress), end = begin + mbi.RegionSize;
        if (mbi.State == MEM_FREE) {
            const std::uintptr_t start = (at + g - 1) / g * g;
            if (start + kCaveSize <= end && start + kCaveSize <= hi) {
                void* p = VirtualAlloc(reinterpret_cast<void*>(start), kCaveSize, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE);
                const std::uintptr_t got = reinterpret_cast<std::uintptr_t>(p);
                if (p && got >= lo && got + kCaveSize <= hi) return static_cast<std::uint8_t*>(p);
                if (p) VirtualFree(p, 0, MEM_RELEASE);  // the OS moved it: never keep an out-of-range block
            }
        }
        if (end <= at) return nullptr;
        at = end;
    }
    return nullptr;
}

// Writes n (<= 16) code bytes at `at` while every other thread of the process is stopped; gives up (false, nothing
// written) if after 20 tries a thread still stands inside [busyLo, busyHi) or inside a cave. No heap use and no log
// between suspend and resume (a stopped thread may hold the heap lock).
bool WriteCodeStopped(std::uint8_t* at, const std::uint8_t* bytes, std::size_t n, const std::uint8_t* busyLo,
                      const std::uint8_t* busyHi, DWORD* error) {
    std::vector<HANDLE> threads;
    threads.reserve(512);
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
    if (snap == INVALID_HANDLE_VALUE) return *error = GetLastError(), false;
    THREADENTRY32 te{};
    te.dwSize = sizeof(te);
    const DWORD pid = GetCurrentProcessId(), self = GetCurrentThreadId();
    for (BOOL ok = Thread32First(snap, &te); ok; ok = Thread32Next(snap, &te))  // all of them, the list grows before any stop
        if (te.th32OwnerProcessID == pid && te.th32ThreadID != self)
            if (HANDLE h = OpenThread(THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT | THREAD_QUERY_INFORMATION, FALSE, te.th32ThreadID))
                threads.push_back(h);
    CloseHandle(snap);
    bool done = false;
    *error = 0;
    for (int attempt = 0; attempt < 20 && !done && !*error; ++attempt) {
        for (HANDLE h : threads) SuspendThread(h);
        bool busy = false;
        for (HANDLE h : threads) {
            alignas(16) CONTEXT ctx{};
            ctx.ContextFlags = CONTEXT_CONTROL;
            if (!GetThreadContext(h, &ctx)) continue;
            const auto ip = reinterpret_cast<const std::uint8_t*>(ctx.Rip);
            if ((ip >= busyLo && ip < busyHi) || (g_cave && ip >= g_cave && ip < g_cave + kCaveSize) ||
                (g_roll && ip >= g_roll && ip < g_roll + kCaveSize))
                busy = true;
        }
        if (!busy) {
            DWORD old = 0, dummy = 0;
            if (VirtualProtect(at, n, PAGE_EXECUTE_READWRITE, &old)) {
                std::memcpy(at, bytes, n);
                VirtualProtect(at, n, old, &dummy);
                FlushInstructionCache(GetCurrentProcess(), at, n);
                done = true;
            } else *error = GetLastError();
        }
        for (HANDLE h : threads) ResumeThread(h);
        if (!done && !*error) Sleep(2);
    }
    for (HANDLE h : threads) CloseHandle(h);
    return done;
}

void ApplyCave() {
    std::uint8_t* hit = nullptr;
    int hits = FindSig(kSigCave, &hit);
    if (hits != 1) return Log("explosion-mehrere-glieder: FEHLER signatur %d mal gefunden (erwartet 1) - nichts geaendert", hits);
    std::uint8_t* site = hit + kCaveSiteOffset;
    if (std::memcmp(site, kCaveOriginal, sizeof(kCaveOriginal)) != 0)
        return Log("explosion-mehrere-glieder: FEHLER die 9 bytes an %ls+0x%llX sind nicht das original - nichts geaendert", g_mod.name,
                   static_cast<unsigned long long>(site - g_mod.base));
    std::uint8_t* callAt = nullptr;
    hits = FindSig(kSigDamageType, &callAt);
    if (hits != 1) return Log("explosion-mehrere-glieder: FEHLER schadensart-signatur %d mal gefunden - nichts geaendert", hits);
    std::uint8_t* damageType = RipTarget(callAt + 13, 4);  // target of the game's own call
    if (std::memcmp(damageType, kDamageTypeHead, sizeof(kDamageTypeHead)) != 0)
        return Log("explosion-mehrere-glieder: FEHLER schadensart-funktion an %ls+0x%llX sieht anders aus - nichts geaendert", g_mod.name,
                   static_cast<unsigned long long>(damageType - g_mod.base));
    std::uint8_t* cave = AllocNear(site);
    if (!cave) return Log("explosion-mehrere-glieder: FEHLER kein freier speicher in +-2 GB um die stelle - nichts geaendert");

    std::uint8_t code[kCavePass] = {};
    std::size_t n = 0;
    auto put = [&](std::initializer_list<int> b) { for (int x : b) code[n++] = static_cast<std::uint8_t>(x); };
    auto rel = [&](std::int64_t target) {  // disp32 that ends the instruction: target - address of the next instruction
        const auto d = static_cast<std::int32_t>(target - (reinterpret_cast<std::int64_t>(cave) + static_cast<std::int64_t>(n) + 4));
        std::memcpy(code + n, &d, 4);
        n += 4;
    };
    const auto base = reinterpret_cast<std::int64_t>(cave);
    for (std::uint8_t b : kCaveOriginal) code[n++] = b;  // mov edi,esi ; mov sil,[r15+0xA] ; mov r12,rbp
    put({0xF0, 0x48, 0xFF, 0x05}), rel(base + kCavePass);  // lock inc qword [passes]
    put({0x4C, 0x3B, 0x2D}), rel(base + kCavePlayer);      // cmp r13,[player]   (r13 = the ped, 0x1426D8AF2)
    put({0x74, 0x36});                                     // je back: never add pieces to the player's own ped
    put({0x41, 0x8B, 0x4E, 0x78});                         // mov ecx,[r14+0x78]
    put({0x41, 0x8B, 0x56, 0x7C});                         // mov edx,[r14+0x7C]
    put({0x45, 0x31, 0xC0, 0x45, 0x31, 0xC9});             // xor r8d,r8d ; xor r9d,r9d
    put({0x48, 0xB8});                                     // mov rax, damageType
    std::memcpy(code + n, &damageType, 8), n += 8;
    put({0xFF, 0xD0});                                     // call rax
    put({0x83, 0xF8, 0x07});                               // cmp eax,7
    put({0x75, 0x17});                                     // jne back (8 + 7 + 8 bytes)
    put({0xF0, 0x48, 0xFF, 0x05}), rel(base + kCaveBoom);  // lock inc qword [blasts]
    put({0x48, 0x8B, 0x05}), rel(base + kCaveMask);        // mov rax,[mask]
    put({0x48, 0x09, 0x84, 0x24, 0x40, 0x01, 0x00, 0x00}); // or [rsp+0x140],rax   (R+0x60, R = rsp+0xE0)
    put({0xE9}), rel(reinterpret_cast<std::int64_t>(site) + 9);  // back: jmp 0x1426D8B1D
    std::memcpy(cave, code, sizeof(code));
    FlushInstructionCache(GetCurrentProcess(), cave, kCaveSize);

    g_caveAlt = g_set.caveLimbs < 0;
    const int limbs = g_caveAlt ? 0x05 : g_set.caveLimbs;
    *reinterpret_cast<std::uint64_t*>(cave + kCaveMask) = PieceMask(limbs);

    std::uint8_t jump[9] = {0xE9, 0, 0, 0, 0, 0x90, 0x90, 0x90, 0x90};
    const auto d = static_cast<std::int32_t>(cave - (site + 5));
    std::memcpy(jump + 1, &d, 4);
    DWORD error = 0;
    if (!WriteCodeStopped(site, jump, sizeof(jump), site + 1, site + 9, &error)) {
        VirtualFree(cave, 0, MEM_RELEASE);  // nothing points at it
        return Log("explosion-mehrere-glieder: FEHLER schreiben nicht moeglich (%s %lu) - nichts geaendert",
                   error ? "VirtualProtect" : "ein thread stand 20 mal in der stelle", error);
    }
    g_cave = cave;
    g_caveSite = site;
    g_caveNow = limbs;
    char mode[32];
    if (g_caveAlt) std::snprintf(mode, sizeof(mode), "wechsel");
    else std::snprintf(mode, sizeof(mode), "maske 0x%02X", limbs);
    Log("explosion-mehrere-glieder: an (%s), %ls+0x%llX hoehle bei %p, teile %s, stueck-maske jetzt 0x%llX (glieder 0x%02X), "
        "schadensart-funktion %ls+0x%llX, gelesen %02X %02X %02X %02X %02X %02X %02X %02X %02X",
        mode, g_mod.name, static_cast<unsigned long long>(site - g_mod.base), static_cast<void*>(cave),
        g_set.caveAllPieces ? "alle" : "ansatz", static_cast<unsigned long long>(PieceMask(limbs)), limbs, g_mod.name,
        static_cast<unsigned long long>(damageType - g_mod.base), site[0], site[1], site[2], site[3], site[4], site[5], site[6],
        site[7], site[8]);
}

void RestoreCave() {
    if (!g_caveSite) return;
    std::uint8_t jump[5] = {0xE9, 0, 0, 0, 0};
    const auto d = static_cast<std::int32_t>(g_cave - (g_caveSite + 5));
    std::memcpy(jump + 1, &d, 4);
    DWORD error = 0;
    // only if the jump is still ours; the cave is freed only after the original is back and nobody stands in it
    const bool ours = std::memcmp(g_caveSite, jump, 5) == 0;
    if (ours && WriteCodeStopped(g_caveSite, kCaveOriginal, sizeof(kCaveOriginal), g_caveSite + 1, g_caveSite + 9, &error)) {
        Sleep(50);  // a thread inside the game's damage-type call returns into the cave: let it leave
        // second pass (writes the same 9 bytes again): it succeeds only while no thread stands inside the cave
        if (WriteCodeStopped(g_caveSite, kCaveOriginal, sizeof(kCaveOriginal), g_caveSite + 1, g_caveSite + 9, &error))
            VirtualFree(g_cave, 0, MEM_RELEASE);
    }  // else: the jump stays and so does the cave (it needs nothing from this plugin)
    g_caveSite = nullptr;
    g_cave = nullptr;
    g_caveNow = 0;
}

// ---------------------------------------------------------------- blasts may tear the piece next to the body (v0.14, ini explosion_ansatz)
// Read 11.12.2026 (12. Lesung). Behind the limb block the gore decision cuts the piece mask by weapon class:
//   0x1426D8B9B  0x1426E0370(weapon, ped) true          -> and 0xFFFF8007   (no limb piece at all)
//   0x1426D8BAE  0x1426E03D0 = !0x141700F30 true        -> and 0xFFFF924F   (not blast-class: only 3/6/9/12 = hand / foot)
//   0x1426D8BC1  0x1426E03E0 false                      -> and 0xFFFFB6DF   (blast-class without the flag: no 5/8/11/14)
//                0x1426E03E0 true                       -> no cut
// 0x1426E03E0 = `test byte [[[W+0x30]+0x10]+0x16E], 0x40` (W = weapon variant, 0x140F177D0). The third line is reached
// only by blast-class weapons (damage type 7, or a gore table with the "all parts" flag, 0x141700F30). The mod changes
// that one imm32 from 0xFFFFB6DF to 0xFFFFFFFF: blast-class weapons keep the pieces next to the body. Same length, any
// mix of old and new bytes is a valid `mov rdx, imm32` with a mask between the two. [eigene Loesung], pattern as the
// corpse window. Without it the cave can only take forearm + hand / calf + foot from such weapons.
constexpr const char* kSigBlastAttach =
    "48 C7 C2 4F 92 FF FF 84 C0 75 13 4C 89 F1 E8 ?? ?? ?? ?? 48 C7 C2 DF B6 FF FF 84 C0 75 11 48 8D 8C 24 E0 00 00 00 48 23 51 60";
constexpr int kBlastAttachOffset = 22;  // imm32 of `mov rdx, 0xFFFFFFFFFFFFB6DF` (0x1426D8BC9)
constexpr std::int32_t kBlastAttachOld = static_cast<std::int32_t>(0xFFFFB6DFu), kBlastAttachNew = -1;
std::uint8_t* g_blastAttach = nullptr;
void ApplyBlastAttach() {
    std::uint8_t* hit = nullptr;
    const int hits = FindSig(kSigBlastAttach, &hit);
    if (hits != 1) return Log("explosion-ansatz: FEHLER signatur %d mal gefunden (erwartet 1) - nichts geaendert", hits);
    std::uint8_t* imm = hit + kBlastAttachOffset;
    const std::int32_t before = ReadImm(imm);
    if (before != kBlastAttachOld)
        return Log("explosion-ansatz: FEHLER wert %08X statt %08X an %ls+0x%llX - nichts geaendert", static_cast<std::uint32_t>(before),
                   static_cast<std::uint32_t>(kBlastAttachOld), g_mod.name, static_cast<unsigned long long>(imm - g_mod.base));
    if (!WriteImm(imm, kBlastAttachNew)) return Log("explosion-ansatz: FEHLER schreiben nicht erlaubt (VirtualProtect %lu) - nichts geaendert", GetLastError());
    g_blastAttach = imm;
    Log("explosion-ansatz: an, %ls+0x%llX maske %08X -> %08X, gelesen %08X (stuecke 5/8/11/14 bleiben fuer explosions-waffen)", g_mod.name,
        static_cast<unsigned long long>(imm - g_mod.base), static_cast<std::uint32_t>(before), static_cast<std::uint32_t>(kBlastAttachNew),
        static_cast<std::uint32_t>(ReadImm(imm)));
}
void RestoreBlastAttach() {
    if (!g_blastAttach) return;
    if (ReadImm(g_blastAttach) == kBlastAttachNew) WriteImm(g_blastAttach, kBlastAttachOld);  // only if still ours
    g_blastAttach = nullptr;
}

// ---------------------------------------------------------------- vehicle limb roll (v0.9 / v0.10, ini fahrzeug_x3, fahrzeug_wurf)
// Read 10.12.2026 (recherche-sperre.md "6. Lesung", checked again by hand): in the gore decision the game asks
// 0x1426DFFE0 for a limb chance p. It returns 0 for every weapon except the three impact "weapons" CEF2385B,
// 2335D2E1 (cause of death of every run-over ped in the v0.7/v0.8 logs) and 4C9EF866: then p = 0.25 for x <= 35,
// 0.5 .. 0.95 above (x = info+0x324). Then at 0x1426D8291:
//     and ecx,7FFF; vcvtsi2ss; vmulss xmm0, [1/32767]; vucomiss p, xmm0; jbe <no limb>
// The mod lets the vmulss read a constant that already exists in the game instead of 1/32767 (0x14615A2AC):
//   fahrzeug_wurf=3    -> 1e-5 (0x146163E70): roll 0 .. 0.328, every p counts 3.05x; p = 0.25 wins 25001 of 32768 = 76 %
//   fahrzeug_wurf=voll -> 1e-6 (0x145FC6F00, read by 2683 float instructions of the game, 120 of them vmulss; read
//                         11.12.2026, "8. Lesung"): roll 0 .. 0.0328, below the smallest p the game returns (0.25) -> always.
// Bullets and blasts have p = 0 and stay "never" (0 > roll is false, also for roll = 0). Change = the disp32 of that
// one instruction, written once at start like the corpse window; both constants checked first. [eigene Lösung]
constexpr const char* kSigCarRoll = "81 E1 FF 7F 00 00 C5 F2 2A C1 C5 FA 59 05 ?? ?? ?? ?? C5 F8 2E F8 0F 86";
constexpr int kCarRollDisp = 14;
constexpr std::int32_t kCarRollMove3 = 0x146163E70 - 0x14615A2AC;     // from the 1/32767 constant to the 1e-5 constant
constexpr std::int32_t kCarRollMoveFull = 0x145FC6F00 - 0x14615A2AC;  // ... to the 1e-6 constant
constexpr float kCarMinChance = 0.25f;                                // smallest p of 0x1426DFFE0 (0x146159CA4)
Patch g_carRoll;
void ApplyCarRoll() {
    std::uint8_t* hit = nullptr;
    const int hits = FindSig(kSigCarRoll, &hit);
    if (hits != 1) return Log("fahrzeug-wurf: FEHLER signatur %d mal gefunden (erwartet 1) - nichts geaendert", hits);
    std::uint8_t* disp = hit + kCarRollDisp;
    const std::int32_t before = ReadImm(disp);
    const std::int32_t move = g_set.carFull ? kCarRollMoveFull : kCarRollMove3;
    const float wantK = g_set.carFull ? 1.0e-6f : 1.0e-5f;
    float oldK = 0, newK = 0;
    std::memcpy(&oldK, RipTarget(disp, 4), 4);
    std::memcpy(&newK, RipTarget(disp, 4) + move, 4);
    if (std::fabs(oldK * 32767.0f - 1.0f) > 1e-4f || std::fabs(newK / wantK - 1.0f) > 1e-4f)
        return Log("fahrzeug-wurf: FEHLER konstanten %g / %g unerwartet - nichts geaendert", oldK, newK);
    if (!WriteImm(disp, before + move)) return Log("fahrzeug-wurf: FEHLER schreiben nicht erlaubt - nichts geaendert");
    g_carRoll.imm = disp;
    g_carRoll.original = before;
    const float top = 32767.0f * newK;  // highest roll; a chance above it always wins
    Log("fahrzeug-wurf: an (%s), %ls+0x%llX wurf x1/32767 -> x%g (chance x%.2f, wurf hoechstens %.4f, chance 0.25 -> %s)",
        g_set.carFull ? "voll" : "3", g_mod.name, static_cast<unsigned long long>(disp - g_mod.base), newK, oldK / newK, top,
        top < kCarMinChance ? "immer" : "76 %");
}
void RestoreCarRoll() {
    if (!g_carRoll.imm) return;
    WriteImm(g_carRoll.imm, g_carRoll.original);
    g_carRoll.imm = nullptr;
}

// ---------------------------------------------------------------- vehicle chance without "already down" (v0.10, ini fahrzeug_immer)
// Read 11.12.2026 (recherche-sperre.md "7. Lesung", checked again in "8. Lesung"): the vehicle chance 0x1426DFFE0 starts with
//     0x1426DFFF6  test byte [info+0x230], 0x0E ; jne <go on> ; jmp <p = 0>
// info+0x230 is a snapshot of the hit ped taken when the damage info is built (0x14152DAD0): bit 2 = state 5/6,
// bit 4 = state 4, bit 8 = state 3. A ped that still stands or walks when the car hits it has none of them -> p = 0, the
// roll can never win (Kevin's tests: 40-90 km/h never, a ped already lying sometimes). Bit 0x10 of the same byte means
// "the hit has a body part" (0x14152D950); the function demands it anyway a few lines later (0x1426E00A2, same info
// object: rcx and the 5th argument are both [E+0x28], 0x1426D824C / 0x141C06962). The mod changes the mask 0x0E to
// 0x1E: the test also passes with bit 0x10, so the state is no longer required. One byte, written once at start, the
// old byte must be 0x0E; restored on unload. The function has one caller (0x1426D8260) and still returns 0 for every
// weapon but the three impact hashes -> bullets and blasts unchanged. Everything behind it stays: damage > 1, part
// present, and the gore decision's own "deadly or badly hurt" condition (dil). [eigene Lösung] - no VI mod does this
// yet; built from the corpse-window write pattern + the game's own test.
constexpr const char* kSigCarAlways = "F6 81 30 02 00 00 ?? 75 08 EB 67";
constexpr int kCarAlwaysOffset = 6;  // the imm8 of the test
constexpr std::uint8_t kCarAlwaysOld = 0x0E, kCarAlwaysNew = 0x1E;
std::uint8_t* g_carAlways = nullptr;

bool WriteByte(std::uint8_t* at, std::uint8_t value) {  // same steps as WriteImm, one byte
    DWORD old = 0;
    if (!VirtualProtect(at, 1, PAGE_EXECUTE_READWRITE, &old)) return false;
    *at = value;
    DWORD dummy = 0;
    VirtualProtect(at, 1, old, &dummy);
    FlushInstructionCache(GetCurrentProcess(), at, 1);
    return true;
}

void ApplyCarAlways() {
    std::uint8_t* hit = nullptr;
    const int hits = FindSig(kSigCarAlways, &hit);
    if (hits != 1) return Log("fahrzeug-immer: FEHLER signatur %d mal gefunden (erwartet 1) - nichts geaendert", hits);
    std::uint8_t* at = hit + kCarAlwaysOffset;
    const std::uint8_t before = *at;
    if (before != kCarAlwaysOld)
        return Log("fahrzeug-immer: FEHLER byte %02X statt %02X an %ls+0x%llX - nichts geaendert", before, kCarAlwaysOld, g_mod.name,
                   static_cast<unsigned long long>(at - g_mod.base));
    if (!WriteByte(at, kCarAlwaysNew))
        return Log("fahrzeug-immer: FEHLER schreiben nicht erlaubt (VirtualProtect %lu) - nichts geaendert", GetLastError());
    g_carAlways = at;
    Log("fahrzeug-immer: an, %ls+0x%llX maske %02X -> %02X, gelesen %02X", g_mod.name,
        static_cast<unsigned long long>(at - g_mod.base), before, kCarAlwaysNew, *at);
}
void RestoreCarAlways() {
    if (!g_carAlways) return;
    if (*g_carAlways == kCarAlwaysNew) WriteByte(g_carAlways, kCarAlwaysOld);  // only if the byte is still ours
    g_carAlways = nullptr;
}

// ---------------------------------------------------------------- the collision's own limb tear (v0.11, ini fahrzeug_aufprall)
// Read 11.12.2026 (recherche-sperre.md "9. Lesung"). v0.10 changed the vehicle roll inside the gore decision; Kevin's test
// (11.12. 14:37-14:38, 4 deaths 2335D2E1/4C9EF866 at up to ~340 km/h) showed no limb at all. The machine code has a second,
// separate tear for collisions that does not go through the gore decision at all:
//   collision handler 0x1438289A0, ped hit (entity type 3, |impact| > 15.0 at 0x143828DDB):
//     0x14382A8F3  0x142D7B1D0(comp, contact part): >= 500 ms since comp+0xA60, the part is a limb/head piece,
//                  gore gate 0x1433A9680 open, part not blocked
//     0x14382AF4B  roll: 20 % whole limb (0.2 @0x146159F8C), else the piece that was hit
//     0x14382AFB0  0x1433A8D00 -> tear mask; 0x14382AFCC info+0x158 = mask; 0x14382AFD4 comp+0xA60 = now
//     0x14382A99B  0x141AC9120(info, 0x1000): order with info+0x80 |= 0x1000 (0x141AC9278)
//   order worker 0x144BC4887:
//     test byte [info+0x81], 0x10 ; je <no tear>          <- the 0x1000 above
//     test byte [order+0x568], 4  ; jne <tear>            <- meaning not found
//     test byte [info+0x230], 2   ; je <no tear>          <- ped state 5/6 when the info was built (0x14152DAD0)
//     ... 0x144BC4B1B / 0x144BC4C1D 0x1433A8E00(mask)     <- the tear
// So the game prepares the tear at the first impact but throws it away unless the ped was ALREADY dying/dead (state 5/6)
// when the car hit it - running over a lying ped works, hitting a standing ped never does (all of Kevin's tests).
// The mod changes the mask 0x02 to 0x12: bit 0x10 of the same byte = "the hit has a body part" (0x14152D950), set for
// every collision info (0x14382A88E passes a hit record). One byte, written once at start, the old byte must be 0x02;
// restored on unload. Bullets and blasts never reach it: the 0x1000 order flag is passed only behind the impact tear
// check 0x142D7B1D0 (callers 0x14382A99B, 0x142D79AEE, 0x142D8B257, 0x142D8C020, 0x1424FE4B7; bullets build no order,
// blasts pass 0 at 0x141A6C246). [eigene Lösung] - no VI mod does this; same pattern as fahrzeug_immer.
// Price: the game has no "deadly" check here - a hard hit (above the 15.0 impact limit) can take a limb of a ped that
// survives. Off: fahrzeug_aufprall=0.
constexpr const char* kSigCarImpact =
    "F6 81 81 00 00 00 10 0F 84 ?? ?? ?? ?? F6 86 68 05 00 00 04 75 0D F6 81 30 02 00 00 ?? 0F 84";
constexpr int kCarImpactOffset = 28;  // imm8 of `test byte [rcx+0x230], 2` (0x144BC48A3)
constexpr std::uint8_t kCarImpactOld = 0x02, kCarImpactNew = 0x12;
std::uint8_t* g_carImpact = nullptr;

void ApplyCarImpact() {
    std::uint8_t* hit = nullptr;
    const int hits = FindSig(kSigCarImpact, &hit);
    if (hits != 1) return Log("fahrzeug-aufprall: FEHLER signatur %d mal gefunden (erwartet 1) - nichts geaendert", hits);
    std::uint8_t* at = hit + kCarImpactOffset;
    const std::uint8_t before = *at;
    if (before != kCarImpactOld)
        return Log("fahrzeug-aufprall: FEHLER byte %02X statt %02X an %ls+0x%llX - nichts geaendert", before, kCarImpactOld,
                   g_mod.name, static_cast<unsigned long long>(at - g_mod.base));
    if (!WriteByte(at, kCarImpactNew))
        return Log("fahrzeug-aufprall: FEHLER schreiben nicht erlaubt (VirtualProtect %lu) - nichts geaendert", GetLastError());
    g_carImpact = at;
    Log("fahrzeug-aufprall: an, %ls+0x%llX maske %02X -> %02X, gelesen %02X", g_mod.name,
        static_cast<unsigned long long>(at - g_mod.base), before, kCarImpactNew, *at);
}
void RestoreCarImpact() {
    if (!g_carImpact) return;
    if (*g_carImpact == kCarImpactNew) WriteByte(g_carImpact, kCarImpactOld);  // only if the byte is still ours
    g_carImpact = nullptr;
}

// ---------------------------------------------------------------- whole limb on impact (v0.12, ini fahrzeug_ganzes_glied)
// Read 11.12.2026 (recherche-sperre.md "10. Lesung"). Kevin's test with v0.11 (15:05-15:08): 10 tears prepared, no limb
// off, twice bones out of a body part. The collision handler picks the piece before it builds the tear mask:
//   0x14382AF4B  mov rax,[lcg]; vmovss xmm1,[0.2 @0x146159F8C]; ...; and ecx,7FFF; vcvtsi2ss; vmulss xmm0,[1/32767];
//                vucomiss xmm1,xmm0; setae dil                 -> dil = 1 in 20 % ("whole limb")
//   0x14382AF9D  0x145ECB060(1) -> shift 1..4 (roll of its own)
//   0x14382AFB0  0x1433A8D00(mask, contact part, shift, dil): piece = 0x141A99A80(part, dil)
//                dil = 1: whole limb / lower limb, pieces 0xF..0x16 (shift is ignored for them, 0x145874BB0 -> 0x141B77B50)
//                dil = 0: the hit section, pieces 3..14, moved up/down the limb by the shift (0x145874BB0)
// The gore decision (bullets and its own vehicle roll) calls the same 0x1433A8D00 with dil = 1 for the vehicle roll
// (0x1426D8506) - that path gave Kevin "a whole leg off" with v0.9.1 - and with 0 for counter hits (0x1426D8ABC).
// The mod lets the vmovss read another constant that already exists in the game: 1.0 (0x145FC6ED8, "immer": the roll is
// at most 32767 * 1/32767 = 1.0, 1.0 >= roll always, checked in float32) or 0.5 (0x145FC6EDC, "halb"). Change = the disp32
// of that one instruction, written once at start; old target must be 0.2 and the new one 1.0/0.5. The instruction is
// inside the collision handler 0x1438289A0, after the impact tear check 0x142D7B1D0 - bullets (0x141F9ED70) and blasts
// (0x144BBD8D0) never run it. [eigene Lösung] - no VI mod does this; same pattern as fahrzeug_wurf.
constexpr const char* kSigCarWhole =
    "48 8B 05 ?? ?? ?? ?? C5 FA 10 0D ?? ?? ?? ?? 89 C1 48 C1 E8 20 48 69 C9 A7 FA DC 5C 48 01 C1 48 89 0D ?? ?? ?? ?? "
    "81 E1 FF 7F 00 00 C5 EA 2A C1 C5 FA 59 05 ?? ?? ?? ?? C5 F8 2E C8 40 0F 93 C7";
constexpr int kCarWholeDisp = 11;                                     // disp32 of vmovss xmm1, [rip+x] (0x14382AF56)
constexpr std::int32_t kCarWholeMoveAll = 0x145FC6ED8 - 0x146159F8C;   // from 0.2 to the game's 1.0
constexpr std::int32_t kCarWholeMoveHalf = 0x145FC6EDC - 0x146159F8C;  // ... to the game's 0.5
Patch g_carWhole;
void ApplyCarWhole() {
    std::uint8_t* hit = nullptr;
    const int hits = FindSig(kSigCarWhole, &hit);
    if (hits != 1) return Log("fahrzeug-ganzes-glied: FEHLER signatur %d mal gefunden (erwartet 1) - nichts geaendert", hits);
    std::uint8_t* disp = hit + kCarWholeDisp;
    const std::int32_t before = ReadImm(disp);
    const bool all = g_set.carWhole == 2;
    const std::int32_t move = all ? kCarWholeMoveAll : kCarWholeMoveHalf;
    const float want = all ? 1.0f : 0.5f;
    float oldC = 0, newC = 0;
    std::memcpy(&oldC, RipTarget(disp, 4), 4);
    std::memcpy(&newC, RipTarget(disp, 4) + move, 4);
    if (oldC != 0.2f || newC != want)
        return Log("fahrzeug-ganzes-glied: FEHLER konstanten %g / %g unerwartet - nichts geaendert", oldC, newC);
    if (!WriteImm(disp, before + move)) return Log("fahrzeug-ganzes-glied: FEHLER schreiben nicht erlaubt - nichts geaendert");
    g_carWhole.imm = disp;
    g_carWhole.original = before;
    float now = 0;
    std::memcpy(&now, RipTarget(disp, 4), 4);
    Log("fahrzeug-ganzes-glied: an (%s), %ls+0x%llX chance ganzes glied 0.2 -> %g, gelesen %g", all ? "immer" : "halb",
        g_mod.name, static_cast<unsigned long long>(disp - g_mod.base), newC, now);
}
void RestoreCarWhole() {
    if (!g_carWhole.imm) return;
    const std::int32_t ours = g_carWhole.original + (g_set.carWhole == 2 ? kCarWholeMoveAll : kCarWholeMoveHalf);
    if (ReadImm(g_carWhole.imm) == ours) WriteImm(g_carWhole.imm, g_carWhole.original);  // only if still ours
    g_carWhole.imm = nullptr;
}

// ---------------------------------------------------------------- whole limb on the vehicle roll (v0.16, ini fahrzeug_wurf_glied)
// Read 11.12.2026 (recherche-quetsch-stufen.md "14. Lesung" + "15. Lesung"). Gore decision 0x1426D7BA0:
//   0x1426D8260  call 0x1426DFFE0 -> p (0 for every weapon but CEF2385B / 2335D2E1 / 4C9EF866) ; roll ; lost -> 0x1426D86E0
//   0x1426D8506  call 0x1433A8D00(R, part, 0, mode 1)      -> fracture piece 0xF..0x16 of the hit part   } only these two
//   0x1426D86DB  call 0x141B77B50(R, 0x13 or 0x15)         -> same for parts with tag 0x169C62D9         } set such bits
//   0x1426D86E0  [rsp+0x50] == 0 -> 0x1426D873F -> 0x1426D8BE2 ; else counter way -> ... -> 0x1426D8B90
//   0x1426D8B90  weapon-class cut: a non-blast weapon keeps only 3/6/9/12 of the section pieces (bits 0xF.. stay)
//   0x1426D8BE2  mov eax,[rip+x]              <- every way joins here (jmp 0x1426D8741, jne 0x1426D8BCF, fall through
//                                                behind the call at 0x1426D8BDD); 6 bytes, replaced by jmp cave + 1 nop
//   0x1426D8BE8  mov rcx,gs:[0x58]            <- in the LOADED image the emulator has put `call <thunk> ; nop4` here
//   0x1426D8BF1  mov rax,[rcx+rax*8] ; cmp byte [rax+8],0 ; ... ; 0x1426D8CD4 / 0x1426D8F4x call 0x1433A8E00(keeper, R)
// v0.16.1: v0.16.0 sat on the gs: instruction at 0x1426D8BE8 and never went in - the emulator rewrites TLS accesses
// (65 ...) in the loaded image, so the file on disk and the game differ there (read from the running game 11.12.2026:
// E8 33 74 91 FD 0F 1F 40 00). Rule since then: no gs: instruction as a site, none inside a signature, and the cave
// does not copy one. The site moved 6 bytes up to the joining point; the bytes there are the same on disk and live.
// Between 0x1426D8BE2 and the call nothing writes the mask (all uses of rsp+0xE0 / rsp+0x140 in the function listed).
// The cave: fracture bit in [rsp+0x140]? impact weapon in [[rsp+0x48]+0x7C]? not the player's ped ([rsp+0x58])? armed
// (speed)? not the "stays a fracture" turn of halb? -> OR the three section pieces of every limb that has a fracture
// bit into the mask and clear the fracture bits. Then the replaced instruction and back to 0x1426D8BE8.
// State: the cave uses rax and the flags only. rax is written by the replaced instruction itself (a 32-bit move, it
// clears the upper half; the cave runs it last, with the absolute address computed from the bytes read at the site:
// mov rax,imm64 ; mov eax,[rax]). The flags are dead: all three ways in are behind a call or a taken/untaken jump whose
// condition is not read again, the next reader is behind `cmp byte [rax+8],0` at 0x1426D8BF5, and what stands at
// 0x1426D8BE8 stands for a plain `mov` (reads and writes no flag). rcx is NOT touched (the thunk may look at
// anything), no call, no stack use. No jump of the game targets 0x1426D8BE3-0x1426D8BE7 (all rel32 of the executable
// sections of the file, the function's rel8 and "no indirect jump in the function" checked; the one rel32 match
// 0x1426DA560 -> 0x1426D8BE5 is the imm32 of `and esi,0xFEFFFFFF`, not a jump).
// What 0x1433A8E00 does with the pieces is the grenade way of v0.14 (same call, same R): every bit is checked on its
// own (ped tags, part data, "bones still on"), a refused bit does not disturb the others.
// The cave page holds its own counters and switches and refers to nothing in this plugin: it stays valid without us.
// starts behind the imm32 that explosion_ansatz changes (0x1426D8BC9..CC); the 9 bytes at 0x1426D8BE8 are wildcards
constexpr const char* kSigRollCave =
    "84 C0 75 11 48 8D 8C 24 E0 00 00 00 48 23 51 60 E8 ?? ?? ?? ?? 8B 05 ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? 48 8B 04 C1 "
    "80 B8 08 00 00 00 00 75 05 E8";
constexpr int kRollSiteOffset = 21;  // 0x1426D8BE2 inside the signature (which starts at 0x1426D8BCD)
constexpr std::size_t kRollSiteSize = 6;  // mov eax,[rip+disp32]
constexpr std::uint8_t kRollHead[2] = {0x8B, 0x05};
std::uint8_t g_rollOriginal[kRollSiteSize] = {};  // the six bytes as read at the site (for the way back)
// the game's own "is this an impact weapon" test inside 0x1426DFFE0: mov ecx,edi ; mov rdx,rbx ; call <copy> ;
// mov eax,[rbx] ; cmp eax,CEF2385B ; je ; cmp eax,2335D2E1 ; jne ; ... ; cmp eax,4C9EF866. <copy> must be `mov [rdx],ecx ; ret`.
constexpr const char* kSigRollWeapons =
    "89 F9 48 89 DA E8 ?? ?? ?? ?? 8B 03 3D 5B 38 F2 CE 74 07 3D E1 D2 35 23 75 0E 4D 85 F6 75 ?? C5 F8 57 C0 E9 ?? ?? ?? ?? 3D "
    "66 F8 9E 4C";
constexpr std::uint8_t kRollCopyHead[3] = {0x89, 0x0A, 0xC3};
// data behind the code (code < 0x200)
constexpr std::size_t kRollCode = 0x200, kRollPass = 0x200, kRollTear = 0x208, kRollBreak = 0x210, kRollSlow = 0x218,
                      kRollMe = 0x220, kRollToggle = 0x228, kRollPlayer = 0x230, kRollArmed = 0x238, kRollHalf = 0x239;
std::uint8_t* g_rollSite = nullptr;

// <roll-cave-emitter>  (pure function: bytes of the cave for a cave at `cave` that loads eax from `load` and returns to
// `back`; checked offline by disassembling and by running it against a test frame before v0.16.1 was built)
std::size_t EmitRollCave(std::uint8_t* code, std::size_t cap, std::int64_t cave, std::int64_t back, std::uint64_t load) {
    enum { kOut, kVeh, kTearIt, kBreakIt, kSlowIt, kMeIt, kLabels };
    std::size_t n = 0, label[kLabels] = {}, fixAt[16] = {};
    int fixTo[16] = {}, fixes = 0;
    auto put = [&](std::initializer_list<int> b) {
        for (int x : b) {
            if (n < cap) code[n] = static_cast<std::uint8_t>(x);
            ++n;
        }
    };
    auto put32 = [&](std::int64_t v) {
        const auto d = static_cast<std::int32_t>(v);
        if (n + 4 <= cap) std::memcpy(code + n, &d, 4);
        n += 4;
    };
    // disp32 of a RIP-relative operand; `tail` = bytes of the instruction behind the disp32 (an imm8)
    auto data = [&](std::size_t off, int tail) { put32(static_cast<std::int64_t>(off) - static_cast<std::int64_t>(n + 4 + static_cast<std::size_t>(tail))); };
    auto jump = [&](std::initializer_list<int> op, int to) {  // rel32 jump to a label, patched at the end
        put(op);
        fixAt[fixes] = n, fixTo[fixes] = to, ++fixes;
        n += 4;
    };
    auto count = [&](std::size_t off) { put({0xF0, 0x48, 0xFF, 0x05}), data(off, 0); };  // lock inc qword [counter]
    auto limb = [&](std::uint32_t fracture, std::uint32_t pieces) {
        put({0xF7, 0xC0}), put32(fracture);                                  // test eax, fracture bits of this limb
        put({0x74, 0x0C});                                                   // jz +12 (over the or)
        put({0x48, 0x81, 0x8C, 0x24, 0x40, 0x01, 0x00, 0x00}), put32(pieces);  // or qword [rsp+0x140], pieces
    };
    put({0x48, 0x8B, 0x84, 0x24, 0x40, 0x01, 0x00, 0x00});  // mov rax,[rsp+0x140]      the piece mask R+0x60
    put({0xF7, 0xC0}), put32(0x7F8000);                     // test eax,0x7F8000        fracture pieces 0xF..0x16
    jump({0x0F, 0x84}, kOut);                               // jz out
    put({0x48, 0x8B, 0x44, 0x24, 0x48});                    // mov rax,[rsp+0x48]       E (weapon at +0x7C)
    put({0x81, 0x78, 0x7C}), put32(0x2335D2E1);             // cmp dword [rax+0x7C],2335D2E1
    jump({0x0F, 0x84}, kVeh);
    put({0x81, 0x78, 0x7C}), put32(0xCEF2385B);             // cmp dword [rax+0x7C],CEF2385B
    jump({0x0F, 0x84}, kVeh);
    put({0x81, 0x78, 0x7C}), put32(0x4C9EF866);             // cmp dword [rax+0x7C],4C9EF866
    jump({0x0F, 0x85}, kOut);                               // jne out
    label[kVeh] = n;
    count(kRollPass);                                       // lock inc [passes]
    put({0x48, 0x8B, 0x44, 0x24, 0x58});                    // mov rax,[rsp+0x58]       the ped
    put({0x48, 0x3B, 0x05}), data(kRollPlayer, 0);          // cmp rax,[player]
    jump({0x0F, 0x84}, kMeIt);                              // je: never on the player's own ped
    put({0x80, 0x3D}), data(kRollArmed, 1), put({0x00});    // cmp byte [armed],0
    jump({0x0F, 0x84}, kSlowIt);                            // je: below the speed limit
    put({0x80, 0x3D}), data(kRollHalf, 1), put({0x00});     // cmp byte [half],0
    jump({0x0F, 0x84}, kTearIt);                            // je: mode "always"
    put({0xF0, 0x48, 0x0F, 0xBA, 0x3D}), data(kRollToggle, 1), put({0x00});  // lock btc qword [toggle],0 (CF = old bit)
    jump({0x0F, 0x82}, kBreakIt);                           // jc: every second event stays a fracture
    label[kTearIt] = n;
    count(kRollTear);
    put({0x48, 0x8B, 0x84, 0x24, 0x40, 0x01, 0x00, 0x00});  // mov rax,[rsp+0x140]
    limb(0x018000, 0x38);                                   // 0xF / 0x10  -> 3,4,5     left arm
    limb(0x060000, 0x1C0);                                  // 0x11 / 0x12 -> 6,7,8     right arm
    limb(0x180000, 0xE00);                                  // 0x13 / 0x14 -> 9,10,11   left leg
    limb(0x600000, 0x7000);                                 // 0x15 / 0x16 -> 12,13,14  right leg
    put({0x48, 0x81, 0xA4, 0x24, 0x40, 0x01, 0x00, 0x00}), put32(static_cast<std::int32_t>(0xFF807FFFu));  // and qword [rsp+0x140],~0x7F8000
    jump({0xE9}, kOut);
    label[kBreakIt] = n;
    count(kRollBreak);
    jump({0xE9}, kOut);
    label[kSlowIt] = n;
    count(kRollSlow);
    jump({0xE9}, kOut);
    label[kMeIt] = n;
    count(kRollMe);
    label[kOut] = n;
    put({0x48, 0xB8});                                      // mov rax, load           the replaced instruction:
    for (int i = 0; i < 8; ++i) put({static_cast<int>(load >> (8 * i) & 0xFF)});
    put({0x8B, 0x00});                                      // mov eax,[rax]            mov eax,[rip+x] with its absolute address
    put({0xE9}), put32(back - (cave + static_cast<std::int64_t>(n) + 4));  // jmp 0x1426D8BE8
    for (int i = 0; i < fixes; ++i) {
        const auto d = static_cast<std::int32_t>(static_cast<std::int64_t>(label[fixTo[i]]) - static_cast<std::int64_t>(fixAt[i] + 4));
        if (fixAt[i] + 4 <= cap) std::memcpy(code + fixAt[i], &d, 4);
    }
    return n;  // > cap = did not fit, nothing usable
}
// </roll-cave-emitter>

std::uint64_t RollCount(std::size_t off) {
    return g_roll ? static_cast<std::uint64_t>(*reinterpret_cast<volatile LONG64*>(g_roll + off)) : 0;
}
// same pointer and same reason as SetCavePlayer: the cave leaves the player's own ped to the game
void SetRollPlayer(const Ref& me) {
    if (!g_roll) return;
    InterlockedExchange64(reinterpret_cast<volatile LONG64*>(g_roll + kRollPlayer),
                          static_cast<LONG64>(reinterpret_cast<std::uintptr_t>(shvi::entity_ptr(me))));
}
bool g_rollArmed = false;
void SetRollArmed(bool on) {  // one byte the cave reads with `cmp byte [armed], 0`
    if (!g_roll) return;
    g_rollArmed = on;
    *reinterpret_cast<volatile std::uint8_t*>(g_roll + kRollArmed) = on ? 1 : 0;
}

void ApplyRollCave() {
    std::uint8_t* hit = nullptr;
    int hits = FindSig(kSigRollCave, &hit);
    if (hits != 1) return Log("fahrzeug-wurf-glied: FEHLER signatur %d mal gefunden (erwartet 1) - nichts geaendert", hits);
    std::uint8_t* site = hit + kRollSiteOffset;
    if (std::memcmp(site, kRollHead, sizeof(kRollHead)) != 0)
        return Log("fahrzeug-wurf-glied: FEHLER an %ls+0x%llX steht nicht mov eax,[rip+x] - nichts geaendert", g_mod.name,
                   static_cast<unsigned long long>(site - g_mod.base));
    std::uint8_t original[kRollSiteSize];
    std::memcpy(original, site, sizeof(original));
    std::uint8_t* load = RipTarget(site + 2, 4);  // what the replaced instruction reads: site + 6 + disp32
    MEMORY_BASIC_INFORMATION loadInfo{};
    if (!VirtualQuery(load, &loadInfo, sizeof loadInfo) || loadInfo.State != MEM_COMMIT ||
        (loadInfo.Protect & (PAGE_NOACCESS | PAGE_GUARD)) || load < g_mod.base)
        return Log("fahrzeug-wurf-glied: FEHLER das ziel des ersetzten befehls (%p) ist nicht lesbar - nichts geaendert",
                   static_cast<void*>(load));
    std::uint8_t* weapons = nullptr;
    hits = FindSig(kSigRollWeapons, &weapons);
    if (hits != 1) return Log("fahrzeug-wurf-glied: FEHLER aufprall-waffen-signatur %d mal gefunden - nichts geaendert", hits);
    if (std::memcmp(RipTarget(weapons + 6, 4), kRollCopyHead, sizeof(kRollCopyHead)) != 0)
        return Log("fahrzeug-wurf-glied: FEHLER die waffen-abfrage des spiels vergleicht nicht den rohen hash - nichts geaendert");
    std::uint8_t* cave = AllocNear(site);
    if (!cave) return Log("fahrzeug-wurf-glied: FEHLER kein freier speicher in +-2 GB um die stelle - nichts geaendert");
    std::uint8_t code[kRollCode] = {};
    const std::size_t n = EmitRollCave(code, sizeof(code), reinterpret_cast<std::int64_t>(cave),
                                       reinterpret_cast<std::int64_t>(site) + static_cast<std::int64_t>(kRollSiteSize),
                                       reinterpret_cast<std::uint64_t>(load));
    if (n > sizeof(code)) {
        VirtualFree(cave, 0, MEM_RELEASE);
        return Log("fahrzeug-wurf-glied: FEHLER hoehle zu gross (%zu bytes) - nichts geaendert", n);
    }
    std::memcpy(cave, code, sizeof(code));
    cave[kRollHalf] = g_set.rollLimb == 2 ? 1 : 0;
    cave[kRollArmed] = g_set.rollKmh <= 0 ? 1 : 0;  // with a speed limit: unarmed until the plugin has seen the speed
    FlushInstructionCache(GetCurrentProcess(), cave, kCaveSize);

    std::uint8_t jump[kRollSiteSize] = {0xE9, 0, 0, 0, 0, 0x90};
    const auto d = static_cast<std::int32_t>(cave - (site + 5));
    std::memcpy(jump + 1, &d, 4);
    DWORD error = 0;
    if (!WriteCodeStopped(site, jump, sizeof(jump), site + 1, site + kRollSiteSize, &error)) {
        VirtualFree(cave, 0, MEM_RELEASE);  // nothing points at it
        return Log("fahrzeug-wurf-glied: FEHLER schreiben nicht moeglich (%s %lu) - nichts geaendert",
                   error ? "VirtualProtect" : "ein thread stand 20 mal in der stelle", error);
    }
    std::memcpy(g_rollOriginal, original, sizeof(g_rollOriginal));
    g_roll = cave;
    g_rollSite = site;
    g_rollArmed = g_set.rollKmh <= 0;
    char speed[48];
    if (g_set.rollKmh > 0) std::snprintf(speed, sizeof(speed), "ab %d km/h", g_set.rollKmh);
    else std::snprintf(speed, sizeof(speed), "ohne tempo-grenze");
    Log("fahrzeug-wurf-glied: an (%s), %ls+0x%llX hoehle bei %p (%zu bytes), %s, bruch-stueck 0xF..0x16 -> alle drei stuecke des "
        "glieds, aufprall-waffen-abfrage %ls+0x%llX, ersetzter befehl liest %ls+0x%llX, vorher %02X %02X %02X %02X %02X %02X, "
        "gelesen %02X %02X %02X %02X %02X %02X, dahinter %02X %02X %02X %02X %02X",
        g_set.rollLimb == 2 ? "halb" : "immer", g_mod.name, static_cast<unsigned long long>(site - g_mod.base),
        static_cast<void*>(cave), n, speed, g_mod.name, static_cast<unsigned long long>(weapons - g_mod.base), g_mod.name,
        static_cast<unsigned long long>(load - g_mod.base), original[0], original[1], original[2], original[3], original[4],
        original[5], site[0], site[1], site[2], site[3], site[4], site[5], site[6], site[7], site[8], site[9], site[10]);
}

void RestoreRollCave() {
    if (!g_rollSite) return;
    std::uint8_t jump[5] = {0xE9, 0, 0, 0, 0};
    const auto d = static_cast<std::int32_t>(g_roll - (g_rollSite + 5));
    std::memcpy(jump + 1, &d, 4);
    DWORD error = 0;
    // as RestoreCave: only if the jump is still ours; the page is freed only after the original is back and a second
    // stopped pass found no thread inside it (the cave calls nothing, a thread is in it for a few instructions only)
    const bool ours = std::memcmp(g_rollSite, jump, 5) == 0;
    std::uint8_t* cave = g_roll;
    if (ours && WriteCodeStopped(g_rollSite, g_rollOriginal, kRollSiteSize, g_rollSite + 1, g_rollSite + kRollSiteSize, &error)) {
        Sleep(50);
        if (WriteCodeStopped(g_rollSite, g_rollOriginal, kRollSiteSize, g_rollSite + 1, g_rollSite + kRollSiteSize, &error)) {
            g_roll = nullptr;
            VirtualFree(cave, 0, MEM_RELEASE);
        }
    }  // else: the jump stays and so does the cave (it needs nothing from this plugin)
    g_rollSite = nullptr;
    g_roll = nullptr;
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
                // v0.14: glied_ansatz = flag 0x40 at [[W+0x30]+0x10]+0x16E, what 0x1426E03E0 tests (12. Lesung): 0 = the game
                // strips pieces 5/8/11/14 from this blast-class weapon unless explosion_ansatz is on. Read only.
                Log("waffe %08X variante %08X gruppe=%08X art=%u tabelle=%08X glied_ansatz=%u", hash, Rd<std::uint32_t>(w + 0x20), group,
                    Rd<std::uint32_t>(Rd<std::uintptr_t>(w + 0x10) + 0x1C), gd ? Rd<std::uint32_t>(gd + 8) : 0u,
                    (Rd<std::uint8_t>(Rd<std::uintptr_t>(Rd<std::uintptr_t>(w + 0x30) + 0x10) + 0x16E) & 0x40u) >> 6);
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

// ---------------------------------------------------------------- vehicle lab (v0.11, ini messung_fahrzeug=1, needs log=1)
// Proves in one run where a vehicle death loses its limb (recherche-sperre.md "9. Lesung"). Read only, no game calls:
//   impact component  = the game's 0x1450F21C0(id): same ECS tables as 0x144EDA820 (limb lab), row +0x38, pool +0x380/+0x388
//   comp+0xA60 (u32)  = game ms of the last PREPARED impact tear: written only after 0x142D7B1D0 said "tearable" and the
//                       mask was built (0x14382AFD4); a new value = "the game prepared a tear on this ped"
//   game ms           = u32 global read by 0x144DC06C0 (the "ms since" helper of the 500-ms check)
//   ped state         = u8 table of 0x144E23950 (5/6 = what the order worker 0x144BC489D demands)
//   speed             = GET_VEHICLE_PED_IS_USING + GET_ENTITY_SPEED (polizei-hilft polizei_hilft.cpp:271/684, in game)
// A death with "abriss_vorbereitet=ja" and no limb off -> the order worker threw the tear away (fixed by fahrzeug_aufprall);
// "nein" -> the collision never prepared one (contact part not a limb piece, 500-ms lock, |impact| <= 15) -> look elsewhere.
constexpr const char* kSigImpactComp =
    "89 C8 25 00 00 3E 00 3D 00 00 06 00 75 ?? 81 E1 FF FF 01 00 0F AF 0D ?? ?? ?? ?? 48 8B 05 ?? ?? ?? ?? 83 C1 38 0F B7 "
    "04 48 48 3D FF FF 00 00 74 ?? 48 8B 0D ?? ?? ?? ?? 48 0F AF 81 88 03 00 00 48 03 81 80 03 00 00 C3";
constexpr const char* kSigGameTime = "8B 15 ?? ?? ?? ?? E9 05 00 00 00 CC CC CC CC CC 89 C8 F7 D8 39 D1 F7 D1 0F 47 C1 01 D0 C3";
constexpr const char* kSigPedState = "81 E1 FF FF 01 00 81 F9 FF FF 01 00 74 0C 48 8B 05 ?? ?? ?? ?? 0F B6 04 08 C3";
// v0.12: missing-parts mask. 0x1433A8E00 ends with 0x145CEEFC0(ped, mask): D+0x180 |= the pieces it really applied
// (D = [comp+0x20], comp = 0x145049640(id), same code and table as 0x144DB7B80, which 0x141328020 uses to read it).
// Bits: 1 head, 3..14 limb sections (3 per limb), 0xF..0x16 whole limb / lower limb (10. Lesung).
//   idx = (id >> 17) & 0x1F; E = T + idx*0x238; n = u32[E+0x14]; col = u8[E+0x4D] (0xFF none);
//   slot = u16[u64[E+0x20] + ((id & 0x1FFFF)*n + col)*2] (0xFFFF none); P = u64[E+0x30]; comp = [P+col*16] + slot*[P+col*16+8]
constexpr const char* kSigPartsComp =
    "B8 11 05 00 00 48 8D 15 ?? ?? ?? ?? C4 E2 78 F7 C1 4C 69 C0 38 02 00 00 41 8B 44 10 14 85 C0 74 ?? 4C 01 C2 44 0F B6 "
    "42 4D 41 81 F8 FF 00 00 00 74 ?? 81 E1 FF FF 01 00 4C 8B 4A 20 0F AF C1 44 01 C0 41 0F B7 04 41 48 3D FF FF 00 00 75 "
    "03 31 C0 C3 48 8B 4A 30";
constexpr std::uint64_t kWholeLimbBits = 0xFFull << 15;  // pieces 0xF..0x16
constexpr std::uint64_t kSectionBits = 0xFFFull << 3;    // pieces 3..14
constexpr std::uint64_t kAttachBits = 0x1248;            // sections 3/6/9/12 next to the body (the game's own mask, 0x140D0DA94)
// v0.13: the gore keeper (recherche-aufprall-anzeige.md, 11. Lesung). 0x14582EA09:
//   mov eax,[rcx+0xCCC]; mov rsi,rcx; test rax,rax; je; mov rdi,[rip+x] (= [0x14AB56D88]); mov rbx,[rsi+0xCD0]
// Signature checked offline 11.12.2026: 1 hit in .text. The keeper holds per ped the bones that were entered when a piece
// was applied (0x1433AA720) - what 0x1433A9730 asks for "is this piece still on?". Read only.
constexpr const char* kSigGoreKeeper = "8B 81 CC 0C 00 00 48 89 CE 48 85 C0 74 ?? 48 8B 3D ?? ?? ?? ?? 48 8B 9E D0 0C 00 00";
std::uintptr_t g_iStride = 0, g_iTable = 0, g_iPool = 0, g_gameTime = 0, g_stateTable = 0, g_partsTable = 0, g_keeperGlobal = 0;
bool g_carLab = false, g_hasSpeed = false;
bool g_blastTrack = false;  // v0.13: the blast tracker runs (explosion lab and/or aimed bone)
int g_tears = 0, g_tearWhole = 0, g_tearSection = 0, g_tearNone = 0, g_tearAttach = 0, g_tearKeeper = 0;

void ResolveParts() {  // tables both labs read; each signature must match exactly once, else the value stays "unknown"
    std::uint8_t* hit = nullptr;
    if (!g_partsTable && FindSig(kSigPartsComp, &hit) == 1)
        g_partsTable = reinterpret_cast<std::uintptr_t>(RipTarget(hit + 8, 4));  // lea rdx, [rip+x] -> table T
    if (!g_keeperGlobal && FindSig(kSigGoreKeeper, &hit) == 1)
        g_keeperGlobal = reinterpret_cast<std::uintptr_t>(RipTarget(hit + 17, 4));  // mov rdi, [rip+x] -> u64 V
}

void ResolveCarLab() {
    std::uint8_t* hit = nullptr;
    int n = FindSig(kSigImpactComp, &hit);
    if (n != 1) return Log("fahrzeug-messung: FEHLER komponenten-signatur %d mal gefunden - messung aus", n), void(g_carLab = false);
    g_iStride = reinterpret_cast<std::uintptr_t>(RipTarget(hit + 0x17, 4));  // imul ecx, [rip+x] -> u32
    g_iTable = reinterpret_cast<std::uintptr_t>(RipTarget(hit + 0x1E, 4));   // mov rax, [rip+x]  -> u64 table
    g_iPool = reinterpret_cast<std::uintptr_t>(RipTarget(hit + 0x34, 4));    // mov rcx, [rip+x]  -> u64 P
    const std::uint8_t* comp = hit;
    n = FindSig(kSigGameTime, &hit);
    if (n == 1) g_gameTime = reinterpret_cast<std::uintptr_t>(RipTarget(hit + 2, 4));
    n = FindSig(kSigPedState, &hit);
    if (n == 1) g_stateTable = reinterpret_cast<std::uintptr_t>(RipTarget(hit + 17, 4));
    ResolveParts();
    g_hasSpeed = shvi::native_exists("GET_ENTITY_SPEED") && shvi::native_exists("GET_VEHICLE_PED_IS_USING");
    Log("fahrzeug-messung: an, komponente %ls+0x%llX, spielzeit %s, zustand %s, tempo %s, teile %s, verwalter %s, quetsch-eintraege "
        "komp+0xA70 (nur lesen), ruecksetzer %s",
        g_mod.name, static_cast<unsigned long long>(comp - g_mod.base), g_gameTime ? "ok" : "FEHLT", g_stateTable ? "ok" : "FEHLT",
        g_hasSpeed ? "ok" : "FEHLT", g_partsTable ? "ok" : "FEHLT", g_keeperGlobal ? "ok" : "FEHLT",
        g_gameTime ? "erkannt" : "NICHT erkennbar (spielzeit fehlt)");
}

std::uint32_t PedId(const Ref& ped) {
    const auto p = reinterpret_cast<std::uintptr_t>(shvi::entity_ptr(ped));
    return p ? Rd<std::uint32_t>(p + 0x9C) : 0x1FFFFu;
}
std::uintptr_t ImpactComp(std::uint32_t id) {  // = 0x1450F21C0(id), rebuilt with ReadProcessMemory
    if ((id & 0x3E0000u) != 0x60000u || !g_iPool) return 0;
    const std::uint32_t row = (id & 0x1FFFFu) * Rd<std::uint32_t>(g_iStride) + 0x38;
    const auto slot = Rd<std::uint16_t>(Rd<std::uintptr_t>(g_iTable) + 2ull * row);
    if (slot == 0xFFFF) return 0;
    const auto P = Rd<std::uintptr_t>(g_iPool);
    return P ? Rd<std::uintptr_t>(P + 0x380) + slot * Rd<std::uint64_t>(P + 0x388) : 0;
}
int PedState(std::uint32_t id) {  // = 0x144E23950(id); -1 = unknown
    const std::uint32_t i = id & 0x1FFFFu;
    const auto table = g_stateTable ? Rd<std::uintptr_t>(g_stateTable) : 0;
    return (i == 0x1FFFFu || !table) ? -1 : Rd<std::uint8_t>(table + i);
}
bool PartsMask(std::uint32_t id, std::uint64_t* out) {  // = [[0x144DB7B80(id)+0x20]+0x180]; false = unknown
    *out = 0;
    if (!g_partsTable || (id & 0x1FFFFu) == 0x1FFFFu) return false;
    const std::uintptr_t E = g_partsTable + ((id >> 17) & 0x1Fu) * 0x238ull;
    const auto n = Rd<std::uint32_t>(E + 0x14);
    const auto col = Rd<std::uint8_t>(E + 0x4D);
    if (!n || col == 0xFF) return false;
    const std::uint32_t row = (id & 0x1FFFFu) * n + col;  // 32-bit like the game (imul eax, ecx; add eax, r8d)
    const auto slot = Rd<std::uint16_t>(Rd<std::uintptr_t>(E + 0x20) + 2ull * row);
    if (slot == 0xFFFF) return false;
    const auto P = Rd<std::uintptr_t>(E + 0x30);
    if (!P) return false;
    const auto comp = Rd<std::uintptr_t>(P + 16ull * col) + slot * Rd<std::uint64_t>(P + 16ull * col + 8);
    const auto D = comp ? Rd<std::uintptr_t>(comp + 0x20) : 0;
    if (!D) return false;
    *out = Rd<std::uint64_t>(D + 0x180);
    return true;
}
const char* PartsKind(std::uint64_t bits) {
    return (bits & kWholeLimbBits) ? "ganzes_glied" : (bits & kSectionBits) ? "stueck" : bits ? "anderes" : "keins";
}
// v0.13: the class the 11. Lesung uses - "glied" = pieces 0xF..0x16 (booked, but maybe only "limb broken"),
// "abschnitt" = sections 3..14 (what bullets and blasts tear)
const char* PartsClass(std::uint64_t bits) {
    const bool limb = (bits & kWholeLimbBits) != 0, sec = (bits & kSectionBits) != 0;
    return limb && sec ? "glied+abschnitt" : limb ? "glied" : sec ? "abschnitt" : bits ? "anderes" : "keins";
}
// "0x9,0x13" = the numbers of the set bits (= piece numbers), "-" = none
const char* BitList(std::uint64_t bits) {
    static char buf[2][200];
    static int n = 0;
    char* b = buf[n++ % 2];
    int len = 0;
    b[0] = 0;
    for (int i = 0; i < 64 && len < 180; ++i)
        if (bits >> i & 1) len += std::snprintf(b + len, 200 - static_cast<std::size_t>(len), "%s0x%X", len ? "," : "", i);
    if (!len) std::snprintf(b, 200, "-");
    return b;
}
template <class T>
bool RdOk(std::uintptr_t a, T* out) {  // like Rd, but tells a failed read from a real 0
    SIZE_T got = 0;
    return a >= 0x10000 && ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<LPCVOID>(a), out, sizeof(T), &got) && got == sizeof(T);
}
// The ped's entry in the gore keeper = what the game's 0x140456DE0([V+0x10], u16 [V+0x18], ped) finds (linear search,
// 0x38 bytes per entry, key = ped pointer at +0). One ReadProcessMemory for the whole table; any failed read or an
// implausible count -> known = false ("verwalter=unbekannt"), never a crash.
struct KeeperInfo {
    bool known = false, found = false;
    std::uint32_t bones = 0;
    std::uint64_t mask = 0;
};
// v0.16: perTick = the caller runs once per ped in the 250-ms tick (teile-neu); then the table is read once per tick
// (g_keeperEpoch) instead of once per ped. Every other caller reads fresh.
std::uint32_t g_keeperEpoch = 1;
KeeperInfo Keeper(const Ref& ped, bool perTick = false) {
    KeeperInfo k;
    const auto p = reinterpret_cast<std::uintptr_t>(shvi::entity_ptr(ped));
    static std::vector<std::uint8_t> buf;
    static std::uint32_t epoch = 0;  // tick the buffer was read in (0 = read for one caller only)
    static bool ok = false;
    static std::uint16_t count = 0;
    if (!perTick || epoch != g_keeperEpoch) {
        ok = false;
        epoch = perTick ? g_keeperEpoch : 0;
        std::uintptr_t V = 0, entries = 0;
        if (g_keeperGlobal && RdOk(g_keeperGlobal, &V) && V && RdOk(V + 0x10, &entries) && RdOk(V + 0x18, &count) && count <= 4096 &&
            (!count || entries)) {
            buf.resize(static_cast<std::size_t>(count) * 0x38);
            SIZE_T got = 0;
            ok = !count || (ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<LPCVOID>(entries), buf.data(), buf.size(), &got) &&
                            got == buf.size());
        }
    }
    if (!p || !ok) return k;
    k.known = true;
    for (std::size_t i = 0; i < count; ++i) {
        const std::uint8_t* e = buf.data() + i * 0x38;
        std::uintptr_t key = 0;
        std::memcpy(&key, e, 8);
        if (key != p) continue;
        k.found = true;
        std::memcpy(&k.bones, e + 0xC, 4);
        std::memcpy(&k.mask, e + 0x28, 8);
        break;
    }
    return k;
}
const char* KeeperText(const KeeperInfo& k) {
    static char buf[2][96];
    static int n = 0;
    char* b = buf[n++ % 2];
    if (!k.known) std::snprintf(b, 96, "verwalter=unbekannt");
    else
        std::snprintf(b, 96, "verwalter_knochen=%u verwalter_maske=0x%llX%s", k.bones, static_cast<unsigned long long>(k.mask),
                      k.found ? "" : " (kein_eintrag)");
    return b;
}
std::int32_t Counter4(const Ref& ped);  // limb counter 4 (C+0x128), -1 = unknown; defined at the limb lab

// v0.15: the contact entries of the crush function 0x142D8AEE0 (recherche-quetsch-stufen.md, 13. Lesung). Read only.
//   L = [comp+0xA70], blocks = u32 [comp+0xA68] & 0x0FFFFFFF, block = 0x410 bytes: 16 control bytes (0x80 = free, the
//   game's own walk 0x142D8B4C2 skips exactly that value), then 16 entries of 0x40 bytes:
//   +0 body part number, +0x30 f32, +0x34 f32 value (grows while a wheel lies on the part, fracture stage at 10.0, tear
//   stage at 80..350), +0x38 u8 fracture mark (set once by the fracture stage, 0x142D8BE4D).
// One ReadProcessMemory per block; a failed read or an implausible size -> known = false ("quetsch=unbekannt").
struct CrushInfo {
    bool known = false;
    int entries = 0, marks = 0;  // used entries / entries whose fracture mark is set
    float top = -1.0f;           // highest value of all entries (-1 = none)
    int topPart = -1;            // body part number of that entry
};
CrushInfo Crush(std::uintptr_t C) {
    CrushInfo k;
    std::uint32_t blocks = 0;
    std::uintptr_t L = 0;
    if (!C || !RdOk(C + 0xA68, &blocks) || !RdOk(C + 0xA70, &L)) return k;
    blocks &= 0x0FFFFFFFu;
    if (blocks > 8 || (blocks && !L)) return k;  // more than 128 places: not the list we read in the game code
    static std::uint8_t block[0x410];
    for (std::uint32_t b = 0; b < blocks; ++b) {
        SIZE_T got = 0;
        if (!ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<LPCVOID>(L + b * 0x410ull), block, sizeof(block), &got) ||
            got != sizeof(block))
            return k;
        for (int i = 0; i < 16; ++i) {
            if (block[i] == 0x80) continue;
            const std::uint8_t* e = block + 0x10 + i * 0x40;
            float value = 0;
            std::memcpy(&value, e + 0x34, 4);
            if (!(value >= -1.5f && value < 1.0e7f)) continue;  // NaN or nonsense: not an entry as we know it
            ++k.entries;
            if (e[0x38] == 1) ++k.marks;
            if (value > k.top) k.top = value, k.topPart = e[0];
        }
    }
    k.known = true;
    return k;
}
int g_resets = 0, g_crushLines = 0, g_crushBreaks = 0, g_crushGone = 0;
int g_newLines = 0, g_newLimb = 0, g_newSection = 0, g_traceCrush = 0, g_traceStamp = 0, g_traceNone = 0;
int g_newFirst = 0, g_newSight = 0, g_newKeeper = 0, g_newRollTear = 0;  // v0.16: first bits / first sight / keeper grew / with a cave tear
// v0.16: what the vehicle-roll cave counted in this tick and the one before (tear, fracture kept by "halb", below the
// speed limit) - the piece bits of an event show up one tick later at the latest. All peds together, like the blast window.
std::uint64_t g_rollSeen[3] = {}, g_rollLast[3] = {}, g_rollWin[3] = {};
void RollTick() {
    const std::uint64_t cur[3] = {RollCount(kRollTear), RollCount(kRollBreak), RollCount(kRollSlow)};
    for (int i = 0; i < 3; ++i) {
        const std::uint64_t d = cur[i] - g_rollSeen[i];
        g_rollWin[i] = d + g_rollLast[i];
        g_rollLast[i] = d;
        g_rollSeen[i] = cur[i];
    }
}
std::uint32_t g_anyBlastMs = 0;  // last blast the tracker saw (trace for "teile-neu")
std::uint32_t g_lastShotMs = 0;  // last shot of the player (OnShot)

// player speed: every 100 ms, the highest value of the last 2 s counts (the impact itself slows the car down)
struct SpeedSample { std::uint32_t ms; float kmh; };
SpeedSample g_speed[24] = {};
int g_speedPos = 0;
void SampleSpeed(const Ref& me, std::uint32_t now) {
    const Ref veh = N::GET_VEHICLE_PED_IS_USING(me, false);
    const float ms = Valid(veh) ? N::GET_ENTITY_SPEED(veh) : N::GET_ENTITY_SPEED(me);
    g_speed[g_speedPos] = {now ? now : 1, ms * 3.6f};
    g_speedPos = (g_speedPos + 1) % 24;
}
float SpeedKmh(std::uint32_t now) {
    float best = -1.0f;
    for (const SpeedSample& s : g_speed)
        if (s.ms && now - s.ms <= 2000 && s.kmh > best) best = s.kmh;
    return best;
}

// v0.16: the vehicle-roll cave acts only while this is set = the player's vehicle (or the player on foot) was faster
// than fahrzeug_abriss_ab_kmh within the last 2 s. One byte in the cave page; no log line (it flips at every start).
void ArmRoll(std::uint32_t now) {
    if (!g_roll || g_set.rollKmh <= 0) return;  // no limit: armed since ApplyRollCave
    const bool on = SpeedKmh(now) >= static_cast<float>(g_set.rollKmh);
    if (on != g_rollArmed) SetRollArmed(on);
}

struct Probe {
    Ref ped{};
    std::uint32_t stamp = 0, seenMs = 0, tearMs = 0;
    int state = -1, aliveState = -1;
    bool known = false, comp = false;
    std::uint64_t parts = 0, tearParts = 0;  // v0.12: missing-parts mask now / before the last prepared tear
    bool partsKnown = false, tearOpen = false;
    // v0.13: limb counter 4 (blast tracker), impact comp +0x10 bit 0x40 and +0x4F0, keeper bones - now / before the tear
    std::int32_t c4 = -1;
    std::uint32_t flag40 = 0, t4F0 = 0, tearFlag40 = 0, tearT4F0 = 0;
    int tearKeeperBones = -1;
    // v0.15 crush lab: entries seen at the last tick, highest value since the last "quetsch" line, traces for "teile-neu"
    bool qKnown = false;
    int qEntries = 0, qMarks = 0, qPart = -1;
    float qLast = -1.0f, qMax = -1.0f, qLogged = -1.0f;
    std::uint32_t qLineMs = 0, qBreakMs = 0, qGoneMs = 0, resetMs = 0;
    // v0.16: last mask that was readable (an unhurt ped has none), keeper bones at the last tick, and the "teile-neu"
    // line that waits 500 ms for the keeper (the worker enters the bones after the mask bit is booked)
    bool maskEver = false, pendOpen = false;
    std::uint64_t maskLast = 0;
    int kBones = -1, pendBones = -1;
    std::uint32_t pendMs = 0;
    char pend[640] = {};
};
std::vector<Probe> g_probes;

// v0.16: writes the waiting "teile-neu" line with the keeper bones before -> now. "gestiegen" = the game entered bones
// for this ped = a piece was really taken off (11. Lesung: the mask bit alone only says "booked").
void FlushNew(Probe* pr, std::uint32_t now) {
    if (!pr->pendOpen) return;
    pr->pendOpen = false;
    const KeeperInfo k = Keeper(pr->ped, true);
    if (!k.known) return Log("%s verwalter=unbekannt nach_ms=%u", pr->pend, now - pr->pendMs);
    const bool more = static_cast<int>(k.bones) > (pr->pendBones > 0 ? pr->pendBones : 0);
    if (more) ++g_newKeeper;
    Log("%s verwalter_knochen=%d->%u (%s) verwalter_maske=0x%llX%s nach_ms=%u", pr->pend, pr->pendBones, k.bones,
        more ? "gestiegen" : "gleich", static_cast<unsigned long long>(k.mask), k.found ? "" : " (kein_eintrag)", now - pr->pendMs);
}

Probe* ProbePed(const Ref& p, std::uint32_t now, bool dead, float dist) {
    if (!g_carLab && !g_blastTrack) return nullptr;
    Probe* pr = nullptr;
    for (Probe& x : g_probes)
        if (Same(x.ped, p)) pr = &x;
    if (!pr) {
        g_probes.push_back({});
        pr = &g_probes.back();
        pr->ped = p;
    }
    const std::uint32_t gap = pr->known ? now - pr->seenMs : 0;  // ms since we looked at this ped the last time
    pr->seenMs = now;
    const std::uint32_t id = PedId(p);
    const std::uintptr_t C = ImpactComp(id);
    const int state = PedState(id);
    const std::uint32_t stamp = C ? Rd<std::uint32_t>(C + 0xA60) : 0;
    std::uint64_t parts = 0;
    const bool partsOk = PartsMask(id, &parts);
    // v0.12: result of the last prepared tear, 1 s later (the order worker runs after the collision): which pieces the
    // game really applied (D+0x180 new bits). "keins" = 0x1433A8E00 refused (or the ped was out of reach).
    // A second tear within that second closes the first one with the mask seen before it.
    // v0.15: comp+0xA60 has three writers (12. Lesung). The collision handler (0x14382AFD4) and 0x142D79AD7 write "now"
    // when they prepare a tear; the crush function writes "now - 500" when it drops a contact value (0x142D8CD1C). A stamp
    // that is already 500 ms old although we looked less than that ago can only be the reset - it is no prepared tear.
    const bool stampNew = pr->known && C && stamp != pr->stamp;
    const std::uint32_t stampAge = g_gameTime ? Rd<std::uint32_t>(g_gameTime) - stamp : 0u;
    const bool reset = stampNew && g_carLab && g_gameTime && stampAge >= 500 && stampAge < 600000 && stampAge > gap + 50;
    const bool newTear = stampNew && !reset;
    if (reset) {
        ++g_resets;
        pr->resetMs = now;
        Log("quetsch-ruecksetzer ped=%s vor_ms=%u takt_ms=%u zustand=%d tot=%d (stempel = jetzt-500 aus der quetsch-funktion, kein "
            "vorbereiteter abriss)",
            Id(p), stampAge, gap, state, dead ? 1 : 0);
    }
    // v0.15 crush lab: one line when the fracture stage ran (mark 0 -> 1), when an entry at fracture level or above is
    // gone (the tear stage erases its entry; so does the 10-s timeout), and at most once a second while the value moves.
    if (g_carLab) {
        const CrushInfo q = Crush(C);
        if (q.known) {
            if (q.top > pr->qMax) pr->qMax = q.top, pr->qPart = q.topPart;
            const bool broke = pr->qKnown && q.marks > pr->qMarks;
            const bool gone = pr->qKnown && pr->qLast >= 10.0f && q.entries < pr->qEntries;
            if (broke) pr->qBreakMs = now, ++g_crushBreaks;
            if (gone) pr->qGoneMs = now, ++g_crushGone;
            const bool moved = pr->qMax >= 1.0f && now - pr->qLineMs >= 1000 && std::fabs(pr->qMax - pr->qLogged) > 0.5f;
            if (broke || gone || moved) {
                ++g_crushLines;
                Log("quetsch ped=%s wert_max=%.1f wert_jetzt=%.1f teil=%d eintraege=%d->%d bruch_merker=%d->%d stufe=%s tempo=%.0f km/h "
                    "zustand=%d tot=%d teile=0x%llX",
                    Id(p), pr->qMax, q.top, pr->qPart, pr->qEntries, q.entries, pr->qMarks, q.marks,
                    broke ? "bruch" : gone ? "eintrag_weg(abriss_oder_ablauf)" : pr->qMax >= 10.0f ? "ueber_10" : "keine", SpeedKmh(now),
                    state, dead ? 1 : 0, static_cast<unsigned long long>(parts));
                pr->qLineMs = now;
                pr->qLogged = pr->qMax;
                pr->qMax = q.top;  // "wert_max" = highest value since the last line
                pr->qPart = q.topPart;
            }
            if (!q.entries && !pr->qEntries) pr->qMax = pr->qLogged = -1.0f;
            pr->qEntries = q.entries;
            pr->qMarks = q.marks;
            pr->qLast = q.top;
        }
        pr->qKnown = q.known;
        // every new piece bit, whoever set it, with the traces of the last second (the crush lab above ran first)
        // v0.16 (14. Lesung, point 4): an unhurt ped has no readable mask, so its FIRST bits never showed up here. Now:
        // compared with the last mask that was readable; none yet and the ped was seen before -> compared with 0
        // (basis=null); first sight of a ped that already has bits -> one line with basis=erstsicht (not counted as new).
        std::uint64_t fresh = 0;
        const char* basis = "vorher";
        if (partsOk) {
            if (pr->maskEver) fresh = parts & ~pr->maskLast;
            else if (pr->known) fresh = parts, basis = "null(maske_vorher_unlesbar)";
            else fresh = parts, basis = "erstsicht";
            pr->maskEver = true;
            pr->maskLast = parts;
        }
        if (pr->pendOpen && (fresh || now - pr->pendMs >= 500)) FlushNew(pr, now);
        if (fresh) {
            const bool tCrush = pr->qBreakMs && now - pr->qBreakMs <= 1000, tGone = pr->qGoneMs && now - pr->qGoneMs <= 1000;
            const bool tStamp = newTear || (pr->tearMs && now - pr->tearMs <= 1500);
            const bool tReset = pr->resetMs && now - pr->resetMs <= 1500;
            const bool tBlast = g_anyBlastMs && now - g_anyBlastMs <= 1500, tShot = g_lastShotMs && now - g_lastShotMs <= 1000;
            const bool sight = !pr->known;
            // what the vehicle-roll cave did in this tick or the one before, read for the class of this line
            const char* rollDid = !g_roll ? "aus"
                                  : (fresh & kSectionBits) && g_rollWin[0] ? "abriss"
                                  : (fresh & kWholeLimbBits) && g_rollWin[1] ? "bruch"
                                  : (fresh & kWholeLimbBits) && g_rollWin[2] ? "unter_tempo"
                                  : "keine";
            if (sight) ++g_newSight;
            else {
                ++g_newLines;
                if (basis[0] == 'n') ++g_newFirst;
                if (fresh & kWholeLimbBits) ++g_newLimb;
                if (fresh & kSectionBits) ++g_newSection;
                if (tCrush || tGone) ++g_traceCrush;
                if (tStamp) ++g_traceStamp;
                if (!tCrush && !tGone && !tStamp && !tBlast && !tShot) ++g_traceNone;
                if (g_roll && (fresh & kSectionBits) && g_rollWin[0]) ++g_newRollTear;
            }
            std::snprintf(pr->pend, sizeof(pr->pend),
                          "teile-neu ped=%s neu=0x%llX nr=%s klasse=%s spur=%s%s%s%s%s%s%s quetsch=%s wert_jetzt=%.1f merker=%d "
                          "tempo=%.0f km/h zustand=%d tot=%d dist=%.1f basis=%s wurf_hoehle=%s wurf_fenster=+%llu/+%llu/+%llu",
                          Id(p), static_cast<unsigned long long>(fresh), BitList(fresh), PartsClass(fresh), tCrush ? "quetsch_bruch " : "",
                          tGone ? "quetsch_eintrag_weg " : "", tStamp ? "aufprall_stempel " : "", tReset ? "quetsch_ruecksetzer " : "",
                          tBlast ? "explosion " : "", tShot ? "schuss " : "",
                          (tCrush || tGone || tStamp || tReset || tBlast || tShot) ? "" : "keine", pr->qKnown ? "gelesen" : "unbekannt",
                          pr->qLast, pr->qMarks, SpeedKmh(now), state, dead ? 1 : 0, dist, basis, rollDid,
                          static_cast<unsigned long long>(g_rollWin[0]), static_cast<unsigned long long>(g_rollWin[1]),
                          static_cast<unsigned long long>(g_rollWin[2]));
            pr->pendOpen = true;  // written by FlushNew 500 ms later, with the keeper bones before -> after
            pr->pendMs = now;
            pr->pendBones = pr->kBones;
        }
        const KeeperInfo kNow = Keeper(p, true);
        pr->kBones = kNow.known ? static_cast<int>(kNow.bones) : -1;
    }
    if (pr->tearOpen && (now - pr->tearMs >= 1000 || newTear)) {
        pr->tearOpen = false;
        const std::uint64_t seen = newTear ? pr->parts : parts;
        const std::uint64_t added = (newTear || partsOk) ? seen & ~pr->tearParts : 0;
        const char* kind = PartsKind(added);
        if (added & kWholeLimbBits) ++g_tearWhole;
        else if (added & kSectionBits) ++g_tearSection;
        else ++g_tearNone;
        // v0.13 (11. Lesung): the mask bit only says "booked". Piece numbers, class, the ped's keeper entry (bones the
        // game entered for it) and the impact comp fields 0x1433A9B50 writes at its end show what really happened.
        const KeeperInfo keeper = Keeper(p);
        if (added & kAttachBits) ++g_tearAttach;
        if (keeper.known && static_cast<int>(keeper.bones) > (pr->tearKeeperBones > 0 ? pr->tearKeeperBones : 0)) ++g_tearKeeper;
        Log("aufprall-ergebnis ped=%s teile_neu=0x%llX (%s) teile_jetzt=0x%llX ganzes_glied=%s fix_glied=%s teile_nr=%s klasse=%s "
            "rumpfnah=%s %s verwalter_knochen_vorher=%d dist=%.1f aufprall_bit40=%u->%u aufprall_4F0=%u->%u",
            Id(p), static_cast<unsigned long long>(added), kind, static_cast<unsigned long long>(seen),
            (added & kWholeLimbBits) ? "ja" : "nein", g_carWhole.imm ? (g_set.carWhole == 2 ? "immer" : "halb") : "aus",
            BitList(added), PartsClass(added), (added & kAttachBits) ? "ja" : "nein", KeeperText(keeper), pr->tearKeeperBones, dist,
            pr->tearFlag40, C ? (Rd<std::uint8_t>(C + 0x10) & 0x40u) >> 6 : 0u, pr->tearT4F0, C ? Rd<std::uint32_t>(C + 0x4F0) : 0u);
    }
    if (newTear) {
        pr->tearMs = now;
        pr->tearOpen = true;  // v0.16: an unreadable mask before the tear counts as 0 (pr->parts is 0 then)
        pr->tearParts = pr->parts;
        pr->tearFlag40 = pr->flag40;  // values of the tick before the tear (<= 250 ms old)
        pr->tearT4F0 = pr->t4F0;
        const KeeperInfo keeper = Keeper(p);  // may already hold the new bones if the order worker ran in this tick
        pr->tearKeeperBones = keeper.known ? static_cast<int>(keeper.bones) : -1;
        ++g_tears;
        Log("aufprall-abriss vorbereitet ped=%s vor_ms=%u tempo=%.0f km/h zustand_vorher=%d jetzt=%d tot=%d teile_vorher=0x%llX fix=%s "
            "quelle=%s",
            Id(p), stampAge, SpeedKmh(now), pr->aliveState, state, dead ? 1 : 0, static_cast<unsigned long long>(pr->parts),
            g_carImpact ? "an" : "aus",
            !g_gameTime ? "unbekannt" : stampAge >= 500 ? "unklar(takt_zu_lang)" : "aufprall(handler_oder_0x142D78DD0)");
    }
    pr->parts = parts;
    pr->partsKnown = partsOk;
    pr->flag40 = C ? (Rd<std::uint8_t>(C + 0x10) & 0x40u) >> 6 : 0u;
    pr->t4F0 = C ? Rd<std::uint32_t>(C + 0x4F0) : 0u;
    if (g_blastTrack) pr->c4 = Counter4(p);
    if (!dead) pr->aliveState = state;
    pr->state = state;
    pr->stamp = stamp;
    pr->comp = C != 0;
    pr->known = true;
    return pr;
}
void PruneProbes(std::uint32_t now) {
    for (std::size_t i = 0; i < g_probes.size();) {
        Probe& x = g_probes[i];
        if (x.pendOpen && now - x.pendMs >= 500) FlushNew(&x, now);  // also for peds that were not looked at again
        if (now - x.seenMs > 5000) g_probes.erase(g_probes.begin() + static_cast<std::ptrdiff_t>(i));
        else ++i;
    }
}

int g_blasts = 0, g_blastLines = 0, g_blastSection = 0, g_blastWhole = 0, g_blastGone = 0, g_blastOn = 0, g_blastNoEvent = 0,
    g_blastUnknown = 0;  // v0.13 explosion lab, filled by the blast tracker below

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
std::uint32_t g_statMs = 0;

void TrackDeaths(const Ref& me, std::uint32_t now) {
    ++g_keeperEpoch;  // v0.16: the per-tick keeper read is done anew
    if (!g_keeperEpoch) g_keeperEpoch = 1;
    RollTick();
    int n = shvi::world_get_all(SHVI_ENTITY_PED, g_buf.data(), static_cast<int>(g_buf.size()));
    if (n < 0) n = 0;
    std::vector<Ref> alive;
    for (int i = 0; i < n; ++i) {
        const Ref p = g_buf[static_cast<std::size_t>(i)];
        if (!Valid(p) || Same(p, me)) continue;
        const float d2 = Dist2(p, me);
        if (d2 > kRadius * kRadius) continue;
        const bool dead = N::IS_ENTITY_DEAD(p);
        const Probe* pr = ProbePed(p, now, dead, std::sqrt(d2));  // vehicle lab / blast tracker (null when both off)
        if (!dead) {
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
        if (!pr || !g_carLab) {
            Log("tod ped=%s ursache=%08X gruppe=%08X", Id(p), cause, cause ? N::GET_WEAPONTYPE_GROUP(cause) : 0u);
            continue;
        }
        // abriss_vorbereitet: the game prepared an impact tear on this ped within the last 3 s (comp+0xA60 changed)
        Log("tod ped=%s ursache=%08X gruppe=%08X tempo=%.0f km/h zustand_vorher=%d abriss_vorbereitet=%s%s teile=0x%llX (%s) fix=%s",
            Id(p), cause, cause ? N::GET_WEAPONTYPE_GROUP(cause) : 0u, SpeedKmh(now), pr->aliveState,
            pr->tearMs && now - pr->tearMs <= 3000 ? "ja" : "nein", pr->comp ? "" : " (keine aufprall-komponente)",
            static_cast<unsigned long long>(pr->parts), pr->partsKnown ? PartsKind(pr->parts) : "unbekannt",
            g_carImpact ? "an" : "aus");
    }
    g_alive.swap(alive);
    if (g_carLab || g_blastTrack) PruneProbes(now);
    for (std::size_t i = 0; i < g_corpses.size();)
        if (now - g_corpses[i].seenMs > 5000) g_corpses.erase(g_corpses.begin() + static_cast<std::ptrdiff_t>(i));
        else ++i;
    if (now - g_statMs >= 60000) {
        g_statMs = now;
        // v0.13: glied/abschnitt = the same counts under the names of the 11. Lesung; rumpfnah = sections 3/6/9/12;
        // verwalter_mehr = results where the ped's keeper entry had more bones than before the tear
        Log("bilanz: tode=%d schuesse=%d auf_leichen=%d davon_nach_10s=%d aufprall_abriss=%d (ganzes_glied=%d stueck=%d keins=%d; "
            "glied=%d abschnitt=%d rumpfnah=%d verwalter_mehr=%d) explosionen=%d (zeilen=%d stueck=%d ganzes_glied=%d "
            "keins_glied_fehlte=%d keins_glied_dran=%d keins_kein_ereignis=%d unbekannt=%d) hoehle_durchlauf=%llu hoehle_explosion=%llu",
            g_deaths, g_shots, g_corpseShots, g_lateShots, g_tears, g_tearWhole, g_tearSection, g_tearNone, g_tearWhole,
            g_tearSection, g_tearAttach, g_tearKeeper, g_blasts, g_blastLines, g_blastSection, g_blastWhole, g_blastGone, g_blastOn,
            g_blastNoEvent, g_blastUnknown, static_cast<unsigned long long>(CaveCount(kCavePass)),
            static_cast<unsigned long long>(CaveCount(kCaveBoom)));
        // v0.15: aufprall_abriss above no longer counts the stamp resets of the crush function
        if (g_carLab)
            Log("bilanz-fahrzeug: aufprall_abriss=%d quetsch_ruecksetzer=%d quetsch(zeilen=%d bruch=%d eintrag_weg=%d) teile_neu(zeilen=%d "
                "glied=%d abschnitt=%d spur_quetsch=%d spur_stempel=%d spur_keine=%d erstbits=%d erstsicht=%d verwalter_mehr=%d "
                "abschnitt_mit_wurf_abriss=%d) wurf_hoehle=%s wurf_durchlauf=%llu wurf_abriss=%llu wurf_bruch=%llu wurf_unter_tempo=%llu "
                "wurf_spieler=%llu scharf=%d",
                g_tears, g_resets, g_crushLines, g_crushBreaks, g_crushGone, g_newLines, g_newLimb, g_newSection, g_traceCrush,
                g_traceStamp, g_traceNone, g_newFirst, g_newSight, g_newKeeper, g_newRollTear,
                !g_roll ? "aus" : g_set.rollLimb == 2 ? "halb" : "immer", static_cast<unsigned long long>(RollCount(kRollPass)),
                static_cast<unsigned long long>(RollCount(kRollTear)), static_cast<unsigned long long>(RollCount(kRollBreak)),
                static_cast<unsigned long long>(RollCount(kRollSlow)), static_cast<unsigned long long>(RollCount(kRollMe)),
                g_rollArmed ? 1 : 0);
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
        Log("glieder ped=%s %s -> %s tot=%d ragdoll=%d leben=%d dist=%.1f schuss_vor_ms=%u explosion_vor_ms=%u zurueckgesetzt(=abgetrennt?): %s",
            Id(p), Row(st->c), Row(c), N::IS_ENTITY_DEAD(p) ? 1 : 0, N::IS_PED_RAGDOLL(p) ? 1 : 0, N::GET_ENTITY_HEALTH(p),
            std::sqrt(Dist2(p, me)), g_lastShotMs ? now - g_lastShotMs : 0u, g_blastMs ? now - g_blastMs : 0u, len ? reset : "-");
        std::memcpy(st->c, c, sizeof(c));
    }
    for (std::size_t i = 0; i < g_limbs.size();)
        if (now - g_limbs[i].seenMs > 5000 && !g_limbs[i].blastMs) g_limbs.erase(g_limbs.begin() + static_cast<std::ptrdiff_t>(i));
        else ++i;
}

// ---------------------------------------------------------------- blast tracker: explosion lab + aimed blast bone (v0.13)
// ini messung_explosion (lab, needs log=1) and explosion_gezielt (proposal A of recherche-explosion.md). [eigene Loesung]
// - no VI mod does this; built only from blocks that already ran in the game (list with sources: file header).
//
// What the 11. Lesung read: one blast gives each ped ONE damage event, the gore decision sets ONE piece bit from it
// (0x1426D8AAB -> 0x1433A8D00), and a piece whose bones are all in the ped's keeper list already is refused
// (0x1433A9730, 0x1433A9A93-0x1433A9B3E). With the 100-ms random bone most blasts aimed at a limb that was gone.
//
// The tracker:
//   blast seen     rising edge of IS_EXPLOSION_IN_SPHERE(-1, player, 40 m), asked once per frame
//   window opens   once: every ped within 12 m of the blast (test sphere around the ped, steps 1/2/3/5/8/12 m = "dist")
//                  is noted with its missing-parts mask and limb counter 4 from BEFORE the blast (the values the 250-ms
//                  probe saw in an earlier frame; without a probe the current ones) and the bone the patch holds
//   window closes  1 s later - or 250 ms after the first noted ped showed an event (counter 4 rose or mask changed;
//                  asked every 100 ms, only the noted peds, only while the window is open) - or at the next blast.
//                  Then one line "explosion-teile" per noted ped, and the aimed bone moves on.
// Aimed bone: fixed from one close to the next, so the bone in the line is the bone the game used. It moves on round robin
// over thigh L/R, upper arm L/R after every blast that was evaluated. A blast that arrives while a window is still open
// closes it WITHOUT moving the bone (otherwise the new line could name the wrong bone).
// Which piece number a bone gives is runtime data (11. Lesung, "Vermutung") - so the pick does NOT assume it. It skips a
// bone only when the lab itself has seen twice that this bone added exactly this one section bit ("explosion-abbildung"
// lines) and that bit is already set in the mask of the ped nearest to the last blast. Until then: plain round robin.
// "glied_vorher_dran" in the line uses the learned piece if there is one, else the expected one ("abbildung=vermutet").
// Cost: 2 natives per frame; everything else only at a blast (once) and for <= 1 s after it (<= 24 peds, 10 times a second).
std::int32_t Counter4(const Ref& ped) {
    std::uint32_t id = 0;
    const std::uintptr_t C = LimbBlock(ped, &id);
    std::int32_t v = 0;
    return (C && RdOk(C + 0x128, &v)) ? v : -1;
}

constexpr float kBlastSphere = 40.0f;                 // blasts are seen within this distance of the player
constexpr float kBlastSteps[] = {1.0f, 2.0f, 3.0f, 5.0f, 8.0f};
constexpr float kBlastReach = 12.0f;                  // peds further from the blast than this are not noted
constexpr std::uint32_t kBlastWaitMs = 1000, kBlastSettleMs = 250;
constexpr std::size_t kBlastMaxPeds = 24;
struct BlastPed {
    Ref ped{};
    bool dead = false, beforeKnown = false;
    float dist = 0, playerDist = 0;
    std::uint64_t before = 0;
    std::int32_t c4 = -1;
};
struct BlastWindow {
    bool open = false, event = false;
    std::uint32_t deadline = 0, pollMs = 0, bone = 0;
    int caveLimbs = 0;                       // v0.14: limb bits the cave held during this blast (0 = cave off)
    std::uint64_t cavePass = 0, caveBoom = 0;  // cave counters when the window opened
    Ref target{};  // the noted ped nearest to the blast (dead before alive); stays after the close for the next pick
    std::vector<BlastPed> peds;
};
BlastWindow g_bw;
int g_learned[kBoneCount] = {-1, -1, -1, -1, -1, -1, -1, -1}, g_learnSeen[kBoneCount] = {};
bool g_blastLab = false, g_blastSeen = false;

void ResolveBlastTracker() {
    ResolveParts();
    std::uint8_t* hit = nullptr;
    if (!g_cPool && FindSig(kSigComponent, &hit) == 1) {  // limb counters, same routine as the limb lab (v0.6)
        g_cStride = reinterpret_cast<std::uintptr_t>(RipTarget(hit + 0x17, 4));
        g_cTable = reinterpret_cast<std::uintptr_t>(RipTarget(hit + 0x1E, 4));
        g_cPool = reinterpret_cast<std::uintptr_t>(RipTarget(hit + 0x34, 4));
    }
    g_blastTrack = true;
    Log("explosion-messung: %s, knochen-wahl %s, teile %s, zaehler %s, verwalter %s, umkreis spieler %.0f m, ped %.0f m, hoehle %s",
        g_blastLab ? "an" : "aus (ini)",
        g_aimOn ? "gezielt (reihum)" : g_blastBone ? "uhr (100 ms - knochen in der zeile nur ungefaehr)" : "aus (skel_root)",
        g_partsTable ? "ok" : "FEHLT", g_cPool ? "ok" : "FEHLT", g_keeperGlobal ? "ok" : "FEHLT", kBlastSphere, kBlastReach,
        !g_cave ? "aus" : g_caveAlt ? "wechsel" : "feste maske");
}

void AimNext() {
    if (!g_aimOn) return;
    std::uint64_t mask = 0;
    const bool known = Valid(g_bw.target) && PartsMask(PedId(g_bw.target), &mask);
    int pick = -1, skipped = 0;
    for (int k = 1; k <= kAimBones && pick < 0; ++k) {  // k = 4 is the bone we just had: the last limb left may need a retry
        const int i = (g_aimIdx + k) % kAimBones;
        if (known && g_learnSeen[i] >= 2 && ((mask >> g_learned[i]) & 1)) ++skipped;  // measured: this limb is gone
        else pick = i;
    }
    if (pick < 0) pick = (g_aimIdx + 1) % kAimBones;  // every limb gone as far as known: plain round robin
    g_aimIdx = pick;
    SetBlastBone(kBoneInfo[pick].hash);
    if (!g_blastLab) return;
    char parts[32] = "unbekannt";
    if (known) std::snprintf(parts, sizeof(parts), "0x%llX", static_cast<unsigned long long>(mask));
    Log("explosion-gezielt: naechster knochen %08X (%s) ziel=%s teile=%s uebersprungen=%d", kBoneInfo[pick].hash,
        kBoneInfo[pick].name, Valid(g_bw.target) ? Id(g_bw.target) : "-", parts, skipped);
}

void LearnPiece(int bone, int piece) {
    const bool clash = g_learned[bone] >= 0 && g_learned[bone] != piece;
    if (g_learned[bone] == piece) ++g_learnSeen[bone];
    else g_learned[bone] = piece, g_learnSeen[bone] = 1;
    if (g_blastLab)
        Log("explosion-abbildung knochen=%08X (%s) -> stueck 0x%X, %d mal gesehen (%s)%s", kBoneInfo[bone].hash, kBoneInfo[bone].name,
            piece, g_learnSeen[bone], g_learnSeen[bone] >= 2 ? "gilt" : "gilt ab 2", clash ? " WIDERSPRUCH zu vorher - neu gezaehlt" : "");
}

void BlastClose(bool advance) {
    g_bw.open = false;
    const int b = BoneIndex(g_bw.bone);
    for (const BlastPed& e : g_bw.peds) {
        std::uint64_t after = 0;
        const bool known = PartsMask(PedId(e.ped), &after) && e.beforeKnown;
        const std::uint64_t added = known ? after & ~e.before : 0;
        const std::int32_t c4 = Counter4(e.ped);
        const bool counted = e.c4 >= 0 && c4 >= 0, event = counted && c4 > e.c4;
        // was the limb of the aimed bone still on before the blast? piece = learned if seen twice, else the expected one
        const char* on = "unbekannt";
        const char* map = "-";
        if (b >= 0 && e.beforeKnown) {
            const bool learned = g_learnSeen[b] >= 2;
            const int piece = learned ? g_learned[b] : kBoneInfo[b].piece;
            const int attach = 3 + ((piece - 3) / 3) * 3;  // first section of the same limb (3/6/9/12)
            on = (e.before & ((1ull << piece) | (1ull << attach))) ? "nein" : "ja";
            map = learned ? "gelernt" : "vermutet";
        }
        char what[160] = "keins";
        if (!known) std::snprintf(what, sizeof(what), "unbekannt");
        else if (added) {
            const std::uint64_t sec = added & kSectionBits, limb = added & kWholeLimbBits, rest = added & ~(kSectionBits | kWholeLimbBits);
            int len = 0;
            if (sec) len += std::snprintf(what + len, sizeof(what) - static_cast<std::size_t>(len), "stueck %s", BitList(sec));
            if (limb && len < 120)
                len += std::snprintf(what + len, sizeof(what) - static_cast<std::size_t>(len), "%sganzes_glied %s", len ? " + " : "", BitList(limb));
            if (rest && len < 120)
                std::snprintf(what + len, sizeof(what) - static_cast<std::size_t>(len), "%sanderes %s", len ? " + " : "", BitList(rest));
        }
        ++g_blastLines;
        if (!known) ++g_blastUnknown;
        else if ((added & kWholeLimbBits) && !(added & kSectionBits)) ++g_blastWhole;
        else if (added) ++g_blastSection;  // sections; a head piece ("anderes") counts here too
        else if (!counted) ++g_blastUnknown;
        else if (!event) ++g_blastNoEvent;
        else if (on[0] == 'n') ++g_blastGone;
        else ++g_blastOn;
        if (g_blastLab)
            Log("explosion-teile ped=%s tot=%d dist=%.0f knochen=%08X (%s) teile_vorher=0x%llX teile_nachher=0x%llX neu=0x%llX (%s) "
                "zaehler4 %d -> %d glied_vorher_dran=%s abbildung=%s %s spieler_dist=%.1f maske_hoehle=0x%02X hoehle_durchlauf=+%llu "
                "hoehle_explosion=+%llu",
                Id(e.ped), e.dead ? 1 : 0, e.dist, g_bw.bone, b >= 0 ? kBoneInfo[b].name : "skel_root",
                static_cast<unsigned long long>(e.before), static_cast<unsigned long long>(after),
                static_cast<unsigned long long>(added), what, e.c4, c4, on, map, KeeperText(Keeper(e.ped)), e.playerDist,
                g_bw.caveLimbs, static_cast<unsigned long long>(CaveCount(kCavePass) - g_bw.cavePass),
                static_cast<unsigned long long>(CaveCount(kCaveBoom) - g_bw.caveBoom));
        // learn bone -> piece: aimed mode only (bone fixed), the blast really reached the ped, exactly one new section bit
        if (g_aimOn && b >= 0 && b < kAimBones && event && known && added && !(added & ~kSectionBits) && !(added & (added - 1)))
            for (int i = 3; i <= 14; ++i)
                if ((added >> i) & 1) LearnPiece(b, i);
    }
    g_bw.peds.clear();
    if (advance) AimNext();
    // v0.14 wechsel: the other pair of limbs for the next blast (0x05 = left arm + left leg, 0x0A = right arm + right leg).
    // Like the aimed bone it moves only after a blast that was evaluated on its own.
    if (advance && g_caveAlt && g_cave) {
        SetCaveLimbs(g_caveNow == 0x05 ? 0x0A : 0x05);
        if (g_blastLab)
            Log("explosion-hoehle: naechste maske 0x%02X (hoehle_durchlauf=%llu hoehle_explosion=%llu)", g_caveNow,
                static_cast<unsigned long long>(CaveCount(kCavePass)), static_cast<unsigned long long>(CaveCount(kCaveBoom)));
    }
}

using V3 = decltype(N::GET_ENTITY_COORDS(Ref{}, false));
void BlastOpen(const Ref& me, const V3& mp, std::uint32_t now) {
    ++g_blasts;
    g_anyBlastMs = now ? now : 1;
    g_bw.open = true;
    g_bw.event = false;
    g_bw.deadline = now + kBlastWaitMs;
    g_bw.pollMs = now;
    g_bw.bone = g_blastBone ? static_cast<std::uint32_t>(*g_blastBone) : kSkelRoot;
    g_bw.caveLimbs = g_caveNow;
    g_bw.cavePass = CaveCount(kCavePass);
    g_bw.caveBoom = CaveCount(kCaveBoom);
    g_bw.target = Ref{};
    g_bw.peds.clear();
    int n = shvi::world_get_all(SHVI_ENTITY_PED, g_buf.data(), static_cast<int>(g_buf.size()));
    if (n < 0) n = 0;
    const float reach = kBlastSphere + kBlastReach;
    const BlastPed* best = nullptr;
    for (int i = 0; i < n && g_bw.peds.size() < kBlastMaxPeds; ++i) {
        const Ref p = g_buf[static_cast<std::size_t>(i)];
        if (!Valid(p) || Same(p, me)) continue;
        const auto q = N::GET_ENTITY_COORDS(p, false);
        const float dx = q.x - mp.x, dy = q.y - mp.y, dz = q.z - mp.z, d2 = dx * dx + dy * dy + dz * dz;
        if (d2 > reach * reach || !N::IS_EXPLOSION_IN_SPHERE(-1, q, kBlastReach)) continue;
        BlastPed e;
        e.ped = p;
        e.dist = kBlastReach;
        for (float r : kBlastSteps)
            if (N::IS_EXPLOSION_IN_SPHERE(-1, q, r)) {
                e.dist = r;
                break;
            }
        e.playerDist = std::sqrt(d2);
        e.dead = N::IS_ENTITY_DEAD(p);
        const Probe* pr = nullptr;  // values of an earlier frame, if the 250-ms probe has them
        for (const Probe& x : g_probes)
            if (Same(x.ped, p) && now - x.seenMs <= 600) pr = &x;
        if (pr && pr->partsKnown) e.before = pr->parts, e.beforeKnown = true;
        else e.beforeKnown = PartsMask(PedId(p), &e.before);
        e.c4 = (pr && pr->c4 >= 0) ? pr->c4 : Counter4(p);
        g_bw.peds.push_back(e);
    }
    for (const BlastPed& e : g_bw.peds)
        if (!best || e.dist < best->dist || (e.dist == best->dist && e.dead && !best->dead)) best = &e;
    if (best) g_bw.target = best->ped;
    const int b = BoneIndex(g_bw.bone);
    if (g_blastLab)
        Log("explosion nr=%d knochen=%08X (%s) peds=%d ziel=%s", g_blasts, g_bw.bone, b >= 0 ? kBoneInfo[b].name : "skel_root",
            static_cast<int>(g_bw.peds.size()), best ? Id(best->ped) : "-");
}

void BlastTick(const Ref& me, std::uint32_t now) {
    const auto mp = N::GET_ENTITY_COORDS(me, false);
    const bool blast = N::IS_EXPLOSION_IN_SPHERE(-1, mp, kBlastSphere);
    const bool rising = blast && !g_blastSeen;
    g_blastSeen = blast;
    if (rising) {
        if (g_bw.open) BlastClose(false);  // overlapping blasts: evaluate, but keep the bone (see above)
        return BlastOpen(me, mp, now);
    }
    if (!g_bw.open) return;
    if (static_cast<std::int32_t>(now - g_bw.deadline) >= 0) return BlastClose(true);
    if (g_bw.event || now - g_bw.pollMs < 100) return;
    g_bw.pollMs = now;
    for (const BlastPed& e : g_bw.peds) {
        std::uint64_t m = 0;
        const std::int32_t c = Counter4(e.ped);
        if ((e.c4 >= 0 && c > e.c4) || (e.beforeKnown && PartsMask(PedId(e.ped), &m) && m != e.before)) {
            g_bw.event = true;
            break;
        }
    }
    if (g_bw.event && static_cast<std::int32_t>(g_bw.deadline - (now + kBlastSettleMs)) > 0) g_bw.deadline = now + kBlastSettleMs;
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
    g_hasSpeed = shvi::native_exists("GET_ENTITY_SPEED") && shvi::native_exists("GET_VEHICLE_PED_IS_USING");
    if (g_roll && g_set.rollKmh > 0 && !g_hasSpeed)
        Log("fahrzeug-wurf-glied: FEHLER tempo-befehle fehlen - die hoehle bleibt unscharf (alles bleibt bruch wie im original)");
    std::uint32_t lastTick = 0, lastLab = 0, lastSpeed = 0;
    for (;;) {
        const Ref me = N::PLAYER_PED_ID();
        const std::uint32_t now = NowMs();
        if (Valid(me)) {
            if ((g_carLab || g_roll) && g_hasSpeed && now - lastSpeed >= 100) lastSpeed = now, SampleSpeed(me, now), ArmRoll(now);
            if (g_blastTrack) BlastTick(me, now);  // before TrackDeaths: its probes then hold values of an earlier frame
            if (now - lastTick >= kTickMs) lastTick = now, SetCavePlayer(me), SetRollPlayer(me), TrackDeaths(me, now);
            if (N::IS_PED_SHOOTING(me)) OnShot(me, now);  // only true in the frame of the shot
            if (g_limbLab) {
                const bool scan = now - lastLab >= 100;
                if (scan) lastLab = now;
                LimbLab(me, now, scan);
            }
        }
        KeepGoreFactors(now);
        RotateBlastLimb(now);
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
        "explosion_chance=%.1f, fahrzeug_x3=%d, fahrzeug_wurf=%s, fahrzeug_immer=%d, fahrzeug_aufprall=%d, fahrzeug_ganzes_glied=%s, "
        "messung_fahrzeug=%d, explosion_glieder=%d, explosion_gezielt=%d, messung_explosion=%d, explosion_mehrere_glieder=%d, "
        "explosion_glied_teile=%s, explosion_ansatz=%d, fahrzeug_wurf_glied=%s, fahrzeug_abriss_ab_kmh=%d)",
        g_set.windowS, g_set.log ? 1 : 0, g_set.boomFactor, g_set.bulletFactor, g_set.boomRange, g_set.boomChance,
        g_set.carX3 ? 1 : 0, g_set.carFull ? "voll" : "3", g_set.carAlways ? 1 : 0, g_set.carImpact ? 1 : 0,
        g_set.carWhole == 2 ? "immer" : g_set.carWhole == 1 ? "halb" : "0", g_set.carLab ? 1 : 0, g_set.blastLimbs ? 1 : 0,
        g_set.blastAimed ? 1 : 0, g_set.blastLab ? 1 : 0, g_set.caveLimbs, g_set.caveAllPieces ? "alle" : "ansatz",
        g_set.blastAttach ? 1 : 0, g_set.rollLimb == 2 ? "halb" : g_set.rollLimb ? "1" : "0", g_set.rollKmh);
    const std::uint32_t build = shvi::api()->game_build ? shvi::api()->game_build() : 0;
    if (!FindGameModule(build, &g_mod)) {
        Log("FEHLER spiel-modul mit build %u nicht gefunden - nichts geaendert", build);
        for (;;) shvi::wait(1000);
    }
    ApplyCorpseWindow();
    const bool tables = (g_set.boomFactor != 1.0f || g_set.bulletFactor != 1.0f || g_set.dumpTables || g_set.openTopBoom ||
                         g_set.openTopGun || g_set.boomRange != 1.0f || g_set.boomChance != 1.0f) &&
                        ResolveStores();
    if (g_set.carX3) ApplyCarRoll();
    else Log("fahrzeug-wurf: aus (ini fahrzeug_x3=0) - wurf wie im original");
    if (g_set.carAlways) ApplyCarAlways();
    else Log("fahrzeug-immer: aus (ini) - chance nur fuer npcs am boden, wie im original");
    if (g_set.carImpact) ApplyCarImpact();
    else Log("fahrzeug-aufprall: aus (ini) - aufprall-abriss nur fuer npcs am boden, wie im original");
    if (g_set.carWhole) ApplyCarWhole();
    else Log("fahrzeug-ganzes-glied: aus (ini) - 20 %% ganzes glied, sonst das getroffene stueck, wie im original");
    if (g_set.blastLimbs) ApplyBlastLimbs();
    if (g_set.blastAttach) ApplyBlastAttach();
    else Log("explosion-ansatz: aus (ini) - explosions-waffen ohne kennzeichen verlieren die stuecke 5/8/11/14, wie im original");
    if (g_set.caveLimbs) ApplyCave();
    else Log("explosion-mehrere-glieder: aus (ini explosion_mehrere_glieder=0) - eine explosion trennt hoechstens ein stueck, wie im original");
    if (g_set.rollLimb) ApplyRollCave();
    else Log("fahrzeug-wurf-glied: aus (ini fahrzeug_wurf_glied=0) - der fahrzeug-wurf setzt nur den bruch, wie im original");
    const bool needBlasts = g_aimOn || (g_caveAlt && g_cave);  // both move on after a blast that was seen
    if (!g_set.log) {
        // v0.13: the aimed bone needs to see blasts, also without the measurement: then 3 natives per frame, no log lines
        if (needBlasts) ResolveBlastTracker();
        bool natives = false;
        const bool needSpeed = g_roll && g_set.rollKmh > 0;  // v0.16: the vehicle-roll cave is armed by the player's speed
        std::uint32_t lastSpeed = 0;
        for (;;) {
            const std::uint32_t now = NowMs();
            if (tables) KeepGoreFactors(now);
            RotateBlastLimb(now);
            if ((needBlasts || g_cave || g_roll) && !natives)
                natives = shvi::native_exists("PLAYER_PED_ID") && shvi::native_exists("GET_ENTITY_COORDS") &&
                          shvi::native_exists("IS_EXPLOSION_IN_SPHERE") && shvi::native_exists("IS_ENTITY_DEAD");
            if (natives) {
                const Ref me = N::PLAYER_PED_ID();
                if (Valid(me)) {
                    SetCavePlayer(me);  // v0.14: the cave never adds pieces to the player
                    SetRollPlayer(me);
                    if (needBlasts) BlastTick(me, now);
                    if (needSpeed && !g_hasSpeed)
                        g_hasSpeed = shvi::native_exists("GET_ENTITY_SPEED") && shvi::native_exists("GET_VEHICLE_PED_IS_USING");
                    if (needSpeed && g_hasSpeed && now - lastSpeed >= 100) lastSpeed = now, SampleSpeed(me, now), ArmRoll(now);
                }
            }
            shvi::wait(natives && needBlasts ? 0 : (g_blastBone || needSpeed) ? 100 : 1000);
        }
    }
    g_limbLab = g_set.limbLab;
    if (g_limbLab) ResolveComponent();
    g_carLab = g_set.carLab;
    if (g_carLab) ResolveCarLab();
    g_blastLab = g_set.blastLab;
    if (g_blastLab || needBlasts) ResolveBlastTracker();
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
    RestoreCave();          // and the three instructions at the limb block (cave freed afterwards)
    RestoreRollCave();      // and the instruction behind the weapon-class cut (v0.16 cave freed afterwards)
    RestoreBlastAttach();   // and the piece cut for blast-class weapons
    RestoreCarRoll();       // and its vehicle roll
    RestoreCarAlways();     // and the "already down" condition of the vehicle chance
    RestoreCarImpact();     // and the "already down" condition of the collision's own tear
    RestoreCarWhole();      // and the 20 % whole-limb roll of that tear
}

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
//   v0.16.2 (15.12.2026, MEASURING BUILD for v0.17 "hit counts per weapon" and "pieces stay"): no new change to the
//   game's code and no write into new game data - only reads and log lines; every patch and cave above is untouched.
//   What is read comes from recherche-treffer.md ("Schritt 0"):
//   (1) table dump (ini tabellen_log): per weapon variant one key=value line "waffe-kv" with the flag byte
//       [[W+0x30]+0x10]+0x16E (bits 0x08 / 0x10 / 0x20 / 0x40), group, damage type, gore table, GD+0xC, the head chance
//       GD+0x10 and the stages (limit / chance / gain, now and original); per table one line "tabelle-kv".
//   (2) line "schwellen": the two int32 limits the counters are compared with (head 0x1477B1670, limbs 0x1477B1678)
//       and their guards (+4); a line "schwellen-wechsel" when they change (the game sets them at the first hit).
//   (3) hit lab (ini messung_treffer): per shot of the player the 7 limb counters of the peds / corpses within 30 m,
//       before (value of the 100-ms scan of the limb lab, an earlier frame) and sampled every frame for 300 ms after
//       the last shot: line "treffer" with the difference per index and the number of separate rises.
//   See "limit watch" and "hit lab" below. [eigene Loesung] from blocks that ran in the game already.
//   v0.17 (Kevin 15.12.2026 after the two measuring runs: pistol +14 per hit, rifle +20, shotgun +120 per shot = 6 events
//   x 20, game limit 100; a leg shot to more than 2000 points stayed on, only the hit on the foot took the foot. Wish:
//   every gun takes limbs off after a number of hits per body part, numbers in treffer-tabelle.ini). 17. Lesung
//   (recherche-treffer.md): the counter never decided what comes off - the weapon-class cut 0x1426D8BAE keeps only hand /
//   foot for every weapon that is not blast-class. ini treffer_tabelle=1 (0 = everything exactly as v0.16.2):
//   (1) the gain of the gun tables named in treffer-tabelle.ini becomes Kevin's "Wucht" (shotguns: per shot, divided by
//       the measured 6 events), further distance stages keep the game's ratio - same write path as gore_explosion;
//   (2) a third cave at 0x1426D8BD1, where all cuts join: per limb with a piece in the mask it compares the limb's
//       counter with the limit of the hit body part: reached -> hit piece and everything further out come off (their
//       bits are set in the cut mask), half reached (bruch_bei) -> the limb's fracture piece instead, below -> nothing;
//       never for blast-class weapons, the vehicle roll or the player's own ped, and ONLY for a weapon variant whose
//       gore table the plugin really set (list in the cave page, key = variant hash << 32 | weapon hash, the two
//       values the game itself looks the variant up with at 0x1426D871E). Every other weapon - melee, tables we do
//       not set, unknown ones - passes the cave untouched: the game's cut and behaviour as in v0.16.2;
//   (3) optional, OFF by default (ini treffer_schwelle=auto): the game's limb limit (int32 0x1477B1678, 100) is
//       lowered to the smallest limit of the table. Off because the same int32 decides for the torso counter and for
//       every weapon (also the ones the cave lets pass) whether the roll is sure, and "sure" opens the game's branch
//       0x1426D89D2 that can put piece 0 (the head way 0x1426E0180) into the mask on a limb or torso hit.
//   The head's own limit (0x1477B1670) is never touched. What does change for the head: the gain of a table counts for
//   every body part, so a set table reaches the head limit after another number of hits (CHANGELOG, "Kopf").
//   See "hit counts per weapon and body part" and "limb limit for the hit table" below. [eigene Loesung]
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
//   Measuring build v0.16.2 (read only), blocks:
//     flag byte [[W+0x30]+0x10]+0x16E                              - game readers 0x14150B430 (& 0x08), 0x1432EEB20
//         (& 0x20), 0x1426E03E0 (& 0x40, printed since v0.14 as glied_ansatz), 0x141670830 (& 0x10); recherche-treffer.md
//     head chance = float [[W+0x68]+0x10]+0x10                     - game reader 0x1432EEB00 (read again 15.12.2026)
//     limits: lea rcx,[0x1477B1670] ; lea rdx,[0x1477B1678]        - 0x1426D87B5 / 0x1426D87BC (recherche-treffer.md
//         "Frage 1"); signature starts at 0x1426D87B2, behind the two gs: instructions of the one-time init, 1 hit
//         in the exe (counted by script 15.12.2026); guards 0x1477B1674 / 0x1477B167C
//     hit lab: counters C+0x118.., LimbBlock, the 100-ms scan      - limb lab v0.6 (in game 10.12.2026)
//         IS_PED_SHOOTING edge + IS_PLAYER_FREE_AIMING_AT_ENTITY   - OnShot (v0.2, in game)
//         window per event, sampled while open                     - blast tracker v0.13 (in game)
//   Hit counts v0.17 (ini treffer_tabelle / treffer_bruch_stufe / treffer_schwelle) [eigene Loesung], blocks:
//     gain per table: Keep(stage+8) in ApplyGoreFactors            - v0.5 gore_explosion (in game since 10.12.2026)
//     numbers: treffer-tabelle.ini / treffer-tabelle.md            - Kevin's table of 15.12.2026; game values from the
//         v0.16.2 logs (tabelle-kv); 6 events per shotgun shot: log lauf2 15.12.2026 (+120 = 6 x 20 in one rise)
//     cave: memory within +-2 GB, jmp rel32 + NOPs, threads stopped while writing, restore on unload, player pointer in
//         the cave page, counters with lock inc                    - the caves of v0.14 / v0.16.1 (in game)
//     site 0x1426D8BD1 `lea rcx,[rsp+0xE0]` (8 bytes), free registers, signature, order against kSigRollCave /
//         kSigBlastAttach                                           - recherche-treffer.md "Frage 3" + "17. Lesung"
//     live bytes of the site = the file                             - kSigRollCave matched in the running game (it holds
//         these 8 bytes; shvi.log 14.12.2026 and both logs of 15.12.2026); read and logged again before the write
//     cut mask in rdx: cmp rdx,0xFFFFFFFFFFFF924F                   - 0x1426D8BB3 (the game's own constant)
//     impact weapons CEF2385B / 2335D2E1 / 4C9EF866 at [[rsp+0x48]+0x7C] - the v0.16.1 cave (game test 0x1426E0055)
//     weapon variant of the hit: [E+0x78] variant hash, [E+0x7C] weapon hash - the game's own lookup 0x1426D871E ->
//         0x1452F7100 (weapon store entry of edx, then the variant whose +0x20 equals ecx, 0x140540CA0; ecx 0 or not
//         found = the first variant). The plugin walks the same store (x+0x110 list, x+0x118 count, w+0x20) since v0.5.
//         The list scan in the cave (count, cmp, add, dec, jmp) is [eigene Loesung]: plain compare loop, at most 240
//         entries, checked like the rest of the cave (capstone + run against a model).
//     ped [rsp+0x58], piece mask [rsp+0x140]                        - the v0.16.1 cave (in game)
//     counters dword [C+0x118+4*i], C = [rsp+0xD0]                  - the game's own add at 0x1426D8750-0x1426D8761;
//         limb lab v0.6 / hit lab v0.16.2 read the same counters (in game)
//     limb of a piece: 0x38 / 0x1C0 / 0xE00 / 0x7000 -> index 0..3   - the game's counter reset 0x1426D8CFB-0x1426D8D32
//     hand-foot / middle / next to the body = bit 0 / 1 / 2 of each  - 12. Lesung (0x1426D8D8A-0x1426D9733), in game v0.14
//     pieces into the mask: or [R+0x60],bits                        - the game's 0x141B77B50, inline as in the v0.14 cave
//     fracture piece 0xF + 2*i / 0x10 + 2*i                         - the game's mode 1 (0x141A99A80, table in
//         recherche-treffer.md "Frage 4"), what its vehicle roll sets (0x1426D8506); bits >= 15 pass every cut
//     limb limit int32 0x1477B1678: one reader, one writer (one-time init with a guard) - 17. Lesung; address from
//         kSigThreshold (v0.16.2, matched in game 15.12.2026); write = WriteInt as for the tables
//     NOT assumed / open: that the hit part and the counter index always mean the same limb for bullets; what a
//         fracture piece looks like when set by a bullet; whether a tear still works after a fracture (one log case
//         says the fracture locks nothing) - the test plan in STAND.md asks exactly these.
//   Strength keys v0.18 (ini staerke_tasten / taste_staerker / taste_schwaecher) [eigene Loesung], blocks:
//     level x force, tables written again: ApplyGoreFactors + Keep  - the very write path of v0.5 / v0.17 (in game); the
//         original of every value stays the game's (Scaled.original is set once), no new address, no cave
//     keys: api->keyboard_register, callback on the window thread, - Ultimate Trainer plugin_main.cpp:22, 48 and
//         edge = down that was not down, drained in the script       input.cpp:362-367, 493-515 (in game, F4 / F11)
//     only with the game window in front                            - Ultimate Trainer input.cpp:319-325 (ForegroundIsGame)
//     drawing: ui::DrawCmd Rect / Text -> ui::Submit(EngineBackend) - Ultimate Trainer menu.cpp:176-198, 1066 (in game);
//         = UI_DRAW_RECT / UI_DRAW_TEXT, SDK sdk/include/shvi/vi_ui.hpp:37-45; text height 0.06, Mid(): menu.cpp:172, 200
//     aspect ratio: _GET_ASPECT_RATIO with native_exists            - Ultimate Trainer menu.cpp:1023-1031
//     weapon in hand: GET_CURRENT_PED_WEAPON (CurrentWeapon)        - this mod since v0.1 (OnShot)
//     F2 / F3 as defaults: free in the trainer (F4, F11), in the emulator (F5-F10: mnk.rs:2952-2966,
//         gameinput.rs:440, 456, 481-482) and in Kevin's bindings.ini - read 15.12.2026, see STAND.md
//     level file <game>\shvi\better-gore-staerke.txt, the box layout, the level steps - [eigene Loesung]
//   v0.21 (15.12.2026), read with capstone on the exe:
//     carry fix (ini leiche_tragen_trotz_glied): recherche-hochheben.md "Lesung 15.12. (3)" - 0x140D0DA94
//         `test qword [entry+0x28], 0xFFFFFFFFFFFFEDB7` (= ~0x1248) -> refusal 0x4C; only the imm32 at 0x140D0DA98 changes.
//   v0.22 (15.12.2026), read with capstone on the exe, recherche-brocken.md "Lesung 15.12. (4)":
//     particle start cave (ini messung_partikel_start / brocken_partikel_code): 0x144ADA46A `vmovss [rsi+0x98],xmm13`
//         = reciprocal of the life span of a new particle (proposal A2); rbx = emitter instance, [rbx+0x90] = particle
//         rule, [R+0x411] == 1 = drawn as a model. Cave technique = the caves since v0.14 (all in game).
//   v0.23 (15.12.2026), read with capstone on the exe, recherche-einschuss.md ("v0.23.0"):
//     impact lab (ini messung_einschuss, read only): effect / emitter pools, particle buffers, effect history and the
//         list of particle infos - addresses and layout at "impact lab (v0.23" below.
//     every hit shows its effect (ini einschuss_jeder_treffer): 0x141325143 `jne 0x141325296` (6 bytes) -> 6 x nop,
//         proposal F2; see "every hit shows its effect" below.
//   v0.24 (15.12.2026): clean-up, no new function. Removed because they did nothing in the game or only measured
//     questions that are answered: the rest lab and the chunk lab of v0.16.2 (messung_liegen, messung_liegen_objekte,
//     messung_brocken), the carry lab and the carry reason caves (messung_hochheben, messung_hochheben_grund), the
//     two ways at the particle objects (brocken_bleiben_s, brocken_bleiben_code) and the life curve walk
//     (messung_partikel_leben, brocken_partikel_daten / _regeln / _geteilt). What they found is in CHANGELOG.md
//     0.16.2-0.22.0 and recherche-*.md; the code is in the git history and in releases\v0.23.0. Old ini files may
//     still hold these keys: the reader ignores every line it does not know.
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
// v0.17 alone off: treffer_tabelle=0 (no cave, no table value of the hit table, limb limit untouched).
#include <shvi/natives_full.hpp>
#include <shvi/platform.h>
#include <shvi/shvi.hpp>
#include <shvi/ui.hpp>
#include <shvi/vi_ui.hpp>

#include <windows.h>
#include <tlhelp32.h>

#include <algorithm>
#include <atomic>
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
#include <istream>
#include <sstream>
#include <string>
#include <unordered_map>
#include <utility>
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
    bool dumpTables = false;    // tabellen_log: write every gore table into the log once (default off since v0.17)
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
    bool hitLab = true;         // messung_treffer: limb counters per shot of the player (v0.16.2 measuring build, needs log=1)
    bool hitTable = true;       // treffer_tabelle: hit counts per weapon and body part (v0.17): table gains + cave + limb limit
    bool hitBreak = true;       // treffer_bruch_stufe: fracture at bruch_bei * limit (0 = nothing below the limit)
    bool hitThreshold = false;  // treffer_schwelle: 0 = leave the game's limb limit alone (default), auto = lower it to the smallest limit
    bool headThreshold = true;  // kopf_schwelle (v0.17.1): lower the game's head limit to [grenzen] kopf of treffer-tabelle.ini
    bool strKeys = true;        // staerke_tasten (v0.18): global strength level by two F keys + the box on screen
    int keyUp = 0x72;           // taste_staerker: virtual key, F3 (0 = off)
    int keyDown = 0x71;         // taste_schwaecher: virtual key, F2 (0 = off)
    bool keyError = false;      // a taste_ line that is neither F1..F12 nor 0 / empty
    int lifeSec = 30;           // brocken_partikel_s: target in seconds of the particle start cave (v0.22), 0 = game original; default 30 since v0.22
    bool lifeCode = true;       // brocken_partikel_code (v0.22): the cave at 0x144ADA46A limits the reciprocal of the life span of new model particles
    bool lifeOnlyObj = false;   // brocken_partikel_nur_gameobject (v0.22): 1 = the cave limits only rules that carry ptxu_GameObject (kind bit 26)
    bool startLab = false;      // messung_partikel_start (v0.22): lines partikel-start from the counters of that cave (needs log=1; default off since v0.24)
    bool impactLab = false;     // messung_einschuss (v0.23): effect pools, effect history, particle infos once a second (read only, needs log=1; default off since v0.24)
    bool impactAll = true;      // einschuss_jeder_treffer (v0.23): the history check no longer refuses a weapon impact effect (6 bytes at 0x141325143)
    int carryFix = 1;           // leiche_tragen_trotz_glied (v0.21): 1 = no missing piece refuses, 2 = forearm / calf allowed, 0 = game original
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

// "F1".."F12" -> VK_F1 (0x70).. (Windows virtual keys; the same table as the emulator's mnk.rs:761-772), "" or "0" = off.
int ParseFKey(std::string v, bool* error) {
    while (!v.empty() && (v.back() == ' ' || v.back() == '\t' || v.back() == '\r')) v.pop_back();
    while (!v.empty() && (v.front() == ' ' || v.front() == '\t')) v.erase(v.begin());
    if (v.empty() || v == "0") return 0;
    const int n = (v[0] == 'F' || v[0] == 'f') ? std::atoi(v.c_str() + 1) : 0;
    if (n >= 1 && n <= 12 && v.size() == (n >= 10 ? 3u : 2u)) return 0x6F + n;
    *error = true;
    return 0;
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
             "messung_fahrzeug=0\n"
             "gore_kugeln=1\n"
             "# Obergrenze: Jede Gore-Stufe gilt nur bis zu einem Schaden. Ist ein Treffer staerker als die hoechste Stufe,\n"
             "# gibt das Spiel GAR KEIN Gore (Granate direkt am Koerper!). 1 = hoechste Stufe gilt auch fuer staerkere Treffer.\n"
             "obergrenze_offen_explosion=1\n"
             "obergrenze_offen_kugeln=0\n"
             "# tabellen_log=1: alle Gore-Tabellen aller Waffen einmal beim Start ins shvi.log schreiben\n"
             "tabellen_log=0\n"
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
             "messung_explosion=0\n"
             "# messung_glieder=1: Glied-Zaehler der NPCs im Umkreis ins shvi.log (Labor, braucht log=1)\n"
             "messung_glieder=0\n"
             "# Messungen aus v0.16.2 (aendern nichts am Spiel, brauchen log=1):\n"
             "# messung_treffer=1: je Schuss der Spielfigur die 7 Glied-Zaehler der NPCs/Leichen im Umkreis von 30 m\n"
             "# vorher/nachher (Zeile treffer ...)\n"
             "messung_treffer=0\n"
             "# ---- v0.17: Trefferzahl je Waffe und Koerperteil ----\n"
             "# treffer_tabelle=1: jede Schusswaffe trennt Glieder nach einer Trefferzahl je Koerperteil ab. Die Zahlen stehen\n"
             "# in treffer-tabelle.ini (gleicher Ordner wie diese Datei; fehlt sie, gelten die eingebauten Standardwerte).\n"
             "# Was: (1) Punkte je Treffer (Wucht) je Gore-Tabelle, (2) eine Code-Hoehle, die je Glied Zaehler gegen Grenze\n"
             "# prueft: Grenze erreicht = getroffenes Stueck und alles darunter ab, halbe Grenze = offener Bruch, darunter\n"
             "# nichts. Nur fuer Schusswaffen, deren Tabelle in treffer-tabelle.ini einen Wert hat. Nahkampf, Explosionen,\n"
             "# Rammen, alle anderen Waffen und die eigene Spielfigur laufen unveraendert durch (wie v0.16.2).\n"
             "# Preis: bei diesen Schusswaffen gehen Hand und Fuss nicht mehr per Zufall beim ersten Treffer ab; alle Waffen\n"
             "# zaehlen in denselben Zaehler je Glied; die Punkte je Treffer gelten fuer jedes Koerperteil, also braucht auch\n"
             "# der Kopf eine andere Trefferzahl bis zu seiner Schwelle 100 (9-mm-Pistole 10 statt 8, Schrot 2 statt 1).\n"
             "# Rueckweg: treffer_tabelle=0 = alles wie v0.16.2 (keine Hoehle, Tabellen und Schwelle wie im Original).\n"
             "treffer_tabelle=1\n"
             "# treffer_bruch_stufe=1: ab bruch_bei x Grenze (treffer-tabelle.ini, Standard die Haelfte) bekommt das Glied einen\n"
             "# offenen Bruch. Preis: der Bruch wird bei jedem weiteren Treffer neu gesetzt, bis das Glied ab ist.\n"
             "# Rueckweg: 0 = unter der Grenze passiert nichts.\n"
             "treffer_bruch_stufe=1\n"
             "# treffer_schwelle=0 (Standard): die Glieder-Schwelle des Spiels (100 Punkte, ab da gilt ein Treffer sicher)\n"
             "# bleibt. Folge: bei Waffen ohne Zufalls-Chance (Pistolen, MPs, Gewehre) beginnt alles erst bei 100 Punkten -\n"
             "# Stufen darunter (Bruch an Hand, Arm, Fuss; Hand ab bei 80) kommen dann bei 100.\n"
             "# treffer_schwelle=auto: senkt die Schwelle auf die kleinste Grenze der Tabelle (40). Preis: sie gilt auch fuer\n"
             "# den Rumpf-Zaehler und fuer Nahkampf und alle anderen Waffen; ein sicherer Treffer an Rumpf oder Glied kann\n"
             "# dann frueher den Kopf-Weg des Spiels ausloesen. Deshalb aus. Beim Entladen zurueck auf den alten Wert.\n"
             "treffer_schwelle=0\n"
             "# kopf_schwelle=1 (v0.17.1): senkt die Kopf-Schwelle des Spiels (100 Punkte) auf den Wert [grenzen] kopf der\n"
             "# treffer-tabelle.ini. Kopftreffer bis Kopf weg = kopf / Punkte je Treffer, aufgerundet (Sturmgewehr 1, Pistole 2).\n"
             "# Preis: gilt fuer alle Waffen und alle Figuren (auch die Spielfigur), die in den Kopf-Zaehler zaehlen.\n"
             "# Rueckweg: 0 = Kopf-Schwelle bleibt 100. Beim Entladen zurueck auf den alten Wert.\n"
             "kopf_schwelle=1\n"
             "# staerke_tasten=1 (v0.18): zwei Tasten stellen im laufenden Spiel die Gore-Staerke aller Schusswaffen in Stufen:\n"
             "# 25 / 50 / 75 / 100 / 150 / 200 / 300 / 400 Prozent der Wucht aus treffer-tabelle.ini (100 = wie dort).\n"
             "# Erster Druck zeigt nur die Anzeige (oben rechts, 6 Sekunden): Schuesse je Waffen-Gruppe und Koerperteil.\n"
             "# Weitere Druecke, solange sie sichtbar ist, aendern die Stufe. Die Stufe steht in better-gore-staerke.txt\n"
             "# (gleicher Ordner) und gilt nach dem Neustart weiter. Grenzen und Schwellen bleiben, Explosiv und Nahkampf auch.\n"
             "# Preis: je Tastendruck ein Lauf ueber die Gore-Tabellen (rund 1 ms); die Tasten F2 / F3 sind dann fuer den Mod.\n"
             "# Rueckweg: staerke_tasten=0 = Funktion aus, Staerke fest 100 Prozent (die txt-Datei wird dann nicht gelesen).\n"
             "# taste_staerker / taste_schwaecher: F1 bis F12, 0 oder leer = diese Taste aus. Belegt sind schon: F4 und F11\n"
             "# (Trainer), F5 bis F10 (Emulator). Frei: F1, F2, F3, F12.\n"
             "staerke_tasten=1\n"
             "taste_staerker=F3\n"
             "taste_schwaecher=F2\n"
             "# brocken_partikel_s: Fleischbrocken, Knochen usw. sind Modell-Partikel. Ziel in Sekunden (hoechstens 120)\n"
             "# fuer die Stelle unten (brocken_partikel_code); nie kuerzer als im Original. 0 = aus = Original.\n"
             "# Preis: mehr lebende Partikel (das Spiel hat 5952 Plaetze fuer alle Effekte zusammen), das Ausblenden\n"
             "# wird mitgestreckt. Rueckweg: 0. Standard 30 seit v0.22.\n"
             "brocken_partikel_s=30\n"
             "# brocken_partikel_code=1 (v0.22): eine Stelle im Spielcode (8 Bytes, dort schreibt das Spiel die Lebenszeit\n"
             "# in jeden neuen Partikel) gibt jedem neuen Modell-Partikel mindestens brocken_partikel_s Sekunden,\n"
             "# unabhaengig von Kurve und Evolution. Preis: die Stelle laeuft bei jedem neuen Partikel des Spiels (wenige\n"
             "# Befehle); trifft alle Modell-Partikel, nicht nur Gore. Rueckweg: 0 = Stelle zaehlt nur (oder gar nicht,\n"
             "# wenn auch messung_partikel_start=0).\n"
             "brocken_partikel_code=1\n"
             "# brocken_partikel_nur_gameobject=0: 1 = die Stelle verlaengert nur Partikel von Regeln mit ptxu_GameObject,\n"
             "# andere Modell-Partikel bleiben wie im Original.\n"
             "brocken_partikel_nur_gameobject=0\n"
             "# messung_partikel_start=1 (v0.22, braucht log=1): hoechstens 1 Zeile je Sekunde partikel-start: wie viele\n"
             "# Modell-Partikel neu gestartet sind, mit welcher Original-Lebenszeit, aus welchen Regeln, wie viele\n"
             "# verlaengert wurden. Die Stelle selbst bleibt (brocken_partikel_code), nur die Zeilen fallen weg. Standard 0\n"
             "# seit v0.24.\n"
             "messung_partikel_start=0\n"
             "# einschuss_jeder_treffer=1 (v0.23): jeder Treffer zeigt seinen Einschuss-Effekt (Blut, Staub, Funken). Das\n"
             "# Spiel startet denselben Effekt sonst nicht noch einmal, solange in der Naehe ein frischer Eintrag steht\n"
             "# (bei Dauerfeuer nur etwa jeder 3.-4. Schuss). Eine Stelle im Spielcode (6 Bytes) nimmt diese Sperre weg.\n"
             "# Preis: jeder Treffer jeder Waffe (auch NPCs) belegt einen der 512 Effekt-Plaetze; bei viel Dauerfeuer\n"
             "# koennen andere Effekte ausfallen, fps koennen sinken. Rueckweg: 0 = Original.\n"
             "einschuss_jeder_treffer=1\n"
             "# messung_einschuss=1 (v0.23, nur Lesen, braucht log=1): einmal je Sekunde Effekt-Speicher (x/512), Emitter\n"
             "# (x/1024), Partikel (x/5952) und die Effekt-Historie des Spiels; Zeilen einschuss-speicher,\n"
             "# einschuss-historie, einschuss-schuesse, einmal nach dem Laden einschuss-info. Zeigt den Preis von\n"
             "# einschuss_jeder_treffer. Standard 0 seit v0.24.\n"
             "messung_einschuss=0\n"
             "# leiche_tragen_trotz_glied (v0.21): das Spiel bietet Hochheben nicht an, wenn der Leiche ein anderes Stueck\n"
             "# als Kopf, Hand oder Fuss fehlt. 1 = kein fehlendes Stueck sperrt, 2 = Unterarm / Unterschenkel erlaubt,\n"
             "# ganzer Arm / ganzes Bein sperrt weiter, 0 = Original. Aendert 4 Bytes im Spielcode (ein Vergleichswert).\n"
             "# Preis: gilt fuer jede Interaktion mit dieser Pruefung; die Trage-Animation ohne die Knochen ist ungeprueft.\n"
             "leiche_tragen_trotz_glied=1\n";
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
        else if (line.rfind("messung_treffer=", 0) == 0) g_set.hitLab = line.substr(16, 1) != "0";
        else if (line.rfind("treffer_tabelle=", 0) == 0) g_set.hitTable = line.substr(16, 1) != "0";
        else if (line.rfind("treffer_bruch_stufe=", 0) == 0) g_set.hitBreak = line.substr(20, 1) != "0";
        else if (line.rfind("treffer_schwelle=", 0) == 0) g_set.hitThreshold = line.substr(17, 1) != "0";  // "auto" or "0"
        else if (line.rfind("kopf_schwelle=", 0) == 0) g_set.headThreshold = line.substr(14, 1) != "0";
        else if (line.rfind("staerke_tasten=", 0) == 0) g_set.strKeys = line.substr(15, 1) != "0";
        else if (line.rfind("taste_staerker=", 0) == 0) g_set.keyUp = ParseFKey(line.substr(15), &g_set.keyError);
        else if (line.rfind("taste_schwaecher=", 0) == 0) g_set.keyDown = ParseFKey(line.substr(17), &g_set.keyError);
        else if (line.rfind("brocken_partikel_s=", 0) == 0) {
            const int v = std::atoi(line.c_str() + 19);  // 0 (or anything that is no number) = off
            g_set.lifeSec = v < 0 ? 0 : v > 120 ? 120 : v;
        } else if (line.rfind("brocken_partikel_code=", 0) == 0) g_set.lifeCode = line.substr(22, 1) != "0";
        else if (line.rfind("brocken_partikel_nur_gameobject=", 0) == 0) g_set.lifeOnlyObj = line.substr(32, 1) == "1";
        else if (line.rfind("messung_partikel_start=", 0) == 0) g_set.startLab = line.substr(23, 1) != "0";
        else if (line.rfind("messung_einschuss=", 0) == 0) g_set.impactLab = line.substr(18, 1) != "0";
        else if (line.rfind("einschuss_jeder_treffer=", 0) == 0) g_set.impactAll = line.substr(24, 1) != "0";
        else if (line.rfind("leiche_tragen_trotz_glied=", 0) == 0) {
            const std::string v = line.substr(26, 1);
            g_set.carryFix = v == "2" ? 2 : v == "0" ? 0 : 1;
        }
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
std::uint8_t* g_hit = nullptr;   // v0.17: the third cave (hit table), see "hit counts per weapon and body part"
std::uint8_t* g_pstartCave = nullptr;  // v0.22: the fourth cave (life span of a new particle), see "particle start cave"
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
                (g_roll && ip >= g_roll && ip < g_roll + kCaveSize) || (g_hit && ip >= g_hit && ip < g_hit + kCaveSize) ||
                (g_pstartCave && ip >= g_pstartCave && ip < g_pstartCave + kCaveSize))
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

// ---------------------------------------------------------------- hit counts per weapon and body part (v0.17, ini treffer_tabelle)
// Kevin 15.12.2026: every gun shall take a limb off after a number of hits per body part. Measured with v0.16.2 (logs
// build\shvi-v0.16.2-20261215.log / -lauf2-): pistol +14 per hit, rifle +20, shotgun +120 per shot (6 events x 20 in one
// frame), game limit 100 - and a leg shot up to more than 2000 points never came off, only the hit on the foot did.
// Reason (recherche-treffer.md "Frage 3", read again 15.12.2026 as "17. Lesung"): behind the roll the gore decision
// cuts the piece mask by weapon class, and a weapon that is not blast-class keeps only pieces 3/6/9/12 (hand / foot):
//   1426D8BAE  call 0x1426E03D0 (= !0x141700F30) ; mov rdx,0xFFFFFFFFFFFF924F ; test al,al ; jne 0x1426D8BD1
//   1426D8BD1  lea rcx,[rsp+0xE0]        <- 8 bytes, all three cuts join here with their mask in rdx   ** the site **
//   1426D8BD9  and rdx,[rcx+0x60] ; call 0x1424AEB50 (= mov [rcx+0x60],rdx ; ret)
// The counter only decides whether the roll is surely won; it never decided what comes off.
// What v0.17 does [eigene Loesung] - no finished solution for "hit count per weapon" exists (recherche-community.md);
// every block ran in the game before (see the header, "Hit counts v0.17"):
//   (1) data: the gain of the gun tables named in treffer-tabelle.ini is set to Kevin's "Wucht" (ApplyGoreFactors, with
//       its Keep / restore), the further distance stages keep the game's ratio to the first stage.
//   (2) code: a third cave at 0x1426D8BD1. Only for the mask 0xFFFF924F (not blast-class), not for the three impact
//       "weapons" of the vehicle roll, never for the player's own ped. Per limb i (0 left arm, 1 right arm, 2 left
//       leg, 3 right leg; piece bits 0x38 / 0x1C0 / 0xE00 / 0x7000 - the very mapping the game uses when it resets the
//       counters, 0x1426D8CFB-0x1426D8D32) that has a piece bit in the mask [rsp+0x140]:
//         hit piece = the bit nearest to the body (the game's own extra bits from H+0xA are always hand / foot, 12. Lesung)
//         counter   = dword [C + 0x118 + 4*i], C = [rsp+0xD0] (it already holds this hit, 0x1426D8761)
//         counter >= limit of the hit piece         -> the hit piece and every piece further out stay in the mask, and
//                                                      their bits are set in rdx so the cut leaves them
//         counter >= bruch_bei * limit (and below)  -> the limb's piece bits go, the fracture piece of the limb comes:
//                                                      0x10 + 2*i for forearm / calf, 0xF + 2*i otherwise - what the
//                                                      game's mode 1 gives for these parts (0x141A99A80, "Frage 4")
//         below                                     -> the limb's piece bits go (also hand / foot: nothing early)
//   (3) data: the game sets the piece bit only when the roll is won, and the roll is sure only from the game's limb
//       limit on (int32 at 0x1477B1678, 100). The plugin lowers that int32 to the smallest limit the cave acts on
//       (ini treffer_schwelle=auto), after the game's one-time init has run (guard at +4 neither 0 nor -1), and
//       writes the old value back on unload. See "limb limit for the hit table" below.
// State at the site (17. Lesung): every way in is `call ; mov rdx,imm32 ; test al,al ; jne/fall through`, so rax, rcx,
// r8-r11 and the flags are dead (rcx is written by the replaced instruction, the flags by the `and` behind it, rax by
// 0x1426D8BE2). The cave uses rax, r8, r9 and the flags, changes rdx only by OR-ing piece bits in, reads E / ped / C
// from their stack slots ([rsp+0x48] one writer 0x1426D7D93, [rsp+0x58] one writer 0x1426D7FAE, [rsp+0xD0] one writer
// 0x1426D800B - the first two are what the v0.16.1 cave reads), calls nothing, pushes nothing, and runs the replaced
// instruction last. No jump of the game targets 0x1426D8BD2-0x1426D8BD8; the 8 bytes hold nothing RIP-relative and no
// gs: prefix, neither does the signature or the cave. The cave page holds its own counters and limits and refers to
// nothing in this plugin: it stays valid without us.
// kSigRollCave and kSigBlastAttach contain these 8 bytes: this cave goes in LAST and comes out FIRST, so each of them
// sees its original bytes.

// <hit-ini>  (pure: no game access, no log - also compiled into the offline test of v0.17)
// treffer-tabelle.ini: Kevin's numbers. [grenzen] points per body part, [wucht_gruppe] points per hit of a group,
// [tabellen] gore table -> group, [wucht_waffe] weapon hash -> points (for the weapon's whole table), [stufen].
struct HitGroup {
    std::string name;
    bool keep = true;  // "unveraendert": the table stays as it is
    int force = 0;     // points per hit (shotguns: per shot)
    int perShot = 1;   // counting events per shot; the table gets force / perShot, rounded up
};
struct HitConfig {
    int limit[6] = {80, 140, 180, 100, 200, 250};  // hand, unterarm, oberarm, fuss, unterschenkel, oberschenkel
    int head = 40;                                 // v0.17.1: the game's head limit is lowered to this (ini kopf_schwelle=1)
    float breakAt = 0.5f, tearAt = 1.0f;
    int minGain = 1;
    int percent = 100;  // v0.18: global strength level, multiplies every force (set by the strength keys, not by the ini)
    std::vector<HitGroup> groups;
    std::vector<std::pair<std::uint32_t, std::string>> tables;  // gore table hash (GD+8) -> group name
    std::vector<std::pair<std::uint32_t, int>> weapons;         // weapon hash -> points
    int errors = 0;
    std::string firstError;
};
constexpr const char* const kHitParts[6] = {"hand", "unterarm", "oberarm", "fuss", "unterschenkel", "oberschenkel"};
// The values of treffer-tabelle.ini as of 15.12.2026 - used when the file is missing.
constexpr const char* kHitDefaultIni =
    "[grenzen]\nkopf=40\nhand=80\nunterarm=140\noberarm=180\nfuss=100\nunterschenkel=200\noberschenkel=250\n"
    "[wucht_gruppe]\npistole=33\npistole_schwer=50\nrevolver=43\nmp=33\nsturmgewehr=67\ndmr=117\nschrot=84\n"
    "schrot_zweitmunition=84\nscharfschuetze=100\nanti_material=250\nmg=83\nexplosiv=unveraendert\n"
    "nahkampf=unveraendert\nohne_zuwachs=unveraendert\n"
    "[tabellen]\n8193A7EC=pistole\nFBBDDDD9=pistole_schwer\nA6601DDB=revolver\nC136448C=mp\n23D20805=sturmgewehr\n"
    "1A798EFE=sturmgewehr\n5E270EC8=dmr\n355266B5=schrot\nAFC59404=schrot_zweitmunition\nFC160F9A=scharfschuetze\n"
    "196BCBA8=scharfschuetze\n432559EC=anti_material\n0335A6FD=mg\n4EE33BD6=explosiv\nBC77FF03=nahkampf\n"
    "6FECAF45=ohne_zuwachs\n"
    "[wucht_waffe]\n"
    "[stufen]\nbruch_bei=0.5\nab_bei=1.0\nentfernung=spiel\nmindest_zuwachs=1\nschrot_ereignisse_je_schuss=6\n"
    "schrot_zweitmunition_ereignisse_je_schuss=1\n";

std::string HitTrim(const std::string& s) {
    const char* ws = " \t\r\n";
    const auto a = s.find_first_not_of(ws);
    if (a == std::string::npos) return {};
    std::string out = s.substr(a, s.find_last_not_of(ws) - a + 1);
    for (char& ch : out)
        if (ch >= 'A' && ch <= 'Z') ch = static_cast<char>(ch - 'A' + 'a');
    return out;
}
bool HitHash(const std::string& s, std::uint32_t* out) {
    if (s.size() != 8) return false;
    for (char ch : s)
        if (!((ch >= '0' && ch <= '9') || (ch >= 'a' && ch <= 'f'))) return false;
    *out = static_cast<std::uint32_t>(std::strtoul(s.c_str(), nullptr, 16));
    return true;
}
bool HitInt(const std::string& s, int lo, int hi, int* out) {
    if (s.empty()) return false;
    char* end = nullptr;
    const long v = std::strtol(s.c_str(), &end, 10);
    if (*end || v < lo || v > hi) return false;
    *out = static_cast<int>(v);
    return true;
}
bool HitFloat(std::string s, float lo, float hi, float* out) {
    if (s.empty()) return false;
    for (char& ch : s)
        if (ch == ',') ch = '.';  // "0,5" is fine
    char* end = nullptr;
    const double v = std::strtod(s.c_str(), &end);
    if (*end || !(v >= lo && v <= hi)) return false;
    *out = static_cast<float>(v);
    return true;
}
HitGroup* HitFindGroup(HitConfig* c, const std::string& name) {
    for (HitGroup& g : c->groups)
        if (g.name == name) return &g;
    return nullptr;
}
// Reads the whole text into *c (which holds the defaults of the scalar values). A line that cannot be read counts as an
// error and changes nothing; comments start with ';' or '#', also behind a value.
void ParseHitIni(std::istream& in, HitConfig* c) {
    std::string line, section;
    std::vector<std::pair<std::string, int>> perShot;
    auto fail = [&](const std::string& what) {
        if (!c->errors++) c->firstError = what;
    };
    bool first = true;
    while (std::getline(in, line)) {
        if (first && line.rfind("\xEF\xBB\xBF", 0) == 0) line.erase(0, 3);  // UTF-8 mark of an editor
        first = false;
        const auto cut = line.find_first_of(";#");
        if (cut != std::string::npos) line.erase(cut);
        line = HitTrim(line);
        if (line.empty()) continue;
        if (line.front() == '[') {
            const auto close = line.find(']');
            section = close == std::string::npos ? std::string() : HitTrim(line.substr(1, close - 1));
            if (section != "grenzen" && section != "wucht_gruppe" && section != "tabellen" && section != "wucht_waffe" && section != "stufen")
                fail(line), section.clear();
            continue;
        }
        const auto eq = line.find('=');
        const std::string key = eq == std::string::npos ? std::string() : HitTrim(line.substr(0, eq));
        const std::string val = eq == std::string::npos ? std::string() : HitTrim(line.substr(eq + 1));
        bool ok = false;
        if (key.empty() || val.empty() || section.empty()) ok = false;
        else if (section == "grenzen") {
            if (key == "kopf") ok = HitInt(val, 1, 100000, &c->head);
            for (int k = 0; k < 6; ++k)
                if (key == kHitParts[k]) ok = HitInt(val, 1, 100000, &c->limit[k]);
        } else if (section == "wucht_gruppe") {
            HitGroup g;
            g.name = key;
            g.perShot = key == "schrot" ? 6 : 1;  // measured 15.12.2026: 6 events per shotgun shot at close range
            g.keep = val.rfind("unver", 0) == 0 || val == "0";  // "unveraendert" or 0: the table stays, its weapons pass the cave
            ok = g.keep || HitInt(val, 1, 100000, &g.force);
            if (ok) {
                if (HitGroup* old = HitFindGroup(c, key)) g.perShot = old->perShot, *old = g;
                else c->groups.push_back(g);
            }
        } else if (section == "tabellen") {
            std::uint32_t h = 0;
            ok = HitHash(key, &h);
            if (ok) {
                bool known = false;
                for (auto& t : c->tables)
                    if (t.first == h) t.second = val, known = true;
                if (!known) c->tables.push_back({h, val});
            }
        } else if (section == "wucht_waffe") {
            std::uint32_t h = 0;
            int v = 0;
            ok = HitHash(key, &h) && HitInt(val, 1, 100000, &v);
            if (ok) {
                bool known = false;
                for (auto& w : c->weapons)
                    if (w.first == h) w.second = v, known = true;
                if (!known) c->weapons.push_back({h, v});
            }
        } else {  // stufen
            const std::string tail = "_ereignisse_je_schuss";
            int v = 0;
            if (key == "bruch_bei") ok = HitFloat(val, 0.05f, 1.0f, &c->breakAt);
            else if (key == "ab_bei") ok = HitFloat(val, 0.1f, 10.0f, &c->tearAt);
            else if (key == "entfernung") ok = val == "spiel";  // the only mode built: stages keep the game's ratio
            else if (key == "mindest_zuwachs") ok = HitInt(val, 0, 1000, &c->minGain);
            else if (key.size() > tail.size() && key.compare(key.size() - tail.size(), tail.size(), tail) == 0) {
                ok = HitInt(val, 1, 64, &v);
                if (ok) perShot.push_back({key.substr(0, key.size() - tail.size()), v});
            }
        }
        if (!ok) fail(line);
    }
    for (const auto& p : perShot) {
        if (HitGroup* g = HitFindGroup(c, p.first)) g->perShot = p.second;
        else fail(p.first + "_ereignisse_je_schuss");
    }
    for (const auto& t : c->tables)
        if (!HitFindGroup(c, t.second)) fail("tabelle ohne gruppe: " + t.second);
}
const HitGroup* HitGroupOfTable(const HitConfig& c, std::uint32_t table) {
    for (const auto& t : c.tables)
        if (t.first == table)
            for (const HitGroup& g : c.groups)
                if (g.name == t.second) return &g;
    return nullptr;
}
// Points the first stage of this gore table shall add per counting event; 0 = leave the table alone.
// weaponForce > 0 = a [wucht_waffe] line of a weapon that uses the table (it beats the group).
// v0.18 [eigene Loesung]: force at a strength level, rounded, at least 1 point.
int HitScaledForce(int force, int percent) {
    if (force <= 0) return 0;
    const std::int64_t v = (static_cast<std::int64_t>(force) * percent + 50) / 100;
    return v < 1 ? 1 : v > 1000000 ? 1000000 : static_cast<int>(v);
}
int HitEventGain(const HitConfig& c, std::uint32_t table, int weaponForce) {
    const HitGroup* g = HitGroupOfTable(c, table);
    const int force = HitScaledForce(weaponForce > 0 ? weaponForce : (g && !g->keep) ? g->force : 0, c.percent);
    if (force <= 0) return 0;
    const int per = g && g->perShot > 0 ? g->perShot : 1;
    return (force + per - 1) / per;  // rounded up: n shots of `force` points surely reach n * force
}
// Gain of a further stage: the game's ratio to the first stage, rounded; a stage that had a gain keeps at least minGain.
std::int32_t HitStageGain(const HitConfig& c, int eventGain, std::int32_t first, std::int32_t stage) {
    if (first <= 0 || stage <= 0) return stage;
    std::int64_t v = (2ll * eventGain * stage + first) / (2ll * first);
    if (v < c.minGain) v = c.minGain;
    return static_cast<std::int32_t>(v > 1000000 ? 1000000 : v);
}
struct HitLimits {
    std::int32_t tear[6] = {}, brk[6] = {};  // same order as kHitParts; brk == tear = no fracture stage
    std::int32_t threshold = 0;              // smallest value the cave acts on
};
HitLimits HitLimitsOf(const HitConfig& c, bool breakStage) {
    HitLimits l;
    for (int k = 0; k < 6; ++k) {
        const double tear = static_cast<double>(c.limit[k]) * static_cast<double>(c.tearAt);
        l.tear[k] = tear < 1.0 ? 1 : tear > 1.0e6 ? 1000000 : static_cast<std::int32_t>(tear + 0.5);
        const double brk = std::ceil(static_cast<double>(c.limit[k]) * static_cast<double>(c.breakAt) - 1.0e-6);  // counter >= bruch_bei * limit
        l.brk[k] = !breakStage || brk >= l.tear[k] ? l.tear[k] : brk < 1.0 ? 1 : static_cast<std::int32_t>(brk);
        if (!k || l.brk[k] < l.threshold) l.threshold = l.brk[k];
    }
    return l;
}
// v0.18 [eigene Loesung]: shots from close range until a part is off, for the box of the strength keys and its log lines.
// The same rule as the header of treffer-tabelle.ini: limit / points per shot, rounded up. points per shot = what the
// table's first stage holds (eventGain) x counting events per shot. headLimit / limbFloor = the game's two limits as
// they stand (100, or what kopf_schwelle / treffer_schwelle lowered them to): below limbFloor a bullet tears nothing.
constexpr int kStrLevels[8] = {25, 50, 75, 100, 150, 200, 300, 400};
constexpr int kStrLevelCount = 8, kStrLevelDefault = 3;
constexpr int kShotPart[5] = {-1, 0, 3, 4, 5};  // kopf, then indices into kHitParts: hand, fuss, unterschenkel, oberschenkel
struct HitShotRow {
    int force = 0, eventGain = 0, perShot = 1;
    int shots[5] = {};  // kopf, hand, fuss, unterschenkel, oberschenkel
};
int HitShots(int limit, int pointsPerShot) { return pointsPerShot <= 0 ? 0 : (limit + pointsPerShot - 1) / pointsPerShot; }
// eventGain 0 = not read from the game yet: computed from the numbers as ApplyGoreFactors would set them.
HitShotRow HitShotsOf(const HitConfig& c, const HitLimits& l, const HitGroup& g, int eventGain, int headLimit, int limbFloor) {
    HitShotRow r;
    r.force = HitScaledForce(g.force, c.percent);
    r.perShot = g.perShot > 0 ? g.perShot : 1;
    r.eventGain = eventGain > 0 ? eventGain : (r.force + r.perShot - 1) / r.perShot;
    const int points = r.eventGain * r.perShot;
    r.shots[0] = HitShots(headLimit, points);
    for (int k = 1; k < 5; ++k) r.shots[k] = HitShots(l.tear[kShotPart[k]] > limbFloor ? l.tear[kShotPart[k]] : limbFloor, points);
    return r;
}
// Fixed numbers (the ini of 15.12.2026: pistole 33, schrot 84 / 6 events, kopf 40) at three levels, counted by hand.
bool HitShotSelfTest() {
    HitConfig c;
    c.head = 40;
    c.groups.push_back({"pistole", false, 33, 1});
    c.groups.push_back({"schrot", false, 84, 6});
    c.tables.push_back({0x8193A7ECu, "pistole"});
    c.tables.push_back({0x355266B5u, "schrot"});
    const HitLimits l = HitLimitsOf(c, true);
    struct Want { int percent, group, gain, shots[5]; };
    const Want want[] = {{50, 0, 17, {3, 6, 6, 12, 15}},  {100, 0, 33, {2, 4, 4, 7, 8}},  {400, 0, 132, {1, 1, 1, 2, 2}},
                         {25, 1, 4, {2, 5, 5, 9, 11}},    {100, 1, 14, {1, 2, 2, 3, 3}},  {400, 1, 56, {1, 1, 1, 1, 1}}};
    for (const Want& w : want) {
        c.percent = w.percent;
        const HitGroup& g = c.groups[static_cast<std::size_t>(w.group)];
        if (HitEventGain(c, c.tables[static_cast<std::size_t>(w.group)].first, 0) != w.gain) return false;
        const HitShotRow r = HitShotsOf(c, l, g, 0, c.head, 100);
        for (int k = 0; k < 5; ++k)
            if (r.shots[k] != w.shots[k]) return false;
    }
    return HitScaledForce(1, 25) == 1 && HitScaledForce(33, 25) == 8;
}
// </hit-ini>

// <hit-cave-emitter>  (pure function: the bytes of the cave for a cave at `cave` that returns to `back`; checked
// offline before v0.17.0 was built: disassembled with capstone and run on a test frame against a model, see CHANGELOG)
// data behind the code (code < 0x800; the cave is about 1350 bytes, every jump is a rel32)
constexpr std::size_t kHitCode = 0x800, kHitPass = 0x800, kHitTear = 0x808, kHitBreak = 0x810, kHitUnder = 0x818, kHitMe = 0x820,
                      kHitNoComp = 0x828, kHitPlayer = 0x830, kHitLimTear = 0x840, kHitLimBreak = 0x858;  // 6 int32 each
// the weapon variants the cave decides for: dword count, then qwords (variant hash << 32 | weapon hash) up to the page end
constexpr std::size_t kHitForeign = 0x838, kHitListCount = 0x878, kHitList = 0x880, kHitListCap = (0x1000 - 0x880) / 8;
constexpr std::uint8_t kHitOriginal[8] = {0x48, 0x8D, 0x8C, 0x24, 0xE0, 0x00, 0x00, 0x00};  // lea rcx,[rsp+0xE0]
std::size_t EmitHitCave(std::uint8_t* code, std::size_t cap, std::int64_t cave, std::int64_t back) {
    enum { kMaxLabels = 64, kMaxFixes = 96 };
    std::size_t n = 0, label[kMaxLabels] = {}, fixAt[kMaxFixes] = {};
    int fixTo[kMaxFixes] = {}, fixes = 0, labels = 0;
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
    auto data = [&](std::size_t off) { put32(static_cast<std::int64_t>(off) - static_cast<std::int64_t>(n + 4)); };  // disp32 that ends the instruction
    auto newLabel = [&]() { return labels < kMaxLabels ? labels++ : 0; };
    auto here = [&](int l) { label[l] = n; };
    auto jump = [&](std::initializer_list<int> op, int to) {  // rel32 jump to a label, patched at the end
        put(op);
        if (fixes < kMaxFixes) fixAt[fixes] = n, fixTo[fixes] = to, ++fixes;
        else n = cap + 1;  // cannot happen with the fixed layout below; makes the caller refuse the cave
        n += 4;
    };
    auto count = [&](std::size_t off) { put({0xF0, 0x48, 0xFF, 0x05}), data(off); };  // lock inc qword [counter]
    const int out = newLabel(), me = newLabel(), noComp = newLabel(), store = newLabel();
    const int scan = newLabel(), ours = newLabel(), foreign = newLabel();

    put({0x48, 0x81, 0xFA}), put32(static_cast<std::int32_t>(0xFFFF924Fu));  // cmp rdx,0xFFFFFFFFFFFF924F   the cut of a weapon that is not blast-class?
    jump({0x0F, 0x85}, out);                                 // jne out                    (8007 / B6DF / FFFFFFFF: not ours)
    put({0x48, 0x8B, 0x44, 0x24, 0x48});                     // mov rax,[rsp+0x48]         E (weapon hash at +0x7C)
    put({0x81, 0x78, 0x7C}), put32(0x2335D2E1);              // cmp dword [rax+0x7C],2335D2E1   the three impact "weapons" of the
    jump({0x0F, 0x84}, out);                                 // je out                          vehicle roll (0x1426E0055): not ours
    put({0x81, 0x78, 0x7C}), put32(static_cast<std::int32_t>(0xCEF2385Bu));  // cmp dword [rax+0x7C],CEF2385B
    jump({0x0F, 0x84}, out);                                 // je out
    put({0x81, 0x78, 0x7C}), put32(0x4C9EF866);              // cmp dword [rax+0x7C],4C9EF866
    jump({0x0F, 0x84}, out);                                 // je out
    count(kHitPass);                                         // lock inc [passes]
    // only a weapon variant whose gore table the plugin set: key = variant << 32 | weapon, as the game looks W up (0x1426D871E)
    put({0x44, 0x8B, 0x40, 0x78});                           // mov r8d,[rax+0x78]         variant hash
    put({0x49, 0xC1, 0xE0, 0x20});                           // shl r8,32
    put({0x8B, 0x40, 0x7C});                                 // mov eax,[rax+0x7C]         weapon hash (upper half of rax = 0)
    put({0x49, 0x09, 0xC0});                                 // or r8,rax
    put({0x44, 0x8B, 0x0D}), data(kHitListCount);            // mov r9d,[count]
    put({0x48, 0x8D, 0x05}), data(kHitList);                 // lea rax,[list]
    here(scan);
    put({0x45, 0x85, 0xC9});                                 // test r9d,r9d
    jump({0x0F, 0x84}, foreign);                             // jz: not in the list - melee, a table we did not set, unknown
    put({0x4C, 0x3B, 0x00});                                 // cmp r8,[rax]
    jump({0x0F, 0x84}, ours);                                // je ours
    put({0x48, 0x83, 0xC0, 0x08});                           // add rax,8
    put({0x41, 0xFF, 0xC9});                                 // dec r9d
    jump({0xE9}, scan);
    here(ours);
    put({0x48, 0x8B, 0x44, 0x24, 0x58});                     // mov rax,[rsp+0x58]         the ped
    put({0x48, 0x3B, 0x05}), data(kHitPlayer);               // cmp rax,[player]
    jump({0x0F, 0x84}, me);                                  // je: never on the player's own ped
    put({0x4C, 0x8B, 0x84, 0x24, 0xD0, 0x00, 0x00, 0x00});   // mov r8,[rsp+0xD0]          C, the counter component
    put({0x4D, 0x85, 0xC0});                                 // test r8,r8
    jump({0x0F, 0x84}, noComp);                              // jz: no counters for this ped - the game's cut stays
    put({0x4C, 0x8B, 0x8C, 0x24, 0x40, 0x01, 0x00, 0x00});   // mov r9,[rsp+0x140]         the piece mask R+0x60
    for (int i = 0; i < 4; ++i) {
        const int bit = 3 + 3 * i;                           // hand / foot piece of this limb; +1 forearm / calf; +2 next to the body
        const std::size_t low = i < 2 ? 0 : 3;               // index into the limits: arm = hand.., leg = fuss..
        const std::int32_t all = 7 << bit, keepOut = ~all;
        const int next = newLabel(), up = newLabel(), mid = newLabel(), under = newLabel();
        const int tearLow = newLabel(), tearMid = newLabel(), tearUp = newLabel(), breakLimb = newLabel(), breakMid = newLabel();
        put({0x41, 0xF7, 0xC1}), put32(all);                 // test r9d, the three piece bits of limb i
        jump({0x0F, 0x84}, next);                            // jz next limb
        put({0x41, 0x8B, 0x80}), put32(0x118 + 4 * i);       // mov eax,[r8+0x118+4*i]     the limb's counter
        put({0x41, 0xF7, 0xC1}), put32(static_cast<std::int32_t>(4 << bit));            // test r9d, piece next to the body
        jump({0x0F, 0x85}, up);                              // jnz: upper arm / thigh was hit
        put({0x41, 0xF7, 0xC1}), put32(static_cast<std::int32_t>(2 << bit));            // test r9d, middle piece
        jump({0x0F, 0x85}, mid);                             // jnz: forearm / calf was hit
        put({0x3B, 0x05}), data(kHitLimTear + 4 * low);      // cmp eax,[limit hand / fuss]
        jump({0x0F, 0x83}, tearLow);                         // jae: off
        put({0x3B, 0x05}), data(kHitLimBreak + 4 * low);     // cmp eax,[fracture limit hand / fuss]
        jump({0x0F, 0x83}, breakLimb);                       // jae: fracture
        jump({0xE9}, under);
        here(up);
        put({0x3B, 0x05}), data(kHitLimTear + 4 * (low + 2));   // cmp eax,[limit oberarm / oberschenkel]
        jump({0x0F, 0x83}, tearUp);
        put({0x3B, 0x05}), data(kHitLimBreak + 4 * (low + 2));  // cmp eax,[fracture limit oberarm / oberschenkel]
        jump({0x0F, 0x83}, breakLimb);
        jump({0xE9}, under);
        here(mid);
        put({0x3B, 0x05}), data(kHitLimTear + 4 * (low + 1));   // cmp eax,[limit unterarm / unterschenkel]
        jump({0x0F, 0x83}, tearMid);
        put({0x3B, 0x05}), data(kHitLimBreak + 4 * (low + 1));  // cmp eax,[fracture limit unterarm / unterschenkel]
        jump({0x0F, 0x83}, breakMid);
        here(under);                                         // below every limit: nothing of this limb comes off
        put({0x49, 0x81, 0xE1}), put32(keepOut);             // and r9,~pieces of limb i
        count(kHitUnder);
        jump({0xE9}, next);
        const int tearTo[3] = {tearLow, tearMid, tearUp};
        for (int k = 0; k < 3; ++k) {                        // off: the hit piece and everything further out
            const std::int32_t pieces = ((2 << k) - 1) << bit;  // 1, 3, 7 pieces counted from the hand / foot
            here(tearTo[k]);
            put({0x49, 0x81, 0xE1}), put32(keepOut);         // and r9,~pieces of limb i
            put({0x49, 0x81, 0xC9}), put32(pieces);          // or r9,pieces               inline 0x141B77B50, as in the v0.14 cave
            put({0x48, 0x81, 0xCA}), put32(pieces);          // or rdx,pieces              the cut leaves exactly these
            count(kHitTear);
            jump({0xE9}, next);
        }
        const int breakTo[2] = {breakLimb, breakMid};
        for (int k = 0; k < 2; ++k) {                        // fracture: 0xF + 2*i (limb), 0x10 + 2*i (forearm / calf)
            here(breakTo[k]);
            put({0x49, 0x81, 0xE1}), put32(keepOut);         // and r9,~pieces of limb i
            put({0x49, 0x81, 0xC9}), put32(static_cast<std::int32_t>(1 << (0xF + 2 * i + k)));  // or r9,fracture piece (bits >= 15 pass every cut)
            count(kHitBreak);
            if (k == 0) jump({0xE9}, next);
        }
        here(next);
    }
    here(store);
    put({0x4C, 0x89, 0x8C, 0x24, 0x40, 0x01, 0x00, 0x00});   // mov [rsp+0x140],r9         the mask the game's `and` reads next
    jump({0xE9}, out);
    here(foreign);                                           // the game's cut stays exactly as it is
    count(kHitForeign);
    jump({0xE9}, out);
    here(noComp);
    count(kHitNoComp);
    jump({0xE9}, out);
    here(me);
    count(kHitMe);
    here(out);
    for (std::uint8_t b : kHitOriginal) put({b});            // lea rcx,[rsp+0xE0]         the replaced instruction
    put({0xE9}), put32(back - (cave + static_cast<std::int64_t>(n) + 4));  // jmp 0x1426D8BD9
    for (int i = 0; i < fixes; ++i) {
        const auto d = static_cast<std::int32_t>(static_cast<std::int64_t>(label[fixTo[i]]) - static_cast<std::int64_t>(fixAt[i] + 4));
        if (fixAt[i] + 4 <= cap) std::memcpy(code + fixAt[i], &d, 4);
    }
    return n;  // > cap = did not fit, nothing usable
}
// </hit-cave-emitter>

HitConfig g_hitCfg;
HitLimits g_hitLim;
bool g_hitOn = false;  // ini treffer_tabelle=1 (set in ScriptMain once the numbers are read)
std::uint8_t* g_hitSite = nullptr;
static_assert(kCaveSize == 0x1000 && kHitList + 8 * kHitListCap == kCaveSize, "the list ends with the cave page");
// (variant << 32 | weapon) of every weapon variant whose gore table ApplyGoreFactors set; only ever grows, so the cave
// (which reads the count first) never sees a half-written entry: entry first, count after it.
std::vector<std::uint64_t> g_hitKeys;
int g_hitKeysInCave = 0;
bool g_hitKeysFull = false;
void HitKeyAdd(std::uint32_t weapon, std::uint32_t variant) {
    const std::uint64_t key = (static_cast<std::uint64_t>(variant) << 32) | weapon;
    for (std::uint64_t k : g_hitKeys)
        if (k == key) return;
    g_hitKeys.push_back(key);
}
void SyncHitList() {
    if (!g_hit) return;
    const int before = g_hitKeysInCave;
    while (g_hitKeysInCave < static_cast<int>(g_hitKeys.size()) && g_hitKeysInCave < static_cast<int>(kHitListCap)) {
        std::memcpy(g_hit + kHitList + 8ull * static_cast<unsigned>(g_hitKeysInCave), &g_hitKeys[static_cast<std::size_t>(g_hitKeysInCave)], 8);
        ++g_hitKeysInCave;
        InterlockedExchange(reinterpret_cast<volatile LONG*>(g_hit + kHitListCount), static_cast<LONG>(g_hitKeysInCave));
    }
    if (g_hitKeysInCave != before)
        Log("treffer-liste: %d eintraege in der hoehle (waffe+variante mit gesetzter tabelle; jede andere waffe laesst die hoehle "
            "unveraendert durch)",
            g_hitKeysInCave);
    if (g_hitKeys.size() > kHitListCap && !g_hitKeysFull) {
        g_hitKeysFull = true;
        Log("treffer-liste: FEHLER %u eintraege, platz fuer %u - der rest laeuft unveraendert durch", static_cast<unsigned>(g_hitKeys.size()),
            static_cast<unsigned>(kHitListCap));
    }
}

const char* HitLimitText(const HitLimits& l) {
    static char buf[200];
    int len = 0;
    for (int k = 0; k < 6; ++k)
        len += std::snprintf(buf + len, sizeof(buf) - static_cast<std::size_t>(len), "%s%s=%d/%d", k ? " " : "", kHitParts[k], l.tear[k], l.brk[k]);
    return buf;
}
// treffer-tabelle.ini next to better-gore.ini. Missing -> the built-in values (= the file of 15.12.2026). A file with a
// line that cannot be read is refused as a whole (FEHLER line), the built-in values are used: never half of Kevin's numbers.
void LoadHitTable(const std::string& path) {
    HitConfig c;
    bool fromFile = false;
    {
        std::ifstream f(path);
        if (f) {
            ParseHitIni(f, &c);
            fromFile = c.errors == 0;
            if (c.errors)
                Log("treffer-tabelle-datei: FEHLER %d zeile(n) in treffer-tabelle.ini nicht lesbar, erste: \"%.80s\" - datei nicht benutzt, "
                    "eingebaute standardwerte",
                    c.errors, c.firstError.c_str());
        } else Log("treffer-tabelle-datei: fehlt (treffer-tabelle.ini neben better-gore.ini) - eingebaute standardwerte");
    }
    if (!fromFile) {
        c = HitConfig{};
        std::istringstream in(kHitDefaultIni);
        ParseHitIni(in, &c);
    } else
        Log("treffer-tabelle-datei: gelesen (treffer-tabelle.ini: %u gruppen, %u tabellen, %u waffen-zeilen)",
            static_cast<unsigned>(c.groups.size()), static_cast<unsigned>(c.tables.size()), static_cast<unsigned>(c.weapons.size()));
    g_hitCfg = c;
    g_hitLim = HitLimitsOf(c, g_set.hitBreak);
    Log("treffer-grenzen: %s (punkte ab/bruch je koerperteil) bruch_bei=%.2f ab_bei=%.2f bruch_stufe=%d kleinste_grenze=%d kopf=%d "
        "(kopf: ziel der kopf-schwelle, wenn ini kopf_schwelle=1)",
        HitLimitText(g_hitLim), static_cast<double>(c.breakAt), static_cast<double>(c.tearAt), g_set.hitBreak ? 1 : 0, g_hitLim.threshold,
        c.head);
}

// signature = the proposal of recherche-treffer.md, 1 hit in the exe (0x1426D8BCD); it holds neither the imm32 that
// explosion_ansatz changes (0x1426D8BC9) nor the site of the v0.16.1 cave (0x1426D8BE2) nor a gs: byte
constexpr const char* kSigHitCave = "84 C0 75 11 48 8D 8C 24 E0 00 00 00 48 23 51 60 E8";
constexpr int kHitSiteOffset = 4;  // 0x1426D8BD1 inside the signature
// `mov rdx,0xFFFFFFFFFFFF924F ; test al,al ; jne site` at 0x1426D8BB3 = site - 30: the cut the cave looks for
constexpr std::uint8_t kHitCutHead[11] = {0x48, 0xC7, 0xC2, 0x4F, 0x92, 0xFF, 0xFF, 0x84, 0xC0, 0x75, 0x13};
// the call behind the site must be `mov [rcx+0x60],rdx ; ret` (0x1424AEB50): the mask goes on exactly as the cave left it
constexpr std::uint8_t kHitStoreHead[5] = {0x48, 0x89, 0x51, 0x60, 0xC3};

std::uint64_t HitCount(std::size_t off) {
    return g_hit ? static_cast<std::uint64_t>(*reinterpret_cast<volatile LONG64*>(g_hit + off)) : 0;
}
// same pointer and same reason as SetCavePlayer / SetRollPlayer: what a bullet does to the player stays the game's
void SetHitPlayer(const Ref& me) {
    if (!g_hit) return;
    InterlockedExchange64(reinterpret_cast<volatile LONG64*>(g_hit + kHitPlayer),
                          static_cast<LONG64>(reinterpret_cast<std::uintptr_t>(shvi::entity_ptr(me))));
}

// Must run AFTER ApplyBlastAttach and ApplyRollCave (their signatures contain the 8 bytes of this site).
void ApplyHitCave() {
    std::uint8_t* hit = nullptr;
    const int hits = FindSig(kSigHitCave, &hit);
    if (hits != 1) return Log("treffer-hoehle: FEHLER signatur %d mal gefunden (erwartet 1) - nichts geaendert", hits);
    std::uint8_t* site = hit + kHitSiteOffset;
    std::uint8_t before[sizeof(kHitOriginal)];
    std::memcpy(before, site, sizeof(before));  // the LIVE bytes of the loaded image
    if (std::memcmp(before, kHitOriginal, sizeof(kHitOriginal)) != 0)
        return Log("treffer-hoehle: FEHLER die 8 bytes an %ls+0x%llX sind nicht das original (gelesen %02X %02X %02X %02X %02X %02X %02X %02X, "
                   "erwartet 48 8D 8C 24 E0 00 00 00) - nichts geaendert",
                   g_mod.name, static_cast<unsigned long long>(site - g_mod.base), before[0], before[1], before[2], before[3], before[4],
                   before[5], before[6], before[7]);
    if (std::memcmp(site - 30, kHitCutHead, sizeof(kHitCutHead)) != 0)
        return Log("treffer-hoehle: FEHLER vor der stelle steht nicht die kuerzung FFFF924F (%ls+0x%llX) - nichts geaendert", g_mod.name,
                   static_cast<unsigned long long>(site - 30 - g_mod.base));
    const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(g_mod.base);
    const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(g_mod.base + dos->e_lfanew);
    std::uint8_t* store = RipTarget(site + 13, 4);  // target of the call at 0x1426D8BDD
    if (store < g_mod.base || store + sizeof(kHitStoreHead) > g_mod.base + nt->OptionalHeader.SizeOfImage ||
        std::memcmp(store, kHitStoreHead, sizeof(kHitStoreHead)) != 0)
        return Log("treffer-hoehle: FEHLER der aufruf hinter der stelle ist nicht mov [rcx+0x60],rdx ; ret - nichts geaendert");
    std::uint8_t* cave = AllocNear(site);
    if (!cave) return Log("treffer-hoehle: FEHLER kein freier speicher in +-2 GB um die stelle - nichts geaendert");
    static std::uint8_t code[kHitCode];
    std::memset(code, 0, sizeof(code));
    const std::size_t n = EmitHitCave(code, sizeof(code), reinterpret_cast<std::int64_t>(cave),
                                      reinterpret_cast<std::int64_t>(site) + static_cast<std::int64_t>(sizeof(kHitOriginal)));
    if (n > sizeof(code)) {
        VirtualFree(cave, 0, MEM_RELEASE);
        return Log("treffer-hoehle: FEHLER hoehle zu gross (%zu bytes) - nichts geaendert", n);
    }
    std::memcpy(cave, code, sizeof(code));
    std::memcpy(cave + kHitLimTear, g_hitLim.tear, sizeof(g_hitLim.tear));
    std::memcpy(cave + kHitLimBreak, g_hitLim.brk, sizeof(g_hitLim.brk));
    FlushInstructionCache(GetCurrentProcess(), cave, kCaveSize);

    std::uint8_t jump[sizeof(kHitOriginal)] = {0xE9, 0, 0, 0, 0, 0x90, 0x90, 0x90};
    const auto d = static_cast<std::int32_t>(cave - (site + 5));
    std::memcpy(jump + 1, &d, 4);
    DWORD error = 0;
    if (!WriteCodeStopped(site, jump, sizeof(jump), site + 1, site + sizeof(jump), &error)) {
        VirtualFree(cave, 0, MEM_RELEASE);  // nothing points at it
        return Log("treffer-hoehle: FEHLER schreiben nicht moeglich (%s %lu) - nichts geaendert",
                   error ? "VirtualProtect" : "ein thread stand 20 mal in der stelle", error);
    }
    g_hit = cave;
    g_hitSite = site;
    g_hitKeysInCave = 0;
    Log("treffer-hoehle: an, %ls+0x%llX hoehle bei %p (%zu bytes), nur kuerzung FFFF924F (keine explosions-waffe), nur waffen der "
        "treffer-liste, nicht die spielfigur, grenzen ab/bruch %s, vorher %02X %02X %02X %02X %02X %02X %02X %02X gelesen %02X %02X %02X %02X %02X %02X "
        "%02X %02X, dahinter %02X %02X %02X %02X %02X",
        g_mod.name, static_cast<unsigned long long>(site - g_mod.base), static_cast<void*>(cave), n, HitLimitText(g_hitLim), before[0],
        before[1], before[2], before[3], before[4], before[5], before[6], before[7], site[0], site[1], site[2], site[3], site[4], site[5],
        site[6], site[7], site[8], site[9], site[10], site[11], site[12]);
    SyncHitList();  // empty until the tables were set (ApplyGoreFactors); until then every weapon passes untouched
}

// Must run BEFORE the other restores of this code area (see ApplyHitCave).
void RestoreHitCave() {
    if (!g_hitSite) return;
    std::uint8_t jump[5] = {0xE9, 0, 0, 0, 0};
    const auto d = static_cast<std::int32_t>(g_hit - (g_hitSite + 5));
    std::memcpy(jump + 1, &d, 4);
    DWORD error = 0;
    // as RestoreRollCave: only if the jump is still ours; the page is freed only after the original is back and a second
    // stopped pass found no thread inside it (the cave calls nothing, a thread is in it for a few instructions only)
    const bool ours = std::memcmp(g_hitSite, jump, 5) == 0;
    std::uint8_t* cave = g_hit;
    if (ours && WriteCodeStopped(g_hitSite, kHitOriginal, sizeof(kHitOriginal), g_hitSite + 1, g_hitSite + sizeof(kHitOriginal), &error)) {
        Sleep(50);
        if (WriteCodeStopped(g_hitSite, kHitOriginal, sizeof(kHitOriginal), g_hitSite + 1, g_hitSite + sizeof(kHitOriginal), &error)) {
            g_hit = nullptr;
            VirtualFree(cave, 0, MEM_RELEASE);
        }
    }  // else: the jump stays and so does the cave (it needs nothing from this plugin)
    g_hitSite = nullptr;
    g_hit = nullptr;
    g_hitKeysInCave = 0;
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
template <class T>
bool RdOk(std::uintptr_t a, T* out) {  // like Rd, but tells a failed read from a real 0
    SIZE_T got = 0;
    return a >= 0x10000 && ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<LPCVOID>(a), out, sizeof(T), &got) && got == sizeof(T);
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
    else known->ours = want;  // v0.18: a new strength level writes a known value again; `original` stays the game's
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

// v0.16.2 table dump as key=value (for werkzeug\log-auswerten.py). Read only; a failed read prints "unbekannt".
const char* ByteText(std::uintptr_t at) {
    static char buf[4][12];
    static int n = 0;
    char* b = buf[n++ % 4];
    std::uint8_t v = 0;
    if (RdOk(at, &v)) std::snprintf(b, 12, "%u", v);
    else std::snprintf(b, 12, "unbekannt");
    return b;
}
const char* FloatText(std::uintptr_t at) {
    static char buf[4][24];
    static int n = 0;
    char* b = buf[n++ % 4];
    float v = 0;
    if (RdOk(at, &v)) std::snprintf(b, 24, "%.4f", static_cast<double>(v));
    else std::snprintf(b, 24, "unbekannt");
    return b;
}
// The stages of one gore table GD: lists with "/" between the stages, weakest first (at most 6 are printed, "stufen="
// is the real number). grenze / chance / zuwachs = what stands in the table now (with our factors), *_original = the
// game's values (what stood there before the mod wrote).
void StageLists(std::uintptr_t gd, char* out, std::size_t cap) {
    std::uint32_t count = 0;
    std::uintptr_t stages = 0;
    if (!gd || !RdOk(gd + 0x1C, &count) || !RdOk(gd + 0x20, &stages) || count > 64 || (count && !stages)) {
        std::snprintf(out, cap, "stufen=unbekannt");
        return;
    }
    char col[6][72] = {};
    int len[6] = {};
    const std::uint32_t shown = count < 6 ? count : 6;
    for (std::uint32_t i = 0; i < shown; ++i) {
        const std::uintptr_t s = stages + 12ull * i;
        std::uint32_t orig[3] = {}, cur[3] = {};
        for (int k = 0; k < 3; ++k) cur[k] = Current(s + 4ull * static_cast<unsigned>(k), &orig[k]);
        for (int k = 0; k < 6; ++k) {
            const std::uint32_t bits = k < 3 ? cur[k] : orig[k - 3];
            const std::size_t room = sizeof(col[k]) - static_cast<std::size_t>(len[k]);
            if (room < 14) continue;
            float v = 0;
            std::memcpy(&v, &bits, 4);
            if (k % 3 == 2) len[k] += std::snprintf(col[k] + len[k], room, "%s%d", i ? "/" : "", static_cast<std::int32_t>(bits));
            else if (k % 3 == 1) len[k] += std::snprintf(col[k] + len[k], room, "%s%.4f", i ? "/" : "", static_cast<double>(v));
            else len[k] += std::snprintf(col[k] + len[k], room, "%s%.6g", i ? "/" : "", static_cast<double>(v));
        }
    }
    for (int k = 0; k < 6; ++k)
        if (!len[k]) std::snprintf(col[k], sizeof(col[k]), "-");
    std::snprintf(out, cap, "stufen=%u grenze=%s chance=%s zuwachs=%s grenze_original=%s chance_original=%s zuwachs_original=%s", count,
                  col[0], col[1], col[2], col[3], col[4], col[5]);
}

bool g_hitLogged = false;  // v0.17: the lines "treffer-tabelle" were written
int g_hitTablesSet = 0;
// v0.18, for the strength keys: what the last complete pass left in the game. gain = first stage, read back.
struct StrTable { std::uint32_t table; int group; std::int32_t gain; };  // group = index into g_hitCfg.groups, -1 = none
std::vector<StrTable> g_strTables;
std::vector<std::pair<std::uint32_t, int>> g_strWeapons;  // weapon hash (first variant) -> group index
int g_strWritten = 0;      // tables that got at least one new value in the last pass
bool g_strPassOk = false;  // a pass read both stores since the level was set
// One pass: which classes use each table, then scale the gains of single-class tables. dump=true logs everything.
int ApplyGoreFactors(bool dump) {
    if (!g_goreGlobal) return 0;
    struct Users { std::uintptr_t gd; std::uint8_t use = 0; int weapons = 0; bool blast = false; int forced = 0; bool conflict = false; };
    std::vector<Users> users;
    // v0.16.2: one row per weapon variant, written as "waffe-kv" after the tables were read
    struct DumpRow { std::uint32_t weapon, variant, group, type; std::uint8_t cls; std::uintptr_t gd; bool flagKnown; std::uint8_t flag; };
    std::vector<DumpRow> rows;
    struct HitVar { std::uintptr_t gd; std::uint32_t weapon, variant; bool first; };  // v0.17: for the list of the hit cave
    std::vector<HitVar> hitVars;
    auto userOf = [&](std::uintptr_t gd) -> Users& {
        for (Users& u : users)
            if (u.gd == gd) return u;
        users.push_back({gd, 0, 0, false, 0, false});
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
            if (dump) {
                // v0.14: glied_ansatz = flag 0x40 at [[W+0x30]+0x10]+0x16E, what 0x1426E03E0 tests (12. Lesung): 0 = the game
                // strips pieces 5/8/11/14 from this blast-class weapon unless explosion_ansatz is on. Read only.
                Log("waffe %08X variante %08X gruppe=%08X art=%u tabelle=%08X glied_ansatz=%u", hash, Rd<std::uint32_t>(w + 0x20), group,
                    Rd<std::uint32_t>(Rd<std::uintptr_t>(w + 0x10) + 0x1C), gd ? Rd<std::uint32_t>(gd + 8) : 0u,
                    (Rd<std::uint8_t>(Rd<std::uintptr_t>(Rd<std::uintptr_t>(w + 0x30) + 0x10) + 0x16E) & 0x40u) >> 6);
                // v0.16.2: the whole flag byte, read with a check at every step (a failed read = "unbekannt", not 0)
                DumpRow r{hash, Rd<std::uint32_t>(w + 0x20), group, Rd<std::uint32_t>(Rd<std::uintptr_t>(w + 0x10) + 0x1C), cls, gd, false, 0};
                std::uintptr_t wx = 0, wd = 0;
                r.flagKnown = w && RdOk(w + 0x30, &wx) && wx && RdOk(wx + 0x10, &wd) && wd && RdOk(wd + 0x16E, &r.flag);
                rows.push_back(r);
            }
            if (!gd) continue;
            Users& u = userOf(gd);
            u.use |= cls;
            ++u.weapons;
            // v0.17: a table that a damage-type-7 weapon uses stays with v0.14; a [wucht_waffe] line counts for the whole table
            if (Rd<std::uint32_t>(Rd<std::uintptr_t>(w + 0x10) + 0x1C) == kDamageExplosion) u.blast = true;
            if (g_hitOn) hitVars.push_back({gd, hash, Rd<std::uint32_t>(w + 0x20), i == 0});
            if (g_hitOn)
                for (const auto& forced : g_hitCfg.weapons)
                    if (forced.first == hash) {
                        if (u.forced && u.forced != forced.second) u.conflict = true;  // two weapons, two values, one table
                        else u.forced = forced.second;
                    }
        }
    });
    int tables = 0, scaledNow = 0;
    int hitTables = 0, hitChanged = 0, hitVariants = 0, hitBlast = 0, hitNoGain = 0, hitConflict = 0;  // v0.17, for the start line
    std::vector<StrTable> strTables;  // v0.18
    std::vector<std::pair<std::uint32_t, int>> strWeapons;
    int hitWritten = 0;
    const bool okG = ForEachEntry(g_goreGlobal, kTypeGore, [&](std::uintptr_t e) {
        const auto gd = Rd<std::uintptr_t>(e + 0x10);
        if (!gd) return;
        ++tables;
        const auto name = Rd<std::uint32_t>(gd + 8);
        const auto count = Rd<std::uint32_t>(gd + 0x1C);
        const auto stages = Rd<std::uintptr_t>(gd + 0x20);
        Users none{gd, 0, 0, false, 0, false};
        const Users* u = &none;
        for (const Users& x : users)
            if (x.gd == gd) u = &x;
        // v0.17 hit table: points per counting event for the first stage of this table (0 = the table is not ours)
        int eventGain = 0;
        std::int32_t firstGain = 0;
        if (g_hitOn && okW) {  // only with the weapon list read: it tells which tables belong to blast weapons
            if (u->conflict) ++hitConflict;
            eventGain = HitEventGain(g_hitCfg, name, u->conflict ? 0 : u->forced);
            std::uint32_t firstOrig = 0;
            if (count && stages) Current(stages + 8, &firstOrig);
            firstGain = static_cast<std::int32_t>(firstOrig);
            if (eventGain && u->blast) eventGain = 0, ++hitBlast;          // explosion tables stay exactly as v0.14 set them
            else if (eventGain && firstGain <= 0) eventGain = 0, ++hitNoGain;  // no stage or gain 0: nothing to scale
        }
        // v0.17: a table the hit table sets is a gun table. The machine guns (group "heavy", damage type 4) were in the
        // explosion class since v0.5; with a value in treffer-tabelle.ini their table gets neither gore_explosion nor
        // explosion_reichweite / explosion_chance any more (limits and chances stay the game's). Never a table of a
        // damage-type-7 weapon: eventGain is 0 for those (above).
        const bool asGun = eventGain && u->use == kBoom;
        const std::uint8_t cls = asGun ? static_cast<std::uint8_t>(kGun) : u->use;
        const float factor = cls == kBoom ? g_set.boomFactor : cls == kGun ? g_set.bulletFactor : 1.0f;
        const bool openTop = (cls == kBoom && g_set.openTopBoom) || (cls == kGun && g_set.openTopGun);
        char hitNew[96] = {}, hitOld[96] = {};
        int hitLen = 0, hitOldLen = 0;
        bool hitDiffers = false;
        char text[600];
        int len = 0;
        const int scaledBefore = scaledNow;
        std::int32_t strongest = 0;  // explosions: a stronger blast never gives less gore than a weaker one
        for (std::uint32_t i = 0; i < count && i < 16 && stages; ++i) {
            const std::uintptr_t s = stages + 12ull * i;
            std::uint32_t gainOrig = 0, limitOrig = 0;
            const std::int32_t gain0 = static_cast<std::int32_t>(Current(s + 8, &gainOrig));
            Current(s, &limitOrig);
            const std::int32_t origGain = static_cast<std::int32_t>(gainOrig);
            std::int32_t base = origGain;
            if (cls == kBoom && g_set.openTopBoom) base = strongest = origGain > strongest ? origGain : strongest;
            auto wantGain = static_cast<std::int32_t>(base * factor + 0.5f);
            if (eventGain) {  // v0.17: Kevin's points instead of the factor; further stages keep the game's ratio
                wantGain = HitStageGain(g_hitCfg, eventGain, firstGain, origGain);
                hitDiffers = hitDiffers || wantGain != origGain;
                if (hitLen < 80) hitLen += std::snprintf(hitNew + hitLen, sizeof(hitNew) - static_cast<std::size_t>(hitLen), "%s%d", i ? "/" : "", wantGain);
                if (hitOldLen < 80)
                    hitOldLen += std::snprintf(hitOld + hitOldLen, sizeof(hitOld) - static_cast<std::size_t>(hitOldLen), "%s%d", i ? "/" : "", origGain);
            }
            // v0.18: a hit-table value is also written when it equals the game's - a strength level may have left another one
            if (wantGain != origGain || eventGain) scaledNow += Keep(s + 8, static_cast<std::uint32_t>(wantGain));
            float limit = 0;
            std::memcpy(&limit, &limitOrig, 4);
            if (openTop && i + 1 == count) scaledNow += Keep(s, Bits(1.0e9f));  // top stage: no damage is "too strong" for gore
            else if (cls == kBoom && g_set.boomRange != 1.0f) scaledNow += Keep(s, Bits(limit * g_set.boomRange));
            if (cls == kBoom && g_set.boomChance != 1.0f) {  // chance x factor, at most 1.0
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
        }
        if (eventGain) {
            ++hitTables, hitVariants += u->weapons, hitChanged += hitDiffers ? 1 : 0;
            int groupIndex = -1;  // v0.18: what the box of the strength keys shows
            if (const HitGroup* g = HitGroupOfTable(g_hitCfg, name)) groupIndex = static_cast<int>(g - g_hitCfg.groups.data());
            strTables.push_back({name, groupIndex, Rd<std::int32_t>(stages + 8)});
            if (scaledNow != scaledBefore) ++hitWritten;
            for (const HitVar& v : hitVars)
                if (v.gd == gd) {
                    HitKeyAdd(v.weapon, v.variant);
                    if (v.first) HitKeyAdd(v.weapon, 0);  // the game takes the first variant when E+0x78 is 0 (0x1452F711A)
                    if (v.first) strWeapons.push_back({v.weapon, groupIndex});
                }
            if (!g_hitLogged) {
                const HitGroup* g = HitGroupOfTable(g_hitCfg, name);
                Log("treffer-tabelle-zeile tabelle=%08X gruppe=%s wucht=%d ereignisse_je_schuss=%d je_ereignis=%d zuwachs=%s original=%s "
                    "waffen=%d quelle=%s als_kugelwaffe=%d staerke=%d%%",
                    name, g ? g->name.c_str() : "-", u->forced ? u->forced : g ? g->force : 0, g ? g->perShot : 1, eventGain, hitNew, hitOld,
                    u->weapons, u->forced ? "wucht_waffe" : "wucht_gruppe", asGun ? 1 : 0, g_hitCfg.percent);
            }
        }
        if (dump) {
            const char* use = cls == kBoom ? "explosion" : cls == kGun ? "kugel" : cls == 0 ? "-" : "gemischt";
            Log("tabelle %08X waffen=%d klasse=%s alle_teile=%u faktor=%.1f stufen(grenze chance zuwachs):%s", name, u->weapons, use,
                Rd<std::uint8_t>(gd + 0xC), factor, len ? text : " -");
            // v0.16.2: the same table as key=value, with GD+0x10 = head chance of the game's second head way (0x141E47A7D)
            char kv[600];
            StageLists(gd, kv, sizeof(kv));
            Log("tabelle-kv tabelle=%08X waffen=%d klasse=%s alle_teile=%s kopf_chance=%s faktor=%.1f %s", name, u->weapons, use,
                ByteText(gd + 0xC), FloatText(gd + 0x10), factor, kv);
        }
    });
    // v0.16.2: one machine-readable line per weapon variant (only once both stores were readable, so no line twice)
    if (dump && okW && okG)
        for (const DumpRow& r : rows) {
            char flag[80], kv[600];
            if (r.flagKnown)
                std::snprintf(flag, sizeof(flag), "kz=0x%02X kz08=%u kz10=%u kz20=%u kz40=%u", r.flag, (r.flag >> 3) & 1u, (r.flag >> 4) & 1u,
                              (r.flag >> 5) & 1u, (r.flag >> 6) & 1u);
            else std::snprintf(flag, sizeof(flag), "kz=unbekannt kz08=unbekannt kz10=unbekannt kz20=unbekannt kz40=unbekannt");
            if (r.gd) StageLists(r.gd, kv, sizeof(kv));
            else std::snprintf(kv, sizeof(kv), "stufen=0");
            std::uint32_t table = 0;
            const bool tableOk = r.gd && RdOk(r.gd + 8, &table);
            char tableText[16];
            if (tableOk) std::snprintf(tableText, sizeof(tableText), "%08X", table);
            else std::snprintf(tableText, sizeof(tableText), "%s", r.gd ? "unbekannt" : "keine");
            Log("waffe-kv waffe=%08X variante=%08X gruppe=%08X art=%u klasse=%s tabelle=%s %s alle_teile=%s kopf_chance=%s %s", r.weapon,
                r.variant, r.group, r.type, r.cls == kBoom ? "explosion" : r.cls == kGun ? "kugel" : "andere", tableText, flag,
                r.gd ? ByteText(r.gd + 0xC) : "unbekannt", r.gd ? FloatText(r.gd + 0x10) : "unbekannt", kv);
        }
    if (g_hitOn && okW && okG && !g_hitLogged) {  // v0.17: once, at the first pass that could read both stores
        g_hitLogged = true;
        g_hitTablesSet = hitTables;
        Log("treffer-tabelle: an, %d tabellen gesetzt (%d davon mit neuem wert), %d waffen-varianten, nicht gesetzt: "
            "explosions-tabelle=%d ohne_zuwachs=%d; %u gruppen, %u tabellen-zeilen, %u waffen-zeilen in der ini",
            hitTables, hitChanged, hitVariants, hitBlast, hitNoGain, static_cast<unsigned>(g_hitCfg.groups.size()),
            static_cast<unsigned>(g_hitCfg.tables.size()), static_cast<unsigned>(g_hitCfg.weapons.size()));
        if (hitConflict)
            Log("treffer-tabelle: FEHLER %d tabelle(n) mit zwei verschiedenen werten in [wucht_waffe] - diese zeilen gelten nicht, es "
                "bleibt der wert der gruppe",
                hitConflict);
    }
    if (g_hitOn && okW && okG) SyncHitList();
    if (g_hitOn && okW && okG) g_strTables.swap(strTables), g_strWeapons.swap(strWeapons), g_strWritten = hitWritten, g_strPassOk = true;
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


// ---------------------------------------------------------------- limit watch (v0.16.2, read only)
// The gore decision compares a limb counter with one of two int32 (recherche-treffer.md "Frage 1"):
//   1426D87B2  add ebx,-5 ; lea rcx,[0x1477B1670] ; lea rdx,[0x1477B1678] ; cmp ebx,2 ; cmovb rdx,rcx ; ... cmp eax,[rdx]
// index 5/6 (head) -> 0x1477B1670, index 0-4 (limbs, torso) -> 0x1477B1678. The game fills both once, at the first hit
// that gets there (tunables 0xBC5858FB / 0xBD9934FF, default 100); the guards stand 4 bytes behind each value. The
// signature starts behind the two gs: instructions of that init and holds none (1 hit in the exe, 15.12.2026).
// Nothing is written. Signature not found or addresses not 8 apart -> "unbekannt".
constexpr const char* kSigThreshold =
    "83 C3 FB 48 8D 0D ?? ?? ?? ?? 48 8D 15 ?? ?? ?? ?? 83 FB 02 48 0F 42 D1 41 8A 4F 0C 3B 02 0F 93 C0 80 E1 FE 08 C1";
std::uintptr_t g_thrHead = 0, g_thrLimb = 0;  // 0 = unknown
struct Thresholds {
    bool known = false;
    std::int32_t head = 0, limb = 0;
    std::uint32_t headGuard = 0, limbGuard = 0;
};
Thresholds g_thrLast;
Thresholds ReadThresholds() {
    Thresholds t;
    t.known = g_thrHead && RdOk(g_thrHead, &t.head) && RdOk(g_thrHead + 4, &t.headGuard) && RdOk(g_thrLimb, &t.limb) &&
              RdOk(g_thrLimb + 4, &t.limbGuard);
    return t;
}
const char* ThresholdText(const Thresholds& t) {
    static char buf[2][120];
    static int n = 0;
    char* b = buf[n++ % 2];
    if (!t.known) std::snprintf(b, 120, "kopf=unbekannt kopf_waechter=unbekannt glieder=unbekannt glieder_waechter=unbekannt");
    else std::snprintf(b, 120, "kopf=%d kopf_waechter=0x%X glieder=%d glieder_waechter=0x%X", t.head, t.headGuard, t.limb, t.limbGuard);
    return b;
}
void ResolveThresholds() {
    std::uint8_t* hit = nullptr;
    const int n = FindSig(kSigThreshold, &hit);
    if (n != 1) return Log("schwellen: %s (signatur %d mal gefunden, erwartet 1)", ThresholdText(Thresholds{}), n);
    const auto head = reinterpret_cast<std::uintptr_t>(RipTarget(hit + 6, 4));   // lea rcx, [rip+x]
    const auto limb = reinterpret_cast<std::uintptr_t>(RipTarget(hit + 13, 4));  // lea rdx, [rip+x]
    if (limb != head + 8)
        return Log("schwellen: %s (adressen unerwartet: %ls+0x%llX / +0x%llX, erwartet 8 byte abstand)", ThresholdText(Thresholds{}),
                   g_mod.name, static_cast<unsigned long long>(head - reinterpret_cast<std::uintptr_t>(g_mod.base)),
                   static_cast<unsigned long long>(limb - reinterpret_cast<std::uintptr_t>(g_mod.base)));
    g_thrHead = head;
    g_thrLimb = limb;
    g_thrLast = ReadThresholds();
    Log("schwellen: %s adresse_kopf=%ls+0x%llX adresse_glieder=%ls+0x%llX leser=%ls+0x%llX (kopf = zaehler 5/6, glieder = "
        "zaehler 0-4; waechter 0 = vom spiel noch nicht gesetzt, dann kommt spaeter schwellen-wechsel)",
        ThresholdText(g_thrLast), g_mod.name, static_cast<unsigned long long>(head - reinterpret_cast<std::uintptr_t>(g_mod.base)),
        g_mod.name, static_cast<unsigned long long>(limb - reinterpret_cast<std::uintptr_t>(g_mod.base)), g_mod.name,
        static_cast<unsigned long long>(hit - g_mod.base));
}
void WatchThresholds(std::uint32_t now) {  // once a second: one line when a value or a guard changed
    static std::uint32_t last = 0;
    if (!g_thrHead || now - last < 1000) return;
    last = now;
    const Thresholds t = ReadThresholds();
    if (t.known == g_thrLast.known && t.head == g_thrLast.head && t.limb == g_thrLast.limb && t.headGuard == g_thrLast.headGuard &&
        t.limbGuard == g_thrLast.limbGuard)
        return;
    Log("schwellen-wechsel: %s (vorher: %s)", ThresholdText(t), ThresholdText(g_thrLast));
    g_thrLast = t;
}

// ---------------------------------------------------------------- limb limit for the hit table (v0.17, ini treffer_schwelle)
// The cave at 0x1426D8BD1 can only judge a piece the game has put into the mask, and the game puts the hit piece in
// only when its roll is won; the roll is sure (p = 1.0) once the limb counter has reached the int32 at 0x1477B1678
// (0x1426D87CE `cmp eax,[rdx] ; setae` -> H+0xC bit 0 -> 0x1426D8952). With the game's 100, a fracture at 40 points or a
// hand at 80 would come by the table's chance only. So the plugin lowers that one int32 to the smallest limit the cave
// acts on [eigene Loesung, the proposal of recherche-treffer.md "Schritt 1"]. Read 15.12.2026 (17. Lesung):
//   - the value has ONE reader (0x1426D87BC / 0x1426D87CE) and ONE writer, the one-time init 0x1426D9D28:
//     _Init_thread_header(guard) ; cmp guard,-1 ; jne skip ; value = tunable 0xBD9934FF or 100 ; mov [value],eax ;
//     _Init_thread_footer(guard). Guard 0 = not yet run, -1 = running, anything else = done (log 15.12.: 0x8000029A).
//   - so the write waits until the guard is neither 0 nor -1; after that the game never writes the value again.
// Only lowered, never raised; a value that is neither the game's nor ours is left alone; back on unload.
// What else changes (price, in STAND.md): the same int32 also serves counter 4 (torso), and "counter >= limit" makes the
// roll sure for every weapon that counts - a won roll is the way into the game's head branch (0x1426D89D2) earlier than
// with 100. treffer_schwelle=0 leaves the int32 alone (then stages below 100 points come by chance only).
std::int32_t g_thrWant = 0, g_thrGame = 0;  // want 0 = nothing to do
bool g_thrOurs = false;
void KeepLimbThreshold(std::uint32_t now) {
    static std::uint32_t last = 0;
    if (!g_thrWant || !g_thrLimb || (last && now - last < 250)) return;
    last = now ? now : 1;
    std::int32_t value = 0;
    std::uint32_t guard = 0;
    if (!RdOk(g_thrLimb, &value) || !RdOk(g_thrLimb + 4, &guard)) return;
    if (guard == 0 || guard == 0xFFFFFFFFu) return;  // the game's init has not run (or runs right now): it would overwrite us
    if (g_thrOurs) {
        if (value == g_thrWant) return;
        Log("treffer-schwelle: der wert ist jetzt %d (nicht mehr unsere %d) - jemand anders hat ihn geaendert, wir lassen ihn", value, g_thrWant);
        g_thrOurs = false, g_thrWant = 0;
        return;
    }
    if (value < 1 || value > 100000) {
        Log("treffer-schwelle: FEHLER die spiel-schwelle liest sich als %d - nichts geaendert", value);
        g_thrWant = 0;
        return;
    }
    if (value <= g_thrWant) {
        Log("treffer-schwelle: spiel-schwelle %d liegt schon auf oder unter der kleinsten grenze %d - nichts geaendert", value, g_thrWant);
        g_thrWant = 0;
        return;
    }
    if (!WriteInt(g_thrLimb, g_thrWant)) {
        Log("treffer-schwelle: FEHLER schreiben nicht moeglich (%lu) - nichts geaendert", GetLastError());
        g_thrWant = 0;
        return;
    }
    g_thrGame = value, g_thrOurs = true;
    Log("treffer-schwelle: glieder-schwelle des spiels %d -> %d (kleinste grenze der treffer-tabelle), waechter 0x%X, gelesen %d", value,
        g_thrWant, guard, Rd<std::int32_t>(g_thrLimb));
}
void RestoreLimbThreshold() {
    if (g_thrOurs && Rd<std::int32_t>(g_thrLimb) == g_thrWant) WriteInt(g_thrLimb, g_thrGame);  // only if still ours
    g_thrOurs = false, g_thrWant = 0;
}
// ---------------------------------------------------------------- head limit (v0.17.1, ini kopf_schwelle)
// Same building block as the limb limit above, for the int32 at 0x1477B1670 (guard +4): counters 5 and 6 (head) are
// compared with it only (recherche-treffer.md "Frage 5", way "fest nach Zahl"). Head hits until the head way is sure =
// limit / gain of the weapon's table, rounded up. Only lowered, never raised; back on unload. [eigene Loesung]
std::int32_t g_headWant = 0, g_headGame = 0;  // want 0 = nothing to do
bool g_headOurs = false;
void KeepHeadThreshold(std::uint32_t now) {
    static std::uint32_t last = 0;
    if (!g_headWant || !g_thrHead || (last && now - last < 250)) return;
    last = now ? now : 1;
    std::int32_t value = 0;
    std::uint32_t guard = 0;
    if (!RdOk(g_thrHead, &value) || !RdOk(g_thrHead + 4, &guard)) return;
    if (guard == 0 || guard == 0xFFFFFFFFu) return;  // the game's init has not run (or runs right now): it would overwrite us
    if (g_headOurs) {
        if (value == g_headWant) return;
        Log("kopf-schwelle: der wert ist jetzt %d (nicht mehr unsere %d) - jemand anders hat ihn geaendert, wir lassen ihn", value, g_headWant);
        g_headOurs = false, g_headWant = 0;
        return;
    }
    if (value < 1 || value > 100000) {
        Log("kopf-schwelle: FEHLER die spiel-schwelle liest sich als %d - nichts geaendert", value);
        g_headWant = 0;
        return;
    }
    if (value <= g_headWant) {
        Log("kopf-schwelle: spiel-schwelle %d liegt schon auf oder unter dem ziel %d - nichts geaendert", value, g_headWant);
        g_headWant = 0;
        return;
    }
    if (!WriteInt(g_thrHead, g_headWant)) {
        Log("kopf-schwelle: FEHLER schreiben nicht moeglich (%lu) - nichts geaendert", GetLastError());
        g_headWant = 0;
        return;
    }
    g_headGame = value, g_headOurs = true;
    Log("kopf-schwelle: kopf-schwelle des spiels %d -> %d ([grenzen] kopf der treffer-tabelle), waechter 0x%X, gelesen %d", value,
        g_headWant, guard, Rd<std::int32_t>(g_thrHead));
}
void RestoreHeadThreshold() {
    if (g_headOurs && Rd<std::int32_t>(g_thrHead) == g_headWant) WriteInt(g_thrHead, g_headGame);  // only if still ours
    g_headOurs = false, g_headWant = 0;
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

// ---------------------------------------------------------------- strength keys (v0.18, ini staerke_tasten)
// Kevin 15.12.2026: one switch for all guns - more or fewer hits until a part is off - and a box that shows how many
// shots each weapon group needs. [eigene Loesung] built from blocks that ran in the game (header, "Strength keys v0.18"):
//   level     one of kStrLevels (percent). It multiplies the force of every group that has a number (HitEventGain);
//             limits, the game's two limits and the "unveraendert" groups stay. A change calls ApplyGoreFactors - the
//             function of the start - once; Keep() writes the new values and leaves Scaled.original (the game's) alone.
//   keys      first press of either key only shows the box; presses while it shows change the level. The key callback
//             runs on the window thread and only counts presses in atomics; the script drains them once per frame.
//   box       built into a draw list only when something changed (level, weapon in hand, fade), submitted per frame
//             while it shows. Nothing is read from the game per frame: the numbers come from the last table pass.
//   file      <game>\shvi\better-gore-staerke.txt holds the percent; missing or unreadable = 100.
constexpr std::uint32_t kStrShowMs = 6000, kStrFadeMs = 300, kStrWeaponMs = 250;
std::atomic<std::uint32_t> g_strVk[2];  // [0] staerker, [1] schwaecher; 0 = off. Set once, before g_strOn.
std::atomic<int> g_strPress[2];
std::atomic<bool> g_strDown[2];
bool g_strKeyboard = false;  // keyboard_register took the callback (shvi_plugin_load)
// Window thread (shvi.h:120-124): no natives, no log. Key repeat arrives as more downs -> only a down that was up counts.
void StrengthOnKey(std::uint32_t vk, int isDown, void*) {
    for (int k = 0; k < 2; ++k) {
        if (!vk || vk != g_strVk[k].load(std::memory_order_relaxed)) continue;
        const bool down = isDown != 0;
        if (g_strDown[k].exchange(down, std::memory_order_relaxed) != down && down) g_strPress[k].fetch_add(1, std::memory_order_relaxed);
    }
}
bool ForegroundIsGame() {  // the pattern of the trainer's input.cpp:319-325
    const HWND w = GetForegroundWindow();
    if (!w) return false;
    DWORD pid = 0;
    GetWindowThreadProcessId(w, &pid);
    return pid == GetCurrentProcessId();
}

bool g_strOn = false;
int g_strLevel = kStrLevelDefault;  // index into kStrLevels
std::string g_strFile;
bool g_strVisible = false, g_strDirty = true, g_strRowsDue = false, g_strNatives = false;
std::uint32_t g_strShowUntil = 0, g_strWeaponMs = 0;
int g_strChanges = 0, g_strShown = 0, g_strHandGroup = -1;
float g_strAspect = 16.0f / 9.0f;
shvi::ui::DrawList g_strList;
shvi::vi::EngineBackend g_strBackend;

const char* KeyName(std::uint32_t vk) {
    static char buf[2][8];
    static int n = 0;
    char* b = buf[n++ % 2];
    if (vk >= 0x70 && vk <= 0x7B) std::snprintf(b, 8, "F%u", vk - 0x6F);
    else std::snprintf(b, 8, "aus");
    return b;
}
// The rows of the box, in the order of treffer-tabelle.ini. German names for the groups of the ini of 15.12.2026; a group
// Kevin adds later shows under its ini name. Groups without a number show only when they are one of the eleven.
struct StrRow {
    int group = -1;
    std::string label;
    bool set = false, real = false;  // set: the group has a number; real: the points were read back from the game
    HitShotRow s;
};
constexpr const char* const kStrNames[11][2] = {
    {"pistole", "Pistole"},
    {"pistole_schwer", "Schwere Pistole"},
    {"revolver", "Revolver"},
    {"mp", "MP"},
    {"sturmgewehr", "Sturmgewehr"},
    {"dmr", "Gewehr halbautomatisch"},
    {"schrot", "Schrotflinte"},
    {"schrot_zweitmunition", "Schrot Zweitmunition"},
    {"scharfschuetze", "Scharfschütze"},
    {"anti_material", "Anti-Material"},
    {"mg", "MG"}};
std::vector<StrRow> StrengthRows() {
    std::vector<StrRow> rows;
    // the game's two limits as they stand: lowered (or about to be) = our target, else the game's 100
    const int headLimit = g_headWant > 0 ? g_headWant : 100, limbFloor = g_thrWant > 0 ? g_thrWant : 100;
    for (std::size_t i = 0; i < g_hitCfg.groups.size() && rows.size() < 14; ++i) {
        const HitGroup& g = g_hitCfg.groups[i];
        StrRow r;
        r.group = static_cast<int>(i);
        for (const auto& nm : kStrNames)
            if (g.name == nm[0]) r.label = nm[1];
        r.set = !g.keep && g.force > 0;
        if (r.label.empty() && !r.set) continue;  // explosiv, nahkampf, ohne_zuwachs: never touched, no row
        if (r.label.empty()) r.label = g.name;
        if (r.set) {
            std::int32_t gain = 0;  // two tables of one group hold the same value; if not, the weaker one counts
            for (const StrTable& t : g_strTables)
                if (t.group == r.group && t.gain > 0 && (!gain || t.gain < gain)) gain = t.gain;
            r.real = g_strPassOk && gain > 0;
            r.s = HitShotsOf(g_hitCfg, g_hitLim, g, r.real ? gain : 0, headLimit, limbFloor);
        }
        rows.push_back(r);
    }
    return rows;
}
void StrengthLogRows() {
    for (const StrRow& r : StrengthRows())
        if (r.set)
            Log("staerke-zeile gruppe=%s wucht=%d je_ereignis=%d ereignisse_je_schuss=%d kopf=%d hand=%d fuss=%d unterschenkel=%d "
                "oberschenkel=%d quelle=%s stufe=%d%%",
                g_hitCfg.groups[static_cast<std::size_t>(r.group)].name.c_str(), r.s.force, r.s.eventGain, r.s.perShot, r.s.shots[0],
                r.s.shots[1], r.s.shots[2], r.s.shots[3], r.s.shots[4], r.real ? "tabelle" : "rechnung", g_hitCfg.percent);
}
int StrengthLoad(const std::string& path) {  // index into kStrLevels
    std::ifstream f(path);
    if (!f) return kStrLevelDefault;  // no file yet: 100 %
    std::string text;
    std::getline(f, text);
    const int v = std::atoi(text.c_str());
    for (int i = 0; i < kStrLevelCount; ++i)
        if (kStrLevels[i] == v) return i;
    Log("staerke: FEHLER datei better-gore-staerke.txt nicht lesbar (\"%.20s\", erlaubt: 25 50 75 100 150 200 300 400) - 100%%", text.c_str());
    return kStrLevelDefault;
}
void StrengthSave() {
    std::ofstream f(g_strFile, std::ios::trunc);
    if (f) f << kStrLevels[g_strLevel] << "\n";
    if (!f) Log("staerke: FEHLER datei %s nicht schreibbar - die stufe gilt nur bis zum beenden", g_strFile.c_str());
}
// One table pass with the new level - the function of the start and of the 30-s check, nothing else writes.
void StrengthSet(int level, std::uint32_t now) {
    const int before = kStrLevels[g_strLevel];
    g_strLevel = level;
    g_hitCfg.percent = kStrLevels[level];
    g_strPassOk = false;
    ++g_strChanges;
    const bool ok = ApplyGoreFactors(false) > 0 && g_strPassOk;
    g_tablesMs = ok ? (now ? now : 1) : 0;  // not readable right now: KeepGoreFactors tries again at its next call
    if (ok) Log("staerke-wechsel: %d%% -> %d%% (tabellen neu gesetzt=%d)", before, g_hitCfg.percent, g_strWritten);
    else
        Log("staerke: FEHLER wechsel %d%% -> %d%%: gore-tabellen gerade nicht lesbar - wird beim naechsten tabellen-lauf gesetzt", before,
            g_hitCfg.percent);
    g_strRowsDue = true;
    g_strDirty = true;
    StrengthSave();
}
void StrengthInit(const std::string& dir) {
    if (!g_set.strKeys) return Log("staerke: aus (ini staerke_tasten=0) - staerke fest 100%%, keine tasten, keine anzeige");
    if (!g_hitOn) return Log("staerke: aus (ini treffer_tabelle=0: es gibt keine wucht, die eine stufe aendern koennte)");
    if (!g_goreGlobal) return Log("staerke: FEHLER gore-tabellen nicht gefunden - staerke fest 100%%, tasten aus");
    if (g_set.keyError)
        Log("staerke: FEHLER taste_staerker / taste_schwaecher nicht lesbar (erlaubt: F1 bis F12, 0 oder leer) - diese taste ist aus");
    if (g_set.keyUp && g_set.keyUp == g_set.keyDown) {
        Log("staerke: FEHLER taste_staerker und taste_schwaecher sind dieselbe taste (%s) - taste_schwaecher ist aus",
            KeyName(static_cast<std::uint32_t>(g_set.keyUp)));
        g_set.keyDown = 0;
    }
    g_strFile = dir + "better-gore-staerke.txt";
    g_strLevel = StrengthLoad(g_strFile);
    g_hitCfg.percent = kStrLevels[g_strLevel];  // before the first table pass
    g_strRowsDue = true;
    if (!g_strKeyboard) {
        Log("staerke: FEHLER tastatur-anmeldung (keyboard_register) fehlt in diesem scripthook - tasten und anzeige aus, stufe=%d%% aus der "
            "datei gilt, datei=%s",
            g_hitCfg.percent, g_strFile.c_str());
        g_set.keyUp = g_set.keyDown = 0;
    } else {
        g_strVk[0].store(static_cast<std::uint32_t>(g_set.keyUp), std::memory_order_relaxed);
        g_strVk[1].store(static_cast<std::uint32_t>(g_set.keyDown), std::memory_order_relaxed);
        Log("staerke: an, stufe=%d%%, tasten staerker=%s schwaecher=%s, datei=%s", g_hitCfg.percent,
            KeyName(static_cast<std::uint32_t>(g_set.keyUp)), KeyName(static_cast<std::uint32_t>(g_set.keyDown)), g_strFile.c_str());
    }
    g_strOn = true;
}

// The box [Design, eigene Loesung]: right edge, below the corner where the game shows its own status, 6 s. Dark panel,
// one accent colour, numbers right-aligned in columns; the row of the weapon in hand has a bar and bold text.
// Lengths are screen heights, a width is height / aspect (trainer menu.cpp:175); text of `scale` is scale x 0.06 high.
void StrengthBuild(float alpha) {
    namespace ui = shvi::ui;
    using ui::Color;
    auto fade = [alpha](Color c) {
        c.a = static_cast<std::uint8_t>(static_cast<float>(c.a) * alpha);
        return c;
    };
    const Color kPanel{10, 12, 16, 214}, kHead{16, 18, 24, 238}, kAccent{200, 52, 52, 255}, kRowHi{200, 52, 52, 60};
    const Color kText{236, 238, 242, 255}, kDim{150, 155, 166, 255}, kFaint{98, 102, 114, 255}, kLine{255, 255, 255, 22};
    const Color kWhite{255, 255, 255, 255};
    const float a = g_strAspect;
    auto W = [a](float h) { return h / a; };
    auto rect = [&](float x, float y, float w, float h, Color c) {
        ui::DrawCmd d;
        d.kind = ui::DrawCmd::Rect;
        d.x = x, d.y = y, d.w = w, d.h = h, d.color = fade(c);
        g_strList.push_back(std::move(d));
    };
    auto text = [&](const std::string& t, float x, float y, float h, float scale, int font, Color c, ui::Align al) {
        ui::DrawCmd d;
        d.kind = ui::DrawCmd::Text;
        d.text = t;
        d.x = x, d.y = y + (h - scale * 0.06f) * 0.5f, d.scale = scale, d.font = font, d.color = fade(c), d.align = al;
        g_strList.push_back(std::move(d));
    };
    g_strList.clear();
    const std::vector<StrRow> rows = StrengthRows();
    const float w = W(0.60f), x0 = 1.0f - W(0.030f) - w, pad = W(0.014f), xr = x0 + w - pad;
    const float hHead = 0.046f, hLine = 0.003f, hSub = 0.028f, hCol = 0.026f, hRow = 0.027f, hFoot = 0.036f;
    const float total = hHead + hLine + hSub + hCol + hRow * static_cast<float>(rows.size()) + hFoot;
    float y = 0.185f;
    rect(x0, y, w, total, kPanel);
    rect(x0, y, w, hHead, kHead);
    char buf[96];
    std::snprintf(buf, sizeof(buf), "Better Gore – Stärke %d %%", g_hitCfg.percent);
    text(buf, x0 + pad, y, hHead, 0.38f, ui::font::Display, kText, ui::Align::Left);
    std::string hint;
    if (g_set.keyDown) hint += std::string(KeyName(static_cast<std::uint32_t>(g_set.keyDown))) + " schwächer";
    if (g_set.keyDown && g_set.keyUp) hint += "  ·  ";
    if (g_set.keyUp) hint += std::string(KeyName(static_cast<std::uint32_t>(g_set.keyUp))) + " stärker";
    text(hint, xr, y, hHead, 0.21f, ui::font::Regular, kDim, ui::Align::Right);
    y += hHead;
    rect(x0, y, w, hLine, kAccent);
    y += hLine;
    bool allReal = true;
    for (const StrRow& r : rows) allReal = allReal && (!r.set || r.real);
    text(allReal ? "Schüsse aus der Nähe, bis das Teil ab ist" : "Schüsse aus der Nähe, bis das Teil ab ist (gerechnet)", x0 + pad, y, hSub,
         0.20f, ui::font::Regular, kDim, ui::Align::Left);
    y += hSub;
    const float col[5] = {x0 + w * 0.48f, x0 + w * 0.58f, x0 + w * 0.68f, x0 + w * 0.84f, xr};  // right edges
    const char* const head[5] = {"Kopf", "Hand", "Fuß", "Unterschenkel", "Oberschenkel"};
    for (int k = 0; k < 5; ++k) text(head[k], col[k], y, hCol, 0.20f, ui::font::Bold, kDim, ui::Align::Right);
    y += hCol;
    rect(x0 + pad, y - 0.001f, w - 2.0f * pad, 0.001f, kLine);
    for (const StrRow& r : rows) {
        const bool hand = r.group == g_strHandGroup;
        if (hand) rect(x0, y, w, hRow, kRowHi), rect(x0, y, W(0.005f), hRow, kAccent);
        const int font = hand ? ui::font::Bold : ui::font::Regular;
        const Color c = hand ? kWhite : r.set ? kText : kFaint;
        text(r.label, x0 + pad, y, hRow, 0.24f, font, c, ui::Align::Left);
        if (!r.set) text("unverändert", xr, y, hRow, 0.21f, ui::font::Regular, kFaint, ui::Align::Right);
        else
            for (int k = 0; k < 5; ++k) {
                std::snprintf(buf, sizeof(buf), "%d", r.s.shots[k]);
                text(buf, col[k], y, hRow, 0.24f, font, c, ui::Align::Right);
            }
        y += hRow;
    }
    // the eight levels, the current one marked
    rect(x0 + pad, y + 0.004f, w - 2.0f * pad, 0.001f, kLine);
    const float cell = (w - 2.0f * pad) / static_cast<float>(kStrLevelCount), cy = y + 0.009f, ch = hFoot - 0.015f;
    for (int i = 0; i < kStrLevelCount; ++i) {
        const float cx = x0 + pad + cell * static_cast<float>(i);
        if (i == g_strLevel) rect(cx + W(0.002f), cy, cell - W(0.004f), ch, kAccent);
        std::snprintf(buf, sizeof(buf), "%d", kStrLevels[i]);
        text(buf, cx + cell * 0.5f, cy, ch, 0.20f, i == g_strLevel ? ui::font::Bold : ui::font::Regular,
             i == g_strLevel ? kWhite : i == kStrLevelDefault ? kText : kDim, ui::Align::Center);
    }
}
void StrengthPress(int dir, std::uint32_t now) {
    if (!g_strVisible) {  // the first press only shows the box
        g_strVisible = true, g_strDirty = true, g_strWeaponMs = 0;
        ++g_strShown;
        if (shvi::native_exists("_GET_ASPECT_RATIO")) {  // as the trainer, menu.cpp:1023-1031
            const float v = N::_GET_ASPECT_RATIO();
            if (v > 1.0f && v < 4.0f) g_strAspect = v;
        }
    } else {
        const int level = g_strLevel + dir;
        if (level >= 0 && level < kStrLevelCount) StrengthSet(level, now);
    }
    g_strShowUntil = now + kStrShowMs;
}
// Every frame of the script. Idle cost: two atomic exchanges. While the box shows: one native per 250 ms and the draw calls.
void StrengthTick(std::uint32_t now) {
    if (!g_strOn) return;
    const int up = g_strPress[0].exchange(0, std::memory_order_relaxed), down = g_strPress[1].exchange(0, std::memory_order_relaxed);
    if ((up || down) && ForegroundIsGame()) {
        for (int i = 0; i < up && i < 8; ++i) StrengthPress(+1, now);
        for (int i = 0; i < down && i < 8; ++i) StrengthPress(-1, now);
    }
    if (g_strRowsDue && g_strPassOk) g_strRowsDue = false, g_strDirty = true, StrengthLogRows();
    if (!g_strVisible) return;
    const std::int32_t left = static_cast<std::int32_t>(g_strShowUntil - now);
    if (left <= 0) {
        g_strVisible = false;
        g_strList.clear();
        return;
    }
    if (!g_strWeaponMs || now - g_strWeaponMs >= kStrWeaponMs) {  // which row is the weapon in hand
        g_strWeaponMs = now ? now : 1;
        if (!g_strNatives) g_strNatives = shvi::native_exists("PLAYER_PED_ID") && shvi::native_exists("GET_CURRENT_PED_WEAPON");
        int group = -1;
        if (g_strNatives) {
            const Ref me = N::PLAYER_PED_ID();
            const std::uint32_t weapon = Valid(me) ? CurrentWeapon(me) : 0;
            for (const auto& w : g_strWeapons)
                if (weapon && w.first == weapon) group = w.second;
        }
        if (group != g_strHandGroup) g_strHandGroup = group, g_strDirty = true;
    }
    const bool fading = left < static_cast<std::int32_t>(kStrFadeMs);
    if (g_strDirty || fading) {
        StrengthBuild(fading ? static_cast<float>(left) / static_cast<float>(kStrFadeMs) : 1.0f);
        g_strDirty = false;
    }
    if (!g_strList.empty()) shvi::ui::Submit(g_strBackend, g_strList);  // UI_DRAW_RECT / UI_DRAW_TEXT (vi_ui.hpp:37-45)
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

// ---------------------------------------------------------------- hit lab, part 1 (v0.16.2, ini messung_treffer=1)
// Counters for the balance line and the entry OnShot calls; the lab itself stands behind the limb lab it builds on.
bool g_hitLab = false;
int g_hitWindows = 0, g_hitShots = 0, g_hitLines = 0, g_hitMoved = 0, g_hitNone = 0, g_hitResets = 0;
void HitShot(const Ref& me, std::uint32_t now);  // a new shot of the player: opens the window or counts into the open one
void HitHold(std::uint32_t now);                 // the shot flag is still set (automatic fire): the window stays open
void PStartBalance();                // v0.22 particle start cave (ini messung_partikel_start / brocken_partikel_code)
void ImpactBalance();                // v0.23 impact lab (ini messung_einschuss)
bool ImpactOn();

// ---------------------------------------------------------------- particle start cave (v0.22, ini messung_partikel_start / brocken_partikel_code)
// Proposal A2 of recherche-brocken.md "Lesung 15.12. (3)", read again 15.12.2026 with capstone ("Lesung 15.12. (4)").
// The particle start 0x144AD9DD0 writes the reciprocal of the life span (1/s) into the new particle:
//   144ADA45A  vmovss [rsi+0x9C], xmm0
//   144ADA462  vmovss [rsi+0xA0], xmm9
//   144ADA46A  vmovss [rsi+0x98], xmm13     <- 8 bytes `C5 7A 11 AE 98 00 00 00`, replaced by `jmp cave ; 3 nop`
//   144ADA472  mov [rsi+0x7C], bpl ... 144ADA47E movzx eax, word [rsi+0x8A] ; and eax,0xFFFFBFFF ; or eax,ecx
// There: rsi = particle, rbx = emitter instance (0x144ADA29F `mov rbx,rbp`, 0x144ADA452 reads [rbx+0x268]),
// particle rule R = [rbx+0x90] (the game reads it the same way at 0x144ADA4FC), xmm13 = Newton-refined 1 / life
// (0x144ADA120 vrcpps, 0x144ADA1F3 / 0x144ADA38E with xmm10 = 1.0; life = max(0.01, ...) at 0x144ADA0DA) and is not
// read again before the epilogue restores it (0x144ADA932). Free at the site: rax (written at 0x144ADA47E), rdx and
// r8 (dead after the calls 0x144ADA401 / 0x144ADA417, written before any read on every path: 0x144ADA4C1 / C9,
// 0x144ADA54C / 554, 0x144ADA722 / 72A) and the flags (`and eax` at 0x144ADA485 writes them first). ecx must stay
// (read at 0x144ADA48A) and does. No gs: byte in the site or the signature, nothing RIP-relative in the 8 bytes, no
// jump of the game into 0x144ADA46B-71 (all rel32 of .text and every jump of the function checked).
// The cave: runs the replaced store; for a rule drawn as a model ([R+0x411] == 1) it counts the start (lock xadd),
// notes rule + original reciprocal in a ring of 32, and - if the rule passes the kind mask (0 = every model rule) -
// replaces a reciprocal above 1/target by 1/target, compared as unsigned bits: 0 (never dies), negative, infinite and
// NaN values stay as they are. Only integer instructions: no xmm / ymm register is touched. No call, push or pop.
// The target is a float in the page (+inf = no limit), the mod changes it without patching again.
// Technique = the caves since v0.14 (AllocNear, WriteCodeStopped, live bytes, restore - all in game); lock xadd /
// lock inc: Intel SDM vol. 2 (XADD, INC with LOCK); unsigned compare of positive floats by their bits: IEEE 754
// ordering. Layout, ring and the limit rule [eigene Loesung aus belegten Bausteinen].
// Price: runs for EVERY new particle of the game (4 instructions for a non-model particle); with the limit every
// model particle of the chosen rules lives at least `target` (pool 5952 for all effects, limit per emitter).
// <pstart-cave-emitter>
constexpr const char* kSigPStartSite = "C5 FA 11 86 9C 00 00 00 C5 7A 11 8E A0 00 00 00 C5 7A 11 AE 98 00 00 00";
constexpr int kPStartSiteOffset = 16;  // 0x144ADA46A inside the signature (which starts at 0x144ADA45A)
constexpr std::uint8_t kPStartOriginal[8] = {0xC5, 0x7A, 0x11, 0xAE, 0x98, 0x00, 0x00, 0x00};  // vmovss [rsi+0x98],xmm13
constexpr std::size_t kPStartCode = 0xC0, kPStartInv = 0xC0, kPStartNeed = 0xC4, kPStartAll = 0xC8, kPStartLimited = 0xD0;
constexpr std::size_t kPStartRing = 0x100, kPStartRingCap = 32;  // 16 bytes each: rule pointer, reciprocal bits, 4 unused
constexpr std::uint32_t kPStartNoLimit = 0x7F800000u;            // +inf: no finite reciprocal is above it
constexpr std::uint32_t kPStartKindGameObject = 1u << 26;        // ptxu_GameObject in the low half of [R+0x180]
// Fills code[0..kPStartCode) for a page at `cave`; returns the length of the code.
std::size_t EmitPStartCave(std::uint8_t* code, std::int64_t cave, std::int64_t site) {
    std::size_t n = 0, out[5] = {}, outs = 0;
    auto put = [&](std::initializer_list<int> b) {
        for (int x : b) code[n++] = static_cast<std::uint8_t>(x);
    };
    auto rel = [&](std::int64_t target) {  // disp32 that ends the instruction
        const auto d = static_cast<std::int32_t>(target - (cave + static_cast<std::int64_t>(n) + 4));
        std::memcpy(code + n, &d, 4);
        n += 4;
    };
    auto toOut = [&](int op) {  // jcc rel8 to the exit, fixed up below
        put({op, 0});
        out[outs++] = n;
    };
    for (std::uint8_t b : kPStartOriginal) put({b});                                     // vmovss [rsi+0x98],xmm13   the replaced instruction
    put({0x48, 0x8B, 0x83, 0x90, 0x00, 0x00, 0x00});                                     // mov rax,[rbx+0x90]        particle rule R
    put({0x48, 0x85, 0xC0});                                                             // test rax,rax
    toOut(0x74);                                                                         // jz out
    put({0x80, 0xB8, 0x11, 0x04, 0x00, 0x00, 0x01});                                     // cmp byte [rax+0x411],1    drawn as a model?
    toOut(0x75);                                                                         // jne out                   every other particle leaves here
    put({0xBA, 0x01, 0x00, 0x00, 0x00});                                                 // mov edx,1
    put({0xF0, 0x48, 0x0F, 0xC1, 0x15}), rel(cave + static_cast<std::int64_t>(kPStartAll));  // lock xadd [all],rdx   rdx = number of this start
    put({0x83, 0xE2, static_cast<int>(kPStartRingCap - 1)});                             // and edx,31
    put({0xC1, 0xE2, 0x04});                                                             // shl edx,4
    put({0x4C, 0x8D, 0x05}), rel(cave + static_cast<std::int64_t>(kPStartRing));         // lea r8,[ring]
    put({0x49, 0x01, 0xD0});                                                             // add r8,rdx
    put({0x49, 0x89, 0x00});                                                             // mov [r8],rax              rule
    put({0x8B, 0x96, 0x98, 0x00, 0x00, 0x00});                                           // mov edx,[rsi+0x98]        the game's reciprocal (bits)
    put({0x41, 0x89, 0x50, 0x08});                                                       // mov [r8+8],edx
    put({0x44, 0x8B, 0x05}), rel(cave + static_cast<std::int64_t>(kPStartNeed));         // mov r8d,[need]
    put({0x45, 0x85, 0xC0});                                                             // test r8d,r8d
    put({0x74, 0x09});                                                                   // jz +9                     0 = every model rule
    put({0x44, 0x85, 0x80, 0x80, 0x01, 0x00, 0x00});                                     // test [rax+0x180],r8d      kind bits of the rule
    toOut(0x74);                                                                         // jz out
    put({0x81, 0xFA, 0x00, 0x00, 0x80, 0x7F});                                           // cmp edx,0x7F800000
    toOut(0x73);                                                                         // jae out                   inf, NaN, negative: untouched
    put({0x8B, 0x05}), rel(cave + static_cast<std::int64_t>(kPStartInv));                // mov eax,[1/target]
    put({0x39, 0xC2});                                                                   // cmp edx,eax
    toOut(0x76);                                                                         // jbe out                   lives long enough already
    put({0x89, 0x86, 0x98, 0x00, 0x00, 0x00});                                           // mov [rsi+0x98],eax
    put({0xF0, 0x48, 0xFF, 0x05}), rel(cave + static_cast<std::int64_t>(kPStartLimited));  // lock inc qword [limited]
    for (std::size_t i = 0; i < outs; ++i) code[out[i] - 1] = static_cast<std::uint8_t>(n - out[i]);
    put({0xE9}), rel(site + 8);                                                          // out: jmp 0x144ADA472
    return n;
}
// </pstart-cave-emitter>

std::uint8_t* g_pstartSite = nullptr;
struct PStartRule {
    std::uintptr_t rule = 0;
    std::uint32_t n = 0;
};
struct PStart {
    bool measure = false;
    int sec = 0;  // the limit in seconds, 0 = none
    std::uint64_t seenAll = 0, shownLimited = 0, balanceAll = 0, balanceLimited = 0;
    std::uint32_t lineMs = 0, starts = 0, sampled = 0, forever = 0, odd = 0, lines = 0;  // since the last line
    float lo = 0, hi = 0;
    PStartRule rules[8];
    std::uint32_t ruleCount = 0, ruleMore = 0;
};
PStart g_pstart;
std::uint64_t PStartCount(std::size_t off) {
    return g_pstartCave ? static_cast<std::uint64_t>(*reinterpret_cast<volatile LONG64*>(g_pstartCave + off)) : 0;
}
// the limit of the cave: seconds -> 1/s as float bits in the page; 0 = no limit. No patch, one aligned 4-byte write.
void SetPStartTarget(int sec) {
    if (!g_pstartCave) return;
    std::uint32_t bits = kPStartNoLimit;
    const float inv = sec > 0 ? 1.0f / static_cast<float>(sec > 120 ? 120 : sec) : 0.0f;
    if (sec > 0) std::memcpy(&bits, &inv, 4);
    InterlockedExchange(reinterpret_cast<volatile LONG*>(g_pstartCave + kPStartInv), static_cast<LONG>(bits));
    g_pstart.sec = sec > 120 ? 120 : sec < 0 ? 0 : sec;
}

void ApplyPStartCave() {
    PStart& s = g_pstart;
    s.measure = g_set.startLab && g_set.log;
    const int sec = g_set.lifeCode ? g_set.lifeSec : 0;
    if (!s.measure) Log("partikel-start: messung aus (%s)", g_set.startLab ? "braucht log=1" : "ini messung_partikel_start=0");
    if (sec <= 0)
        Log("brocken-partikel: weg=code aus (%s) - lebenszeit der partikel wie im original", g_set.lifeCode ? "ini brocken_partikel_s=0"
                                                                                                             : "ini brocken_partikel_code=0");
    if (!s.measure && sec <= 0) return Log("partikel-start: keine stelle geaendert");
    std::uint8_t* hit = nullptr;
    const int hits = FindSig(kSigPStartSite, &hit);
    if (hits != 1) return Log("partikel-start: FEHLER signatur %d mal gefunden (erwartet 1) - keine stelle geaendert", hits);
    std::uint8_t* site = hit + kPStartSiteOffset;
    std::uint8_t live[sizeof(kPStartOriginal)];
    std::memcpy(live, site, sizeof(live));  // the LIVE bytes of the loaded image
    if (std::memcmp(live, kPStartOriginal, sizeof(live)) != 0)
        return Log("partikel-start: FEHLER die bytes an %ls+0x%llX sind nicht das original (gelesen %02X %02X %02X %02X %02X %02X %02X "
                   "%02X, erwartet C5 7A 11 AE 98 00 00 00) - keine stelle geaendert",
                   g_mod.name, static_cast<unsigned long long>(site - g_mod.base), live[0], live[1], live[2], live[3], live[4], live[5],
                   live[6], live[7]);
    std::uint8_t* cave = AllocNear(site);
    if (!cave) return Log("partikel-start: FEHLER kein freier speicher in +-2 GB um die stelle - keine stelle geaendert");
    std::uint8_t code[kPStartCode] = {};
    const std::size_t len = EmitPStartCave(code, reinterpret_cast<std::int64_t>(cave), reinterpret_cast<std::int64_t>(site));
    std::memcpy(cave, code, sizeof(code));  // the rest of the fresh page is zero: counters and ring start empty
    const std::uint32_t none = kPStartNoLimit, need = g_set.lifeOnlyObj ? kPStartKindGameObject : 0;
    std::memcpy(cave + kPStartInv, &none, 4);  // no limit until SetPStartTarget below
    std::memcpy(cave + kPStartNeed, &need, 4);
    FlushInstructionCache(GetCurrentProcess(), cave, kCaveSize);
    std::uint8_t jump[sizeof(kPStartOriginal)] = {0xE9, 0, 0, 0, 0, 0x90, 0x90, 0x90};
    const auto d = static_cast<std::int32_t>(cave - (site + 5));
    std::memcpy(jump + 1, &d, 4);
    g_pstartCave = cave;  // before the write: the target must stand in the page when the first thread comes through
    SetPStartTarget(sec);
    g_pstartCave = nullptr;
    DWORD error = 0;
    if (!WriteCodeStopped(site, jump, sizeof(jump), site + 1, site + sizeof(jump), &error)) {
        VirtualFree(cave, 0, MEM_RELEASE);  // nothing points at it
        s.sec = 0;
        return Log("partikel-start: FEHLER schreiben nicht moeglich (%s %lu) - keine stelle geaendert",
                   error ? "VirtualProtect" : "ein thread stand 20 mal in der stelle", error);
    }
    g_pstartCave = cave;  // from here on WriteCodeStopped also waits for threads inside this page
    g_pstartSite = site;
    Log("partikel-start: hoehle an, stelle %ls+0x%llX (8 bytes, hoehle %zu bytes bei %p), vorher C5 7A 11 AE 98 00 00 00; zaehlt jeden "
        "neuen modell-partikel (regel r411=1), messung=%d",
        g_mod.name, static_cast<unsigned long long>(site - g_mod.base), len, static_cast<void*>(cave), s.measure ? 1 : 0);
    if (sec > 0)
        Log("brocken-partikel: an, ziel %d s, weg=code: jeder neue modell-partikel (%s) lebt mindestens %d s, keiner kuerzer als im "
            "original; zaehler in partikel-start / bilanz-partikel-start (braucht log=1)",
            s.sec, g_set.lifeOnlyObj ? "nur regeln mit ptxu_GameObject" : "alle regeln mit r411=1", s.sec);
}

void RestorePStartCave() {
    if (!g_pstartCave) return;
    std::uint8_t* cave = g_pstartCave;
    std::uint8_t jump[5] = {0xE9, 0, 0, 0, 0};
    const auto d = static_cast<std::int32_t>(cave - (g_pstartSite + 5));
    std::memcpy(jump + 1, &d, 4);
    DWORD error = 0;
    // only where the jump is still ours; the page is freed only after a second stopped pass found
    // no thread inside it (the cave calls nothing, a thread is in it for a few instructions)
    if (std::memcmp(g_pstartSite, jump, 5) == 0 && WriteCodeStopped(g_pstartSite, kPStartOriginal, sizeof(kPStartOriginal), g_pstartSite + 1,
                                                                    g_pstartSite + sizeof(kPStartOriginal), &error)) {
        Sleep(50);
        if (WriteCodeStopped(g_pstartSite, kPStartOriginal, sizeof(kPStartOriginal), g_pstartSite + 1,
                             g_pstartSite + sizeof(kPStartOriginal), &error)) {
            g_pstartCave = nullptr;
            VirtualFree(cave, 0, MEM_RELEASE);
        }
    }  // else: the jump stays and so does the cave (it needs nothing from this plugin)
    g_pstartCave = nullptr;
    g_pstartSite = nullptr;
}

// Every frame one read of the counter; new starts are taken from the ring (the newest 32 at most - with more than 32
// starts between two frames the rest is counted but not sampled). At most one line per second, only after a change.
void PStartTick(std::uint32_t now) {
    PStart& s = g_pstart;
    if (!g_pstartCave || !s.measure) return;
    const std::uint64_t all = PStartCount(kPStartAll);
    if (all != s.seenAll) {
        const std::uint64_t fresh = all - s.seenAll;
        const std::uint32_t take = fresh > kPStartRingCap ? static_cast<std::uint32_t>(kPStartRingCap) : static_cast<std::uint32_t>(fresh);
        for (std::uint32_t k = 0; k < take; ++k) {
            const std::uint8_t* e = g_pstartCave + kPStartRing + ((all - 1 - k) & (kPStartRingCap - 1)) * 16;
            std::uintptr_t rule = 0;
            std::uint32_t bits = 0;
            std::memcpy(&rule, e, 8);
            std::memcpy(&bits, e + 8, 4);
            ++s.sampled;
            if (bits == 0) ++s.forever;                    // reciprocal 0: the particle never dies of age
            else if (bits >= kPStartNoLimit) ++s.odd;      // inf / NaN / negative
            else {
                float inv = 0;
                std::memcpy(&inv, &bits, 4);
                const float life = 1.0f / inv;
                if (s.lo == 0.0f || life < s.lo) s.lo = life;
                if (life > s.hi) s.hi = life;
            }
            std::uint32_t i = 0;
            while (i < s.ruleCount && s.rules[i].rule != rule) ++i;
            if (i < s.ruleCount) ++s.rules[i].n;
            else if (s.ruleCount < 8) s.rules[s.ruleCount].rule = rule, s.rules[s.ruleCount++].n = 1;
            else ++s.ruleMore;
        }
        s.starts += static_cast<std::uint32_t>(fresh);
        s.seenAll = all;
    }
    if (!s.starts || now - s.lineMs < 1000) return;
    s.lineMs = now;
    char rules[512] = {};
    std::size_t at = 0;
    for (std::uint32_t i = 0; i < s.ruleCount && at + 80 < sizeof(rules); ++i) {
        const PStartRule& r = s.rules[i];
        std::uint64_t kinds = 0;
        char tag[48] = "?";
        if (RdOk(r.rule + 0x180, &kinds)) std::snprintf(tag, sizeof(tag), "gameobject=%d", static_cast<int>(kinds >> 26 & 1));
        at += static_cast<std::size_t>(std::snprintf(rules + at, sizeof(rules) - at, "%s0x%llX[%s]=%u", i ? ", " : "",
                                                     static_cast<unsigned long long>(r.rule), tag, r.n));
    }
    if (s.ruleMore && at + 40 < sizeof(rules)) std::snprintf(rules + at, sizeof(rules) - at, ", weitere=%u", s.ruleMore);
    const std::uint64_t limited = PStartCount(kPStartLimited);
    Log("partikel-start: +%u modell-partikel (stichprobe %u), lebenszeit original min=%.2f max=%.2f s, ohne_ende=%u unklar=%u (regeln: %s), "
        "begrenzt=+%llu, ziel=%d s",
        s.starts, s.sampled, static_cast<double>(s.lo), static_cast<double>(s.hi), s.forever, s.odd, rules,
        static_cast<unsigned long long>(limited - s.shownLimited), s.sec);
    ++s.lines;
    s.shownLimited = limited;
    s.starts = s.sampled = s.forever = s.odd = s.ruleCount = s.ruleMore = 0;
    s.lo = s.hi = 0;
}

void PStartBalance() {
    PStart& s = g_pstart;
    if (!g_pstartCave) return Log("bilanz-partikel-start: hoehle=aus");
    const std::uint64_t all = PStartCount(kPStartAll), limited = PStartCount(kPStartLimited);
    Log("bilanz-partikel-start: hoehle=an modell_partikel=%llu (+%llu) begrenzt=%llu (+%llu) ziel_s=%d nur_gameobject=%d messung=%d zeilen=%u",
        static_cast<unsigned long long>(all), static_cast<unsigned long long>(all - s.balanceAll), static_cast<unsigned long long>(limited),
        static_cast<unsigned long long>(limited - s.balanceLimited), s.sec, g_set.lifeOnlyObj ? 1 : 0, s.measure ? 1 : 0, s.lines);
    s.balanceAll = all, s.balanceLimited = limited;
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
            "keins_glied_fehlte=%d keins_glied_dran=%d keins_kein_ereignis=%d unbekannt=%d) hoehle_durchlauf=%llu hoehle_explosion=%llu "
            "treffer(fenster=%d schuesse=%d zeilen=%d bewegt=%d fenster_ohne=%d ruecksetzer=%d) schwellen(%s)",
            g_deaths, g_shots, g_corpseShots, g_lateShots, g_tears, g_tearWhole, g_tearSection, g_tearNone, g_tearWhole,
            g_tearSection, g_tearAttach, g_tearKeeper, g_blasts, g_blastLines, g_blastSection, g_blastWhole, g_blastGone, g_blastOn,
            g_blastNoEvent, g_blastUnknown, static_cast<unsigned long long>(CaveCount(kCavePass)),
            static_cast<unsigned long long>(CaveCount(kCaveBoom)), g_hitWindows, g_hitShots, g_hitLines, g_hitMoved, g_hitNone,
            g_hitResets, ThresholdText(g_thrLast));
        // v0.17: own line (the line above is at the length limit of one log line)
        if (g_hitOn)
            Log("bilanz-treffer: hoehle=%s kuerzung_durchlauf=%llu kuerzung_offen=%llu bruch_stufe=%llu unter_grenze=%llu "
                "kuerzung_spieler=%llu kuerzung_ohne_zaehler=%llu durchgelassen_fremd=%llu liste=%d tabellen_gesetzt=%d schwelle_gesetzt=%d (%s)",
                g_hit ? "an" : "aus", static_cast<unsigned long long>(HitCount(kHitPass)),
                static_cast<unsigned long long>(HitCount(kHitTear)), static_cast<unsigned long long>(HitCount(kHitBreak)),
                static_cast<unsigned long long>(HitCount(kHitUnder)), static_cast<unsigned long long>(HitCount(kHitMe)),
                static_cast<unsigned long long>(HitCount(kHitNoComp)), static_cast<unsigned long long>(HitCount(kHitForeign)), g_hitKeysInCave,
                g_hitTablesSet, g_thrOurs ? 1 : 0, ThresholdText(g_thrLast));
        if (g_hitOn)  // v0.18: own line again (length limit), same prefix so the log tool finds both
            Log("bilanz-treffer: staerke=%d%% staerke_tasten=%s staerke_wechsel=%d anzeige_gezeigt=%d", g_hitCfg.percent,
                g_strOn ? "an" : "aus", g_strChanges, g_strShown);
        if (g_pstartCave) PStartBalance();
        if (ImpactOn()) ImpactBalance();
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
        if (g_hitLab) HitHold(now);
        return;
    }
    g_lastShotMs = now;
    ++g_shots;
    if (g_hitLab) HitShot(me, now);  // v0.16.2: before the corpse loop below, which returns at the first corpse aimed at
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

// ---------------------------------------------------------------- carry a corpse with a missing limb (v0.21, ini leiche_tragen_trotz_glied)
// Kevin: a corpse without head / hand / foot can be picked up, one without forearm or calf cannot - no "hold Y" at all.
// recherche-hochheben.md "Lesung 15.12. (3)" (capstone on the exe): the offer is refused before the carry check, in
// 0x140D0D810 (7 callers), for definitions with flag bit 11:
//   140D0DA94  48 F7 40 28 B7 ED FF FF   test qword [entry+0x28], 0xFFFFFFFFFFFFEDB7   ; entry = the corpse in the gore keeper
//   140D0DA9C  BB 4C 00 00 00            mov  ebx,0x4C
//   140D0DAA1  0F 85 2B FE FF FF         jne  -> refusal 0x4C
// [entry+0x28] = mask of the missing pieces. The constant 0xFFFFEDB7 is ~0x1248 (NOT ~0x1249 as the Lesung says: capstone
// prints it as -0x1249, and -x = ~x + 1; the static_assert below holds the arithmetic): pieces 3, 6, 9, 12 = hands and
// feet may be missing, bit 0 refuses like every other bit. Why a headless corpse can still be carried is not read
// ([Vermutung] the head does not set bit 0 of this mask).
// The mod changes only the imm32 (sign-extended by the CPU, Intel SDM `TEST r/m64, imm32`), the instruction keeps
// its length:
//   mode 1  0x00000000  no missing piece refuses
//   mode 2  0xFFFFC927  = the game's value without bits 4, 7, 10, 13: forearm / calf may be missing as well; the
//           pieces next to the body (5, 8, 11, 14) and every other bit refuse exactly as before
// [eigene Loesung] from proven parts: one-value patch of the same length = corpse window (v0.1) / explosion_ansatz
// (v0.14, both in game); signature once + live bytes + WriteCodeStopped + restore = the caves since v0.14.
// Price: counts for every interaction that uses this check, not only carrying; the carry animation without those
// bones is not read; the neighbour branches (0x4B, 0x4D) and the carry check itself can still refuse.
constexpr const char* kSigCarryFix = "48 F7 40 28 B7 ED FF FF BB 4C 00 00 00 0F 85";
constexpr int kCarryFixOffset = 4;  // the imm32 (0x140D0DA98)
constexpr std::uint64_t kCarryFreeOld = 0x1248;                // pieces the game lets be missing: 3, 6, 9, 12
constexpr std::uint64_t kCarryFreeLimbs = 0x1248 | 0x2490;     // + 4, 7, 10, 13
constexpr std::uint8_t kCarryFixOld[4] = {0xB7, 0xED, 0xFF, 0xFF};
constexpr std::uint8_t kCarryFixNew[2][4] = {{0x00, 0x00, 0x00, 0x00}, {0x27, 0xC9, 0xFF, 0xFF}};
static_assert(static_cast<std::uint32_t>(~kCarryFreeOld) == 0xFFFFEDB7u, "the game's mask");
static_assert(static_cast<std::uint32_t>(~kCarryFreeLimbs) == 0xFFFFC927u, "mode 2 mask");
std::uint8_t* g_carryFix = nullptr;
int g_carryFixMode = 0;

void ApplyCarryFix() {
    const int mode = g_set.carryFix;
    if (mode != 1 && mode != 2) return Log("leiche-tragen: aus (ini leiche_tragen_trotz_glied=0) - keine stelle geaendert, sperre wie im original");
    std::uint8_t* hit = nullptr;
    const int hits = FindSig(kSigCarryFix, &hit);
    if (hits != 1) return Log("leiche-tragen: FEHLER signatur %d mal gefunden (erwartet 1) - nichts geaendert", hits);
    std::uint8_t* imm = hit + kCarryFixOffset;
    std::uint8_t live[4];
    std::memcpy(live, imm, 4);
    if (std::memcmp(live, kCarryFixOld, 4) != 0)
        return Log("leiche-tragen: FEHLER die bytes an %ls+0x%llX sind nicht das original (gelesen %02X %02X %02X %02X, erwartet B7 ED FF FF) "
                   "- nichts geaendert",
                   g_mod.name, static_cast<unsigned long long>(imm - g_mod.base), live[0], live[1], live[2], live[3]);
    const std::uint8_t* now = kCarryFixNew[mode - 1];
    DWORD error = 0;
    if (!WriteCodeStopped(imm, now, 4, hit + 1, hit + 8, &error))
        return Log("leiche-tragen: FEHLER schreiben nicht moeglich (fehler %lu) - nichts geaendert", error);
    g_carryFix = imm, g_carryFixMode = mode;
    Log("leiche-tragen: an (modus %d), stelle %ls+0x%llX, vorher B7 ED FF FF, jetzt %02X %02X %02X %02X (%s); gilt fuer jede "
        "interaktion mit dieser pruefung",
        mode, g_mod.name, static_cast<unsigned long long>(imm - g_mod.base), imm[0], imm[1], imm[2], imm[3],
        mode == 1 ? "kein fehlendes stueck sperrt" : "unterarm / unterschenkel erlaubt, rumpfnahe stuecke 5/8/11/14 sperren weiter");
}

void RestoreCarryFix() {
    if (!g_carryFix) return;
    DWORD error = 0;
    if (std::memcmp(g_carryFix, kCarryFixNew[g_carryFixMode - 1], 4) == 0)  // only if still ours
        WriteCodeStopped(g_carryFix, kCarryFixOld, 4, g_carryFix - kCarryFixOffset + 1, g_carryFix + 4, &error);
    g_carryFix = nullptr;
}

// ---------------------------------------------------------------- every hit shows its effect (v0.23, ini einschuss_jeder_treffer)
// Kevin 15.12.2026: with automatic fire the impact effect shows only at every 3rd-4th shot; he decided for proposal F2
// of recherche-einschuss.md. The start check of a weapon impact effect 0x141324F70 (only caller 0x140B6F6D5) asks the
// effect history and leaves when the same effect has a fresh entry nearby - read again 15.12.2026 with capstone:
//   14132511C  vmovss xmm0,[rbx+0x38]            radius from the particle info
//   141325131  C4 C1 78 29 31     vmovaps [r9],xmm6      position        <- the signature starts here
//   141325136  C5 FA 11 44 24 20  vmovss [rsp+0x20],xmm0
//   14132513C  E8 3F 08 00 00     call 0x141325980       history check: al = 1 -> an active entry is near
//   141325141  84 C0              test al,al
//   141325143  0F 85 4D 01 00 00  jne 0x141325296        <- these 6 bytes become 6 x nop
//   141325149  4D 85 E4           test r12,r12           the way on (sight checks, then create and start)
// The jump target 0x141325296 is nothing but the function's epilogue (restore xmm6-14, add rsp, pops, ret) - the same
// exit the checks before it use (0x1413250EE no effect hash, 0x141325116 too far). So the jump only refuses; nothing a
// start needs hangs behind it. Falling through is exactly the way of "no entry near". After the six nops nothing
// reads the result of the check: `test r12,r12` writes the flags first, eax is written at 0x14132515C or by the call
// at 0x14132521E before any read. The history entry itself is still written by the start (0x141325D89) and still
// ages - only this one reader no longer refuses. No byte 0x65 (gs:) in the site or the signature, nothing
// RIP-relative in the 6 bytes, same length; the 22-byte signature has exactly 1 hit (checked offline).
// The other brakes stay: range, sight, the tag check at vehicles (0x1413255E3), the pools (512 effect instances).
// Technique: nop out a conditional cooldown jump = larp-gore-limit (github.com/Jose76Tron/larp-gore-limit,
// src/gore_limit.cpp); signature once + live bytes + WriteCodeStopped + restore = leiche_tragen_trotz_glied (v0.21)
// and the caves since v0.14 (in game). Choice of this site [eigene Loesung], source recherche-einschuss.md "F2".
// Price: every hit of every weapon (NPCs too) takes one of the 512 effect instances and particles from the 5952;
// with much automatic fire other effects can fail and the frame rate can drop. Way back: einschuss_jeder_treffer=0.
constexpr const char* kSigImpactAll = "C4 C1 78 29 31 C5 FA 11 44 24 20 E8 3F 08 00 00 84 C0 0F 85 4D 01";
constexpr int kImpactAllOffset = 18;  // the jne (0x141325143) inside the signature (which starts at 0x141325131)
constexpr std::uint8_t kImpactAllOld[6] = {0x0F, 0x85, 0x4D, 0x01, 0x00, 0x00};
constexpr std::uint8_t kImpactAllNew[6] = {0x90, 0x90, 0x90, 0x90, 0x90, 0x90};
std::uint8_t* g_impactAll = nullptr;
bool ImpactAllOn() { return g_impactAll != nullptr; }

void ApplyImpactAll() {
    if (!g_set.impactAll)
        return Log("einschuss-jeder-treffer: aus (ini einschuss_jeder_treffer=0) - keine stelle geaendert, sperre wie im original");
    std::uint8_t* hit = nullptr;
    const int hits = FindSig(kSigImpactAll, &hit);
    if (hits != 1) return Log("einschuss-jeder-treffer: FEHLER signatur %d mal gefunden (erwartet 1) - nichts geaendert", hits);
    std::uint8_t* site = hit + kImpactAllOffset;
    std::uint8_t live[6];
    std::memcpy(live, site, 6);  // the LIVE bytes of the loaded image
    if (std::memcmp(live, kImpactAllOld, 6) != 0)
        return Log("einschuss-jeder-treffer: FEHLER die bytes an %ls+0x%llX sind nicht das original (gelesen %02X %02X %02X %02X %02X "
                   "%02X, erwartet 0F 85 4D 01 00 00) - nichts geaendert",
                   g_mod.name, static_cast<unsigned long long>(site - g_mod.base), live[0], live[1], live[2], live[3], live[4], live[5]);
    DWORD error = 0;
    if (!WriteCodeStopped(site, kImpactAllNew, 6, site + 1, site + 6, &error))
        return Log("einschuss-jeder-treffer: FEHLER schreiben nicht moeglich (%s %lu) - nichts geaendert",
                   error ? "VirtualProtect" : "ein thread stand 20 mal in der stelle", error);
    g_impactAll = site;
    Log("einschuss-jeder-treffer: an, stelle %ls+0x%llX, vorher 0F 85 4D 01 00 00, jetzt %02X %02X %02X %02X %02X %02X (die "
        "historie-sperre lehnt keinen waffen-einschuss mehr ab; preis: jeder treffer belegt einen der 512 effekt-plaetze)",
        g_mod.name, static_cast<unsigned long long>(site - g_mod.base), site[0], site[1], site[2], site[3], site[4], site[5]);
}

void RestoreImpactAll() {
    if (!g_impactAll) return;
    DWORD error = 0;
    if (std::memcmp(g_impactAll, kImpactAllNew, 6) == 0)  // only if still ours
        WriteCodeStopped(g_impactAll, kImpactAllOld, 6, g_impactAll + 1, g_impactAll + 6, &error);
    g_impactAll = nullptr;
}

struct LimbState {
    Ref ped{};
    std::int32_t c[7] = {};
    std::int32_t before[7] = {};  // at the explosion
    int health = 0;
    bool dead = false, known = false;
    std::uint32_t seenMs = 0, blastMs = 0;
    float dist = 0;  // v0.16.2: distance to the player at the last scan (hit lab picks the nearest peds by it)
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
// v0.16.2: the 100-ms scan also runs for the hit lab (ini messung_treffer), which takes its "before" values from it. The
// explosion part and the "glieder" lines stay with ini messung_glieder (g_limbLab).
void LimbLab(const Ref& me, std::uint32_t now, bool scan) {
    // explosion within 25 m of the player: rising edge of IS_EXPLOSION_IN_SPHERE(-1 = any type), checked every frame
    const auto mp = N::GET_ENTITY_COORDS(me, false);
    const bool blast = g_limbLab && N::IS_EXPLOSION_IN_SPHERE(-1, mp, 25.0f);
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
        if (!Valid(p) || Same(p, me)) continue;
        const float d2 = Dist2(p, me);
        if (d2 > kLabRadius * kLabRadius) continue;
        std::uint32_t id = 0;
        const std::uintptr_t C = LimbBlock(p, &id);
        if (!C) {
            if (g_limbLab && g_noBlock++ < 5) Log("glieder: ped=%s ohne komponente (id=%08X)", Id(p), id);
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
        st->dist = std::sqrt(d2);
        std::int32_t c[7] = {};
        Counters(C, c);
        if (!st->known) {
            std::memcpy(st->c, c, sizeof(c));
            st->known = true;
            continue;
        }
        if (std::memcmp(c, st->c, sizeof(c)) == 0) continue;
        if (g_limbLab) {
            char reset[32] = {};
            int len = 0;
            for (int k = 0; k < 7; ++k)
                if (c[k] < st->c[k]) len += std::snprintf(reset + len, sizeof(reset) - len, "%d ", k);
            Log("glieder ped=%s %s -> %s tot=%d ragdoll=%d leben=%d dist=%.1f schuss_vor_ms=%u explosion_vor_ms=%u zurueckgesetzt(=abgetrennt?): %s",
                Id(p), Row(st->c), Row(c), N::IS_ENTITY_DEAD(p) ? 1 : 0, N::IS_PED_RAGDOLL(p) ? 1 : 0, N::GET_ENTITY_HEALTH(p), st->dist,
                g_lastShotMs ? now - g_lastShotMs : 0u, g_blastMs ? now - g_blastMs : 0u, len ? reset : "-");
        }
        std::memcpy(st->c, c, sizeof(c));
    }
    for (std::size_t i = 0; i < g_limbs.size();)
        if (now - g_limbs[i].seenMs > 5000 && !g_limbs[i].blastMs) g_limbs.erase(g_limbs.begin() + static_cast<std::ptrdiff_t>(i));
        else ++i;
}

// ---------------------------------------------------------------- hit lab, part 2 (v0.16.2, ini messung_treffer=1, needs log=1)
// Questions (recherche-treffer.md "Frage 6" and "Schritt 0"): do bullets move the limb counters at all, by how much per
// weapon, and how many events does one shotgun shot make? [eigene Loesung] from the limb lab (counters, 100-ms scan),
// OnShot (edge of IS_PED_SHOOTING) and the window of the blast tracker. Read only.
//   shot          OnShot: a new shot of the player. No window open -> one opens: the up to 24 nearest peds / corpses within
//                 30 m that the scan knows, each with the counters of its last scan (<= 100 ms old, read in an EARLIER
//                 frame - so a hit the game worked off before our script ran in the shot's frame still counts as a rise).
//                 Window open -> the shot is counted into it (automatic fire: "schuesse" > 1).
//   every frame   while the window is open: the 7 counters of each noted ped (one read of 28 bytes). A counter higher
//                 than at the frame before = one "erhoehung" (several pellets worked off in the same frame are ONE rise
//                 with their sum - the sum divided by the table's gain gives the number of events), lower = reset
//                 (the game resets index 0-3 when a piece of that limb was taken off).
//   close         300 ms after the last shot (or after 3 s): one line "treffer" per ped whose counters moved or that
//                 the player aimed at when the window opened (ziel=1); no such ped -> one line with ped=keiner.
// Index: 0 left arm, 1 right arm, 2 left leg, 3 right leg, 4 torso / rest, 5 tag 0x53B8144E, 6 head.
// Limit: a hit that lands later than 300 ms after the last shot is not in the line (it shows up as a "glieder" line
// when messung_glieder=1). What moved a counter is not known - only that it moved in the window of that shot.
constexpr float kHitRadius = 30.0f;
constexpr std::uint32_t kHitWaitMs = 300, kHitMaxMs = 3000;
constexpr std::size_t kHitMaxPeds = 24;
struct HitPed {
    Ref ped{};
    std::int32_t before[7] = {}, last[7] = {}, up[7] = {}, steps[7] = {};
    std::uint32_t resets = 0;  // bit i = counter i fell
    float dist = 0;
    bool dead = false, aimed = false, lost = false, partsKnown = false;
    std::uint64_t parts = 0;  // missing-parts mask when the window opened
};
struct HitWindow {
    bool open = false;
    std::uint32_t startMs = 0, shotMs = 0, weapon = 0, group = 0;
    int nr = 0, shots = 0, frames = 0;
    std::vector<HitPed> peds;
};
HitWindow g_hw;

bool CountersOk(std::uintptr_t C, std::int32_t* out) {  // all 7 with one read; false = unreadable
    SIZE_T got = 0;
    return C && ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<LPCVOID>(C + 0x118), out, 28, &got) && got == 28;
}
const char* List7(const std::int32_t* c) {  // "a,b,c,d,e,f,g" by index
    static char buf[8][88];
    static int n = 0;
    char* b = buf[n++ % 8];
    std::snprintf(b, 88, "%d,%d,%d,%d,%d,%d,%d", c[0], c[1], c[2], c[3], c[4], c[5], c[6]);
    return b;
}

void HitHold(std::uint32_t now) {
    if (g_hw.open) g_hw.shotMs = now;
}
void HitShot(const Ref& me, std::uint32_t now) {
    ++g_hitShots;
    if (g_hw.open) {
        ++g_hw.shots;
        g_hw.shotMs = now;
        return;
    }
    g_hw.open = true;
    g_hw.startMs = g_hw.shotMs = now;
    g_hw.nr = ++g_hitWindows;
    g_hw.shots = 1;
    g_hw.frames = 0;
    g_hw.weapon = CurrentWeapon(me);
    g_hw.group = g_hw.weapon ? N::GET_WEAPONTYPE_GROUP(g_hw.weapon) : 0u;
    g_hw.peds.clear();
    std::vector<const LimbState*> pick;
    for (const LimbState& s : g_limbs)
        if (s.known && now - s.seenMs <= 500 && s.dist <= kHitRadius) pick.push_back(&s);
    std::sort(pick.begin(), pick.end(), [](const LimbState* a, const LimbState* b) { return a->dist < b->dist; });
    if (pick.size() > kHitMaxPeds) pick.resize(kHitMaxPeds);
    const std::int32_t player = N::GET_PLAYER_INDEX();
    for (const LimbState* s : pick) {
        HitPed h;
        h.ped = s->ped;
        std::memcpy(h.before, s->c, sizeof(h.before));
        std::memcpy(h.last, s->c, sizeof(h.last));
        h.dist = s->dist;
        h.dead = N::IS_ENTITY_DEAD(s->ped);
        h.aimed = N::IS_PLAYER_FREE_AIMING_AT_ENTITY(player, s->ped);
        h.partsKnown = PartsMask(PedId(s->ped), &h.parts);
        g_hw.peds.push_back(h);
    }
}
void HitClose(std::uint32_t now) {
    g_hw.open = false;
    int lines = 0;
    bool movedAny = false;
    for (const HitPed& h : g_hw.peds) {
        std::int32_t diff[7] = {};
        bool moved = false, any = h.resets != 0;
        for (int i = 0; i < 7; ++i) {
            diff[i] = h.last[i] - h.before[i];
            if (h.steps[i]) moved = true;
            if (diff[i]) any = true;
        }
        if (!any && !moved && !h.aimed) continue;
        char fresh[24], resets[24] = "-";
        std::uint64_t m = 0;
        if (PartsMask(PedId(h.ped), &m))
            std::snprintf(fresh, sizeof(fresh), "0x%llX", static_cast<unsigned long long>(m & ~(h.partsKnown ? h.parts : 0ull)));
        else std::snprintf(fresh, sizeof(fresh), "unbekannt");
        int len = 0;
        for (int i = 0; i < 7; ++i)
            if ((h.resets >> i) & 1u)
                len += std::snprintf(resets + len, sizeof(resets) - static_cast<std::size_t>(len), "%s%d", len ? "," : "", i);
        ++lines;
        ++g_hitLines;
        if (moved) ++g_hitMoved, movedAny = true;
        if (h.resets) ++g_hitResets;
        Log("treffer nr=%d waffe=%08X gruppe=%08X schuesse=%d fenster_ms=%u bilder=%d ped=%s tot=%d ziel=%d dist=%.1f diff=%s "
            "erhoehungen=%s plus=%s ruecksetzer=%s vorher=%s nachher=%s teile_neu=%s%s",
            g_hw.nr, g_hw.weapon, g_hw.group, g_hw.shots, now - g_hw.startMs, g_hw.frames, Id(h.ped), h.dead ? 1 : 0, h.aimed ? 1 : 0,
            h.dist, List7(diff), List7(h.steps), List7(h.up), resets, List7(h.before), List7(h.last), fresh,
            h.lost ? " komponente_weg=1" : "");
    }
    if (!movedAny) ++g_hitNone;
    if (!lines)
        Log("treffer nr=%d waffe=%08X gruppe=%08X schuesse=%d fenster_ms=%u bilder=%d ped=keiner peds_beobachtet=%u", g_hw.nr, g_hw.weapon,
            g_hw.group, g_hw.shots, now - g_hw.startMs, g_hw.frames, static_cast<unsigned>(g_hw.peds.size()));
}
void HitTick(std::uint32_t now) {  // every frame
    if (!g_hw.open) return;
    ++g_hw.frames;
    for (HitPed& h : g_hw.peds) {
        std::uint32_t id = 0;
        std::int32_t c[7] = {};
        if (!CountersOk(LimbBlock(h.ped, &id), c)) {
            h.lost = true;
            continue;
        }
        for (int i = 0; i < 7; ++i) {
            if (c[i] > h.last[i]) ++h.steps[i], h.up[i] += c[i] - h.last[i];
            else if (c[i] < h.last[i]) h.resets |= 1u << i;
            h.last[i] = c[i];
        }
    }
    if (now - g_hw.shotMs >= kHitWaitMs || now - g_hw.startMs >= kHitMaxMs) HitClose(now);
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

// ---------------------------------------------------------------- impact lab (v0.23, ini messung_einschuss=1, needs log=1)
// Kevin 15.12.2026: with automatic fire the impact effect (blood, dust) shows only at about every 3rd-4th shot.
// recherche-einschuss.md names two explanations: (H) the game's effect history refuses the same effect near a fresh
// entry, (P) the effect pools are full (our 60-s model particles). This lab tells them apart in one run and shows the
// price of einschuss_jeder_treffer. READ ONLY: no patch, no cave, no write into the game, nothing per frame - one pass
// a second (a handful of ReadProcessMemory calls, the largest 12 KiB). Everything below was read again on 15.12.2026
// with capstone on the exe; every global is resolved by a signature with exactly 1 hit (checked offline), never by a
// fixed number.
//  pools - a set bit = slot taken (the allocators take the first 0 bit: not + tzcnt + bts + lock cmpxchg):
//      effect instances  512: qwords [[0x14A92EA20]+0x400..0x438]   allocator 0x1407B8090 (0x1407B8097-D4), full -> 0
//      emitter kind 0   1024: qwords [[0x14A92EA28]+0x800..0x878]   allocator 0x14017F570 (0x14017F595-637)
//      emitter kind 1    512: qwords [[0x14A92EA30]+0x400..0x438]   same function (0x14017F6AD-729)
//  particles (two buffers, swapped every frame at 0x1403A9250; all at 0x146DCC388): capacity dword [+0] (0x1740 =
//      5952, 0x14577D173), finished buffer index dword [+0x18], buffer being filled [+0x1C]; per buffer index i:
//      [+0x20+4i] carried over from the frame before (0x144EBD54A), [+0x28+4i] wishes for new particles and
//      [+0x30+4i] slots handed out (0x144EAD29C-D6: rest = capacity - (wishes + carried), given = min(wish, rest)).
//      The lab reads the finished buffer, as the game's own getter 0x1403A90E0 does: "partikel" = slots handed out,
//      "wunsch" = carried + wishes (above the capacity = emitters got fewer particles than they asked for).
//  history: switch byte [0x147BBA970] == 1, table pointer [0x147BBA960], 256 entries of 0x30 bytes (aging 0x14556AB20,
//      insert 0x14108D630, check 0x141325980): +0x00 position (4 floats; world position when the entry has no entity -
//      the impact way always passes none, 0x14132512E / 0x141325D79), +0x10 entity handle (0x1FFFF = none), +0x14
//      byte active, +0x15 byte "has entity", +0x18 effect hash, +0x1C sub kind, +0x20 float life of the entry,
//      +0x24 float age; every frame age += [0x149DD804C], age > life -> active = 0 (0x14556AB7C-8B, 0x14556AC05).
//  infos: the particle info of an impact comes from 0x1420ABFE0 = binary search (0x140A9EF10) in a sorted list:
//      pointer [0x149E49600], count u16 [0x149E49608], 16 bytes each {u32 key, u64 info} (built at 0x141E14145-89).
//      Info: +0x00..+0x14 six effect hashes, +0x18 range, +0x34 history time, +0x38 history radius, +0x3C radius for
//      the tag at the entity (0x1413250FC, 0x141325539, 0x14132511C; recherche-einschuss.md "Partikel-Info").
//  shots: the edge counter g_shots of OnShot (IS_PED_SHOOTING every frame, in the mod since v0.2) - no new native.
// What one pass sees: the pools and the particles exactly; the history only as a snapshot - an entry that came and
// went between two passes is not counted. "neu" is therefore a lower bound; the life of the entries ("zeit") and
// how many stand at the same time are exact. "doppelt_im_umkreis" counts entries that have an OLDER active entry of
// the same effect within the info's radius: the game's check would have refused them, so they can only exist with
// einschuss_jeder_treffer=1. "geschaetzt" = sum of 1 / zeit over the active impact entries (steady state).
// Layout of the lines, the "uhr" factor (age gained per real second), the estimate [eigene Loesung].
constexpr const char* kSigImpFxPool = "4C 8B 0D ?? ?? ?? ?? 41 89 D0 48 89 CA B9 00 08 00 00 41 BA 01 00 00 00 49 8B 81 00 04 00 00 45 31 DB";
constexpr const char* kSigImpEmPool0 = "4C 8B 0D ?? ?? ?? ?? B9 00 08 00 00 41 BA 01 00 00 00 49 8B 81 00 08 00 00 48 83 F8 FF";
constexpr const char* kSigImpEmPool1 = "4C 8B 0D ?? ?? ?? ?? B9 00 08 00 00 41 BA 01 00 00 00 49 8B 81 00 04 00 00 48 83 F8 FF";
constexpr const char* kSigImpHistory =
    "80 3D ?? ?? ?? ?? 01 0F 85 ?? ?? ?? ?? 48 8B 05 ?? ?? ?? ?? BA 00 01 00 00 45 31 C0 41 B9 FF FF 01 00";
constexpr const char* kSigImpInfos = "44 0F B7 05 ?? ?? ?? ?? 48 8B 15 ?? ?? ?? ?? 89 C1 48 C1 E8 20 48 69 C9 A7 FA DC 5C";
constexpr const char* kSigImpParticles = "48 63 05 ?? ?? ?? ?? 48 8D 0D ?? ?? ?? ?? 8B 44 81 30 C3";
constexpr int kImpFxSlots = 512, kImpEm0Slots = 1024, kImpEm1Slots = 512, kImpHistory = 256;
constexpr std::uint32_t kImpInfoMax = 1024, kImpInfoSlice = 16;

struct ImpEntry {  // one history entry as the game holds it
    float pos[4];
    std::uint32_t handle;
    std::uint8_t active, onThing, pad[2];
    std::uint32_t hash, sub;
    float time, age;
    std::uint8_t rest[8];
};
static_assert(sizeof(ImpEntry) == 0x30, "history entry");
struct ImpKey {
    std::uint32_t key, pad;
    std::uint64_t info;
};
static_assert(sizeof(ImpKey) == 0x10, "info list entry");
struct ImpInfoRaw {  // the first 0x40 bytes of a particle info
    std::uint32_t fx[6];
    float range;
    std::uint32_t skip[6];
    float time, radius, radiusThing;
};
static_assert(sizeof(ImpInfoRaw) == 0x40, "particle info");
struct ImpInfo {
    std::uint32_t key = 0;
    float range = 0, time = 0, radius = 0, radiusThing = 0;
};
struct ImpSeen {
    bool active = false;
    std::uint32_t hash = 0, sub = 0, handle = 0;
    float age = 0;
};
struct ImpactLab {
    bool on = false, pools = false, particles = false, history = false, infoList = false;
    std::uintptr_t fxPool = 0, emPool0 = 0, emPool1 = 0, histSwitch = 0, histTable = 0, infoCount = 0, infoPtr = 0, partIndex = 0,
                   partBase = 0;
    std::uint32_t passMs = 0, poolLineMs = 0, histLineMs = 0, passes = 0;
    int fx = -1, em0 = -1, em1 = -1, part = -1;  // as in the last line "einschuss-speicher"
    int fxBefore = -1;                           // of the pass before (for the line "einschuss-schuesse")
    int fxPeak = 0, em0Peak = 0, em1Peak = 0, partPeak = 0, wishPeak = 0, partCap = 0, histPeak = 0, twinPeak = 0;
    int fxFullS = 0, em0FullS = 0, partShortS = 0, shotsSeen = 0, shotsAll = 0;
    std::uint32_t histNew = 0, histNewGun = 0;
    bool histBase = false;  // seen[] holds the pass before
    ImpSeen seen[kImpHistory];
    // infos
    std::uintptr_t infoAt = 0;
    std::uint32_t infoN = 0, infoStable = 0, infoNext = 0, infoBad = 0;
    int infoDumps = 0;
    bool infoReading = false, infoDone = false, infoQuiet = false;
    std::vector<ImpKey> keys;
    std::vector<ImpInfo> infos;
    std::unordered_map<std::uint32_t, std::uint32_t> byEffect;  // effect hash -> index in infos (the first info that names it)
};
ImpactLab g_imp;
ImpEntry g_impNow[kImpHistory];

bool ImpactOn() { return g_imp.on; }
bool RdBlock(std::uintptr_t a, void* out, std::size_t size) {
    SIZE_T got = 0;
    return a >= 0x10000 && ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<LPCVOID>(a), out, size, &got) && got == size;
}
// set bits in `words` qwords at [[global] + off]; -1 = not readable
int ImpBits(std::uintptr_t global, std::uintptr_t off, std::size_t words) {
    std::uintptr_t P = 0;
    std::uint64_t w[16] = {};
    if (!global || words > 16 || !RdOk(global, &P) || !P || !RdBlock(P + off, w, words * 8)) return -1;
    int n = 0;
    for (std::size_t i = 0; i < words; ++i) n += static_cast<int>(__popcnt64(w[i]));
    return n;
}
bool ImpParticles(const ImpactLab& s, int* used, int* wish, int* cap) {
    std::int32_t a = 0, b = 0, c = 0, carried = 0, fresh = 0, u = 0;
    if (!s.particles || !RdOk(s.partIndex, &a) || (a != 0 && a != 1) || !RdOk(s.partBase, &c) || c <= 0 || c > 1000000) return false;
    const std::uintptr_t at = s.partBase + 4ull * static_cast<std::uintptr_t>(a);
    if (!RdOk(at + 0x20, &carried) || !RdOk(at + 0x28, &fresh) || !RdOk(at + 0x30, &u) || !RdOk(s.partIndex, &b) || a != b) return false;
    if (u < 0 || carried < 0 || fresh < 0 || u > 4 * c) return false;  // a swap between the reads
    *used = u, *wish = carried + fresh, *cap = c;
    return true;
}
const ImpInfo* ImpInfoOf(std::uint32_t effect) {
    const auto it = g_imp.byEffect.find(effect);
    return it == g_imp.byEffect.end() ? nullptr : &g_imp.infos[it->second];
}

void ResolveImpactLab() {
    ImpactLab& s = g_imp;
    if (!g_set.impactLab) return Log("einschuss-messung: aus (ini messung_einschuss=0)");
    std::uint8_t* hit = nullptr;
    const int nFx = FindSig(kSigImpFxPool, &hit);
    if (nFx == 1) s.fxPool = reinterpret_cast<std::uintptr_t>(RipTarget(hit + 3, 4));  // mov r9,[rip+x]
    const int nEm0 = FindSig(kSigImpEmPool0, &hit);
    if (nEm0 == 1) s.emPool0 = reinterpret_cast<std::uintptr_t>(RipTarget(hit + 3, 4));
    const int nEm1 = FindSig(kSigImpEmPool1, &hit);
    if (nEm1 == 1) s.emPool1 = reinterpret_cast<std::uintptr_t>(RipTarget(hit + 3, 4));
    const int nHist = FindSig(kSigImpHistory, &hit);
    if (nHist == 1) {
        s.histSwitch = reinterpret_cast<std::uintptr_t>(RipTarget(hit + 2, 5));   // cmp byte [rip+x],1
        s.histTable = reinterpret_cast<std::uintptr_t>(RipTarget(hit + 16, 4));   // mov rax,[rip+x]
    }
    const int nInfo = FindSig(kSigImpInfos, &hit);
    if (nInfo == 1) {
        s.infoCount = reinterpret_cast<std::uintptr_t>(RipTarget(hit + 4, 4));    // movzx r8d, word [rip+x]
        s.infoPtr = reinterpret_cast<std::uintptr_t>(RipTarget(hit + 11, 4));     // mov rdx,[rip+x]
    }
    const int nPart = FindSig(kSigImpParticles, &hit);
    if (nPart == 1) {
        s.partIndex = reinterpret_cast<std::uintptr_t>(RipTarget(hit + 3, 4));    // movsxd rax, dword [rip+x]
        s.partBase = reinterpret_cast<std::uintptr_t>(RipTarget(hit + 10, 4));    // lea rcx,[rip+x]
    }
    s.pools = s.fxPool != 0, s.particles = nPart == 1, s.history = nHist == 1, s.infoList = nInfo == 1;
    s.on = s.pools || s.emPool0 || s.emPool1 || s.particles || s.history;
    auto ok = [](int n) { return n == 1 ? "ok" : n == 0 ? "FEHLT (signatur 0 mal)" : "FEHLT (signatur mehrfach)"; };
    Log("einschuss-messung: %s, nur lesen, 1 lauf je sekunde, zeilen nur bei aenderung; effekt-speicher %s, emitter %s, emitter_art1 %s, "
        "partikel %s, historie %s, info-liste %s",
        s.on ? "an" : "aus", ok(nFx), ok(nEm0), ok(nEm1), ok(nPart), ok(nHist), ok(nInfo));
}

// The info list, once after loading (and again when the list moved, 3 times at most): 16 infos per pass.
void ImpInfoPass() {
    ImpactLab& s = g_imp;
    if (!s.infoList || s.infoQuiet) return;
    std::uint16_t n = 0;
    std::uintptr_t at = 0;
    if (!RdOk(s.infoCount, &n) || !RdOk(s.infoPtr, &at)) return;
    if (n != s.infoN || at != s.infoAt) {  // the game is (still or again) building the list: start over
        s.infoN = n, s.infoAt = at, s.infoStable = 0, s.infoReading = false, s.infoDone = false;
        return;
    }
    if (s.infoDone || !n || !at) return;
    if (!s.infoReading) {
        if (++s.infoStable < 3) return;  // the same pointer and count in 3 passes
        if (s.infoDumps >= 3) {
            s.infoQuiet = true;
            return Log("einschuss-infos: liste hat sich wieder geaendert - nicht noch einmal gelesen (3 mal ist die grenze)");
        }
        const std::uint32_t take = n > kImpInfoMax ? kImpInfoMax : n;
        s.keys.assign(take, ImpKey{});
        if (!RdBlock(at, s.keys.data(), take * sizeof(ImpKey))) {
            s.keys.clear(), s.infoStable = 0;
            return;
        }
        s.infos.clear(), s.byEffect.clear();
        s.infoNext = 0, s.infoBad = 0, s.infoReading = true;
        Log("einschuss-infos: liste mit %u eintraegen (gelesen werden %u, je sekunde %u zeilen)", static_cast<unsigned>(n), take,
            kImpInfoSlice);
    }
    for (std::uint32_t k = 0; k < kImpInfoSlice && s.infoNext < s.keys.size(); ++k, ++s.infoNext) {
        const ImpKey& key = s.keys[s.infoNext];
        ImpInfoRaw raw{};
        if (!key.info || !RdBlock(static_cast<std::uintptr_t>(key.info), &raw, sizeof(raw))) {
            ++s.infoBad;
            Log("einschuss-info hash=0x%08X unlesbar", key.key);
            continue;
        }
        ImpInfo info;
        info.key = key.key, info.range = raw.range, info.time = raw.time, info.radius = raw.radius, info.radiusThing = raw.radiusThing;
        const auto index = static_cast<std::uint32_t>(s.infos.size());
        s.infos.push_back(info);
        int effects = 0;
        for (std::uint32_t fx : raw.fx)
            if (fx) ++effects, s.byEffect.emplace(fx, index);
        Log("einschuss-info hash=0x%08X zeit=%.3f s umkreis=%.3f m entfernung=%.1f umkreis_ding=%.3f m effekte=%d (0x%08X 0x%08X 0x%08X "
            "0x%08X 0x%08X 0x%08X)",
            key.key, static_cast<double>(raw.time), static_cast<double>(raw.radius), static_cast<double>(raw.range),
            static_cast<double>(raw.radiusThing), effects, raw.fx[0], raw.fx[1], raw.fx[2], raw.fx[3], raw.fx[4], raw.fx[5]);
    }
    if (s.infoNext < s.keys.size()) return;
    float tLo = 0, tHi = 0, rLo = 0, rHi = 0;
    for (std::size_t i = 0; i < s.infos.size(); ++i) {
        const ImpInfo& f = s.infos[i];
        if (!i || f.time < tLo) tLo = f.time;
        if (!i || f.time > tHi) tHi = f.time;
        if (!i || f.radius < rLo) rLo = f.radius;
        if (!i || f.radius > rHi) rHi = f.radius;
    }
    Log("einschuss-infos: fertig, %u gelesen, %u unlesbar, zeit %.3f bis %.3f s, umkreis %.3f bis %.3f m, %u verschiedene effekte",
        static_cast<unsigned>(s.infos.size()), s.infoBad, static_cast<double>(tLo), static_cast<double>(tHi), static_cast<double>(rLo),
        static_cast<double>(rHi), static_cast<unsigned>(s.byEffect.size()));
    s.keys.clear();
    s.infoReading = false, s.infoDone = true, ++s.infoDumps;
}

void ImpactTick(const Ref& me, std::uint32_t now) {
    ImpactLab& s = g_imp;
    if (!s.on || (s.passMs && now - s.passMs < 1000)) return;
    const std::uint32_t span = s.passMs ? now - s.passMs : 0;
    s.passMs = now ? now : 1;
    ++s.passes;
    const int shots = g_shots - s.shotsSeen;
    s.shotsSeen = g_shots, s.shotsAll += shots;
    ImpInfoPass();

    // pools
    const int fx = ImpBits(s.fxPool, 0x400, 8), em0 = ImpBits(s.emPool0, 0x800, 16), em1 = ImpBits(s.emPool1, 0x400, 8);
    int part = -1, wish = -1, cap = 0;
    if (!ImpParticles(s, &part, &wish, &cap)) part = wish = -1;
    if (fx > s.fxPeak) s.fxPeak = fx;
    if (em0 > s.em0Peak) s.em0Peak = em0;
    if (em1 > s.em1Peak) s.em1Peak = em1;
    if (part > s.partPeak) s.partPeak = part;
    if (wish > s.wishPeak) s.wishPeak = wish;
    if (cap) s.partCap = cap;
    const bool fxFull = fx >= kImpFxSlots, emFull = em0 >= kImpEm0Slots || em1 >= kImpEm1Slots, partShort = cap && wish > cap;
    s.fxFullS += fxFull ? 1 : 0, s.em0FullS += emFull ? 1 : 0, s.partShortS += partShort ? 1 : 0;
    const bool moved = fx != s.fx || em0 != s.em0 || em1 != s.em1 || part - s.part >= 100 || s.part - part >= 100;
    if (moved && (s.passes == 1 || shots > 0 || fxFull || emFull || partShort || now - s.poolLineMs >= 5000)) {
        s.poolLineMs = now, s.fx = fx, s.em0 = em0, s.em1 = em1, s.part = part;
        char p[96] = "";
        if (part >= 0) std::snprintf(p, sizeof(p), " partikel=%d/%d (hoechst %d, wunsch %d)", part, cap, s.partPeak, wish);
        Log("einschuss-speicher: effekte=%d/%d (hoechst %d) emitter=%d/%d (hoechst %d) emitter_art1=%d/%d (hoechst %d)%s%s%s%s", fx,
            kImpFxSlots, s.fxPeak, em0, kImpEm0Slots, s.em0Peak, em1, kImpEm1Slots, s.em1Peak, p, fxFull ? " EFFEKTE_VOLL" : "",
            emFull ? " EMITTER_VOLL" : "", partShort ? " PARTIKEL_GEKUERZT" : "");
    }

    // history
    int active = 0, activeGun = 0, fresh = 0, freshGun = 0, twins = 0, clockN = 0;
    double clockSum = 0, rate = 0;
    bool read = false;
    if (s.history) {
        std::uint8_t sw = 0;
        std::uintptr_t T = 0;
        read = RdOk(s.histSwitch, &sw) && sw == 1 && RdOk(s.histTable, &T) && T && RdBlock(T, g_impNow, sizeof(g_impNow));
    }
    if (!read) s.histBase = false;
    else {
        int order[kImpHistory], guns[64], gunN = 0;
        for (int i = 0; i < kImpHistory; ++i) {
            const ImpEntry& e = g_impNow[i];
            ImpSeen& o = s.seen[i];
            if (e.active) {
                const ImpInfo* info = ImpInfoOf(e.hash);
                order[active++] = i;
                if (info) {
                    ++activeGun;
                    if (e.time > 0.02f) rate += 1.0 / static_cast<double>(e.time);
                    if (!e.onThing && gunN < 64) guns[gunN++] = i;
                }
                const bool same = o.active && o.hash == e.hash && o.sub == e.sub && o.handle == e.handle && e.age >= o.age;
                if (same && e.age > o.age) clockSum += static_cast<double>(e.age - o.age), ++clockN;
                if (!same && s.histBase) ++fresh, freshGun += info ? 1 : 0;
            }
            o.active = e.active != 0, o.hash = e.hash, o.sub = e.sub, o.handle = e.handle, o.age = e.age;
        }
        // an entry with an older active entry of the same effect inside the info's radius: the game's check
        // (0x141325980: same hash, same sub kind, no entity, distance^2 < radius^2) would have refused it
        for (int a = 0; a < gunN; ++a) {
            const ImpEntry& e = g_impNow[guns[a]];
            const float r = ImpInfoOf(e.hash)->radius;
            bool twin = false;
            for (int b = 0; b < gunN && !twin; ++b) {
                const ImpEntry& f = g_impNow[guns[b]];
                if (a == b || f.hash != e.hash || f.sub != e.sub || f.age <= e.age) continue;
                const float dx = e.pos[0] - f.pos[0], dy = e.pos[1] - f.pos[1], dz = e.pos[2] - f.pos[2];
                twin = dx * dx + dy * dy + dz * dz < r * r;
            }
            twins += twin ? 1 : 0;
        }
        if (active > s.histPeak) s.histPeak = active;
        if (twins > s.twinPeak) s.twinPeak = twins;
        s.histNew += static_cast<std::uint32_t>(fresh), s.histNewGun += static_cast<std::uint32_t>(freshGun);
        if (!s.histBase) Log("einschuss-historie: erste lesung, aktiv=%d/%d (einschuss-effekte %d)", active, kImpHistory, activeGun);
        else if (shots > 0 || freshGun > 0 || (fresh > 0 && now - s.histLineMs >= 5000)) {
            s.histLineMs = now;
            // the youngest first, entries of impact effects before all others
            std::sort(order, order + active, [](int a, int b) {
                const bool ga = ImpInfoOf(g_impNow[a].hash) != nullptr, gb = ImpInfoOf(g_impNow[b].hash) != nullptr;
                return ga != gb ? ga : g_impNow[a].age != g_impNow[b].age ? g_impNow[a].age < g_impNow[b].age : a < b;
            });
            const auto mp = N::GET_ENTITY_COORDS(me, false);
            char list[640] = "";
            std::size_t at = 0;
            for (int k = 0; k < active && k < 4 && at + 150 < sizeof(list); ++k) {
                const ImpEntry& e = g_impNow[order[k]];
                const ImpInfo* info = ImpInfoOf(e.hash);
                char dist[24] = "am_ding", inf[64] = "info=-";
                if (!e.onThing) {
                    const float dx = e.pos[0] - mp.x, dy = e.pos[1] - mp.y, dz = e.pos[2] - mp.z;
                    std::snprintf(dist, sizeof(dist), "%.1f m", static_cast<double>(std::sqrt(dx * dx + dy * dy + dz * dz)));
                }
                if (info) std::snprintf(inf, sizeof(inf), "info=0x%08X umkreis=%.2f m", info->key, static_cast<double>(info->radius));
                at += static_cast<std::size_t>(std::snprintf(list + at, sizeof(list) - at,
                                                             "%shash=0x%08X alter=%.2f s zeit=%.2f s abstand_zum_spieler=%s %s", k ? " | " : "",
                                                             e.hash, static_cast<double>(e.age), static_cast<double>(e.time), dist, inf));
            }
            char clock[16] = "?";
            if (clockN && span) std::snprintf(clock, sizeof(clock), "%.2f", clockSum / clockN / (static_cast<double>(span) / 1000.0));
            Log("einschuss-historie: aktiv=%d/%d neu=+%d (einschuss-effekte: aktiv=%d neu=+%d doppelt_im_umkreis=%d) uhr=%s, juengste: %s",
                active, kImpHistory, fresh, activeGun, freshGun, twins, clock, active ? list : "-");
        }
        s.histBase = true;
    }

    // shots of the player against new effects
    if (shots > 0 && span) {
        char fxText[24] = "?", hist[96] = "historie unlesbar";
        if (fx >= 0 && s.fxBefore >= 0) std::snprintf(fxText, sizeof(fxText), "%+d", fx - s.fxBefore);
        if (read)
            std::snprintf(hist, sizeof(hist), "historie neu=+%d (einschuss-effekte +%d, aktiv %d, doppelt_im_umkreis %d)", fresh, freshGun,
                          activeGun, twins);
        Log("einschuss-schuesse: +%d in %.1f s, %s, effekte %s (jetzt %d/%d), geschaetzt %.1f einschuss-effekte je s, sperre=%s", shots,
            static_cast<double>(span) / 1000.0, hist, fxText, fx, kImpFxSlots, rate, ImpactAllOn() ? "aus (patch)" : "original");
    }
    s.fxBefore = fx;
}

void ImpactBalance() {
    const ImpactLab& s = g_imp;
    Log("bilanz-einschuss: laeufe=%u schuesse=%d historie_neu=%u einschuss_effekte_neu=%u historie_hoechst=%d/%d doppelt_hoechst=%d "
        "effekte_hoechst=%d/%d emitter_hoechst=%d/%d emitter_art1_hoechst=%d/%d partikel_hoechst=%d/%d wunsch_hoechst=%d "
        "sekunden_effekte_voll=%d sekunden_emitter_voll=%d sekunden_partikel_gekuerzt=%d infos=%u jeder_treffer=%d",
        s.passes, s.shotsAll, s.histNew, s.histNewGun, s.histPeak, kImpHistory, s.twinPeak, s.fxPeak, kImpFxSlots, s.em0Peak, kImpEm0Slots,
        s.em1Peak, kImpEm1Slots, s.partPeak, s.partCap, s.wishPeak, s.fxFullS, s.em0FullS, s.partShortS,
        static_cast<unsigned>(s.infos.size()), ImpactAllOn() ? 1 : 0);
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
            if (now - lastTick >= kTickMs) lastTick = now, SetCavePlayer(me), SetRollPlayer(me), SetHitPlayer(me), TrackDeaths(me, now);
            if (N::IS_PED_SHOOTING(me)) OnShot(me, now);  // only true in the frame of the shot
            if (g_hitLab) HitTick(now);  // v0.16.2: behind OnShot, before the scan below (the window keeps the older values)
            if (g_limbLab || g_hitLab) {
                const bool scan = now - lastLab >= 100;
                if (scan) lastLab = now;
                LimbLab(me, now, scan);
            }
            ImpactTick(me, now);  // v0.23: read only, one pass a second
        }
        KeepHeadThreshold(now);
        KeepLimbThreshold(now);  // v0.17, before the watch: its line "schwellen-wechsel" then shows our write
        WatchThresholds(now);
        KeepGoreFactors(now);
        RotateBlastLimb(now);
        StrengthTick(now);  // v0.18: keys + box, behind the table check
        PStartTick(now);    // v0.22: one read of the particle start counter, a line per second at most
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
        "explosion_glied_teile=%s, explosion_ansatz=%d, fahrzeug_wurf_glied=%s, fahrzeug_abriss_ab_kmh=%d, tabellen_log=%d, "
        "messung_glieder=%d, messung_treffer=%d, treffer_tabelle=%d, treffer_bruch_stufe=%d, treffer_schwelle=%s, staerke_tasten=%d, "
        "brocken_partikel_s=%d, leiche_tragen_trotz_glied=%d, brocken_partikel_code=%d, brocken_partikel_nur_gameobject=%d, "
        "messung_partikel_start=%d, messung_einschuss=%d, einschuss_jeder_treffer=%d)",
        g_set.windowS, g_set.log ? 1 : 0, g_set.boomFactor, g_set.bulletFactor, g_set.boomRange, g_set.boomChance,
        g_set.carX3 ? 1 : 0, g_set.carFull ? "voll" : "3", g_set.carAlways ? 1 : 0, g_set.carImpact ? 1 : 0,
        g_set.carWhole == 2 ? "immer" : g_set.carWhole == 1 ? "halb" : "0", g_set.carLab ? 1 : 0, g_set.blastLimbs ? 1 : 0,
        g_set.blastAimed ? 1 : 0, g_set.blastLab ? 1 : 0, g_set.caveLimbs, g_set.caveAllPieces ? "alle" : "ansatz",
        g_set.blastAttach ? 1 : 0, g_set.rollLimb == 2 ? "halb" : g_set.rollLimb ? "1" : "0", g_set.rollKmh, g_set.dumpTables ? 1 : 0,
        g_set.limbLab ? 1 : 0, g_set.hitLab ? 1 : 0, g_set.hitTable ? 1 : 0, g_set.hitBreak ? 1 : 0, g_set.hitThreshold ? "auto" : "0",
        g_set.strKeys ? 1 : 0, g_set.lifeSec, g_set.carryFix, g_set.lifeCode ? 1 : 0, g_set.lifeOnlyObj ? 1 : 0, g_set.startLab ? 1 : 0,
        g_set.impactLab ? 1 : 0, g_set.impactAll ? 1 : 0);
    // v0.17: Kevin's numbers, read before anything of the game is touched (the simulator test checks this line)
    // v0.18: the shot count of the strength box, checked against numbers counted by hand (the simulator test expects "ok")
    Log(HitShotSelfTest() ? "staerke-selbsttest: ok (schuesse je koerperteil, 2 gruppen x 3 stufen)"
                          : "staerke: FEHLER selbsttest - die rechnung schuesse je koerperteil stimmt nicht mit den festen zahlen");
    if (g_set.hitTable) LoadHitTable(std::string(dir) + "treffer-tabelle.ini");
    else Log("treffer-tabelle: aus (ini treffer_tabelle=0) - tabellen, kuerzung und schwelle wie in v0.16.2");
    const std::uint32_t build = shvi::api()->game_build ? shvi::api()->game_build() : 0;
    if (!FindGameModule(build, &g_mod)) {
        Log("FEHLER spiel-modul mit build %u nicht gefunden - nichts geaendert", build);
        for (;;) shvi::wait(1000);
    }
    ApplyCorpseWindow();
    g_hitOn = g_set.hitTable;
    const bool tables = (g_set.boomFactor != 1.0f || g_set.bulletFactor != 1.0f || g_set.dumpTables || g_set.openTopBoom ||
                         g_set.openTopGun || g_set.boomRange != 1.0f || g_set.boomChance != 1.0f || g_hitOn) &&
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
    // v0.17: LAST of the three patches in this code area - the signatures of explosion_ansatz and fahrzeug_wurf_glied
    // contain the 8 bytes this cave replaces, so they had to be resolved (and written) first
    if (g_hitOn) ApplyHitCave();
    StrengthInit(dir);  // v0.18: the level is set before the first table pass
    bool thresholdsResolved = false;
    if (g_hitOn && g_set.hitThreshold && g_hit) {
        ResolveThresholds(), thresholdsResolved = true;
        if (g_thrLimb) g_thrWant = g_hitLim.threshold;
        else Log("treffer-schwelle: FEHLER adresse der spiel-schwelle nicht gefunden - nichts geaendert (stufen unter 100 punkten nur per zufall)");
        if (g_thrWant)
            Log("treffer-schwelle: auto, ziel %d (kleinste grenze); wird gesetzt, sobald das spiel seine schwelle angelegt hat (waechter gesetzt)",
                g_thrWant);
    } else if (g_hitOn)
        Log("treffer-schwelle: aus (%s) - glieder-schwelle des spiels bleibt (100), stufen darunter beginnen erst bei ihr oder per zufall",
            g_hit ? "ini treffer_schwelle=0" : "hoehle nicht drin");
    if (g_hitOn && g_set.headThreshold) {  // v0.17.1: independent of the cave - the head way has no cut
        if (!thresholdsResolved) ResolveThresholds(), thresholdsResolved = true;
        if (g_thrHead) g_headWant = g_hitCfg.head;
        else Log("kopf-schwelle: FEHLER adresse der kopf-schwelle nicht gefunden - nichts geaendert (kopf bleibt bei 100 punkten)");
        if (g_headWant)
            Log("kopf-schwelle: an, ziel %d; wird gesetzt, sobald das spiel seine schwelle angelegt hat (waechter gesetzt)", g_headWant);
    } else if (g_hitOn)
        Log("kopf-schwelle: aus (ini kopf_schwelle=0) - kopf-schwelle des spiels bleibt (100)");
    ApplyPStartCave();  // v0.22: the life span on its way into a new particle (8 bytes): counts, and limits with brocken_partikel_code=1
    ApplyCarryFix();  // v0.21: one compare value (4 bytes), works with and without the measurement
    ApplyImpactAll(); // v0.23: the history refusal of a weapon impact effect (6 bytes), works with and without the measurement
    const bool needBlasts = g_aimOn || (g_caveAlt && g_cave);  // both move on after a blast that was seen
    if (!g_set.log) {
        // v0.13: the aimed bone needs to see blasts, also without the measurement: then 3 natives per frame, no log lines
        if (needBlasts) ResolveBlastTracker();
        bool natives = false;
        const bool needSpeed = g_roll && g_set.rollKmh > 0;  // v0.16: the vehicle-roll cave is armed by the player's speed
        std::uint32_t lastSpeed = 0, slowMs = 0, every = 0;
        for (;;) {
            const std::uint32_t now = NowMs();
            // v0.18: with the strength keys the fiber wakes every frame (keys, box); everything else keeps its old pace
            if (!g_strOn || !slowMs || now - slowMs >= every) {
                slowMs = now ? now : 1;
                if (tables) KeepGoreFactors(now);
                KeepLimbThreshold(now);
                KeepHeadThreshold(now);
                RotateBlastLimb(now);
                if ((needBlasts || g_cave || g_roll || g_hit) && !natives)
                    natives = shvi::native_exists("PLAYER_PED_ID") && shvi::native_exists("GET_ENTITY_COORDS") &&
                              shvi::native_exists("IS_EXPLOSION_IN_SPHERE") && shvi::native_exists("IS_ENTITY_DEAD");
                if (natives) {
                    const Ref me = N::PLAYER_PED_ID();
                    if (Valid(me)) {
                        SetCavePlayer(me);  // v0.14: the cave never adds pieces to the player
                        SetRollPlayer(me);
                        SetHitPlayer(me);
                        if (needBlasts) BlastTick(me, now);
                        if (needSpeed && !g_hasSpeed)
                            g_hasSpeed = shvi::native_exists("GET_ENTITY_SPEED") && shvi::native_exists("GET_VEHICLE_PED_IS_USING");
                        if (needSpeed && g_hasSpeed && now - lastSpeed >= 100) lastSpeed = now, SampleSpeed(me, now), ArmRoll(now);
                    }
                }
                every = natives && needBlasts ? 0 : (g_blastBone || needSpeed || (g_thrWant && !g_thrOurs) || (g_headWant && !g_headOurs)) ? 100 : 1000;
            }
            StrengthTick(now);
            shvi::wait(g_strOn ? 0 : every);
        }
    }
    g_limbLab = g_set.limbLab;
    g_hitLab = g_set.hitLab;
    if (g_limbLab || g_hitLab) ResolveComponent();  // on failure it switches the limb lab off; the hit lab follows below
    g_carLab = g_set.carLab;
    if (g_carLab) ResolveCarLab();
    g_blastLab = g_set.blastLab;
    if (g_blastLab || needBlasts) ResolveBlastTracker();
    // v0.16.2 measuring build: the limit watch and the hit lab
    if ((g_set.hitLab || g_set.dumpTables) && !thresholdsResolved) ResolveThresholds();
    if (g_hitLab && !g_cPool) g_hitLab = false, Log("treffer-messung: aus (zaehler-komponente nicht gefunden, siehe glieder-labor)");
    if (g_hitLab) {
        ResolveParts();
        Log("treffer-messung: an, umkreis %.0f m, hoechstens %u peds je schuss, fenster %u ms nach dem letzten schuss (laengstens %u ms), "
            "abtastung je bild, vorher-wert aus dem 100-ms-takt, teile-maske %s",
            kHitRadius, static_cast<unsigned>(kHitMaxPeds), kHitWaitMs, kHitMaxMs, g_partsTable ? "ok" : "unbekannt");
    }
    ResolveImpactLab();  // v0.23, read only
    MeasureLoop();
}

}  // namespace

extern "C" SHVI_PLUGIN_EXPORT int shvi_plugin_load(const shvi_api* a) {
    if (!a || a->abi_major != SHVI_ABI_MAJOR || !a->log || !a->script_register || !a->script_wait) return SHVI_E_ABI_MISMATCH;
    shvi::api() = a;
    Log("geladen v%s (ABI %u.%u)", MOD_VERSION, a->abi_major, a->abi_minor);  // REGELN 3.9: first line
    // v0.18: key callback for the strength keys, registered here like the trainer does (plugin_main.cpp:48). It does
    // nothing until ScriptMain has set the two keys. A host without it only loses the keys (line "staerke: FEHLER").
    g_strKeyboard = SHVI_API_HAS(a, keyboard_register) && a->keyboard_register && a->keyboard_register(&StrengthOnKey, nullptr) == SHVI_OK;
    return a->script_register(SHVI_THIS_MODULE, ScriptMain, nullptr);
}

extern "C" SHVI_PLUGIN_EXPORT void shvi_plugin_unload(void) {
    RestorePStartCave();    // v0.22: the 8 bytes at the life span of a new particle (own code area, order free)
    RestoreCarryFix();      // v0.21: the compare value of the carry offer (own code area, order free)
    RestoreImpactAll();     // v0.23: the 6 bytes of the history refusal (own code area, order free)
    RestoreHitCave();       // v0.17 first: the 8 bytes at the cut (the two patches next to it hold them in their signatures)
    RestoreLimbThreshold(); // and the game's limb limit
    RestoreHeadThreshold(); // and its head limit (v0.17.1)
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

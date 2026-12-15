<p align="center">
  <img width="931" height="706" alt="Better Gore in GTA VI" src="https://github.com/user-attachments/assets/e70ded98-86a0-447f-843d-5623dccb8654" />
</p>

<h1 align="center">Better Gore</h1>

<p align="center">
  <b>Dismemberment in GTA VI the way it should feel:</b> grenades tear limbs off, high-speed hits rip arms and legs away,<br>
  and bodies keep reacting to gunfire and blasts long after they hit the ground.
</p>

<p align="center">
  ScriptHook VI plugin · one <code>.asi</code> file · every effect switchable in an <code>.ini</code> · GPL-3.0
</p>

---

## Why you want it

The game already has a detailed limb system: every arm and leg is made of three pieces that can come off. It just rarely lets you see it. Better Gore removes the limits that hold it back. It uses the game's own gore code, so there are no new models and no fake effects.

| You do this | Vanilla GTA VI | With Better Gore |
|---|---|---|
| Shoot someone with a gun | Only a hand or a foot comes off, by chance. A leg can take any number of bullets and stays on. | Every gun takes limbs off after a set number of hits per body part. At half that number the limb gets an open fracture. A hit on the thigh takes the whole leg, a hit on the calf takes calf and foot. |
| Shoot at the head | The head needs 100 points, whatever the gun. | The head goes after the number of hits in your table: one rifle round, two 9 mm rounds. |
| Want it bloodier, or calmer | No setting. | **F3** = stronger, **F2** = weaker, in eight steps from 25 % to 400 %. A box on screen shows the hits each weapon group needs per body part. |
| Shoot or blow up a body that has been lying there for more than 10 seconds | Nothing. Corpses are locked against gore after 10 s. | The body still loses limbs, for as long as it lies there. |
| Throw a grenade at a group | Often no visible damage. A blast right at the body can do *nothing at all*. | Limbs come off. Two grenades take all four (left side, then right side). |
| Ram someone at speed | At best a broken bone, and only one hit in four. | From 60 km/h a deadly hit tears a whole arm or leg off, in about half of the hits. The others leave broken bones. |
| Pick up a corpse that lost a forearm or a leg | No "hold Y" prompt. Only bodies missing a head, hand or foot can be carried. | You can carry it. |
| Look at the flesh chunks after a limb comes off | Gone after 2 to 12 seconds. | They stay for 30 seconds. |
| Hold the trigger on full auto | The impact effect (blood, dust, sparks) shows only at every third or fourth shot. | Every hit shows its impact effect. |

Everything in this table has been played and confirmed in game (15 December 2026, version 0.23.0). Version 0.24.0 is the same mod with the dead ends and finished measurements removed.

## Install

1. You need **ScriptHook VI** running in your game.
2. Download `better_gore.asi`, `better-gore.ini` and `treffer-tabelle.ini` from the latest release folder (`releases/v0.24.0/`).
3. With the game closed, copy `better_gore.asi` to `<game folder>\shvi\plugins\`, and `better-gore.ini` and `treffer-tabelle.ini` to `<game folder>\shvi\`.
4. Start the game.

Without `better-gore.ini` the plugin writes one with the default values on first start. Without `treffer-tabelle.ini` it uses the same hit numbers built in (the log says `treffer-tabelle-datei: fehlt …`); copy the file if you want to change them.

**Updating from an older version:** replace the `.asi`. Your old `.ini` keeps working. Lines for switches that no longer exist are ignored.

**Uninstall:** delete `better_gore.asi`, or set `enabled=0` in `better-gore.ini`. Every change is written back to the original when the plugin unloads.

**Requirements:** the game build the plugin was made for (`game_scarlett_master.exe`, build 1794606036). The plugin looks up every place it changes with a byte signature and checks the original bytes first. On any other build it changes nothing and says so in the log.

## Hits per weapon and body part

The numbers live in `<game folder>\shvi\treffer-tabelle.ini`. It is a plain text file, read when the game starts.

- `[grenzen]` holds the points a body part takes until it comes off: `kopf` (head) 40, `hand` 80, `unterarm` (forearm) 140, `oberarm` (upper arm) 180, `fuss` (foot) 100, `unterschenkel` (calf) 200, `oberschenkel` (thigh) 250.
- `[wucht_gruppe]` holds the points one hit adds, per weapon group. `unveraendert` means "leave this group as the game has it".
- `[stufen]` holds `bruch_bei = 0.5` (fracture at half the limit) and how many times the game counts one shotgun shot (6 pellets).
- Hits needed = limit / points per hit, rounded up. Raise a limit or lower a group's points and it takes more hits.
- If the plugin cannot read a line, it rejects the whole file, uses the built-in numbers and writes `treffer-tabelle-datei: FEHLER …` to the log.

With the shipped file, from close range, at strength 100 %:

| Weapon group | Points per hit | Head | Hand | Forearm | Upper arm | Foot | Calf | Thigh |
|---|---|---|---|---|---|---|---|---|
| Pistols 9 mm / .38 (`pistole`) | 33 | 2 | 4 | 5 | 6 | 4 | 7 | 8 |
| Heavy pistols .50 (`pistole_schwer`) | 50 | 1 | 2 | 3 | 4 | 2 | 4 | 5 |
| Revolvers (`revolver`) | 43 | 1 | 3 | 4 | 5 | 3 | 5 | 6 |
| Submachine guns (`mp`) | 33 | 2 | 4 | 5 | 6 | 4 | 7 | 8 |
| Assault rifles (`sturmgewehr`) | 67 | 1 | 2 | 3 | 3 | 2 | 3 | 4 |
| Marksman rifles (`dmr`) | 117 | 1 | 1 | 2 | 2 | 1 | 2 | 3 |
| Shotguns, per shot (`schrot`, `schrot_zweitmunition`) | 84 | 1 | 2 | 2 | 3 | 2 | 3 | 3 |
| Machine guns (`mg`) | 83 | 1 | 2 | 2 | 3 | 2 | 3 | 4 |
| Sniper rifles (`scharfschuetze`) | 100 | 1 | 1 | 2 | 2 | 1 | 2 | 3 |
| Anti-materiel rifle (`anti_material`) | 250 | 1 | 1 | 1 | 1 | 1 | 1 | 1 |

Good to know:

- An arm or a leg has **one** counter. Hits on the thigh also count for the calf, and all weapons count into the same counter.
- With pistols, submachine guns and rifles nothing happens to an arm or leg below 100 points (the game's own threshold). That is why a hand (80) needs as many pistol hits as a foot (100). The table above counts with that threshold for every group. Weapons that have a random chance in the game's tables (shotguns, revolvers, sniper rifles, machine guns) can act earlier by chance.
- The numbers are for close range. Further away the game counts fewer points per hit, in the same ratio as vanilla.
- Melee weapons, explosives and ramming do not use this table.
- The full table for every weapon is in `treffer-tabelle.md` (German).

**Strength keys:** the first press of F2 or F3 only shows the box (top right, 6 seconds). Further presses while it is visible change the step: 25, 50, 75, 100, 150, 200, 300 or 400 % of the points per hit. The step is saved in `shvi\better-gore-staerke.txt` and kept after a restart. The keys only work while the game window is in front.

## Settings

`<game folder>\shvi\better-gore.ini` is read when the game starts. "Default" is the value in the release `.ini`. "Way back" is the value that gives you the vanilla behaviour for that one feature.

### Main

| Setting | Default | What it does | Price | Way back |
|---|---|---|---|---|
| `enabled` | `1` | Turns the whole mod on or off | – | `0` |
| `leichen_fenster_s` | `-1` | How long (seconds) a corpse can still lose limbs. `-1` = forever | Counts for every corpse in the world | `10` |
| `log` | `1` | Writes start lines and a per-minute summary to `shvi\shvi.log`. With `0` the mod does almost nothing per frame | A few log lines | `0` |

### Guns

| Setting | Default | What it does | Price | Way back |
|---|---|---|---|---|
| `treffer_tabelle` | `1` | Hits per weapon and body part from `treffer-tabelle.ini` (see above). Only for guns whose group has a number there | With these guns a hand or foot no longer comes off by chance at the first hit. The player's own character is left out | `0` |
| `treffer_bruch_stufe` | `1` | Open fracture at half the limit | The fracture is set again at every further hit until the limb is off | `0` |
| `kopf_schwelle` | `1` | The head comes off at `kopf` points from `treffer-tabelle.ini` instead of 100. Needs `treffer_tabelle=1` | Counts for all weapons and all characters, the player included | `0` |
| `treffer_schwelle` | `0` | `auto` lowers the game's limb threshold (100) to the smallest limit of the table, so that steps below 100 work with pistols and rifles too | The same threshold also serves the torso, melee and the game's head path. That is why it is off | `0` |
| `staerke_tasten` | `1` | The strength keys and the on-screen box | Two F keys belong to the mod. About 1 ms of work per key press | `0` (strength fixed at 100 %) |
| `taste_staerker` / `taste_schwaecher` | `F3` / `F2` | The two keys. `F1` to `F12`, or `0` for none | Pick keys nothing else uses (ScriptHook trainers often use F4 and F11) | `0` |
| `gore_kugeln` | `1` | Older factor on the points of all gun tables. Groups set in `treffer-tabelle.ini` ignore it | – | `1` |
| `obergrenze_offen_kugeln` | `0` | The strongest step of a gun table also counts for hits stronger than its limit | – | `0` |

### Explosions

| Setting | Default | What it does | Price | Way back |
|---|---|---|---|---|
| `gore_explosion` | `8` | How fast explosions build up limb damage | – | `1` |
| `explosion_reichweite` / `explosion_chance` | `3` / `2` | Blast range and chance of each gore step | Limbs come off further away from a blast | `1` / `1` |
| `obergrenze_offen_explosion` | `1` | A blast right at the body still does gore (vanilla does nothing there) | – | `0` |
| `explosion_glieder` | `1` | Blasts that miss the body hit an arm or leg instead of the body centre | – | `0` |
| `explosion_mehrere_glieder` | `wechsel` | Limbs a blast tears off: `wechsel` = left arm + leg, then right arm + leg; `15` = all four; or a bit mask 1 to 15 (1 left arm, 2 right arm, 4 left leg, 8 right leg) | Counts for every blast on every NPC, also one that survives | `0` |
| `explosion_glied_teile` | `alle` | `alle` = the limb comes off in three pieces, `ansatz` = one piece next to the body | – | – |
| `explosion_ansatz` | `1` | Blasts may tear off the piece next to the body (upper arm, thigh) | Counts for all explosive weapons | `0` |
| `explosion_ganze_glieder` | `0` | `1` = blasts aim only at thigh and upper arm | – | `0` |
| `explosion_gezielt` | `0` | Older way of choosing the limb a blast hits. Not needed any more | – | `0` |

### Vehicles

| Setting | Default | What it does | Price | Way back |
|---|---|---|---|---|
| `fahrzeug_wurf_glied` | `halb` | Ramming: `halb` = every second hit takes a whole limb, the other breaks bones; `1` = always a limb | Counts for every car that hits someone, NPC cars too | `0` |
| `fahrzeug_abriss_ab_kmh` | `60` | Limbs only come off above this speed of your own vehicle (km/h); below it, broken bones as in vanilla. `0` = no limit | – | – |
| `fahrzeug_x3` | `1` | Makes the game's own roll for a ramming injury easier (see `fahrzeug_wurf`) | Below the speed limit every such hit breaks a bone, not one in four | `0` |
| `fahrzeug_wurf` | `voll` | `voll` = the roll always succeeds, `3` = three times as likely as vanilla. Needs `fahrzeug_x3=1` | – | – |
| `fahrzeug_immer` | `0` | The roll also counts while the NPC is still standing | Did nothing useful in tests | `0` |
| `fahrzeug_aufprall` | `0` | An older try at the collision's own tear. Never took a limb off | – | `0` |
| `fahrzeug_ganzes_glied` | `0` | Belongs to `fahrzeug_aufprall`. `immer` / `halb` / `0` | – | `0` |

### Chunks, impact effects, carrying

| Setting | Default | What it does | Price | Way back |
|---|---|---|---|---|
| `brocken_partikel_code` | `1` | Flesh chunks and bone bits live at least `brocken_partikel_s` seconds | Counts for **every** particle the game draws as a 3D model (debris and the like), not only gore. The game has 5952 particle slots for all effects together; if they run full, other effects can fail | `0` |
| `brocken_partikel_s` | `30` | The time in seconds, at most 120. Nothing lives shorter than in vanilla | More time = more slots in use. The fade-out is stretched as well | `0` |
| `brocken_partikel_nur_gameobject` | `0` | `1` = only the particle kinds that can leave an object behind get the longer time | – | `0` |
| `einschuss_jeder_treffer` | `1` | Every hit shows its impact effect | Every hit of every weapon (NPCs too) takes one of the game's 512 effect slots. With a lot of automatic fire other effects can fail and the frame rate can drop | `0` |
| `leiche_tragen_trotz_glied` | `1` | Carry corpses with missing limbs. `1` = no missing piece blocks, `2` = forearm / calf allowed, whole arm / leg still blocks | Counts for every interaction that uses this check, not only carrying. How the carry animation looks with the missing bones is not checked in detail | `0` |

### Measurement (off in the release `.ini`)

These only write lines to `shvi.log` and need `log=1`. They change nothing you can see in the game.

| Setting | Default | What it logs |
|---|---|---|
| `messung_einschuss` | `0` | Once a second: effect slots in use (x/512), emitters, particles (x/5952), shots. Shows the price of `einschuss_jeder_treffer` |
| `messung_partikel_start` | `0` | At most one line a second: how many model particles started and how many got the longer time. Shows the price of `brocken_partikel_code` |
| `messung_treffer` | `0` | The limb counters before and after each of your shots |
| `messung_explosion` | `0` | One line per blast and nearby NPC |
| `messung_fahrzeug` | `0` | One line per death and per new missing piece when ramming |
| `messung_glieder` | `0` | The limb counters of NPCs nearby |
| `tabellen_log` | `0` | All gore tables of all weapons, once at start |

Note: `messung_treffer`, `messung_explosion` and `messung_fahrzeug` are on when their line is missing from the `.ini`. Use the release `.ini`, or add the three lines with `=0`.

The release `.ini` explains every setting in a comment above it (in German).

## Known limits

- **One game build only.** Tested with build 1794606036 on the vodka emulator (a larp fork) with ScriptHook VI. On another build the plugin changes nothing and says so in the log.
- **Longer chunks and impact effects use the game's effect memory.** 512 effect slots and 5952 particle slots serve all effects in the game. Long firefights with many explosions can make other effects drop out. If that bothers you, lower `brocken_partikel_s` or set `einschuss_jeder_treffer=0`. The two `messung_` switches above show how full the memory gets.
- **The longer lifetime is not gore-only.** It applies to every model particle (for example debris). `brocken_partikel_nur_gameobject=1` narrows it.
- **A severed limb still breaks into the game's pieces.** A whole arm or leg staying on the ground as one piece is not solved.
- **Melee weapons have no hit numbers.** The game does not count melee hits on limbs.
- **Hit numbers are for close range.** The further distance steps follow the game's own ratio and are not tuned.
- **World-wide.** The mod changes the gore rules for every NPC and corpse, not only the ones you hit.

## Compatibility and safety

- **No permanent change.** Nothing is written to disk except the `.ini`, the strength file and the log. The game's memory is restored on unload.
- **Build check before every write.** If a signature is not found exactly once, or the original bytes are not what the plugin expects, it skips that change and logs `FEHLER … nichts geaendert` ("error … nothing changed").

## Troubleshooting

All lines in `shvi\shvi.log` start with `better-gore:`.

- `geladen vX.Y.Z` – the plugin was loaded.
- `gestartet` – the `.ini` was read and the mod is working.
- `aus (better-gore.ini enabled=0)` – switched off in the `.ini`.
- `treffer-hoehle: an`, `partikel-start: hoehle an`, `leiche-tragen: an`, `einschuss-jeder-treffer: an` – the gun, chunk, carry and impact features are in place.
- `staerke: FEHLER …` – your ScriptHook VI has no keyboard support. Everything else still works; the strength stays at the saved step.
- `warte auf native …` – ScriptHook VI does not offer a game function yet. Update ScriptHook VI.
- `FEHLER …` on a feature's line – that one feature was skipped. Usually a different game build.
- `bilanz: …` – a per-minute summary of what came off and why.

## Building from source

You need the VS 2022 Build Tools (with CMake and Ninja) and the ScriptHook VI source (tested with commit `bfb9a3e`). Run this in an "x64 Native Tools" console:

```
cmake -S src -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DSHVI_SDK_ROOT=<scripthook-vi>
cmake --build build
ctest --test-dir build --output-on-failure
```

`ctest` runs the plugin against a simulator. The simulator has no game image, so the patches themselves do not run there.

## How it works (short version)

- **Corpse lock:** the game's gate `0x1433AB0B0` refuses gore on a corpse after 10,000 ms. The plugin changes that one number.
- **Guns:** the points per hit are written into the game's gore tables (data only). A code cave at `0x1426D8BD1` compares the limb's counter with the limit of the hit body part and sets the pieces that come off. The head uses the game's own head threshold.
- **Explosions:** a code cave at `0x1426D8B14` adds the chosen limbs to the piece mask of every blast that wins the game's own gore roll. A 4-byte change at `0x1426D8BC9` stops the game from removing the pieces next to the body.
- **Ramming:** a code cave at `0x1426D8BE2` turns the game's own "broken limb" result of a vehicle hit into a severed limb, depending on your speed.
- **Chunks:** a code cave at `0x144ADA46A`, where the game writes the lifetime into every new particle, gives model particles the longer time.
- **Carrying:** one compare value (4 bytes at `0x140D0DA98`) in the check that offers the pick-up.
- **Impact effects:** six bytes at `0x141325143` (a "same effect was just shown nearby" jump) become no-ops.

The full reverse-engineering notes are in German: `CHANGELOG.md`, `STAND.md` (status, open points and test plans) and `recherche-*.md` (one file per topic, with every address and how it was read). The head of `src/better_gore.cpp` explains each part in English.

## Roadmap

- A severed limb that stays as one piece
- Hit numbers for melee weapons
- Tuned distance steps for guns
- More realistic speed steps when ramming (a scale from bruise to broken bone to severed limb)
- Riders on bicycles and motorcycles losing limbs
- Damage from hitting a tree or wall
- Running over a leg or head


## One Granade

<img width="2556" height="1437" alt="image" src="https://github.com/user-attachments/assets/c4c06aef-8020-435f-bb83-40c40e129d85" />



## Credits and license

Better Gore is licensed under **GPL-3.0-or-later** (see `LICENSE`). It is built on **ScriptHook VI** (GPL-3.0-or-later).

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
| Shoot or blow up a body that has been lying there for more than 10 seconds | Nothing. Corpses are locked against gore after 10 s. | The body still loses limbs, for as long as it lies there. |
| Throw a grenade at a group | Often no visible damage. A blast right at the body can do *nothing at all*. | Limbs come off. Two grenades take all four (left side, then right side). |
| Ram someone at speed | At best a broken bone, and only one hit in four. | From 60 km/h a deadly hit tears a whole arm or leg off, in about half of the hits. The others leave broken bones. |
| Shoot with guns | Vanilla | Vanilla. Bullets are not changed by default. |

All three changes have been played and confirmed in game (version 0.16.1).

## Install

1. You need **ScriptHook VI** running in your game.
2. Download `better_gore.asi` and `better-gore.ini` from the latest release folder (`releases/v0.16.1/`).
3. With the game closed, copy `better_gore.asi` to `<game folder>\shvi\plugins\` and `better-gore.ini` to `<game folder>\shvi\`.
4. Start the game.

The release `.ini` holds the recommended settings below. Without it, the plugin creates a minimal `.ini` on first start, and the features that change game code stay at their vanilla values.

**Uninstall:** delete `better_gore.asi`, or set `enabled=0` in `better-gore.ini`. Every change is written back to the original when the plugin unloads.

**Requirements:** the game build the plugin was made for (`game_scarlett_master.exe`, build 1794606036). The plugin looks up every place it changes with a byte signature and checks the original bytes first. On any other build it changes nothing and says so in the log.

## Settings

`<game folder>\shvi\better-gore.ini` is read when the game starts. The most useful switches:

| Setting | Default | What it does | Vanilla value |
|---|---|---|---|
| `enabled` | `1` | Turns the whole mod on or off | `0` |
| `leichen_fenster_s` | `-1` | How long (seconds) a corpse can still lose limbs. `-1` = forever | `10` |
| `gore_explosion` | `8` | How fast explosions build up limb damage | `1` |
| `explosion_reichweite` / `explosion_chance` | `3` / `2` | Blast range and chance of each gore stage | `1` / `1` |
| `explosion_mehrere_glieder` | `wechsel` | Limbs a blast tears off: `wechsel` = left arm + leg, then right arm + leg; `15` = all four | `0` |
| `fahrzeug_wurf_glied` | `halb` | Ramming: `halb` = every second hit takes a whole limb, the other breaks bones; `1` = always a limb | `0` |
| `fahrzeug_abriss_ab_kmh` | `60` | Limbs only come off above this speed (km/h); below it, broken bones as in vanilla | – |
| `gore_kugeln` | `1` | Gun gore strength (1 = vanilla) | `1` |
| `log` | `1` | Write a summary to `shvi\shvi.log`. `0` = off, costs nothing | – |

The release `.ini` explains every setting in a comment above it, including the lab and measurement switches.

## Compatibility and safety

- **No permanent change.** Nothing is written to disk except the `.ini` and the log. The game's memory is restored on unload.
- **Build check before every write.** If a signature is not found exactly once, or the original bytes are not what the plugin expects, it skips that change and logs `FEHLER … nichts geändert` ("error … nothing changed").
- **World-wide.** It changes the gore rules for every NPC and corpse, not only the ones you hit.
- Tested on the vodka emulator (a larp fork) with ScriptHook VI.

## Troubleshooting

All lines in `shvi\shvi.log` start with `better-gore:`.

- `geladen vX.Y.Z` – the plugin was loaded.
- `gestartet` – everything is in place and the mod is working.
- `aus (better-gore.ini enabled=0)` – switched off in the `.ini`.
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

`ctest` runs the plugin against a simulator, including the code caves.

## How it works (short version)

- **Corpse lock:** the game's gate `0x1433AB0B0` refuses gore on a corpse after 10,000 ms. The plugin changes that one number.
- **Explosions:** a code cave at `0x1426D8B14` adds the chosen limbs to the piece mask of every blast that wins the game's own gore roll. A 4-byte change at `0x1426D8BC9` stops the game from removing the pieces next to the body.
- **Ramming:** a code cave at `0x1426D8BE2` turns the game's own "broken limb" result of a vehicle hit into a severed limb, depending on your speed.
- **Explosion tables:** blast range, chance and damage build-up are scaled in the game's gore tables (data only, checked every 30 s).

The full reverse-engineering notes are in German: `CHANGELOG.md`, `STAND.md` (status and backlog) and `recherche-*.md` (one file per topic, with every address and how it was read). The head of `src/better_gore.cpp` explains each part in English.

## Roadmap

- More realistic speed steps (a scale from bruise to broken bone to severed limb)
- Limbs and gore staying on the ground longer
- Riders on bicycles and motorcycles losing limbs
- Damage from hitting a tree or wall
- Running over a leg or head


## One Granade

<img width="2556" height="1437" alt="image" src="https://github.com/user-attachments/assets/c4c06aef-8020-435f-bb83-40c40e129d85" />



## Credits and license

Better Gore is licensed under **GPL-3.0-or-later** (see `LICENSE`). It is built on **ScriptHook VI** (GPL-3.0-or-later).

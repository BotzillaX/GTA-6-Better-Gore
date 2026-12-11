# Better Gore (GTA VI)

Ein ScriptHook-VI-Plugin. Leichen sollen auf Schrotflinte und Explosionen wieder mit Gore reagieren (Labor: messen + Kopf platzen lassen) in einem Satz.

## Was passiert

| Situation | Ergebnis |
|---|---|
| ... | ... |

## Einbauen / Ausbauen

- **Einbauen:** `better_gore.asi` aus `releases\vX.Y.Z\` nach `<Spiel>\shvi\plugins\` kopieren
  (oder `D:\gta6-mods\vorlagen\installieren.ps1 -Mod <dieser Ordner>`, nur bei beendetem Spiel).
- **Ausbauen:** die Datei löschen oder umbenennen (oder `installieren.ps1 -Mod <dieser Ordner> -Entfernen`).
  Alternativ in `<Spiel>\shvi\better-gore.ini` die Zeile `enabled=0` eintragen. Die Datei wird beim ersten Start
  mit `enabled=1` angelegt und beim Spielstart gelesen.

## Log-Zeilen

Im Log `shvi\shvi.log` beginnen alle Zeilen des Mods mit `better-gore:`.

- `better-gore: geladen vX.Y.Z (ABI …)`: der Mod wurde geladen (erste Zeile, mit Version)
- `better-gore: aus (better-gore.ini enabled=0)`: der Mod ist ausgeschaltet
- `better-gore: warte auf native …`: ScriptHook VI kennt einen benötigten Spielbefehl noch nicht
- `better-gore: gestartet`: alle Spielbefehle sind da, der Mod arbeitet
- `better-gore: fahrzeug-immer: an, …+0x26DFFFC maske 0E -> 1E, gelesen 1E`: Fahrzeug-Chance gilt auch für stehende
  NPCs (ini `fahrzeug_immer`, v0.10.0); `FEHLER …` = nichts geändert
- `better-gore: fahrzeug-wurf: an (voll|3), …`: Abriss-Wurf geändert (ini `fahrzeug_x3`, `fahrzeug_wurf`)
- `better-gore: fahrzeug-aufprall: an, …+0x4BC48A3 maske 02 -> 12, gelesen 12`: der Abriss, den das Spiel beim
  Zusammenstoß vorbereitet, gilt auch für stehende NPCs (ini `fahrzeug_aufprall`, v0.11.0); `FEHLER …` = nichts geändert
- `better-gore: fahrzeug-ganzes-glied: an (immer|halb), …+0x382AF56 chance ganzes glied 0.2 -> 1, gelesen 1`: der
  Aufprall-Abriss trennt immer (bzw. zur Hälfte) das ganze Glied statt nur des getroffenen Stücks (ini
  `fahrzeug_ganzes_glied`, v0.12.0); `FEHLER …` = nichts geändert
- `better-gore: fahrzeug-messung: an, …, teile ok`: Messung je Aufprall/Tod läuft (ini `messung_fahrzeug`, braucht `log=1`)
- `better-gore: aufprall-abriss vorbereitet ped=… vor_ms=… tempo=… km/h zustand_vorher=… jetzt=… tot=… teile_vorher=0x… fix=…`:
  das Spiel hat bei diesem NPC einen Abriss vorbereitet
- `better-gore: aufprall-ergebnis ped=… teile_neu=0x… (ganzes_glied|stueck|anderes|keins) … ganzes_glied=ja|nein`: 1 s
  danach, was das Spiel wirklich abgetrennt hat (`keins` = abgelehnt)
- `better-gore: tod ped=… ursache=… tempo=… km/h zustand_vorher=… abriss_vorbereitet=ja|nein teile=0x… (…) fix=an|aus`: je Tod
- `better-gore: spieler da …` / `kein spieler - zurueckgesetzt`

## Bauen

Du brauchst VS 2022 Build Tools (mit CMake und Ninja) und den Quellcode von ScriptHook VI
(getestet mit Commit bfb9a3e, `D:\VIctory-build\shvi-core-bfb9a3e\src`).

```
D:\gta6-mods\vorlagen\bauen.ps1 -Mod <dieser Ordner>
```

Das Skript baut, lässt den Simulator-Test laufen (`ctest`) und legt `better_gore.asi`, eine Beispiel-ini und
`SHA256SUMS.txt` nach `releases\vX.Y.Z\`. Die Version steht in `src\CMakeLists.txt` (`project(... VERSION ...)`).

Von Hand, in einer „x64 Native Tools“-Konsole:

```
cmake -S src -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DSHVI_SDK_ROOT=<scripthook-vi>
cmake --build build
ctest --test-dir build --output-on-failure
```

## Stand

Siehe `STAND.md`. Änderungen: `CHANGELOG.md`.

## Quellen

Alle Quellen stehen im Kopf von `src/better_gore.cpp`.

## Lizenz

GPL-3.0-or-later (siehe LICENSE). Der Mod baut auf ScriptHook VI auf, das ebenfalls unter GPL-3.0-or-later steht.

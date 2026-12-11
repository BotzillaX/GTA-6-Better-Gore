
<img width="931" height="706" alt="image" src="https://github.com/user-attachments/assets/e70ded98-86a0-447f-843d-5623dccb8654" />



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
- ab v0.13.0 hat `aufprall-ergebnis` zusätzlich `teile_nr=… klasse=abschnitt|glied rumpfnah=ja|nein verwalter_knochen=N
  verwalter_maske=0x… verwalter_knochen_vorher=M dist=… aufprall_bit40=a->b aufprall_4F0=a->b` (`verwalter=unbekannt`,
  wenn der Verwalter nicht lesbar ist). Wichtig: ein Bit in `teile` heißt nur „gebucht“, nicht „sichtbar ab“
  (recherche-aufprall-anzeige.md).
- `better-gore: explosion-glieder: an (gezielt), … jetzt 3314F242 (skel_l_thigh)`: Explosions-Knochen steht fest und
  geht nach jeder Explosion reihum weiter (ini `explosion_gezielt`, v0.13.0); ohne `(gezielt)` = Zufall per Uhr
- `better-gore: explosion-messung: an, knochen-wahl gezielt (reihum), teile ok, zaehler ok, verwalter ok, …`: Messung je
  Explosion läuft (ini `messung_explosion`, braucht `log=1`)
- `better-gore: explosion nr=… knochen=… (…) peds=… ziel=…`: Explosion erkannt, so viele NPCs/Leichen im Umkreis von 12 m
- `better-gore: explosion-teile ped=… tot=… dist=… knochen=… (…) teile_vorher=0x… teile_nachher=0x… neu=0x… (stueck n |
  ganzes_glied n | keins) zaehler4 a -> b glied_vorher_dran=ja|nein abbildung=gelernt|vermutet verwalter_knochen=…
  spieler_dist=…`: Ergebnis je NPC höchstens 1 s nach der Explosion (`zaehler4 -1` = nicht lesbar)
- `better-gore: explosion-gezielt: naechster knochen … ziel=… teile=… uebersprungen=n`: Knochen für die nächste Explosion
- `better-gore: explosion-abbildung knochen=… -> stueck 0x…, n mal gesehen (gilt ab 2)`: gemessene Zuordnung Knochen → Stück
- `better-gore: bilanz: … aufprall_abriss=… (…; glied=… abschnitt=… rumpfnah=… verwalter_mehr=…) explosionen=… (zeilen=…
  stueck=… ganzes_glied=… keins_glied_fehlte=… keins_glied_dran=… keins_kein_ereignis=… unbekannt=…)`: jede Minute

Auswerten per Skript: `D:\gta6-mods\werkzeuge\log-zaehlen.ps1 -Praefix better-gore -Ab hh:mm -Bilanz`.

## Neu in v0.16.0 / v0.16.1 (Rammen: ganzes Glied ab – Code-Höhle am Fahrzeug-Wurf)

**v0.16.1:** v0.16.0 kam im Spiel nicht hinein (`FEHLER signatur 0 mal gefunden`): der Emulator ersetzt den
gs:-Befehl bei 0x1426D8BE8 im geladenen Abbild. Die Höhle sitzt jetzt 6 Byte davor am Sammelpunkt **0x1426D8BE2**
(6 Byte → Sprung + 1 NOP). Wo unten 0x1426D8BE8 / 9 Byte steht, gilt seit v0.16.1 0x1426D8BE2 / 6 Byte; die Startzeile
endet auf `… ersetzter befehl liest …, vorher 8B 05 …, gelesen E9 … 90, dahinter E8 …`. Schalter und Wirkung sind gleich.

Beim Rammen würfelt das Spiel je Treffer an einem NPC am Boden (25 %) und setzt bei Gewinn nur einen offenen Bruch
(Stücke 0xF..0x16). v0.16.0 hängt hinter die Waffenklassen-Kürzung der Gore-Entscheidung eine zweite Code-Höhle
(0x1426D8BE8, 9 Byte): hat ein Ereignis ein Bruch-Bit **und** eine Aufprall-„Waffe“, werden die drei Stücke dieses
Glieds in die Maske gesetzt und das Bruch-Bit gelöscht. Vorprüfung: `recherche-quetsch-stufen.md`, „15. Lesung“.

| Schalter | Standard | Wirkung | Preis | Rückweg |
|---|---|---|---|---|
| `fahrzeug_wurf_glied` | `halb` | `halb`: jedes zweite Ereignis ganzes Glied ab, das andere bleibt Bruch · `1`: immer ganzes Glied · `0`: Original | zweite Höhle im Spielcode (9 Byte → Sprung); gilt für jeden gewonnenen Fahrzeug-Wurf der Welt, auch an lebenden NPCs; umgeht für dieses Ereignis die Kürzung des Spiels (auch deren Sonderfall „gar kein Abschnitt“) | `fahrzeug_wurf_glied=0` |
| `fahrzeug_abriss_ab_kmh` | `60` | Glied ab nur, wenn das eigene Fahrzeug in den letzten 2 s schneller war; darunter bleibt es beim Bruch | Folgetreffer später als 2 s nach dem letzten schnellen Moment bleiben Bruch; zu Fuß nie Abriss | `0` = keine Tempo-Grenze |
| `fahrzeug_x3` | `1` (war 0) | zusammen mit `fahrzeug_wurf=voll`: der Wurf ist immer gewonnen (statt 25 %) → „praktisch immer“ | auch unter der Tempo-Grenze dann bei jedem solchen Treffer ein Bruch statt bei jedem vierten | `fahrzeug_x3=0` |
| `fahrzeug_immer` | `0` | unverändert aus: beim Rammen ist der NPC nach dem ersten Kontakt am Boden | – | – |

Neue Log-Zeilen:
- `better-gore: fahrzeug-wurf-glied: an (halb|immer), …+0x26D8BE8 hoehle bei …, ab NN km/h, …, gelesen E9 … 90 90 90 90`
  (`FEHLER …` = nichts geändert; `aus (ini …)` = Original)
- `teile-neu …` jetzt auch für die **ersten** Bits eines NPC (`basis=null(maske_vorher_unlesbar)`), 0,5 s verzögert,
  dafür mit `wurf_hoehle=abriss|bruch|unter_tempo|keine|aus wurf_fenster=+a/+b/+u verwalter_knochen=vorher->nachher
  (gestiegen|gleich) verwalter_maske=0x… nach_ms=…`. `basis=erstsicht` = der NPC hatte die Bits schon, als die Messung
  ihn zum ersten Mal sah (zählt nicht als neu).
- `bilanz-fahrzeug: … teile_neu(… erstbits=… erstsicht=… verwalter_mehr=… abschnitt_mit_wurf_abriss=…) wurf_hoehle=…
  wurf_durchlauf=… wurf_abriss=… wurf_bruch=… wurf_unter_tempo=… wurf_spieler=… scharf=0|1`: Zähler aus der Höhle
  (`wurf_durchlauf` = gewonnene Fahrzeug-Würfe insgesamt).

## v0.15.0 (Mess-Version fürs Rammen, kein neuer Spielcode-Patch)

| Schalter | Standard | Wirkung | Rückweg |
|---|---|---|---|
| `fahrzeug_x3`, `fahrzeug_immer`, `fahrzeug_aufprall`, `fahrzeug_ganzes_glied` | 0 (waren 1 / 1 / 1 / `immer`) | Standard im Code ist jetzt das Original. Eine vorhandene ini gilt weiter. | Zeile in der ini auf den alten Wert stellen |
| `messung_fahrzeug` | 1 | zusätzlich die Quetsch-Einträge des Spiels lesen (nur Lesen, braucht `log=1`) | `messung_fahrzeug=0` |

Log-Zeilen dazu:

- `better-gore: quetsch ped=… wert_max=… wert_jetzt=… teil=… eintraege=a->b bruch_merker=a->b stufe=bruch|eintrag_weg(abriss_oder_ablauf)|ueber_10|keine tempo=… zustand=… tot=… teile=0x…`:
  Kontakt-Wert des Spiels, solange ein Rad auf einem Körperteil steht (Grenze des Spiels: 80/100/220/350)
- `better-gore: quetsch-ruecksetzer ped=… vor_ms=… takt_ms=…`: das Spiel hat den Wert zurückgesetzt (kein Abriss)
- `better-gore: teile-neu ped=… neu=0x… nr=… klasse=glied|abschnitt spur=quetsch_bruch|quetsch_eintrag_weg|aufprall_stempel|quetsch_ruecksetzer|explosion|schuss|keine quetsch=gelesen|unbekannt …`:
  je neuem Stück; `klasse=glied` = Bruch (Stücke 0xF..0x16), `abschnitt` = echtes Stück ab; `spur` ist ein zeitliches
  Indiz, kein Beweis
- `better-gore: bilanz-fahrzeug: aufprall_abriss=… quetsch_ruecksetzer=… quetsch(…) teile_neu(…)`: jede Minute
- `aufprall-abriss vorbereitet …` hat zusätzlich `quelle=…`

Hintergrund: `recherche-quetsch-stufen.md`.

## ini-Schalter (neu in v0.14.0)

| Schalter | Standard | Wirkung | Rückweg |
|---|---|---|---|
| `explosion_mehrere_glieder` | `wechsel` | Code-Höhle bei 0x1426D8B14: jede Explosion (Schadensart 7), die den Gore-Wurf gewinnt, trennt zusätzlich die gewählten Glieder ab. `wechsel` = links (5), dann rechts (10); `15` = alle vier; sonst Bitmaske 1 linker Arm, 2 rechter Arm, 4 linkes Bein, 8 rechtes Bein. | `0` = Original, kein Sprung im Spielcode |
| `explosion_glied_teile` | `alle` | `alle` = drei Stücke je Glied, `ansatz` = nur das Stück am Rumpf | – |
| `explosion_ansatz` | 1 | Explosions-Waffen dürfen die Stücke am Rumpf (Oberarm/Oberschenkel) abtrennen; im Original streicht das Spiel sie (0x1426D8BC9, 4 Byte). | `0` = Original |
| `explosion_gezielt` | 0 (war 1) | wie v0.13, neben der Höhle ohne Nutzen | – |

Log-Zeilen dazu: `explosion-mehrere-glieder: an (wechsel|maske 0x..), …+0x26D8B14 hoehle bei …` /
`explosion-ansatz: an, …+0x26D8BC9 maske FFFFB6DF -> FFFFFFFF` (`FEHLER …` = nichts geändert);
`explosion-teile … maske_hoehle=0x.. hoehle_durchlauf=+n hoehle_explosion=+m`; `explosion-hoehle: naechste maske 0x..`;
`bilanz: … hoehle_durchlauf=N hoehle_explosion=M`; `waffe … glied_ansatz=0|1`.

## ini-Schalter (neu in v0.13.0)

| Schalter | Standard | Wirkung | Rückweg |
|---|---|---|---|
| `explosion_gezielt` | 1 | Explosions-Knochen fest bis zur nächsten Explosion, dann reihum Oberschenkel L/R, Oberarm L/R. Kein neuer Spielcode-Patch, nutzt den Patch von `explosion_glieder` (muss 1 sein). | `explosion_gezielt=0` = Zufall per 100-ms-Uhr wie bis v0.12 |
| `messung_explosion` | 1 | Zeilen `explosion`, `explosion-teile`, `explosion-gezielt`, `explosion-abbildung` (braucht `log=1`). Nur Lesen. | `messung_explosion=0` |

Alle älteren Schalter stehen mit Erklärung in der Beispiel-ini `releases\vX.Y.Z\better-gore.ini`.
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

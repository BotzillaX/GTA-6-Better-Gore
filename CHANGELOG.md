# Changelog

Alle wichtigen Änderungen an Better Gore stehen hier.

Das Format folgt [Keep a Changelog](https://keepachangelog.com/de/1.1.0/), die Versionen folgen
[Semantic Versioning](https://semver.org/lang/de/).

## [Unreleased]

## [0.12.0] - 11.12.2026

### Hinzugefügt

- `fahrzeug_ganzes_glied=immer|halb|0` (Standard `immer`): Der Aufprall-Abriss des Spiels wählt selbst, was abgeht
  (recherche-sperre.md, 10. Lesung): 20 % das ganze Glied (Teile 0xF..0x16), 80 % nur den getroffenen Abschnitt
  (Teile 3..14), den ein zweiter Wurf noch am Glied entlang verschiebt (0x14382AF4B, 0x145ECB060, 0x145874BB0). Der Mod
  lässt den Vergleich `0,2 ≥ Wurf` die vorhandene Konstante 1,0 (0x145FC6ED8, `immer`) bzw. 0,5 (0x145FC6EDC, `halb`)
  lesen – ein disp32 bei 0x14382AF56. Vorab-Prüfung: Signatur genau 1 Treffer, altes Ziel 0,2, neues 1,0/0,5; beim
  Entladen zurück. Kugeln und Explosionen laufen nicht durch den Kollisions-Handler 0x1438289A0.
- Messung (`messung_fahrzeug=1`): je vorbereitetem Aufprall-Abriss 1 s später
  `aufprall-ergebnis ped=… teile_neu=0x… (ganzes_glied|stueck|anderes|keins) teile_jetzt=0x… ganzes_glied=ja|nein fix_glied=…`
  aus der Teile-Maske des NPC (D+0x180, nur gelesen). `aufprall-abriss vorbereitet` hat `teile_vorher=0x…`, die
  `tod`-Zeile `teile=0x… (…)`, die Bilanz `(ganzes_glied=… stueck=… keins=…)`.

## [0.11.0] - 11.12.2026

### Hinzugefügt

- `fahrzeug_aufprall=1` (Standard an): Kollisionen haben einen eigenen Abriss außerhalb der Gore-Entscheidung
  (recherche-sperre.md, 9. Lesung). Der Kollisions-Handler bereitet ihn schon beim ersten Aufprall vor (0x14382A8F3 →
  Maske info+0x158, Auftrags-Flag 0x1000), der Auftrags-Abarbeiter verwirft ihn aber, wenn der NPC beim Aufprall nicht
  schon im Zustand 5/6 war (`test byte [info+0x230], 2` bei 0x144BC489D). Der Mod ändert ein Byte (0x144BC48A3:
  Maske `02` → `12`, Bit 0x10 = „Treffer-Teil vorhanden“, bei jeder Kollision gesetzt). Vorab-Prüfung: Signatur genau
  1 Treffer, altes Byte muss `02` sein; beim Entladen zurück. Kugeln und Explosionen kommen an dieser Stelle nie vorbei
  (Auftrags-Flag 0x1000 nur hinter der Aufprall-Prüfung 0x142D7B1D0).
- `messung_fahrzeug=1` (Standard an, braucht `log=1`): Zeile `aufprall-abriss vorbereitet …`, sobald das Spiel bei einem
  NPC einen Aufprall-Abriss vorbereitet (Komponente+0xA60 ändert sich), und die `tod`-Zeile hat jetzt
  `tempo=… km/h zustand_vorher=… abriss_vorbereitet=ja|nein fix=an|aus`. Bilanz zählt `aufprall_abriss=`.

### Geändert

- `fahrzeug_immer` und `fahrzeug_wurf` bleiben unverändert drin; im Test 11.12. 14:37–14:38 waren sie für das Anfahren
  wirkungslos (4 Tode, kein Glied ab).

## [0.10.0] - 11.12.2026

### Hinzugefügt

- `fahrzeug_immer=1` (Standard an): Die Fahrzeug-Chance des Spiels (0x1426DFFE0) verlangte, dass der NPC beim Aufprall
  schon am Boden liegt (Zustand 3–6, `test byte [info+0x230], 0x0E` bei 0x1426DFFF6) – beim Anfahren war die Chance
  deshalb immer 0. Der Mod ändert ein Byte (0x1426DFFFC: Maske `0E` → `1E`), damit gilt die Chance auch für stehende
  und laufende NPCs. Vorab-Prüfung: Signatur genau 1 Treffer, altes Byte muss `0E` sein; beim Entladen zurück.
  Kugeln und Explosionen bleiben unberührt (Chance dort weiter 0). Quelle: recherche-sperre.md, 7. und 8. Lesung.
- `fahrzeug_wurf=voll|3` (Standard `voll`): `voll` lässt den Abriss-Wurf (0x1426D829B) die vorhandene Konstante 1e-6
  (0x145FC6F00) lesen statt 1/32767 – der Wurf liegt dann bei höchstens 0,033 und damit immer unter der kleinsten
  Chance des Spiels (0,25) → 100 %. `3` = wie v0.9 (Konstante 1e-5, 76 % bei Chance 0,25).

### Geändert

- Log-Zeile des Wurfs heißt jetzt `fahrzeug-wurf: an (voll|3), …` statt `fahrzeug-x3: an, …`.
- `fahrzeug_x3` bleibt der Hauptschalter für den Wurf (0 = Wurf wie im Original); alte ini-Dateien gelten weiter.

## [0.9.1] - 10.12.2026

### Geändert

- `explosion_ganze_glieder` Standard 0: Der Versuch aus v0.9.0 (nur Oberschenkel/Oberarm) brachte im Test keine ganzen
  Glieder; zurück auf den Knochen-Mix aus v0.7/v0.8.

## [0.9.0] - 10.12.2026

### Hinzugefügt

- `fahrzeug_x3=1`: Der spieleigene Fahrzeug-Abrisswurf (0x1426D8291, Chance 0,25 bis 0,95 je Aufprall) liest statt der
  Konstante 1/32767 die vorhandene Konstante 1e-5 – jede Chance zählt ×3,05. Kugeln und Explosionen haben dort Chance 0
  und bleiben unberührt (6. Lesung, nachgeprüft).
- `explosion_ganze_glieder=1`: Explosionen treffen nur Oberschenkel/Oberarm (ganzes Glied).

### Entfernt

- v0.8-Fahrzeug-Gore (`fahrzeug_gore`, `fahrzeug_ab_kmh`): wirkungslos im Test 22:13–22:15.

## [0.8.0] - 10.12.2026

### Hinzugefügt

- `explosion_reichweite=3`, `explosion_chance=2`, `gore_explosion=8`. Die Stufengrenze ist die Entfernung zur
  Explosionsmitte in m (6. Lesung).

## [0.7.0] - 10.12.2026

### Hinzugefügt

- `explosion_glieder=1` (Standard an): Verfehlt der Explosionsstrahl den Körper, nimmt das Spiel den Teil "skel_root"
  (Körpermitte, kann nicht abgehen). Der Mod tauscht diesen einen Knochen-Hash (0x144BBDA14) gegen Arm/Bein
  (Beine doppelt so oft), wechselnd alle 100 ms. Beim Entladen zurück. Grund: Labor v0.6.0 zeigte, dass Explosionen
  nur Zähler 4 erhöhen.

## [0.6.0] - 10.12.2026

### Hinzugefügt

- Labor-Messung `messung_glieder=1` (Standard aus): schreibt die 7 Glied-Zähler (C+0x118) der NPCs im Umkreis von 40 m
  bei jeder Änderung ins Log, dazu Zustand vor und 1,5 s nach jeder Explosion in 25 m. Nur Lesen, ändert nichts.
  Grund: v0.5.0 und v0.5.2 blieben bei Granaten wirkungslos; die 4. Lesung vermutet, dass Explosionen nur dann ein
  Glied treffen, wenn ihr Strahl den Ragdoll trifft.

## [0.5.2] - 10.12.2026

### Behoben

- Explosion wird über Schadensart 7 erkannt: Die Granate (C24E18BF) nutzt die geteilte Explosions-Tabelle 4EE33BD6,
  die v0.5.0 als "gemischt" übersprungen hatte (Test 21:17: keine Änderung).
- Explosions-Tabellen: oberste Stufe ohne Schadensgrenze (der Spielcode gibt 0 Gore, wenn der Schaden über der höchsten
  Stufe liegt), und der Zuwachs fällt nie mit mehr Schaden (`obergrenze_offen_explosion`).

## [0.5.0] - 10.12.2026

### Hinzugefügt

- Gore-Stärke je Waffenart: Zuwachs in den Gore-Tabellen x`gore_explosion` (Standard 4) für Tabellen nur von Wurf-/schweren Waffen, x`gore_kugeln` (Standard 1) für Schusswaffen; geteilte Tabellen bleiben. Alle 30 s geprüft, beim Entladen zurück.
- `tabellen_log`: alle Waffen und Gore-Tabellen einmal ins Log; Todesursache im Tod-Log.

## [0.4.0] - 10.12.2026

### Geändert

- Neu aufgebaut: Der Mod hebt die 10-s-Leichensperre des Spiels auf (ini `leichen_fenster_s`, -1 = keine Grenze,
  10 = Original). Fundstelle per Signatur, Wert vor dem Schreiben geprüft, beim Entladen zurückgesetzt.
- Messung schlank (ini `log`): Tode, Schüsse auf Leichen mit Zeit seit Tod, Bilanz.

### Entfernt

- EXPLODE_PED_HEAD, Kamerastrahl, Schadensspur- und hp-Messung (in v0.1–v0.3 als wirkungslos belegt).

## [0.3.0] - 10.12.2026 (Labor)

### Hinzugefügt

- Gegenprobe (ini gegenprobe_lebende=1): Schuss auf einen lebenden Ped, auf den gezielt wird, ruft einmal EXPLODE_PED_HEAD auf.
  Grund: Test v0.2 – an einer Leiche (4,8 s tot) bewirkte der Aufruf nichts; offen, ob die Funktion überhaupt wirkt.

## [0.2.0] - 10.12.2026 (Labor)

### Geändert

- Schuss auf Leiche wird über den Kamerastrahl erkannt statt über die Schadensspur (Test v0.1: 0 Leichen-Treffer gemeldet).
- Log: kann_schaden und hp beim Tod und bei jeder Änderung an der Leiche; Kopf-Knochen-Position (31086) gegen Strahl.

## [0.1.0] - 10.12.2026 (Labor)

### Hinzugefügt

- Mod aus `vorlagen\shvi-plugin` angelegt (10.12.2026).
- Messung Tod/Leichen-Treffer, EXPLODE_PED_HEAD bei Spielertreffer auf Leiche.


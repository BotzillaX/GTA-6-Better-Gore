# Recherche: Einschuss-Effekt nur bei jedem 3.–4. Schuss (Lesung, 15.12.2026)

Quelle: `D:\fdg\game_scarlett_master.exe` (Build 1794606036, Basis 0x140000000). Werkzeug wie bisher: Python +
capstone + pefile, Wegwerf-Skripte im Scratch-Ordner (gelöscht). rea nicht benutzt (exe zu groß, wie bisher).
Nur gelesen: kein Spielcode geändert, `src` nicht geändert, Spiel nicht gestartet, nichts gebaut, kein git.
Dazu: `natives.json`, die decompilierten Skripte, das Log `messungen\shvi-v0.22.0-lauf2-60s-20261215.log`, kurze Netz-Suche.

## Soll und Ist

- **Soll:** Jeder Treffer zeigt seinen Effekt (Blut aus der Person, Staub/Funken aus Wand, Boden, Auto).
- **Ist:** Bei schnellen Waffen (Sturmgewehr, MP) kommt der Effekt nur etwa bei jedem dritten oder vierten Schuss.
- **Prämisse geprüft:** „Das Spiel will jeden Treffer zeigen, etwas verschluckt ihn“ ist falsch. Das Spiel hat eine
  eigene Bremse: derselbe Effekt wird nicht noch einmal gestartet, solange in der Nähe ein Eintrag davon „frisch“ ist
  (Effekt-Historie). Die Werte dafür stehen in den Waffen-Effekt-Daten.
- **Eigene Änderung (v0.22.0, 60 s für alle Modell-Partikel):** kann Effekte verdrängen, der Code lässt das zu
  (siehe „Grenzen“). Ob es hier so ist, sagt erst eine Zahl aus dem laufenden Spiel. Offen ist auch: gab es das
  Problem schon vor v0.22.0? Das steht in keinem Log.

## Kurzfassung

| Frage | Ergebnis | Sicherheit |
|---|---|---|
| Wo entsteht der Einschuss-Effekt? | Aufprall-Verteiler 0x140B6EC80 → Start-Prüfung 0x141324F70 → Effekt anlegen und starten 0x141325BF0 | belegt |
| Was drosselt? | (1) Entfernung, (2) **Historie: gleicher Effekt im Umkreis `[Info+0x38]` in den letzten `[Info+0x34]` Sekunden → kein neuer Effekt**, (3) Sicht-Prüfung, (4) Effekt-Speicher voll (512), (5) Warteschlange 16 je Bild | belegt (5: Einreiher nicht gefunden) |
| „Nur jeder n-te Schuss“, Zufall, Sperre je Waffe/Ped? | im gelesenen Weg nicht vorhanden. Keine Zeitabfrage je Waffe, kein Würfel. Die Historie wirkt aber genau so. | belegt (für 0x141324F70 / 0x141325BF0) |
| Kann unsere 60-s-Änderung schuld sein? | **unklar.** Möglich über den Effekt-Speicher (512 Effekte, 1024 Emitter): ein Effekt wird erst frei, wenn alle seine Partikel tot sind. Das Log zeigt aber nur ~23 neue Modell-Partikel je Sekunde aus 4–6 Regeln, also wahrscheinlich wenige Dauer-Effekte. | Mechanik belegt, Wirkung offen |
| Natives / Tunables | keins für die Historie. Ein Native setzt nur die Größe. In den Skripten nichts. | belegt (Suche) |
| Community | kein GTA-VI-Mod, kein Emulator-Issue dazu gefunden | Suche, nicht vollständig |

## Belegt (exe)

### Kette für Wand / Boden / Auto (Waffen-Aufprall)

1. **Kugel-Treffer** 0x142516C90 (trägt den Treffer auch in die Liste für `HAS_BULLET_IMPACTED_IN_AREA` ein:
   0x141F82E00, Zähler 0x147642430).
2. **Aufprall-Verteiler 0x140B6EC80** (ein Treffer-Satz, 0xD0 Bytes: +0 Ort, +0x20 Normale, +0x74 getroffenes Ding,
   +0x70 Schütze, +0x80 Material, +0xC0 „kein Partikel-Effekt“). Aufrufer: Warteschlangen-Leerer 0x140B6B6E0 (läuft
   je Bild aus 0x140B6ABF0), 0x141F82320 (direkt aus dem Kugel-Treffer), 0x140F72450 (zwei Stellen, nach fertiger
   Strahl-Probe), 0x141150770, 0x140A0C400, 0x142E7D760.
   - Schalter am Anfang: 0x145220E10 (zwei Globale müssen 0 sein).
   - Daten holen: 0x14335BCB0 → Partikel-Info nach `[rsp+0x100]`, Decal-Info nach `[rsp+0x108]`.
   - Decal 0x1417762D0: **nicht**, wenn das getroffene Ding eine Person ist (0x140B6F3F9 `cmp byte [r13+0x30],3`).
   - Partikel 0x141324F70: nur wenn Info ≠ 0 und `[Satz+0xC0]` = 0 (0x140B6F5C5–CD).
   - danach 0x141158F30 (zweiter Effekt-Weg über 0x145D54040, auch mit Historie; nicht weiter gelesen).
3. **Start-Prüfung 0x141324F70** (einziger Aufrufer: 0x140B6F6D5). `rbx` = Partikel-Info.
4. **Anlegen und Starten 0x141325BF0** (zwei Aufrufer, beide in 0x141324F70): 0x14108D5B0(Hash) → an Ding/Ort
   hängen (0x144E90590 / 0x144E911F0) → sechs Evolutionen → Start 0x140B6C9D0 → **Historie eintragen**
   0x14108D630(Hash, 0, kein Ding, Ort, Zeit = `[Info+0x34]`) bei 0x141325D89.

Alle Waffen-Aufprall-Effekte laufen durch 3 und 4. Es gibt keinen zweiten Aufrufer.

### Partikel-Info (Feld-Bedeutung aus dem Code, Namen nicht nachrechenbar)

| Feld | Nutzung | Stelle |
|---|---|---|
| +0x00 … +0x14 | Effekt-Hashes; Auswahl in 0x1413258C0 (0 = kein Effekt) | 0x1413250E4 |
| +0x18 | Reichweite | 0x1413250FC |
| +0x1C, +0x40 | Größe (mal Global 0x14A95E674) | 0x1413253DD, 0x1413253FD |
| +0x20 … +0x30 | Schwelle und Evolutions-Werte | 0x14132548A–A4 |
| **+0x34** | **Historie-Zeit** (geht als Zeit in den Eintrag) | 0x141325539 → 0x141325D89 |
| **+0x38** | **Historie-Abstand** für den Effekt selbst | 0x14132511C |
| +0x3C | Historie-Abstand für die Kennung 0xE12570BB am getroffenen Ding | 0x1413255B7 |

Die echten Zahlen stehen nur in den Spieldateien bzw. im laufenden Spiel. Geprüft: Hashes naheliegender Feldnamen
kommen in der exe nicht vor (ein Einzeltreffer lag mitten in Code = Zufall).

### Alle Stellen, die den Effekt verwerfen können

| # | Adresse | Bedingung → kein Effekt | Quelle des Grenzwerts |
|---|---|---|---|
| D1 | 0x140B6EE2F | 0x145220E10 liefert 0 | zwei Globale (Laufzeit) |
| D2 | 0x140B6F5CD | Info fehlt oder `[Satz+0xC0]` ≠ 0 | Daten / Aufrufer |
| D3 | 0x1413250EE | Auswahl liefert Hash 0 | Daten `[Info+0..0x14]` |
| D4 | 0x141325116 | Abstand² zur Kamera ≥ (`[0x14A95E680]` · `[Info+0x18]`)², bei `[arg+0x54]` mal 4,0 (0x145FC6F88) | Daten + Global |
| **D5** | **0x141325143** (`0F 85 4D 01 00 00`) | **0x141325980(Hash, `[arg+0x4D]`, kein Ding, Ort, `[Info+0x38]`) findet einen aktiven Eintrag** | Daten `[Info+0x38]` (Abstand), `[Info+0x34]` (Zeit) |
| D6 | 0x1413251C4 | getroffenes Ding ist Fahrzeug/Person/Objekt und sein Sicht-Bit fehlt | Laufzeit |
| D7 | 0x141325294 | fester Ort liegt außerhalb der Sicht-Pyramide (Rechnung 0x141325217–0x14132528F) | Kamera |
| D8 | 0x1413255E3 → 0x1413256DC | Kennung 0xE12570BB ist an diesem Ding im Umkreis `[Info+0x3C]` noch aktiv **und** das Material ist keins aus der Liste `[[0x14A9B33C0]+0x118…0x170]` | Daten |
| D9 | 0x141325C09 | 0x14108D5B0 liefert 0 (siehe unten) | Speicher / Schalter |

**Effekt anlegen 0x14108D5B0 → 0, wenn:**
- `[[0x14A92DA40]]`-Methode +0x210 liefert 0 (0x14108D5D1);
- Regel nicht gefunden (0x1418AC660) oder `[Regel+0x50]` = −1 (0x14108D60D);
- Partikel-System aus: `[0x14ABBE2E0]`, `[0x147446278]`, `[0x14ABBE2E1]` (0x142983CD0);
- **Effekt-Speicher voll: 0x1407B8090 findet in 8 × 64 = 512 Plätzen keinen freien** (Bit-Feld `[[0x14A92EA20]+0x400]`,
  Platz 0x10A0 Bytes in `[0x14A92EA38]`) → gibt 0 zurück. **Der neue Effekt fällt aus. Es wird nichts Altes getötet.**

**Historie (0x147BBA960 → 256 Einträge je 0x30 Bytes; Schalter `[0x147BBA970]`):**
+0x00 Ort, +0x10 Ding, +0x14 aktiv, +0x18 Hash, +0x1C Unterart, +0x20 Zeit, +0x24 Alter.
- Prüfen 0x141325980: Treffer, wenn aktiv, Hash + Unterart + Ding gleich und Abstand² < Grenze².
- Eintragen 0x14108D630: erster freier Platz; sind alle 256 belegt, wird nichts eingetragen (dann auch keine Bremse).
- Altern 0x14556AB20 (aus 0x1403A9130, je Bild): Alter += `[0x149DD804C]`; Alter > Zeit → Eintrag frei.
- Benutzer: 23 Stellen im Spiel, u. a. 0x141324F70 (Einschuss), 0x140F7A150, 0x1419BC0F0, 0x141158F30.

**Folge für Dauerfeuer (Rechnung, kein Messwert):** Der erste Schuss startet den Effekt und trägt ihn ein. Jeder weitere
Treffer im Umkreis `[Info+0x38]` wird bei D5 verworfen, bis `[Info+0x34]` Sekunden um sind. Bei ~10–15 Schuss je
Sekunde und einer Zeit um 0,25–0,35 s ergibt das genau „jeder dritte bis vierte Schuss“.

### Warteschlangen

- **Aufprall-Warteschlange 0x149DEA5B0:** Obergrenze 16 (0x14334E7B8), Zähler 0x149DEA5B4, Sätze ab 0x149DEA5C0 je
  0xD0 Bytes. Geleert je Bild von 0x140B6B6E0 → 0x140B6EC80. **Der Einreiher ist nicht gefunden** (keine Stelle greift
  direkt auf die Adresse zu). Was bei mehr als 16 je Bild passiert, ist deshalb offen.
- 0x140F72450 arbeitet Strahl-Proben ab: 0x1492AB5C0 (16 Plätze, Einreiher 0x141D5DF80), 0x1492AB520 (8 Plätze,
  Einreiher 0x143384A30), 0x1492AC710. Volle Liste = Auftrag fällt aus (0x143384A6A, 0x141D5DFFC). Die Einreiher
  kommen aus 0x141D5D890 (Radius-Felder, sieht nach Explosion aus) – **nicht** der normale Kugel-Weg.

### Blut aus Personen

- Personen laufen durch denselben Verteiler 0x140B6EC80 (Decal wird für sie ausgelassen, Partikel nicht).
- Im Treffer-Verarbeiter 0x141C06840 (dort sitzt auch die Gore-Entscheidung 0x1426D7BA0) hängt zusätzlich
  0x1419BBEF0 → 0x1419BC0F0: Effekt `[Daten+0xD8]` am getroffenen Ding, nur wenn `[Daten+0xA9]` = 1 und
  `[Daten+0xCC]` ≠ 0; Höchstabstand `[Daten+0xD0]`; **Historie** mit festem Abstand 0,001 (0x3A83126F) und Zeit
  `[Daten+0xD4]`.
- Eine eigene Blut-Funktion mit eigenem Namen ist nicht gefunden.

### Grenzen des Partikel-Systems (für die 60-s-Frage)

| Speicher | Größe | Beleg | voll → |
|---|---|---|---|
| Effekt-Instanzen | 512 (je 0x10A0) | 0x1415E6000 (0x214000 Bytes), 0x1407B8090 | neuer Effekt = 0, fällt aus |
| Emitter-Instanzen Art 0 | 1024 (je 0x590) | 0x14017F570, `[[0x14A92EA28]+0x800]` | Emitter fehlt |
| Emitter-Instanzen Art 1 | 512 (je 0x6100) | 0x14017F570, `[[0x14A92EA30]+0x400]` | Emitter fehlt |
| Partikel | 5952 (je 0xB0) | 0x14577D120 (bekannt) | Anzahl = min(Wunsch, Rest) bei 0x1454A6F87 – neue fallen aus |

**Wann wird ein Effekt frei?** (belegt)
- Emitter-Ende 0x144AD9898–AE: Zustand `[EI+0x70]` = 3 nur, wenn **beide Partikel-Listen leer** sind und der Effekt
  nicht mehr im Zustand 1 ist.
- Effekt-Ende 0x140229490: 0x1455A5B50 fragt je Emitter „Zustand 0 oder 3?“. Erst wenn alle fertig sind und der
  Effekt-Zustand `[+0x2C3]` = 2 ist → 3 → Freigabe 0x140397570 → 0x140397640 (Bit „frei machen“), eingesammelt in
  0x145237680.
- **Also: ein Partikel mit 60 s Leben hält seinen Emitter-Platz und seinen Effekt-Platz 60 s fest.** Getötet wird
  nichts, um Platz zu schaffen.

**Was das Log vom 15.12. (15:24–15:34) sagt:** 4823 Modell-Partikel in rund 4 Minuten, +1407 in der letzten Minute,
gleichmäßig 18–25 je Sekunde, aus 4–6 Regeln, Original-Leben 3,4–8,5 s, alle `gameobject=0`.
- Lebende Modell-Partikel jetzt: etwa 23 · 60 ≈ 1400 statt etwa 23 · 5,5 ≈ 130. Das sind 24 % von 5952.
- Gleichmäßiger Strom aus wenigen Regeln spricht für wenige Dauer-Effekte (Umgebung), nicht für viele Einzel-Effekte.
  Dann bleibt der Effekt-Speicher fast leer. **Das ist eine Deutung, keine Zahl.**

## Vermutung (nicht belegt)

1. [Vermutung, gestützt] Hauptursache ist D5, die Effekt-Historie. Sie ist Spiel-Verhalten und käme dann auch ohne
   unseren Mod. Gestützt durch: einzige Bremse im Weg, die bei gleichem Ort und hoher Feuerrate greift; passt zur Zahl.
2. [Vermutung] Blut bei Kugel-Treffern ist ein normaler Aufprall-Effekt auf dem Material „Fleisch“ und läuft deshalb
   durch dieselbe Bremse. Nicht belegt, weil die Daten hinter 0x14335BCB0 nicht gelesen sind.
3. [Vermutung] Unsere 60 s füllen den Effekt-Speicher **nicht**, weil die Modell-Partikel aus Dauer-Effekten kommen.
   Gegenprobe nötig: wären es Einzel-Effekte (z. B. je Hülse einer), wäre der Speicher nach ~22 s voll, und dann
   fielen auch Mündungsfeuer und Rauch aus, nicht nur Einschüsse.
4. [Vermutung] Die Emitter mit 60-s-Partikeln stoßen an ihre eigene Obergrenze `[EI+0x3B0]` und geben weniger neue
   Partikel aus. Das träfe nur diese Regeln, nicht die Einschüsse.
5. [Vermutung] Kein Emulator-Thema: im gelesenen Weg hängt nichts an Bildrate oder Frame Generation, außer dem
   Altern der Historie mit der Bild-Zeit `[0x149DD804C]`. Welche Uhr das ist, ist nicht gelesen.

## Nicht belegt / offen

- Die echten Werte `[Info+0x34]` / `[Info+0x38]` je Waffen-Gruppe und Material.
- Wie man alle Partikel-Infos aufzählt (Behälter hinter 0x14405B650 / 0x1420AC060 nicht gelesen).
- Einreiher der Aufprall-Warteschlange 0x149DEA5B0 und was bei mehr als 16 je Bild passiert.
- Ob das Problem vor v0.22.0 schon da war.
- Wer das Kontingent `[EI+0x3A8]` setzt.
- Welcher Effekt bei Personen das sichtbare Blut ist.

## Natives, Tunables, Skripte

- `natives.json`: kein Native für Einschuss-Grenzen, Historie oder Effekt-Speicher. Vorhanden sind nur
  `SET_ENTITY_NOWEAPONDECALS`, Decal-Entferner, `SET_PARTICLE_FX_OVERRIDE` / `RESET_PARTICLE_FX_OVERRIDE` (tauscht
  einen Effekt-Namen gegen einen anderen; das Spiel schlägt die Tabelle 0x14A9246F0 in 0x14108D5B0 nach).
- Native 0xF0738B2F5AC37282 (in der Liste als `SET_SKIDMARK_RANGE_SCALE`, „inferred-medium“) ruft 0x143C232C0 und
  schreibt 0x14A95E674. Das ist der Größen-Faktor der Einschuss-Effekte (0x1413253DD, 0x1413253F3). **Der Name in der
  Liste ist nach dem Code falsch.** Für die Drossel nützt es nichts: nur Größe.
- Decompilierte Skripte: keine Treffer für Impact / Blood / Decal / Ptfx als Text.
- `SET_PARTICLE_FX_OVERRIDE` als Ausweg: ein anderer Effekt-Name ändert die Historie nicht (Zeit und Abstand kommen
  aus der Info, nicht aus dem Effekt).

## Community (Suche 15.12.2026, ohne private Daten)

- Kein GTA-VI-Mod und kein bekannter Fix für „Einschuss-Effekt nur alle paar Schüsse“ gefunden.
- Kein Issue dazu bei VIctory / larp / vodka gefunden (allgemeine Websuche; die Issue-Listen selbst nicht gelesen).
- Bei GTA V liegen die Einschuss-Daten in `update.rpf/common/data/effects/weaponfx.dat`; Mods dafür ändern Effekt-Namen
  und Größen, keiner nennt eine Historie-Grenze. Nur als Hinweis:
  https://www.gta5-mods.com/weapons/larger-bullet-hit-particles ,
  https://www.gta5-mods.com/weapons/realistic-weaponfx-better-bullet-hit ,
  https://www.gta5-mods.com/misc/gtav-particle-rework
- Lücke: GitHub-Code-Suche ohne Anmeldung nicht möglich; gta6-mods.fr nicht einzeln durchgesehen.

## Nächster Beleg (eine billige Messung, vor jedem Fix)

**Schritt 0 – eigener Schalter, kostet nichts:** `brocken_partikel_code=0` (oder `brocken_partikel_s=0`), gleicher
Test (Dauerfeuer auf eine Wand, dann auf eine Person). Bleibt „jeder 3.–4. Schuss“ → unsere 60 s sind es nicht.

**Schritt 1 – nur Lesen, keine neue Höhle, eine Log-Zeile je Sekunde** (`messung_einschuss=1`):
- Effekt-Speicher: gesetzte Bits in `[[0x14A92EA20]+0x400 … +0x438]` (von 512).
- Emitter: gesetzte Bits in `[[0x14A92EA28]+0x800 … +0x878]` (von 1024) und `[[0x14A92EA30]+0x400 … +0x438]` (von 512).
- Historie: aktive Einträge in `[0x147BBA960]` (256 × 0x30, aktiv = Byte +0x14) und je neuem Eintrag Hash +0x18,
  Zeit +0x20, Ding ja/nein.

| Ergebnis beim Dauerfeuer | Bedeutung |
|---|---|
| Effekt-Speicher weit unter 512, in der Historie erscheint je sichtbarem Einschuss ein Eintrag mit Zeit T, und T · Feuerrate ≈ 3–4 | Historie (D5) ist die Ursache; T ist der Wert aus den Daten |
| Effekt-Speicher bei 512 oder Emitter bei 1024 | Speicher voll; mit Schritt 0 vergleichen, ob es von unseren 60 s kommt |
| beides nein | Zähler-Höhle nötig: Eingang 0x141324F70 gegen D3 / D4 / D5 / D6–D8 / D9 und Start 0x141325D60 |

Vor dem Lesen die Zeiger auf 0 prüfen und Live-Bytes der Stellen vergleichen (Regel aus v0.16.1).

## Fix-Kandidaten (nichts gebaut; Abwägung entscheidet Kevin)

| # | Was | Wirkung | Preis / Risiko | Rückweg |
|---|---|---|---|---|
| F0 | 60 s nur für Gore-Regeln: `brocken_partikel_nur_gameobject=1` oder Regel-Liste, sonst aus | nimmt die ~1400 Dauer-Partikel wieder weg | keiner, wenn die Brocken-Regeln getroffen werden (im Log waren alle gezählten Regeln `gameobject=0` → vorher prüfen, welche Regel die Brocken sind) | ini zurück |
| F1 | Daten: bei den Partikel-Infos `[Info+0x38]` (Abstand) auf 0 oder `[Info+0x34]` (Zeit) klein setzen, Original merken | jeder Treffer startet seinen Effekt; kein Spielcode geändert | Aufzählung der Infos fehlt noch (erst lesen); mehr Effekte gleichzeitig | Originale zurückschreiben |
| F2 | Code, 6 Bytes [eigene Lösung aus belegten Bausteinen]: 0x141325143 `0F 85 4D 01 00 00` → 6 × `90`. Signatur `C4 C1 78 29 31 C5 FA 11 44 24 20 E8 3F 08 00 00 84 C0 0F 85 4D 01` = 1 Treffer | Historie-Bremse für alle Waffen-Einschüsse aus | **mehr Last:** jeder Schuss belegt einen der 512 Effekt-Plätze und Partikel aus den 5952; bei Dauerfeuer mehrerer Schützen können dann andere Effekte ausfallen, fps können sinken. Trifft alle Waffen, auch NPCs. D8 (Fahrzeug-Kennung) bleibt | 6 Bytes zurück |
| F3 | wie F2, aber als Höhle mit Zahl: nur jeden Eintrag überspringen, der älter als x ms ist (einstellbar) | Mittelweg: z. B. jeder zweite Schuss | Höhle im heißen Weg; mehr Arbeit | Bytes zurück |

Bausteine und Quellen: Sprung-Entfernen per NOP wie bei larp-gore-limit (Abklingzeit-Sprünge,
https://github.com/Jose76Tron/larp-gore-limit/blob/main/src/gore_limit.cpp ); Daten-Weg wie unser A1 (v0.21.0);
Signatur- und Live-Byte-Prüfung wie v0.16.1 / v0.22.0. Einen fertigen fremden Fix für genau diese Stelle gibt es nicht.

Reihenfolge: Schritt 0 → Schritt 1 → dann F0 (wenn Speicher) oder F2 klein testen (wenn Historie). F2 und der
60-s-Schalter zusammen erhöhen die Last doppelt; nicht beides gleichzeitig neu einführen.

## v0.23.0 Messung und Fix F2 (gebaut 15.12.2026, nicht installiert, nicht getestet)

Vor dem Bau offline nachgelesen (capstone):
- **Bits:** gesetzt = belegt. Vergabe sucht das erste 0-Bit (`not` + `tzcnt` + `bts` + `lock cmpxchg`):
  0x1407B80BF–D4 (Effekte, `[[0x14A92EA20]+0x400…0x438]`), 0x14017F622–37 (Emitter Art 0, `+0x800…0x878`),
  0x14017F714–29 (Art 1, `[[0x14A92EA30]+0x400…0x438]`).
- **Historie:** `[0x147BBA960]` ist ein Zeiger auf die Tabelle (nicht die Tabelle selbst). Eintrag: +0x00 Ort (4 float;
  Welt-Ort, wenn kein Ding – der Einschuss-Weg gibt nie ein Ding mit), +0x10 Ding-Kennung (0x1FFFF = keins), +0x14 aktiv,
  +0x15 „hat Ding“, +0x18 Hash, +0x1C Unterart, +0x20 Zeit (float), +0x24 Alter (float). Altern 0x14556AB7C–8B.
- **Partikel-Infos aufzählbar (neu):** 0x1420ABFE0 sucht per Binärsuche 0x140A9EF10 in einer sortierten Liste: Zeiger
  `[0x149E49600]`, Anzahl u16 `[0x149E49608]`, je 16 Bytes {u32 Schlüssel, u64 Info}; gebaut bei 0x141E14145–89.
  (Die Decal-Infos liegen daneben: `[0x149E49618]` / `[0x149E49620]`, 0x1420AC060.)
- **Partikel-Zähler (neu):** zwei Puffer, Tausch je Bild 0x1403A9250; Basis 0x146DCC388: +0 Größe 5952, +0x18 fertiger
  Puffer, +0x1C Puffer in Arbeit, je Puffer +0x20 übernommen, +0x28 Wünsche, +0x30 vergeben (0x144EAD280,
  0x144EBD530; Leser des Spiels 0x1403A90E0).
- **F2:** Sprungziel 0x141325296 = nur Funktions-Ende (xmm6–14 zurück, `ret`), gemeinsam mit D3 und D4. 6 × NOP ist
  richtig; ein unbedingter Sprung wäre falsch (er würde immer ablehnen). Nach der Stelle liest nichts `al` oder die
  Flags. Vorher `0F 85 4D 01 00 00`, nachher `90 90 90 90 90 90`.

Im Mod: 6 Signaturen für die Messung + 1 für F2, je genau 1 Treffer. Log-Zeilen und Ablesen: STAND.md „Testplan
v0.23.0“. Weggelassen: nichts von den vier Punkten; die Historie wird aber nur 1× je Sekunde gelesen (`neu` =
Untergrenze). Ersatz dafür: `doppelt_im_umkreis` und `geschaetzt` (Summe 1/Zeit der aktiven Einträge).

## Nächster Schritt: wer, welche Reihenfolge

1. Kevin: ein Lauf mit `brocken_partikel_code=0` – Ja/Nein „Einschüsse immer noch nur jeder 3.–4.?“
2. Claude: `messung_einschuss=1` bauen (nur Lesen), ein Lauf mit Dauerfeuer auf Wand und Person.
3. Kevin entscheidet nach den Zahlen: F0, F2 oder F3.

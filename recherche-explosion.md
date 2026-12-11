# 11. Lesung: warum eine Leiche mehr als 10 Granaten braucht (11.12.2026)

Quelle: game_scarlett_master.exe (Build 1794606036, Basis 0x140000000, `D:\fdg\game_scarlett_master.exe`,
PE-Zeitstempel per Skript geprüft). Nur gelesen, nichts verändert, Spiel nicht gestartet.

**Werkzeug:** Der Auftrag nannte die rea-MCP-Werkzeuge. `open_binary` gelang, aber Ghidra wurde mit der 120-MB-exe in
330 s (Startgrenze von rea) nicht fertig; die Sitzung hat sich danach selbst geschlossen (`open: false`, kein
Java-Prozess mehr). Die Grenze hochzusetzen hätte eine lange Voll-Analyse mit hoher Last bedeutet (Arbeitszeit,
„keine Last beim Spielen“). Gelesen wurde deshalb wie in Lesung 1–10 mit capstone + pefile (Wegwerf-Skript im
Scratchpad, gelöscht). Adressen sind direkt vergleichbar mit recherche-sperre.md.

Anlass (Kevin 11.12. 15:30, v0.12.0): Soll: 2–3 Granaten auf/neben einer Leiche reißen alle Glieder ab. Ist: mehr als 10.
Einstellungen: gore_explosion=8, explosion_reichweite=3, explosion_chance=2, obergrenze_offen_explosion=1,
explosion_glieder=1, explosion_ganze_glieder=0.

## Kurzfassung

1. Eine Explosion erzeugt je Ped **ein** Schadens-Ereignis, und der Zähler-Weg der Gore-Entscheidung setzt daraus
   **ein** Teil-Bit. Keine Zeitsperre, keine abgebrochene Schleife. Mehrere Teile pro Ereignis kennt das Spiel nur über
   die Glied-Bits H+0xA (0x1426D8B14–0x1426D8B85) – die sind für Explosionen immer 0.
2. Abgetrennt wird immer das **Teilstück** (Modus 0, fest im Code, kein Wurf): 0x1426D8AB6/0x1426D8AB9.
   `explosion_ganze_glieder=1` ändert nur die Knochen-Liste, nicht Modus und nicht die Anzahl.
3. Es gibt eine Abfrage „Teil noch dran?“ je Teil (0x1433A9730, Ende): sind alle Knochen des Teils schon in der
   Abgetrennt-Liste des Peds, wird das Bit verworfen → Explosion verpufft. Unser Zufalls-Wechsel zielt oft auf ein
   schon fehlendes Glied. Rechnung: im Mittel ≈ 20 Explosionen (Mix) bzw. ≈ 10 (`ganze_glieder=1`), bis alle vier
   Glieder am Ansatz ab sind – passt zu „mehr als 10“.
4. 2–3 Granaten gehen nicht mit „ein Teil pro Explosion“ (Minimum 4). Es braucht mehrere Teile pro Explosion →
   Vorschläge A–E unten, Kevin entscheidet.
5. Messzeile `explosion-teile …` (unten) beweist es in einem Lauf.

## Belegt (im Code gesehen)

### Frage 1 – woher „ein Teil pro Explosion pro Ped“ kommt

**Ein Ereignis je Ped und Explosion:**
- 0x142545800(Explosion, …, von, bis): Schleife 0x142545935–0x14254599D über die Trefferliste der Explosion
  (`[Explosion+0x10A0]`, Einträge je 0x40 Byte, Physik-Handle bei +0x20), je Eintrag ein Aufruf 0x142545A40 (0x14254598B,
  einziger Aufrufer).
- 0x142545A40 (0x142545A40–0x142546D72) ruft am Ende **einmal** 0x141206890 (0x142546BD7, einziger Aufrufer) →
  0x141A68D00 (0x1412068F7, einziger Aufrufer).
- 0x141A68D00 baut je Aufruf **einen** Info-Satz (0x141A6C0E7 `0x140ECB270`, 0x141A6C199 `0x14152D830`) und **einen**
  Auftrag (0x141A6C246 `0x141AC9120(info, 0, 0)`). Keine Schleife über Teile/Knochen des Peds.
- Der Ped ist dabei **ein** Physik-Objekt: 0x141A6C01F–0x141A6C02B vergleicht das Handle des Treffers
  (`[Treffer+0x60]`) mit `[[0x1450F21C0(ped)+0x28]+0x10]`.
- Log-Beleg dazu (v0.6.0, STAND.md): je Explosion genau +400 auf Zähler 4 (= ein Zuwachs 100 × Faktor 4), nie +800.

**Ein Teil je Ereignis** (Gore-Entscheidung 0x1426D7BA0, R = rsp+0xE0, Maske R+0x60):
- 0x1426D8AAB–0x1426D8ABC: `lea rcx,[rsp+0xE0]; mov rdx,r12 (Teil); xor r8d,r8d; xor r9d,r9d; call 0x1433A8D00`
  → 0x1433A8D00: `Stück = 0x141A99A80(Teil, 0)`; `0x40` → nichts; sonst `0x145874BB0(R, Stück, 0)` = genau ein Bit.
- Übersprungen, wenn das Teil den Kopf-Tag 0x9F385242 hat (0x1426D8A9B–0x1426D8AA9 → Kopf-Weg 0x1426E0180, setzt Bit 0).
- **Einzige Stelle für weitere Teile im selben Ereignis:** 0x1426D8B14–0x1426D8B85:
  `mov sil,[r15+0xA]` (H+0xA); Bit 1 → `0x141B77B50(R, 3)`, Bit 2 → Stück 6, Bit 4 → Stück 9, Bit 8 → Stück 12.
  Zweige davor: 0x1426D8AFB `0x144E72540(ped)` wahr → Block übersprungen (Bedeutung der Funktion offen: Komponenten-Zeile +5
  vorhanden und Global+0x50 ≠ 0); falsch → Block läuft.
  H+0xA ist bei Explosionen 0 (6. Lesung: Schreiber 0x1426D0AE0 / 0x141F9DFE0 nur für Schadensart 4/5/6, 0x1426D0B3E).
- Danach Masken-Kürzung 0x1426D8B9B–0x1426D8BDD (nur UND, fügt nichts hinzu): 0x1426E0370 wahr → `& …FFFF8007`;
  sonst 0x1426E03D0 (= !0x141700F30) wahr → `& …FFFF924F`; sonst 0x1426E03E0 falsch → `& …FFFFB6DF`, wahr → keine Kürzung.
  Die Masken sind vorzeichen-erweitert: Bits ≥ 15 (ganze Glieder 0xF..0x16) bleiben in allen drei Fällen stehen.
- 0x1426D8CD4 `0x1433A8E00(Objekt, R)`; Rückgabe 0 → 0x1426D954C (nichts passiert, Zähler bleiben).
- Kein Zeit-/Bild-Fenster in diesem Weg (die 500-ms-Sperre Komp+0xA60 gehört nur zum Aufprall-Abriss 0x142D7B1D0).
- 0x1433A8E00 selbst **kann** mehrere Teile: Schleife 0x1433A8FB5–0x1433A93E2 über 24 Teilnummern (Liste 0x1463FA6C0),
  jedes gesetzte Masken-Bit wird einzeln geprüft und angewendet; ein abgelehntes Bit stört die anderen nicht
  (0x1433A90AA `cmove rbx,0` nur für dieses Bit, 0x1433A9408 `or rbx,rsi`).

**Würfel:** 0x1426D8952 `test cl,1` (H+0xC Bit 0) → p = 1,0 (0x1426D8957, Konstante 0x145FC6ED8 = 1,0 geprüft); sonst
0x141ACEE60. Nach dem Abtrennen werden nur die Zähler 0–3 gelöscht (0x1426D8CFB–0x1426D8D32: Bits 0x38 → +0x118,
0x1C0 → +0x11C, 0xE00 → +0x120, 0x7000 → +0x124). Zähler 4 (C+0x128), den Explosionen füllen, wird hier nicht gelöscht.

### Frage 2 – Stück oder ganzes Glied

- Zähler-Weg (Kugeln und Explosionen): `xor r9d,r9d` bei 0x1426D8AB9 → 0x141A99A80 Modus 0 (`test dl,dl` 0x141A99B02)
  → **immer Teilstück 3..14** (bzw. 1 = Kopf, 0x40 = nichts). Kein Wurf, keine Verschiebung (`xor r8d,r8d` 0x1426D8AB6).
- Zum Vergleich: Fahrzeug-Wurf 0x1426D8506 `(R, Teil, 0, 1)` = immer ganzes Glied; Aufprall 0x14382AF4B = 20/80-Wurf.
- `explosion_ganze_glieder=1` (better_gore.cpp Zeile 400/429) tauscht nur die Knochen-Liste (nur Oberschenkel/Oberarm).
  Der Knochen wird bei 0x144BBDA12–0x144BBDA24 zu einem Teil (0x14016A100) und läuft dann durch denselben Modus-0-Weg:
  weiter ein Bit pro Explosion. Darum kein sichtbarer Unterschied in einem kurzen Test.
- Stück-Nummern (6. Lesung, 0x141A99A80): 3/4/5 = linker Arm (Ansatz/Mitte/Ende), 6/7/8 = rechter Arm, 9/10/11 und
  12/13/14 = Beine. Ganze Glieder: 0xF/0x10, 0x11/0x12 (Arme), 0x13/0x14, 0x15/0x16 (Beine).

### Frage 3 – Ablehnungen je Teil, „Teil noch dran?“

Reihenfolge je Masken-Bit r13 in 0x1433A8E00 (Teile 3..0x16, 0x1433A9058ff.):
1. 0x1433A9073 / 0x1433A9079: Sperrbits `[0x144EF6280(id)+0x2E] & 0x40`, `[+0xBA] & 0x40` → Bit verworfen.
2. R+0x6D == 1 (Gore-Entscheidung) → 0x1433A909E `0x1433A9730(Objekt, r13, R+0x68, Ped)`; 0 → Bit verworfen.
3. 0x1433A9730:
   - 0x144ED9FC0(id) falsch oder 0x1450A16E0(id) = 0 → nein.
   - Ped-Tags (Liste aus `[0x1450A16E0(id)+0xC8]`, Schlüssel 0x16B3013E): Stück 9 + Tag 0x32D893FF → nein; Stück 0xC +
     0x2398C46E → nein; 0xA/0xB + 0x4D88DE50; 0xD/0xE + 0x5B065133; 3 + 0xA723F973; 6 + 0x2C577F37; 4/5 + 0xE44451CC;
     7/8 + 0xEE21E2CB; 0xF/0x10 + 0xE44451CC; 0x11/0x12 + 0xEE21E2CB; 0x13/0x14 + 0x4D88DE50; 0x15/0x16 + 0x5B065133.
   - 0x1452DF110([Ped+0x28], id) falsch → nein. Teil-Daten T = 0x140997150(Stück, Ped, R+0x68) = 0 → nein.
     Skelett S = 0x144E258A0(Ped) = 0 → nein.
   - **„Noch dran?“ (0x1433A9A93–0x1433A9B3E):** `[T+0x44]` = Anzahl Knochen des Teils (0 → ja). Eintrag des Peds im
     Gore-Verwalter: `0x140456DE0([Objekt+0x10], u16 [Objekt+0x18], Ped)` (Tabelle mit 0x38-Byte-Einträgen, Schlüssel =
     Ped-Zeiger). Für jeden Knochen `[T+0x48][i]`: im Skelett nicht vorhanden (0x1400746E0 = 0) → nächster; kein
     Ped-Eintrag oder leere Liste (`[Eintrag+0xC]` = 0) → **ja**; Knochen nicht in der Liste `[Eintrag+0x10]` → **ja**;
     Knochen in der Liste → nächster. Schleife ohne Treffer zu Ende → **nein** (0x1433A9B2B–0x1433A9B2F).
     → Ein Teil wird abgelehnt, wenn **alle** seine Knochen schon in der Liste des Peds stehen.
   - Derselbe Eintrag trägt bei +0x28 eine Teile-Maske in denselben Bit-Nummern: `test byte [Eintrag+0x28],3`
     (Kopf-Bits 0/1; 0x140456DAF, 0x1413718D7, 0x1413D80EB), `test qword [Eintrag+0x28], ~0x1248` (alles außer
     Glied-Ansätzen 3/6/9/12; 0x140D0DA94).
4. Erfolg → Bit bleibt; am Ende 0x1433A9632 `0x145CEEFC0(Ped, Maske)` = D+0x180 |= angewendete Bits (10. Lesung).
   D+0x180 selbst wird in 0x1433A8E00 / 0x1433A9730 **nicht** gelesen (bestätigt Lesung 1).

**Wechsel × Teil-Abbildung (Rechnung, kein Code):** Die Liste `kLimbBones` hat 12 Einträge: je 2× l_calf, r_calf,
l_thigh, r_thigh, je 1× l_forearm, r_forearm, l_upperarm, r_upperarm. Granaten liegen Sekunden auseinander, der Wechsel
läuft alle 100 ms → jede Explosion zieht unabhängig. „Nur Rumpf bleibt“ heißt: beide Oberschenkel und beide Oberarme
müssen je einmal gezogen werden (2/12, 2/12, 1/12, 1/12). Erwartungswert (Einschluss-Ausschluss):
36 − 25 + 10,8 − 2 = **19,8 Explosionen**. Mit `explosion_ganze_glieder=1` (6 Einträge: 2/6, 2/6, 1/6, 1/6):
18 − 12,5 + 5,4 − 1 = **9,9**. Bei gleich verteilten vier Gliedern 8,3; bei perfekter Wahl **4** (ein Teil pro Explosion).
Voraussetzung der Rechnung: jede Explosion trennt mit p = 1 genau das gewählte Teil (siehe Vermutungen).

**Zweiter Weg, auf dem der Knochen-Tausch gar nicht wirkt:** 0x141A6C02B `cmp esi,[rax+0x10]` / 0x141A6C02E `jne`:
trifft der Test der Explosion das Physik-Objekt des Peds selbst, wird der echte Treffer-Teil übernommen
(0x141A6C030–0x141A6C08A, `[Treffer+0x60]`/`+0x68` → info+0x1C8, Treffersatz als 7. Argument). Dann ist info+0x1C8 nicht
„kein Teil“, 0x144BBDA05 `jne 0x144BBDA2B` überspringt den skel_root-Ersatz (unser Patch 0x144BBDA14) – abgetrennt wird
das getroffene Teil; ist es Rumpf/Becken, liefert 0x141A99A80 0x40 und nichts geht ab. Zähler-Index ist auch dann 4
(0x141A99690: alles außer Glied/Kopf → 4), die v0.6-Messung kann die beiden Wege also nicht unterscheiden.

## Vermutung (nicht belegt)

- [Vermutung] Die Liste `[Eintrag+0x10]` sind die schon abgetrennten Knochen des Peds. Gestützt durch: Schlüssel = Ped,
  Nachbarfeld +0x28 = Teile-Maske, Abfrage steht in der Teil-Freigabe. Der Schreiber der Liste wurde nicht gelesen.
- [Vermutung] Welche Stück-Nummer ein Knochen ergibt (Oberschenkel → 9/12, Unterschenkel → 10/13 usw.) hängt an den
  Tags der Physik-Teile (Daten, nicht in der exe). Ebenso, ob mit Stück 9 auch der Unterschenkel in die Liste kommt
  (dann wird ein späterer Unterschenkel-Treffer abgelehnt) oder nicht (dann wird er „angewendet“, aber unsichtbar am
  schon abgefallenen Bein). In beiden Fällen ist die Explosion für Kevins Ziel verloren. Die Messung zeigt, welcher Fall.
- [Vermutung] Bei „Granate direkt auf der Leiche“ läuft öfter der zweite Weg (echter Treffer-Teil, meist Rumpf) als bei
  „daneben“ (Kevin v0.7: „daneben geht nun fast sehr gut“). Nicht gemessen.
- [Vermutung] p = 1 ab der zweiten Explosion (Zähler 4 ≥ 100 nach +800). Die Stelle, an der Zähler 4 mit der Schwelle
  verglichen wird, wurde in dieser Lesung nicht neu geprüft (Lesung 2/4).
- [Vermutung] Links/rechts bei den Beinen (9 = links, 12 = rechts) ist nur aus der Symmetrie zu den Armen geschlossen.

## Frage 4 – Vorschläge (Kevin entscheidet)

Mit einem Teil pro Explosion sind 4 Granaten das Minimum. Für 2–3 braucht es mehrere Teile pro Explosion; der einzige
Weg dafür im Spielcode sind die Glied-Bits H+0xA.

| | Stelle | Original | Neu | Erwartete Wirkung | Preis | Rückweg |
|---|---|---|---|---|---|---|
| **A** | keine neue Spielcode-Stelle; Plugin-Logik am vorhandenen Patch 0x144BBDA14 | Zufall aus 12 Knochen alle 100 ms | nur Oberschenkel/Oberarm, und nur ein Glied, dessen Ansatz-Bit (3/6/9/12 bzw. 0xF/0x11/0x13/0x15) in D+0x180 der Leichen im Umkreis **noch fehlt**; Wechsel nach jeder erkannten Explosion statt per Uhr | ≈ 20 → **4** Granaten (eine Leiche) | [eigene Lösung], aber nur aus vorhandenen Bausteinen (`PartsMask`, Knochen-Patch, IS_EXPLOSION_IN_SPHERE). Bei mehreren Leichen gilt ein Knochen für alle. Nie nur ein Unterschenkel/Unterarm. Hilft nicht gegen den „echter Treffer-Teil“-Weg | `explosion_glieder_wahl=zufall` |
| **B** | 0x1426D8B16 (4 Byte, `mov sil,[r15+0xA]`), Signatur `89 F7 41 8A 77 0A 49 89 EC 40 F6 C6 01 74 12` (1 Treffer), Bytes +2 | `41 8A 77 0A` | `40 B6 xx 90` (`mov sil,xx; nop`), xx = Glied-Bits: 0x0F alle vier, 0x03 Arme, 0x0C Beine, 0x05/0x0A je ein Arm + ein Bein | jedes Gore-Ereignis, das den Wurf gewinnt, trennt zusätzlich die Ansätze xx ab (Spielcode 0x1426D8B1D–0x1426D8B85). 0x0F → 1 Granate; 0x05/0x0A im Wechsel (Plugin wählt nach D+0x180) → **2** | **gilt für alle Waffen**: auch ein Pistolen-Treffer, der Gore auslöst, reißt dann diese Glieder ab; die echten Glied-Bits der Kugeln (H+0xA) gehen verloren. 4 Byte Spielcode, Befehl wird ersetzt (gleiche Länge, nicht 4-Byte-ausgerichtet, liegt in einer Cache-Zeile) | Original zurückschreiben, `explosion_mehrere_glieder=0` |
| **B+** | wie B, aber vom Plugin nur „scharf“ geschaltet, solange der Spieler eine Wurf-/Schwerwaffe in der Hand hat oder x s nach einem Wurf (GET_CURRENT_PED_WEAPON / GET_WEAPONTYPE_GROUP / IS_PED_SHOOTING, alle schon im Mod) | wie B | wie B, sonst Original | wie B, Kugeln außerhalb des Fensters unverändert | im Fenster reißen auch Kugeln (auch von NPCs) mehrere Glieder; Haftbomben, die später gezündet werden, nur solange die Waffe gewählt ist; wiederholtes Umschreiben von Spielcode | wie B |
| **C** | Code-Höhle: 0x1426D8B14, 9 Byte `89 F7 41 8A 77 0A 49 89 EC` → `E9 rel32` + 4× `90`; kein Sprung zielt in 0x1426D8B15–0x1426D8B1C (einziger Sprung auf 0x1426D8B14: 0x1426D8B02) | 3 Befehle | Höhle: die 3 Befehle ausführen; `mov ecx,[r14+0x78]; mov edx,[r14+0x7C]; xor r8d,r8d; xor r9d,r9d; call 0x1452F70D0` (Schadensart, genau die Aufruffolge des Spiels bei 0x141700F81–0x141700F92); `cmp eax,7; jne zurück; or sil,[Plugin-Byte]`; `jmp 0x1426D8B1D` | wie B, aber **nur Explosionen** (Schadensart 7); Plugin-Byte nach D+0x180 gewählt → 2–3 Granaten einstellbar | [eigene Lösung] mit Sprung im Spielcode (9 Byte, nicht in einem Schritt schreibbar → Threads anhalten wie MinHook); vor dem Einbau prüfen, dass an der Stelle kein flüchtiges Register (rax, rcx, rdx, r8–r11, xmm0–5) lebt – gelesen: danach werden rcx/rdx neu gesetzt, das Spiel ruft dort selbst 0x141B77B50 | Bytes zurück, Höhle freigeben |
| **D** | kein Spielcode; Plugin zündet nach einer erkannten Explosion nahe einer Leiche 1–2 unsichtbare, lautlose Folge-Explosionen (ADD_EXPLOSION, SDK natives_full.hpp:6902, „corroborated“) je ~150 ms später | – | – | jede Folge-Explosion = ein weiteres Ereignis = ein weiteres Teil → 2 Granaten | [Vermutung]: nicht gelesen, ob eine Skript-Explosion denselben Weg (0x144BBD8D0) nimmt und ob ihre Waffen-Kennung Gore zulässt; Druckwelle/Schaden für alles im Umkreis; Selbst-Auslösung muss gesperrt werden. Erst als Test mit Log-Zeile | Schalter aus |
| **E** | 0x141A6C02E (1 Byte), Signatur `45 31 ED 3B 70 10 75 61 C5 F8 57 C0 C4 C3 79 0C 4C 24 10 07` (1 Treffer), Byte +6 | `75` (`jne`: nur ohne Körper-Treffer „kein Teil“) | `EB` (immer „kein Teil“ → immer unser Knochen) | auch die Granate direkt auf dem Körper trennt das gewählte Glied statt des getroffenen Rumpf-Teils | nur sinnvoll, wenn die Messung „keins trotz vorhandenem Glied“ zeigt. Der Explosions-Info fehlen dann Treffer-Teil und Treffersatz (info+0x230 Bit 0x10, info+0x240) – Folgen für Treffer-Reaktion/Stoß nicht gelesen. Nur Explosionen (0x141A68D00) | Byte zurück |

Nicht empfohlen: 0x1426D8AB9 `45 31 C9` → `41 B1 01` (Modus 1 = ganzes Glied im Zähler-Weg). Ändert nur die Stück-Nummer
(0xF..0x16 statt 3..14), weiter ein Teil pro Explosion, und gilt für alle Waffen.

Reihenfolge nach „kleinste Lösung zuerst“: erst messen (Frage 5), dann A (kein neuer Spielcode, ≈ 20 → 4). Für 2–3
Granaten zusätzlich B+ oder C – das ist eine Abwägung (B+: kein Sprung, aber Kugeln im Fenster betroffen; C: sauber nur
Explosionen, aber Code-Höhle).

## Frage 5 – Messzeile für den nächsten Lauf

Voraussetzung, damit „gewählter Knochen“ stimmt: den Knochen nicht per Uhr wechseln, sondern erst nach einer erkannten
Explosion (oder die Knochen der letzten 500 ms mit Zeit merken). Je Explosion (steigende Flanke
IS_EXPLOSION_IN_SPHERE, wie Zeile 1192ff.) und je Ped/Leiche im Umkreis (z. B. 10 m), 1 s danach:

```
better-gore: explosion-teile ped=<id> tot=<0|1> dist=<m> knochen=<hash> (<name>) teile_vorher=0x<D+0x180>
             teile_nachher=0x<…> neu=0x<…> (stueck <n> | ganzes_glied <n> | keins) zaehler4 <a> -> <b> glied_vorher_dran=<ja|nein>
```

Auswertung per Skript (zählen):
- `neu≠0` → Teil ab; `knochen` ↔ `stueck` liefert nebenbei die Abbildung Knochen → Stück-Nummer.
- `keins`, `zaehler4` unverändert → kein Ereignis (außer Reichweite oder Freigabe davor).
- `keins`, `zaehler4` gestiegen, `glied_vorher_dran=nein` → Explosion zielte auf ein schon fehlendes Glied
  (Erwartung: der häufigste Fall; beweist Frage 3).
- `keins`, `zaehler4` gestiegen, `glied_vorher_dran=ja` → der Knochen-Tausch hat nicht gegriffen (echter Treffer-Teil,
  Kandidat für Patch E) oder ein Ped-Tag / der Wurf hat abgelehnt.
- Summe je Leiche: Anzahl Explosionen bis `teile` alle vier Ansätze enthält.

---

# 12. Lesung / Vorprüfung v0.14 (11.12.2026)

Quelle und Werkzeug wie in der 11. Lesung (capstone + pefile gegen `D:\fdg\game_scarlett_master.exe`, Build 1794606036,
Wegwerf-Skripte im Scratchpad, gelöscht). Nur gelesen. Anlass: Kevin hat „Weg 2“ gewählt (Code-Höhle nur für
Explosionen, Vorschlag C) mit der Bedingung, dass es am Ende funktioniert – also vor dem Bauen prüfen.

Messung v0.13 (16:15–16:22, laut Auftrag; das Log ist seitdem überschrieben): 13 Granaten auf eine Leiche, 6 ohne
Wirkung; abgetrennte Stücke hingen am echten Treffer-Teil, nicht an unserem Knochen. Im noch vorhandenen Log 16:32:
Explosion 1 (lebend, Knochen l_thigh) `neu=0x38`, Verwalter 3 Knochen / Maske 0x38; Explosion 2 (derselbe Ped, tot,
r_thigh) `keins`, zaehler4 800 → 1600; Explosion 3 (andere Leiche, l_upperarm) `neu=0x3000`, Verwalter 4 Knochen.

## Kurzfassung

| Frage | Ergebnis |
|---|---|
| a) Wird 0x1426D8B14 auch in den „keins“-Fällen erreicht? | **Ja (belegt)**, wenn der Wurf gewonnen ist und 0x144E72540(Ped) falsch ist – unabhängig davon, ob das Treffer-Teil ein Stück ergab. Rest siehe a). |
| b) Was tun die Stücke 3/6/9/12? | Sie laufen durch dieselbe Annahme wie jedes Stück (belegt). **Aber: 3/6/9/12 sind Hand/Fuß, nicht der Ansatz** (belegt, Korrektur zur 6./11. Lesung). Vorschlag C wie geschrieben (`or sil`) würde nur Hände und Füße abtrennen. |
| c) „Explosion“ erkennen | Aufruffolge des Spiels 0x141700F81–0x141700F92 mit r14 (belegt gültig an der Stelle). Kein flüchtiges Register lebt dort, kein Stack-Umbau nötig. Kein billigeres belegtes Kennzeichen gefunden. |
| d) Sprungziele / RIP-relativ | Nur 0x1426D8B02 springt auf 0x1426D8B14; kein Sprung in 0x1426D8B15–0x1426D8B1C (ganze .text nach rel32 durchsucht, Funktion nach rel8). Die 9 Byte haben keinen RIP-relativen Teil. |
| Zusatzfund | Hinter dem Block **streicht das Spiel die Ansatz-Stücke 5/8/11/14** für Explosions-Waffen ohne Kennzeichen (`and 0xFFFFB6DF`, 0x1426D8BC6). Passt zu v0.9 und v0.13 (Oberschenkel/Oberarm-Knochen: nichts ging ab). |
| Folge für v0.14 | Höhle bleibt an 0x1426D8B14, verodert aber eine 64-Bit-Maske direkt in R+0x60 (alle drei Stücke je Glied) statt `or sil`; dazu ein 4-Byte-Wert `0xFFFFB6DF → 0xFFFFFFFF` (`explosion_ansatz`). |

## a) Kontrollfluss von der Zähler-Erhöhung bis 0x1426D8B14 (belegt)

Gore-Entscheidung 0x1426D7BA0; r14 = 1. Argument (Waffe: +0x78 Variante, +0x7C Waffe; auch in `[rsp+0x48]`), r15 = H,
r13 = Ped, R = rsp+0xE0 (Maske R+0x60 = `[rsp+0x140]`).

| Adresse | Bedingung | Zweig |
|---|---|---|
| 0x1426D86E0 | `cmp byte [rsp+0x50],0` | 0 → 0x1426D873F → 0x1426D8BE2 (kein Zähler, kein Wurf, Block nie erreicht) |
| 0x1426D8702–0x1426D8718 | Zähler-Index −1 oder Komponente fehlt | Zähler übersprungen, weiter bei 0x1426D87DC |
| 0x1426D875A/0x1426D8761 | – | **Zähler += Zuwachs** (C+0x118+4·Index) |
| 0x1426D87CE–0x1426D87D8 | `Zähler ≥ Schwelle` | H+0xC Bit 0 = 1. Schwelle = Laufzeitwert (0x1477B1670/0x1477B1678, aus 0x14501ACA0), nicht in der exe; [Vermutung] 100 wie in Lesung 2/4 |
| 0x1426D893E–0x1426D894E | 0x14150B400(Waffe) wahr | H+0xC Bit 0 = 1 |
| 0x1426D8952 | H+0xC Bit 0 | 1 → p = 1,0; 0 → p = 0x141ACEE60(…) |
| 0x1426D8998 | `[rsp+0x14E]` (R+0x6E) ≠ 0 | Wurf entfällt, weiter 0x1426D89D2 |
| 0x1426D89AD/0x1426D89B1 | p ≤ 0 | → 0x1426D8B89 (**Block übersprungen**) |
| 0x1426D89B7–0x1426D89CC | p < Wurf (0…1) | → 0x1426D8B89 (**Block übersprungen**); mit p = 1,0 nie |
| 0x1426D8A9B–0x1426D8AA9 | Teil hat Kopf-Tag | Kopf-Weg 0x1426E0180, danach trotzdem 0x1426D8AF2 |
| 0x1426D8ABC | 0x1433A8D00(R, Teil, 0, 0) | Stück 0x40 (Rumpf) → **nichts gesetzt, es geht trotzdem weiter** bei 0x1426D8AC1 |
| 0x1426D8AFB–0x1426D8B02 | 0x144E72540(Ped) | falsch → **0x1426D8B14**; wahr → 0x1426D8B04 (sil = 1, Block übersprungen) |
| 0x1426D8B14–0x1426D8B85 | – | Glied-Bits H+0xA → 0x141B77B50(R, 3/6/9/12) |
| 0x1426D8B9B–0x1426D8BDD | Waffenklasse | Masken-Kürzung, siehe „Zusatzfund“ |
| 0x1426D8CD4/0x1426D8CE0 | 0x1433A8E00 liefert 0 (auch bei leerer Maske: 0x1433A8E91 `cmp [R+0x60],0`) | → 0x1426D954C „verpufft“ – liegt **hinter** dem Block |

Folge: In den „keins“-Fällen der Messung (Ereignis kam an, Zähler 4 stieg, Zähler ≥ 800) ist H+0xC Bit 0 gesetzt, p = 1,0,
der Wurf gewonnen, und der Block wird erreicht – auch wenn das eine Teil Rumpf war (0x40) oder später abgelehnt wird.
Offen bleibt nur 0x144E72540(Ped): `(Id & 0x3E0000) == 0x60000`, Komponenten-Zeile +5 vorhanden **und**
`[[0x14ABBEEE8-Zeiger]+0x50] ≠ 0`. Bedeutung nicht gefunden [Vermutung: Sonderfall, nicht der normale NPC]. Der Zähler
`hoehle_durchlauf` beweist im Spiel, ob der Block läuft.

## b) Was die zusätzlichen Stücke tun – und welche Stücke das sind

**Gleicher Weg (belegt):** 0x141B77B50(R, n) ist nur `or [R+0x60], 1 << n` (5 Befehle). 0x1433A8E00 prüft danach jedes
gesetzte Bit einzeln (Schleife über 24 Nummern, Liste 0x1463FA6C0 = 0…0x17): Sperrbits, dann 0x1433A9730 (R+0x6D = 1),
ein abgelehntes Bit stört die anderen nicht. Am Ende D+0x180 |= angenommene Bits (einziger `or`-Schreiber von D+0x180:
0x145CEEFFF), dann Einreihen der ganzen R (0x14588C5E0, D+0xCC8); der Abarbeiter 0x14582EA00 → 0x141ADBD10 ruft je
Masken-Bit 0x1433A9B50, das je Knochen der Teil-Daten 0x1433AA720(Verwalter, Ped, Knochen, **Stück**) aufruft.
→ Verwalter-Maske = Menge der Stücke, für die 0x1433A9B50 lief. `verwalter_maske=0x38` heißt also: Stücke 3, 4 und 5
wurden **einzeln** angewendet. Eine Stelle, die aus einem Stück die Kind-Stücke macht, gibt es in diesem Weg nicht
(0x142D92C70 schaltet Kind-**Knochen** im Ragdoll, keine Masken-Bits).

**Welche Stücke (belegt, Korrektur):** Nachbearbeitung 0x1426D8D5F–0x1426D9739 liest die angewendete Maske:

| Test | nur dieses Bit | sonst | Knochen |
|---|---|---|---|
| `0x8018`, dann `0x8010` | Bit 3 | Bit 4 / 0xF | A49BBD43 SKEL_L_HAND / 052EA8FA skel_l_forearm |
| `0x200C0`, dann `0x20080` | Bit 6 | Bit 7 / 0x11 | B35ABA83 SKEL_R_HAND / B409B89D skel_r_forearm |
| `0x80600`, dann `0x80400` | Bit 9 | Bit 10 / 0x13 | 3EC3BB37 skel_l_foot (joaat nachgerechnet) / AF6F89C0 skel_l_calf |
| `0x203000` | Bit 12 | Bit 13 / 0x15 | rechtes Bein (gleicher Aufbau) |
| `0x4920` (Bits 5/8/11/14) | – | – | kein Knochen, direkt 0x1426D975C |

→ **3/6/9/12 = Hand/Fuß (Ende), 4/7/10/13 = Unterarm/Unterschenkel, 5/8/11/14 = Stück am Rumpf.** Links: 3–5 Arm,
9–11 Bein; rechts: 6–8, 12–14. Die 6. Lesung hatte „3/6/9/12 = rumpfnah“ nur aus der Reihenfolge geschlossen. Dazu passt
die Waffenklassen-Maske `0xFFFF924F` (normale Waffen dürfen nur 3/6/9/12) und Kevins „Hand ab“ (v0.2 Schuss auf Leiche;
v0.5.2 zwei Granaten: nur eine Hand). Damit auch: H+0xA-Bits fügen Hand/Fuß hinzu, nicht das ganze Glied – `or sil` allein reicht für Kevins Soll nicht.

**Passt die Messung?** `0x38` = Hand + Unterarm + Oberarm eines Arms, `0x7200` = ein Fuß + ein ganzes Bein, `0x3000` =
Fuß + Unterschenkel. Mit „ein Stück je Ereignis“ aus der Gore-Entscheidung ist das nicht erklärbar. Gefunden wurde ein
dritter Weg, der genau solche Mengen erzeugt (belegt, dass es ihn gibt; [Vermutung], dass er hier lief):
0x1455B7C10 würfelt für **jedes** der 13 Stücke (Kopf 1, 3…14) einzeln mit 30 % (0,3 @0x14615AE90) und ruft 0x1433A8E00 –
einmal je Ped (Zustand Komp+0x28C 0 → 1 → 2), angefordert in der Ragdoll-Kollisionsfunktion 0x142D7E370
(0x142D8127D → 0x142D81DF0), abgearbeitet von 0x140793EE0. Das würde erklären: erste Explosion an einem frischen Ped
mehrere Stücke, die zweite `keins`. Dieser Weg hat keine Waffenklassen-Kürzung.

## Zusatzfund: Kürzung der Maske nach Waffenklasse (belegt)

| Adresse | Abfrage | Maske |
|---|---|---|
| 0x1426D8B9B | 0x1426E0370(Waffe, Ped) wahr | `and 0xFFFF8007` – kein Glied-Stück |
| 0x1426D8BAE | 0x1426E03D0 = !0x141700F30 wahr (keine Explosions-Klasse) | `and 0xFFFF924F` – nur 3/6/9/12 |
| 0x1426D8BC1 | 0x1426E03E0 falsch | `and 0xFFFFB6DF` – **ohne 5/8/11/14** |
| | 0x1426E03E0 wahr | keine Kürzung |

0x141700F30 ist wahr bei Schadensart 7, bei einer Gore-Tabelle mit `alle_teile` (GD+0xC) oder einem Ped-Sonderfeld
(C+0x110). 0x1426E03E0 = `test byte [[[W+0x30]+0x10]+0x16E], 0x40` (W = Waffen-Variante, 0x140F177D0 → 0x1452F7100).
Der Wert ist Laufzeit-Datum; v0.14 schreibt ihn je Variante ins Tabellen-Log (`glied_ansatz=0|1`).
[Vermutung, gestützt]: die Granate hat das Kennzeichen nicht – v0.9.0 (nur Oberschenkel/Oberarm: „kein Unterschied“) und
v0.13 (reihum Oberschenkel/Oberarm: unsere Knochen kamen nie an, 6 von 13 ohne Wirkung) passen genau dazu: Stück
11/14/5/8 wird gesetzt und gleich wieder gestrichen, Maske leer, 0x1433A8E00 liefert 0.

## c) Explosion erkennen, Register, Stack (belegt)

- r14 ist an 0x1426D8B14 gültig: gesetzt am Anfang, nur um die Schleife 0x1426D88DA herum umgeladen und bei
  0x1426D8910/0x1426D8931 aus `[rsp+0x48]` zurückgeholt; das Spiel benutzt `[r14+0x78]`/`[r14+0x7C]` direkt danach
  (0x1426D8B90).
- Aufruffolge des Spiels (0x141700F81): `mov ecx,[rsi+0x78]; mov edx,[rsi+0x7C]; xor r8d,r8d; xor r9d,r9d;
  call 0x1452F70D0; cmp eax,7`. 0x1452F70D0 → 0x1452F7100 (Variante suchen) → `[[W+0x10]+0x1C]` – dasselbe Feld, das der
  Mod seit v0.5.2 als „art“ liest. Die ganze 0x141700F30 wäre zu weit (wahr auch für `alle_teile`-Tabellen).
- Zerstört werden rax, rcx, rdx, r8–r11, xmm0–5, Flags. Nichts davon lebt an der Stelle: einziger Zugang ist das `je`
  direkt hinter `call 0x144E72540; test al,al`; dahinter werden rcx/rdx vor jedem Gebrauch neu geladen
  (0x1426D8B23/0x1426D8B2B, 0x1426D8B90ff.), die Flags setzt `test sil,1` neu. rsi/rdi/r12/rbp/r13–r15 sichert die
  aufgerufene Funktion selbst.
- Stack: rsp ist der Rumpf-rsp der Funktion, mit dem das Spiel bei 0x1426D8B30 selbst aufruft (16er-Ausrichtung,
  Schattenbereich frei). Die Höhle braucht kein `sub rsp` und keine Sicherung.
- Billigeres Kennzeichen ohne Aufruf: nicht gefunden. Ein Feld „Explosion“ in H oder im Info-Satz ist nicht belegt.
- Restrisiko: Die Höhle hat keine Unwind-Daten. Löst 0x1452F70D0 eine Ausnahme aus (nur Tabellen-Zugriffe, nicht
  erwartet), kann Windows den Stack nicht abwickeln.

## d) Sprungziele und verschobene Bytes (belegt)

- `89 F7 | 41 8A 77 0A | 49 89 EC`: drei Befehle, nur Register und disp8, nichts RIP-relativ.
- Auf 0x1426D8B14 zielt nur 0x1426D8B02 (`je`). In 0x1426D8B15–0x1426D8B1C zielt nichts: alle `E8`/`E9`/`0F 8x` rel32 der
  ausführbaren Abschnitte und alle Sprünge der Funktion 0x1426D7BA0–0x1426D9E00 geprüft (0 Treffer).
- Signaturen, je genau 1 Treffer: Höhlen-Stelle (48 Byte ab 0x1426D8B00), Kürzung (ab 0x1426D8BB3), Aufruffolge
  (0x141700F81); der Kopf von 0x1452F70D0 wird zusätzlich verglichen.

## Was v0.14 daraus baut

| | Stelle | Original | Neu | Schalter |
|---|---|---|---|---|
| Höhle | 0x1426D8B14, 9 Byte | `89 F7 41 8A 77 0A 49 89 EC` | `E9 rel32` + 4× `90`; Höhle: die 3 Befehle, Zähler, Aufruffolge, bei Art 7 `or [rsp+0x140], Maske`, `jmp 0x1426D8B1D` | `explosion_mehrere_glieder` |
| Kürzung | 0x1426D8BC9, imm32 | `DF B6 FF FF` | `FF FF FF FF` | `explosion_ansatz` |

Spielfigur ausgenommen: vor der Abfrage `cmp r13,[Höhle+0x98]` / `je` zum Rücksprung. r13 = Ped der Entscheidung
(0x1426D8AF2 `mov ebx,[r13+0x9C]` = Ped-Id, dasselbe Objekt wie `shvi::entity_ptr`); das Plugin schreibt den Zeiger der
Spielfigur jede Runde in die Höhle (0 bis zur ersten Runde = niemand ausgenommen). `cmp` ändert nur Flags, kein Register.

`or [rsp+0x140], Maske` ist die eingebaute Form von 0x141B77B50. Maske je Glied: alle drei Stücke (0x38, 0x1C0, 0xE00,
0x7000) – das ist der Zustand, den die Messung nach einem ganz abgetrennten Arm zeigt, und sie wirkt auch dann, wenn die
Kürzung das Ansatz-Stück doch streicht (dann Unterarm + Hand bzw. Unterschenkel + Fuß).

## Vermutung (nicht belegt)

- [Vermutung] 0x144E72540 ist für normale NPCs/Leichen falsch (Bedeutung des Global-Felds +0x50 nicht gelesen).
- [Vermutung] Die Schwelle für Zähler 4 liegt bei 100 (Laufzeitwert).
- [Vermutung] Die Mehrfach-Stücke der Messung stammen aus 0x1455B7C10; wann 0x142D7E370 ihn anfordert (0x143627EF0,
  0x140540A40), ist nicht gelesen.
- [Vermutung] Die Granate hat das Kennzeichen `+0x16E & 0x40` nicht (Startzeile `glied_ansatz=` zeigt es).
- Nicht gelesen: was die Nachbearbeitung ab 0x1426D8D5F mit vier Gliedern auf einmal an Effekten auslöst (sie ist für
  beliebige Masken gebaut, das Spiel selbst setzt über H+0xA bis zu vier Glieder).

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

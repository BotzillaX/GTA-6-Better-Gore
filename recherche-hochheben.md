# Leiche hochheben (Y halten): warum es manchmal nicht geht (10.12.2026)

Quellen:
- **EXE** = game_scarlett_master.exe (Build 1794606036, Basis 0x140000000), gelesen mit capstone + pefile
  (Wegwerf-Skripte, danach gelöscht). Nichts verändert, Spiel nicht gestartet.
- **DEC** = github.com/Kieron-Austin/GTA6-Decompiled-Scripts @ 65fc5aa (18 Free-Roam-Skripte, PS5).
  Nur gelesen, lokale Kopie: D:\VIctory-untrusted\dec-scripts-65fc5aa\repo
- **NDB** = D:\VIctory-build\shvi-core-bfb9a3e\src\nativedb\db\1794606036\natives.json
- **RDR3-Flags** = github.com/Halen84/RDR3-Native-Flags-And-Enums @ 1049e65, CCarryingFlags__Flags/README.md

## Soll / Ist
- Soll: Jede Leiche lässt sich mit Y hochheben.
- Ist: Eine fast ganz zerlegte Leiche nicht, andere Leichen manchmal auch nicht.

## Belegt
1. **Kein Skript entscheidet das.** In den 18 DEC-Skripten gibt es keine allgemeine Hochheben-Logik. Die Skripte setzen
   Trage-Flags nur auf bestimmte Dinge, z. B. prog5_08d17348.c:1772123 TASK_CARRIABLE, danach :1772144
   `_SET_ENTITY_CARRYING_FLAG(..., 8, 1)`, ebenso prog5:1300171, prog5:528318 und prog9_0e8e47d1.c:346369.
   Die Entscheidung fällt also in der EXE.
   Missionsskripte fehlen in DEC; dass dort nichts steht, ist nur für die 18 Skripte bewiesen.
2. **Trage-Flags sind in GTA VI eine Bitmaske.**
   - `_SET_ENTITY_CARRYING_FLAG` 0x30B8EEA2E700CEEF: Handler 0x143C13410 → 0x142083540.
     Aufruf: (Entity, Maske, Wert). Die Funktion geht jedes gesetzte Bit 0..60 durch (`bzhi …,0x3d`) und ruft je Bit
     0x141430800(ent, bit, wert). Gespeichert wird in Komponente+0x140 (u64).
   - `_GET_ENTITY_CARRYING_FLAG` 0x87A9219D7F7F889B: Handler 0x143C09BC0 → 0x143C30AC0. Ergibt „wahr“, wenn alle Bits
     der Maske gesetzt sind.
   - Ein einzelnes Bit liest die Engine mit 0x14530EFF0(ent, bit).
   - Folge: Skriptwert 8 = Bit 3, OP_51(2a) = Bits 1, 3 und 5, 131072 = Bit 17. Die RDR3-Nummern passen also nicht 1:1.
   - `GET_IS_CARRIABLE_ENTITY` 0xBC363069F33018D4 → 0x1444F60D0 liest byte[ent+0xED] Bit 0.
3. **Prüfstelle der Engine: 0x141B479F0** (Ziel = r9, Träger = 5. Argument).
   - Bei jedem Abbruch schreibt sie über 0x145ED2150(Grund, out, slot) einen Grund-Code nach out+0x38+slot*4.
   - Sie wird an 10 Stellen aufgerufen, u. a. aus 0x145D27C40 und 0x141B472D0.
   - Zweige: siehe Tabelle unten.
4. **Die Maske der fehlenden Teile (D+0x180) liest die Prüfstelle nicht direkt.**
   - D+0x180 wird nur in 0x141328020 gelesen (einzige Stelle nach 358 Aufrufen von 0x144DB7B80).
   - 0x141328020 hat 13 Aufrufer: 0x1400C0370, 0x140C76710, 0x1410C8590, 0x141326F10, 0x1414FCAA0, 0x141585EF0,
     0x141634FC0, 0x1419F1EF0, 0x141A99570, 0x1433A8E00, 0x1433AB130, 0x144BBB550, 0x144BBB760.
   - Keiner davon liegt in der Kette 0x141B479F0 / 0x14302EFF0 / 0x14302EDD0 / 0x14149F280.
   - Indirekte Wege sind damit nicht ausgeschlossen.
5. **Die Prüfstelle liest dieselbe Komponente C = 0x144EDA820(Ped) wie die Gore-Schadenszähler (C+0x118).**
   - 0x141B47D0F ruft 0x1453D8250(C,1,0,1). Ergebnis „wahr“, wenn C+0x3C Bit 4 oder Bit 5 gesetzt ist oder C+0x41 Bit 5.
     Dann Abbruch mit Grund **0x1E**.
   - C+0x14 Bit 1 → Abbruch mit Grund **0x1F**; C+0x14 Bit 12 → Abbruch mit Grund **0x22**.
     Diese beiden Prüfungen laufen nur, wenn das Bit 0x08 an Offset +0xE63 (Komponente 0x144FA1860, Ziel) nicht
     gesetzt ist.

### Zweige von 0x141B479F0 (Grund-Code ← Bedingung)
| Grund | Bedingung (Adresse) |
|---|---|
| Rückgabe 0 aus 0x14302EFF0 | Ziel-Trageflag **Bit 6** fehlt → 0x43; Zustandsprüfung 0x141FEFEC0 → 0x14 / 0x1C / 0x7C; dazu 0x25 / 0x4F / 0x46 / 0x6B; keine Trage-Konfiguration (0x14149F280) → **0x70** |
| (Ende, kein Fehler) | Träger-Trageflag Bit 0x3C gesetzt (0x141B47A62) |
| 0xB7 | 0x144DE6230(Ziel) == Träger |
| 0x19 | 0x144EAD4E0(…) wahr (0x141B47AEF) |
| 0xBC | 0x1438CF9F0 wahr (0x141B47B31) |
| 0x24 | 0x141FEFD60(Ziel, …) wahr (0x141B47C10) |
| 0x14 / 0x1C | Ziel tot (Zustand 5/6 laut 0x144E23920, oder D-Zustand laut 0x144DB7B40) bzw. Zustand 3 (0x144EB1320), und 0x144E58940(Ziel) == NULL. Gilt nur, wenn Träger-Bit 0x1D fehlt |
| 0x73 | +0xE63 Bit 0x08 (0x141B47CD4) |
| **0x1E / 0x1F / 0x22** | Komponente C, siehe Punkt 5 |
| 0x2C | (0x141B47D63) |
| 0x82 | Attribut 0x8907318A (0x141B47E32) |
| 0x27 / 0x28 | Zeiger +0x898 / +0x8E8 gesetzt (0x141B47E6A / 0x141B47E7E) |
| 0x88 / 0x98 | nur bei Träger-Art 4 (0x144E72530) |
| 0x65 / 0x66 | Zweig für Ziel-Typ 2 (Objekt) |

Weitere Unterprüfung 0x14302EDD0: Ziel-Trageflag **Bit 3** fehlt → 0x12; byte[ent+0xED] Bit 0 fehlt und 0x141F7D270
ergibt nichts → 0x30; weitere Gründe 7 / 0x2E / 0x49 / 0x27 / 0x28 / 0x8B.

## Vermutung (nicht belegt)
- Die zerlegte Leiche scheitert am wahrscheinlichsten an einem dieser Gründe:
  - 0x1E / 0x1F / 0x22: Zustandsbits der Komponente C, in der auch die Glied-Schadenszähler liegen. Bedeutung der Bits
    unbekannt.
  - 0x70: keine passende Trage-Konfiguration für den zerlegten Körper.
  - 0x14: 0x144E58940 liefert NULL. Das könnte der Ragdoll-/Physik-Zeiger sein, Ped+0x578.
- „Manchmal auch andere Leichen“: eher andere Zweige, z. B. 0x24, 0x27/0x28 oder 0x82.

## Nächster Beleg (vor jedem Fix)
Grund-Code messen: in 0x145ED2150 (ecx = Grund) einen Zähler pro Code loggen. Dann:
1. Kevin hält Y bei einer normalen Leiche.
2. Kevin hält Y bei einer zerlegten Leiche.
3. Den Unterschied im Log ablesen.

Erst danach den passenden Fix wählen. [eigene Lösung]: Es gibt kein fertiges Werkzeug dafür. Gesucht wurde in
D:\gta6-mods, in D:\VIctory-untrusted und im Netz; dort gibt es nur GTA-V-Mods wie „Grab Corpses“ und „Carry Bodies“.

## Fix-Kandidaten
1. **Flags pro Tick setzen** (für tote Peds in der Nähe): `_SET_ENTITY_CARRYING_FLAG(ped, 0x48, 1)`. 0x48 = Bit 3 + Bit 6;
   beide verlangt die Engine (Gründe 0x12 und 0x43). Die Spielskripte setzen Bit 3 selbst auf Leichen (prog5:1772144).
   Wirkt nur, wenn die Leiche an einem Flag scheitert.
   - Risiko gering, Rückweg: Mod aus.
   - Native-Name nur „guide“-Stufe; die Maskenwirkung ist aber im Handler belegt.
2. **1-Wert-Patch am belegten Zweig**, wie bei der Leichensperre.
   - Beispiel für Grund 0x1E: Sprung `jne 0x141B47F14` bei 0x141B47D16 nicht nehmen.
   - Für 0x1F/0x22: Sprünge bei 0x141B47D28 / 0x141B47D32.
   - Nur nach dem Mess-Beleg.
   - Risiko: Trage-Animation an fehlenden Knochen (Verdrehung oder Absturz möglich). Abwägung entscheidet Kevin.

## Lesung 15.12. (nach dem Lauf mit v0.18.0)

Soll: jede Leiche zeigt „Y halten“. Ist: ganze und kopflose Leichen ja; fehlt Fuß, Bein oder Arm, kommt der Hinweis gar
nicht. Der Lauf mit v0.18.0 zeigte für tragbare und nicht tragbare Leichen **gleiche** Werte (C14 = 0, C3C, C41,
Trageflag Bit 3 = 1, Bit 6 = 1, carriable = 0). Damit scheiden aus: 0x1E, 0x1F, 0x22 (Komponente C), 0x12 und 0x43
(Trageflags). Einziger gemessener Unterschied: die Maske der fehlenden Teile D+0x180.
Werkzeug: capstone + pefile auf `game_scarlett_master.exe` (Build 1794606036), nur gelesen. Haben wir das schon? Nein
(v0.18 liest nur Bits). Fertiges Werkzeug? Keins, das den Grund-Code kennt (siehe „Nächster Beleg“ oben).

### Belegt

**1. Die 13 Leser der Masken-Funktion 0x141328020(out, id)** (schreibt D+0x180 nach *out). Keiner liegt über direkte
Aufrufe in der Trage-Prüfung (Aufruf-Baum von 0x141B479F0 und 0x14302EDD0 bis Tiefe 5, 419 Funktionen; virtuelle
Aufrufe sind dabei nicht verfolgt – das schließt einen Weg über eine vtable nicht aus).

| Leser | Was er mit der Maske macht |
|---|---|
| 0x1400C0370 | Maske ≠ 0 → wählt einen float-Faktor |
| 0x140C76710 | `andn Maske,[x+0x1750]`; `test 0x3FF9` → Bit 3 von `[x+0x299]`, `test 0x3F8000` → Bit 4 (Zustands-/Sync-Struktur, Aufrufer 0x140C7590A) |
| 0x1410C8590 | kopiert die Maske nach `[R+0x60]` (12 Aufrufer) |
| 0x141326F10 | Maske ≠ 0 → Bit-Test über 0x141A99A80 |
| 0x1414FCAA0 | nur Bit 0 (Kopf) |
| 0x141585EF0, 0x1419F1EF0 | Bedingung Maske == 0, Hash-Parameter (Ton / Animation) |
| 0x141634FC0 | Bedingung Maske == 0 (9 Aufrufer) |
| 0x141A99570 | `bt` eines Bits aus 0x141A99A80 |
| 0x1433A8E00 | setzt neue Bits, schreibt zurück (0x145CEEFC0) – der Abtrenn-Weg |
| 0x1433AB130 | Maske ≠ 0 → Rücksetzer |
| 0x144BBB550, 0x144BBB760 | reichen die Maske an 0x14352FF90 / 0x14352FB80 weiter |

**2. Der Grund-Schreiber 0x145ED2150(ecx = Grund, rdx = out, r8d = Platz):** Blatt-Funktion ohne Stack-Rahmen, kein
gs:-Befehl, beginnt mit `test rdx,rdx ; je ret` und schreibt `[rdx + Platz*4 + 0x38] = ecx`. Neun Aufrufstellen, kein
Zeiger auf die Funktion in den Daten, kein bedingter Sprung auf ihren Anfang:

| Aufrufstelle | in Funktion |
|---|---|
| 0x141B475A2 | 0x141B472D0 |
| 0x141B47BE9, 0x141B47F8C | 0x141B479F0 (die Prüfung aus dieser Datei) |
| 0x14302EDFC, 0x14302EF0A | 0x14302EDD0 |
| 0x14302F2C3 | 0x14302EFF0 |
| 0x14302F3D8 | 0x14302F3C0 |
| 0x145D27D03 | 0x145D27C40 |
| 0x143045863 (Sprung) | Hülle 0x143045860 (`xor r8d,r8d ; jmp`), ein Aufrufer in 0x143045AF0 |

Zehn Aufrufer von 0x141B479F0: 0x140A0A77B, 0x141673AEB, 0x1416773D0, 0x141B47445, 0x14303FE3F, 0x143043975,
0x1440CE926, 0x144C89783, 0x145903821, 0x145D27CD3. Eine Vorprüfung **vor** 0x141B479F0, die die Maske liest, wurde
nicht gefunden; welcher der zehn Aufrufer den Hinweis auf dem Bildschirm steuert, ist **offen**.

**3. Die offenen Gründe, neu gelesen:**

| Grund | Bedingung | Stelle |
|---|---|---|
| 0x14 | Ziel tot (Zustand 5/6 über 0x144E23920) oder D-Zustand (0x144DB7B40) **und** 0x144E58940(id) == NULL. 0x144E58980 liefert `[Komp+0x898]` bei Flag 0x20, `[Komp+0x8E8]` bei 0x800, sonst `[Komp+0x578]` | 0x141B47C37–5E, 0x141FEFEC0 |
| 0x1C | dasselbe für Zustand 3 | ebenda |
| 0x7C | `[0x144DA6540(id)+0x1008]` Bit 4 fehlt | ebenda |
| 0x73 | `[0x144FA1860(id)+0xE63]` Bit 3 | 0x141B479F0 |
| 0x24 | 0x141FEFD60 (Vergleich nach Art Höhe / Wasser) | 0x141B479F0 |
| 0x30 | Bit `[ent+0xED] & 1` fehlt **und** 0x141F7D270(id, ent, 0) == NULL (Listen-Lauf über 0x144F3E9A0(id)+0x138 / +0x140). Weil `carriable = 0` bei allen Leichen gemessen ist, entscheidet hier allein diese Funktion | 0x14302EE37 |
| 0x27 / 0x28 | 0x14302EF70 / 0x14305DD40 | 0x14302EDD0 |
| 0x2E, 0x49, 7 | 0x14302ED40; 0x141220830; 0x140A0ADE0 == 0 | 0x14302EDD0 |
| 0x70 | 0x14149F280 → 0x1413144C0 (Konfiguration nach Schlüssel aus 0x141314580 / 0x140A0ADE0) liefert NULL | 0x14302EFF0 |
| **0x71 / 0x72 (neu)** | Filter der Konfigurations-Einträge 0x14302F4E0 (über 0x141314E60; Einträge je 0xD0 Bytes, Anzahl `[cfg+0x4F0]`); zurück über 0x14149F280 → 0x14302EFF0 → Schreiber, Platz 0 | 0x14302F4E0 |

**4. Ein Eintrags-Filter, der Komponente C liest (neu):** 0x140AC84E0 → 0x140AC8650(Ziel, Eintrag). Für Figuren:
`C = 0x144EDA820(id)`; wenn `byte [C+0x10] & 8` gesetzt ist und `byte [Eintrag+0xB6] & 1` nicht, wird der Eintrag
verworfen. C ist dieselbe Komponente wie bei den Glied-Zählern. **C+0x10 wurde in v0.18 nicht gemessen.** Wer das Bit
setzt, ist nicht gefunden (nur ein kleiner Setzer 0x143988D10 mit einem Aufrufer ohne erkennbaren Bezug). Weitere
Filter daneben: 0x140AC85E0 → 0x14300CF50 (Hash des Eintrags in der Liste `[0x144F3EFE0(Ziel)+0x28 / +0x30]`) und
0x140AC86D0 (schon vorhandene Anhänge).

### Vermutung (nicht belegt, nichts davon ist gebaut)
- Am ehesten 0x70 / 0x71 / 0x72: für den Körper ohne Glied passt kein Trage-Eintrag. Dazu passt Punkt 4, **wenn**
  `[C+0x10]` Bit 3 „Glied fehlt“ bedeutet – das ist nur aus der Lage in C geraten.
- Oder 0x30: 0x141F7D270 findet für die zerlegte Leiche keinen Listen-Eintrag.
- Oder 0x14: der Zeiger aus 0x144E58940 fehlt nach dem Abtrennen.
- Möglich bleibt auch: die Prüfung läuft für diese Leiche gar nicht (dann zählt `pruefung=` nicht hoch).

### Messung in v0.19.0 (ini `messung_hochheben_grund=1`, nur Zählen)
- Zähl-Höhle am Schreiber **0x145ED2150** (5 Bytes `48 85 D2 74 5B`): Tabelle Zähler[Grund 0..255].
- Zähl-Höhle in der Prüfung **0x141B47A00** (8 Bytes `4C 8B A4 24 B8 00 00 00`): wie oft 0x141B479F0 läuft.
- Zeile höchstens 1× je Sekunde: `hochheben-grund: 0x70=+3 0x14=+1 pruefung=+12 leichen_4m: glied_fehlt=1
  ohne_fehlendes_glied=0 unbekannt=0`; ohne Grund `hochheben-grund: kein_grund pruefung=+N …`.
- Neu in `hochheben-leiche`: `C10=0x.. c10_bit3=ja|nein` (Punkt 4).
- Vorprüfungen der beiden Stellen: Signaturen je genau 1 Treffer; kein Byte 65; kein Sprung des Spiels in die Bytes
  hinter dem ersten; alle neun Aufrufer reservieren ≥ 0x20 Bytes und lesen `[rsp..rsp+0x1F]` selbst nicht (die Höhle
  legt rax / rdx dort ab – Home Space der x64-Aufrufregel von Microsoft). Die echten Höhlen-Bytes liefen auf der CPU
  gegen ein Modell: 3 000 000 Fälle, 0 Abweichungen (siehe CHANGELOG 0.19.0).

Auswertung: steht Kevin an einer Leiche ohne Glied und es kommt ein Grund, der an der ganzen Leiche fehlt → dieser
Grund ist der gesuchte; dann erst den Fix-Kandidaten wählen. Kommt `pruefung=+0` → die Entscheidung fällt vor
0x141B479F0, dort weiterlesen.

## Lesung 15.12. (2) (nach dem Lauf mit v0.19.0, `messungen\shvi-v0.19.0-lauf1-20261215.log`)

Soll: Leiche ohne Unterarm / Unterschenkel zeigt „Y halten“ und lässt sich tragen. Ist: kein Hinweis. Ergebnis dieser
Lesung: **die Entscheidungsstelle ist nicht eindeutig gefunden. Deshalb kein Fix, kein Schalter
`leiche_tragen_trotz_glied`, sondern eine genauere Messung in v0.20.0.**

### Belegt (Log v0.19.0)
- Alle 20 Zeilen `hochheben-leiche`: `C10=0x00 c10_bit3=nein` → der Filter 0x140AC8650 (`[C+0x10]` Bit 3) ist es nicht.
- Grund 0x71 kam um 13:51:18 bei einer Leiche (Zustand 0x401201), die 4 s später getragen wurde → 0x71 ist nicht der
  gesuchte Grund.
- Solange der Hinweis fehlte, wurde **kein** Grund gezählt (die Höhle zählt auch Aufrufe mit rdx = 0).
- `pruefung` lief rund 47 mal je Sekunde neben einer tragbaren Leiche, ab 13:52:15 (zweite Hand ab, 0x49) nur noch
  rund 4 mal je Sekunde, nach 13:52:38 (Unterschenkel ab, 0x403249) rund 27 s lang keine Zeile mehr (höchstens 8 Läufe,
  aus der Bilanz 4853 → 5328 gerechnet).

### Belegt (exe, capstone)
- 0x14302F4E0 ganz gelesen: je Eintrag ruft sie 0x140AC84E0 (falsch → Eintrag raus, 0x14302F77E). Die Kennzeichen-
  Prüfungen (0x144F3F020 / 0x1452FBE00 / 0x1400B2E00 / 0x140C70250) setzen nur Vorzugs-Bytes `[slot+8]` / `[slot+9]`.
  Schleife ab 0x14302F86E über höchstens 6 Figuren (0x14522CFB0) mit 0x1417BB840 nimmt Einträge heraus und zählt
  `[rbp+0x6C]`. Grund 0x72 bei 0x14302FAED, wenn alle herausgenommen wurden; Grund 0x71 bei 0x14302FB01, wenn die
  Ergebnisliste leer ist.
- Teil-Filter von 0x140AC84E0: 0x140AC8600 (Träger), 0x140AC85E0 → 0x14300CF50 (Hash des Eintrags in der Hash-Menge des
  Ziels `[0x144F3EFE0(ziel)+0x28/+0x30]`), 0x140AC85C0 (Hash 0xC1B661A1 und `[eintrag+0xB1] & 8` → 0x141FEFF90 =
  Sitz-Schleife, höchstens 16), 0x140AC8650, 0x140AC86D0 (Kennzeichen-Abfrage), Flag 0x20 → 0x14302FBA0.
  **Keiner davon liest die Masken der fehlenden Teile.**
- Keine Masken-Konstante in .text (gesucht: 0x6DB0, 0x7FF8, Varianten, Komplemente – Treffer nur Größen / Offsets).
- Die 13 Leser des Masken-Lesers 0x141328020: keiner im Trage-Pfad. Die Vorfahren von 0x141B479F0 (2 Ebenen, 53
  Funktionen) erreichen 0x141328020 in Tiefe 3 nicht. Der Abtrenn-Baum 0x1433A8E00 (Tiefe 4, 278 Funktionen) benutzt
  die Kennzeichen-Komponente nicht.
- Woher die Trage-Art einer Figur kommt: 0x1413140E0 → 0x141314150 → Zwischenspeicher 0x14546D520 (`[K+0x890]`, sonst
  `[K+0x888]`, K = Komponente Spalte 0x59), sonst 0x1413141A0: tote Figur (0x144E23920) → 0x140A34EB0(mgr, figur, 1):
  Vorrang 0x140A35100, sonst Kontext (Figur in Platz 0 über 0x144ED0120), Regelsatz 0x140A351D0 (Schlüssel
  0x04868622), 0x140A35080 wählt den Hash: Standard `[regeln+0]`, danach jedes Paar (Hash, Bedingung), dessen
  Bedingung 0x14519FAE0(bedingung, kontext) wahr ist. Der Schlüssel je Träger-Art kommt aus +0x1C / +0x20 / +0x24 /
  +0x28 (0x141314580).

### Vermutung (nicht belegt, nichts davon ist gebaut)
- Die Entscheidung fällt **vor** 0x141B479F0: die Leiche ohne Unterschenkel wird gar nicht mehr geprüft (Kevin hat in
  der Zeit auch geschossen – deshalb nur starke Vermutung).
- Eine Daten-Bedingung in der Regelliste wählt eine andere Trage-Art (oder keine), sobald ein mittleres Glied fehlt.
- Was nach dem Hinweis passieren würde (Griff-Knochen, Trage-Animation bei fehlendem Glied), ist nicht gelesen.

### Messung in v0.20.0 (weiter ini `messung_hochheben_grund=1`, nur Merken)
- Teil 2 der Höhle (0x141B47A00, wie v0.19) merkt je Lauf in einem Ring von 32: r9 = Ziel der Prüfung (0x141B47A24
  `mov r14,r9`), `[rsp+0xB0]` = Träger (5. Argument, 0x141B47A08), `[rsp+0x88]` = Rücksprung-Adresse (8 push +
  `sub rsp,0x48`) = welcher Aufrufer.
- Neu Teil 3 bei 0x140A34F96 (7 Bytes `44 8B 07 48 8B 4E 08` = `mov r8d,[rdi]` ; `mov rcx,[rsi+8]` → `jmp` + 2 `nop`):
  merkt Figur `[rbx+0x20]` und gewählten Hash r8d in einem Ring von 16. Signatur `48 89 DA 49 89 C0 48 89 F9 E8 ?? ??
  ?? ?? 0F B7 56 10 44 8B 07 48 8B 4E 08 E8 ?? ?? ?? ?? 90 48 81 C4 38 01 00 00`: 1 Treffer (0x140A34F84), kein 0x65.
  Kein Sprung des Spiels in 0x140A34F97–9C und keiner in 0x141B47A01–07. rax ist frei (0x1400FF260 schreibt rax bei
  0x1400FF269 vor dem Lesen).
- Die echten Höhlen-Bytes liefen auf der CPU (Wegwerf-Programm): Teil 2 70 Läufe, Teil 3 40 Läufe, 0 Abweichungen
  (Ring-Platz, Werte, r12, rsp, Nachbar-Ring und Grund-Tabelle unberührt).
- Auswertung: `hochheben-ziel: leiche … pruefung_lief=nein` an der Leiche ohne Glied und `=ja` an der ganzen → die
  Auswahl davor ist die Stelle (dann die Aufrufer aus `hochheben-ring` lesen). `trage_art=` anders als an der ganzen
  Leiche oder `keine_probe` → die Regelliste ist die Stelle.

## Lesung 15.12. (3) (nach dem Lauf mit v0.20.0, `messungen\shvi-v0.20.0-lauf1-20261215.log`)

Soll: Leiche ohne Unterarm / Unterschenkel zeigt „Y halten“. Ist: kein Hinweis, und die Prüfung 0x141B479F0 läuft für
sie nicht mehr. Ergebnis dieser Lesung: **die Entscheidungsstelle ist in der exe gefunden (0x140D0DA94), sie liegt vor
der Prüfung. Im laufenden Spiel ist sie noch nicht gezählt.** Nichts gebaut, nichts verändert.
Werkzeug: capstone + pefile, eigene Verweis-Liste (alle `call`/`jmp rel32`, .pdata-Grenzen, rip-Verweise) als
Wegwerf-Skripte, danach gelöscht. rea (Ghidra) wurde versucht: der Import der 120-MB-exe lief in das Zeitlimit von
330 s und wurde wieder geschlossen – kein Ergebnis von dort.

### Belegt (exe)

**1. Die v0.20-Messung hatte Ziel und Träger vertauscht.** Kopf von 0x141B479F0: 8 × push + `sub rsp,0x48`, also
Rücksprung `[rsp+0x88]`, 5. Argument `[rsp+0xB0]` – die Leseorte der Höhle stimmen. Aber die Rollen sind andersherum als
in dieser Datei bisher angenommen: Aufrufer 0x141B472D0(rcx = Träger, rdx = Getragenes, r8 = Trage-Art, r9 = Grund-Feld)
ruft bei 0x141B47445 mit `r9 = rdi` (**Träger**) und `[rsp+0x20] = rbx` (**Getragenes**, 5. Argument). Beweis für die
Rollen: 0x141B47311 holt die Trage-Art mit 0x1413140E0(rbx) – das ist die Funktion, an der Teil 3 der Messung die
Leichen gesehen hat; 0x141B473D7 ruft 0x140A0ADE0(rdi) (Träger-Art). Beide Werte sind Entity-Zeiger (`[x+0x30]` Art,
`[x+0x9C]` Kennung), keine Handles. Der Mod verglich `r9` mit der Leiche und das 5. Argument mit dem Spieler – das
konnte nie treffen. „traeger_ist_spieler=nein“ und „pruefung_lief=nein“ aus v0.20 sagen deshalb **nichts**. Auch die
Worte „Ziel“ / „Träger“ in der Zweig-Tabelle oben sind an diesen Stellen zu tauschen (r14 = r9 = Träger).

**2. Der Weg zum Hinweis (Kandidaten-Weg).**
- 0x14191FEB0(Objekt, Kontext) ist die Auswertung eines Interaktions-Angebots: Ziel = 0x144FA45A0(Objekt), Definition
  = `[Objekt+0xA28]`, Art = `[Objekt+0x988]`. Sie hat mehrere Zwischenspeicher mit **250 ms** (`cmp eax,0xFA` bei
  0x14191FF8D, 0x141920065, 0x1419202E5). Das passt zum Log: 4 Läufe der Prüfung je Sekunde und tragbarer Leiche
  (8–12 bei zwei ganzen Leichen, 4 am Ende mit einer ganzen und einer zerlegten). Rund 47 je Sekunde gibt es nur,
  während getragen / aufgehoben wird (Aufrufer +0x5D27CD8 und die Aufgaben-Zustände in 0x141672D50).
- Reihenfolge in 0x14191FEB0, jede Stufe liefert 1 = gut oder eine Ablehnungs-Nummer:
  0x141549360 → virtuell `[vt+0x570]` → 0x142FF53F0 → **0x142FF6AA0** → 0x142FF93B0 → 0x142FF9540 → 0x142FF3AA0 →
  0x141BC8E40 (Art 2 → 0x141BC8FC0 → 0x141B472D0 → 0x141B479F0, Rücksprung +0x1B4744A wie gemessen).
- Nach jeder Ablehnung fragt 0x142FF6570(Nummer, Definition), ob sie „weich“ ist. Für 0x4C ist die Antwort immer nein
  (Sprungtabelle 0x1467548EC, Eintrag 0x4C → 0x142FF6610 = `xor eax,eax`), auch 0x142FF6710 sagt nein. Dann springt
  0x14191FEB0 sofort raus (0x141920199 → 0x142FFA420). Die Stufe 0x141BC8E40 und damit 0x141B479F0 läuft nicht mehr,
  und es wird kein Grund über 0x145ED2150 geschrieben (anderes Nummern-System). Genau das zeigen v0.19 und v0.20.

**3. Die Entscheidungsstelle: 0x140D0D810(Definition, Ziel), aufgerufen bei 0x142FF7B27 in 0x142FF6AA0.**
Zweig für Figuren, wenn in den Kennzeichen `[Definition+0x8C]` Bit 11 gesetzt ist (0x140D0D97D `bt ebp,0xB`):

```
140D0DA54  48 8B 05 2D 93 E4 09      mov  rax,[0x14AB56D88]        ; Verwalter der fehlenden Stücke
140D0DA5B  0F B7 50 18               movzx edx,word [rax+0x18]     ; Anzahl Einträge
140D0DA5F  49 89 F0                  mov  r8,rsi                   ; Ziel (Leiche)
140D0DA62  48 8B 48 10               mov  rcx,[rax+0x10]           ; Einträge (je 0x38)
140D0DA66  E8 75 93 74 FF            call 0x140456DE0              ; Eintrag der Leiche suchen
140D0DA6B  48 85 C0 / 0F 84 ..       kein Eintrag -> weiter (gut)
140D0DA94  48 F7 40 28 B7 ED FF FF   test qword [Eintrag+0x28],0xFFFFFFFFFFFFEDB7
140D0DA9C  BB 4C 00 00 00            mov  ebx,0x4C
140D0DAA1  0F 85 2B FE FF FF         jne  0x140D0D8D2              ; -> Ablehnung 0x4C
```

`[Eintrag+0x28]` ist die Stück-Maske des Verwalters (Bit = Stück-Nummer, gesetzt bei 0x1433AA8E5, siehe
recherche-liegenbleiben.md). Die Konstante ist das Gegenteil von **0x1249 = Bits 0, 3, 6, 9, 12 = Kopf, linke Hand,
rechte Hand, linker Fuß, rechter Fuß**. Also: fehlt irgendein anderes Stück (4, 5, 7, 8, 10, 11, 13, 14), kommt
Ablehnung 0x4C. Das ist genau Kevins Beobachtung. Die Konstante 0xFFFFEDB7 kommt als Befehls-Wert in ganz .text nur
hier vor (gesucht: `B7 ED FF FF`, 7 Byte-Treffer, die anderen 6 sind Sprung-/Aufruf-Abstände). Die Lesung (2) hatte
nur nach 0x6DB0 / 0x7FF8 gesucht und den Verwalter nicht als Quelle geprüft – deshalb nicht gefunden.
Die Bruch-Bits 0xF..0x16 aus D+0x180 stehen nicht in dieser Maske des Verwalters (die Leiche mit 0x401201 wurde
getragen) – das folgt aus den Logs, nicht aus dem Code.

Die 7 Aufrufer von 0x140D0D810: 0x140D0C456, 0x142F7DBD1 / DC24 / DC78 / DCC8 (0x142F7C7C0), 0x142FF7B27, 0x1440BBDCF.

**4. Nachbar-Zweige derselben Funktion (gleiche Kennzeichen `[Definition+0x8C]`), die danach greifen könnten:**

| Bit | Ablehnung | Bedingung | Stelle |
|---|---|---|---|
| 9 | 0x4A | 0x140329F40(Ziel, 0xF2098553) wahr | 0x140D0DB78 |
| 10 | 0x4B | `[[D+0x20]+0x27]` ≠ 0 (0x141FC7C60) oder `[D+0x540]` > 0 | 0x140D0DB97 |
| 11 | **0x4C** | Stück-Maske des Verwalters hat ein Bit außer 0, 3, 6, 9, 12 | 0x140D0DA94 |
| 12 | 0x4D | `[D+0x4DC] & 7` == 0 (3-Bit-Stufe der Figur, auch in 0x1412903E0 → Ablehnung 0xA in 0x141BC8FC0) | 0x140D0D9A5 |
| 14 | 0x4F | `[0x144FA1860(Ziel)+0xE40]` Bit 15 oder `[+0xE50]` Bit 1 | 0x140D0DB33 |
| 0 | 0x87 | 0x14142F3C0(Ziel) falsch | 0x140D0DB13 |

D = 0x144DB7B80(Kennung), dieselbe Komponente wie bei D+0x180.

### Vermutung (nicht belegt)
- Dass die Definition des Leichen-Hochhebens Bit 11 gesetzt hat, steht in Spieldaten und ist offline nicht lesbar. Es
  folgt nur daraus, dass Verhalten und Maske genau passen.
- Dass 0x14191FEB0 der einzige Weg zum Hinweis ist. Andere Aufrufer von 0x141B472D0 (0x141BED600, 0x142FBBF10,
  0x142FBC080, 0x14305B820, 0x144421870, 0x144BEEF50, 0x144BEF070) sind nicht als Hinweis-Weg ausgeschlossen.
- Was nach dem Hinweis passiert: Griffpunkte und Trage-Animation bei fehlendem Unterarm / Unterschenkel sind **nicht
  gelesen**. Die Knochen bleiben im Skelett (nur ausgeblendet, siehe recherche-liegenbleiben.md) – ein Absturz ist
  deshalb eher nicht zu erwarten, verdrehte Stümpfe oder ein Griff ins Leere sind möglich. Die Sperre im Spiel ist
  vermutlich genau deshalb eingebaut.

### Nächster Beleg (eine Messung, ohne neue Höhle)
Der Mod liest den Verwalter schon (`Keeper()` / `KeeperInfo`). In der Zeile `hochheben-leiche` zusätzlich ausgeben:
`verwalter_maske=0x…` und `sperre_4C = (Maske & ~0x1249) != 0`. Erwartung: `sperre_4C=ja` genau bei den Leichen ohne
Hinweis, `nein` bei allen mit Hinweis (auch ohne Kopf / Hand / Fuß). Dazu die v0.20-Ring-Auswertung richtig herum:
Leiche = 5. Argument (`[rsp+0xB0]`), Spieler = r9. Dann muss `pruefung_lief=ja` bei tragbaren Leichen kommen.

### Fix-Kandidat (erst nach Kevins Entscheidung, hinter einem Schalter) [eigene Lösung]
Fertige Lösung gesucht: keine (wie oben, nur GTA-V-Mods). Baustein: 1-Wert-Patch mit gleicher Befehlslänge, wie bei
der Leichensperre (recherche-sperre.md) und in v0.17.
- **A (kleinster Eingriff):** die 4 Bytes bei **0x140D0DA98** `B7 ED FF FF` → `00 00 00 00`. Der Befehl bleibt gleich
  lang, die Ablehnung 0x4C kommt nie mehr. Signatur davor: `48 F7 40 28 B7 ED FF FF BB 4C 00 00 00 0F 85`.
- **B (enger):** statt 0 den Wert `20 49 00 00` (0x4920 = Stücke 5, 8, 11, 14): Unterarm / Unterschenkel erlaubt,
  ganz abgetrennter Arm / ganzes Bein bleibt gesperrt.
- Preis / Risiko: gilt für **alle** Interaktionen mit Bit 11 (alle 7 Aufrufer), nicht nur fürs Tragen; die
  Trage-Animation ohne die Knochen ist ungeprüft (Bild-Fehler möglich); danach können 0x4B / 0x4D oder die Prüfung
  0x141B479F0 selbst ablehnen. Rückweg: Schalter aus, Bytes zurück.

## v0.21.0 gebaut (15.12.2026, nicht installiert, nicht getestet)

- Fix-Kandidat A / B als Schalter `leiche_tragen_trotz_glied` (1 = A, 2 = B, 0 = Original; Standard 1). Stelle
  0x140D0DA98, Signatur 1 Treffer, vorher / nachher mit capstone dekodiert (gleiche Länge, nur der Vergleichswert).
- **Berichtigung zur Maske:** 0xFFFFEDB7 ist ~0x1248, nicht ~0x1249 (capstone schreibt `-0x1249`, und −x = ~x + 1).
  Frei sind im Original nur die Stücke 3, 6, 9, 12; Bit 0 sperrt mit. Kandidat B ist deshalb `27 C9 FF FF`
  (0xFFFFC927 = Original ohne die Bits 4, 7, 10, 13), nicht `20 49 00 00`. Offen: warum die Leiche ohne Kopf tragbar
  ist ([Vermutung] der Kopf setzt Bit 0 der Verwalter-Maske nicht).
- „Nächster Beleg“ ist eingebaut: `hochheben-leiche … verwalter_maske=0x… sperre_4C=… sperre_nach_patch=…`.
  Ring-Auswertung richtig herum (Leiche = 5. Argument, Träger = r9); die Mess-Höhlen sind im Standard aus
  (`messung_hochheben_grund=0`). Testplan: STAND.md „Testplan v0.21.0“.

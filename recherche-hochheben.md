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

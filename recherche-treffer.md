# Lesung: Treffer zählen je Waffe und Körperteil – Zähler, Schwelle, Kürzung, Bruch, Kopf (15.12.2026)

Quelle: `<Spielordner>\game_scarlett_master.exe` (Build 1794606036 per Skript aus dem PE-Kopf gelesen,
Basis 0x140000000). Werkzeug wie in den früheren Lesungen: Python + capstone + pefile, Wegwerf-Skripte im Scratchpad
(gelöscht). Nur gelesen: kein Spielcode geändert, `src` nicht geändert, Spiel nicht gestartet, nichts installiert.
Neue Datei daneben: `waffenliste.tsv` (Frage 7).

Anlass (v0.17): jede Waffe soll je Körperteil nach einer festen Trefferzahl das Glied abtrennen (Schrot ~4× Unterschenkel,
Pistole ~20× Bein, Pistole 2–3× Kopf, Schrot 1× Kopf), bei halber Zahl „offener Bruch“.

## Soll / Ist / Prämisse

- **Soll:** Die Trefferzahl entscheidet. Halbe Zahl → Bruch am getroffenen Glied, volle Zahl → Glied ab; Kopf eigene Zahl.
- **Ist (belegt):** Der Zähler entscheidet im Spiel nur, ob der Wurf sicher gewonnen ist (p = 1,0). Was abgeht, ist das
  getroffene Stück – und die Kürzung streicht danach je nach Waffe Stücke wieder aus der Maske. Der Zähler wird nur
  zurückgesetzt, wenn wirklich ein Stück angenommen wurde.
- **Prämisse geprüft:** „Die Schwelle trennt ab“ ist falsch. Sie schaltet nur den Zufall aus. Die Stelle, an der
  „Zahl erreicht → Glied ab / Bruch“ entschieden werden kann, ist die Kürzung bei 0x1426D8BD1, nicht der Zähler.

## Kurzfassung

| Frage | Ergebnis |
|---|---|
| 1 Zähler | belegt: 7 Zähler (int32) je **Ped**, C+0x118 + 4·i, i je **Glied**, nicht je Stück: 0 linker Arm, 1 rechter Arm, 2 linkes Bein, 3 rechtes Bein, 4 Rest, 5 Tag 0x53B8144E, 6 Kopf. Zuwachs = ein Wert je Waffen-Tabelle und Entfernungs-Stufe, **nicht** je Körperteil. Schwelle: zwei int32 (0x1477B1670 für i = 5/6, 0x1477B1678 für 0–4), Standard 100, zur Laufzeit les- und schreibbar. Rücksetzen nur Index 0–3 und nur nach angenommenem Stück 3..14; ein Bruch setzt nicht zurück. |
| 2 Wer setzt Bit 0 | belegt: drei Setzer von H+0xC Bit 0. `0x14150B400` prüft das Waffen-Kennzeichen `[[[W+0x30]+0x10]+0x16E] & 0x08` – kein Schrot-Test im Code, ein Laufzeit-Bit je Variante. Eine Höhle an der Kürzung kann „Zähler ≥ Grenze“ selbst prüfen: C liegt in `[rsp+0xD0]`, die ungekürzte Maske in `[rsp+0x140]`. |
| 3 Kürzung | belegt: beste Stelle **0x1426D8BD1** (`48 8D 8C 24 E0 00 00 00`, 8 Byte, kein RIP-relativ, kein gs:, kein Sprungziel in +1..+7). Dort laufen alle Kürzungen zusammen, rdx = Kürzungs-Maske. Frei: rax, rcx, r8–r11, xmm0–5, Flags. Signatur mit genau 1 Treffer vorhanden. Der Weg über die zwei vorhandenen Höhlen geht, ist aber nicht kleiner und hat Lücken. |
| 4 Bruch | belegt: Bruch-Stück = 0xF + 2·i (Glied allgemein) oder 0x10 + 2·i (Unterarm/Unterschenkel getroffen). Setzen = `or [rsp+0x140], 1 << n`; Bits ≥ 15 überstehen jede Kürzung. Ein Bruch trägt keinen Knochen in die Abgetrennt-Liste ein (Log 14.12., ein Fall) → sperrt den späteren Abriss dort nicht. |
| 5 Kopf | belegt: zwei Wege. (a) Gore-Entscheidung: Wurf gewonnen + Kopf-Teil → Bit 0, keine Kürzung; sicher ab Zähler 6 ≥ `[0x1477B1670]`. (b) eigener Weg 0x141E47340: Kennzeichen 0x08 → sofort, sonst Wurf mit Chance **GD+0x10** je Tabelle. Beides sind Daten, kein Code nötig. |
| 6 Schrot | **offen** (offline nicht entscheidbar). Messung mit vorhandenem LimbLab, siehe unten. |
| 7 Waffenliste | Im Log stehen **keine** `waffe`-/`tabelle`-Zeilen (`tabellen_log=0`). Ersatzliste geschrieben (117 Waffen: Hash, Name, Kategorie); Tabellenwerte offen bis zu einem Start mit `tabellen_log=1`. |
| 8 Abklingzeiten (fremd) | Die genannten Sprünge stehen an den Adressen, gehören aber zu einem anderen System (0x144AE81A0 → 0x144AEB4A0). Kein direkter Aufruf zum Gore-Weg bis Tiefe 4. In den Funktionen des Gore-Wegs gibt es keine Zeitabfrage. `R+0x6E` bei 0x1433A8EDD: belegt. |

## Register und Stack in 0x1426D7BA0 (belegt, gilt für alle Fragen)

Funktion 0x1426D7BA0 bis 0x1426D9D88. Argumente: rcx = E, rdx = Ped, r8 = H, r9 = Flag-Satz, `[rsp+0x2B0]` float,
`[rsp+0x2B8]` float, `[rsp+0x2C0]` Zeiger Position, `[rsp+0x2C8]` Teil-Handle, `[rsp+0x2D0]` Info.

| Ort | Inhalt |
|---|---|
| r14, `[rsp+0x48]` | E (Waffe: +0x78 Variante, +0x7C Waffe) |
| r15, `[rsp+0x70]` | H (Treffer-Satz; +0xC Bit 0 = „sicher“, +0xA Glied-Bits, +0x48 Treffer-Teil) |
| r13, `[rsp+0x58]` | Ped |
| r12, `[rsp+0x60]` | Flag-Satz |
| rbp | Info (9. Argument) |
| `[rsp+0xC8]` | Angreifer |
| `[rsp+0xD0]` | C = 0x144EDA820(Ped-Id), Zähler-Komponente (kann 0 sein) |
| `[rsp+0xE0]` = R, `[rsp+0x140]` = R+0x60 | Anfrage, Stück-Maske |
| `[rsp+0x14E]` = R+0x6E | (H+9 Bit 3) & H+0xD (0x1426D7D98–DA6); ≠ 0 → Wurf entfällt |
| `[rsp+0x50]` | Zähler erlaubt = !0x144E52850(Id) && !0x144E725B0(Id) (0x1426D7FB5–D2); im Regelbaum-Zweig später neu belegt |
| xmm6 | 5. Argument = E+0x40 (Entfernung) |

## Frage 1 – Zähler

**Ablauf (belegt):**

```
1426D86E5  Zähler nicht erlaubt ([rsp+0x50] = 0) -> 0x1426D873F -> jmp 0x1426D8BE2   (kein Zähler, kein Wurf, keine Kürzung)
1426D86FD  call 0x141A99690([r15+0x48])                -> ebx = Index (-1 = keiner)
1426D871E  ecx = [r14+0x78], edx = [r14+0x7C] ; call 0x1452F7100     -> W (Variante)
1426D872E  W = 0 -> 0x1426D874E  xor eax,eax                          (Zuwachs 0)
           sonst rcx = [W+0x68], xmm1 = xmm6 ; call 0x1417AB9F0       -> eax = Zuwachs
1426D875A  03 84 8A 18 01 00 00   add eax,[rdx+rcx*4+0x118]          (rdx = C, rcx = Index)
1426D8761  89 84 8A 18 01 00 00   mov [rdx+rcx*4+0x118],eax
           ... einmalige Schwellen-Init mit zwei gs:-Befehlen (0x1426D876E, 0x1426D8793) – keine Patch-Stelle
1426D87B2  add ebx,-5 ; lea rcx,[0x1477B1670] ; lea rdx,[0x1477B1678] ; cmp ebx,2 ; cmovb rdx,rcx
           mov cl,[r15+0xC] ; cmp eax,[rdx] ; setae al ; and cl,0xFE ; or cl,al ; mov [r15+0xC],cl      (bis 0x1426D87D8)
```

Signatur der Addition `03 84 8A 18 01 00 00`: 1 Treffer (0x1426D875A).

**Index = Glied, nicht Stück (belegt):** 0x141A99690 fragt die Tags des Treffer-Teils H+0x48 ab: 0xB5739701 → 2,
0x158F9456 → 3, 0x5EF1D1A8 → 0, 0x989C16D2 → 1, 0x53B8144E → 5, sonst `lea ebx,[rax+rax+4]` (0x141A99A4E) mit Tag
0x9F385242 → 6 (Kopf) bzw. 4. Teil ungültig → −1.
Zuordnung zu den Stücken über das Rücksetzen (0x1426D8CFB–0x1426D8D32, belegt): Maske & 0x38 (Stücke 3–5) → C+0x118
(Index 0), & 0x1C0 (6–8) → C+0x11C (1), & 0xE00 (9–11) → C+0x120 (2), & 0x7000 (12–14) → C+0x124 (3).

| Index | Glied | Tag | Schwelle |
|---|---|---|---|
| 0 | linker Arm (Stücke 3–5 zusammen) | 0x5EF1D1A8 | 0x1477B1678 |
| 1 | rechter Arm (6–8) | 0x989C16D2 | 0x1477B1678 |
| 2 | linkes Bein (9–11) | 0xB5739701 | 0x1477B1678 |
| 3 | rechtes Bein (12–14) | 0x158F9456 | 0x1477B1678 |
| 4 | alles andere (Rumpf) | – | 0x1477B1678 |
| 5 | Tag 0x53B8144E ([Vermutung] Hals; Name nicht geknackt) | 0x53B8144E | 0x1477B1670 |
| 6 | Kopf | 0x9F385242 | 0x1477B1670 |

Folge: Unterschenkel und Oberschenkel teilen sich **einen** Zähler. Eine Trefferzahl je Stück gibt das Spiel nicht her.

**Zuwachs (belegt):** 0x1417AB9F0(`[W+0x68]`, Wert): Stufen je 12 Byte {float Grenze, float Chance, int Zuwachs}; die
erste Stufe mit Grenze > Wert (`vucomiss ; ja`) liefert Feld +8, sonst 0. Die Funktion bekommt **kein** Körperteil → ein
Wert je Tabelle und Stufe, für alle Glieder und den Kopf gleich; keine Skalierung mit dem Schaden. Der Wert ist E+0x40.
Von 17 Aufrufern von 0x141F9ED70 übergeben 15 fest 0x7F7FFFFF (`mov dword [rsp+0x20],0x7f7fffff`), nur 0x141CA471C
(Funktion 0x141CA4220) reicht einen echten Wert durch (xmm7); 0x1438C013A ist unklar; der Explosionsweg 0x144BBD8D0 hat
einen eigenen Wert. [Vermutung] 0x141CA4220 = Geschoss-Treffer. Bei 0x7F7FFFFF passt keine Stufe mit endlicher Grenze →
Zuwachs 0.

**Schwelle (belegt):** Init bei 0x1426D9CDC (Tunable-Hash 0xBC5858FB → 0x1477B1670) und 0x1426D9D28 (0xBD9934FF →
0x1477B1678): 0x14501ACA0(Hash, Standard) sucht den Tunable und lässt den Standard 100,0 (0x146159C58) stehen, wenn
nichts gefunden wird; `vcvttss2si` → int32; einmalig, Wächter 0x1477B1674 / 0x1477B167C. Der Mod kann beide int32 lesen
und schreiben, sobald der Wächter gesetzt ist. Welcher Wert im laufenden Spiel steht (100 oder Tunable): **offen, lesen**.

**Rücksetzen (belegt):** nur 0x1426D8CFB–0x1426D8D32, nur nach Erfolg von 0x1433A8E00, nur Index 0–3. Bruch-Bits (≥ 15)
setzen nichts zurück; Index 4/5/6 werden hier nie gelöscht. Nicht gelesen: ob andere Stellen C+0x118.. schreiben
(Suche nach `C7 81 18 01 00 00 00 00 00 00` gab 31 Treffer, nicht zuordenbar).

**Je Ped (belegt):** C gehört zum Ped; alle Waffen zählen in dieselben Zähler.

## Frage 2 – was zwischen Vergleich und Kürzung bekannt ist

**(a) Treffer-Teil / Stück (belegt):** Der Zähler-Index kommt aus H+0x48; das abzutrennende Stück aus dem Teil-Handle
über 0x1433A8D00 → 0x141A99A80(Teil, Modus 0). An der Kürzung steht das Stück nur noch als Bit in `[rsp+0x140]`. Ist der
Wurf verloren (0x1426D89B1 / 0x1426D89CC → 0x1426D8B89), ist kein Stück-Bit gesetzt; die Kürzung läuft trotzdem.

**(b) Bit 0 von H+0xC – drei Setzer (belegt):**
1. Zähler ≥ Schwelle, 0x1426D87B2–D8 (setzt **und löscht**: `and cl,0xFE ; or cl,al`).
2. 0x1426D893E–94E `call 0x14150B400(Variante, Waffe)`: W = 0x1452F7100(...); `0x14150B430([W+0x30])` =
   `[[x+0x10]+0x16E] & 0x08`. Im selben Byte liegen 0x10 (Regelbaum, unten), 0x20 (0x1432EEB20, Kürzung …8007) und
   0x40 (0x1426E03E0). Kein Vergleich mit Gruppe oder Hash – ob die Schrotflinte das Bit hat, ist Laufzeit-Datum. **Offen.**
3. 0x141F9DFE0 (6. Lesung): Arm-Treffer mit Schadensart 4/5/6, läuft vor der Gore-Entscheidung.

Wurf bei 0x1426D8952: Bit 0 → p = 1,0 (0x145FC6ED8 = 1,0 geprüft), sonst Chance aus 0x141ACEE60; R+0x6E ≠ 0 → Wurf
entfällt; verloren → 0x1426D8B89.

**Unterscheiden an der Kürzung (belegt):** ja, ohne Aufruf. Die Höhle braucht Bit 0 nicht, sie liest den Zähler selbst:
`mov rax,[rsp+0xD0]` (auf 0 prüfen), Glied aus dem gesetzten Stück-Bit in `[rsp+0x140]` (0x38 → 0, 0x1C0 → 1, 0xE00 → 2,
0x7000 → 3 – dieselbe Zuordnung wie das Rücksetzen des Spiels), `cmp dword [rax+0x118+4·i], Grenze`. Der Zähler enthält
dort den aktuellen Treffer schon. r15 (H) und r14 (E) leben an der Stelle ebenfalls.

**Zusatzfund – Regelbaum (belegt):** 0x1426D87DC–0x1426D8931, vor dem Wurf. Bedingung `test byte [r12+4],8` und
0x141670830(Variante, Waffe) (= `[[X+0x10]+0x35E] & 2` der Waffe oder Kennzeichen `+0x16E & 0x10` der Variante). Dann:
Objekt 0x143BB67D0 (Tabelle, Schlüssel 0x1C2C0302), Kurve 0x143BB6760 (Paare {Grenze, Wert}, Eingabe `[rsp+0x2B8]`) →
Skala; Schleife ruft 0x143BB6630 (rekursiver Baum; Knoten {+0 Stück-Hash, +4 Chance, +8/+0x10 Kinder bei Erfolg,
+0x18/+0x20 Kinder bei Misserfolg}). 0x143BB6550: Stück schon weg (0x1433AB440) → wahr; sonst Chance × Skala gegen
LCG-Wurf (`vucomiss ; jae` bei 0x143BB65DB); Erfolg: Hash 0x31AF61BC → Kopf-Weg 0x1426E0180, sonst 0x1433A8C00(R, Hash)
→ 0x1433A8B20 Hash → Stück: B2911525 → 3, 9EC2FEEF → 4, C3FAFB53 → 5, 8057C0BC → 6, 38A9FAF5 → 7, 4253955A → 8,
82E73649 → 9, C9A71459 → 10, FD698774 → 11, E0B72545 → 12, 96252CF5 → 13, F2A1C534 → 14.
Das setzt Stück-Bits **vor** der Kürzung in die Maske, unabhängig von Zähler und Hauptwurf (passt zur „Gliederkette“,
die VI-Patch beschreibt). In diesem Zweig wird `[rsp+0x50]` mit dem Ergebnis von 0x144E72540 überschrieben.

## Frage 3 – die Kürzung genau

```
1426D8B89  41 8B 9D 9C 00 00 00   mov ebx,[r13+0x9C]            <- Ziel von 0x1426D89B1 / 0x1426D89CC (Wurf verloren)
1426D8B90  41 8B 4E 78            mov ecx,[r14+0x78]            <- Ziel von 0x1426D8B12 / 0x1426D8B87
1426D8B94  41 8B 56 7C            mov edx,[r14+0x7C]
1426D8B98  41 89 D8               mov r8d,ebx
1426D8B9B  E8 D0 77 00 00         call 0x1426E0370
1426D8BA0  48 C7 C2 07 80 FF FF   mov rdx,0xFFFFFFFFFFFF8007
1426D8BA7  84 C0                  test al,al
1426D8BA9  75 26                  jne 0x1426D8BD1
1426D8BAB  4C 89 F1               mov rcx,r14
1426D8BAE  E8 1D 78 00 00         call 0x1426E03D0
1426D8BB3  48 C7 C2 4F 92 FF FF   mov rdx,0xFFFFFFFFFFFF924F
1426D8BBA  84 C0                  test al,al
1426D8BBC  75 13                  jne 0x1426D8BD1
1426D8BBE  4C 89 F1               mov rcx,r14
1426D8BC1  E8 1A 78 00 00         call 0x1426E03E0
1426D8BC6  48 C7 C2 DF B6 FF FF   mov rdx,0xFFFFFFFFFFFFB6DF    (imm32 bei 0x1426D8BC9: explosion_ansatz patcht auf FFFFFFFF)
1426D8BCD  84 C0                  test al,al
1426D8BCF  75 11                  jne 0x1426D8BE2
1426D8BD1  48 8D 8C 24 E0 00 00 00  lea rcx,[rsp+0xE0]          <- Ziel von 0x1426D8BA9 / 0x1426D8BBC   ** Stelle **
1426D8BD9  48 23 51 60            and rdx,[rcx+0x60]
1426D8BDD  E8 6E 5F DD FF         call 0x1424AEB50              (= mov [rcx+0x60],rdx ; ret)
1426D8BE2  8B 05 44 FF 72 04      mov eax,[rip+0x472FF44]       <- Höhle v0.16.1; Ziel von 0x1426D8741 / 0x1426D8BCF
1426D8BE8  65 48 8B 0C 25 58 00 00 00  mov rcx,gs:[0x58]        (gs: – tabu)
```

- 0x1426E0370(Variante, Waffe, Ped-Id): Ped-Komponente 0x144DD7540 mit `[+0x10] & 0x20` und `[+0x898] ≠ 0`, oder
  Varianten-Kennzeichen `+0x16E & 0x20` (0x1432EEB20) → Maske …8007 (nur Bits 0–2 und ≥ 15 bleiben).
- 0x1426E03D0 = !0x141700F30 → Maske …924F. 0x1426E03E0: Kennzeichen 0x40 gesetzt → 0, sonst 0x141700F30 → bei 0 Maske …B6DF.
- Die Bedeutung von 0x141700F30 (Explosions-Waffe ja/nein) steht in recherche-explosion.md; hier nicht neu gelesen.

**Sprungziele im Bereich 0x1426D8B89–0x1426D8BE8 (belegt; ganze `.text` nach rel32-Sprüngen und -Aufrufen durchsucht,
dazu die Funktion linear disassembliert: 2035 Befehle, Ende genau 0x1426D9D88, kein indirekter Sprung):** nur
0x1426D8B89, 0x1426D8B90, 0x1426D8BD1, 0x1426D8BE2. In 0x1426D8BD2–0x1426D8BD8 zielt nichts.

**Beste Stelle: 0x1426D8BD1, 8 Byte `48 8D 8C 24 E0 00 00 00` → `E9 rel32` + 3× `90`, Rücksprung 0x1426D8BD9.**
- Kein RIP-relativer Teil, kein gs: (kein Präfix 65); der Befehl ist rsp-relativ und lässt sich unverändert in die
  Höhle kopieren. Die Stelle ist selbst Sprungziel – unschädlich, weil der Sprung am Befehlsanfang steht.
- **Live-Bytes:** die 8 Byte liegen in `kSigRollCave` (v0.16.1, Treffer bei 0x1426D8BCD). Diese Signatur hat im laufenden
  Spiel getroffen (shvi.log 14.12. 21:41:08 `fahrzeug-wurf-glied: an … +0x26D8BE2`) → Datei = Live an dieser Stelle,
  belegt für den Stand vom 14.12. Vor dem Bau trotzdem die Live-Bytes loggen (Regel).
- Alle Kürzungen kommen hier vorbei; rdx sagt, welche: 0xFFFF8007, 0xFFFF924F, 0xFFFFB6DF (bzw. −1 mit
  `explosion_ansatz`). Die Höhle erkennt den Fall mit `cmp edx,imm32` – ohne Aufruf.
- **Frei (belegt):** jeder Weg in die Stelle kommt direkt hinter `call ; mov rdx,imm ; test al,al ; jne`. Also frei: rax,
  rcx (der ersetzte Befehl schreibt es ohnehin), r8–r11, xmm0–xmm5, Flags (`and` setzt sie neu, 0x1424AEB50 liest nur
  rcx/rdx, danach schreibt 0x1426D8BE2 eax). **Nicht anfassen:** rdx (nur gezielt ändern), rsi, rbx, rdi, rbp, r12–r15.
  Kein Aufruf nötig, kein Stack.
- **Signatur (Vorschlag):** `84 C0 75 11 48 8D 8C 24 E0 00 00 00 48 23 51 60 E8`, Stelle = Treffer + 4. Per Skript gezählt:
  **1 Treffer** in `.text` und in der ganzen Datei (0x1426D8BCD). Sie enthält weder das imm32 von `explosion_ansatz`
  noch gs-Bytes. Einfacher: den Treffer von `kSigRollCave` wiederverwenden (+4).
- **Achtung Reihenfolge (belegt):** `kSigRollCave` (ab 0x1426D8BCD) und `kSigBlastAttach` (ab 0x1426D8BB3) enthalten
  diese 8 Byte. Steht die neue Höhle zuerst drin, finden beide 0 Treffer. Also erst alle Signaturen auflösen, dann
  schreiben; beim Entladen die neue Stelle zuerst zurück.

Mitgezählt (je 1 Treffer in `.text`): `kSigCave` 0x1426D8B00, `kSigBlastAttach` 0x1426D8BB3, `kSigRollCave` 0x1426D8BCD.

**Alternative ohne dritte Stelle (machbar, nicht empfohlen):** Die v0.14-Höhle (0x1426D8B14) kopiert die Stück-Bits in
hohe Bits der Maske (die Kürzungs-Masken sind vorzeichen-erweitert, hohe Bits bleiben stehen), die v0.16.1-Höhle
(0x1426D8BE2) wertet sie aus. Nachteile: (1) 0x1426D8B14 wird bei verlorenem Wurf nicht erreicht und auch nicht auf dem
Pfad 0x1426D8B04 (0x144E72540 wahr); (2) in 0x1426D8BE2 ist nur rax frei; (3) zwei im Spiel bestätigte Höhlen müssten
umgebaut werden. **Kleinster sicherer Weg = eine dritte Höhle bei 0x1426D8BD1**, die beiden alten bleiben unverändert.

## Frage 4 – Bruch-Stufe

**Abbildung (belegt):** 0x1433A8D00(R, Teil, r8, Modus) → 0x141A99A80(Teil, Modus); Ergebnis 0x40 → nichts; sonst
0x145874BB0(R, Stück, r8b), bei r8b = 0 → 0x141B77B50 = `or [R+0x60], 1 << Stück`.
Modus 0: Tags → Stücke 3..14, Kopf-Tag 0x9F385242 → 1. Modus 1 (ab 0x141A9A2A8):

| Tag | = | Bruch-Stück |
|---|---|---|
| 0x72756AF6 | Stück 4, linker Unterarm | 0x10 |
| 0x23396E61 | rechter Unterarm | 0x12 |
| 0xD203C972 | linker Unterschenkel | 0x14 |
| 0x2371BF1D | rechter Unterschenkel | 0x16 |
| 0x5EF1D1A8 | Glied-Tag Index 0 | 0x0F |
| 0x989C16D2 | Glied-Tag Index 1 | 0x11 |
| 0xB5739701 | Glied-Tag Index 2 | 0x13 |
| 0x158F9456 | Glied-Tag Index 3 | 0x15 |
| sonst | | 0x40 = nichts |

Also: **Glied i allgemein 0xF + 2·i, unteres Segment 0x10 + 2·i.** Sonderfall 0x17 (0x141A9A7F0). Der Fahrzeug-Wurf
macht es so: 0x1426D8506 `0x1433A8D00(R, Teil, 0, 1)`.

**In die Maske setzen (belegt):** `or qword [rsp+0x140], 1 << n` vor dem `and` bei 0x1426D8BD9. Alle Kürzungs-Masken
haben die Bits ≥ 15 gesetzt, der Bruch übersteht also jede Kürzung.

**Annahme (belegt, Deutung [Vermutung]):** In 0x1433A8E00 für Stücke ≥ 0xF (0x1433A9411 ff.): nach der Annahme
0x140997150(Stück, Ped, Typ) → Schlüssel `[T+0x70] | 0x9C708CE0 << 32`; 0x144EFD710 wahr → nichts Neues, sonst
0x144F82240(Objekt, Schlüssel, Wert, 2). Das Bit bleibt in beiden Fällen angenommen. [Vermutung] 0x144EFD710 = „schon
gesetzt“ → ein zweiter Bruch am selben Glied wirkt nicht doppelt, stört aber nicht.

**Sperrt ein Bruch den späteren Abriss?** „Noch dran?“ (0x1433A9A93–0x1433A9B3E) vergleicht nur Knochen-Hashes mit der
Liste `[Eintrag+0x10]`; 0x1433AA720 trägt dort Knochen ein. shvi.log 14.12. 22:13:08, Bruch 0x15:
`verwalter_knochen=0->0 (gleich) verwalter_maske=0x0 (kein_eintrag)` → ein Bruch trägt nichts ein, sperrt den Abriss
also nicht über diese Liste (belegt durch Log, **ein** Fall). Dazu: ein Bruch setzt den Zähler nicht zurück (Frage 1).
Ob Bruch → später Abriss am selben Glied im Spiel wirklich geht: nicht getestet, **offen**.

## Frage 5 – Kopf

**Weg (a), in der Gore-Entscheidung (belegt):**
- Zähler-Index 6 (Tag 0x9F385242), Schwelle `[0x1477B1670]`. Wurf wie bei Gliedern: Bit 0 (Zähler ≥ Schwelle oder
  Kennzeichen 0x08) → p = 1,0, sonst Tabellen-Chance.
- Wurf gewonnen und Teil mit Kopf-Tag (0x1426D8A9B–AA9) → 0x1426E0180(Ped, Position, _, R, Entfernung). Derselbe Aufruf
  auch für ein Nicht-Kopf-Teil, wenn dil ≠ 0 (0x1426D89D2–F3: (`[rsp+0x54]` ≠ 0 oder H+9 & 8) und
  (0x1426E0130(Info) == 0 oder H+0xC Bit 0)).
- 0x1426E0180: `0x141B77B50(R, 0)` = **Bit 0**; dann 0x145049640(Id) `[+0x18] & 2` schon gesetzt → Ende, sonst Vektoren
  R+0x10 / R+0x20 und Merker setzen.
- Keine Kürzung für den Kopf: alle Masken behalten die Bits 0–2.
- 0x1433A8E00 für Stück 0/1 (0x1433A8FE2 ff.): Ped-Attribut 0x378AD10C muss wahr sein, 0x2F9EEF6E falsch (0x140329F40 /
  0x14079DD90), 0x144EAD9F0(`[[Ped+0x20]+0x264]`) falsch, Komponente 0x144EF6280 `+0x2E` / `+0xBA` Bit 0x20 nicht gesetzt,
  Teil-Daten 0x140997150 + 0x1433A96B0; dann Auftrag 0x1427AE2C0. Kein weiterer Wurf.
- Zähler 6 wird nie zurückgesetzt.
- Unterschied Stück 0 (Kopf-Weg) gegen Stück 1 (0x141A99A80 Modus 0): **offen** ([Vermutung] platzen gegen ab).

**Weg (b), 0x141E47340 (belegt; Aufrufer 0x141E47285 und 0x1421442DF, wann sie laufen: nicht gelesen):**
Vorbedingungen: Kopf-Tag am Teil, nicht Tag 0xF534A97E, Flags (`[r14+8] & 0xC`, `[r15+0x50]` Bit 0xE und 0x1000020,
`[r15+0x52] & 2` nicht). W = `[[rsp+0x58]+0x18]`. Dann:

```
141E4775E  mov rcx,[r13+0x30] ; call 0x14150B430 ; test al,al ; je 0x141E47A7D      Kennzeichen 0x08?
           ja: 0x1426E0180 + 0x1433A8E00 (0x141E47808 / 0x141E47817)                 Kopf sofort, ohne Wurf, ohne Zähler
141E47A7D  mov rcx,[r13+0x68] ; call 0x1432EEB00      = float GD+0x10
           p <= 0: nie ; p == 1,0: immer ; sonst LCG-Wurf „p > r“ (0x141E47ADD)
```

**GD+0x10 ist eine Kopf-Chance je Gore-Tabelle** – ein Feld, das der Mod bisher nicht liest. Dritter Block
(0x141E47D2C): Stück 0x17. Signaturen (je 1 Treffer): Kennzeichen
`49 8B 4D 30 E8 ?? ?? ?? ?? 84 C0 0F 84 ?? ?? ?? ?? 4C 8D 6C 24 60 C5 C0 5C F6` (0x141E4775E), Chance
`49 8B 4D 68 E8 ?? ?? ?? ?? C5 F0 57 C9 4C 89 F8 4C 89 E1 C5 F8 2E C1 76` (0x141E47A7D).

**Was für „Pistole 2–3, Schrot 1“ nötig wäre (alles Daten, kein Spielcode):**

| Weg | Stellschraube | Wirkung | Preis |
|---|---|---|---|
| fest nach Zahl | int32 `[0x1477B1670]` kleiner; Zuwachs je Tabelle wie für die Glieder | Kopf ab dem n-ten Treffer sicher: n = Schwelle / Zuwachs, aufgerundet | gilt für alle Waffen und Peds, auch Index 5; Weg (b) kann schon früher treffen |
| Zufall | GD+0x10 je Tabelle (Schrot 1,0; Pistole ~0,4) | Schrot immer, Pistole im Mittel 2,5 Treffer | nicht „fest“; nur wenn Weg (b) für den Treffer läuft (offen) |

Welche Waffen das Kennzeichen 0x08 haben und welche Werte GD+0x10 trägt, steht nicht in der exe → **im Spiel loggen**.

## Frage 6 – Schrot: ein Ereignis je Schuss oder je Kugel?

**Offen.** Offline belegt ist nur: jeder Durchlauf 0x141F9ED70 → 0x141C06840 → 0x1426D7BA0 ist ein Ereignis mit einer
Zähler-Addition, ohne Zeitsperre in den gelesenen Funktionen (Frage 8). Wie oft 0x141CA4220 je Schrotschuss läuft
(Aufrufer 0x141CA3FDB, 0x142B8387E nicht gelesen), hängt an Laufzeit-Daten.

**Messung (vorhandenes Werkzeug, nur ini):** `tabellen_log=1`, `messung_glieder=1`. Ein Schrotschuss aus der Nähe auf ein
Bein, Pause, wiederholen; dasselbe mit der Pistole; je einmal auf den Kopf. Auswertung per Skript: Zeile
`glieder ped=… a -> b` → Differenz je Schuss, geteilt durch den Zuwachs der Tabelle = Ereignisse je Schuss. LimbLab liest
alle 100 ms; mehrere Kugeln im selben Bild erscheinen als Summe – genau die gesuchte Zahl. Beweist nebenbei, ob Kugeln
den Zähler überhaupt bewegen (bisher nicht gemessen; v0.6: einmal Index 2 +8).

## Frage 7 – Waffenliste

- `D:\VIctory-scripthook\shvi\shvi.log` (14.12., v0.16.1, 193 Zeilen des Mods) und
  `D:\VIctory-scripthook-kern\shvi\shvi.log`: **0** Zeilen `better-gore: waffe …`, **0** Zeilen `tabelle …`. Nur
  `gore-tabellen: waffen=168 (ok) tabellen=20 (ok) geaendert=13`. Grund: installierte ini `tabellen_log=0`. Weitere
  `shvi*.log` auf D: nicht gefunden.
- Belegt aus dem Log: 168 Varianten, 20 Gore-Tabellen – also viele geteilte Tabellen.
- **Nötig:** ein Spielstart mit `tabellen_log=1`. Format (aus `better_gore.cpp`):
  `waffe %08X variante %08X gruppe=%08X art=%u tabelle=%08X glied_ansatz=%u` und
  `tabelle %08X waffen=%d klasse=%s alle_teile=%u faktor=%.1f stufen(grenze chance zuwachs):…`.
- **Ersatz geschrieben:** `waffenliste.tsv`, 117 Waffen (Hash, Name, enVI-Kategorie, deutsche Kategorie) aus
  `D:\gta6-mods\fertig\notwehr\src\weapon_list.inc`, dazu der Gruppen-Hash aus `better_gore.cpp` (pistol 18D5FA97,
  shotgun 33431399, rifle 39D5C192, smg C6E9A5C5, mg 451B04BC, sniper B7BBD827, thrown 5C4C5883, heavy A27A4F9F,
  unarmed A00FC1E4). Die Zuordnung Kategorie → Gruppe ist [Vermutung]; Variante, Schadensart, Tabelle, Glied-Ansatz und
  Stufen stehen als „offen“ drin. Das Erzeuger-Skript war ein Wegwerf-Werkzeug und ist gelöscht.
- Vorschlag: `tabellen_log` um das Kennzeichen-Byte `+0x16E` (Bits 0x08/0x10/0x20/0x40), `[[X+0x10]+0x35E] & 2` und
  GD+0x10 erweitern (nur lesen).

## Frage 8 – Abklingzeiten aus larp-gore-limit, `+0x6E`, VI-Patch-Hinweis

**Was an den Adressen steht (belegt):**

| RVA | Befehl | Funktion | Vergleich davor |
|---|---|---|---|
| 0x4AEF88E | `0F 82 …` jb | 0x144AEF7B0 (Typ 2) | 0x144AEF888 `cmp eax,[0x14A945274]` |
| 0x4AEFBCC | `0F 82 …` jb | 0x144AEFB00 (Typ 1) | 0x144AEFBC6, `[0x14A945274]` |
| 0x4AF0044 | `0F 82 …` jb | 0x144AEFFB0 (Typ 3) | 0x144AF003E, `[0x14A945274]` |
| 0x4AF0E50 | `77 2D` ja | 0x144AF0D70 | 0x144AF0E4A `cmp eax,[0x14A945278]` |
| 0x4AF0EB8 | `77 4B` ja | 0x144AF0E90 | 0x144AF0EB2, `[0x14A945278]` |
| 0x4AF0F3A, F7A, FA9, FCD | imm32 in `cmp ecx,0x2710 ; jb` (0x144AF0F38, F78, FA7, FCB) | 0x144AF0F10 | vier Zeitstempel gegen 10000 ms |

- eax = 0x144DC06C0(t) = Millisekunden seit t (jetzt `[0x14ABBEF40]` − t). `jb` = „jünger als der Global → warten“,
  `ja` = „älter als der Global → nein“ (in 0x144AF0D70 / 0x144AF0E90 dazu eine Prüfung auf Feld `[x+0xD0]` und Abstand).
- Die Globale 0x14A945274 / 0x14A945278 liegen im Teil von `.data` ohne Datei-Inhalt und haben in `.text` nur Leser
  (3 bzw. 2) → Wert nur zur Laufzeit lesbar. **Welche Zeit verglichen wird: offen.**
- Kontext: 0x144AE81A0 → 0x144AEB4A0 verteilt nach `[0x1407BA8D0(Ped)+0xCDC]`: 2 → 0x144AEF7B0, 3 → 0x144AEFFB0,
  1 → 0x144AEFB00; Zeitstempel +0xCD8, Byte +0xCE0. Setzer 0x1439A76E0 (über Thunks 0x143059110 = Typ 2, 0x1444F0CA0 =
  Typ 1, 0x1444F0F40 = Typ 3, ohne direkte Aufrufer → virtuell/Ereignis), Löscher 0x1439A1230.
- Das „Leichenfenster“ dort (0x144AF0F10, Aufrufer 0x144AEB430, setzt/entfernt Kennung 0xC45BE92B) ist **nicht** unser
  Leichenfenster 0x1433AB0B0 (`cmp eax,0x2710` bei 0x1433AB0F6, andere Zeitfunktion 0x1404CB5D0).
- **Auf unserem Weg? Nein (belegt, mit Grenze):** 0x1426D7BA0 hat genau zwei Aufrufer (0x141C06AD2, 0x141C06D44, beide in
  0x141C06840). Von 0x144AEF7B0 / 0x144AEFB00 / 0x144AEFFB0 / 0x144AEB430 aus erreicht man über direkte Aufrufe bis
  Tiefe 4 (886 / 419 / 853 / 177 Funktionen) keine von 0x1426D7BA0, 0x1433A8E00, 0x141BFC6F0, 0x141B77B50, 0x141AC9120,
  0x1433A8D00, 0x141F9ED70, 0x1433A9730, 0x141C06840, 0x144BC47B0. Indirekte Aufrufe sind damit nicht ausgeschlossen.
- **Bremst es mehrere Treffer am selben Ped? Für unseren Zähler nein (belegt):** in 0x1426D7BA0, 0x1433A8E00,
  0x1433A9730, 0x1433A9680, 0x1433A9B50, 0x141ACEE60, 0x1426E0180, 0x141E47340, 0x14172B5C0, 0x14128F700, 0x1426D0AE0,
  0x141F9DFE0, 0x143BB6550 gibt es keinen Zugriff auf 0x14ABBEF40 / 0x144DC06C0. Jedes Ereignis addiert, auch mehrere im
  selben Bild. Einzige Zeitsperre auf dem Weg: 0x1433A9680 → 0x1433AB0B0 (10000 ms, anderes Zeitmaß). Nicht gelesen: ein
  Zeitzugriff in 0x141C06840 bei ~0x141C0787D (**offen**).
- Bedeutung des fremden Systems: [Vermutung] Reaktions-/KI-Anforderung je Ped mit Wartezeit. Dass es Abklingzeiten des
  Gore-Zählers sind, ist **nicht belegt**. Nichts davon übernehmen.

**bbc-mods, „Anfrage +0x6E = 1 umgeht die Prüfung bei 0x1433A8EDD“: belegt.**
`1433A8EDD  80 7D 6E 00  cmp byte [rbp+0x6E],0 ; jne 0x1433A8F34` überspringt 0x1433A9680 (= 0x1433AB0B0 &&
!0x144E52750). Die Gore-Entscheidung setzt R+0x6E selbst aus (H+9 Bit 3) & H+0xD. Die Prüfungen je Stück laufen trotzdem.

**VI-Patch, „nur echte Waffentreffer (`[rcx+0x78] != 0`)“:** Bei uns ist der Zuwachs 0, wenn keine Variante W gefunden
wird (0x1426D872E → 0x1426D874E). Das Risiko besteht, sobald die Kopf-Schwelle gesenkt wird und Tabellen von
Nicht-Schusswaffen einen Zuwachs haben → per Tabellen-Log und LimbLab prüfen, bevor die Schwelle sinkt. Als belegte
Notwendigkeit für unsere exe ist die Regel **nicht** nachgewiesen.

## Vermutung / offen

- [Vermutung] Index 5 (Tag 0x53B8144E) = Hals. Tag- und Stück-Hash-Namen nicht geknackt (joaat-Raten ohne Treffer).
- [Vermutung] 0x141CA4220 = Geschoss-Treffer; nur dort kommt ein echter Entfernungswert an.
- Offen: laufende Werte `[0x1477B1670]` / `[0x1477B1678]`; Zuwachs je Tabelle; Kennzeichen-Byte `+0x16E` je Variante;
  GD+0x10 je Tabelle; Ereignisse je Schrotschuss; ob Kugeln den Zähler bewegen.
- Offen: ob Zähler-Index (aus H+0x48) und Stück (aus dem Teil-Handle) bei Kugeln immer dasselbe Glied meinen.
- Offen: Stück 0 gegen Stück 1 am Kopf; wann Weg (b) 0x141E47340 läuft.
- Offen: andere Schreiber von C+0x118..; Zeitzugriff bei ~0x141C0787D; Bedeutung der Globale 0x14A945274/78.
- Offen: ob nach einem Bruch der Abriss am selben Glied im Spiel sichtbar funktioniert.

## Vorschlag für v0.17 (nichts gebaut, Kevin entscheidet)

Kleinster Weg: **Daten für die Zahl, eine Höhle für die Entscheidung.** [eigene Lösung] aus belegten Bausteinen: Zuwachs
je Tabelle ändern (vorhandenes `Keep(s+8, …)` in `ApplyGoreFactors`), Höhlen-Technik und Glied-Blöcke wie in
`ApplyCave` (v0.14) / `EmitRollCave` (v0.16.1, beide im Spiel bestätigt), Bruch setzen wie der Fahrzeug-Wurf des Spiels
(0x1426D8506). Eine fertige fremde Lösung für „Trefferzahl je Waffe“ ist in recherche-community.md nicht belegt.

### Schritt 0 – erst messen (nur ini + Lese-Zeilen im Mod, kein Spielcode)

| Was | Wie | Wozu |
|---|---|---|
| Waffenliste, Zuwachs je Tabelle | `tabellen_log=1`, ein Start; danach `waffenliste.tsv` neu erzeugen | welche Tabelle gehört nur Pistolen / nur Schrot, welche ist gemischt |
| Kennzeichen und Kopf-Chance | Tabellen-Log um Byte `+0x16E` und float GD+0x10 erweitern | wer hat 0x08 (sofort sicher), 0x10 (Regelbaum), 0x20; Kopf-Chance |
| Schwellen | int32 `[0x1477B1670]`, `[0x1477B1678]` und Wächter loggen | 100 oder Tunable |
| Zuwachs je Treffer, Schrot | `messung_glieder=1`, Ablauf aus Frage 6 | Ereignisse je Schuss; bewegen Kugeln den Zähler; Zähler-Glied = Stück-Glied |
| Live-Bytes der Stelle | Abbild+0x26D8BC0..BE8 ins Log | Pflicht vor jeder neuen Höhle |

### Schritt 1 – Zahl einstellen (Daten)

Produktform: **Trefferzahl(Waffe, Teil) = Grenze(Teil) / Zuwachs(Waffe).** Spiel-Schwelle `[0x1477B1678]` = halbe Zahl
(ab dann p = 1, das Stück-Bit ist immer da), volle Zahl = Grenze in der Höhle, Kopf über `[0x1477B1670]`.

| Waffe | Wunsch | Zuwachs (halb = 100, voll = 200, Kopf = 25) | Bruch ab | Glied ab | Kopf ab |
|---|---|---|---|---|---|
| Pistole | Bein 20, Kopf 2–3 | 10 | 10. Treffer | 20. Treffer | 3. Treffer |
| Schrot | Unterschenkel 4, Kopf 1 | 50 | 2. | 4. | 1. |

(Rechnung, kein Code; setzt ein Ereignis je Schuss und eine Entfernungs-Stufe voraus – Schritt 0 klärt beides.)

### Schritt 2 – dritte Höhle an der Kürzung

| | |
|---|---|
| Stelle | 0x1426D8BD1, 8 Byte `48 8D 8C 24 E0 00 00 00` → `E9 rel32 90 90 90`, zurück nach 0x1426D8BD9 |
| Signatur | `84 C0 75 11 48 8D 8C 24 E0 00 00 00 48 23 51 60 E8` (+4), 1 Treffer; oder Treffer von `kSigRollCave` + 4 |
| Höhle | `lea rcx,[rsp+0xE0]` (Original); nur bei `edx == 0xFFFF924F`; Ped ≠ Spielfigur (`cmp r13,[…]`); `mov rax,[rsp+0xD0]`, 0 → zurück; je Glied i (vier feste Blöcke, Stück-Bits 0x38 / 0x1C0 / 0xE00 / 0x7000 in `[rsp+0x140]`): Zähler c = `[rax+0x118+4·i]`; c ≥ voll → Kürzung für dieses Glied aufheben (Bits in rdx setzen), wahlweise äußere Stücke dazu; halb ≤ c < voll → Stück-Bits des Glieds löschen und Bruch-Bit odern (0x10 + 2·i bzw. 0xF + 2·i); sonst Original; `jmp 0x1426D8BD9` |
| benutzt | rax, rcx, r8–r11, Flags; kein Aufruf, kein Stack |
| Schalter | neuer ini-Schalter (aus = Höhle nicht einbauen) |
| Preis | Zahl gilt je **Glied**, nicht je Stück; alle Waffen zählen in denselben Zähler; geteilte Tabellen lassen sich nicht je Waffe trennen; Entfernungs-Stufen (weite Schüsse zählen anders, 0x7F7FFFFF → 0); Waffen mit Kennzeichen 0x08 / 0x10 / 0x20 verhalten sich anders (Regelbaum, sofort sicher, andere Maske); Kopf-Weg (b) kann früher auslösen; gesenkte Kopf-Schwelle gilt für alle Zähler-Quellen; dritte Stelle im selben Codebereich (Signatur-Reihenfolge); Höhle ohne Unwind-Daten (wie die beiden vorhandenen) |
| Rückweg | Schalter aus; 8 Original-Bytes zurück; Schwellen und Zuwächse auf die gemerkten Werte zurück |

Abwägungen für Kevin: (1) Chance-Spalte der Tabellen lassen (Abriss von Hand/Fuß kann vor der Zahl per Zufall kommen)
oder auf 0 (nur die Zahl gilt); (2) bei voller Zahl nur das getroffene Stück oder das Glied ab dort; (3) Kopf fest über
die Schwelle oder per Zufall über GD+0x10.

Nicht nötig für v0.17: Änderung an den Höhlen 0x1426D8B14 / 0x1426D8BE2, an 0x14150B400, am Regelbaum oder an den
fremden „Abklingzeiten“.

### Vor dem Bau im laufenden Spiel zu lesen / zu messen

1. Live-Bytes Abbild+0x26D8BC0..BE8 (Erwartung ab +0x26D8BCD: `84 C0 75 11 48 8D 8C 24 E0 00 00 00 48 23 51 60 E8`).
2. `[0x1477B1670]`, `[0x1477B1678]` und beide Wächter.
3. Tabellen-Log mit Kennzeichen-Byte und GD+0x10; daraus `waffenliste.tsv`.
4. LimbLab: Zuwachs je Pistolen-/Schrotschuss auf Bein und Kopf; Zähler-Glied = Stück-Glied.
5. Zähler 6 bei Treffern ohne Schusswaffe (Verbluten, Sturz), bevor die Kopf-Schwelle sinkt.
6. Bruch setzen, danach Abriss am selben Glied – geht das sichtbar?

## Nächster Schritt: wer, welche Reihenfolge

| Was | Wer | Reihenfolge |
|---|---|---|
| Schritt 0 freigeben (ein Messlauf mit `tabellen_log=1`, `messung_glieder=1`) | Kevin | 1 |
| Lese-Zeilen ergänzen, Messlauf per Skript auswerten, `waffenliste.tsv` neu erzeugen | Claude | 2 |
| Abwägungen (1)–(3) entscheiden | Kevin | 3 |
| v0.17 bauen (Schritt 1 + 2), Höhlen-Bytes prüfen wie bei v0.16.1 | Claude | 4 |

## 17. Lesung / Nachtrag für den Bau v0.17.0 (15.12.2026)

Gleiche Quelle und gleiches Werkzeug wie oben (exe Build 1794606036, Python + capstone + pefile, Wegwerf-Skripte im
Scratchpad, gelöscht). Nur gelesen. Zweck: alles belegen, was die dritte Höhle bei 0x1426D8BD1 und das Senken der
Glieder-Schwelle voraussetzen, bevor v0.17.0 gebaut wurde.

### Stelle, Wege hinein, was dahinter läuft (belegt, neu disassembliert)

- 0x1426D8BD1 hat drei Wege hinein: `jne` bei 0x1426D8BA9 (Maske …8007), `jne` bei 0x1426D8BBC (Maske …924F) und das
  Durchfallen hinter 0x1426D8BCF (Maske …B6DF, mit `explosion_ansatz` …FFFF). Jeder Weg steht direkt hinter
  `call ; mov rdx,imm32 ; test al,al`. → rax, rcx, r8–r11 und die Flags sind tot, rdx = Kürzungs-Maske.
- Dahinter: `and rdx,[rcx+0x60]` (setzt die Flags neu), `call 0x1424AEB50`. 0x1424AEB50 = `48 89 51 60 C3`
  (`mov [rcx+0x60],rdx ; ret`), liest also nur rcx und rdx. Danach schreibt 0x1426D8BE2 eax.
- 0x1426E03D0 = `sub rsp,0x28 ; call 0x141700F30 ; xor al,1 ; add rsp,0x28 ; ret`. Die Maske …924F heißt also genau
  „0x141700F30 falsch“ = keine Explosions-Klasse.
- Signaturen per Skript gezählt (alle ausführbaren Abschnitte): `kSigHitCave` 1 Treffer (0x1426D8BCD), auch dann noch,
  wenn die Bytes der Patches von v0.14/v0.16.1 im Abbild stehen (imm32 bei 0x1426D8BC9, Sprung bei 0x1426D8BE2,
  Emulator-Thunk bei 0x1426D8BE8). Umgekehrt finden `kSigRollCave` und `kSigBlastAttach` 0 Treffer, sobald unser Sprung
  steht. → Reihenfolge im Bau: unsere Höhle zuletzt hinein, zuerst heraus.

### Woher die Höhle ihre Werte nimmt (belegt: alle 2035 Befehle der Funktion nach Schreibern durchsucht)

| Wert | Ort | Schreiber | Leser (Auswahl) |
|---|---|---|---|
| E (Waffe bei +0x7C) | `[rsp+0x48]` | nur 0x1426D7D93 | 12 Rückladungen nach r14, dazu die Höhle v0.16.1 |
| Ped | `[rsp+0x58]` | nur 0x1426D7FAE | 0x1426D8CD9 u. a., dazu die Höhle v0.16.1 |
| C (Zähler-Komponente) | `[rsp+0xD0]` | nur 0x1426D800B (Ergebnis von 0x144EDA820) | 0x1426D870A (auf 0 prüfen), 0x1426D8750 (Addition), 0x1426D8CEE (Rücksetzen) |
| Stück-Maske | `[rsp+0x140]` = R+0x60 | kein direkter Schreiber; nur über R (0x141B77B50, 0x1424AEB50) | 0x1426D8CE6, 0x1426D8D4F, 0x1426D98EB, 0x1426D9ADF |

r13 und r14 leben an der Stelle auch (0x1426D8B89 `[r13+0x9C]`, 0x1426D8B90 `[r14+0x78]`), werden aber im Regelbaum
umgeladen (0x1426D881D `mov r14,rax`, 0x1426D88C4 `xor r14d,r14d`, zurück bei 0x1426D8910/0x1426D8931). Die Höhle liest
deshalb die Slots – dieselben, die die Höhle v0.16.1 im Spiel schon liest.

Zähler: `add eax,[rdx+rcx*4+0x118]` / `mov [rdx+rcx*4+0x118],eax` bei 0x1426D875A/0x1426D8761 mit rdx = `[rsp+0xD0]`.
Der Vergleich mit der Schwelle ist vorzeichenlos (`cmp eax,[rdx] ; setae al`, 0x1426D87CE). Die Höhle vergleicht
genauso (`jae`).

### Spiel-Schwelle für Glieder: ein Leser, ein Schreiber, Einmal-Init mit Wächter (belegt)

Alle RIP-relativen Verweise auf die vier Adressen (ganze `.text`, per Skript):

| Adresse | Verweise |
|---|---|
| 0x1477B1678 (Schwelle Glieder) | 0x1426D87BC `lea rdx` (einziger Leser, Vergleich 0x1426D87CE), 0x1426D9D62 `mov [..],eax` (einziger Schreiber) |
| 0x1477B167C (Wächter dazu) | 0x1426D879C lesen, 0x1426D9D28 / 0x1426D9D5B `lea rcx` (Aufrufe), 0x1426D9D36 `cmp [..],-1` |
| 0x1477B1670 / 0x1477B1674 (Kopf) | gleicher Aufbau: 0x1426D87B5, 0x1426D9D16; 0x1426D8777, 0x1426D9CDC, 0x1426D9CEA, 0x1426D9D0F |

Init 0x1426D9D28: `lea rcx,[Wächter] ; call 0x1455DB8CC ; cmp [Wächter],-1 ; jne fertig ; xmm1 = 100,0 ; ecx = 0xBD9934FF ;
call 0x14501ACA0 ; vcvttss2si eax,xmm0 ; lea rcx,[Wächter] ; mov [Schwelle],eax ; call 0x1455DB934`. Das ist die übliche
Form einer einmaligen, thread-sicheren Initialisierung: Wächter 0 = noch nicht gelaufen, −1 = läuft gerade, danach ein
Zählerwert. Messung (Log lauf2, 11:28:30): vorher `glieder=0 glieder_waechter=0x0`, nach dem ersten Treffer
`glieder=100 glieder_waechter=0x800002B2`.

Folge für den Bau: Der Mod schreibt die Schwelle erst, wenn der Wächter weder 0 noch 0xFFFFFFFF ist. Vorher würde das
Spiel den Wert überschreiben. Danach schreibt das Spiel ihn nie wieder.

### Was die gesenkte Schwelle sonst noch bewegt (belegt, mit offener Stelle)

- Dieselbe Zahl gilt für die Zähler 0–4, also auch für den Rumpf (Index 4). „Zähler ≥ Schwelle“ setzt H+0xC Bit 0;
  Bit 0 macht den Wurf sicher (0x1426D8952, p = 1,0).
- Ein gewonnener Wurf ist der Weg in den Block 0x1426D89D2–0x1426D89F3:
  `([rsp+0x54] ≠ 0 oder H+9 & 8) und (0x1426E0130(Info) == 0 oder H+0xC Bit 0)` → dil = 1 → Kopf-Weg 0x1426E0180 auch für
  ein Teil ohne Kopf-Tag (0x1426D8AC1–0x1426D8AED). `[rsp+0x54]` kommt aus `[x+0x1C] & 4` (0x1426D801D) und wird bei
  0x1426D822B–0x1426D823A mit „Bit 0x17 von `[rsp+0xD8]` nicht gesetzt“ und „Teil hat nicht Tag 0xF534A97E“ verrechnet.
  Was diese Bedingungen im Spiel bedeuten: **offen**.
- Mit Schwelle 40 statt 100 wird dieser Block also früher sicher erreicht (heute: per Zufall oder ab 100 Punkten).
  Hinweis aus der Messung: Im Lauf 2 stand ein Bein lange über 100 Punkten (bis 1340), jeder Treffer hatte also einen
  sicheren Wurf, und kein Kopf ging ab. Ob das für lebende NPCs und Rumpftreffer genauso gilt: **offen, Testplan**.
- Kein weiterer Leser der Schwelle. Andere Leser von H+0xC Bit 0 außerhalb der Funktion: nicht gesucht (**offen**).

### Welche Waffen durch die Höhle laufen (belegt aus Code + Log) – Stand VOR der Nachbesserung, MG und Nahkampf siehe unten

- Die Höhle handelt nur bei rdx = 0xFFFFFFFFFFFF924F. Explosions-Klasse (Schadensart 7, `alle_teile`) kommt mit …B6DF
  oder …FFFF an oder springt an der Stelle vorbei (Kennzeichen 0x40) → unverändert.
- Fahrzeug-Wurf: Waffen-Hash CEF2385B / 2335D2E1 / 4C9EF866 in `[E+0x7C]` (Test des Spiels 0x1426E0055, schon in der
  Höhle v0.16.1 benutzt) → die Höhle lässt die Finger davon, die Bruch-Bits gehen unverändert zur Höhle v0.16.1.
- **MGs** (Tabelle 0335A6FD): Log 15.12. `art=4`, `alle_teile=0`, `kz=0x00` → keine Explosions-Klasse → Maske …924F →
  die Höhle gilt. Ihr Zuwachs ist seit v0.14 800 je Treffer → über jeder Grenze → das getroffene Stück geht beim ersten
  Treffer ab. Vorher blieb davon nur Hand/Fuß. Das ist eine Folge, keine Absicht (Entscheidung 1 in treffer-tabelle.md).
- Nahkampf (Tabelle BC77FF03, keine Stufen) und Waffen ohne Tabelle: Zähler bewegt sich nicht → die Höhle streicht ein
  Stück, das der Zufallswurf gesetzt hat (Zähler unter der Grenze). Vorher konnte so eine Hand oder ein Fuß abgehen.

### Messwerte, die der Bau benutzt (Log lauf2 vom 15.12., gesichert in `messungen\`)

- Sturmgewehr 01B42DD9: +20 je Erhöhung (nr=2–11). Schrot 218CBD7D aus 1,7–2,1 m: +120 als **eine** Erhöhung (nr=12–14)
  = 6 × 20. Aus 6,9 m: +30 = 3 × 10 (nr=20, zweite Stufe, nur ein Teil der Kugeln traf).
- nr=9: Bein bei 1340 Punkten, dann `teile_neu=0x1200` (Stücke 9 und 12 = beide Füße), Rücksetzer bei Index 2 und 3.
  Passt genau zur Kürzung …924F: nur Hand/Fuß kommen durch.
- Das Log des ersten Laufs (11:01–11:2x, Pistole +14) liegt nicht mehr vor (siehe STAND.md). Seine Zahlen stehen in
  treffer-tabelle.md und waffenliste.tsv.

### Die Höhle, wie sie gebaut ist (geprüft) – erster Bau mit 1351 Byte; heutiger Stand in der Nachbesserung unten

Erzeuger `EmitHitCave` in `src/better_gore.cpp`. 1351 Byte, 208 Befehle, mit capstone vollständig zurückgelesen:
`and` 24, `cmp` 29, `jae` 24, `je` 9, `jmp` 31, `jne` 9, `lea` 1, `lock inc` 27, `mov` 9, `or` 32, `test` 13. Kein
`call`/`push`/`pop`/`ret`, kein Präfix 65. Geschriebene Register: rax/eax, r8, r9, rcx (nur der ersetzte Befehl), rdx
(nur `or` mit Stück-Bits), Flags. Ein Stack-Schreiber: `mov [rsp+0x140],r9`.

```
cmp rdx,0xFFFFFFFFFFFF924F ; jne raus
mov rax,[rsp+0x48] ; cmp dword [rax+0x7C],2335D2E1 / CEF2385B / 4C9EF866 ; je raus
lock inc [durchlauf]
mov rax,[rsp+0x58] ; cmp rax,[spieler] ; je spieler
mov r8,[rsp+0xD0] ; test r8,r8 ; jz ohne_zaehler
mov r9,[rsp+0x140]
je Glied i (Bits 0x38 / 0x1C0 / 0xE00 / 0x7000):
    test r9d,Bits ; jz nächstes
    mov eax,[r8+0x118+4*i]
    test r9d,rumpfnahes Stück ; jnz oben        test r9d,mittleres Stück ; jnz mitte
    cmp eax,[Grenze] ; jae ab                   cmp eax,[Bruch-Grenze] ; jae bruch            sonst: unter
    unter:  and r9,~Bits ; lock inc [unter]
    ab:     and r9,~Bits ; or r9,Stück+alles darunter ; or rdx,dieselben Bits ; lock inc [offen]
    bruch:  and r9,~Bits ; or r9,1<<(0xF+2i) bzw. 1<<(0x10+2i) ; lock inc [bruch]
mov [rsp+0x140],r9
raus: lea rcx,[rsp+0xE0] ; jmp 0x1426D8BD9
```

Dazu ein Lauf auf echter CPU [eigene Lösung, Wegwerf-Werkzeug, gelöscht]: die Bytes des echten Erzeugers in einem
Testrahmen (ml64) mit nachgebautem Stack (`[rsp+0x48]`, `+0x58`, `+0xD0`, `+0x140`), 800 000 Fälle gegen ein getrennt
geschriebenes Modell: alle 4096 Kombinationen der zwölf Stück-Bits, Zähler um jede Grenze (±1), vier Masken, fünf
Waffen, Spielfigur, fehlende Komponente, mit und ohne Bruch-Stufe. 0 Abweichungen; rbx, rbp, rsi, rdi, r12–r15, die
drei Slots und die Zähler des Peds unverändert; rcx = rsp+0xE0 am Ausgang.

### Nachbesserung am selben Tag (vor dem ersten Einspielen): Treffer-Liste, MG, Schwelle

**Waffe und Variante des Treffers (belegt, neu disassembliert).** 0x1426D871E: `mov ecx,[r14+0x78] ; mov edx,[r14+0x7C] ;
call 0x1452F7100`. 0x1452F7100: `0x1452F7180(edx)` → Eintrag des Waffen-Speichers, `+0x28` = X; ist ecx = 0 → erste
Variante `[[X+0x110]]`; sonst `0x140540CA0([X+0x110], word [X+0x118], ecx)` = Schleife `cmp [Variante+0x20],r8d`; nicht
gefunden → erste Variante. Das ist derselbe Speicher, den der Mod seit v0.5 liest (X+0x110 Liste, X+0x118 Anzahl,
Variante+0x20 Hash, Variante+0x68 → Gore-Tabelle). → Schlüssel der Höhle: `[E+0x78] << 32 | [E+0x7C]`; der Mod trägt
je Variante mit gesetzter Tabelle (Waffe, Variante) ein und für die erste Variante zusätzlich (Waffe, 0).
Nicht abgedeckt: „Variante nicht gefunden → erste Variante“ – so ein Treffer läuft unverändert durch.

**Höhle jetzt** (1422 Byte, 223 Befehle; `add` 1, `and` 24, `cmp` 30, `dec` 1, `jae` 24, `je` 11, `jmp` 33, `jne` 9,
`lea` 2, `lock inc` 28, `mov` 12, `or` 33, `shl` 1, `test` 14). Neu hinter dem Zähler `durchlauf`:

```
mov r8d,[rax+0x78] ; shl r8,32 ; mov eax,[rax+0x7C] ; or r8,rax
mov r9d,[Anzahl] ; lea rax,[Liste]
suche: test r9d,r9d ; jz fremd ; cmp r8,[rax] ; je unsere ; add rax,8 ; dec r9d ; jmp suche
fremd: lock inc [durchgelassen_fremd] ; jmp raus
unsere: (weiter wie oben: Spielfigur, Zähler-Komponente, Glieder)
```

Geprüft wie oben: capstone (kein call/push/pop/ret, kein gs, Sprungziele nur in der Höhle oder der Rücksprung,
RIP-Zugriffe nur in den eigenen Datenbereich 0x800–0xFFF) und 1 200 000 Fälle gegen ein Modell, 0 Abweichungen
(Listen mit 0/1/2/60/239/240 Einträgen, halbe Schlüssel, Schlüssel hinter dem Listen-Ende).

**MG.** Tabelle 0335A6FD: nur AdB M350 und Goodwin LMG 6 (waffenliste.tsv), beide Schadensart 4, Kennzeichen 0x00 –
mit keiner Waffe der Schadensart 7 geteilt (die liegen alle in 4EE33BD6). Der Mod hatte sie seit v0.5 über die Gruppe
„heavy“ in der Explosions-Klasse (Zuwachs 800, Grenzen ×3, Chance ×2, oberste Stufe offen). Mit `mg = 25` gilt die
Tabelle als Kugel-Tabelle: Zuwachs 25/13/13, Grenzen 5/30/70 und Chancen 1,0/0,3/0,1 wie im Spiel.

**Schwelle und Kopf (belegt).**
- 0x1426D87B2: `add ebx,-5 ; lea rcx,[0x1477B1670] ; lea rdx,[0x1477B1678] ; cmp ebx,2 ; cmovb rdx,rcx` → Index 5/6
  (Kopf) vergleicht mit der Kopf-Schwelle, Index 0–4 mit der Glieder-Schwelle. Die Kopf-Schwelle fasst der Mod nie an.
- 0x1426D8952: H+0xC Bit 0 → Chance 1,0; sonst Chance der Tabelle (0x141ACEE60). Die Tabellen von Pistole, MP,
  Sturmgewehr (23D20805) und DMR haben Chance 0 → unter der Schwelle gewinnt ihr Wurf nie.
- 0x1426D89D2–F3 nach gewonnenem Wurf: `A = [rsp+0x54] ≠ 0 oder H+9 & 8`; `dil = A und (dil_alt == 0 oder H+0xC Bit 0)`.
  dil ≠ 0 → 0x1426E0180 auch für ein Teil ohne Kopf-Tag; 0x1426E0180 setzt Stück 0 (`0x141B77B50(R, 0)`) und Bit 2 bei
  `[+0x18]`. Stück 0 übersteht die Kürzung …924F.
- Folge: eine gesenkte Glieder-Schwelle macht bei Treffern an Rumpf oder Glied (Zähler 40–99) den Wurf sicher und kann
  über diesen Block Stück 0 setzen; bei Waffen, die die Höhle durchlässt (Nahkampf), käme bei 40–99 Punkten ein
  sicherer Wurf dazu. Deshalb Standard `treffer_schwelle=0`. Was A im Spiel bedeutet: weiter **offen**.
- Der Zuwachs gilt je Tabelle für jeden Index (0x1426D8738 → 0x1426D875A, kein Blick auf den Index). Eine gesetzte
  Tabelle ändert also auch, wie schnell Kopf- und Rumpf-Zähler steigen. Trennen ginge nur an der Addition selbst.

### Offen nach dieser Lesung

- Was ein Bruch-Stück (0xF..0x16) sichtbar macht, wenn eine Kugel es setzt (bisher setzt es nur der Fahrzeug-Wurf).
- Ob nach einem Bruch der Abriss am selben Glied sichtbar geht (ein Log-Fall sagt: der Bruch sperrt nichts).
- Bedeutung von `[rsp+0x54]` / H+9 & 8 (Kopf-Weg bei gewonnenem Wurf).
- Ob Zähler-Index (aus H+0x48) und Stück (aus dem Teil-Handle) bei Kugeln immer dasselbe Glied meinen. Wenn nicht,
  vergleicht die Höhle den Zähler des Glieds, zu dem das Stück gehört – nicht den, der gerade gestiegen ist.

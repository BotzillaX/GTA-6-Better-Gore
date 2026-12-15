# Recherche: Fleischbrocken und Stumpf-Knochen verschwinden nach 2–3 s (Lesung, 15.12.2026)

Quelle: `<Spielordner>\game_scarlett_master.exe`, Build 1.0.2.1, Abbild-Basis 0x140000000. Nur gelesen,
nichts geändert, Spiel nicht gestartet. Werkzeug: Python mit capstone + pefile (Wegwerf-Skripte, gelöscht).
Vorarbeit: `recherche-liegenbleiben.md` (nicht wiederholt). Alle Adressen sind Abbild-Adressen.

Kennzeichnung: **belegt** = im Maschinencode gelesen. **[Vermutung]** = Schluss ohne direkten Beleg.

## Soll und Ist

- Soll (Kevin): Brocken/Gehirnstücke und der Knochen am Stumpf bleiben liegen, Dauer und Obergrenze einstellbar.
- Ist (Kevin, im Spiel gesehen): Glied verschwindet; Brocken fliegen, liegen, sind **immer** nach etwa 2–3 s weg; der
  herausragende Knochen am Stumpf verschwindet gleichzeitig. Offene Brüche (Stücke 0xF..0x16) bleiben.
- Prämisse der Vorarbeit „im Abtrenn-Weg entsteht kein Gegenstand“ stimmt für den Abtrenn-Code selbst, **aber nicht
  für den Effekt, den er startet**: die Partikel-Engine der exe hat ein Verhalten `ptxu_GameObject`, das je Partikel
  einen echten Welt-Gegenstand mit Ablaufzeit erzeugt (belegt). Das ist die erste gefundene Stelle, an der eine
  Lebensdauer in Millisekunden an einen Gegenstand geschrieben wird.

## Kurzfassung

| Frage | Ergebnis | Stand |
|---|---|---|
| 1. Was liegt in der Warteschlange, was macht der Abarbeiter? | Auftrag 0x54 Bytes = Kopf des Gore-Auftrags (Opfer, Täter, Lage, Richtung, Teil-Nr., Knochen-Griff). Abarbeiter 0x141BACA80 startet **einen Partikel-Effekt am Knochen** (Regel per Hash aus den geladenen Effekt-Paketen), dazu Ton und Blut-Spritzer. Kein direkter Objekt-Aufruf, kein Decal-Aufruf in dieser Funktion. | belegt |
| 1. Effekt-Hashes | stehen **nicht in der exe**, sondern im geladenen Datensatz `[0x1499A2F70]+0xC8` (Eintrag +4/+8/+0xC). Teil-Schlüssel nachgerechnet: `head`, `torso`, `leftarm`, `leftforearm`, `lefthand`, … `default`. Evolution 0xBCA972D6 = `depth`. | belegt |
| 2. Wo steht die Lebensdauer? | In den **Effekt-Daten**, nicht im Abtrenn-Code. `ptxu_GameObject` (vtable 0x146306870) rechnet sie in 0x142980120 aus: entweder Rest-Lebenszeit des Partikels oder Zufall zwischen `[Verhalten+0x50]` und `[Verhalten+0x54]` (Sekunden) × 1000. Der Wert geht als ms über 0x143357120 → 0x1415267D0 → 0x141526830 in `[Objekt-Baustein+0x18]` = Spielzeit + ms. | belegt |
| 2. Wer löscht? | 0x142BFA3C0 (aus 0x142BFA0A0): `cmp Spielzeit,[Baustein+0x18]` bei 0x142BFA68C. Nach Ablauf ohne Abstandsbedingung (Abstandsklasse dieser Objekte liefert 0). | belegt |
| 2. Höchstzahl | im gelesenen Weg keine feste Zahl gefunden; der Löscher arbeitet mit Budgets je Bild. | offen |
| 3. Stumpf-Knochen | Stumpf-Variante ist dauerhaft (nur Rücksetzer 0x1433AB130). Zeitlich begrenzt ist im ganzen Weg nur die Ausgabe des Effekts, der **nach** der Variante am Knochen gestartet wird (0x1433AAB50 → 0x141B514E0). | belegt / [Vermutung], dass der Knochen dazu gehört |
| 3. Warum bleiben 0xF..0x16? | Sie sind Ped-Zustand (Verwalter-Maske, Variante), kein Effekt-Gegenstand. Im Effekt-Weg bekommen sie nur einen Blut-Effekt aus einer anderen Tabelle (`+0xE0`). | belegt |
| 4. Teil 0x17 / 0x14108C750 | keine Brocken: reiht N Strahl-Proben (0x70 Bytes) in die Blut-Spritzer-Warteschlange 0x14A9AE1C0 ein. | belegt (Einreihen), [Vermutung] Decal |
| 5. Schalter „dauerhaft“ | keiner im Abtrenn-Weg. Im Objekt-Baustein gibt es feste Modi 5 s / 30 s / 60 s / 120 s / eigener Wert; `ptxu_GameObject` benutzt fest „eigener Wert“ (`or edx,0xD` bei 0x1433571B1). | belegt |

Wichtigster Satz: **Die 2–3 s kommen aus den Effekt-Daten; die kleinste Stelle im Code, an der sie als Zahl vorbeikommt,
ist 0x1433571A5 (`mov r8d,[rdi+0x84]`, Lebensdauer in ms), und im Speicher `[Objekt-Baustein+0x18]` je Gegenstand.**
Dass Kevins Brocken wirklich über `ptxu_GameObject` laufen, ist aus der exe allein nicht beweisbar (der Effekt-Inhalt
liegt in den Spieldateien) → [Vermutung, gestützt]; die Messung unten beweist es.

## Belege

### Frage 1 – Warteschlange 0x141B51600 und Abarbeiter 0x141BACA80

**Wer füllt:** 0x141B514E0(Ped, Auftrag, Knochen-Griffe, n). Aufrufer sind die beiden Rückrufe der Stumpf-Anfrage:
0x1433AA98D (`jmp`, in 0x1433AA930, ohne Variante) und 0x1433AAC70 (in 0x1433AAB50, **nach** `call 0x1419E4E60`
= Variante anwenden). Der Auftrag ist der Rückruf-Kontext selbst (`mov rdx,rbx`), also der Kopf des Gore-Auftrags.
- Teile 0xF..0x16 (`add eax,-0xF; cmp eax,7; jbe` bei 0x141B51500): ein Auftrag ohne Knochen-Griff (`jmp 0x141B51600`).
- sonst je Knochen-Griff ein Auftrag; Lage über Ped-vtable +0x110/+0x108 in `[Auftrag+0x40]`, `[Auftrag+0x50]` = Griff >> 48.

**Auftrag (0x54 Bytes, kopiert in 0x141B5169C–0x141B516DC):**

| Versatz | Inhalt | Beleg |
|---|---|---|
| +0x00 / +0x04 | Opfer / Täter (Pool `[0x14ABB6918]`) | 0x141BACAAB, 0x141BACAF7 |
| +0x08 | u32; 0 → kein Auftrag; bei Teil 0x17 Schlüssel für Tabelle `+0xF8` | 0x141B514F0, 0x14589C2B5 |
| +0x10 / +0x20 | Lage / Richtung (auf NaN/Inf geprüft) | 0x141BACF3E, 0x14589C2AB |
| +0x30 | Griff auf Pool `[0x14ABBE940]`; dessen Feld +0x1160 = Datensatz-Schlüssel | 0x141BACC14, 0x141BAD0C7 |
| +0x34 | Teil-Nummer | 0x141BACA9C |
| +0x38 | Hash für Tabelle `+0xE0` (nur Teile 0xF..0x16) | 0x141BACFF2 |
| +0x40..+0x4F | Knochen-Griff (16 Bytes; Wort +0x48 = 0xFFFF → keiner) | 0x141BACB86 |
| +0x50 | u16 | 0x141BACBC9 |

**Kein Feld für Dauer oder Lebenszeit im Auftrag** (belegt).

**Abarbeiter 0x141BACA80** (ganz gelesen, kein gs:-Befehl):
1. Teil 0x17 → `jmp 0x14589C200` (Frage 4).
2. Teil → Gruppen-Index über Tabelle 0x1463FA5EC (0x141BAD0E0), Index → Namens-Hash über 0x146520EF0 (0x1439E3EA0).
   Nachgerechnet (joaat, belegt): 0 `torso`, 1 `head`, 3 `leftarm`, 4 `leftforearm`, 5 `lefthand`, 6 `rightarm`,
   7 `rightforearm`, 8 `righthand`, 9 `leftleg`, 10 `leftlowerleg`, 11 `leftfoot`, 12 `rightleg`, 13 `rightlowerleg`,
   14 `rightfoot`. Nicht gefunden: Index 2 (0x973DE809), 15 (0x063DE6A6), 16 (0x8DA61C38).
   Teil-Nr. → Index: 0,1→1 · 3,4,5→5,4,3 · 6,7,8→8,7,6 · 9,10,11→11,10,9 · 12,13,14→14,13,12 · 0xF..0x16→5,4,8,7,9,10,12,13.
3. Einmal-Sperre je Ped und Knochen: 0x141BAD3C0 (Menge in Baustein(0x14528EE90)+0x298; dieselbe Liste leert der
   Rücksetzer 0x1433AB130) bzw. für 0xF..0x16 0x14589BCA0 (+0x2A8/+0x298). Zusätzlich trägt 0x141BAD100 den Ped in
   die Menge `[0x1499F6F30]` ein.
4. Eintrag wählen: 0x141BAD2E0 → Datensatz 0x144057690(Schlüssel) aus `[[0x1499A2F70]+0xC8]` (sortierte Paare
   Hash/Zeiger, Anzahl u16 bei +0xD0), Ersatz-Schlüssel 0x70627CF8; darin Unter-Eintrag nach Namens-Hash, Ersatz
   0xE4DF46D5 = joaat(`default`) (belegt). Teile 0xF..0x16: 0x141BADE10(`[Auftrag+0x38]`) aus Tabelle `+0xE0`.
5. Würfel `[Eintrag+0]`, Höchstabstand `[Eintrag+0x40]`² (0x141BACD05), dann Effekt-Hash:
   `[Eintrag+4]` normal, `[Eintrag+8]` wenn Wassertiefe > 0 (0x1402E94B0), `[Eintrag+0xC]` wenn Bit 0x20 in
   Baustein(0x144DD7540)+0x10 (0x141BACDE7–0x141BAD05F).
6. **0x141BAD1E0 startet den Effekt:** 0x14108D5B0(Hash) → Regel-Suche 0x1418AC660 über alle geladenen Effekt-Pakete
   (Rückruf 0x142983BD0: `[0x147BBC048+8+i·8]` → `[+0x28]` Wörterbuch: +0x20 Hash-Feld, +0x28 Anzahl, +0x30 Zeiger)
   → Instanz 0x142983CD0 → 0x144ADEAF0. Dann **an Ped + Knochen hängen** 0x144E90590(Instanz, Ped, Knochen-Index),
   Versatz/Drehung `[Eintrag+0x20/+0x30]`, Größe min(50, `[Eintrag+0x44]`·`[0x14A9B0524]`) → `[Instanz+0x35C]`,
   drei Evolutionen über 0x144E90390 (0x122AC9F4, 0xBCA972D6 = `depth`, 0xCB9785A6), `[Instanz+0x3FC]` = `[Ped+0xA0]`
   (0x1452303E0), Start 0x140B6C9D0 (liest Regel-Dauer `[Regel+0x80]`/`[Regel+0x84]` → `[Instanz+0x360]`).
7. Ton 0x141564C90 (`[Eintrag+0x54]` Chance, `+0x58` Hash); Blut am Täter 0x14589BDE0 (ruft ebenfalls 0x14108C750).

**Effekt-Hashes gegen Namen rechnen:** nicht möglich aus der exe – die Hashes stehen nur im geladenen Datensatz
(Spieldateien). `blood_compound_fracture_arterial_spurt` und ähnliche Namen kommen als Hash in der exe nicht vor
(geprüft: 0 Treffer). Die Messung unten loggt die echten Hashes.

**Partikel-Engine in der exe (belegt):** Klassennamen als Text vorhanden, u. a. `ptxu_Collision`, `ptxu_Age`,
`ptxd_Model`, `ptxu_Decal`, **`ptxu_GameObject`** (Datei-Versatz 0x6779B14); Eigenschafts-Hashes wie
`ptxEmitterRule:m_particleLifeKFP` = 0x9FC4652B stehen im Start-Code 0x144ACF8D0 (0x144ACFB36).

### Frage 2 – Lebensdauer und Aufräumen

**`ptxu_GameObject`** – vtable 0x146306870 (Name 0x1429800D0, Kennung 0xE6C14F59 bei 0x1429800E0).
Felder (aus Rücksetzen 0x14297FFF0 und Spawn 0x142980120):

| Versatz | Inhalt | Beleg |
|---|---|---|
| +0x08 / +0x10 | Liste Modell-Verweise / Anzahl u16 | 0x142980169, 0x14298059D |
| +0x18 / +0x20 | Gewichte für die Auswahl (0x144ADAB50) | 0x14298017D |
| +0x48 | Modus: 0 = beim Entstehen des Partikels (0x1429800F0), 1 = im Update für markierte Partikel (0x141FB9080) | 0x1429800F5, 0x141FB9089 |
| +0x4C | Schalter: Bit 2 → Byte im Spawn-Auftrag (wird Baustein-Schalter Bit 6), Bit 4 → Zufalls-Drehimpuls | 0x142980412, 0x1429806E7 |
| **+0x50 / +0x54** | **Lebensdauer min / max in Sekunden** (Vorgabe 5,0 / 10,0 aus 0x146163130) | 0x14298064A, 0x142980087 |
| +0x58 | float, landet als u16 in `[Objekt+0x88]` | 0x14298070D, 0x1433571CB |

**Entscheidungsstelle der Dauer (0x1429805E2):**

```
0x1429805E2  test byte ptr [rdi + 0x8b], 0x20          ; rdi = Partikel (0xB0 Bytes)
0x142980607  jne 0x14298063e
; Zweig A (Bit aus): Rest-Lebenszeit des Partikels
0x14298061B  vsubss xmm0, xmm1, xmm0                   ; 1 - [Partikel+0x1C]
0x142980623  vmulss xmm1, xmm1, [rip+0x37d95fd]        ; ->0x146159C28 = 1000.0
0x142980634  vdivss xmm0, xmm0, [rdi + 0x98]
; Zweig B (Bit an): Zufall zwischen min und max
0x14298064A  vmovss xmm0, [rsi + 0x50]
0x14298064F  vmovss xmm1, [rsi + 0x54]
0x142980699  vmulss xmm0, xmm2, [rip+0x37d9587]        ; ->0x146159C28 = 1000.0
0x1429806A9  vcvttss2si rbx, xmm0                      ; ms
0x14298070A  mov dword ptr [rdi + 4], ebx              ; Spawn-Auftrag +0x84
0x14298071B  call qword ptr [rax + 0x1c0]              ; Spiel-Schnittstelle [0x146B16378] -> 0x143356F60
```
- Modus 0 ruft den Spawn und setzt das Bit erst danach (`or byte [rsi+0x8b],0x20`, 0x142980112) → Zweig A.
- Modus 1 ruft ihn nur für Partikel mit `(Wort[+0x8A] & 0x2400) == 0x2000` (0x141FB9159) → Zweig B.
- Welcher Modus bei den Gore-Effekten gilt und wer das Bit 0x2000 setzt: **offen** (Daten bzw. nicht gelesen).
- [Vermutung] `[Partikel+0x98]` = Kehrwert der Partikel-Lebenszeit; diese käme aus `m_particleLifeKFP` der Emitter-Regel.

**Weg des ms-Werts (belegt):** 0x143356F60 → 0x143357030 (asynchrone Objekt-Anfrage 0x14086E840 / 0x141276FA0,
Kontext 0x90 Bytes) → Fertig-Rückruf **0x143357120**:

```
0x143357169  vmovaps xmm0, [rdi + 0x60]   -> 0x1401E3B80   ; Geschwindigkeit
0x143357182  vmovaps xmm0, [rdi + 0x70]   -> 0x1416FF9F0   ; Drehimpuls
0x14335719E  movzx edx, byte ptr [rdi + 0x8c]
0x1433571A5  mov r8d, dword ptr [rdi + 0x84]               ; Lebensdauer ms   (44 8B 87 84 00 00 00)
0x1433571AE  shl edx, 6
0x1433571B1  or edx, 0xd                                   ; Schalter         (83 CA 0D)
0x1433571B4  call 0x1415267d0
0x1433571D2  mov edx, [rdi + 0x80]  -> jmp 0x14509C0B0     ; Zuordnung zu [Instanz+0x3FC] = [Ped+0xA0], Bedeutung offen
```
0x1415267D0(Objekt-Id, Schalter, ms) → Baustein über 0x1450449C0 (nur Entity-Art 4 = Objekt, Spalte 6, Pool
`[0x14ABBE040]`) → **0x141526830**: `[Baustein+0x18]` = Spielzeit `[0x14ABBEF40]` + Dauer, `[Baustein+0x1C]` = Schalter & 0x7F.
Dauer nach Schalter & 7 (Sprungtabelle 0x146759D0C): 1 → 5000, 2 → 30000, 3 → 60000, 4 → 120000, **5 → übergebener Wert**.
0x1415267D0 hat 34 Aufrufer (allgemeine Funktion, **keine Patch-Stelle**).

**Löscher 0x142BFA3C0** (einziger Aufrufer 0x142BFA2FE in 0x142BFA0A0, läuft über Pool `[0x14AAD4590]`; kein gs:-Befehl):

```
0x142BFA677  vucomiss xmm6, [0x146162464]      ; Abstand² > 90000 (300 m) -> Ergebnis 3
0x142BFA685  mov r15d, [0x14ABBEF40]           ; Spielzeit
0x142BFA68C  cmp r15d, dword ptr [r14 + 0x18]
0x142BFA690  jbe 0x142bfac87                   ; noch nicht abgelaufen -> bleibt
0x142BFA696  mov bl, byte ptr [r14 + 0x1c]
0x142BFA69F  call 0x1420763d0                  ; Abstandsklasse (Schalter>>3)&7: 0 eigener Wert, 2..5 = 100/20/200/300 m, sonst 0
0x142BFA6A8  jbe 0x142bfac50                   ; Abstand² >= Grenze -> löschen prüfen
0x142BFAC65  test bl, 0x40 / 0x142BFAC70 call 0x1413c2f40 / cmp r15d, eax / jbe bleibt
```
- Dieser Zweig gilt nur für Objekt-Arten 2 und 3 (`bt 0xC` über Bits 1..5 von `[Objekt+0xB4]`) und wenn
  `[Objekt+0xCC]` in den unteren 22 Bit ganz gesetzt ist (0x144FBBE40).
- Schalter 0xD → Abstandsklasse 1 → 0x1420763D0 liefert 0 → nach Ablauf zählt **kein Abstand** mehr. Das passt zu „immer“.
- Ohne Bit 6 zusätzlich: Spielzeit > `[x+0x60]` + 4000 (Art 2) bzw. + 10000 (Art 3) (0x1413C2F70). Was `[x+0x60]` ist: offen.
- Ergebnis ≠ 0 → Eintrag (Objekt, Grund) in eine Löschliste (0x141FCDAB0), mit Zählern je Bild (r13, edi).
- Kein Ausblenden/Alpha in diesem Weg gesehen (offen, ob das Löschen selbst blendet).

**Konstanten:**

| Adresse | Wert | Leser | Folge |
|---|---|---|---|
| 0x146159C28 | 1000.0 | 1479 | geteilt → nie ändern; nur disp32 der Lade-Befehle 0x142980627 / 0x14298069D |
| 0x146163130 | 5.0 / 10.0 (Vorgabe min/max) | 7 | geteilt, außerdem nur Vorgabe vor dem Laden der Daten |
| 0x146162464 | 90000.0 (300 m²) | geteilt (mind. 2 Stellen gesehen) | nicht ändern |
| 0x146759D0C | Sprungtabelle Modi | 1 Funktion, 34 Aufrufer | nicht ändern |

**Kommt die Dauer aus den Spieldateien?** Ja, in beiden Zweigen (belegt, dass sie aus dem Verhaltens-Objekt bzw. dem
Partikel gelesen wird; der Zahlenwert 2–3 s selbst steht nicht in der exe). Zur Laufzeit änderbar: `[Verhalten+0x50/+0x54]`
ist ein einfaches float-Paar im geladenen Effekt-Paket (Zweig B). Für Zweig A müsste die Partikel-Lebenszeit der
Emitter-Regel geändert werden; deren Versatz ist **nicht gelesen**.

### Frage 3 – Stumpf-Knochen, und warum 0xF..0x16 bleiben

- Stumpf-Variante: 0x1409956D0 würfelt (Startwert `[Ped+0xF8]`+0xDEAD) eine von `[TD+0x14]` Varianten, Schlüssel nach
  Ped-Art (Ersatz 0xBCD99747, dann 0x1D632BA1); Anfrage 0x1407A0E80 (Art 0x20); Rückruf 0x1433AAB50 wendet sie mit
  0x1419E4E60 an. **Kein Zeitfeld, kein Rückbau außer 0x1433AB130** (belegt, wie Vorarbeit).
- Angehängte Gegenstände (0x1433AA600): werden sofort gelöscht oder abgelöst – nichts mit 2–3 s (Vorarbeit, belegt).
- Zeitlich begrenzt ist nur der Effekt, der direkt nach der Variante **am Knochen hängend** gestartet wird
  (0x1433AAC70 → Abarbeiter → 0x144E90590).
- [Vermutung, gestützt durch „gleichzeitig weg“] Der herausragende Knochen ist Ausgabe desselben Effekts: entweder
  ein Modell-Partikel (`ptxd_Model`, hängt am Knochen, lebt so lange wie das Partikel) oder ein `ptxu_GameObject`.
  Welches von beiden: offen – die Messung trennt das (zählt der Knochen als Objekt oder nicht).
- Stücke 0xF..0x16 bleiben, weil sie **Ped-Zustand** sind (Stück-Maske im Verwalter, Variante). Im Effekt-Weg ist ihr
  einziger Unterschied: eigene Tabelle `+0xE0`, eigener Einmal-Merker, kein Knochen-Griff. Die Entscheidungsstelle ist
  also nicht ein Schalter „dauerhaft“, sondern: **Ped-Zustand (bleibt) gegen Effekt-Ausgabe (hat Ablaufzeit).**

### Frage 4 – 0x14589C200 / 0x14108C750 (Teil 0x17)

- 0x14589C200: Eintrag 0x141BAE1C0(`[Auftrag+8]`) aus Tabelle `+0xF8`; Abstände `[e+4]`², `[e+0xC]`·`[0x14A9B050C]`;
  Definition 0x14108C650(`[e+8]`) aus Tabelle `+0x20`. Anzahl = `[def+0x44]` + Zufall·(`[def+0x45]` − `[def+0x44]`),
  je Durchlauf Zufallsrichtung (Streuung `[def+0x48]`, Weite `[def+0x4C]`·`[e+0x10]`) → 0x14108C750.
  Danach (0x14589C613) Töne `[e+0x14]`/`[e+0x18]` je nach Material.
- 0x14108C750 (ganz gelesen, kein gs:-Befehl): startet eine Strahl-Probe (0x1407713A0, Maske 0x20060034C2) und legt
  einen 0x70-Byte-Auftrag (Opfer, Täter, vier Vektoren, Definition, drei floats, Proben-Griff) in die sperrfreie
  Warteschlange 0x14A9AE1C0 (Daten 0x14A9AE1C8, Schrittweite 0x14A9AE1D4, wartend 0x14A9AE1D8). Abnehmer 0x140F71220.
  Weitere Aufrufer: 0x140F71BA9, 0x14108C558, 0x14589C1B8 (Blut am Täter).
- **Kein Objekt, kein Partikel-Brocken.** [Vermutung, gestützt] Blut-Spritzer, die als Decal auf die getroffene
  Fläche kommen. Abnehmer 0x140F71220 (752 Zeilen) nur überflogen; eine Lebensdauer dieser Spritzer ist nicht gelesen.

### Frage 5 – Schalter „dauerhaft“

- Im Abtrenn-/Effekt-Weg: keiner. Es gibt nur Chance, Höchstabstand, Einmal-Sperre je Knochen und zwei globale
  Sperren für neue Effekte (`[0x14ABBE2E0]`, `[0x14ABBE2E1]`, 0x142983CD6). Keine Gore-/Qualitäts-Einstellung gelesen.
- Im Objekt-Baustein: Modi 1..4 = feste Dauer (5/30/60/120 s), 5 = eigener Wert. Kein Modus „nie“. Schalter Bit 6
  (aus `[Verhalten+0x4C]` Bit 2) ändert nur die Zusatzbedingung nach Ablauf, nicht die Dauer.
- „Dauerhaft“ im Sinn von „nie aufräumen“ wäre nur außerhalb dieses Zweigs möglich (z. B. Missions-Objekt:
  `[Objekt+0xCC]` nicht ganz gesetzt → der Zeit-Zweig wird nicht erreicht, 0x142BFA5B9). Nicht weiter gelesen.

## Vermutung

1. [Vermutung, gestützt] Kevins Brocken/Gehirnstücke sind Welt-Objekte aus `ptxu_GameObject` (fliegen mit Physik,
   bleiben liegen, sind nach fester Zeit weg, unabhängig vom Abstand – genau das Verhalten des gelesenen Wegs).
2. [Vermutung] 2–3 s = Zufall zwischen min und max (Zweig B) oder die Partikel-Lebenszeit (Zweig A).
3. [Vermutung] Der Stumpf-Knochen ist ein Modell-Partikel desselben Effekts.
4. [Vermutung] Teil 0x17 = Blut-Spritzer-Decals.

## Offen (wo weiterlesen)

| Offen | Weiterlesen bei |
|---|---|
| Ob die Gore-Effekte `ptxu_GameObject` enthalten, Modus, min/max | nur im laufenden Spiel (Messung) oder in den Effekt-Paketen der Spieldateien |
| Wer Partikel-Bit 0x2000 (`+0x8A`) setzt | Schreiber von `or word [x+0x8a],0x2000` in der Partikel-Engine (um 0x144AD…/0x1429…) |
| Versatz der Partikel-Lebenszeit in der Emitter-Regel, Bedeutung `[Partikel+0x98]` | Start-Code 0x144ACF8D0 (Liste der Eigenschafts-Hashes ab 0x14A924980), Leser von `[Partikel+0x98]` |
| Höchstzahl gleichzeitiger Objekte / Partikel | 0x141276FA0 (Objekt-Anfrage), 0x142BFA0A0 (Budgets), 0x1407B8090 (Instanz-Vergabe) |
| `[x+0x60]` in 0x1413C2F40, Ergebnis-Codes 1/2/3 | 0x144E34260, Sprungtabelle in 0x142BFA0A0 (0x142BFA307) |
| 0x14509C0B0 / 0x14509C0F0 (Zuordnung Objekt ↔ `[Ped+0xA0]`) | ganze Funktion (51 Aufrufer) |
| Abnehmer der Blut-Warteschlange | 0x140F71220, 0x140F73810, 0x140F7A970 |
| Hashes 0x973DE809, 0x063DE6A6, 0x8DA61C38, 0x70627CF8, 0x122AC9F4, 0xCB9785A6 | weitere Namens-Kandidaten rechnen |
| Zweiter Ausführer 0x141E6D1D0 | nur überflogen: gleicher Aufbau, Knochen-Hash 0x34C53E77, reiht bei 0x141E6D454 denselben Auftrag ein |

## Messung im laufenden Spiel (vor jedem Bau)

Haben wir das schon? Teilweise: der Mod liest Verwalter und Spielzeit, `world_get_all` zählt Objekte. Neu sind nur
Lese-Zeilen. Fremdes Werkzeug, das diese Felder kennt: keines bekannt. Alles nur lesen, mit Drossel.

1. **Einmal nach dem Laden** – Zeile je `ptxu_GameObject`-Verhalten. Finden: Speicher nach dem 8-Byte-Wert
   0x146306870 (vtable) durchsuchen [eigene Loesung; Baustein: vtable-Adresse belegt].
   `BROCKEN-FX beh=<adr> modus=<+0x48> schalter=<+0x4C hex> min=<+0x50> max=<+0x54> modelle=<+0x10>`
   → Ja/Nein: gibt es Einträge mit min/max um 2–3? Dann Zweig B und Kandidat 2.
2. **Beim Abtrennen** (Verwalter-Maske ändert sich) und danach alle 250 ms für 15 s:
   `BROCKEN t=<[0x14ABBEF40]> ped=<lo:hi> obj5m=<n>` und je **neuem** Objekt im 5-m-Umkreis:
   `BROCKEN-OBJ id=<hex> art=<Bits 1..5 von [Objekt+0xB4]> cc=<[Objekt+0xCC] hex> ablauf=<[Baustein+0x18]> rest=<ablauf−t> schalter=<[Baustein+0x1C] hex>`
   Baustein wie 0x1450449C0: Id & 0x3E0000 == 0x80000; Platz = u16 `[[0x14ABBE030] + ((Id&0x1FFFF)·[0x14ABBE024]+6)·2]`
   (0xFFFF = keiner); Baustein = `[[0x14ABBE040]+0x60]` + Platz · `[[0x14ABBE040]+0x68]`.
3. Kevin sagt nur: „Brocken weg bei Sekunde X“, „Knochen weg bei Sekunde X“.

| Beobachtung | Schluss |
|---|---|
| `obj5m` steigt beim Abtrennen, neue Objekte haben `schalter` & 7 = 5 und `rest` ≈ 2000–3000, verschwinden bei `rest` ≤ 0 | Brocken = `ptxu_GameObject` → Kandidaten 1–3 wirken |
| `obj5m` bleibt gleich, Brocken trotzdem sichtbar | Brocken = reine Modell-Partikel → nur Effekt-Daten (Partikel-Lebenszeit) helfen; Kandidaten 1–3 wirkungslos |
| Knochen verschwindet, ohne dass ein Objekt verschwindet | Knochen = Modell-Partikel am Stumpf (eigener, noch offener Hebel) |
| `rest` groß, Objekte trotzdem nach 2–3 s weg | anderer Löschweg (300-m-Grenze scheidet aus) → 0x142BFA0A0 weiterlesen |

## Kandidaten (kleinste zuerst; Abwägung entscheidet Kevin)

| # | Stelle | Änderung | Wirkung | Preis | Rückweg |
|---|---|---|---|---|---|
| 0 | Mod, nur Log | Messzeilen oben | beweist Objekt oder Partikel, Modus, echte Dauer | ein Testlauf; einmaliger Speicher-Suchlauf nach dem Laden (Last ansagen) | Schalter aus |
| 1 | Wert im Speicher je Gegenstand: `[Objekt-Baustein+0x18]` (u32 Ablaufzeit) | Mod setzt für neue Objekte im Umkreis der Abtrenn-Stelle Ablauf = Spielzeit + ini-Dauer; hält eine eigene Liste mit Obergrenze, ältestes bekommt Ablauf = jetzt | nur Gore-Brocken, Dauer **und Obergrenze** einstellbar; kein Spielcode geändert | Objektliste alle 250 ms lesen (Kosten messen); trifft auch fremde Kurzzeit-Objekte im Umkreis; weiter als 300 m löscht das Spiel trotzdem; wirkt nicht auf Modell-Partikel (Knochen?) | nichts mehr schreiben, Werte laufen ab |
| 2 | Wert in den Effekt-Daten: `[Verhalten+0x50]` / `[+0x54]` (float, Sekunden) der in der Messung gefundenen Gore-Verhalten | min/max hochsetzen | alle Brocken dieses Effekts leben länger, ohne Arbeit je Bild | **nur wenn Modus 1** (Zweig B); keine Obergrenze (Pool-Grenze unbekannt); gilt für jeden Ped; Adresse ändert sich, wenn das Paket neu geladen wird → vtable + alte Werte vor dem Schreiben prüfen | alte Werte zurückschreiben |
| 3a | Code, 8 Bytes je Stelle: disp32 bei 0x14298069D (Zweig B) und 0x142980627 (Zweig A) | Lade-Befehl auf vorhandene Konstante 10000.0 (0x146159C54) umbiegen: disp32 0x037D9587 → 0x037D95B3 bzw. 0x037D95FD → 0x037D9629 | Lebensdauer ×10 für **alle** `ptxu_GameObject`-Objekte | global (jeder Effekt mit Objekt-Partikeln), nur Faktor 10, keine Obergrenze | 4 Bytes zurück |
| 3b | Code, 7 Bytes: 0x1433571A5 `44 8B 87 84 00 00 00` → `41 B8 <ms u32> 90` (`mov r8d,imm32; nop`) | feste Dauer in ms aus der ini | wie 3a, aber frei einstellbar | global, keine Obergrenze, Streuung min/max geht verloren | 7 Bytes zurück |
| 3c | Code, 1 Byte: 0x1433571B3 `0D` → `0C` / `0B` / `0A` | Modus 4 / 3 / 2 = 120 / 60 / 30 s fest | wie 3b mit Spiel-eigenen Stufen | global, nur drei Stufen | 1 Byte zurück |

Geprüft für 3a–3c: beide Funktionen ohne gs:-Befehl (Präfix 65); kein RIP-relativer Teil in 0x1433571A5–0x1433571B3;
kein rel32-Sprung in die geänderten Bytes (ganze .text durchsucht), einziger Sprung in 0x143357120 zielt auf 0x14335719E.
Vor dem Bau Live-Bytes lesen.

Nicht geeignet (belegt): Konstante 1000.0 (0x146159C28, 1479 Leser); Vorgabe 5.0/10.0 (0x146163130, 7 Leser, wird von
den geladenen Daten überschrieben); Löscher-Vergleich 0x142BFA68C und Setzer 0x141526830 (gelten für alle
Kurzzeit-Objekte des Spiels); Auftrag/Datensatz des Abarbeiters (enthält keine Dauer).

Reihenfolge-Vorschlag: 0 (Messung) → 1, falls Objekte bestätigt und Obergrenze gewünscht → sonst 2 → 3 nur, wenn 1 und 2
nicht reichen. Für den Stumpf-Knochen gibt es erst nach der Messung einen Kandidaten.

## Lesung 15.12. – direkter Weg zu den Verhalten (für Kandidat 2, gebaut in v0.19.0)

Frage: Kommt man an die `ptxu_GameObject`-Verhalten ohne Speicher-Suchlauf (der Suchlauf der Mess-Version machte
Lags)? Ja – auf dem Weg, den das Spiel selbst geht. Werkzeug: capstone + pefile auf der exe, nur gelesen. Die
`brocken-fx`-Zeilen des ersten Laufs von v0.16.2 gibt es nicht mehr (Log verloren, siehe STAND.md); welche Verhalten
zu den Fleischbrocken gehören und welchen Modus sie haben, ist deshalb **nicht** bekannt.

### Belegt (exe)

| Baustein | Lage | Stelle |
|---|---|---|
| Paket-Verzeichnis | 256 Plätze. Masken „belegt“ 0x147BBBC00 und „im Abbau“ 0x147BBBC20 (je 4 × u64, 0x20 auseinander); das Spiel nimmt `~im_Abbau & belegt` | 0x1455B39D9–E9, zweites Wort 0x1455B3A26 |
| Paket-Zeiger | `P = [0x147BBC048 + Platz*8 + 8]` | 0x142983BD6–DD |
| Verzeichnisse im Paket | P+0x28 (Effekt-Regeln), P+0x30, **P+0x38 = Partikel-Regeln**. Aufbau: `[D+0x20]` Schlüssel (u32, sortiert, binäre Suche), `[D+0x30]` Zeiger, u16 Anzahl `[D+0x28]` / `[D+0x38]` | 0x142983BE2–C2F, 0x1418C7F87–FAE |
| Partikel-Regel R | `[R+0x188]` Zeiger auf die Verhalten, u16 Anzahl `[R+0x190]`, `[R+0x420] = P` (Rück-Zeiger, beim Einhängen gesetzt) | 0x1409CA879, 0x1409CA8E2–90F |
| Art-Maske | qword `[R+0x180]`: ein Bit je Verhaltens-Art; Platz in der Liste = Anzahl der gesetzten Bits darunter (`bzhi` + `popcnt`) | 0x140126A92–AA7, 0x144AD9A5A–78, 0x1401805FE–619 |
| Art-Nummern | Anmeldung über 0x141C29AD0 (in 0x14577C680 / 0x145915250): **ptxu_GameObject = 26** (Platzier-Funktion 0x1418AB370); Decal 21, Liquid 22, Light 23, FogVolume 24, CloudVolume 25, Collision 16, AnimateTexture 17, Colour 19; ptxd_Sprite 27, Trail 28, Model 29 | 0x14577C680, 0x145915250 |
| Welcher Zweig liest min / max | 0x1429805E2 `test byte [Partikel+0x8B],0x20`: Modus 0 (0x1429800F0 setzt das Bit) → Zweig A = Rest-Lebenszeit des Partikels, `[B+0x50]` / `[B+0x54]` werden **nicht** gelesen; Modus 1 (0x141FB9089 / 0x141FB9159) → Zweig B liest beide | 0x142980120 |

Signaturen (je genau 1 Treffer in der exe, kein Byte 65): Paket-Tabelle `56 57 53 0F B7 C2 4C 8D 05 ?? ?? ?? ?? 49 8B 44
C0 08 48 8B 50 28 B0 01 44 0F B7 42 28`; Masken `48 8B 05 ?? ?? ?? ?? C4 E2 F8 F2 1D ?? ?? ?? ?? 48 89 CE 74 38 F3 48 0F
BC FB 4C 8D 35 ?? ?? ?? ??`; Regel-Schleife `66 83 BE 90 01 00 00 00 74 25 31 DB 48 8B 86 88 01 00 00 48 89 F2 48 8B 0C
D8 48 8B 01 FF 50 08`; Paket-Schleife `48 8B 7E 38 66 83 7F 38 00 74 1E 31 DB 48 8B 47 30 48 89 F2 48 8B 0C D8 E8`.

### Nicht belegt
- Dass der Weg im **laufenden** Spiel dieselben Objekte liefert wie der Suchlauf von v0.16.2 (kein Speicherabbild zum
  Gegenprüfen). Der Mod prüft deshalb jedes Glied: Rück-Zeiger der Regel, vtable des Verhaltens, plausible Werte; der
  erste Lauf zählt Verhalten in Regeln ohne Bit 26 (`ohne_kennbit`, soll 0 sein).
- Dass die Brocken-Effekte Modus 1 haben. Bei Modus 0 wirkt Kandidat 2 nicht (Zeile `modus0=N`).
- [Vermutung] Der Schlüssel `[D+0x20][i]` gehört auch im Verzeichnis P+0x38 zur Regel `[D+0x30][i]` (gelesen ist das
  nur für P+0x28). Der Mod schreibt ihn nur ins Log (`regel_schluessel=`), er entscheidet nichts.
- Höchstzahl der Objekte (Pool): weiter offen.

## Lesung 15.12. (2) – Modus 2, Modus 0 und die Stelle 0x1433571A5 (gebaut in v0.20.0)

Soll: Brocken und Knochen bleiben rund 60 s. Ist (Lauf v0.19.0): 43 von 46 Verhalten haben Modus 2, 3 haben Modus 0
(Regel 190 / 319 / 1465, Schlüssel 0x1C641CB0, 0x3613D00F, 0xEEE8C1B2), keines Modus 1 → der Daten-Weg von v0.19 hat
nichts gesetzt.

### Belegt (exe, capstone)
- vtable von ptxu_GameObject 0x146306870: nur vt[11] = 0x1429800F0 (`cmp [rcx+0x48],0`, Modus 0, beim Start des
  Partikels) und vt[13] = 0x141FB9080 (`cmp [rcx+0x48],1`, Modus 1, Schleife) lesen +0x48. vt[8] setzt es zurück,
  vt[12] und vt[14]–[18] sind `ret`, vt[10] gibt 0x803 zurück. Kein `cmp [reg+0x48],2` im Partikel-Code.
- Der Spawn 0x142980120 hat genau 2 Aufrufer (0x14298010D, 0x141FB916D), keinen Daten-Zeiger, keinen Sprung von
  außen → **Modus 2 legt nie einen Gegenstand in die Welt.** min / max werden bei Modus 2 nicht gelesen.
- Die zwei Leser der Art 26 (0x14082AD00, 0x144F38960) lesen nur `[B+0x4C] & 1` und die Modell-Listen (`[B+0x18]` /
  `[B+0x20]`, `[B+0x28]` / `[B+0x30]`) zum Zeichnen; ihre Aufrufer erreichen in Tiefe 4 keine Funktion, die
  Gegenstände anlegt oder Lebenszeit setzt.
- Modus 0: Spawn beim Start des Partikels, Zeit = Rest-Leben des Partikels (Zweig A) → läuft über 0x1433571A5.
- Weg: Spawn 0x142980120 → Schnittstelle 0x146B16378 Platz +0x1C0 (94 Code-Verweise auf die Schnittstelle, genau einer
  mit `call [rax+0x1C0]`: 0x14298071B) → 0x143356F60 (nur aus Tabelle 0x1463F9E90) → 0x143357030 → 0x143357120 (nur
  von 0x1433570CA) → 0x1433571A5 `mov r8d,[rdi+0x84]` → 0x1415267D0(id, flags | 0xD, ms). Kein Sprung von außen in
  0x143356F60–0x1433571F0. **Jeder Gegenstand aus Modus 0 und 1 läuft über diese Stelle, und nichts anderes im Spiel.**
- 0x1415267D0 → 0x141526830: `flags & 7` = 5 → Sprungtabelle Platz 4 → 0x14152687D `mov r9d,r8d`; Ablauf = Spielzeit
  + ms nach `[obj+0x18]`. Die anderen Plätze sind feste Zeiten (5 s, 30 s, 60 s, 120 s). 0 ms heißt „sofort
  abgelaufen“, nicht „für immer“.
- Stelle: Signatur `0F B6 97 8C 00 00 00 44 8B 87 84 00 00 00 89 D9 C1 E2 06 83 CA 0D E8 ?? ?? ?? ?? C4 E1 FA 2C 87 88
  00 00 00` 1 Treffer (0x14335719E, Stelle +7), kein 0x65, nichts RIP-relatives in den 7 Bytes, kein Sprung in
  0x1433571A6–AB (einziges inneres Sprungziel: 0x14335719E). rax ist frei (0x1450449C0 beginnt mit `mov eax,ecx`),
  die Flags sind frei (`shl` / `or` folgen).

### Gebaut in v0.20.0 (ini `brocken_bleiben_code=1`, gilt bei `brocken_bleiben_s` > 0)
Höhle an 0x1433571A5 (7 Bytes `44 8B 87 84 00 00 00` → `jmp` + 2 `nop`): ersetzter Befehl, Zähler „Gegenstände“ + 1,
Original-ms merken, r8d = max(r8d, Ziel-ms) ohne Vorzeichen, Zähler „verlängert“ + 1, zurück. Kandidat 3b als
Variante, die nur verlängert [eigene Lösung aus belegten Bausteinen: Höhlen-Technik v0.14 / v0.16.1 / v0.17 / v0.19].
Die echten Bytes liefen auf der CPU: 0, 1, 4500, 59999, 60000, 60001, 600000, 0x7FFFFFFF, 0x80000000, 0xFFFFFFFF bei
Ziel 60000 – Ergebnis und beide Zähler stimmen.

### Nicht belegt
- **Ob Kevins Gore-Brocken Modus 0 oder Modus 2 sind.** Sind sie Modus 2, sind sie reine Modell-Partikel und leben so
  lange wie der Partikel; dann wirkt weder der Daten-Weg noch die Höhle. Beweis ist der Zähler
  `bilanz-brocken-bleiben: weg=code … gegenstaende=N verlaengert=M`: steigt er beim Abtrennen nicht, sind es Partikel.
- [Vermutung] Kevins 4–5 / 7 / 12 s passen zu min / max der Modus-2-Verhalten, aber die werden bei Modus 2 nicht
  gelesen. Für Modus-2-Brocken fehlt: die Stelle, an der das Partikel-Leben der Regel gesetzt wird (Lebenszeit-
  Verhalten der Regel), und ob ein Partikel 60 s leben darf (Pool-Grenze der Partikel).
- Höchstzahl der Gegenstände (Pool): weiter offen. Die Höhle hat keine Obergrenze der Anzahl.

## Lesung 15.12. (3) – die Brocken sind Modell-Partikel; ihre Lebenszeit steht in der Emitter-Regel

Soll: Brocken, Knochen, Gehirn bleiben rund 60 s. Ist (Lauf v0.20.0): Höhle an 0x1433571A5 zählt `gegenstaende=0`,
obwohl Kevin Brocken sah (2–3 s / 4–5 s / ~7 s / 12 s). Also sind die Brocken keine Welt-Gegenstände. Werkzeug:
capstone + pefile auf der exe, nur gelesen (Wegwerf-Skripte gelöscht). rea nicht benutzt (exe zu groß, wie bisher).

### Belegt (exe)

**Was Modus 2 ist**
- Die Verhaltens-Klasse ist 0x60 Bytes groß (vt[0] 0x145829960 gibt 0x60 frei). Alle vtable-Plätze gelesen: nur der
  Spawn 0x142980120 liest `[B+0x50]` / `[B+0x54]`, und den rufen nur vt[11] (Modus 0) und vt[13] (Modus 1).
  **Bei Modus 2 liest nichts in der exe min / max.** Dass die Zahlen zu Kevins Zeiten passen, ist kein Code-Zusammenhang.
- Die zwei Leser der Art 26 holen nur Modell-Listen, und nur wenn `[B+0x4C] & 1`:
  0x14082AD00 → `[B+0x18]` / u16 `[B+0x20]`, sonst die Liste der Regel `[R+0x3D0]` / `[R+0x3D8]`. Einziger Aufrufer:
  der Partikel-Start 0x144ADA36E, nur wenn `byte [R+0x411] == 1` (Zeichen-Art Modell); 0x144ADAB50 würfelt daraus das
  Modell → `[Partikel+0x7A..0x7C]`.
  0x144F38960 → `[B+0x28]` / u16 `[B+0x30]`, sonst `[R+0x3C0]` / `[R+0x3C8]`. Aufrufer u. a. 0x1404AAD1B in
  0x1404AA530 = vt[15] von `ptxd_Model` (vtable 0x1466D17A0), also das Zeichnen.
  → **Modus 2 = „liefere nur die Modelle“: der Partikel selbst wird als Modell gezeichnet, es entsteht kein Gegenstand.**
- Modus 0 (0x1429800F0): Gegenstand beim Start, danach `or byte [Partikel+0x8B],0x20` = Partikel sofort tot.
  Modus 1 (0x141FB9159): Gegenstand, wenn der Partikel gerade gestorben ist (`(Wort[+0x8A] & 0x2400) == 0x2000`).
  Bit 0x2000 = „tot“; gesetzt von `ptxu_Age` (unten).

**Wo ein Partikel seine Lebenszeit bekommt** – Partikel-Start 0x144AD9DD0 (Aufrufer 0x140C6C2D1, 0x144AD9A4E; kein gs:)
- `rbx` = Emitter-Instanz EI; `[EI+0x88]` = Emitter-Regel ER, `[EI+0x90]` = Partikel-Regel R, `[EI+0x268]` = Zeit des
  Emitters 0..1.
- `[ER+0x2C8]` = Zeiger-Liste der Kurven (u16 Anzahl `[ER+0x2D0]`). **Platz 2 (`[Liste+0x10]`) = Lebenszeit**
  (Kennung `[K+0x28]` = 0x9FC4652B = joaat `ptxEmitterRule:m_particleLifeKFP`, nachgerechnet; Platz 0 / 1 =
  0x61C50318 / 0xE00E5025 = Spawn-Rate Zeit / Strecke, Platz 3 = Abspiel-Tempo).
- Kurve K: u16 `[K+0x10]` Anzahl Stützpunkte, `[K+0x08]` Stützpunkte je 0x20 Bytes: +0x00 Zeit (x = Zeit, y = 1/Abstand),
  **+0x10 = min, +0x14 = max in Sekunden**. Anzahl 0 → Vorgabe über `[K+0x20]` (zeigt in die gemeinsame
  Tabelle 0x14A9249C0 = 1,0 / 1,0 – nicht beschreiben).
- Rechnung (0x144ADA04A–0x144ADA0DA): Leben = (min + Zufall·(max − min)) / Tempo, mindestens 0,01 s (0x146159EF4).
  Tempo = `[EI+0x7C]` · `[Effekt-Instanz+0x360]` · Kurve Platz 3 (0x1455A5CB0).
  Kehrwert → `[Partikel+0x98]` (0x144ADA46A `vmovss [rsi+0x98],xmm13`); `[Partikel+0x1C]` = 0 (Alter 0..1).
- Hat der Effekt für die Kurven-Kennung eine Evolution (Suche über 0x144E36E50(`[EI+0x98]`), dann 0x144E4BF10), wird
  der Wert der Kurve vor der Rechnung ersetzt/gemischt (0x144AD9FC7–0x144ADA039).

**Wo gezählt und gestorben wird** – `ptxu_Age` (vtable 0x1466D1AC0, vt[13] 0x144ECC120 → 0x144ECC180)
- `[Partikel+0x1C] += [Partikel+0x98] · dt` (`dt` = `[Kontext+0x20]`). Über 1,0 (0x145FC6ED8): Bit 0x40 = Schleife,
  Bit 0x80 → Bit 0x1000, sonst **`or Wort[Partikel+0x8A],0x2000` (0x144ECC23E) = tot**.
- Eine zweite Lebenszeit für Modell-Partikel gibt es im gelesenen Code nicht: es gilt die Partikel-Lebenszeit.

**Weg von der Partikel-Regel zur Emitter-Regel** (Lade-Schleife 0x1418C7F20, Auflösen 0x140308C10 / 0x140308D10)
- Paket P: `[P+0x28]` Effekt-Regeln, `[P+0x30]` Emitter-Regeln, `[P+0x38]` Partikel-Regeln; alle drei gleich gebaut
  (`[D+0x30]` Zeiger, u16 `[D+0x38]` Anzahl).
- Effekt-Regel F: `[F+0x38]` Zeiger auf Ereignisse, u16 `[F+0x40]` Anzahl; Ereignis E mit `dword [E+0x0C] == 0`:
  **`[E+0x50]` = Emitter-Regel, `[E+0x58]` = Partikel-Regel**, `[E+0x30]` = Evolutionen.

**Grenzen**
- Ein gemeinsamer Partikel-Speicher für alle Effekte: 0x14577D120 legt zwei Puffer je 0xFFC00 Bytes an und setzt
  `[0x146DCC388]` = 0x1740 → **5952 Partikel** (je 0xB0 Bytes) gleichzeitig im ganzen Spiel.
- Je Emitter-Instanz eine Obergrenze beim Erzeugen (0x1454A6F30): Anzahl = min(Wunsch `[EI+0x3AC]`, Platz `[EI+0x3A8]`),
  und wenn `[EI+0x3B0]` > 0: höchstens `[EI+0x3B0]` − lebende Partikel. Lebende zählen also gegen neue.

### Nicht belegt / offen
- Welche der 46 Regeln Kevins Brocken sind (Daten). [Vermutung] die Modus-2-Regeln mit `[R+0x411] == 1` in Paket 9.
- Die echten min / max der Lebens-Kurven dieser Emitter-Regeln, ob sie Stützpunkte haben (Anzahl 0 = nicht per Daten
  änderbar) und ob eine Evolution (`depth`, 0x122AC9F4, 0xCB9785A6) die Lebenszeit überschreibt.
- Wer `[EI+0x3A8]` / `[EI+0x3B0]` setzt und was passiert, wenn der Speicher mit 5952 Partikeln voll ist (neue fallen
  aus? ganze Effekte?). Nicht gelesen.
- Ob der Effekt endet, wenn der Ped gelöscht wird oder zu weit weg ist, und ob dann die Partikel sofort verschwinden
  (der Effekt hängt am Ped-Knochen, 0x144E90590). Nicht gelesen.
- Ob `ptxu_Collision` oder ein Cull-Verhalten Partikel vorzeitig tötet. Nur ein Setzer von 0x2000 gefunden (Age) plus
  Modus 0; andere Schreib-Formen nicht ausgeschlossen.
- [Vermutung] Farb-/Größen-Kurven laufen über das Alter 0..1; längeres Leben streckt dann auch das Ausblenden.

### Vorschlag (nicht gebaut; Abwägung entscheidet Kevin)

| # | Was | Wirkung | Preis / Risiko | Rückweg | Vorher messen |
|---|---|---|---|---|---|
| A0 | Nur Log, über den vorhandenen Weg: je Paket Effekt-Regeln → Ereignisse → (ER, R); für R mit Art-Bit 26: `[R+0x411]`, Kurve Platz 2 (Kennung, Anzahl, min / max je Stützpunkt), Kurve Platz 3 | beweist Zuordnung und die echten Zeiten (Soll: 2–3 / 4–5 / 7 / 12 s tauchen auf) | ein Lauf, nur lesen | Schalter aus | – |
| A1 | Daten: bei genau diesen ER die Stützpunkte der Lebens-Kurve (+0x10 / +0x14) hochsetzen, Original merken | nur diese Emitter leben länger; kein Spielcode geändert | ER kann von anderen Effekten mitbenutzt sein; wirkt nicht bei Anzahl 0 oder wenn eine Evolution überschreibt; mehr lebende Partikel (Speicher 5952, Grenze je Emitter); Ausblenden wird gestreckt | Originale zurückschreiben | A0; danach Partikelzahl beim Dauerfeuer |
| A2 | Code-Höhle [eigene Lösung aus belegten Bausteinen] an 0x144ADA46A (8 Bytes `C5 7A 11 AE 98 00 00 00`, Signatur mit den zwei Befehlen davor 1 Treffer, kein gs:, kein Sprung hinein): wenn `[EI+0x90]` Bit 26 hat und `[R+0x411] == 1`, Kehrwert auf höchstens 1/Ziel begrenzen | trifft alle Modell-Partikel mit ptxu_GameObject, unabhängig von Kurve und Evolution | läuft bei jedem neuen Partikel (heißer Weg); trifft alle 43 Modus-2-Regeln, nicht nur Gore; gleiche Speicher-Risiken wie A1 | 8 Bytes zurück | A0 (welche Regeln), Live-Bytes |

Reihenfolge: A0 → A1 → A2 nur, wenn A1 an Anzahl 0 / Evolution scheitert. Ob 60 s ohne Ausfälle gehen, ist erst nach
der Messung der Partikelzahl sagbar; ein kleinerer Wert (z. B. 20–30 s) hat weniger Risiko.

### Gebaut in v0.21.0 (15.12.2026, nicht installiert, nicht getestet)
A0 als `messung_partikel_leben=1` (Zeilen `partikel-leben`, `partikel-leben-summe`), A1 als `brocken_partikel_s`
(Standard 0) mit `brocken_partikel_regeln=` und `brocken_partikel_geteilt=0`. Nachgelesen: `[F+0x38]` ist eine
Zeiger-Liste, Einträge dürfen 0 sein (0x140308CDB–E6). Nicht gebaut: Belegt-Zähler des Partikel-Speichers (keine
belegte Stelle) und A2. `brocken_bleiben_s` / `brocken_bleiben_code` sind im Standard aus.

## Lesung 15.12. (4) – die Stelle 0x144ADA46A (gebaut in v0.22.0) und andere Wege, auf denen ein Partikel stirbt

Soll: Brocken bleiben rund 30 s. Ist (Lauf v0.21.0, `messungen\shvi-v0.21.0-lauf2-30s-20261215.log`): A1 hat 40
Lebens-Kurven auf 30–37,5 s gesetzt, die Werte standen bis zum Ende (`geschrieben=40 fremd_geaendert=0 fehler=0`),
Kevin sieht die Brocken so kurz wie vorher. Alle Paare hatten `evolution=1`. Werkzeug: capstone + pefile auf der exe,
nur gelesen (Wegwerf-Skripte im Temp-Ordner). rea nicht benutzt (exe zu groß, wie bisher).

### Belegt (exe) – die Stelle
- Partikel-Start 0x144AD9DD0, Ende des Blocks, der den Partikel füllt:
  `144ADA45A vmovss [rsi+0x9C],xmm0` · `144ADA462 vmovss [rsi+0xA0],xmm9` · **`144ADA46A vmovss [rsi+0x98],xmm13`**
  (8 Bytes `C5 7A 11 AE 98 00 00 00`) · `144ADA472 mov [rsi+0x7C],bpl` … `144ADA47E movzx eax,word [rsi+0x8A]`.
- `rsi` = Partikel. `rbx` = Emitter-Instanz (0x144ADA29F `mov rbx,rbp`; 0x144ADA452 liest `[rbx+0x268]`).
  Partikel-Regel R = `[rbx+0x90]` (das Spiel liest sie selbst so bei 0x144ADA2BF und 0x144ADA4FC, ohne Null-Prüfung).
  `[R+0x411]`: 0 / 2 = anderer Zweig (Zufallswert aus `[R+0x170]` / `[R+0x174]`), **1 = Modell** (0x144ADA2E2–EA → 0x14082AD00). Art-Maske `[R+0x180]`, Bit 26 =
  ptxu_GameObject (das Spiel liest die Maske dort bei 0x144ADA545).
- `xmm13` = Kehrwert der Lebenszeit in 1/s: `vrcpps xmm13,xmm11` (0x144ADA120), ein Newton-Schritt mit xmm10 = 1,0
  (0x144ADA1F3, 0x144ADA38E; 0x145FC6ED8 = 1,0). xmm11 = Leben in s = max(0,01; …) (0x144ADA0DA, 0x146159EF4 = 0,01).
  Der Wert steht **nach** Kurve und Evolution fest. xmm13 wird danach nicht mehr gelesen (nächste Stelle: der
  Epilog 0x144ADA932 lädt den alten Wert zurück).
- Frei an der Stelle: `rax` (0x144ADA47E schreibt es), `rdx` und `r8` (nach den Aufrufen 0x144ADA401 / 0x144ADA417
  tot; auf jedem Weg zuerst geschrieben: 0x144ADA4C1 / C9, 0x144ADA54C / 554, 0x144ADA722 / 72A), die Flags
  (`and eax` bei 0x144ADA485 schreibt sie zuerst). **Nicht frei: `ecx`** (wird bei 0x144ADA48A gelesen).
- Signatur `C5 FA 11 86 9C 00 00 00 C5 7A 11 8E A0 00 00 00 C5 7A 11 AE 98 00 00 00`: genau 1 Treffer (0x144ADA45A,
  Stelle +16), kein Byte 0x65, nichts RIP-relatives. Kein Sprung des Spiels nach 0x144ADA46B–71 (alle `call` / `jmp`
  / `jcc` rel32 der ganzen .text und alle Sprünge der Funktion 0x144AD9DD0–0x144ADAB50 geprüft).

### Belegt (exe) – andere Setzer des „tot“-Bits 0x2000 in `[Partikel+0x8A]` (nur gelesen, kein Zähler gebaut)
- `or word [P+0x8A],0x2008` (zwei Stellen in der ganzen exe): 0x144AD2D7A (Funktion 0x144AD2D10, nur von
  0x144AD2CE0 aus, das von der Tabellen-Funktion 0x144AD2BC0 kommt; Bedingung: Art-Byte `[rbx+0x70]` und ein
  Abstand > 0 aus 0x144AD28C0) und 0x1451D92D7 (Funktion 0x1451D8D00; Aufrufer 0x1451D8CA0 und 0x141FB8CD0, beide
  nur aus Tabellen 0x146306CB8 / 0x146306C88 direkt hinter der vtable von ptxu_GameObject; Bedingung
  `[r14+0x94] − 2 > 3`). Bit 0x8 wird mitgesetzt. [Vermutung] das sind Kollisions-/Flächen-Verhalten
  („beim Auftreffen töten“); welche Klasse, ist nicht gelesen.
- `or byte [x+0x8B],0x20` (Byte-Form desselben Bits): 0x142980112 (Modus 0, bekannt), dazu 0x144C4B0D6, 0x144F9FE2C,
  0x145100D4C, 0x1436D6435, 0x1401F6105. Bei diesen fünf ist **nicht** gelesen, ob das Register ein Partikel ist.
- `or eax,0x2000` + Zurückschreiben: nur ptxu_Age (0x144ECC23E), wie in Lesung (3).
- Die Funktion 0x1454A6F30 (Obergrenze je Emitter) liest das Bit nur für frisch erzeugte Partikel
  (der Start füllt einen Zwischenpuffer; 0x1454A7113 `bt eax,13` → sofort tote Partikel = Modus 0 gehen einen
  eigenen Weg, die anderen kopiert 0x144FD37C0 in die Liste `[EI+0x390]`).

### Nicht belegt / offen
- **Wo ein totes Partikel aus der Liste genommen wird** (die eine Stelle, an der man „durch Alter“ gegen „anders“
  zählen könnte), ist nicht gefunden. Deshalb kein zweiter Zähler: nicht eindeutig, also nicht gebaut.
- Ob ein Emitter-/Effekt-Ende (Ped gelöscht, Entfernung) die Partikel-Liste auf einmal leert, ohne das Bit zu setzen.
- Ob es einen zweiten Partikel-Start gibt, der `[P+0x98]` anders schreibt (176 Schreiber von `[reg+0x98]` in der exe,
  nicht einzeln zugeordnet). Der Zähler der Höhle zeigt es: fliegen Brocken und er steht, gibt es einen anderen Weg.
- Ob Farb-/Größen-Kurven über das Alter 0..1 laufen und das Ausblenden mitgestreckt wird [Vermutung].

### Gebaut in v0.22.0 (15.12.2026, nicht installiert, nicht getestet)
Höhle [eigene Lösung aus belegten Bausteinen: Höhlen-Technik v0.14 / v0.16.1 / v0.17 / v0.19 / v0.20, im Spiel] an
0x144ADA46A (8 Bytes → `jmp` + 3 `nop`), 130 Bytes: ersetzter Befehl; R = `[rbx+0x90]`; R == 0 oder
`[R+0x411] != 1` → zurück (4 Befehle für jeden Nicht-Modell-Partikel). Sonst `lock xadd` Zähler, Ring mit 32 Plätzen
(Regel-Zeiger + Original-Kehrwert), optional Art-Maske (`brocken_partikel_nur_gameobject`), dann: Kehrwert-Bits
< 0x7F800000 und > Bits(1/Ziel) → `[P+0x98]` = 1/Ziel, `lock inc` Zähler „begrenzt“. 0, negative Werte, unendlich
und NaN bleiben. Nur Ganzzahl-Befehle, kein xmm/ymm, kein call / push / pop; benutzt nur rax, rdx, r8, Flags.
Geprüft: capstone-Rücklesung (28 Befehle, alle RIP-Ziele stimmen), 19 200 Läufe der echten Bytes auf der CPU.

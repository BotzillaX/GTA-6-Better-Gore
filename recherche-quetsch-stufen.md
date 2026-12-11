# 13. Lesung: Quetsch-Stufen, Abriss-Grenze, Quelle der Brüche beim Rammen (11.12.2026)

Quelle: `D:\fdg\game_scarlett_master.exe` (Build 1794606036, Basis 0x140000000). Nur gelesen, capstone + pefile,
Wegwerf-Skripte im Scratchpad gelöscht. Kein Spielstart. Log: `D:\VIctory-scripthook\shvi\shvi.log`, Trennlauf
17:04–17:14 (v0.14.0, `fahrzeug_immer=0`, `fahrzeug_x3=0`, `fahrzeug_ganzes_glied=0`, **`fahrzeug_aufprall=1`**).

## Soll / Ist / Prämisse
- Soll (Kevin): schnelles Anfahren trennt sichtbar ein Glied ab; offene Brüche dürfen bleiben.
- Ist: nur Brüche (Stücke 0xF..0x16), nie ein Glied ab, auch bei 337 km/h.
- Angegriffene Prämisse: „die Abriss-Stufe der Quetsch-Funktion liegt nur zu hoch – senken, dann reißt auch das Rammen
  ab". **Das stimmt so nicht:** der Wert wächst nur, solange ein **Rad eines Fahrzeugs von oben** auf dem Körperteil
  liegt. Die Stoßstange beim Rammen lässt ihn gar nicht wachsen (siehe 1 und 3).

## Kurzfassung
| Frage | Ergebnis | Status |
|---|---|---|
| 1 Abriss-Grenze | Kein fester Wert, keine Tuning-Datei: Rückgabe von 0x141A10520 je Körperteil-Tag = **80 / 100 / 220 / 350** (Rumpf 200 bzw. 1,0), nur wenn die Masse des Fahrzeugs über 209 / 700 / 1200 liegt, sonst −1 (kein Wachstum). Konstanten in `.rdata`, alle geteilt (5 bis 1278 Leser). | belegt |
| 1 Wachstum | Je Bild: `+ Richtung · dt · 0,036 · Masse · S / n`, nur mit Rad auf dem Teil; kein Deckel; ohne Wachstum je Bild `− dt · 0,5`; nach 10 s ohne Kontakt −1 = Eintrag weg | Formel belegt, Bedeutung von S/dt/n teils [Vermutung] |
| 2 Was die Abriss-Stufe abtrennt | das **getroffene Stück** (3..14, Kopf 1), ohne Verschiebung, ohne Kürzung danach | belegt |
| 3 Warum 337 km/h nicht abreißt | Alle Stellen mit echtem Abriss (Modus 0) im Fahrzeug-Weg verlangen ein Rad von oben (Quetsch-Stufe, 0x142D78DD0) oder Einklemmen zwischen zwei Körpern. Der Handler-Wurf (80 % Modus 0) liefert in keiner Messung ein Stück | Bedingungen belegt; warum der Handler-Abschnitt nie ankommt: weiter offen |
| 3 Quelle der Brüche beim Rammen | **nicht eindeutig.** Vier Stellen setzen Modus 1; der Handler-Wurf ist es sehr wahrscheinlich nicht (8 von 8 Ergebnissen Modus 1 bei 20 %). Übrig: Bruch-Stufe 0x142D8BE37 (Rad rollt über den toten NPC) oder Fahrzeug-Wurf der Gore-Entscheidung 0x1426D8506 (Folgetreffer am liegenden NPC) | [Vermutung], Messung v0.15 trennt es |
| 4 Weg durch den Abarbeiter | Bruch- und Abriss-Stufe bauen dasselbe Info (ohne Treffer-Zeiger), dieselbe Sperre: Zustand 5/6. Der NPC ist beim Rammen sofort tot (Log: Zustand 0 → 5 in < 250 ms) – darum kommen die Aufträge durch. Ein Modus-0-Auftrag käme genauso durch | belegt (Code) + Log |
| 5 Kleinste Änderung | (a) Grenze senken: 4 disp32 in 0x141A10520, hilft aber nur, wenn der Wert beim Rammen überhaupt ≥ 10 wird – unbekannt. (b) 0x142D8BE36 `01`→`00`: nur richtig, wenn die Bruch-Stufe die Quelle ist – unbekannt | **Abbruchregel: nichts am Spielcode, v0.15 misst** |

## 1. Die Quetsch-Funktion 0x142D8AEE0 (belegt)

Aufgerufen von 0x14392CEFE..0x14392D287 (7 Stellen, nicht gelesen). `rcx` = Aufprall-Komponente des Peds (Komp).

**Teil 1 – Kontakt-Sätze abholen** (0x142D8AFC8..0x142D8B455): Schleife über `[Komp+0xA58]` (Anzahl `[Komp+0xA54]`,
je 0xA0 Byte). Ped ungültig oder 0x145044930 wahr → überspringen. Dann:
- `[Satz+0x94] == 1` (0x142D8B17B): fertige Maske `[Satz+0x60]` geht sofort als Auftrag 0x1000 hinaus
  (0x142D8B257, Info mit Treffer-Zeiger 0). Wer solche Sätze schreibt, ist nicht gelesen.
- sonst: Körperteil-Nummer (0x145022FB0) als Schlüssel in der Liste `[Komp+0xA70]` (Größe `[Komp+0xA68]`, Suche
  0x145ECADE0). Vorhanden → Eintrag auffrischen (0x142D8B36F..0x142D8B39C); neu → anlegen mit Wert 0 und Merker 0
  (0x142D8B428..0x142D8B44B).

Eintrag (0x40 Byte, Block = 16 Kontrollbytes + 16 Einträge = 0x410 Byte; Platz i: Kontrollbyte bei
`L + (i>>4)*0x410 + (i&15)`, 0x80 = frei; Eintrag bei `L + (i>>4)*0x410 + 0x10 + (i&15)*0x40`):

| Feld | Inhalt | Schreiber |
|---|---|---|
| +0x00 u8 | Körperteil-Nummer (Schlüssel) | 0x142D8B428 |
| +0x10 u64 | Handle des Ped-Teils (0x1433A8C30) | 0x142D8B377 |
| +0x18 u64 | Handle des anderen Körpers `[Satz+0x88]` | 0x142D8B383 |
| +0x20 vec | `[Satz+0x30]` | 0x142D8B38D |
| +0x30 f32 | `[Satz+0x90]` (Bedeutung nicht gelesen; ist die Grenze auf dem Abkling- und Einklemm-Weg) | 0x142D8B39C |
| +0x34 f32 | **Wert** | 0x142D8C4B2, 0x142D8BAE9, 0x142D8CC30, 0x142D8CD01, 0x142D8BC9D |
| +0x38 u8 | Bruch-Merker | 0x142D8BE4D |

**Teil 2 – je Eintrag** (ab 0x142D8B66C). Vorab: `xmm8 = [0x14ABBEF4C] · 0,5` (0x142D8B601),
`[rsp+0xCC] = [0x14ABBEF4C] · 0,036` (0x142D8B5F9, Konstante 0x146167B70). 0x14ABBEF4C liegt neben der Spielzeit
0x14ABBEF40 [Vermutung: Bildzeit dt in Sekunden].

Weg A – **Rad auf dem Teil** (Wachstum). Alle Bedingungen müssen gelten, sonst Abkling-Weg:
| Adresse | Bedingung |
|---|---|
| 0x142D8B6C8 | anderer Körper gültig und hat eine Entity (`[Obj+0x154] & 1`, `[Obj+0x48]`) |
| 0x142D8B6FA | `[Eintrag+0x30] > 0` |
| 0x142D8B72C | 0x140E5E940(Komp) ≠ 0: der Körper `[Komp+0x570]` gehört zu einer Entity vom Typ 2 mit Rad-Komponente (0x14515D910: `(Id & 0x3E0000) == 0x40000`, Zeile +0x32) und ist dort ein **Rad** (0x14069AC90 → 0x140CF3A50 ≠ −1). Sonst Weg B |
| 0x142D8B749 | 0x144DB7A10(Id des anderen) ≠ 0: Entity-Typ 2 = Fahrzeug |
| 0x142D8B7F9 | Grenze T = 0x141A10520(Teil, Fahrzeug) > 0 |
| 0x142D8B811 | Körperteil des Eintrags = aktuelles Teil |

Zuwachs (0x142D8C1B4..0x142D8C4B2):
```
Richtung   = 1, wenn die z-Komponente des normierten Abstandsvektors < 0 ist, sonst 0     (0x142D8C435..0x142D8C45F)
Masse      = 0x144DD13D0([Fahrzeug-Komp+8])  -> [x+0x4C]                                   (0x142D8C465)
Zusatz     = 0,5, wenn Masse > 5500 und z < -0,9                                          (0x142D8C35D..0x142D8C382)
k          = min([Teil-Daten+0x14] · |[Rad-Tuning+0x14]|, 10,0)                           (0x142D8C2FA, 0x142D8C386..0x142D8C397)
S          = 1,7 · |v| + k + Zusatz;  S < 0,01 -> 0                                        (0x142D8C3A3..0x142D8C457)
n          = max(1, [Rad-Komp+0x94])                                                       (0x142D8C41D..0x142D8C430)
Wert      += Richtung · dt·0,036 · Masse · S / n                                           (0x142D8C46A..0x142D8C4B2)
[Komp+0xA78] = jetzt                                                                       (0x142D8C4BF)
```
- Kein Deckel: zwischen `vaddss` (0x142D8C4AB) und dem Speichern (0x142D8C4B2) steht kein `vminss`.
- `v` = 0x144E409C0(Fahrzeug-Komp): Differenz zweier Vektoren desselben Körpers (0x144E40A00 − 0x144E44170).
  [Vermutung] Geschwindigkeit am Kontakt gegen die des Fahrzeugs = Schlupf des Rads. Das passt zu „Reifen 3 s
  durchdrehen → Glied ab"; gelesen ist nur die Rechnung.
- Rad-Tuning: `[Rad+0x1188]`, sonst das feste Objekt 0x14A01FE50 (0x142D8C34A..0x142D8C356) – Laufzeitdaten.

Abklingen (0x142D8BADD): `Wert −= dt · 0,5` je Bild ohne Wachstum. `[Komp+0xA78]` älter als 10 000 ms → Wert = −1
(0x142D8BC9D). Wert < 0 → Eintrag wird gelöscht (0x142D8BCA6..0x142D8BCCF).

Weg B – **eingeklemmt** (0x140E5E940 = 0; 0x142D8B9B3 → 0x142D8C5A9..0x142D8CD29): Schleife über die Kontakte des
Teils (0x1451F54F0). Ein zweiter Körper mit mehr als 10-facher Masse (0x142D8C99E), Gegenrichtung (Skalarprodukt
< −0,7, 0x142D8CB12 / 0x142D8CB67), 80-%-Wurf (0x142D8CAA2..0x142D8CAD7), Teil passt (0x141D947F0) →
`Wert = [Eintrag+0x30]` (0x142D8CC30) → im selben Bild Abriss-Stufe. Nichts gefunden →
`Wert = 0`, `[Komp+0xA60] = jetzt − 500` (0x142D8CD01..0x142D8CD1C) – der „Rücksetzer", den die alte Messung als
„Abriss vorbereitet" gezählt hat.

**Die Stufen** (0x142D8BB06..0x142D8BEDE), für jeden Eintrag mit Wert ≥ 0:
```
142D8BDE4  vucomiss Wert, xmm12 ; jae 0x142d8bed2     Wert >= T   -> 142D8BEDE call 0x1433a8d00(R, Teil, 0, 0)  ABRISS
142D8BDF9  vucomiss Wert, [10,0 @0x146159BD0] ; jb     Wert < 10   -> nichts
142D8BE08  cmp byte [Eintrag+0x38], 0 ; jne            schon einmal -> nichts
142D8BE22  call 0x144ead9e0([Modell+0x264]) ; je       Modell-Schalter
142D8BE37  call 0x1433a8d00(R, Teil, 0, 1)             BRUCH, danach [Eintrag+0x38] = 1 (0x142D8BE4D)
```
`xmm12` = T: auf Weg A die Rückgabe von 0x141A10520 (`vmovaps xmm12, xmm6`, 0x142D8C4A3), sonst `[Eintrag+0x30]`
(0x142D8B678). Nach dem Abriss wird der Eintrag gelöscht (0x142D8BF28 → 0x142D8C4D1 → 0x145ECAE90).

### Die Grenze T = 0x141A10520(Teil-Handle, Fahrzeug, …) (belegt)
Voraussetzung: Teil gehört zu einem Ped (`[Entity+0x30] == 3`), 0x141A99A80(Teil, 0) ≠ 0x40 (Glied- oder Kopf-Stück).
`m` = Masse des Fahrzeugs (virtueller Aufruf +0x38). Tag-Abfragen der Reihe nach:

| Tag am Teil | T | nur wenn m > | Lade-Befehl (disp32) |
|---|---|---|---|
| 0xF400B3C8, 0x20835954, 0x4448D6CA, 0x13D55654 | 80 (0x14615B360) | 700, bzw. 209 je nach 0x140B7D9D0 | 0x141A10A45 |
| 0x179FBE97 | 220 (0x14615BED8) | 700 bzw. 1200 | 0x141A10B3D |
| 0x3595F931 | 100 (0x146159C58) | 700 | 0x141A10A35 |
| 0xB8EE372B | 350 (0x146167B2C) | 700 bzw. 209 | 0x141A10B2A |
| Stück 0x17 | 1,0 bzw. 200 (0x146159FE4) | 4900 / 141 | 0x141A10BD1 / 0x141A10C0D |
| sonst / zu leicht | −1 → kein Wachstum | | 0x141A10BF1 |

Welches Tag welches Körperteil ist, steht nicht in der exe (Tag-Namen nicht geknackt). Leser der Konstanten in `.text`:
80 → 180, 220 → 5, 100 → 1278, 350 → 5, 200 → 317, 10,0 → 1263. Die Funktion hat drei Aufrufer: 0x142D8B7F9 (Quetsch),
0x142D79278 (0x142D78DD0), 0x143BAC877.

## 2. Was die Abriss-Stufe abtrennt (belegt)
- 0x142D8BED2: `(R, Teil, 0, 0)` → 0x141A99A80 Modus 0 → Stück 3..14 des getroffenen Teils (Kopf 1), Verschiebung 0 →
  0x145874BB0 springt direkt nach 0x141B77B50 (ein Bit). Kein Wurf, keine Verschiebung.
- Danach: Maske `[rsp+0x2B0]` → Info+0x158 (0x142D8C005/0x142D8C018) → Auftrag 0x1000 (0x142D8C020) → Abarbeiter →
  0x1433A8E00. Die Kürzung nach Waffenklasse (0x1426D8B9B..0x1426D8BDD) steht nur in der Gore-Entscheidung – auf
  diesem Weg gibt es **keine** Kürzung.
- Ganzes Glied: nötig wäre, die Maske vor 0x142D8C018 um die anderen Stücke des Glieds zu ergänzen (0x38 / 0x1C0 /
  0xE00 / 0x7000) – dieselbe Technik wie die v0.14-Höhle, hier an `mov rax, [rsp+0x2B0]` (0x142D8C005, 8 Byte, nichts
  RIP-relativ). Dass 0x1433A8E00 mehrere Bits einzeln annimmt, ist belegt (12. Lesung Explosion) und mit v0.14 im Spiel
  bestätigt (Gore-Weg). Auf dem Aufprall-Weg ungetestet → [eigene Lösung], erst nach der Messung.

## 3. Warum 337 km/h nicht abreißt, und woher die Brüche kommen

### Alle Stellen, die ein Stück wählen (alle rel32-Aufrufe von 0x1433A8D00 und 0x141A99A80 in `.text`)
| Aufruf | Funktion | Modus | Bedingung | läuft bei Fahrzeug → stehender NPC? |
|---|---|---|---|---|
| 0x14382AFB0 | Kollisions-Handler 0x1438289A0 | Wurf: 20 % Modus 1, 80 % Modus 0 + Verschiebung | 0x142D7B1D0: ≥ 500 ms seit `[Komp+0xA60]`, Teil ist Glied-/Kopf-Stück; Aufprall > 15,0 | ja (schreibt `[Komp+0xA60]` = jetzt) |
| 0x142D79AB2 | 0x142D78DD0, zweiter Zweig | Wurf: 20 % Modus 1, sonst Modus 0 | 0x142D7B1D0 (0x142D79A67); Info ohne Treffer-Zeiger (0x142D79A4D/52) | nicht gelesen, wann der Zweig läuft; schreibt `[Komp+0xA60]` |
| 0x142D7947E | 0x142D78DD0, erster Zweig | **Modus 0 fest** | 0x142D7B1D0; anderer Körper ist Rad eines Fahrzeugs (0x14515D910, 0x140CF3A50 ≠ −1), T > 0, Richtung von oben (0x142D792AD), **|v| > 20** (0x142D79366) | nein – Stoßstange ist kein Rad |
| 0x142D8BE37 | Quetsch, Bruch-Stufe | **Modus 1 fest** | Wert ≥ 10, Merker 0 | nur wenn danach ein Rad über den NPC rollt |
| 0x142D8BEDE | Quetsch, Abriss-Stufe | **Modus 0 fest** | Wert ≥ T (80..350) oder eingeklemmt | wie oben, und der Wert muss T erreichen |
| 0x1426D8506 | Gore-Entscheidung, Fahrzeug-Wurf | **Modus 1 fest** | Waffe CEF2385B / 2335D2E1 / 4C9EF866, NPC beim Treffer schon in Zustand 3–6 (0x1426DFFF6), tödlich/schwer verletzt, Wurf 25 % | nicht beim ersten Treffer; ja bei jedem Folgetreffer am liegenden NPC (Boden, zweites Überfahren) |
| 0x1426D8ABC | Gore-Entscheidung, Zähler-Weg | Modus 0 | Kugeln/Explosionen | nein |
| 0x143BACD1C | 0x143BACxxx | Modus 0 (`xor r9d, r9d`), Verschiebung 0 (cl = 0) | nicht gelesen | unbekannt |
| 0x1424FD9D1..0x1424FDC68 (10×) | 0x1424FC9B0 | alle Modus 0 (`xor edx, edx`) | nicht gelesen | kein Bruch möglich |
| 0x141A995DF / 0x141A995FD, 0x141327DAD, 0x142D7B206, 0x141A105BF | Abfragen („fehlt das Stück schon?", Grenze) | – | setzen nichts | – |

Korrektur zum Auftrag: 0x1424FC9B0 und 0x143BACD1C rufen **nie** mit Modus 1 – sie scheiden als Bruch-Quelle aus.

### Warum kein Abriss beim Rammen (belegt, soweit Bedingungen)
Echter Abriss (Modus 0, Stück 3..14) im Fahrzeug-Weg kommt nur aus: Quetsch-Abriss-Stufe (Rad von oben, Wert ≥ 80..350,
oder eingeklemmt), 0x142D7947E (Rad von oben mit |v| > 20) und dem 80-%-Zweig des Handler-Wurfs. Die ersten beiden
brauchen ein Rad auf dem Körperteil – das ist Kevins „Reifen 3 s auf dem Bein durchdrehen". Der Handler-Zweig liefert
in allen Läufen kein einziges Stück 3..14 (12. Lesung: Ablehn-Stelle offen; hier nicht gelöst).

### Quelle der Brüche beim Rammen: Stand
Log des Trennlaufs (per Skript gezählt): 3 Aufprall-Zeilen mit `vor_ms` < 500, 1 Rücksetzer (`vor_ms=667`).
| Zeit | Ped | Ablauf | Bit |
|---|---|---|---|
| 17:08:58 | …200C | 298 km/h, Zustand 0 → 5 (tot) in einem 250-ms-Takt; beim Tod schon `teile=0x200000` | 0x15 |
| 17:08:59–17:09:00 | …200C | Rücksetzer (`vor_ms=667`, Quetsch-Weg B lief für diesen Ped), danach neu `0x20000` | 0x11 |
| 17:08:58 | …200D | 298 km/h, Zustand 0 → 3, lebt; nichts; Tod 4 s später ohne Teil | – |
| 17:10:48–17:10:50 | …2063 | 334 km/h, Zustand 0 → 3, lebt; 2,3 s später Tod (2335D2E1, 274 km/h) mit `teile=0x8000` | 0xF |

- Alle drei Bits sind Modus-1-Stücke. Zusammen mit den 5 Ergebnissen des Laufs „`fahrzeug_ganzes_glied=0`" der
  12. Lesung: 8 von 8 Modus 1. Käme das aus dem Handler-Wurf (20 %), wäre das 0,2⁸ ≈ 0,0003 % – außer alle
  Modus-0-Aufträge gehen verloren. Dagegen: mit `immer` (100 % Modus 1) wurden es nicht mehr Ergebnisse (2 statt 5).
  → Der Handler-Wurf ist sehr wahrscheinlich **nicht** die Quelle [Vermutung, stark gestützt].
- An lebenden NPCs (Zustand 3) kam trotz `fahrzeug_aufprall=1` nichts an (2 von 2 hier, 5 von 5 in der 12. Lesung).
  → v0.11 hat keine gemessene Wirkung.
- Übrig bleiben zwei Stellen mit festem Modus 1: die Bruch-Stufe 0x142D8BE37 (das Auto rollt nach dem Aufprall mit
  einem Rad über den toten NPC; ein Bild kann reichen: bei dt 1/30, Masse 1500, n 4 sind das `0,45 · S` je Bild) und der
  Fahrzeug-Wurf 0x1426D8506 (der NPC liegt schon, ein Folgetreffer – Boden, Auto – trifft ihn tödlich; im Original
  25 %). Beide passen zu jeder Zeile oben. Statisch nicht zu trennen. [Vermutung]
- Die Höhlen-Zähler helfen nicht: der Fahrzeug-Wurf springt nach 0x1426D86E0 und bei `[rsp+0x50] == 0` am Glied-Block
  vorbei (0x1426D850B).

## 4. Auftrag durch den Abarbeiter 0x144BC47B0 (belegt)
```
144BC4887  test byte [info+0x81], 0x10 ; je <kein Abriss>      Auftrag 0x1000
144BC4894  test byte [Auftrag+0x568], 4 ; jne <Abriss>
144BC489D  test byte [info+0x230], 2    ; je <kein Abriss>      v0.11: Maske 0x12
```
- info+0x230 (0x14152DAD0): Bit 1 = 0x140B79D70, Bit 2 = 0x140B79D90 (Zustand 5/6), Bit 4, Bit 8 – Momentaufnahme beim
  Bau des Info. Bit 0x10 setzt/löscht 0x14152D950 je nach Treffer-Zeiger (7. Argument von 0x14152D830, `[rsp+0x30]`).
- Bruch-Stufe und Abriss-Stufe laufen in **denselben** Code 0x142D8BF4C..0x142D8C020: `xor eax, eax` →
  `[rsp+0x30]`, `[rsp+0x40]` (0x142D8BFF4) → Bit 0x10 gelöscht. Beide brauchen also Bit 2 = der NPC ist beim Bau des
  Info in Zustand 5/6. Die Maske (Modus 0 oder 1) sieht der Abarbeiter an dieser Stelle nicht an.
- „Brüche an eben noch stehenden NPCs": der Aufprall selbst tötet (Log 17:08:58: Zustand 0 → 5 innerhalb eines
  250-ms-Takts). Die Quetsch-Funktion läuft in den Bildern danach – dann ist Zustand 5/6 gesetzt, der Auftrag kommt
  durch. Ein Abriss-Auftrag (Modus 0) käme auf demselben Weg genauso durch.
- Folge für `fahrzeug_aufprall` (v0.11): das Byte wirkt nur auf Infos **mit** Treffer-Zeiger = Handler-Aufträge
  (0x14382A88E). Für die Quetsch-Stufen und 0x142D78DD0 ist es wirkungslos, und bei Handler-Aufträgen an lebenden NPCs
  kam in keiner Messung etwas an. → Standard in v0.15: aus.

## 5. Kleinste Änderung – Kandidaten, nichts davon gebaut

Abbruchregel aus dem Auftrag greift: die Bruch-Quelle beim Rammen ist nicht eindeutig, und (a) wirkt beim Rammen nur
unter einer unbewiesenen Annahme. v0.15.0 ändert am Spielcode nichts Neues und misst.

| | Stelle | Original | Neu | Wirkung | Preis | Rückweg |
|---|---|---|---|---|---|---|
| (a) Grenze senken | 0x141A10A45+5, 0x141A10B3D+5, 0x141A10A35+5, 0x141A10B2A+5 (disp32 der vier `vbroadcastss xmm1, [T]`) | → 80 / 220 / 100 / 350 | → eine vorhandene Konstante, z. B. 20,0 (0x146159CE0) oder 10,0 (0x146159BD0) | Abriss-Stufe schon ab diesem Wert | wirkt nur, wo ein Rad auf dem Teil liegt; gilt auch für die zwei anderen Aufrufer von 0x141A10520; langsames Überrollen reißt dann ebenfalls ab (Wert wächst mit Zeit, nicht nur mit Wucht) | disp32 zurück |
| (b) Bruch → Abriss | 0x142D8BE36 | `01` | `00` | Bruch-Stufe trennt das getroffene Stück ab (einmal je Kontakt-Eintrag, ab Wert 10) | die Brüche dieser Stelle entfallen; Kopf-Kontakt ergibt dann Stück 1 (nicht gelesen, was das zeigt); wirkungslos, falls die Brüche aus 0x1426D8506 kommen | Byte zurück |
| (c) Fahrzeug-Wurf → Abriss | 0x1426D8505 | `01` | `00` | Fahrzeug-Wurf der Gore-Entscheidung trennt das getroffene Stück ab, über den Gore-Weg, den Granaten und Kugeln nehmen (mit v0.14 im Spiel bestätigt) | Brüche dieser Stelle entfallen; läuft der Wurf danach in die Waffenklassen-Kürzung, bleiben nur Hand/Fuß (nicht gelesen: der Weg 0x1426D86E0 → 0x1426D8BE2 umgeht sie bei `[rsp+0x50] == 0`) | Byte zurück |

Signaturen (je 1 Treffer in `.text`, geprüft): (b) `4C 89 F1 48 89 DA 45 31 C0 41 B1 01 E8 ?? ?? ?? ?? 48 83 BC 24 B0 02 00 00 00`
(0x142D8BE2B, Byte +11); (c) `48 8D 8C 24 E0 00 00 00 45 31 C0 41 B1 01 E8` (0x1426D84F8, Byte +13).
Keine fremde Quelle (Repo/PR) für diese Stellen gefunden → jede davon wäre [eigene Lösung] aus spieleigenen Aufrufen.

Welche davon die richtige ist, sagt die Messung v0.15 (siehe STAND.md, Auswertungsregeln):
- neues Modus-1-Bit **mit** `quetsch … bruch_merker a->b` in derselben Sekunde → Quelle Bruch-Stufe → (b), und der
  geloggte `wert_max` sagt, ob (a) mit einer Zahl zwischen 10 und T „beides" liefert.
- neues Modus-1-Bit **ohne** Quetsch-Eintrag und ohne frischen Stempel → Quelle Fahrzeug-Wurf → (c).

## Offen
- Warum der 80-%-Zweig des Handler-Wurfs nie ein Stück 3..14 liefert.
- Wer die Kontakt-Sätze `[Komp+0xA58]` schreibt, was `[Satz+0x90]` ist, wann `[Satz+0x94] == 1`.
- Bedeutung von `v` (0x144E409C0), `n` (`[Rad-Komp+0x94]`), dt (0x14ABBEF4C); Tag-Namen der Grenzen.
- Wann der zweite Zweig von 0x142D78DD0 (0x142D79A67) läuft; Aufrufer 0x14010737C, 0x14069A84A, 0x142D78041.

---

# 14. Lesung: Gegenlesen Kandidat (c) – Fahrzeug-Wurf 0x1426D8506 auf Modus 0 (11.12.2026, nach der Messung v0.15)

Quelle wie oben (`game_scarlett_master.exe`, Build 1794606036, capstone + pefile, Wegwerf-Skripte gelöscht). Log:
`D:\VIctory-scripthook\shvi\shvi.log`, Lauf v0.15.0 17:36–17:41 (noch vorhanden, per Skript gezählt). Kein Spielstart.

**Ergebnis: Kandidat (c) wird NICHT gebaut.** Modus 0 kann an dieser Stelle nach dem Gelesenen nicht sichtbar
abtrennen: hinter dem Aufruf läuft im Normalfall die Waffenklassen-Kürzung, und die streicht genau die Stücke, die
Modus 0 für die heute brechenden Körperteile liefert. Aus dem Bruch würde „nichts“.

## Soll / Ist / Prämisse
- Soll: schnelles Rammen trennt sichtbar ein Glied ab, Brüche dürfen bleiben („beides“).
- Ist (v0.15): 7 Zeilen `teile-neu … klasse=glied spur=keine` (Stücke 0xF ×2, 0x10, 0x11 ×2, 0x13 ×2) an Leichen
  (`zustand=5/6 tot=1`), kein Quetsch-Eintrag, kein Stempel → nach der Auswertungsregel Fahrzeug-Wurf.
- Angegriffene Prämisse: „Byte `01`→`00` macht aus dem Bruch den Abriss des getroffenen Stücks, die Maske kommt
  ungekürzt an (Weg 0x1426D86E0 → 0x1426D8BE2)“. **Das stimmt nur für `[rsp+0x50] == 0`, und das ist nicht der
  Normalfall.**

## 1. Der Aufruf (belegt)
```
1426D8260  call 0x1426dffe0                     p = Fahrzeug-Chance (xmm7)
1426D8269  cmp dil, 1 ; jne 0x1426d9560         dil = toedlich/schwer verletzt (wie 6. Lesung)
1426D8273..1426D82A7  Wurf ; vucomiss xmm7, xmm0 ; jbe 0x1426d86e0     verloren -> weiter ohne Stueck
1426D82AD..1426D834C  Teil [r15+0x48] (H+0x48) aufloesen, Tag 0x169C62D9 ?
1426D8351  je 0x1426d84f4                       ohne Tag -> der Aufruf unten
1426D8357..1426D86DB  mit Tag: naehere Wade (skel_r_calf / skel_l_calf), call 0x141b77b50(R, 0x13 oder 0x15)  <- fest, ohne Modus
1426D84F4  mov rdx, [r15+0x48]                  Teil = H+0x48 (das getroffene Teil)
1426D84F8  lea rcx, [rsp+0xe0]                  R (Maske R+0x60 = [rsp+0x140])
1426D8500  xor r8d, r8d                         Verschiebung 0
1426D8503  mov r9b, 1                           41 B1 01 -> Modus 1 (Byte 0x1426D8505 = 01)
1426D8506  call 0x1433a8d00
1426D850B  jmp 0x1426d86e0
```
- Signatur `48 8D 8C 24 E0 00 00 00 45 31 C0 41 B1 01 E8`: genau 1 Treffer in allen ausführbaren Abschnitten
  (0x1426D84F8), Byte +13 = 0x1426D8505 = `01`. Erneut geprüft.
- Läuft im Original nur für NPCs am Boden: 0x1426DFFF6 `test byte [info+0x230], 0x0E ; jne … ; jmp <p = 0>`
  (Bit 2 = Zustand 5/6, Bit 4 = Zustand 4, Bit 8 = Zustand 3; Momentaufnahme beim Bau des Info). Mit p = 0 ist
  `p <= Wurf` immer wahr → kein Aufruf. Passt zur Messung: alle 7 Zeilen `zustand=5` oder `6`, `tot=1`.
- Nebenzweig: ein Teil mit Tag 0x169C62D9 bekommt Stück 0x13 / 0x15 **direkt** (0x1426D86DB). Das Byte ändert daran
  nichts. Die zwei gemessenen 0x13 können von dort stammen. [Vermutung, nicht trennbar]

## 2. Was Modus 0 für dieses Teil liefert (belegt, 0x141A99A80 ganz gelesen)
| Tag am Teil | Modus 0 | Modus 1 |
|---|---|---|
| 0x4CFCCF7C / 0x72756AF6 / 0x8F1C3F76 | 3 / 4 / 5 (linker Arm: Hand, Unterarm, Oberarm) | – / **0x10** / – |
| 0x4D03E6F8 / 0x23396E61 / 0x0A143295 | 6 / 7 / 8 (rechter Arm) | – / **0x12** / – |
| 0x85FF402F / 0xD203C972 / 0x6E61B8F5 | 9 / 0xA / 0xB (linkes Bein) | – / **0x14** / – |
| 0x9D3BFA5C / 0x2371BF1D / 0x14673419 | 0xC / 0xD / 0xE (rechtes Bein) | – / **0x16** / – |
| 0x5EF1D1A8, 0x989C16D2, 0xB5739701, 0x158F9456 | **nicht abgefragt** | **0xF, 0x11, 0x13, 0x15** |
| 0x9F385242 (Kopf) | 1 | 0x40 = nichts |
| sonst | 0x40 = nichts | 0x40 = nichts |

- Die Bruch-Stücke 0x10/0x12/0x14/0x16 hängen am selben Tag wie die Mittel-Stücke 4/7/0xA/0xD (Unterarm /
  Unterschenkel). Passt zum Rad-Lauf: Bruch 0x14 → Abriss 0xA, Bruch 0x16 → Abriss 0xD, Bruch 0x10/0x12 → Abriss 0x7.
- Die Bruch-Stücke 0xF/0x11/0x13/0x15 haben **eigene** Tags, die Modus 0 gar nicht kennt. Ob dasselbe Teil zusätzlich
  ein Modus-0-Tag trägt (dann 5/8/0xB/0xE), sind Laufzeitdaten. Sonst liefert Modus 0 dort 0x40 = nichts.
  5 der 7 gemessenen Brüche (0xF ×2, 0x11 ×2, 0x13 ×2 abzüglich Nebenzweig) fallen in diese Gruppe.
- Verschiebung 0 → 0x145874BB0 springt direkt nach 0x141B77B50 (ein Bit).

## 3. Wird die Maske danach gekürzt? Ja, im Normalfall (belegt)
```
1426D86E0  cmp byte [rsp+0x50], 0 ; je 0x1426d873f     == 0 -> xor esi, esi ; jmp 0x1426d8be2   (ohne Kuerzung)
1426D86E7  …                                           != 0 -> Zaehler-Weg (0x1426D86F9 … 0x1426D8761)
           … 1426D89B1 / 1426D89CC -> 0x1426d8b89       zweiter Wurf verloren -> direkt zur Kuerzung
           … 1426D8AAB call 0x1433a8d00(R, Teil, 0, 0) ; Glied-Block 0x1426D8B14 (unsere Hoehle)
1426D8B90  call 0x1426e0370(Waffe, Ped) ; wahr  -> and Maske, 0xFFFF8007   kein Stueck 3..14
1426D8BAE  call 0x1426e03d0 (= !0x141700F30) ; wahr -> and Maske, 0xFFFF924F   nur 3/6/9/12 (Hand/Fuss)
1426D8BC1  call 0x1426e03e0 ; falsch -> and Maske, 0xFFFFB6DF (v0.14: FFFFFFFF) ; wahr -> keine Kuerzung
1426D8BE2  … 1426D8CD4 call 0x1433a8e00(Ped, R)
```
- `[rsp+0x50]` (0x1426D7FB5..0x1426D7FD2) = `!0x144E52850(Id) && !0x144E725B0(Id)`: beide fragen nur, ob der Ped
  eine bestimmte Komponente hat (Zeile +0x33 bzw. +0xE). Hängt vom Ped ab, nicht von der Waffe.
- Der Zähler-Schreiber 0x1426D8761 und der Glied-Block 0x1426D8B14 sind **nur** über `[rsp+0x50] != 0` erreichbar
  (alle direkten Sprünge der Funktion in den Bereich 0x1426D86E7..0x1426D8B90 geprüft: von außen kommen nur die
  Rücksprünge der eigenen Auslagerungen 0x1426D9663, 0x1426D9CDC, 0x1426D9D28). Im Spiel gemessen: die Zähler
  normaler NPCs und Leichen bewegen sich (v0.6: jede Explosion +400 auf Zähler 4), die Höhle läuft
  (v0.14: `hoehle_durchlauf=3`). → Für normale NPCs/Leichen ist `[rsp+0x50] != 0` **der Normalfall**, die Kürzung läuft.
- Die Kürzung trifft nur die Bits 3..14. Bits 0xF..0x16 (Modus 1) bleiben bei jeder der drei Masken stehen – deshalb
  kommen die Brüche heute durch.
- Welche Maske gilt für die Fahrzeug-„Waffe“ 2335D2E1 / CEF2385B / 4C9EF866:
  - 0x141700F30 („Explosions-Klasse“) ist wahr bei Ped-Sonderfeld des Angreifers (`[C+0x110]`), bei einer Gore-Tabelle
    mit `alle_teile`, sonst bei Schadensart 7. Fahrzeug-„Waffen“ haben keine Gore-Tabelle (6. Lesung, `[W+0x68] = 0`;
    v0.8 im Spiel: 0 Zählerbewegungen). Dass ein Zusammenstoß Schadensart 7 hätte, ist nicht belegt und unwahrscheinlich.
    → `0xFFFF924F` [Vermutung, stark gestützt; Schadensart ist Laufzeitdatum].
  - 0x1426E0370 ist wahr bei Ped-Komponente mit `[+0x10] & 0x20` und `[+0x898] != 0` oder Waffen-Flag
    `[[[W+0x30]+0x10]+0x16E] & 0x20` → dann bliebe gar kein Stück. Für Fahrzeuge nicht bestimmbar (Laufzeitdaten).
- Folge für Byte `01`→`00`:

| getroffenes Teil | heute (Modus 1) | mit `00` (Modus 0) | nach Kürzung `0xFFFF924F` |
|---|---|---|---|
| Unterarm / Unterschenkel | Bruch 0x10/0x12/0x14/0x16 | Stück 4/7/0xA/0xD | **nichts** |
| Teil mit Tag der Gruppe 0xF/0x11/0x13/0x15 | Bruch | 5/8/0xB/0xE oder gar keins | **nichts** |
| Hand / Fuß | nichts (kein Modus-1-Tag) | Stück 3/6/9/0xC | Hand/Fuß ab |
| Kopf | nichts | Stück 1 | Kopf-Weg (Bit 1 bleibt), nicht gelesen, was er zeigt |

  Also: die Brüche entfallen, ein Glied geht trotzdem nicht ab. Neu käme höchstens „Hand/Fuß ab“ und der Kopf-Weg
  dazu. Das ist nicht Kevins Soll. `halb` (Byte im Takt) würde nur die Hälfte der Brüche wegnehmen.

## 4. Nebenbefund aus dem Log v0.15 (per Skript gezählt, 17:36–17:41)
| Zeile | Anzahl |
|---|---|
| `teile-neu … klasse=glied spur=keine` (Rammen, Leichen) | 7 |
| `teile-neu … spur=quetsch_bruch` (Rad) | 4 |
| `teile-neu … klasse=abschnitt spur=quetsch_eintrag_weg` (Rad) | 3 |
| `quetsch … stufe=bruch` / `stufe=eintrag_weg` | 8 / 10 |
| `tod` | 5 |

- Rad-Lauf: Bruch bei `wert_max` 16,5 / 11,7 / 13,7, Abriss (Eintrag weg) bei 76,9 und 64,4 (Körperteil 4 und 6).
- **Messlücke (belegt durch das Log):** `teile-neu` meldet nur Bits an Peds, deren Maske schon vorher lesbar war.
  Bei unverletzten NPCs ist sie es nicht. Zwei NPCs hatten ihre ersten Bits schon in der `tod`-Zeile, ohne
  `teile-neu` und ohne `aufprall-ergebnis`:
  - 17:38:00.777 Ped …20229…: 285 km/h, `zustand_vorher=0`, `abriss_vorbereitet=ja` (Stempel 190 ms alt),
    `teile=0x220000` = Stücke 0x11 + 0x15 (Bruch, zwei Glieder).
  - 17:38:01.033 Ped …2022F…: 285 km/h, `zustand_vorher=0`, `abriss_vorbereitet=ja` (Stempel 101 ms alt),
    **`teile=0x100` = Stück 8 = Abschnitt (Modus 0, rechter Oberarm)**.
  Beim ersten Aufprall kommt also doch mindestens einmal ein Abschnitt an – mit frischem Stempel, das heißt aus dem
  Handler 0x14382AFB0 oder 0x142D79AB2, nicht aus dem Fahrzeug-Wurf [Vermutung zur Quelle]. Ob Kevin an diesem NPC
  den Arm ab gesehen hat, ist nicht festgehalten; der Verwalter-Stand dazu fehlt im Log. Die Aussage der 12./13.
  Lesung „der Handler liefert nie ein Stück 3..14“ beruhte auf derselben Messlücke und ist damit nicht mehr sicher.

## 5. Was stattdessen möglich wäre (nichts gebaut, Kevin entscheidet)
| | Änderung | Wirkung | Preis / offene Punkte |
|---|---|---|---|
| M | nur Messung: `teile-neu` auch für die ersten Bits (Maske „unbekannt“ als 0 werten, wenn der Ped vorher gesehen wurde), dazu Verwalter-Knochen in der Zeile | zeigt, wie oft der erste Aufprall schon einen Abschnitt bucht und ob er sichtbar wird (`verwalter_knochen` gestiegen) | kein Spielcode; ein Testlauf |
| H | Code-Höhle am Aufruf 0x1426D84F4 wie v0.14: statt Modus 1 die drei Stücke des getroffenen Glieds in `[rsp+0x140]` verodern **und** die Kürzung für diesen Fall überspringen | „ganzes Glied ab“ auf dem Gore-Weg, den Granaten nehmen (v0.14 im Spiel bestätigt) | zweite Höhle; das Glied muss aus dem Teil bestimmt werden (Modus-1-Nummer → Glied); Ausstieg hinter der Kürzung muss gelesen werden. Der einfache Ausstieg 0x1426D873F ist **nicht** zustandsgleich: `[rsp+0x50]` wird später als Merker wiederverwendet (0x1426D8C34, gelesen 0x1426D9152 / 0x1426D9531 / 0x1426D9668) und stünde dann auf 1 statt 0 |
| K | Kürzungs-Maske `0xFFFF924F` → `0xFFFFFFFF` (4 Byte, wie `explosion_ansatz`) plus Byte `00` | Unterarm/Unterschenkel-Stück ginge durch | gilt für **alle** Nicht-Explosions-Waffen, also auch Kugeln (heute nur Hand/Fuß) – verletzt „Kugeln unverändert“; Gruppe 0xF/0x11/0x13/0x15 bliebe trotzdem leer |
| S | 6 Byte `45 31 C0 41 B1 01` → `41 B0 01 45 31 C9` (Modus 0, Verschiebung 1) | Verschiebung 1 wählt immer Stück 3/6/9/0xC des Glieds (0x145874BB0 gelesen) = Hand/Fuß, übersteht `0xFFFF924F` | nur Hand/Fuß ab, kein ganzes Glied; für die Gruppe 0xF/0x11/0x13/0x15 nur, wenn das Teil auch ein Modus-0-Tag trägt |

Empfehlung zur Reihenfolge: erst M (schließt die Messlücke und klärt, ob der schon vorhandene Abschnitt beim ersten
Aufprall sichtbar ist), dann H oder gar nichts. K und S erfüllen das Soll nicht.
---

# 15. Lesung: Vorprüfung Weg H – Code-Höhle am Fahrzeug-Wurf (11.12.2026, vor dem Bau von v0.16.0)

Quelle wie oben (`game_scarlett_master.exe`, Build 1794606036, capstone + pefile, Wegwerf-Skripte gelöscht). Log:
`D:\VIctory-scripthook\shvi\shvi.log`, Lauf v0.15.0 17:36–17:41 (per Skript je NPC ausgewertet). Kein Spielstart.
Anlass: Kevin hat am 11.12. Weg H gewählt („weiter was gut ist“): schnelles Rammen soll sichtbar ein ganzes Glied
abtrennen, Brüche sollen weiter vorkommen („beides“), Kugeln bleiben unverändert.

**Ergebnis: Die Vorprüfung trägt den Bau.** Eine Stelle, 9 Byte, hinter der Kürzung; kein Abbruchgrund gefunden.

## Soll / Ist / Prämisse
- Soll: ab etwa 60 km/h reißt ein tödlicher Aufprall praktisch immer ein Glied ab; Brüche dürfen bleiben.
- Ist (v0.15, alle Fahrzeug-Schalter Original): 5 gerammte NPCs, 9 Bruch-Bits (0xF..0x16), kein Glied ab.
- Angegriffene Prämisse aus dem Auftrag: „man braucht zwei Stellen (Merker am Aufruf + Ergänzung nach der Kürzung)“.
  **Nicht nötig:** das Bruch-Bit in der Maske ist selbst der Merker – in dieser Funktion setzt es nur der gewonnene
  Fahrzeug-Wurf (siehe a).

## Kurzfassung
| Frage | Ergebnis | Status |
|---|---|---|
| a) Stelle | **0x1426D8BE8** `mov rcx, gs:[0x58]` (9 Byte, ein Befehl). Dort laufen alle Wege wieder zusammen (0x1426D8BE2), hinter der Kürzung, vor 0x1433A8E00. Erkennung: Bruch-Bit 0xF..0x16 in `[rsp+0x140]` **und** Aufprall-Waffe in `[[rsp+0x48]+0x7C]` | belegt |
| a) zustandsgleich | Höhle benutzt nur rcx und die Flags. rcx schreibt der ersetzte Befehl selbst (läuft zuletzt), Flags setzt 0x1426D8BF5 neu, rax (TLS-Index) bleibt unberührt, kein Aufruf, kein Stack. Kein Sprungziel in 0x1426D8BE9..BF0, nichts RIP-relativ | belegt |
| b) Glied | 0xF/0x10 → 3,4,5 (linker Arm) · 0x11/0x12 → 6,7,8 · 0x13/0x14 → 9,10,11 (linkes Bein) · 0x15/0x16 → 12,13,14. Die Höhle setzt alle drei Stücke und löscht die Bruch-Bits | Zuordnung belegt (zwei unabhängige Stellen) |
| c) Weg danach | derselbe Aufruf 0x1426D8CD4 `0x1433A8E00(Verwalter, R)` wie bei den Granaten (v0.14, von Kevin bestätigt). Je Bit dieselben Prüfungen für Bruch- und Abschnitt-Stücke; keine Fahrzeug-Sonderregel gefunden | belegt; Sichtbarkeit beim Rammen [Vermutung bis zum Test] |
| d) „beides“ | `lock btc qword [Schalter], 0` in der Höhle: 1., 3., 5. … Ereignis Abriss, 2., 4. … bleibt Bruch | [eigene Lösung], offline ausgeführt |
| e) Chance | Original 25 % je Treffer am NPC am Boden. Für „praktisch immer“ reicht das nicht (2 von 5 NPCs ohne jedes Bit). `fahrzeug_x3=1`+`voll` nötig [gestützt]; `fahrzeug_immer` nicht belegt nötig | Log + [Vermutung] |

## a) Die Stelle (belegt)
```
1426D8BD1  lea rcx,[rsp+0xe0] ; and rdx,[rcx+0x60] ; call 0x1424aeb50      Kürzung speichern (0x1424AEB50 = mov [rcx+0x60],rdx ; ret)
1426D8BE2  mov eax,[rip+0x472ff44]        <- Ziel von 0x1426D8741 (Weg [rsp+0x50]==0) und 0x1426D8BCF (keine Kürzung), sonst Durchfall
1426D8BE8  mov rcx,gs:[0x58]              <- 65 48 8B 0C 25 58 00 00 00 : ersetzt durch jmp Höhle + 4 NOP
1426D8BF1  mov rax,[rcx+rax*8]
1426D8BF5  cmp byte [rax+8],0 ; jne ; call 0x1455db994
1426D8C03  mov r13,[rip+0x847e17e]        = [0x14AB56D88] = Verwalter (ab hier ist r13 nicht mehr der Ped)
…          Sperre des Verwalters (lock cmpxchg [r13+0x22]) …
1426D8CC9  lea rdx,[rsp+0xe0] ; mov rcx,r13 ; call 0x1433a8e00            (zweite Form bei 0x1426D8F41)
1426D8CD9  mov r13,[rsp+0x58]             Ped zurück; 0x1426D8D43 liest [r13+0x9C] = Ped-Id
```
- **Alle Wege kommen vorbei:** Funktion 0x1426D7BA0..0x1426D9D88 (`.pdata`), linear zerlegt (2035 Befehle), kein
  indirekter Sprung. Auf 0x1426D8BE2 zielen nur 0x1426D8741 und 0x1426D8BCF; der dritte Zugang ist der Durchfall hinter
  der Kürzung. Der Fahrzeug-Wurf (0x1426D850B, 0x1426D86DB) geht immer nach 0x1426D86E0 und von dort entweder über
  0x1426D873F direkt oder über den Zähler-Weg (Auslagerungen 0x1426D9663 → 0x1426D8938, 0x1426D9CDC → 0x1426D878D,
  0x1426D9D28 → 0x1426D87B2 kommen zurück) nach 0x1426D8B89/0x1426D8B90 → Kürzung → 0x1426D8BE2.
- **Zwischen 0x1426D8BE2 und dem Aufruf schreibt niemand die Maske:** alle Zugriffe auf `rsp+0xE0` / `rsp+0x140` der
  Funktion gelistet – Schreiber über `lea rcx,[rsp+0xE0]` nur bei 0x1426D84F8, 0x1426D8699, 0x1426D8AAB, 0x1426D8AD6,
  0x1426D8B23..B73, 0x1426D8BD1 und die Schleife 0x1426D88D2; Leser `[rsp+0x140]` erst ab 0x1426D8CE6.
- **Sprungziele:** kein rel32 (`E8`/`E9`/`0F 8x`) aller ausführbaren Abschnitte und kein Sprung der Funktion zielt in
  0x1426D8BE9..0x1426D8BF0. Auf 0x1426D8BE8 selbst zielt nichts (nur Durchfall von 0x1426D8BE2).
- **Was dort lebt:** rax (aus 0x1426D8BE2, wird bei 0x1426D8BF1 gelesen) – die Höhle fasst es nicht an. rcx wird vom
  ersetzten Befehl geschrieben, davor ist es frei. Flags: nächster Leser `jne` 0x1426D8BFC hinter dem `cmp`
  0x1426D8BF5. rdx, r8–r11, xmm: von der Höhle nicht benutzt. Kein Aufruf in der Höhle → keine Unwind-Frage,
  kein Stack-Zugriff außer Lesen/Verodern von `[rsp+0x140]`, Lesen von `[rsp+0x48]` und `[rsp+0x58]`.
- **Erkennung „kam vom Fahrzeug-Wurf“:**
  - Bruch-Bits 0xF..0x16 in R+0x60. R wird am Funktionsanfang gebaut (0x141BFC6F0: `[R+0x60] = 0`,
    `[R+0x68] = 0xE4DF46D5`). Setzer in der Funktion: 0x1433A8D00 mit Modus 1 nur bei 0x1426D8506 (alle 7 Aufrufer von
    0x1433A8D00 gelesen), 0x141B77B50 mit 0x13/0x15 nur bei 0x1426D86DB (alle 34 Aufrufer gelistet: in der
    Gore-Entscheidung sonst nur 3/6/9/12 bei 0x1426D8B30..B80 und Bit 0 im Kopf-Weg 0x1426E01DD). Beide liegen hinter
    dem gewonnenen Wurf 0x1426D82A7. Nicht ganz gelesen: 0x143BB6630 (Schleife 0x1426D88DA, bekommt R) – darum
    zusätzlich:
  - Aufprall-Waffe: E = `[rsp+0x48]` (ein Schreiber, 0x1426D7D93 `mov [rsp+0x48],rbx`, rbx = 1. Argument; das Spiel
    lädt r14 an zwölf Stellen daraus zurück). Das Spiel selbst prüft `[E+0x7C]` gegen CEF2385B / 2335D2E1 / 4C9EF866
    (0x1426D8250 `mov edx,[r14+0x7c]` → 0x1426DFFEF → 0x1426E004E `call 0x140019DA0` = `mov [rdx],ecx ; ret` →
    0x1426E0055 / 0x1426E005C / 0x1426E0071). Für alle anderen Waffen ist p = 0 und der Wurf nie gewonnen.
- **Spielfigur:** Ped der Entscheidung = `[rsp+0x58]` (ein Schreiber 0x1426D7FAE `mov [rsp+0x58],rdi`; 0x1426D7FA0
  liest `[rdi+0x9C]` als Ped-Id, 0x1426D8CD9/0x1426D8D43 ebenso) = der Zeiger aus `shvi::entity_ptr`. r13 wäre an der
  Stelle auch noch der Ped, aber `[rsp+0x58]` hängt an keinem Register.
- **Verworfen – zwei Stellen (Merker am Aufruf 0x1426D84F4):** mehr Eingriff, kein Gewinn; der Merker steht schon
  in der Maske.
- **Verworfen – Stelle 0x1426D8BB3** (`mov rdx,0xFFFF924F`, vor der Kürzung): müsste rdx mitverändern, liegt in den
  Bytes der Signatur von `explosion_ansatz`, und läuft nur auf dem Weg `[rsp+0x50] != 0`. Vorteil wäre: die erste
  Kürzung (0x1426E0370 wahr → gar kein Abschnitt) bliebe geachtet – siehe Restrisiko.
- Signaturen (je genau 1 Treffer in den ausführbaren Abschnitten, mit den Zeichenketten aus dem Quelltext geprüft):
  Stelle `48 8D 8C 24 E0 00 00 00 48 23 51 60 E8 ?? ?? ?? ?? 8B 05 ?? ?? ?? ?? 65 48 8B 0C 25 58 00 00 00 48 8B 04 C1 80
  B8 08 00 00 00 00 75 05 E8` (0x1426D8BD1, Stelle +23); Waffen-Abfrage `89 F9 48 89 DA E8 ?? ?? ?? ?? 8B 03 3D 5B 38 F2 CE
  74 07 3D E1 D2 35 23 75 0E 4D 85 F6 75 ?? C5 F8 57 C0 E9 ?? ?? ?? ?? 3D 66 F8 9E 4C` (0x1426E0049).

## b) Welches Glied (belegt)
Zwei Stellen im Spielcode ordnen die Bruch-Stücke paarweise den Gliedern zu:
- 0x1433A9730 (Annahme je Stück) sperrt nach Ped-Tag: Stücke 4/5 **und** 0xF/0x10 hängen am selben Tag 0xE44451CC
  (0x1433A990B, 0x1433A996D), 7/8 und 0x11/0x12 an 0xEE21E2CB, 0xA/0xB und 0x13/0x14 an 0x4D88DE50, 0xD/0xE und
  0x15/0x16 an 0x5B065133. Hand/Fuß (3, 6, 9, 0xC) haben eigene Tags (0xA723F973, 0x2C577F37, 0x32D893FF, 0x2398C46E).
- Nachbearbeitung 0x1426D8D6D ff. (12. Lesung): Bit 4 oder 0xF → skel_l_forearm, 7 oder 0x11 → skel_r_forearm,
  10 oder 0x13 → skel_l_calf, 13 oder 0x15 → rechtes Bein.
- Tag-Tabelle der 14. Lesung: 0x10/0x12/0x14/0x16 am Tag der Mittel-Stücke 4/7/0xA/0xD.

Die Höhle: `test ecx,0x18000 → or [rsp+0x140],0x38`, `0x60000 → 0x1C0`, `0x180000 → 0xE00`, `0x600000 → 0x7000`,
danach `and [rsp+0x140],~0x7F8000`. `or qword [rsp+0x140], Maske` ist die eingebaute Form von 0x141B77B50, wie in v0.14.

**Bruch-Bit löschen – stört es, wenn es bleibt?** Nicht entscheidbar aus dem Code: 0x1433A8E00 prüft und bucht jedes
Bit einzeln, die Reihenfolge der Anwendung im Abarbeiter und was ein Bruch an einem im selben Ereignis abgetrennten
Glied zeigt, ist nicht gelesen. Darum wird es gelöscht (eine Unbekannte weniger). Bruch **vor** Abriss am selben Glied
stört nicht – im Log v0.15 gemessen (Rad-Lauf, Ped …229): 0x13 und 0x14 gebucht, 6 s später 0xA angenommen; 0x16, dann
0xD; 0x10/0x12, dann 0x7 – und Kevin: „irgendwann geplatzt“.

## c) Weg der ergänzten Maske (belegt) und weitere Sperren
- Es ist **derselbe Aufruf** wie bei den Granaten: die v0.14-Höhle verodert bei 0x1426D8B14 in dieselbe R, und beide
  Masken gehen bei 0x1426D8CD4 (bzw. 0x1426D8F4x) an 0x1433A8E00. Kevin hat das Ergebnis dort bestätigt (v0.14).
- 0x1433A8E00 (gelesen 0x1433A8E00..0x1433A90BA): Maske 0 → nichts; Eingangstor `[R+0x6E] != 0` oder 0x1433A9680(Ped);
  dann je Nummer 0..0x17 (Liste 0x1463FA6C0). Für **alle** Stücke 3..0x16 – Abschnitte wie Brüche – derselbe Block
  0x1433A9065: Ped-Komponente `[+0x2E] & 0x40` / `[+0xBA] & 0x40` → abgelehnt, sonst `[R+0x6D] == 1` (setzt
  0x1426D7D8B immer) → 0x1433A9730. Das Eingangstor und dieser Block sind für den Bruch von heute schon offen, sonst
  wären die Bruch-Bits nicht gebucht worden.
- 0x1433A9730 je Stück: Ped-Tags (siehe b), 0x1452DF110, Teil-Daten 0x140997150(Stück, Ped, `[R+0x68]`) müssen
  existieren, dann: Teil-Daten ohne Knochen (`[+0x44] == 0`) → angenommen; sonst angenommen, solange mindestens ein
  Knochen des Stücks noch nicht in der Verwalter-Liste des Peds steht. Eine Abfrage nach Zustand, Waffe oder
  „Fahrzeug“ gibt es dort nicht.
- **Nachbearbeitung** 0x1426D8CE6 ff. liest die Maske: Zähler des Glieds auf 0, Effekte; für `0x38`/`0x1C0`/`0xE00`/
  `0x7000` derselbe Zweig (`test eax,0x4920 → 0x1426D975C`) wie bei der Granate mit `explosion_glied_teile=alle`.
- **Restrisiko (belegt, dass es die Stelle gibt; Wirkung Laufzeit):** die Höhle sitzt hinter der Kürzung und umgeht
  damit für dieses eine Ereignis auch deren ersten Zweig: 0x1426E0370 wahr (Ped-Komponente 0x144DD7540 mit
  `[+0x10] & 0x20` und `[+0x898] != 0`, oder Waffen-Kennzeichen `+0x16E & 0x20` über 0x1432EEB20) → das Spiel ließe
  dann gar keinen Abschnitt zu. Welche Peds/Waffen das sind, steht nicht in der exe. Genau dieses Umgehen ist Weg H
  („Kürzung für diesen Fall umgehen“); die Prüfungen in 0x1433A8E00/0x1433A9730 bleiben.
- Ebenso: auf dem Weg `[rsp+0x50] == 0` (Peds mit Komponente Zeile +0x33 oder +0xE, kein Zähler-Weg) wirkt die Höhle
  auch. Für normale NPCs ist das nicht der Weg (14. Lesung).

## d) „beides“ (halb)
`lock btc qword [Höhle+0x228], 0` liefert das alte Bit im Carry und dreht es um: 1. Ereignis Abriss, 2. bleibt Bruch,
3. Abriss … Global über alle NPCs, nicht je NPC. Bausteine: der Zähler-Befehl der v0.14-Höhle (`lock inc`), `btc` ist
ein gewöhnlicher x64-Befehl (Intel SDM Vol. 2A „BTC“). [eigene Lösung]

**Offline geprüft (statt zu hoffen):** die Höhlen-Bytes kommen aus einer reinen Funktion (`EmitRollCave`). Sie wurde
1:1 in einen Wegwerf-Rahmen kopiert, mit capstone zurückgelesen (293 Byte, 43 Befehle, alle wie geplant) und auf diesem
Rechner **ausgeführt** – 19 Fälle gegen einen nachgebauten Stack: jedes der acht Bruch-Bits → richtige drei Stücke,
zwei Glieder auf einmal (0x220000 → 0x71C0), fremde Bits bleiben, Pistole → nichts, Spielfigur → nichts, unscharf →
nichts, `halb` 1./2./3./4. Ereignis, Bit 0x17 ist kein Bruch-Bit; nach jedem Lauf rax unverändert und rcx = `gs:[0x58]`;
Zähler am Ende 16/12/2/1/1 wie erwartet. Rahmen danach gelöscht.

## e) Chance und Tempo
Log v0.15 (alle Fahrzeug-Schalter Original, also 25 % und nur NPCs in Zustand 3–6), je NPC:

| Ped | Aufprall | Bruch-Bits (jedes = ein gewonnener Wurf) |
|---|---|---|
| …229 | 285 km/h, `zustand_vorher=0`, Tod im selben 250-ms-Takt | 0x11 + 0x15 schon in der `tod`-Zeile, später 0xF, 0x13 → 4 |
| …22D | 285 km/h, `zustand_vorher=0` | 0xF, 0x10, 0x11, 0x13 (1,6 s bis 5,3 s nach dem Tod, Tempo 285 → 120) → 4 |
| …22F | 285 km/h | keins (nur Abschnitt 8 mit frischem Stempel = Handler-Weg) → 0 |
| …22E | 285 km/h, `zustand_vorher=3` | keins → 0 |
| …222 | 121 km/h, `zustand_vorher=4` | 0x11 (2,1 s nach dem Tod, Tempo 71) → 1 |

- **Der erste Aufprall liefert schon Bruch-Bits, auch ohne `fahrzeug_immer`** (…229: zwei Bits im Takt des Aufpralls).
  Ein Zusammenstoß besteht aus vielen Treffer-Ereignissen; nach dem ersten ist der NPC in Zustand 3–6 und jeder
  weitere zählt. `fahrzeug_immer=1` (Maske 1E) ließe zusätzlich den allerersten Kontakt würfeln.
- **Mit den v0.10-Schaltern am 11.12.** (ini-Sicherungen: `fahrzeug_x3=1`, `voll`, `fahrzeug_immer=1` von 13:28 bis
  17:00): Lauf 15:27, 337 km/h, 3 NPCs binnen 1 s: `teile=0x2A0000` (drei Bits), `0x80000`, einmal nichts. Ohne die
  Schalter (17:04, 17:36): ebenfalls Bits beim ersten Aufprall. Die Läufe sind zu klein und unterscheiden sich auch in
  anderen Schaltern (`fahrzeug_aufprall`, `fahrzeug_ganzes_glied`) → **aus dem Log nicht trennbar**, ob die Schalter
  mehr Bits brachten. Dass sie wirken, sagt nur die Lesung (7./8.): Maske 1E, Wurf ≤ 0,0328 < 0,25. [Vermutung]
- **Nötig für „praktisch immer“?** Mit 25 %: 2 von 5 NPCs ohne einen einzigen gewonnenen Wurf, und mit `halb` wird nur
  jeder zweite gewonnene Wurf ein Abriss. Das ist nicht „praktisch immer“. → `fahrzeug_x3=1` + `fahrzeug_wurf=voll`
  (jeder Wurf gewonnen) ist dafür nötig [gestützt durch die Tabelle, nicht bewiesen: ob …22F/…22E überhaupt ein
  Ereignis hatten, zeigt erst `wurf_durchlauf`]. `fahrzeug_immer` ist nicht belegt nötig → bleibt 0; zeigt der Test
  NPCs ganz ohne `wurf_durchlauf`, ist das der nächste Schalter (nur ini).
- **Tempo:** an der Stelle gibt es keine Geschwindigkeit (STAND v0.10). Die Höhle liest ein Byte „scharf“, das das
  Plugin alle 100 ms setzt: höchstes Tempo des Spielerfahrzeugs der letzten 2 s ≥ `fahrzeug_abriss_ab_kmh`
  (GET_VEHICLE_PED_IS_USING + GET_ENTITY_SPEED, seit v0.11 in der Messung, Werte im Log plausibel). Das 2-s-Fenster ist
  nötig, weil der Aufprall selbst bremst und die Folgetreffer Sekunden später kommen (Tabelle: bis 5,3 s, dann meist
  noch ≥ 71 km/h). Preis: das Byte gilt für alle Fahrzeug-Würfe der Welt, nicht nur für das Auto des Spielers; und ein
  Folgetreffer später als 2 s nach dem letzten schnellen Moment bleibt Bruch.

## Was v0.16.0 daraus baut
| | Stelle | Original | Neu | Schalter |
|---|---|---|---|---|
| Höhle | 0x1426D8BE8, 9 Byte | `65 48 8B 0C 25 58 00 00 00` | `E9 rel32` + 4× `90`; Höhle: Bruch-Bit? Aufprall-Waffe? nicht Spielfigur? scharf? nicht der Bruch-Takt von `halb`? → Stücke verodern, Bruch-Bits löschen; dann der ersetzte Befehl, `jmp 0x1426D8BF1` | `fahrzeug_wurf_glied`, `fahrzeug_abriss_ab_kmh` |

Keine fremde Quelle (Repo/PR/Mod) für diese Stelle gefunden → [eigene Lösung] aus den v0.14-Bausteinen und
spieleigenen Befehlen.

## Vermutung / offen
- [Vermutung] Die abgetrennten Stücke sind beim Rammen genauso sichtbar wie bei der Granate (gleicher Aufruf, gleiche
  Prüfungen – aber der Ped ist hier oft eben erst gestorben oder lebt noch; bei den Granaten war es meist eine Leiche).
  Beweis im Test: `klasse=abschnitt` + `verwalter_knochen` gestiegen + Kevins Blick.
- [Vermutung] Die Aufprall-„Waffen“ haben das Kennzeichen `+0x16E & 0x20` nicht (sonst hätte das Spiel für sie gar
  keinen Abschnitt vorgesehen; die Höhle ginge trotzdem durch).
- Nicht gelesen: 0x143BB6630; Bedeutung der Ped-Komponente 0x144DD7540 `[+0x10] & 0x20` / `[+0x898]`; wie viele
  Treffer-Ereignisse ein Zusammenstoß erzeugt (misst `wurf_durchlauf`).

## 16. Lesung (11.12.2026) – v0.16.0 im Spiel: Signatur 0 Treffer; Stelle verlegt auf 0x1426D8BE2 (v0.16.1)

Soll: Startzeile `fahrzeug-wurf-glied: an (halb) …`. Ist: `FEHLER signatur 0 mal gefunden (erwartet 1) - nichts
geaendert`. Abweichung: die Signatur aus der exe passt nicht auf das geladene Abbild.

### Ursache (belegt: Live-Bytes aus dem laufenden vodka, vom Leiter gelesen, Abbild+0x26D8BC0, 0x50 Byte)

Vergleich Live gegen exe (per Skript, nicht abgeschrieben): es unterscheiden sich nur

| Adresse | exe | Spiel | Woher |
|---|---|---|---|
| 0x1426D8BC9..BCA | `DF B6` | `FF FF` | unser `explosion_ansatz` |
| 0x1426D8BE8..BEF | `65 48 8B 0C 25 58 00 00` (mov rcx,gs:[0x58]) | `E8 33 74 91 FD 0F 1F 40` (call 0x13FFF0020 ; nop) | Emulator: TLS-Zugriff → Thunk |

Die Prämisse „exe = Spiel“ der 15. Lesung war an genau dieser Stelle falsch. v0.16.0 hat nichts geschrieben.

### Neue Stelle 0x1426D8BE2 `8B 05 44 FF 72 04` (mov eax,[0x146E08B2C], .data)

| Frage | Befund | Beleg |
|---|---|---|
| Bytes im Spiel = exe? | ja, alle 6 | Live-Bytes Offset 0x22..0x27 |
| Wege dorthin | `jmp` 0x1426D8741 (Weg `[rsp+0x50]==0`), `jne` 0x1426D8BCF (dritter Kürzungs-Test wahr = keine Kürzung), Durchfall hinter `call` 0x1426D8BDD (gekürzt; dorthin springen die ersten beiden Kürzungs-Zweige 0x1426D8BA9 / 0x1426D8BBC → 0x1426D8BD1) | lineare Zerlegung, 2035 Befehle, kein indirekter Sprung |
| Sprung nach 0x1426D8BE3..BE7? | keiner. Einziger rel32-Wert der ausführbaren Abschnitte, der rechnerisch dorthin zeigt: 0x1426DA560 → …BE5 – das ist das imm32 von `and esi,0xFEFFFFFF` (zerlegt), kein Sprung | Suche über alle ausführbaren Abschnitte der exe + rel8 der Funktion |
| Sprung direkt nach 0x1426D8BE8 (an der Höhle vorbei)? | keiner | dieselbe Suche |
| rax frei? | ja: der ersetzte Befehl schreibt eax selbst (32-Bit-Schreiben löscht die obere Hälfte); die Höhle führt ihn zuletzt aus | Befehl |
| Flags frei? | ja: alle drei Wege kommen hinter einem `call` bzw. einem Sprung an, dessen Bedingung nicht mehr gelesen wird; nächster Leser erst hinter `cmp byte [rax+8],0` (0x1426D8BF5). Dazwischen steht nur, was für ein `mov` steht | Zerlegung exe + Live |
| rcx frei? | **nicht benutzt**: der Thunk bei 0x1426D8BE8 ist nicht gelesen; aus dem Originalbefehl folgt nur, dass er rcx schreibt | Vorsicht statt Annahme |
| Stack | wie 15. Lesung (kein push/pop zwischen 0x1426D8BE2 und …BE8): `[rsp+0x140]` Maske, `[rsp+0x48]` E, `[rsp+0x58]` Ped; die Höhle schreibt nur die Maske | 15. Lesung a) |
| Maske/Waffe/Ped gültig? | wie an der alten Stelle – zwischen 0x1426D8BE2 und …BE8 liegt nur der ersetzte Befehl | 15. Lesung a) |

Die Höhle: wie v0.16.0, rcx → rax (`test eax` als `F7 C0`, gleiche Längen), am Ende `mov rax, 0x…B2C (aus den
gelesenen Bytes: Stelle+6+disp) ; mov eax,[rax] ; jmp 0x1426D8BE8`. Zurückgelesen: 296 Byte, 44 Befehle, berührt nur
rax/eax/Flags (rsp nur als Basis). Test-Rahmen nativ: 560 Fälle (2 Modi × scharf × 5 Waffen × 14 Masken × Spieler
ja/nein), alle richtig; rcx/rdx unverändert; eax = geladener Wert, obere Hälfte 0; Zähler 264/50/16/66/132 = Soll.

### Signaturen

Neu: `84 C0 75 11 48 8D 8C 24 E0 00 00 00 48 23 51 60 E8 ?? ?? ?? ?? 8B 05` + 13 Platzhalter (disp32 und die 9 Bytes
des gs:-Befehls) + `48 8B 04 C1 80 B8 08 00 00 00 00 75 05 E8`. Beginnt bei 0x1426D8BCD, also hinter dem imm32 von
`explosion_ansatz`. exe: 1 Treffer; Live-Bytes: passt.

Alle 19 Signaturen des Mods (per Skript aus der Quelle gelesen, in der exe gesucht, Trefferbereich zerlegt): je
1 Treffer; kein gs:/fs:-Befehl und kein festes Byte 65 in einem Trefferbereich (nur `kSigGameTime` enthält `int3`-
Füllbytes, im Spiel seit v0.13 gefunden). Eigene Patch-Bytes: `kSigCave` (v0.14-Höhle) und `kSigBlastAttach`
(`explosion_ansatz`) enthalten jeweils nur die Bytes ihres **eigenen** Patches. `kSigRollWeapons`
(0x1426E0049..0x1426E0076) ohne gs:-Befehl; ihr Ziel 0x140019DA0 (`89 0A C3`) ebenso.

### Grenzen (ehrlich)

- Live gelesen sind nur die 0x50 Byte um die Stelle. Dass der Emulator **nur** gs:-Zugriffe ersetzt, ist
  [Vermutung]; die übrigen Signaturen sind dadurch gestützt, dass sie im Lauf ohne FEHLER gefunden wurden –
  `kSigRollWeapons` und ihr Ziel wurden im Spiel noch nie geprüft (v0.16.0 brach vorher ab). Passt etwas nicht,
  meldet das Plugin `FEHLER …` und ändert nichts.
- Die Sprungziel-Suche lief über die exe, nicht über das geladene Abbild (Emulator-Thunks springen zurück hinter
  ihren Aufruf, nicht in fremde Befehle – [Vermutung]).


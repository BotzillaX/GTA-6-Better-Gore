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

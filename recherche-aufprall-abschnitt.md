# 12. Lesung: Aufprall – warum nie ein Abschnitt ankommt (11.12.2026)

Quelle: `D:\fdg\game_scarlett_master.exe` (Build 1794606036, Basis 0x140000000). Nur gelesen, capstone + pefile,
Wegwerf-Skripte im Scratchpad gelöscht. Kein Spielstart, keine Änderung an `src\better_gore.cpp`.
Log: `D:\VIctory-scripthook\shvi\shvi.log` (nur der Lauf 16:28–16:33 mit `fahrzeug_ganzes_glied=immer` ist noch da;
die Läufe `0` und `halb` sind überschrieben – deren Zahlen stammen aus dem Auftrag).

## Soll / Ist / Prämisse
- Soll: schneller Aufprall trennt sichtbar einen Abschnitt ab (am liebsten rumpfnah = ganzes Glied).
- Ist: Klasse `glied` (= offener Bruch) oder `keins`, nie `abschnitt` – bei Schwelle 0,2 / 0,5 / 1,0 gleich.
- Angegriffene Prämisse: „die `glied`-Ergebnisse kommen aus dem Wurf 0x14382AF4B". Das stimmt sehr wahrscheinlich
  nicht. Der Wurf ist richtig gelesen, aber es gibt **drei weitere Stellen**, die Teile wählen, und zwei davon wählen
  „ganzes Glied" ohne unseren Schalter.

## Kurzfassung
| Punkt | Ergebnis | Status |
|---|---|---|
| Wurf 0x14382AF4B | richtig gelesen: 20 % Modus 1 (Glied), 80 % Modus 0 (Abschnitt) | belegt |
| Woher `glied` bei jeder Schwelle | aus der Quetsch-Funktion 0x142D8AEE0 (Bruch-Stufe, 0x142D8BE37, fest Modus 1) und/oder aus dem Fahrzeug-Wurf der Gore-Entscheidung (0x1426D8506, fest Modus 1, durch unsere v0.10-Schalter „immer") | Aufrufe belegt, Zuordnung zur Messung [Vermutung, stark gestützt] |
| Wo der Abschnitt des Handler-Wurfs abgelehnt wird | statisch nicht eindeutig; keine Bedingung auf dem Weg unterscheidet Abschnitt und Glied. Alle Ablehn-Stellen sind unten aufgelistet | offen |
| Kleinste Änderung | 6 Byte an 0x142D8BE31 (Bruch-Stufe trennt stattdessen den rumpfnahen Abschnitt ab), ohne Code-Höhle | Bausteine belegt, Wirkung ungetestet → [eigene Lösung] |
| Vorher | ein Lauf nur mit vorhandenen ini-Schaltern (Schritt 0), der die Quelle beweist | – |

## 1. Der Wurf 0x14382AF4B..0x14382AFB0 (belegt)

```
14382A955  mov r8d, 0x9f385242 ; call [rax+0x68]   Kopf-Tag am Kontakt-Teil?
14382A963  je  0x14382af4b                          nein -> Wurf
14382A969  xor edi, edi ; jmp 0x14382af8b           ja   -> kein Wurf, Modus 0
14382AF4B  mov rax, [rip+0x35cac36]                 Zufalls-Zustand
14382AF52  vmovss xmm1, [rip+0x292f032]             Schwelle 0,2 @0x146159F8C  (disp32 @0x14382AF56 = unser Schalter)
14382AF5A  mov ecx, eax ; shr rax, 0x20
14382AF60  imul rcx, rcx, 0x5cdcfaa7 ; add rcx, rax ; mov [rip+..], rcx
14382AF71  and ecx, 0x7fff                          n = 0..32767
14382AF77  vcvtsi2ss xmm0, xmm2, ecx
14382AF7B  vmulss xmm0, xmm0, [rip+0x292f329]       Wurf = n * 1/32767 @0x14615A2AC
14382AF83  vucomiss xmm1, xmm0                      vergleicht Schwelle (xmm1) mit Wurf (xmm0)
14382AF87  setae dil                                dil = 1, wenn Schwelle >= Wurf
14382AF8B  lea rbx, [rsp+0x120] ; mov rcx, rbx ; call 0x141bfc6f0      R anlegen
14382AF9B  mov cl, 1 ; call 0x145ecb060                                 Verschiebung 1..4
14382AFA2  mov rdx, [rsp+0x78] ; mov rcx, rbx ; mov r8d, eax ; mov r9d, edi
14382AFB0  call 0x1433a8d00                         (R, Kontakt-Teil, Verschiebung, dil)
14382AFB5  mov rax, [rbx+0x60] ... 14382AFCC mov [rsp+0x528], rax       info+0x158 = Maske
14382AFD4  mov [r14+0xa60], ecx                     Komp+0xA60 = jetzt
14382AFC7  mov edx, 0x1000 ; jmp 0x14382a98d -> 14382A99B call 0x141ac9120   Auftrag 0x1000
```
- Operanden: `vucomiss xmm1, xmm0` setzt CF, wenn xmm1 < xmm0. `setae` = CF = 0 = Schwelle ≥ Wurf.
  → dil = 1 in 20 % (0,2), 50 % (0,5), 100 % (1,0; 32767·(1/32767) = 1,0). Die 10. Lesung stimmt.
- 0x1433A8D00: `mov edx, r9d` → 0x141A99A80(Teil, dl); `test dl, dl ; jne 0x141a9a2a8` (0x141A99B02).
  - dl = 0 (Modus 0): Tags → 3,4,5 / 6,7,8 / 9,0xA,0xB / 0xC,0xD,0xE, Kopf-Tag → 1, sonst 0x40
    (0x141A9A748..0x141A9A7FA).
  - dl = 1 (Modus 1): nur 8 Tags: 0x72756AF6→0x10, 0x23396E61→0x12, 0xD203C972→0x14, 0x2371BF1D→0x16,
    0x989C16D2→0x11, 0x5EF1D1A8→0xF, 0x158F9456→0x15, 0xB5739701→0x13, sonst 0x40 (kein Kopf).
  - Ergebnis 0x40 → 0x1433A8D17 `cmp eax, 0x40 ; jne` → Rücksprung, **Maske bleibt 0**.
- 0x145874BB0(R, Teil, Verschiebung): Teil 3..14 und Verschiebung ≠ 0 → Tabelle (Bitgruppen 0x1248 / 0x2490),
  Maske wird über 0x1424AEB50 `mov [rcx+0x60], rdx` ersetzt; sonst 0x141B77B50 `or [rcx+rdx*8+0x60], 1<<Teil`.
  Im Modus 0 entsteht also **immer** genau ein gültiges Bit 3..14 (oder Bit 1 beim Kopf). Die Tabelle der
  11. Lesung (Verschiebung 1 → immer rumpfnah) stimmt.

Der 80-%-Zweig baut demnach eine gültige Abschnitts-Maske. An dieser Stelle geht nichts verloren.

### Warum trotzdem bei 0,2 / 0,5 / 1,0 immer `glied` herauskommt
Belegt: 0x1433A8D00 hat 7 Aufrufer (alle rel32-Aufrufe im `.text` gesucht):

| Aufruf | Funktion | Argumente (Verschiebung, Modus) | hängt an unserem Schalter 0x14382AF56? |
|---|---|---|---|
| 0x14382AFB0 | Kollisions-Handler 0x1438289A0 | (Wurf 1..4, dil) | ja |
| 0x142D79AB2 (ruft 0x141A99A80 direkt) | Aufprall-Funktion 0x142D78DD0 | eigener Wurf 0x142D79A70..0x142D79AAF mit derselben Konstante 0,2 (`setae dl`), keine Verschiebung | nein (eigener disp32 @0x142D79A7B) |
| 0x142D7947E | 0x142D78DD0 | (0, 0) | nein |
| **0x142D8BE37** | Quetsch-Funktion 0x142D8AEE0, Bruch-Stufe | **(0, 1) fest** | **nein** |
| 0x142D8BEDE | 0x142D8AEE0, Abriss-Stufe | (0, 0) fest | nein |
| **0x1426D8506** | Gore-Entscheidung 0x1426D7BA0, Fahrzeug-Wurf | **(0, 1) fest** | **nein** |
| 0x1426D8ABC | Gore-Entscheidung, Zähler-Weg (Kugeln/Explosion) | (0, 0) | nein |
| 0x143BACD1C | 0x143BACxxx (nicht gelesen) | (Wurf mit cl=0 → 0, 0) | nein |

Die Quetsch-Funktion 0x142D8AEE0 (belegt, 0x142D8BADD..0x142D8BE53):
```
142D8BADD  vmovss xmm0, [r15+r13+0x34] ; vsubss xmm10, xmm0, xmm8 ; vmovss [r15+r13+0x34], xmm10   Wert klingt ab
142D8C4AB  vaddss xmm10, xmm0, [r15+r13+0x34] ; vmovss [r15+r13+0x34], xmm10                        Wert wächst bei Kontakt
142D8BB06  vucomiss xmm10, xmm9(0) ; jb 0x142d8bca6                                                  Wert < 0 -> nichts
142D8BDDD  vmovss xmm0, [r15+r13+0x34]
142D8BDE4  vucomiss xmm0, xmm12 ; jae 0x142d8bed2      Wert >= Grenze T  -> 142D8BEDE call 0x1433a8d00 (R,Teil,0,0) = ABSCHNITT
142D8BDF9  vucomiss xmm0, [10,0 @0x146159BD0] ; jb     Wert < 10,0       -> nichts
142D8BE08  cmp byte [r15+r13+0x38], 0 ; jne            schon gebrochen   -> nichts
142D8BE22  call 0x144ead9e0 ; je                       Modell-Schalter
142D8BE31  xor r8d, r8d ; mov r9b, 1
142D8BE37  call 0x1433a8d00                            (R,Teil,0,1) = GLIED (Bruch)
142D8BE4D  mov byte [r15+r13+0x38], 1                  je Kontakt-Eintrag nur einmal
142D8BE3C  cmp qword [rsp+0x2b0], 0 ; jne 0x142d8bf4c  Maske != 0 -> 142D8C020 call 0x141ac9120(info, 0x1000)
```
Je Kontakt-Eintrag (0x40 Byte, Liste Komp+0xA70) führt das Spiel einen Wert, der bei Druck wächst und sonst abklingt.
Ab 10,0 gibt es **einmal** Modus 1 (= Bruch), erst ab der Grenze T den Abschnitt (Modus 0, das getroffene Stück).
Das passt zu Kevins Beobachtungen: `glied` = offener Bruch; „Reifen 3 s auf dem Bein" / sehr schweres Fahrzeug =
Glied ab (Wert erreicht T).

Der Fahrzeug-Wurf der Gore-Entscheidung (belegt): 0x1426D82A3 `vucomiss xmm7(p), xmm0(Wurf) ; jbe` →
0x1426D8500 `xor r8d, r8d ; mov r9b, 1 ; call 0x1433a8d00`. Mit `fahrzeug_immer=1` und `fahrzeug_wurf=voll`
(beides v0.10, **in allen drei Läufen an**: ini-Sicherung `better-gore.ini.vor-immer-20261211` und Log 16:28:11)
gewinnt dieser Wurf bei jedem tödlichen Fahrzeug-Treffer – und liefert fest Modus 1.

[Vermutung, stark gestützt] Die gemessenen `glied` stammen aus 0x142D8BE37 (Bruch-Stufe), vielleicht zusätzlich aus
0x1426D8506 – nicht aus dem Handler-Wurf. Stützen:
- Unabhängig von der Schwelle (Auftrag: 0 → 5×, halb → 2×, immer → 2×).
- Bei Schwelle 0,2 wären aus dem Handler-Wurf 4 von 5 Treffern Abschnitte; gemessen 0 von 5. Auf dem Weg dahinter
  gibt es aber keine Bedingung, die Abschnitt und Glied verschieden behandelt (siehe 2).
- Log 16:32:18–16:32:19: Leiche …200F56…, Spieler zu Fuß (`veh=0`, 7 km/h), 0,8 s nach einer Explosion:
  `teile_nr=0x13,0x14 klasse=glied`. Kein Spieler-Fahrzeug im Spiel, der Handler-Wurf mit `immer` hätte dieselbe Klasse,
  aber derselbe Ped lieferte direkt davor und zweimal danach `keins`.
- Lebender NPC …203046… (zustand 0, tot=0): 5 Zeilen `vorbereitet`, 5× `keins`. Mit `immer` hätte der Handler-Wurf
  hier Glieder liefern müssen, wenn sein Auftrag durchkäme.
- `verwalter_knochen=0 (kein_eintrag)` bei jedem `glied` passt zu Teil-Daten ohne Knochen (11. Lesung) – gilt für
  jede der drei Quellen, trennt sie also nicht.

Nebenbefund zur Messung (belegt): Komp+0xA60 hat **drei** Schreiber:
0x14382AFD4 (= jetzt), 0x142D79AD7 (= jetzt, in 0x142D78DD0) und 0x142D8CD1C (= jetzt − 500,
`mov ecx, 0xfffffe0c ; add eax, ecx`, in der Quetsch-Funktion, zusammen mit `[Eintrag+0x34] = 0`).
Die Zeile `aufprall-abriss vorbereitet` meldet alle drei. Im Log 16:28–16:33 haben 7 von 14 Zeilen `vor_ms` ≥ 500
(547, 602, 637, 672, 695, 712, 739) – das sind Rücksetzer der Quetsch-Funktion, keine vorbereiteten Abrisse.
„19 vorbereitete Abrisse" überzählt also, und ein Teil der `keins` hatte nie einen Auftrag.

## 2. Der Abschnitts-Zweig bis zum Bit: wo kann er abgelehnt werden

Weg (belegt): Maske → info+0x158 → 0x141AC9120(info, 0x1000) (Kopie nach Auftrag+0x40 über 0x140ECAFA0,
`or [Auftrag+0xC0], 0x1000` @0x141AC9278) → Abarbeiter 0x144BC47B0 → 0x1433A8E00 → je Teil 0x1433A9B50 →
0x1433A9730 → Bit (`cmove rbx` @0x1433A9404) → 0x145CEEFC0 (`teile`).

| Nr | Stelle | Bedingung zum Weiterkommen | hängt vom Teil ab? | auch im Explosions-/Kugel-Weg? |
|---|---|---|---|---|
| 1 | 0x144BC4887 | `test byte [info+0x81], 0x10` (Auftrag 0x1000) | nein | nein (kein Auftrag) |
| 2 | 0x144BC4894 / 0x144BC489D | `[Auftrag+0x568] & 4` oder `[info+0x230] & 2` (v0.11: `& 0x12`) | nein | nein |
| 3 | 0x1433A8E45..0x1433A8E91 | Ped-Id R+0 gültig | nein | ja |
| 4 | 0x1433A8E91 | `cmp qword [R+0x60], 0` Maske ≠ 0 | nur über 0x40 aus Modus 1 | ja |
| 5 | 0x1433A8EE6 | Freigabe 0x1433A9680 = 0x1433AB0B0 und nicht 0x144E52750 (außer R+0x6E) | nein | ja |
| 6 | 0x1433A9073 / 0x1433A9079 | Sperrbits 0x144EF6280(Id) +0x2E / +0xBA Bit 0x40 nicht gesetzt (Teile 3..0x16 gleich) | nein | ja |
| 7 | 0x1433A9082 | `cmp byte [R+0x6D], 1` → Aufprall (0) nimmt 0x1433A9B50 sofort, Gore (1) nimmt 0x1433A9730 und reiht ein | nein | Verzweigung |
| 8 | 0x1433A9BC6 | 0x145044930(Typ, Id) muss falsch sein; für Peds 0x144E59120: Komponente Zeile +0x12, `[+0x10] & 2` oder `[+0x14] & 3` (Maske @0x146175740) | nein | ja, aber später (Warteschlange 0x141ADBD57) |
| 9 | 0x1433A9730 | 0x144ED9FC0(Id), 0x1450A16E0(Id), Ped-Tags je Teil, 0x1452DF110, Teil-Daten 0x140997150 ≠ 0, Skelett 0x144E258A0, Knochen der Teil-Daten im Skelett und noch nicht im Verwalter-Eintrag (oder TD+0x44 = 0) | ja | ja, gleicher Aufruf, gleicher Hash R+0x68 |

Ped-Tags in 0x1433A9730 (belegt, ergänzt die 10. Lesung): die rumpfnahen Abschnitte haben **eigene** Tags –
3: 0xA723F973, 6: 0x2C577F37, 9: 0x32D893FF, 0xC: 0x2398C46E; dazu 4/5/0xF/0x10: 0xE44451CC,
7/8/0x11/0x12: 0xEE21E2CB, 0xA/0xB/0x13/0x14: 0x4D88DE50, 0xD/0xE/0x15/0x16: 0x5B065133
(Liste aus 0x140FA1680(Objekt+0xC8, 0x16B3013E)).

Was sich daraus ergibt:
- Belegt: Die einzige teil-abhängige Ablehnung ist Nr. 9. Sie ist für Aufprall und Explosion derselbe Aufruf mit
  denselben Argumenten; Explosionen trennen an denselben NPC-Typen die Teile 3..14 ab. Nr. 9 erklärt „nie Abschnitt"
  also nicht.
- Belegt: Nur der Aufprall-Weg hat Nr. 1, 2 und Nr. 8 **vor** dem Bit. Der Gore-Weg setzt das Bit ohne Nr. 8.
- Belegt: Die Bruch-Stufe 0x142D8BE37 baut ihr Info mit Treffer-Zeiger 0 (0x142D8BFF4 `xor eax, eax` →
  `[rsp+0x30]`, 0x14152D950 löscht dann Bit 0x10 in info+0x230). Ihre Aufträge kommen nur mit Zustand 5/6 (Bit 2)
  durch Nr. 2 – unser v0.11-Byte hilft dort nicht. Handler-Aufträge haben Bit 0x10 (0x14382A88E) und kommen mit
  v0.11 durch Nr. 2.
- **Offen:** welche Bedingung die Handler-Aufträge (Modus 0, gültige Maske) ablehnt. Statisch bleiben Nr. 5, 6
  und 8 zum Zeitpunkt des Abarbeiters (Ped steht noch / ist gerade getroffen), keine davon ließ sich einem Wert
  zuordnen. Ein Wert, „der beim Fahrzeug-Aufprall falsch ist", ist nicht belegt.
- [Vermutung] 0x145044930 heißt „Entity ist zum Entfernen vorgemerkt": der einzige gefundene Setzer von
  `[Komp+0x14]` Bit 0 (0x1424A5EEE `lock bts`) hängt die Entity-Id gleich danach in eine Ring-Liste. Für normale
  NPCs wäre das falsch → Nr. 8 wäre dann nicht die Sperre.
- [Vermutung] Ein Teil der `keins` mit `immer` ist Nr. 4: Modus 1 kennt nur 8 Tags; ein Kontakt-Teil ohne Glied-Tag
  (und jeder Kopf-Kontakt) liefert 0x40 → Maske 0 → `keins`, obwohl Komp+0xA60 schon geschrieben ist.

Vergleich mit dem Explosions-/Kugel-Weg (belegt): 0x1426D8ABC `(R, Teil, 0, 0)` → 0x1433A8E00 mit R+0x6D = 1
(0x1426D7D8B) → 0x1433A9730 → Bit → Warteschlange D+0xCC8 → 0x141ADBD57 → 0x1433A9B50. Gleiche Teile, gleiche
Prüfung Nr. 9, kein Auftrag, kein Abarbeiter.

## 3. Kleinste Änderung (Vorschlag, Kevin entscheidet)

### Schritt 0 – kein neuer Code, nur vorhandene Schalter (zuerst)
Ein Lauf mit `fahrzeug_immer=0`, `fahrzeug_x3=0` (Gore-Wurf wieder Original), `fahrzeug_ganzes_glied=0`,
`fahrzeug_aufprall=1`, Messung an.
- `glied` kommt weiter → Quelle ist die Bruch-Stufe 0x142D8BE37 → Patch C unten.
- `glied` verschwindet → Quelle war unser v0.10-Wurf 0x1426D8506 → Patch B unten.
- In beiden Fällen kein `abschnitt` → bestätigt, dass Handler-Aufträge nie ankommen; `fahrzeug_ganzes_glied`
  und `fahrzeug_aufprall` sind dann wirkungslos und Kandidaten zum Zurücknehmen.
Preis: ein Testlauf. Rückweg: ini-Zeilen zurück.

### Patch C – Bruch-Stufe trennt den rumpfnahen Abschnitt ab (keine Code-Höhle)
| Stelle | Original | Neu | Wirkung |
|---|---|---|---|
| 0x142D8BE31 (Datei 0x2D8B231), 6 Byte | `45 31 C0 41 B1 01` (`xor r8d, r8d ; mov r9b, 1`) | `41 B0 01 45 31 C9` (`mov r8b, 1 ; xor r9d, r9d`) | Aufruf wird (R, Teil, 1, 0): Modus 0, Verschiebung 1 → immer der rumpfnahe Abschnitt 3/6/9/12 |
| Variante, 1 Byte: 0x142D8BE36 (Datei 0x2D8B236) | `01` | `00` | (R, Teil, 0, 0): der getroffene Abschnitt, wie die Abriss-Stufe 0x142D8BEDE |

- Signatur (genau 1 Treffer im `.text`): `4C 89 F1 48 89 DA 45 31 C0 41 B1 01 E8 ?? ?? ?? ?? 48 83 BC 24 B0 02 00 00 00`
  bei 0x142D8BE2B, Patch bei +6 (Variante: Byte +11). Vor dem Schreiben Original prüfen.
- Bausteine: Aufruf (Teil, 0, 0) benutzt das Spiel selbst für Kugeln/Explosionen (0x1426D8ABC) und für die
  Abriss-Stufe (0x142D8BEDE); Verschiebung 1 → rumpfnah ist die Spiel-Tabelle 0x145874BB0 (0x145874BF9..0x145874C4A),
  die nur r8b liest (`test r8b, r8b`, `movzx eax, r8b`). Gleich lange Befehle, kein Sprung. Keine fremde Quelle
  (Repo/PR) dafür gefunden → [eigene Lösung] aus spieleigenen Aufrufen.
- Häufigkeit: genau dort, wo heute `glied` (Bruch) gemessen wird, also weiterhin nur wenn der Wert ≥ 10,0 ist, einmal
  je Kontakt-Eintrag, und nur wenn der Auftrag durch Nr. 2 kommt (NPC beim Bau des Info in Zustand 5/6).
- Preis: (1) die offenen Brüche entfallen an dieser Stelle; (2) Kopf-Kontakt: Modus 1 gibt für den Kopf 0x40
  (nichts), Modus 0 gibt Teil 1 → der Kopf-Weg von 0x1433A8E00 (0x1433A8FE2, Tags 0x378AD10C / 0x2F9EEF6E) läuft
  dann auch bei „nur Bruch"-Stärke – nicht gelesen, was er sichtbar macht; ohne das nur mit Code-Höhle
  (Kopf-Tag vorher abfragen); (3) mit Verschiebung 1 nie Mitte/Ende-Stücke; (4) Schreiben in `.text`, Prüfsummen
  des Spiels nicht untersucht (wie v0.9–v0.12).
- Rückweg: 6 Byte (bzw. 1 Byte) zurück; als ini-Schalter mit Standard 0 bauen.
- Hängt an der Vermutung aus 1 → erst Schritt 0.

### Patch B – nur falls Schritt 0 den v0.10-Wurf als Quelle zeigt
| Stelle | Original | Neu | Wirkung |
|---|---|---|---|
| 0x1426D8500 (Datei 0x26D7900), 6 Byte | `45 31 C0 41 B1 01` | `41 B0 01 45 31 C9` | Fahrzeug-Wurf der Gore-Entscheidung nimmt den rumpfnahen Abschnitt; läuft danach wie Kugeln/Explosionen (R+0x6D = 1, Warteschlange) |

- Signatur (1 Treffer): `48 8D 8C 24 E0 00 00 00 45 31 C0 41 B1 01 E8` bei 0x1426D84F8, Patch bei +8.
- Preis: mit `fahrzeug_wurf=voll` verliert dann **jeder** tödliche Fahrzeug-Treffer ein ganzes Glied (auch langsam);
  Kopf wie bei C. Rückweg: Bytes zurück, oder `fahrzeug_wurf=3` / `fahrzeug_x3=0`.

### Nicht empfohlen
Der Vorschlag der 11. Lesung (0x14382AF56 auf −0,0753 und `mov eax, 1` an 0x14382AF9D) ändert nur den Handler-Wurf.
Dessen Aufträge liefern nach den Messungen kein einziges Bit; solange die Ablehnung (2, offen) nicht gefunden ist,
wäre das der dritte wirkungslose Fix an dieser Stelle.

## 4. Messzeilen für den nächsten Lauf

Schritt 0 (ohne Neubau), je Lauf:
- Start: `fahrzeug-immer: aus`, `fahrzeug-wurf`/`fahrzeug-x3: aus`, `fahrzeug-ganzes-glied: aus (ini)`.
- `aufprall-ergebnis … klasse=glied` weiter vorhanden → Bruch-Stufe; nicht mehr vorhanden → v0.10-Wurf.

Nach Patch C (oder B): Beweis ist
`aufprall-ergebnis … teile_nr=3|6|9|0xC klasse=abschnitt rumpfnah=ja verwalter_knochen=N` mit
N > `verwalter_knochen_vorher`, `verwalter_maske` mit demselben Bit, und Kevin sieht das Glied ab.
Gegenbeweis: weiter `klasse=glied` (Patch an der falschen Quelle) oder `klasse=abschnitt` mit
`verwalter_knochen` unverändert (Buchung ohne Knochen → Darstellung dahinter lesen).

Sinnvolle Zusatzfelder (nur lesen, kein Spielaufruf), damit die Quelle in der Zeile steht:
- `quelle=jetzt|minus500`: Komp+0xA60 gegen die Spielzeit – ≥ 500 ms alt beim ersten Sehen = Rücksetzer
  0x142D8CD1C, keine Vorbereitung; solche Zeilen nicht als Abriss zählen.
- Quetsch-Einträge des Peds: Liste `[Komp+0xA70]`, Eintrag i bei `(i>>4)*0x410 + 0x10 + (i&15)*0x40`
  (0x142D8BE84..0x142D8BEBF), darin +0x34 Wert (f32), +0x30 (f32), +0x38 Bruch-Merker (u8); Komp+0xA68 (u32) geht
  als Größe an die Suche 0x145ECADE0. Ausgabe `quetsch_max=… bruch_neu=n`. Wechselt ein Merker 0 → 1 in derselben
  Sekunde wie das Bit, ist die Bruch-Stufe als Quelle bewiesen. [Vermutung zur Bedeutung von +0x30 und +0xA68;
  Aufbau gelesen, nicht gemessen]

## Offen
- Welche Bedingung die Handler-Aufträge (0x14382A99B, auch 0x142D79AEE) ablehnt – Nr. 5, 6 oder 8 zum Zeitpunkt
  des Abarbeiters. Ohne Zähler im Spielcode nicht zu trennen.
- Die Grenze T der Abriss-Stufe (xmm12 an 0x142D8BDE4: Eintrag+0x30 bzw. Ergebnis von 0x141A10520) und die
  Zuwachs-Formel 0x142D8C49B..0x142D8C4AB sind nicht ausgelesen. Ein Patch „Abriss schon ab 10,0" (Grenze senken
  statt Modus tauschen) wäre der zweite Weg, braucht aber diese Lesung.
- Was der Kopf-Weg (Teil 1) im Aufprall sichtbar macht.
- 0x143BACD1C (siebter Aufrufer) nicht gelesen.

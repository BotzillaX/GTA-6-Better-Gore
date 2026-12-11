# 11. Lesung: Aufprall-Abriss – Bit gesetzt, aber nichts zu sehen (11.12.2026)

Quelle: `D:\fdg\game_scarlett_master.exe` (Build 1794606036, Basis 0x140000000, SHA-256 e95020b2…a08993). Nur gelesen.
Werkzeug: rea/Ghidra wurde versucht (`open_binary`), der Import der 120-MB-exe lief in die 330-s-Startgrenze und wurde
geschlossen (Spiel lief, keine schwere Last). Gelesen wie die Lesungen 1–10 mit capstone + pefile (Wegwerf-Skript im
Scratchpad, gelöscht). rea-Sitzung ist geschlossen.

Anlass (Kevin, v0.12.0, `fahrzeug_ganzes_glied=halb`, `fahrzeug_aufprall=1`, shvi.log 15:27:35–15:27:36): Aufprall mit
3 NPCs bei 337 km/h. Log: ped …96B… `teile=0x2A0000`, ped …B6B… `teile=0x80000` (Bits 17/19/21 = Teile 0x11/0x13/0x15),
ped …A6B… nichts. Kevin hat zwei der drei NPCs genau angesehen: alle Gliedmaßen dran.

## Soll / Ist
- Soll: beim schnellen Anfahren fällt sichtbar ein Glied ab.
- Ist: das Spiel trägt „ganzes Glied“ (Teile 0xF..0x16) in die Maske ein, zu sehen ist nichts.
- Abweichung: Die Messung hat das Masken-Bit als „Glied ab“ gewertet. Das ist es nicht (siehe 1).

## 1. Was das Feld „teile“ wirklich ist

Belegt:
- `teile` = u64 `[[Komp+0x20]+0x180]`. Einziger Schreiber: 0x145CEEFC0 (`or [D+0x180], Maske`, 0x145CEEFFF), einziger
  Aufrufer 0x1433A9632 am Ende von 0x1433A8E00. Kugeln, Explosionen, Fahrzeug-Wurf und Aufprall-Abriss schreiben also
  **dasselbe Feld an derselben Stelle**.
- Welche Bits hineinkommen (rbx in 0x1433A8E00), je Teil 3..0x16:
  - Gore-Entscheidung (R+0x6D == 1, 0x1433A9082): Bit bleibt, wenn 0x1433A9730 wahr ist (0x1433A90A3). Die eigentliche
    Arbeit wird nur **vorgemerkt**: 0x14588C5E0 (0x1433A966A, nur wenn `[rsp+0x38] & 1`, das nur dieser Zweig setzt)
    hängt R (0x70 Byte) an die Warteschlange D+0xCC8 (0x14588C640). Abarbeiter: 0x14582EA00 (Zähler D+0xCCC, Zeiger
    D+0xCD0, Schritt 0x70) → 0x141ADBD10([0x14AB56D88], R) → je Teil 3..0x16 der Maske **0x1433A9B50** (0x141ADBD57).
  - Aufprall (R+0x6D == 0): sofort **0x1433A9B50** (0x1433A93F8); Bit bleibt, wenn sie 1 liefert.
  - Beide Wege benutzen dasselbe Objekt (Verwalter `[0x14AB56D88]`: 0x144BC49B2 für den Aufprall, 0x14582EA17 für die
    Warteschlange) und denselben Datensatz-Hash R+0x68 = 0xE4DF46D5 (Konstruktor 0x141BFC770; die Gore-Entscheidung
    schreibt R+0x68 nicht um).
- 0x1433A9B50 liefert 1, **sobald 0x145044930 falsch und 0x1433A9730 wahr ist** (0x1433A9BCB, 0x1433A9BFC); danach gibt
  es keinen Zweig mehr, der 0 liefert (Ende 0x1433AA5D2 `mov dil,1`). Ob dahinter wirklich ein Knochen getrennt oder ein
  Modell getauscht wurde, geht in den Rückgabewert nicht ein.
- 0x1433A9730 liefert 1 auch dann, wenn die Teil-Daten **keine Knochen** haben (`cmp [Teil-Daten+0x44],0; je → 1`,
  0x1433A9A93), sonst wenn mindestens ein Knochen der Teil-Daten im Skelett vorkommt (0x1400746E0) und noch nicht im
  Verwalter-Eintrag des Peds steht.

Folge: Das Masken-Bit heißt „dieses Teil wurde angenommen und verbucht“, nicht „sichtbar abgetrennt“. Die Messung
`aufprall-ergebnis … (ganzes_glied)` beweist nur die Buchung.

## 2. Was 0x1433A9B50 nach der Buchung tut – und wo es still nichts tut

Belegt (Teil-Daten TD = 0x140997150(Teil, Ped, 0xE4DF46D5), Eintrag 0x80 Byte je Teil, Laufzeitdaten, nicht in der exe):

| Schritt | Adresse | Bedingung | Wenn nicht erfüllt |
|---|---|---|---|
| Knochen-Schleife über TD+0x48 (Anzahl TD+0x44) | 0x1433A9D76–0x1433A9F32 | Anzahl ≠ 0; Knochen im Skelett (0x1400746E0); noch nicht im Verwalter-Eintrag | Knochen wird übersprungen, kein Fehler |
| Knochen im Verwalter eintragen (Liste Eintrag+0x10, Teil-Maske Eintrag+0x28) | 0x1433A9E23 → 0x1433AA720 | `byte [TD+0x74] == 0` (0x1433A9E0D) | nicht eingetragen |
| Ragdoll: Schalter „Knochen getrennt“ für den Knochen **und alle Kind-Knochen** | 0x1433A9F18 → 0x142D92C70 → 0x142D8CDF0 → 0x144F7BD40 (bool-Variable, Klasse 0x8255246C) | Komponente aus 0x144D9FA40 (Spalte `[0x14ABC3B18]`) vorhanden und Variable für den Knochen bekannt (0x142D77560 ≠ 0) | Rückgabe 0, keine Kinder, Aufrufer wertet nicht aus |
| Modell-/Wund-Tausch (Stumpf) | 0x1433A9FB1–0x1433AA39E → 0x1409956D0 → 0x1407A0E80 | `[TD+0x68] ≠ 0`; Ped hat diesen Tag noch nicht (0x140329F40); 0x1409956D0 findet eine Variante (TD+0x14 Anzahl, TD+0x18 Liste, Ped-Typ-Hash, Ersatz 0x1D632BA1) | kein Tausch (0x1433AA018 `je`) |
| Nachricht 0xC8A63DFC bzw. verzögerter Auftrag 0x1433AADB0 | 0x1433AA41C–0x1433AA56C | 0x144FB28C0(Id) | anderer Zweig |
| Aufprall-Komp +0x10 Bit 0x40, +0x4F0 = Zufallszeit | 0x1433AA58A / 0x1433AA592 | immer | – |

- In 0x1433A9B50 gibt es **keine** Abfrage von Entfernung/LOD und kein Budget/Pool für abgetrennte Teile; ein eigenes
  Objekt „abgetrenntes Glied“ wird hier nicht erzeugt (der Modell-Tausch läuft über 0x1407A0E80 mit Rückrufen
  0x1433AA930/0x1433AAB50).
- Verworfene Warteschlange gibt es nur im Gore-Weg: D+0xCC8 wird im Abbau von D geleert (0x1401610B7), der Abarbeiter
  läuft nur für Typ 3 (0x14582E9E4). Der Aufprall-Weg arbeitet sofort, nichts kann verfallen.
- Ereignis 0x145895480 → `[0x14A922F98]`-Tabelle 0x1463F1B30 Platz +0x30 = 0x14111DDA0 → Objekt 0x146B0D1F0, Tabelle
  0x1463F1F80 Platz +0xE8 = 0x1458954B0: nur wenn Ped und Angreifer (R+4) gültig und 0x144DA28F0(Ped) → 0x14330BD10.
  Keine Darstellung. [Vermutung] Netz-Abgleich.
- Nur für Teile ≥ 0xF tut 0x1433A8E00 zusätzlich (0x1433A940B–0x1433A94BC): Fließkomma-Variable mit Namen `[TD+0x70]`
  (Klasse 0x9C708CE0) in der Komponente aus 0x145028560 auf einen Zufallswinkel 45°–60° (Bogenmaß) setzen, falls noch
  nicht gesetzt (0x144EFD710 / 0x144F82240).

## 3. „Stück“ gegen „ganzes Glied“

Belegt:
- Das Spiel trennt die Masken-Bits selbst in zwei Klassen: `test 0x3FF9` (Kopf + Abschnitte 3..13) und `test 0x3F8000`
  (Teile 0xF..0x15) ergeben zwei getrennte Merker (0x1426D9D9D/0x1426D9DA8, 0x140C76901/0x140C76911).
- Modus 1 von 0x141A99A80 (liefert 0xF..0x16) benutzen nur die Fahrzeug-Wege: Aufprall-Abriss 0x14382AFB0 (dil) und
  Fahrzeug-Wurf 0x1426D8506 `(R, Teil, 0, 1)`. Kugeln/Explosionen nehmen Abschnitte (0x1426D8ABC `(R, Teil, 0, 0)`).
  Im selben Lauf: Tod 15:28:51 `teile=0x1E00`, 15:29:49 `teile=0x208` – Bits 3/9..12, also Abschnitte.
- 0x142D92C70 läuft rekursiv über alle Kind-Knochen (Schleife 0x142D92CCE). Ein **rumpfnaher Abschnitt** (3/6/9/12)
  schaltet damit den ganzen Rest des Glieds mit.
- Abschnitts-Wahl des Aufpralls (dil = 0): 0x145ECB060(1) liefert die Verschiebung 4 (20 %), 3 (40 %), 2 (10 %), 1 (30 %)
  (Schwellen 0,2 @0x146159F8C, 0,6 @0x14615A220, 0,7 @0x14615A200). 0x145874BB0 **ersetzt** die Maske
  (0x1424AEB50 `mov [R+0x60], rdx`):

  | getroffen | Verschiebung 1 | 2 | 3 | 4 |
  |---|---|---|---|---|
  | rumpfnah (3/6/9/12) | rumpfnah | rumpfnah | Mitte | Ende |
  | Mitte (4/7/10/13) | rumpfnah | Mitte | Mitte | Ende |
  | Ende (5/8/11/14) | rumpfnah | Mitte | Mitte | Ende |

  Verschiebung 1 ergibt also immer den rumpfnahen Abschnitt.

[Vermutung] (stark gestützt, nicht bewiesen):
- Teile 0xF..0x16 sind im Datensatz keine Abtrenn-Ziele, sondern „Glied gebrochen“: ihre Teil-Daten haben keinen
  Stumpf-Tausch (TD+0x68 = 0) bzw. keine einzutragenden Knochen (TD+0x44 = 0 oder TD+0x74 ≠ 0), dafür den Winkel
  45°–60° (nur für diese Teile, siehe 2). Dafür spricht: eigene Klasse 0x3F8000, nur Fahrzeug-Wege, Winkel-Variable,
  Kevins Blick (Bits gesetzt, alle Glieder dran). Dagegen spricht nichts Gelesenes; die Teil-Daten selbst stehen nicht
  in der exe.
- Kevins „ganzes Bein ab“ mit v0.9.1 war dann **kein** Teil 0x13/0x15, sondern ein rumpfnaher Abschnitt (9 oder 12) aus
  dem 80-%-Zweig des Aufprall-Abrisses bei einem schon liegenden NPC. Die „Knochen“ aus v0.11 sind Mitte/Ende-Abschnitte.
- Eigene Änderung als Ursache: v0.12 hat den Anteil „ganzes Glied“ von 20 % auf 50 % (`halb`) bzw. 100 % (`immer`)
  gehoben und damit genau die Klasse verstärkt, die nichts abtrennt. Im Lauf 15:27 waren beide gebuchten Abrisse aus
  dieser Klasse.

## 4. Kleinste Änderung (Vorschlag, Kevin entscheidet)

Schritt 0 (kein neuer Code): `fahrzeug_ganzes_glied=0` → Original 20 %. Erwartung wie v0.11: meist Abschnitte, davon
rund ein Drittel rumpfnah.

Für „beim Anfahren geht ein ganzes Glied ab“ (beides nur im Kollisions-Handler 0x1438289A0):

| Stelle | Original | Neu | Wirkung | Preis | Rückweg |
|---|---|---|---|---|---|
| 0x14382AF56, disp32 der Schwelle (Datei 0x382A356) | `32 F0 92 02` → 0,2 (0x146159F8C) | `32 69 93 02` → −0,0753 (0x14616188C, `8A 26 9A BD`) | `−0,0753 ≥ Wurf` nie wahr → dil = 0 → nie Teile 0xF..0x16, immer Abschnitt | „Glied gebrochen“ (falls es das ist) entfällt beim Anfahren | Original zurück (= `fahrzeug_ganzes_glied=0`) |
| 0x14382AF9D, `call 0x145ECB060` (Datei 0x382A39D) | `E8 BE 00 6A 02` | `B8 01 00 00 00` (`mov eax,1`) | Verschiebung immer 1 → immer rumpfnaher Abschnitt = ganzes Glied ab Ansatz | keine Mitte/Ende-Abschnitte mehr beim Anfahren → Knochen-Optik aus v0.11 entfällt (Kevin wollte beides) | Original zurück |

- Signatur für beide (genau 1 Treffer in .text): `B1 01 E8 ?? ?? ?? ?? 48 8B 54 24 78 48 89 D9 41 89 C0 41 89 F9 E8`
  bei 0x14382AF9B, Aufruf bei +2. Der zweite Aufrufer von 0x145ECB060 (0x143BACD09) bleibt unberührt.
- Bausteine: Schwellen-Tausch wie v0.12 (gleiche Stelle, andere vorhandene Konstante); Aufruf durch gleich langen
  Befehl ersetzen ist neu für diesen Mod → [eigene Loesung], 5 Byte, kein Sprung, keine Code-Höhle.
- Beides hängt an der Vermutung aus 3. Erst messen (5), dann einbauen.
- Risiko wie bisher: Schreiben in `.text`, Prüfsummen des Spiels nicht untersucht.

Alternative „über den Fahrzeug-Wurf der Gore-Entscheidung“: bringt nichts. Der Wurf wählt ebenfalls Modus 1
(0x1426D8506 `(R, Teil, 0, 1)`, Teile 0xF.. bzw. 0x13/0x15 bei Tag 0x169C62D9) und landet über die Warteschlange in
derselben 0x1433A9B50. Warum er bei 337 km/h gar nicht läuft, ist in dieser Lesung nicht neu gelesen (9. Lesung:
E+0x10 Bit 1 ist es nicht; dil-Stufe `[[C+0x20]+0xB4] ≥ 5` ungemessen).

## 5. Messzeile für den nächsten Lauf

Je `aufprall-ergebnis` zusätzlich (alles per ReadProcessMemory, kein Spielaufruf):
- `teile_nr=` die gesetzten Bit-Nummern (z. B. `0x13,0x15` oder `9`), Klasse `abschnitt` (3..14) / `glied` (0xF..0x16).
- Verwalter-Eintrag des Peds: V = `[0x14AB56D88]` (Lesestelle 0x144BC49B2 oder 0x14582EA17), Einträge `[V+0x10]`,
  Anzahl u16 `[V+0x18]`, je 0x38 Byte: +0 Ped-Zeiger, +0xC Knochen-Anzahl, +0x28 Teil-Maske (Aufbau 0x1433AA720,
  Suche 0x140456DE0). Ausgabe `verwalter_knochen=N verwalter_maske=0x…`.
- Aufprall-Komp (0x1450F21C0): `[Komp+0x10] & 0x40` und `[Komp+0x4F0]` vorher/nachher = 0x1433A9B50 lief bis zum Ende.
- Entfernung Spieler–Ped beim Ergebnis.

Auswertung:
- `glied` + `verwalter_knochen=0` + Kevin „alles dran“ → Vermutung 3 bestätigt (Teil-Daten ohne Knochen).
- `abschnitt` mit rumpfnahem Bit + `verwalter_knochen>0` + Kevin „Glied ab“ → Patch aus 4 ist der Weg.
- `abschnitt` + `verwalter_knochen>0` + Kevin „nichts“ → die Darstellung hängt hinter dem Verwalter (Ragdoll-Schalter
  0x142D8CDF0 ohne Komponente bei noch stehendem NPC, oder Modell-Tausch 0x1409956D0 ohne Variante) → dort weiterlesen.
- Günstigster Lauf dafür: `fahrzeug_ganzes_glied=0`, sonst alles wie v0.12.

## Offen
- Teil-Daten der Teile 0xF..0x16 (TD+0x44, +0x68, +0x70, +0x74) sind Laufzeitdaten; nicht gelesen.
- Wer den Verwalter-Eintrag in die Darstellung übersetzt (Leser von Eintrag+0x10/+0x20), ist nicht gelesen.
- 0x145044930 (für Peds 0x144E59120) weiter ohne Bedeutung; liefert sie wahr, gibt es kein Bit (`keins`).

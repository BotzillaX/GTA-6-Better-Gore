# Stand: Better Gore

- **Status:** in-arbeit
- **Version:** 0.13.0 – wie 0.12.0, dazu nur Messung plus Vorschlag A (kein neuer Byte-Patch im Spielcode):
  `messung_explosion` (Zeile je Explosion und NPC), `explosion_gezielt` (Explosions-Knochen reihum statt Zufall per Uhr),
  erweiterte Aufprall-Messung (Teil-Nummern, Klasse, Verwalter-Eintrag, Entfernung). Gebaut 11.12.2026 16:07,
  **noch nicht installiert, noch nicht getestet**. Rückfall: v0.12.0 in `releases\` (installiert seit 15:19).
- **Installierte ini (Stand 11.12. 16:00):** `fahrzeug_ganzes_glied=0` (Original 20 %), sonst wie v0.12.
- **Angelegt:** 10.12.2026 aus `vorlagen\shvi-plugin`

## Wie es funktioniert
Siehe Kopf von `src/better_gore.cpp` und `recherche-sperre.md`. Ein einziger 4-Byte-Wert (`cmp eax, 10000` in 0x1433AB0B0)
wird beim Start per eindeutiger Signatur gefunden, geprüft (muss 10000 sein) und auf den ini-Wert gesetzt; beim Entladen
zurück. Gore-Tabellen der Waffen: Zuwachs mal Faktor, alle 30 s geprüft, beim Entladen zurück.

## Nächster Test (v0.13.0) – messen: Explosion je Teil, Aufprall „gebucht oder ab?“

Zwei offene Fragen, beide werden in **einem** Lauf gemessen. v0.13.0 ändert am Spielcode nichts Neues.

**A. Explosionen** (recherche-explosion.md, 11. Lesung)
- Soll (Kevin 11.12. 15:30): 2–3 Granaten auf/neben einer Leiche reißen alle Glieder ab.
- Ist (v0.12.0): mehr als 10 Granaten.
- Gelesen: eine Explosion trennt je NPC genau **ein** Teil; ein Teil, dessen Knochen schon fehlen, wird abgelehnt. Der
  Zufalls-Knochen (alle 100 ms) zielte oft auf ein schon fehlendes Glied (Rechnung ≈ 20 Explosionen je Leiche).
- v0.13.0 (`explosion_gezielt=1`, Vorschlag A): Knochen steht fest und geht nach jeder Explosion reihum weiter
  (Oberschenkel L/R, Oberarm L/R). Erwartung: **etwa 4** Granaten je Leiche, nicht 2–3 – mit „ein Teil pro Explosion“
  ist 4 das Minimum. Für 2–3 braucht es Vorschlag B+/C (neuer Spielcode-Patch) – Kevin entscheidet nach der Messung.

**B. Aufprall** (recherche-aufprall-anzeige.md, 11. Lesung)
- Soll: beim schnellen Anfahren fällt sichtbar ein Glied ab.
- Ist (v0.12.0, 15:27, `halb`): Bits 17/19/21 gebucht, Kevin sah bei 2 von 3 NPCs alle Glieder dran.
- Gelesen: das Bit in `teile` heißt nur „angenommen und verbucht“. [Vermutung] Teile 0xF..0x16 sind „Glied gebrochen“,
  nicht „Glied ab“; sichtbar ab geht ein rumpfnaher Abschnitt (3/6/9/12).
- Lauf mit `fahrzeug_ganzes_glied=0` (steht seit 16:00 so in der installierten ini): Original 20 % Glied, 80 % Abschnitt.

| Nr | Schritt (Kevin spielt normal) | Erwartete Log-Zeile / Beobachtung | Gefunden | Kevin gesehen | Ja/Nein |
|---|---|---|---|---|---|
| 1 | Spiel geladen | `better-gore: geladen v0.13.0` | | | |
| 2 | Spiel geladen | `better-gore: explosion-glieder: an (gezielt), …+0x4BBDA14 … jetzt 3314F242 (skel_l_thigh)` | | | |
| 3 | Spiel geladen | `better-gore: explosion-messung: an, knochen-wahl gezielt (reihum), teile ok, zaehler ok, verwalter ok, …` | | | |
| 4 | Spiel geladen | `better-gore: fahrzeug-messung: an, …, teile ok, verwalter ok` und `fahrzeug-ganzes-glied: aus (ini)` | | | |
| 5 | Eine Leiche, Granaten **einzeln** (ca. 2 s Abstand) 1–2 m **neben** die Leiche, bis nur der Rumpf bleibt | je Granate `explosion nr=…`, je NPC `explosion-teile …`, danach `explosion-gezielt: naechster knochen …`; **Anzahl Granaten** (Erwartung ≈ 4–6) | | | |
| 6 | Zweite Leiche, 3 Granaten **direkt auf** den Körper | `explosion-teile …` – zeigt, ob „direkt drauf“ den Knochen-Tausch umgeht (`keins`, `zaehler4` gestiegen, `glied_vorher_dran=ja`) | | | |
| 7 | 5–10 NPCs mit ≥ 60 km/h anfahren (gern 300+), danach **jeden** kurz ansehen: Glied ab / Knochen sichtbar / nichts | je Abriss `aufprall-ergebnis … teile_nr=… klasse=abschnitt (oder glied) rumpfnah=… verwalter_knochen=N … dist=…` | | | |
| 8 | Gegenprobe Kugeln: Pistole auf lebenden NPC und auf Leiche | wie in v0.12 (kein Unterschied) | | | |

Auswertung Schritt 5/6, je `explosion-teile`-Zeile (per Skript zählen, steht auch in der `bilanz` hinter `explosionen=`):

| Zeile | Bedeutung | Folge |
|---|---|---|
| `neu≠0` (`stueck n`) | Teil ab; `knochen` ↔ `stueck` ist die Abbildung Knochen → Stück-Nummer (`explosion-abbildung`) | zählt für „Granaten je Leiche“ |
| `keins`, `zaehler4` unverändert | kein Ereignis (außer Reichweite oder Freigabe davor) | Reichweite/Stufen prüfen, nicht die Knochen-Wahl |
| `keins`, `zaehler4` gestiegen, `glied_vorher_dran=nein` | Explosion zielte auf ein schon fehlendes Glied (beweist Frage 3 der Lesung) | mit `gezielt` sollte das selten sein; häufig → Abbildung stimmt nicht, `explosion-abbildung` ansehen |
| `keins`, `zaehler4` gestiegen, `glied_vorher_dran=ja` | Knochen-Tausch hat nicht gegriffen (echter Treffer-Teil → Kandidat für Vorschlag E) oder Ped-Tag/Wurf hat abgelehnt | häuft sich das in Schritt 6 → Vorschlag E Kevin vorlegen |
| `ganzes_glied n` | bei Explosionen nicht erwartet (Modus 0) | wenn doch: Lesung prüfen |
| Summe je Leiche | Anzahl `explosion`-Zeilen, bis alle vier Glieder ab sind (Kevins Blick + `teile`) | ≈ 4 → A wirkt; für 2–3 dann B+/C entscheiden |

Achtung: `glied_vorher_dran` mit `abbildung=vermutet` benutzt die erwartete Stück-Nummer (Oberschenkel L/R = 9/12,
Oberarm L/R = 3/6) [Vermutung]; erst `abbildung=gelernt` ist gemessen. `dist` ist eine Stufe (1/2/3/5/8/12 m).

Auswertung Schritt 7, je `aufprall-ergebnis`-Zeile zusammen mit Kevins Blick:

| Zeile | Kevin | Bedeutung | Folge |
|---|---|---|---|
| `klasse=glied`, `verwalter_knochen` nicht gestiegen (gleich `verwalter_knochen_vorher`, meist 0) | alles dran | Vermutung bestätigt: Teile 0xF..0x16 trennen nichts ab (Teil-Daten ohne Knochen) | `fahrzeug_ganzes_glied` bleibt 0; Patch aus Lesung Punkt 4 (immer Abschnitt, Verschiebung 1) Kevin vorlegen |
| `klasse=abschnitt`, `rumpfnah=ja`, `verwalter_knochen` gestiegen | Glied ab | rumpfnaher Abschnitt = ganzes Glied ab | Patch aus Lesung Punkt 4 ist der Weg |
| `klasse=abschnitt`, `rumpfnah=nein`, `verwalter_knochen` gestiegen | Knochen/Stück ab | Mitte/Ende-Abschnitt = die Knochen-Optik aus v0.11 | wie erwartet |
| `klasse=abschnitt`, `verwalter_knochen` gestiegen | nichts | Darstellung hängt hinter dem Verwalter (Ragdoll-Schalter 0x142D8CDF0 / Modell-Tausch 0x1409956D0) | dort weiterlesen |
| `klasse=keins` | nichts | 0x1433A8E00 hat abgelehnt | wie v0.12: 0x145044930 / Ped-Tags lesen |
| `verwalter=unbekannt` | – | Verwalter nicht lesbar (Signatur/Zeiger) | Startzeile 4 prüfen, Messung reparieren |

`aufprall_bit40=0->1` bzw. geändertes `aufprall_4F0` heißt: 0x1433A9B50 lief bis zum Ende (Lesung Punkt 2).

### Preis und Rückweg (v0.13.0)
- `explosion_gezielt=1`: nie nur Unterschenkel/Unterarm ab – immer ab Oberschenkel/Oberarm. Kevin hatte „nur
  Oberschenkel/Oberarm“ in v0.9.0 abgelehnt (damals per Zufall, kein sichtbarer Gewinn). Bei mehreren Leichen gilt ein
  Knochen für alle. Hilft nicht, wenn die Granate den Körper direkt trifft (echter Treffer-Teil). Explosionen, die
  beginnen, während eine andere noch „steht“, werden nicht einzeln erkannt. Rückweg: `explosion_gezielt=0`.
- Messung: 2 Spielbefehle je Bild, alles andere nur bei einer Explosion und höchstens 1 s danach (≤ 24 NPCs).
  Rückweg: `messung_explosion=0`.
- Kein neues Schreiben in den Spielcode; der Knochen-Patch 0x144BBDA14 ist der aus v0.7.

## Test v0.12.0 – ganzes Glied beim Anfahren (erledigt: Nein – Bit gebucht, nichts zu sehen)

Ergebnis 11.12. 15:27:35–15:27:36 (`fahrzeug_ganzes_glied=halb`, 337 km/h, 3 NPCs): `teile=0x2A0000` und `teile=0x80000`
(Bits 17/19/21 = Teile 0x11/0x13/0x15 gebucht), dritter NPC nichts. Kevin hat 2 der 3 NPCs angesehen: **alle Glieder
dran**. → Das Masken-Bit beweist nur die Buchung (recherche-aufprall-anzeige.md). Seit 16:00 steht
`fahrzeug_ganzes_glied=0` in der installierten ini. Weiter mit der Messung v0.13.0 oben. Der Plan unten bleibt als Beleg.

Soll (Kevin 11.12.2026): Beim schnellen Anfahren fällt ein Glied wirklich ab; Knochen sichtbar ist erwünscht, aber nicht
statt des Glieds. Ist mit v0.11.0 (15:05–15:08): 10 Abrisse vorbereitet (62–341 km/h), 4 Tode mit
`abriss_vorbereitet=ja`, kein Glied ab, zweimal Knochen aus einem Körperteil.

Ursache (10. Lesung, recherche-sperre.md): Der Aufprall-Abriss wählt selbst, was abgeht – 20 % das ganze Glied
(Teile 0xF..0x16), 80 % nur den getroffenen Abschnitt (Teile 3..14), der noch zufällig am Glied entlang verschoben wird
(0x14382AF4B, 0x145ECB060, 0x145874BB0). Der Fahrzeug-Wurf der Gore-Entscheidung nimmt dagegen **immer** das ganze Glied
(0x1426D8506) – das war Kevins „ganzes Bein ab“ mit v0.9.1. [Vermutung] Die Knochen sind der 80-%-Zweig.

| Stelle | Original | v0.12.0 | Schalter (Standard) |
|---|---|---|---|
| 0x14382AF56, disp32 von `vmovss xmm1, [0,2]` vor `setae dil` | → 0,2 (0x146159F8C): 20 % ganzes Glied | → 1,0 (0x145FC6ED8): immer; `halb` → 0,5 (0x145FC6EDC) | `fahrzeug_ganzes_glied=immer` |

| Nr | Schritt (Kevin spielt normal) | Erwartete Log-Zeile / Beobachtung | Gefunden | Kevin gesehen | Ja/Nein |
|---|---|---|---|---|---|
| 1 | Spiel geladen | `better-gore: geladen v0.12.0` | | | |
| 2 | Spiel geladen | `better-gore: fahrzeug-ganzes-glied: an (immer), larp-image-…+0x382AF56 chance ganzes glied 0.2 -> 1, gelesen 1` | | | |
| 3 | Spiel geladen | `better-gore: fahrzeug-messung: an, …, teile ok` | | | |
| 4 | 5–10 NPCs mit ≥ 60 km/h anfahren (gern 300+ km/h) | je Abriss `aufprall-ergebnis … (ganzes_glied) … ganzes_glied=ja`; **ganzes Glied ab: ja** | | | |
| 5 | NPC langsam anrempeln, er überlebt | kein `aufprall-ergebnis` mit `ganzes_glied` – wenn doch: Preis aus v0.11 (harter Aufprall ohne Tod) | | | |
| 6 | Gegenprobe Kugeln: Pistole auf lebenden NPC, Granate daneben | wie in v0.11 (kein Unterschied) | | | |

Auswertung Schritt 4 (beweist, wo es hängt):
- `(ganzes_glied)` und Glied ab → **Ja**.
- `(ganzes_glied)` und kein Glied ab → das Spiel trägt das Glied als fehlend ein, zeigt es aber nicht → nächste Lesung
  in 0x1433A9B50 (Teil-Modell, nur Aufprall-Weg) bzw. Ereignis 0x145895480.
- `(keins)` → 0x1433A8E00 hat abgelehnt (0x145044930, Ped-Tags in 0x1433A9730, Teil-Sperrbits) – dann dort weiterlesen.
- Gegenprobe Knochen: mit `fahrzeug_ganzes_glied=0` sollten Knochen-Fälle `(stueck)` zeigen (beweist die Vermutung).

### Preis und Rückweg (v0.12.0)
- `immer`: der Aufprall-Abriss trennt nie mehr nur ein Stück ab → die Knochen-Optik (80-%-Zweig) fällt beim Anfahren weg.
  Kevin wünscht beides: `halb` = je etwa die Hälfte ganzes Glied / Stück mit Knochen. Kevin entscheidet nach dem Test.
- `fahrzeug_ganzes_glied=0` = Original (20 %). Gilt nur für den Kollisions-Handler 0x1438289A0, nicht für Kugeln/Explosionen
  und nicht für die drei anderen Aufprall-Funktionen mit Auftrag 0x1000 (0x142D78DD0, 0x142D8AEE0, 0x1424FC9B0 – deren
  eigene Teile-Wahl nicht gelesen).
- Risiko wie v0.9/v0.10: 4 Byte im Spielcode, Prüfsummen des Spiels nicht untersucht.

## Test v0.11.0 – Abriss beim Anfahren (erledigt: teilweise)

Kevin 11.12. 15:05–15:08, Trainer-Boost (~340 km/h), Log per Skript: Zeilen 1–3 da (`fahrzeug-aufprall: an … gelesen 12`),
`aufprall_abriss=10`, 4 Tode `2335D2E1` mit `abriss_vorbereitet=ja`. **Kein Glied ab**, aber zweimal Knochen aus einem
Körperteil (NPCs nur angefahren, nicht eingeklemmt). → Die Sperre im Abarbeiter ist offen; was abgeht, entscheidet der
20/80-Wurf (10. Lesung) → v0.12.0.

## Alter Testplan v0.11.0

Soll (Kevin 11.12.2026): Ein tödlicher Fahrzeug-Aufprall reißt praktisch immer ein Glied ab. Kugeln und Explosionen
wie bisher. Ist mit v0.10.0 (Test 14:37–14:38): bis ~340 km/h angefahren, 4 Tode (`2335D2E1` ×3, `4C9EF866` ×1),
kein Glied ab.

Ursache (9. Lesung, recherche-sperre.md): Kollisionen haben einen **eigenen** Abriss, nicht die Gore-Entscheidung, die
v0.9/v0.10 geändert haben. Der Kollisions-Handler bereitet ihn beim ersten Aufprall vor (Teil ist ein Glied-Stück,
500-ms-Sperre frei, |Aufprall| > 15,0), der Auftrags-Abarbeiter wirft ihn weg, wenn der NPC beim Aufprall nicht schon
sterbend/tot war (Zustand 5/6, `test byte [info+0x230], 2` bei 0x144BC489D).

| Stelle | Original | v0.11.0 | Schalter (Standard) |
|---|---|---|---|
| 0x144BC48A3, Maske in `test byte [info+0x230], imm8` | `02` (NPC muss beim Aufprall schon Zustand 5/6 haben) | `12` (Treffer-Teil reicht) | `fahrzeug_aufprall=1` |

Was dann abgeht, entscheidet das Spiel selbst: 20 % ganzes Glied, 80 % das getroffene Stück (Unterschenkel, Fuß …).

| Nr | Schritt (Kevin spielt normal) | Erwartete Log-Zeile / Beobachtung | Gefunden | Kevin gesehen | Ja/Nein |
|---|---|---|---|---|---|
| 1 | Spiel geladen | `better-gore: geladen v0.11.0` | | | |
| 2 | Spiel geladen | `better-gore: fahrzeug-aufprall: an, larp-image-…+0x4BC48A3 maske 02 -> 12, gelesen 12` | | | |
| 3 | Spiel geladen | `better-gore: fahrzeug-messung: an, komponente …, spielzeit ok, zustand ok, tempo ok` | | | |
| 4 | 5–10 NPCs mit ≥ 60 km/h anfahren (auch 300+ km/h) | je Tod `tod … tempo=… km/h zustand_vorher=… abriss_vorbereitet=ja fix=an`, davor `aufprall-abriss vorbereitet …`; **Glied/Stück ab: ja** | | | |
| 5 | NPC langsam anrempeln, er überlebt | keine `tod`-Zeile; ab: nein (Soll) – wenn doch: Preis, siehe unten | | | |
| 6 | Gegenprobe Kugeln: Pistole auf lebenden NPC, Granate daneben | wie in v0.10 (kein Unterschied) | | | |

Auswertung Schritt 4 (beweist, wo es hängt):
- `abriss_vorbereitet=ja` und Glied ab → **Ja**, Ursache war der Auftrags-Abarbeiter.
- `abriss_vorbereitet=ja` und nichts ab → der Abriss scheitert noch danach (Freigabe 0x1433A8E00) – nächste Lesung dort.
- `abriss_vorbereitet=nein` → das Spiel hat beim Aufprall gar nichts vorbereitet (Kontakt-Teil kein Glied-Stück,
  500-ms-Sperre, Aufprall ≤ 15,0, oder `(keine aufprall-komponente)`) – dann liegt die Sperre vor dem Abarbeiter.
- `zustand_vorher` = Zustand des NPC beim letzten Blick vor dem Tod (5/6 = sterbend/tot, sonst steht/läuft er).

### Preis und Rückweg (v0.11.0)
- Der Abarbeiter fragt nicht nach „tödlich“: Ein harter Aufprall (über der Spiel-Schwelle 15,0, Einheit nicht belegt)
  kann auch einem NPC, der überlebt, ein Glied nehmen. Rückweg: `fahrzeug_aufprall=0` (Original).
- Gilt für alle Aufprall-Wege mit diesem Auftrag (Kollisions-Handler und drei weitere Aufprall-Funktionen des Spiels,
  9. Lesung), nicht für Kugeln/Explosionen.
- Risiko wie v0.10: 1 Byte im Spielcode, Prüfsummen des Spiels nicht untersucht.

## Test v0.10.0 – Fahrzeug-Abriss (erledigt: Nein)

Soll (Kevin 11.12.2026): Ab etwa 60 km/h reißt ein tödlicher Aufprall praktisch immer ein Glied ab. Kugeln und
Explosionen wie bisher. Ist mit v0.9.1: bei ~80 km/h manchmal ein Bein, manchmal nichts; langsam über den Kopf nichts.

Was v0.10.0 ändert (alles im Maschinencode gelesen, recherche-sperre.md 6.–8. Lesung):

| Stelle | Original | v0.10.0 | Schalter (Standard) |
|---|---|---|---|
| 0x1426DFFFC, Maske in `test byte [info+0x230], imm8` | `0E` (NPC muss schon am Boden sein) | `1E` (Treffer-Teil reicht) | `fahrzeug_immer=1` |
| 0x1426D829F, disp32 des `vmulss` im Wurf | → 1/32767 (0x14615A2AC) | → 1e-6 (0x145FC6F00); mit `fahrzeug_wurf=3` → 1e-5 (0x146163E70) | `fahrzeug_x3=1`, `fahrzeug_wurf=voll` |

Erwartete Chance bei tödlichem Aufprall: Die Funktion liefert 0,25 (oder 0,5–0,95); der Wurf liegt mit `voll` bei
höchstens 0,0328 → **100 %**, mit `3` bei höchstens 0,328 → 76 % (25001 von 32768) bei Chance 0,25.

| Nr | Schritt (Kevin spielt normal) | Erwartete Log-Zeile / Beobachtung | Gefunden | Kevin gesehen | Ja/Nein |
|---|---|---|---|---|---|
| 1 | Spiel geladen | `better-gore: geladen v0.10.0` | | | |
| 2 | Spiel geladen | `better-gore: fahrzeug-immer: an, larp-image-…+0x26DFFFC maske 0E -> 1E, gelesen 1E` | | | |
| 3 | Spiel geladen | `better-gore: fahrzeug-wurf: an (voll), larp-image-…+0x26D829F wurf x1/32767 -> x1e-06 (chance x30.52, wurf hoechstens 0.0328, chance 0.25 -> immer)` | | | |
| 4 | 5–10 NPCs mit ≥ 60 km/h tödlich anfahren | je Tod `better-gore: tod ped=… ursache=2335D2E1`; Glied ab: ja/nein je NPC | | | |
| 5 | NPC langsam anrempeln, er überlebt | keine `tod`-Zeile; nichts ab (Soll: nein) | | | |
| 6 | Gegenprobe Kugeln: Pistole auf lebenden NPC, Granate daneben | wie in v0.9.1 (kein Unterschied) | | | |
| 7 | Langsam (< 30 km/h) tödlich überrollen | Glied ab ja/nein (erwartet: ja, auch langsam – Preis von `voll`, siehe unten) | | | |

„Nein“ wäre bewiesen durch: Zeile 2 oder 3 mit `FEHLER` (dann wurde nichts geändert), oder Zeile 4 mit `tod … ursache=2335D2E1`
und trotzdem nie ein Glied ab → dann greift die zweite Sperre (siehe offene Vermutungen).

### Preis und Rückweg
- `voll` kennt keine Geschwindigkeit: **jeder tödliche** Fahrzeug-Aufprall mit Treffer-Teil reißt ein Glied ab, auch ein
  langsamer; ebenso Folgekontakte mit einem schon liegenden NPC/einer Leiche. Eine 60-km/h-Grenze gibt es an dieser Stelle
  im Spielcode nicht (nur „tödlich oder schwer verletzt“). Rückweg: `fahrzeug_wurf=3` (76 %) oder `fahrzeug_x3=0` (25 %).
- `fahrzeug_immer=0` stellt das Original wieder her (Anfahren reißt nie ab).
- Gilt auch für die zwei anderen Aufprall-„Waffen“ CEF2385B und 4C9EF866 (Zusammenstoß mit etwas, das kein Fahrzeug
  ist; Namen nicht geknackt) – tödliche Treffer dieser Art reißen dann ebenfalls immer ein Glied ab.
- Risiko wie v0.9: Schreiben in den Spielcode (1 Byte + 4 Byte), Prüfsummen des Spiels nicht untersucht; v0.9 läuft so
  seit 10.12. ohne Auffälligkeit.

### Offene Vermutungen (nicht eingebaut)
- (11.12., 9. Lesung: für Kollisionen widerlegt – E+0x10 Bit 1 ist dort nie gesetzt; Anfahren läuft über den eigenen
  Aufprall-Abriss, siehe v0.11.0.) [Vermutung] **Zweite Sperre dil** (0x1426D8247/0x1426D8269): Gore gibt es nur, wenn der Treffer tötet oder der NPC auf
  die Verletzt-Schwelle fällt (H+8 Bit 4 / 0x10) und Stufe `[[C+0x20]+0xB4]` ≥ 5. Der Sonderweg `E+0x10 & 2`
  (0x1426D33BF) setzt statt Bit 4 nur Bit 8 → dil bliebe 0 und es geht trotz v0.10.0 nichts ab. Nicht angefasst.
  **Testfrage:** Schritt 4 – gibt es Tode `ursache=2335D2E1` bei ≥ 60 km/h, bei denen **nichts** abgeht, obwohl Zeile 2
  und 3 „an“ melden? Ja → dil ist die zweite Sperre (nur mit Code-Höhle lösbar, Kevin entscheidet). Nein → erledigt.
- [Vermutung] info+0x324 (x in der Chance-Formel) ist beim Fahrzeug-Aufprall immer 0 → Chance immer 0,25, nie 0,5–0,95.
  Belegt ist nur: das Feld ist Treffersatz+0xE4, wird beim Bau des Info-Satzes auf 0 gesetzt (0x14122A758) und im
  Kollisions-Handler nicht beschrieben; ein späterer Schreiber wurde nicht gefunden (8. Lesung). Für `voll` unerheblich.
- [Vermutung] Zustände 3–6 = am Boden/Ragdoll/sterbend (aus den Spieltests geschlossen, im Code nicht benannt).
- [Vermutung] „langsam über den Kopf fahren lässt ihn nicht platzen“: der Fahrzeug-Weg trennt das Kontakt-Teil
  (H+0x48) ab; ob der Kopf dabei „platzt“ oder nur Glieder abgehen, ist nicht gelesen. Kein Teil dieser Version.

## Ergebnisse
- v0.12.0 (11.12. 15:27, `halb`): Bits 17/19/21 gebucht (`teile=0x2A0000`, `0x80000`), Kevin: bei 2 von 3 NPCs alle
  Glieder dran → Nein. 11. Lesung Aufprall: Bit = „verbucht“, nicht „ab“; [Vermutung] Teile 0xF..0x16 = „gebrochen“.
  16:00: installierte ini auf `fahrzeug_ganzes_glied=0`.
- v0.12.0 (11.12. 15:30, Explosionen): Kevin: mehr als 10 Granaten je Leiche. 11. Lesung Explosion: ein Teil je
  Explosion, Zufalls-Knochen trifft oft ein fehlendes Glied → v0.13.0 (Messung + reihum).
- v0.10.0 (11.12. 14:37–14:38, Log per Skript): Zeilen `fahrzeug-wurf: an (voll)` und `fahrzeug-immer: an … gelesen 1E`
  da; 5 Tode (`2335D2E1` ×3, `4C9EF866` ×1, Faust ×1), Kevin: mit Trainer-Boost (~340 km/h) frontal, **kein Glied ab**.
  → Nein. 9. Lesung: der Abriss beim Anfahren läuft über einen anderen Weg (siehe oben) → v0.11.0.
- v0.4.0 (20:47–20:55) BESTÄTIGT: Teile gehen auch nach 40 s, 126 s, 246 s noch ab.
- v0.5.0 (21:16): wirkungslos – Granate nutzt geteilte Tabelle 4EE33BD6, als „gemischt“ übersprungen.
- v0.5.2 (21:25): wirkungslos – 2 Granaten direkt drauf, nur eine Hand ab. Nach 2 wirkungslosen Fixes angehalten.
- 4. Lesung (recherche-sperre.md): Bei Explosionen bekommt nur dann ein Glied den Zähler, wenn der Strahltest das
  Physik-Objekt des Peds trifft; sonst skel_root → nichts abtrennbar. Höchstens ein Teilstück pro Explosion.
  Tabellen ändern nur die Wahrscheinlichkeit, nicht welches Teil. [Vermutung bis v0.6-Messung]

- v0.6.0 (21:47–21:50, nur Granaten, ~20 Explosionen, 10 Tode): **jede** Zähler-Änderung durch Explosion betraf
  Index 4 (+400 = 100 × Faktor 4), lebend wie tot, ragdoll 0 wie 1. Index 0–3 (Arme/Beine) stieg nie durch eine
  Explosion (einmal Index 2 +8, 4,3 s nach einer Explosion, Ursache offen). Index 4 bis 4000, ohne dass etwas abging.
  → Belegt: Explosionen treffen beim Gore immer den Wurzel-Teil (skel_root); die Tabellen-Faktoren wirken nur dort und
  trennen nichts ab. Die Ragdoll-Erklärung der 4. Lesung ist damit widerlegt bzw. tritt praktisch nie ein.

- v0.7.0 (21:57–22:04): Explosionen treffen Glieder – Kevin: „daneben geht nun fast sehr gut“.
- v0.8.0 (22:12–22:15): Fahrzeug-Profil ausleihen wirkungslos (0 Zählerbewegungen bei 5 Fahrzeug-Toden) → entfernt.
- v0.9.0 (22:33–22:45): Fahrzeug-Würfel ×3: langsam drüber nichts; Reifen 3 s auf dem Bein durchdrehen → Glied ab;
  Anfahren 40–90 km/h weiter nie (7 Tode 2335D2E1). Granate „ganze Glieder“: kein sichtbarer Unterschied.
  → 2. wirkungsloser Fahrzeug-Fix: angehalten. Offen: welche Bedingung den Würfel beim Anfahren gar nicht rollen lässt
  (dil-Bedingung 0x1426D8247, 0x1426DFFE0: info+0x1F8 > 1, info+0x230 Bit 0x10, 0x1450F21C0(ped)).

- Revalidierung 22:40 (Logs v0.7–v0.9 nachgezählt): Auch mit Knochen-Tausch stieg bei Explosionen **nur Zähler 4**,
  nie 0–3. Der Tausch ändert also nur, WELCHES Teil abgeht (E+0x50), nicht den Zähler (H+0x48 bleibt „kein Teil“).
  Zähler 4 liegt nach dem 1. Treffer über 100 → Wahrscheinlichkeit 1,0 → das Knochen-Teil geht ab [Vermutung zur
  Kette; Kevins Beobachtung v0.7/v0.8 „gut“ ist der Beleg für die Wirkung]. v0.9 nur Oberschenkel/Oberarm: Kevin „nein“
  → v0.9.1 zurück auf den Mix (Standard `explosion_ganze_glieder=0`).
- Offen Fahrzeug: Anfahren 40–90 km/h löst den Würfel nicht aus; Ursache erst lesen (keine weiteren Rateversuche).
- 11.12.2026, Kevin mit v0.9.1: ~80 km/h manchmal ein ganzes Bein ab, manchmal nichts; langsam über den Kopf nichts,
  außer sehr schweres Fahrzeug oder durchdrehende Reifen. 7. Lesung: Chance ist 0, solange der NPC beim Aufprall
  nicht schon am Boden ist → v0.10.0.

## Verlauf der Labortests (10.12.2026)
- v0.1 (20:05–20:13): 58 Schüsse, 31 Tode, 0 Leichen-Treffer über die Schadensspur.
- v0.2 (20:17–20:20): Zielen erkennt 5/5 Schüsse auf Leichen; Hand ab bei 4,8 s, danach nichts. EXPLODE_PED_HEAD ohne Wirkung.
- v0.3 (20:26–20:28): EXPLODE_PED_HEAD an Lebenden: ~100 Schaden, kein Gore → verworfen.
- Kontrolle (20:38–20:41): Polizist: Beine ab bei 0,3 s / 4,3 s nach Tod, Hände bei 24,8 s / 28,3 s nicht → 10-s-Regel.

## Offene Punkte
- Kein SET_PED_TO_RAGDOLL in der SDK → kein direkter Ragdoll-A/B-Test.
- Messung erkennt nicht jeden Schuss auf Leichen (Zielen-Native), nur Anhaltspunkt.

## Nächster Schritt

| Was | Wer | Reihenfolge |
|---|---|---|
| v0.13.0 installieren bei beendetem Spiel (`installieren.ps1 -Mod … -Version 0.13.0`), ini-Zeilen `explosion_gezielt=1` und `messung_explosion=1` ergänzen, `fahrzeug_ganzes_glied=0` lassen, Logbuch-Zeile | Leiter | 1 |
| Test v0.13.0 oben, Schritte 1–8 in einem Lauf | Kevin | 2 |
| shvi.log per Skript auswerten (`werkzeuge\log-zaehlen.ps1 -Praefix better-gore -Ab hh:mm -Bilanz`; `explosion-teile` und `aufprall-ergebnis` nach den Tabellen oben zählen), Tabelle füllen | Claude | 3 |
| Explosion: A reicht (≈ 4) oder B+/C für 2–3 Granaten (neuer Patch, Abwägung) | Kevin | 4 |
| Aufprall: je nach Zeile – Patch aus recherche-aufprall-anzeige.md Punkt 4 vorlegen oder hinter dem Verwalter weiterlesen | Claude, Kevin entscheidet | 5 |
| `fahrzeug_immer`/`fahrzeug_wurf`/`fahrzeug_ganzes_glied` behalten oder entfernen | Kevin | 6 |

Erledigt (alt): v0.12.0 installiert 15:19, getestet 15:27/15:30 (siehe Ergebnisse).

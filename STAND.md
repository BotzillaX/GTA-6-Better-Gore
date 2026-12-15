# Stand: Better Gore

## Aktueller Stand – v0.24.0 (15.12.2026)

- **Status:** in-arbeit. **v0.24.0 = Aufräum-Version ohne neue Funktion. Gebaut 15.12.2026, NICHT installiert.**
  Dateien: `releases\v0.24.0\` (`better_gore.asi`, `better_gore.pdb`, `better-gore.ini`, `treffer-tabelle.ini`,
  `SHA256SUMS.txt`). Rückfall: v0.23.0 aus `releases\`.
- **Gelöst, von Kevin am 15.12.2026 im Spiel bestätigt** (Stand v0.23.0, alle Standard an):

| Funktion | Schalter | Stelle im Spiel |
|---|---|---|
| Trefferzahl je Waffe und Körperteil, Bruch bei halber Grenze | `treffer_tabelle=1`, `treffer_bruch_stufe=1`, `treffer-tabelle.ini` | Höhle 0x1426D8BD1 + Gore-Tabellen |
| Kopf nach der Tabelle (kopf = 40) | `kopf_schwelle=1` | Kopf-Schwelle des Spiels (Daten) |
| Stärke-Tasten F2 / F3 mit Anzeige | `staerke_tasten=1` | keine neue Stelle |
| Leiche mit fehlendem Glied tragen | `leiche_tragen_trotz_glied=1` | 4 Bytes bei 0x140D0DA98 |
| Fleischbrocken bleiben 30 s | `brocken_partikel_code=1`, `brocken_partikel_s=30` | Höhle am Partikel-Start 0x144ADA46A |
| Jeder Treffer zeigt seinen Einschuss-Effekt | `einschuss_jeder_treffer=1` | 6 Bytes NOP bei 0x141325143 |
| Alles bis v0.16.1: Leichen-Fenster, Gore-Faktoren, Explosions-Höhle (v0.14), Fahrzeug-Wurf-Höhle (v0.16.1) | wie bisher | wie bisher |

- **Offen:**

| Was | Stand |
|---|---|
| „Echtes Glied als ein Stück“ (das abgetrennte Glied bleibt als ein Teil liegen) | nichts gebaut; Lesungen in recherche-brocken.md / recherche-liegenbleiben.md |
| Nahkampf-Trefferzahlen | Tabelle BC77FF03 hat keine Stufen, der Zähler bewegt sich nicht; braucht einen eigenen Zähler (treffer-tabelle.md, Sonderfall C) |
| Entfernungs-Stufen | die Punkte der weiteren Stufen folgen dem Verhältnis des Spiels (`entfernung = spiel`); im Spiel nur die erste Stufe gemessen |

- **In v0.24.0 entfernt** (wirkungslos oder Messung für gelöste Fragen): `brocken_bleiben_s`, `brocken_bleiben_code`,
  `brocken_partikel_daten`, `brocken_partikel_regeln`, `brocken_partikel_geteilt`, `messung_partikel_leben`,
  `messung_hochheben`, `messung_hochheben_grund`, `messung_brocken`, `messung_liegen`, `messung_liegen_objekte`.
  Diese Zeilen können aus der installierten `better-gore.ini` gestrichen werden; stehen sie noch drin, werden sie
  still übergangen. `messung_einschuss` und `messung_partikel_start` bleiben, Standard jetzt 0.
- Die Einträge unter „Verlauf“ sind der Stand zum jeweiligen Bau („NICHT getestet“ dort ist überholt, siehe oben).
  Die Testpläne v0.19–v0.21 nennen Schalter und Log-Zeilen, die es ab v0.24.0 nicht mehr gibt.

## Testplan v0.24.0 – Aufräum-Version: alles muss wie in v0.23.0 laufen – offen

- **Soll:** Kevin merkt im Spiel keinen Unterschied zu v0.23.0. Im Log fehlen nur die Zeilen der entfernten Messungen.
- **Ist:** offline belegt (CHANGELOG 0.24.0, „Geprüft“): alle Patch-Bytes und alle vier Höhlen sind Byte für Byte
  gleich wie in v0.23.0. Im Spiel noch nicht gelaufen.
- Installieren (macht der Leiter, Spiel beendet): nur die `.asi` tauschen. Die installierte `better-gore.ini` und
  `treffer-tabelle.ini` können bleiben. `log=1` muss an sein, sonst gibt es die Zeilen unten nicht alle.

**Startzeilen im `shvi.log` – alle müssen da sein, keine Zeile mit `FEHLER`:**

| Nr | Zeile beginnt mit `better-gore: ` | Heißt |
|---|---|---|
| 1 | `geladen v0.24.0` | richtige Datei |
| 2 | `gestartet (leichen_fenster_s=…` | ini gelesen |
| 3 | `staerke-selbsttest: ok` | Rechnung der Anzeige stimmt |
| 4 | `treffer-tabelle-datei: gelesen (treffer-tabelle.ini: 14 gruppen, 16 tabellen …` | Tabelle gelesen |
| 5 | `treffer-grenzen: hand=80/40 unterarm=140/70 oberarm=180/90 fuss=100/50 unterschenkel=200/100 oberschenkel=250/125 … kopf=40` | Kevins Grenzen |
| 6 | `leichen-fenster: …+0x33AB0EF … 10000 ms -> …` | Leichen-Sperre offen |
| 7 | `fahrzeug-wurf: an (voll) …` | Wurf beim Rammen |
| 8 | `explosion-glieder: an …` und `explosion-ansatz: an, …+0x26D8BC9 maske FFFFB6DF -> FFFFFFFF` | Explosionen |
| 9 | `explosion-mehrere-glieder: an (wechsel), …+0x26D8B14 hoehle bei …` | Explosions-Höhle |
| 10 | `fahrzeug-wurf-glied: an (halb), …+0x26D8BE2 hoehle bei … vorher 8B 05 44 FF 72 04` | Fahrzeug-Wurf-Höhle |
| 11 | `treffer-hoehle: an, …+0x26D8BD1 hoehle bei … vorher 48 8D 8C 24 E0 00 00 00` | Treffer-Höhle |
| 12 | `staerke: an, stufe=…%, tasten staerker=F3 schwaecher=F2` | Stärke-Tasten |
| 13 | `kopf-schwelle: an, ziel 40 …` | Kopf |
| 14 | `partikel-start: hoehle an, stelle …+0x4ADA46A (8 bytes, hoehle 130 bytes …` | Höhle am Partikel-Start |
| 15 | `brocken-partikel: an, ziel 30 s, weg=code …` | Brocken bleiben 30 s |
| 16 | `leiche-tragen: an (modus 1), stelle …+0xD0DA98, vorher B7 ED FF FF, jetzt 00 00 00 00` | Tragen |
| 17 | `einschuss-jeder-treffer: an, stelle …+0x1325143, vorher 0F 85 4D 01 00 00, jetzt 90 90 90 90 90 90` | Einschuss |
| 18 | später, nach dem ersten Tabellen-Lauf: `treffer-tabelle: an, … tabellen gesetzt …` und `treffer-liste: N eintraege in der hoehle …` (N > 0) | Punkte je Treffer gesetzt |

Erlaubt und kein Fehler: `partikel-start: messung aus (ini messung_partikel_start=0)`, `einschuss-messung: aus (ini
messung_einschuss=0)`, `fahrzeug-immer: aus`, `fahrzeug-aufprall: aus`, `fahrzeug-ganzes-glied: aus`,
`treffer-schwelle: aus (ini treffer_schwelle=0)`. **Nicht mehr da** (so gewollt): `brocken-bleiben: …`,
`partikel-leben: …`, `brocken-partikel: weg=daten …`, `hochheben-messung: …`, `hochheben-grund: …`.

**5 kurze Spiel-Proben (Kevin spielt normal, je Probe Ja/Nein):**

| Nr | Probe | Kevin soll sehen | Ja/Nein |
|---|---|---|---|
| 1 | Pistole auf einen Unterschenkel, Schüsse zählen; danach Sturmgewehr 1 Schuss auf einen Kopf | Bruch, dann Unterschenkel + Fuß ab nach der Zahl der Anzeige (Stufe 100 %: 7); Kopf weg nach 1 Schuss | |
| 2 | F3 drücken, noch einmal F3, dann F2 | Kasten oben rechts, Stufe wechselt, Zeile der Waffe in der Hand markiert | |
| 3 | einer Figur Unterarm oder Unterschenkel abschießen, töten, hingehen, Y halten | „Y halten“ erscheint, Tragen geht | |
| 4 | ein Glied abtrennen (oder Granate), Brocken ansehen, Sekunden zählen | Fleischstücke bleiben rund 30 s liegen | |
| 5 | 5 s Dauerfeuer auf eine Wand, dann eine Granate an eine Leiche und einen NPC über 60 km/h rammen | Einschuss-Effekt bei jedem Schuss; Granate und Rammen trennen Glieder ab wie bisher | |

Befund → Folge: fehlt eine Startzeile oder steht `FEHLER` darin → Zeile melden, zurück auf v0.23.0. Probe Nein bei
sauberen Startzeilen → Unterschied zu v0.23.0 beschreiben (Log nach `messungen\` sichern), nichts nachschieben.
Preis ansehen (nur bei Bedarf): `messung_einschuss=1` und `messung_partikel_start=1` in die ini, Rückweg je `=0`.

## Verlauf (ältere Stände)

- **Version 0.23.0 (gebaut 15.12.2026, NICHT installiert, NICHT getestet):** (A) Fix `einschuss_jeder_treffer=1`:
  6 Bytes bei 0x141325143 (`jne` der Effekt-Historie → 6 × NOP), jeder Treffer startet seinen Einschuss-Effekt.
  **Preis:** jeder Schuss belegt einen der 512 Effekt-Plätze; bei viel Dauerfeuer können andere Effekte ausfallen,
  fps können sinken; gilt auch für NPC-Schüsse. **Rückweg:** `einschuss_jeder_treffer=0`. (B) Lese-Messung
  `messung_einschuss=1`: Effekt-Speicher x/512, Emitter, Partikel, Effekt-Historie, Schüsse je Sekunde, Grenzwerte
  je Partikel-Info. `brocken_partikel_s` Standard bleibt 30. Siehe „Testplan v0.23.0“ unten.
- **Version 0.22.0 (gebaut 15.12.2026, NICHT installiert, NICHT getestet):** sechste Höhle an 0x144ADA46A (dort
  schreibt das Spiel die Lebenszeit in jeden neuen Partikel): zählt Modell-Partikel (`messung_partikel_start=1`) und
  gibt ihnen mindestens `brocken_partikel_s` = 30 s (`brocken_partikel_code=1`). Der Daten-Weg A1 ist aus
  (`brocken_partikel_daten=0`; im Lauf 15.12. standen 40 Kurven auf 30 s, Brocken unverändert). Siehe
  „Testplan v0.22.0“ unten.
- **Version 0.21.0 (gebaut 15.12.2026, NICHT installiert, NICHT getestet):** (A0) Messung `messung_partikel_leben`:
  Lebens-Kurven der Emitter-Regeln hinter den 46 `ptxu_GameObject`-Regeln (nur Lesen). (A1) `brocken_partikel_s`
  (Standard 0): diese Kurven per Daten hochsetzen, optional nur gewählte Regeln. (C) `leiche_tragen_trotz_glied=1`:
  Vergleichswert bei 0x140D0DA98. Standard jetzt 0: `brocken_bleiben_s`, `brocken_bleiben_code`,
  `messung_hochheben_grund`. Siehe „Testplan v0.21.0“ unten.
- **Version 0.20.0 (gebaut 15.12.2026, NICHT installiert, NICHT getestet):** (A) Hochheben: Stelle nicht eindeutig →
  **kein Fix**, zweite Mess-Stufe (Ring der Prüfungen: Ziel / Träger / Aufrufer; neue Stelle 0x140A34F96 merkt die
  Trage-Art je Figur). (B) `brocken_bleiben_code=1`: Höhle an 0x1433571A5, jeder Gegenstand aus einem Partikel-Effekt
  lebt mindestens `brocken_bleiben_s`. Ob die Gore-Brocken solche Gegenstände sind, zeigt erst der Zähler. Siehe
  „Testplan v0.20.0“ unten.
- **Version 0.19.0 (gebaut 15.12.2026, NICHT installiert, NICHT getestet):** (A) Messung `messung_hochheben_grund`
  – vierte Code-Höhle, zählt nur: Grund-Code am Schreiber 0x145ED2150 und Läufe der Trage-Prüfung 0x141B479F0; kein Fix.
  (B) `brocken_bleiben_s=60` – erster Versuch, Lebensdauer der Partikel-Gegenstände (Kandidat 2, Daten-Änderung ohne
  Speicher-Suchlauf). Siehe „Testplan v0.19.0“ unten.
- **Version 0.18.0 (gebaut 15.12.2026, NICHT installiert, NICHT getestet):** Stärke-Tasten F3 / F2 (globale Stufe
  25–400 % auf die Wucht aller Gruppen, Anzeige mit Schüssen je Waffen-Gruppe und Körperteil, Stufe bleibt in
  `better-gore-staerke.txt`) und Lese-Messung `messung_hochheben`. Kein neuer Patch, keine neue Höhle. Siehe
  „Testplan v0.18.0“ unten.
- **Version:** 0.17.0 – Trefferzahl je Waffe und Körperteil (`treffer_tabelle=1`): Punkte je Treffer aus
  `treffer-tabelle.ini` (MG jetzt 25 als normale Kugelwaffe), dritte Code-Höhle an 0x1426D8BD1 (Grenze erreicht =
  getroffenes Stück + alles darunter ab, halbe Grenze = Bruch, darunter nichts) **nur für Schusswaffen mit gesetzter
  Tabelle**; Nahkampf und alle anderen Waffen laufen unverändert durch. Glieder-Schwelle des Spiels bleibt 100
  (`treffer_schwelle=0`). **Gebaut 15.12.2026 (Nachbesserung am selben Tag), NICHT installiert, NICHT getestet.**
  Siehe „Testplan v0.17.0“ unten. Rückfall: `treffer_tabelle=0` (= v0.16.2) oder v0.16.2 / v0.16.1 aus `releases\`.
- **Verlust 15.12.2026 (eigener Fehler beim Bau):** `bauen.ps1 -Neu` hat `build\` gelöscht und damit das Messlog des
  ersten Laufs von v0.16.2 (`build\shvi-v0.16.2-20261215.log`, 2551 Zeilen). Keine Kopie vorhanden. Seine Zahlen
  stehen in treffer-tabelle.md und waffenliste.tsv. Lauf 2 liegt gesichert in
  `messungen\shvi-v0.16.2-lauf2-20261215.log`. Ab jetzt: Messlogs nach `messungen\`, nie nach `build\`.
- **Version 0.16.2 (Mess-Version, gelaufen 15.12.2026):** nur Lesen + Log, Patches und Höhlen wie v0.16.1: Tabellen je
  Waffe, Schwellen, Treffer-Zähler je Schuss, Liegenbleiben, Brocken. Siehe „Messplan v0.16.2“ unten.
- **Version 0.16.1 (eingespielt, Test Ja – siehe unten):** wie 0.16.0, aber die Höhle sitzt jetzt am Sammelpunkt **0x1426D8BE2** (`mov eax,[rip+x]`,
  6 Byte) statt auf dem gs:-Befehl dahinter. **Gebaut 11.12.2026, NICHT installiert, NICHT getestet.** Grund: v0.16.0
  meldete im Spiel `fahrzeug-wurf-glied: FEHLER signatur 0 mal gefunden` – der Emulator ersetzt im geladenen Abbild
  TLS-Zugriffe (`65 …`) durch einen Thunk-Aufruf, die exe auf der Platte stimmt dort nicht mit dem Spiel überein
  (16. Lesung in recherche-quetsch-stufen.md). v0.16.0 hat dabei nichts geändert (Abbruch vor dem Schreiben).
- **Lehre (gilt für alle künftigen Höhlen/Signaturen):** Offline-exe ≠ geladenes Abbild bei TLS-Zugriffen. Kein
  gs:-Befehl als Stelle, keiner in einer Signatur, keiner als Kopie in einer Höhle; **vor jeder neuen Höhle die
  Live-Bytes der Stelle aus dem laufenden Spiel lesen** und mit der exe vergleichen.
- **Version 0.16.0 (im Spiel wirkungslos, s. o.):** **Rammen: ganzes Glied ab** (Kevins Weg H, 11.12.2026). Zweite Code-Höhle, hinter der
  Waffenklassen-Kürzung der Gore-Entscheidung (0x1426D8BE8): aus dem Bruch des Fahrzeug-Wurfs werden die drei Stücke des
  Glieds; `halb` lässt jedes zweite Ereignis Bruch; nur über `fahrzeug_abriss_ab_kmh` (60). Dazu die Messung aus Weg M.
  Granaten-Teil (v0.14) und Rad-/Quetsch-Weg unverändert. **Gebaut 11.12.2026, NICHT installiert, NICHT getestet.**
  Vorprüfung: recherche-quetsch-stufen.md, „15. Lesung“. Rückfall: v0.15.0 in `releases\`.
- **Installierte ini (Stand 17:29, v0.15):** `fahrzeug_x3=0`, `fahrzeug_wurf=voll`, `fahrzeug_immer=0`,
  `fahrzeug_aufprall=0`, `fahrzeug_ganzes_glied=0`, `explosion_gezielt=0`, `explosion_mehrere_glieder=wechsel`,
  `explosion_glied_teile=alle`, `explosion_ansatz=1`, `messung_fahrzeug=1`, `tabellen_log=0`. Für v0.16 siehe
  „Installieren v0.16.0“ unten (eine Zeile ändern, zwei ergänzen).
- **Angelegt:** 10.12.2026 aus `vorlagen\shvi-plugin`

## Testplan v0.23.0 – Einschuss: jeder Treffer + Messung – offen

Dateien: `releases\v0.23.0\` (`better_gore.asi`, `better-gore.ini`, `treffer-tabelle.ini`). Nicht installiert.
In Kevins ini neu: `einschuss_jeder_treffer=1`, `messung_einschuss=1`; `log=1` muss an sein.

**Ablauf (ein Lauf, vorher/nachher über den Schalter):**
1. Lauf A mit `einschuss_jeder_treffer=0`: 10 s Dauerfeuer (Sturmgewehr oder MP) auf eine Wand, dann auf eine Person.
2. Lauf B mit `einschuss_jeder_treffer=1`: dasselbe. Dazu einmal eine Schießerei mit mehreren NPCs (Preis ansehen).
3. Ja/Nein: „In B kommt der Effekt bei jedem Schuss?“ und „In B fehlen andere Effekte / ruckelt es?“ Log sichern nach
   `messungen\`.

| Zeile im Log | Was sie sagt | Ja/Nein | Gefunden |
|---|---|---|---|
| `einschuss-jeder-treffer: an, stelle …+0x1325143, vorher 0F 85 4D 01 00 00, jetzt 90 90 90 90 90 90` | Patch sitzt (`FEHLER … nichts geaendert` = sitzt nicht) | | |
| `einschuss-messung: an … ok` (6 mal ok) | alle Adressen gefunden | | |
| `einschuss-info … zeit=T s umkreis=R m` | die echten Grenzwerte des Spiels je Info | | |
| `einschuss-schuesse: +N in 1.0 s … geschaetzt R …` | N = Schüsse, R = Effekte je Sekunde | | |
| `einschuss-speicher: effekte=x/512 (hoechst M) …` | der Preis: wie voll der Speicher wird | | |
| `bilanz-einschuss: … sekunden_effekte_voll=…` | wie lange der Speicher voll war | | |

**Ablesen (H) Historie gegen (P) Platzmangel – Lauf A (Original):**
- (H): `effekte` weit unter 512, in `einschuss-historie` steht je Effekt nur 1 Eintrag (`doppelt_im_umkreis=0`), und
  `geschaetzt` liegt bei etwa 1/`zeit` (z. B. 3–4 je s) bei 10–15 Schüssen je s. Dann ist `zeit` × Feuerrate ≈ 3–4.
- (P): `EFFEKTE_VOLL`, `EMITTER_VOLL` oder `PARTIKEL_GEKUERZT` beim Feuern, `sekunden_…_voll` > 0.
- beides nein: Zähler-Höhle nötig (recherche-einschuss.md, Tabelle „Nächster Beleg“).

**Lauf B (Patch):** `doppelt_im_umkreis` > 0 = Einträge, die das Original abgelehnt hätte (Beweis, dass die Sperre
gegriffen hätte). `geschaetzt` und `effekte +E` steigen etwa im Takt der Schüsse. `effekte hoechst` zeigt den Preis.

Grenze der Messung: die Historie wird 1× je Sekunde gelesen, `neu` ist eine Untergrenze. `effekte=-1` = unlesbar.

## Testplan v0.22.0 – Partikel-Start: messen und begrenzen – offen

**Gebaut 15.12.2026, NICHT installiert, NICHT im Spiel getestet.** `releases\v0.22.0\` (asi, pdb, Beispiel-ini,
`treffer-tabelle.ini`). Stand davor: v0.21.0 lief am 15.12. mit `brocken_partikel_s=30` (Log
`messungen\shvi-v0.21.0-lauf2-30s-20261215.log`): Werte gesetzt, Brocken verschwinden wie vorher = dritter
wirkungsloser Versuch.

In der installierten `better-gore.ini` ergänzen (fehlen die Zeilen, gilt derselbe Standard):
`brocken_partikel_s=30` (bleibt), `brocken_partikel_code=1`, `brocken_partikel_daten=0`,
`brocken_partikel_nur_gameobject=0`, `messung_partikel_start=1`, `log=1`.

Soll nach dem Start: `partikel-start: hoehle an, stelle …+0x4ADA46A (8 bytes, hoehle 130 bytes …)` und
`brocken-partikel: an, ziel 30 s, weg=code …`. Bei `FEHLER signatur …` / `FEHLER die bytes …` ist nichts geändert
(dann die Zeile melden: Live-Bytes ≠ exe).

Test: normal spielen, ein Glied abtrennen, Brocken ansehen, Zeit schätzen. Im Log die Zeilen `partikel-start` zur
selben Sekunde lesen:

| Was im Log steht | Was Kevin sieht | Heißt |
|---|---|---|
| keine Zeile `partikel-start`, wenn Brocken fliegen | egal | (d) die Brocken sind nicht diese Modell-Partikel (oder ein anderer Start-Weg) |
| `+N … original min 2–14 s … begrenzt=+N` | Brocken bleiben ~30 s | gelöst; (a) / (b): die Kurve wurde nicht benutzt bzw. überschrieben |
| `+N … begrenzt=+N` | Brocken weg wie vorher | (c) sie starten mit 30 s und sterben anders (Lesung (4): Kollision, Effekt-Ende …) |
| `+N … begrenzt=+0`, original schon ≥ 30 s | Brocken weg wie vorher | (c), und die Lebenszeit war nie der Grund |
| `+N … begrenzt=+0`, original kurz, `gameobject=0` und `nur_gameobject=1` | – | Maske schließt die Regel aus → `brocken_partikel_nur_gameobject=0` |

Nur für die Frage (a) / (b) gegen „Kurve wirkt“: einmal mit `brocken_partikel_daten=1` und `brocken_partikel_code=0`
laufen – zeigt `original` dann weiter 2–3 s, wird die Kurve nicht benutzt; zeigt es 30 s, wirkt sie.

Achten auf: Trümmer / Hülsen / Glas, die jetzt 30 s liegen (dann `brocken_partikel_nur_gameobject=1`); fehlende
Effekte bei viel Geballer (Partikel-Speicher 5952). Rückweg: `brocken_partikel_code=0`, ganz ohne Stelle zusätzlich
`messung_partikel_start=0`; oder v0.21.0.

## Testplan v0.21.0 – Partikel-Leben messen, Leiche trotz fehlendem Glied tragen – offen

**Gebaut 15.12.2026, NICHT installiert, NICHT im Spiel getestet.** `releases\v0.21.0\` (asi, pdb, Beispiel-ini,
`treffer-tabelle.ini`). In der installierten `better-gore.ini` setzen (falls die Zeilen dort stehen, sonst gilt der
Standard): `brocken_bleiben_s=0`, `brocken_bleiben_code=0`, `messung_hochheben_grund=0`; neu (Standard):
`messung_partikel_leben=1`, `brocken_partikel_s=0`, `brocken_partikel_regeln=`, `brocken_partikel_geteilt=0`,
`leiche_tragen_trotz_glied=1`. Rückweg: `leiche_tragen_trotz_glied=0`, `messung_partikel_leben=0`, oder v0.20.0.

**Preis (Kevin entscheidet):** `leiche_tragen_trotz_glied` gilt für alle Interaktionen, die diese Prüfung benutzen
(7 Aufrufer von 0x140D0D810), nicht nur fürs Tragen; die Animation ohne die Knochen ist ungelesen; danach können
Nachbar-Zweige ablehnen (0x4B, 0x4D). `brocken_partikel_s` (erst Lauf 2): mehr lebende Partikel (5952 Plätze für
alles), Ausblenden wird gestreckt, ohne Liste alle Modell-Partikel dieser Art. Einzelheiten: CHANGELOG 0.21.0.

Lauf 1 (Messung + Hochheben):

| Schritt | Was Kevin tut | Was Kevin sehen soll | Zeile im shvi.log |
|---|---|---|---|
| 0 | Spiel starten, Spielstand laden, 15 s warten | nichts Neues | `leiche-tragen: an (modus 1), stelle …+0xD0DA98, vorher B7 ED FF FF, jetzt 00 00 00 00`; `partikel-leben: bereit …`; danach viele `partikel-leben regel_schluessel=…` und `partikel-leben-summe: …`; `brocken-partikel: aus`. **Keine** Zeile mit `FEHLER` |
| 1 | eine Figur töten (Körper ganz), hingehen, Y halten, ablegen | „Y halten“, Tragen geht wie immer | `hochheben-leiche … verwalter_maske=0x0 (kein_eintrag) sperre_4C=nein sperre_nach_patch=nein` |
| 2 | einer Figur **Unterarm oder Unterschenkel** abschießen, töten, hingehen, Y halten, ein Stück tragen, ablegen | **„Y halten“ erscheint, Tragen geht.** Achten auf: Bildfehler der Trage-Animation, Griff ins Leere, verdrehter Stumpf, Absturz | `hochheben-leiche … verwalter_maske=0x… sperre_4C=ja sperre_nach_patch=nein` |
| 3 | dasselbe mit einem **ganzen Arm / Bein** ab und einmal mit Kopf ab | Modus 1: Hinweis kommt auch hier | wie Schritt 2; bei Kopf ab zeigt `verwalter_maske`, ob Bit 0 gesetzt ist |
| 4 | Brocken erzeugen (Abtrennen, Explosion), Sekunden zählen wie bisher | Zeiten wie im Original (2–3 / 4–5 / ~7 / 12 s) | keine neue Zeile nötig – die Zeiten werden mit den `p0_min` / `p0_max` der Zeilen aus Schritt 0 verglichen |
| 5 | Spiel beenden | – | Log nach `messungen\` sichern |

Befund → Bedeutung:
- Zeilen `partikel-leben` mit `modus=2 r411=1` und `p0_min` / `p0_max` nahe 2–3, 4–5, 7, 12 → das sind die
  Brocken-Regeln; ihre `regel_schluessel` kommen in `brocken_partikel_regeln=` (Lauf 2).
- `punkte=0 gemeinsame_vorgabe` bei diesen Regeln → per Daten nicht änderbar → A2 (Code-Stelle 0x144ADA46A) prüfen.
- `evolution=1` und die Zeiten passen nicht zu `p0` → eine Evolution ersetzt den Wert; A1 wirkt dann evtl. nicht.
- `geteilt_mit` > 0 / `fremde_partikel_regeln` > 0 → der Emitter gehört auch anderen Effekten; A1 lässt ihn aus,
  solange `brocken_partikel_geteilt=0`.
- Keine Zeile passt zu Kevins Zeiten → die Annahme „Lebens-Kurve trägt die Zeit“ ist falsch → zurück zur Lesung.
- Schritt 2 ohne Hinweis trotz `sperre_nach_patch=nein` → ein Nachbar-Zweig lehnt ab (0x4B / 0x4D) oder die
  Definition hat Bit 11 nicht; weiterlesen, nicht raten.

Lauf 2 (erst nach Kevins Entscheidung): `brocken_partikel_regeln=<Schlüssel aus Lauf 1>`, `brocken_partikel_s=20`
(kleiner Wert zuerst). Soll: `brocken-partikel: an, ziel 20 s, emitter gesetzt=N …` mit N > 0, je Emitter eine Zeile
`brocken-partikel-emitter … vorher … -> …`; Brocken bleiben rund 20–25 s. Dauerfeuer / mehrere Explosionen: fallen
Effekte aus (Blut, Rauch fehlt)? Dann ist der Partikel-Speicher voll → Wert senken.

## Testplan v0.20.0 – Ziel-Messung Hochheben + Brocken bleiben über Code – offen

**Gebaut 15.12.2026, NICHT installiert, NICHT im Spiel getestet.** `releases\v0.20.0\` (asi, pdb, Beispiel-ini,
`treffer-tabelle.ini`). Die installierte `better-gore.ini` braucht keine Änderung (fehlende Zeilen = Standard:
`messung_hochheben_grund=1`, `brocken_bleiben_s=60`, `brocken_bleiben_code=1`). Rückweg: `brocken_bleiben_code=0`,
`messung_hochheben_grund=0`, oder v0.19.0 / v0.18.0 aus `releases\`.

**Preis (Kevin entscheidet):** `brocken_bleiben_code` gilt für **alle** Gegenstände aus Partikel-Effekten, nicht nur
Gore; mehr liegende Gegenstände = mehr Last; **keine Obergrenze der Anzahl**. Die Hochheben-Messung ändert drei
Stellen im Spielcode (nur Zählen / Merken). Einzelheiten: CHANGELOG 0.20.0, „Preis“.

| Schritt | Was Kevin tut | Was Kevin sehen soll | Zeile im shvi.log |
|---|---|---|---|
| 0 | Spiel starten, Spielstand laden | nichts Neues | `brocken-bleiben: an, ziel 60 s, weg=code, stelle …`; `hochheben-ziel: an (nur merken) …`; `hochheben-grund: an (nur zaehlen) …`. **Keine** Zeile mit `FEHLER` oder `FEHLT` |
| 1 | eine Figur mit Kopfschuss töten (Körper ganz), hingehen, 5 s stehen, **nicht schießen**, Y halten, wieder ablegen | Hinweis „Y halten“, Hochheben geht | `hochheben-ziel: leiche id=… fehlende_teile=0x0 pruefung_lief=ja … trage_art=0x…` |
| 2 | einer zweiten Figur Unterschenkel oder Unterarm abschießen, töten, hingehen (weg von der ersten), 10 s stehen, **nicht schießen**, Y drücken | kein Hinweis (der Fehler) | `hochheben-ziel: leiche id=… fehlende_teile=0x… pruefung_lief=ja\|nein … trage_art=…` – der Unterschied zu Schritt 1 ist die gesuchte Stelle |
| 3 | beim Abtrennen in Schritt 2 und bei einer Explosion auf Brocken und Knochen achten, Sekunden zählen | Brocken / Knochen bleiben rund 60 s | nach höchstens 60 s `bilanz-brocken-bleiben: weg=code hoehle=an gegenstaende=N (+n) verlaengert=M (+m) letzte_original_ms=…` |
| 4 | zwei Minuten normal spielen (Schießerei, Explosion, Autofahrt) | kein Ruckeln mehr als sonst, kein Müll, der sich sichtbar stapelt | `bilanz-hochheben-ziel: …`; `bilanz-brocken-bleiben: …` |
| 5 | Spiel beenden | – | Log nach `messungen\` sichern |

Befund → Bedeutung:
- `pruefung_lief=nein` an der Leiche ohne Glied, `=ja` an der ganzen → die Auswahl vor 0x141B479F0 ist die Stelle;
  weiterlesen bei den Aufrufern aus `hochheben-ring`.
- `pruefung_lief=ja`, aber `trage_art` anders als an der ganzen Leiche (oder `keine_probe`) → die Regelliste
  (0x140A35080) ist die Stelle.
- `gegenstaende` steigt beim Abtrennen **nicht** → die Gore-Brocken sind reine Partikel (Modus 2); dann wirkt dieser
  Weg nicht und es fehlt die Stelle für das Partikel-Leben (recherche-brocken.md „Lesung 15.12. (2)“, Nicht belegt).
- `verlaengert` steigt, Brocken bleiben trotzdem nicht → jemand anderes räumt sie ab (Pool-Grenze), weiterlesen.

## Testplan v0.19.0 – Grund-Messung Hochheben + Brocken bleiben – offen

**Gebaut 15.12.2026, NICHT installiert, NICHT im Spiel getestet.** `releases\v0.19.0\` (asi, pdb, Beispiel-ini,
`treffer-tabelle.ini`). Die installierte `better-gore.ini` braucht keine Änderung (fehlende Zeilen = Standard:
`messung_hochheben_grund=1`, `brocken_bleiben_s=60`). Rückweg: `messung_hochheben_grund=0`, `brocken_bleiben_s=0`, oder
v0.18.0 aus `releases\`.

**Preis (Kevin entscheidet):** `brocken_bleiben_s` gilt für **alle** Effekte, die Gegenstände in die Welt legen, nicht
nur für Gore; mehr liegende Gegenstände = mehr Last; **keine Obergrenze der Anzahl**. Wirkt nur bei Effekten mit
Modus 1. `messung_hochheben_grund` ändert zwei Stellen im Spielcode (nur Zählen). Einzelheiten: CHANGELOG 0.19.0, „Preis“.

| Schritt | Was Kevin tut | Was Kevin sehen soll | Zeile im shvi.log |
|---|---|---|---|
| 0 | Spiel starten, Spielstand laden | nichts Neues | `hochheben-grund: an (nur zaehlen), grund-schreiber …`; `brocken-bleiben: bereit, ziel 60 s …`; nach rund 5 s `brocken-bleiben: an, ziel 60 s, verhalten gesetzt=N (vorher min/max …)`. **Keine** Zeile mit `FEHLER` |
| 1 | eine Figur mit Kopfschuss töten (Körper ganz), hingehen, 5 s stehen, Y halten | Hinweis „Y halten“, Hochheben geht | `hochheben-leiche … fehlende_teile=0x0 … C10=…`; `hochheben-grund: … pruefung=+N leichen_4m: glied_fehlt=0 ohne_fehlendes_glied=1` |
| 2 | einer zweiten Figur Fuß / Bein / Arm abschießen, töten, hingehen (weg von der ersten), 5 s stehen, Y drücken | kein Hinweis (der Fehler) | `hochheben-grund: 0x..=+N … leichen_4m: glied_fehlt=1 ohne_fehlendes_glied=0` – **der Grund, der in Schritt 1 fehlt, ist der gesuchte**; steht dort `pruefung=+0`, fällt die Entscheidung vor der Prüfung |
| 3 | beim Abtrennen in Schritt 2 auf Brocken und Knochen achten, Sekunden zählen | Brocken / Knochen bleiben länger als 2–3 s (Ziel 60 s) | `brocken-bleiben-verhalten adr=… modus=1 min=… max=… -> gesetzt`; bei `modus=0` oder `verhalten gesetzt=0` wirkt dieser Weg nicht |
| 4 | zwei Minuten normal spielen (Schießerei, Explosion) | kein Ruckeln mehr als sonst, keine Gegenstände, die nie verschwinden | `bilanz-hochheben-grund: …`; `bilanz-brocken-bleiben: … schreibfehler=0` |
| 5 | Spiel beenden | – | Log nach `messungen\` sichern |

Ja/Nein für die Auswertung: (1) `hochheben-grund: an`? (2) Gibt es an der Leiche ohne Glied einen Grund, der an der
ganzen fehlt? Welcher? (3) `verhalten gesetzt` > 0? (4) Bleiben die Brocken sichtbar länger? (5) `ohne_kennbit=0` im
ersten Lauf?

## Testplan v0.18.0 – Stärke-Tasten + Messung Hochheben – offen

**Gebaut 15.12.2026, NICHT installiert, NICHT im Spiel getestet.** `releases\v0.18.0\` (asi, pdb, Beispiel-ini,
`treffer-tabelle.ini`). Kein neuer Patch, keine neue Höhle. Rückweg: `staerke_tasten=0`, `messung_hochheben=0`, oder
v0.17.1 aus `releases\`. Die installierte `better-gore.ini` braucht keine Änderung (fehlende Zeilen = Standard:
`staerke_tasten=1`, `taste_staerker=F3`, `taste_schwaecher=F2`, `messung_hochheben=1`).

Tasten-Belegung, gelesen 15.12.2026 (Quelltext, nicht im Spiel gedrückt):

| Taste | Belegt durch | Quelle |
|---|---|---|
| F1 | frei (nur als Wort in einem Kommentar) | vodka-1 `larp-game\src\prompts.rs:249` |
| **F2** | **frei → schwächer** | kein Treffer in Trainer, Emulator, Notwehr, `vodka-play\bindings.ini` |
| **F3** | **frei → stärker** | wie F2 |
| F4 | Trainer: Menü | `ultimate-trainer\src\input.cpp:719` |
| F5 | Emulator: Zu-Fuß-Modus (Maus/Tastatur) | `larp-hle\src\modules\gameinput\mnk.rs:2952` |
| F6 | Emulator: Mauszeiger frei; im Diagnose-Bau Bild-Mitschnitt | `mnk.rs:2956`, `gameinput.rs:456` |
| F7 | Emulator: Ich-Perspektive | `gameinput.rs:482` |
| F8 | Emulator: Auto-Zentrieren (nur wenn dessen Hook aktiv ist); im Diagnose-Bau Pass-Rekorder (nur wenn eingeschaltet) | `mnk.rs:2966`, `gameinput.rs:456`, `larp-gpu\src\passrec.rs:1134` |
| F9 | Emulator: Leistungs-Anzeige, immer aktiv | `gameinput.rs:440`, Aufruf `:1809` |
| F10 | Emulator: Einstellungs-Menü | `gameinput.rs:481` |
| F11 | Trainer: NoClip | `input.cpp:833` |
| F12 | frei im Quelltext; nicht gewählt (Windows reserviert F12 für Debugger, Steam nimmt es für Bildschirmfotos) | – |

Notwehr (`fertig\notwehr\src`) liest keine Taste. Der Emulator-Quelltext ist `D:\VIctory-build\vodka-1`, Zweig
`kevin-vodka19` (Commit 23e7a1fd).

| Schritt | Was Kevin tut | Was Kevin sehen soll | Zeile im shvi.log |
|---|---|---|---|
| 0 | Spiel starten | nichts Neues | `staerke-selbsttest: ok`; `staerke: an, stufe=100%, tasten staerker=F3 schwaecher=F2, datei=…better-gore-staerke.txt`; nach dem ersten Tabellen-Lauf 11 × `staerke-zeile gruppe=… quelle=tabelle stufe=100%` |
| 1 | einmal F3 | Kasten rechts oben, „Better Gore – Stärke 100 %“, Tabelle, Stufe 100 markiert; Stufe bleibt | keine neue Zeile (`anzeige_gezeigt` in `bilanz-treffer` +1) |
| 2 | noch einmal F3, solange der Kasten da ist | Titel „Stärke 150 %“, Zahlen kleiner, Stufe 150 markiert | `staerke-wechsel: 100% -> 150% (tabellen neu gesetzt=N, erwartet bis 13)`, dann 11 × `staerke-zeile … stufe=150%` |
| 3 | Waffe wechseln, während der Kasten sichtbar ist | die Zeile der Waffen-Gruppe ist rot hinterlegt und fett | – |
| 4 | F2 mehrmals bis 25 % | Zahlen größer; bei 25 % ändert weiteres F2 nichts | je Druck `staerke-wechsel: …` |
| 5 | bei 25 % und bei 400 % je eine Figur ins Bein / in den Kopf schießen und mitzählen | Schüsse passen zur Spalte (± Streuung, Entfernung) | `treffer` / `glieder`-Zeilen wie in v0.17 |
| 6 | 6 s nichts drücken | Kasten blendet aus | – |
| 7 | Spiel beenden, neu starten | Stufe ist die zuletzt gewählte | `staerke: an, stufe=<gewählt>%` |
| 8 | Spiel im Hintergrund (Alt-Tab), F3 drücken | nichts | keine Zeile |
| 9 | **Hochheben:** je 10 s neben eine Leiche ohne Kopf, neben eine ohne Arm/Bein und neben eine ganze stellen (näher als 4 m, **keine Taste nötig**) | „Y halten“ erscheint oder nicht – Uhrzeit merken | `hochheben-messung: an …`; je Leiche `hochheben-leiche id=… fehlende_teile=0x… C14=… C3C=… C41=… grund1E=… grund1F=… grund22=… trageflag_bit3=… bit6=… carriable=… abstand=… erstsicht` |

Befund → Bedeutung (Hochheben; Fix-Kandidaten aus `recherche-hochheben.md`):

| Unterschied „ohne Arm/Bein“ gegen „ohne Kopf / ganz“ | Bedeutung | Kandidat |
|---|---|---|
| `grund1E=ja` nur bei Arm/Bein | Abbruch 0x1E (C+0x3C Bit 4/5 oder C+0x41 Bit 5) | 2: Sprung bei 0x141B47D16 nicht nehmen (1-Wert-Patch), Abwägung Kevin |
| `grund1F=ja` nur bei Arm/Bein | Abbruch 0x1F (C+0x14 Bit 1) | 2: Sprung bei 0x141B47D28 |
| `grund22=ja` nur bei Arm/Bein | Abbruch 0x22 (C+0x14 Bit 12) | 2: Sprung bei 0x141B47D32 |
| `trageflag_bit3=0` oder `bit6=0` nur bei Arm/Bein | Abbruch 0x12 bzw. 0x43 (Flag fehlt) | 1: `_SET_ENTITY_CARRYING_FLAG(ped, 0x48, 1)` je Tick, geringes Risiko |
| `carriable=0` nur bei Arm/Bein | Abbruch 0x30 möglich (byte[ent+0xED] Bit 0) | noch keiner belegt – erst nachlesen, wer das Bit setzt |
| alle Werte gleich | Grund liegt woanders (0x70 Trage-Konfiguration, 0x14 Physik-Zeiger, 0x73, 0x24 …) | Grund-Code selbst messen (Zähler in 0x145ED2150 = Hook, eigener Auftrag) |
| `C14=keins` | Leiche hat keine Komponente C – dann laufen 0x1E/0x1F/0x22 gar nicht | wie „alle Werte gleich“ |

Die Messung liest nur Zustände; sie beweist nicht, welcher Zweig wirklich abbricht (mehrere Gründe können zugleich
zutreffen, die Prüfung nimmt den ersten). Der Grund-Code selbst ist ohne Hook nicht lesbar: 0x145ED2150 schreibt ihn in
eine Struktur des Aufrufers, deren Adresse nur im Aufruf bekannt ist.

Nicht im Spiel belegt (v0.18.0): dass die Anzeige erscheint und gut sitzt; dass F2/F3 im Spiel nichts anderes
auslösen; dass der Wechsel sofort wirkt; die Zahl `tabellen neu gesetzt` (erwartet bis zu 13 = Tabellen mit Zahl); die
Zuordnung Waffe in der Hand → Zeile; alle Werte der Messung Hochheben.

Bekannt: `build\shvi\better-gore.ini` ist noch die Beispiel-ini von v0.17.0 (der Simulator schreibt sie nur, wenn sie
fehlt). Die Beispiel-ini in `releases\v0.18.0\` stammt aus einem Simulator-Lauf in einem leeren Ordner. Die eingebauten
Standardwerte (`kHitDefaultIni`, gelten nur ohne `treffer-tabelle.ini`) sind noch die Zahlen von v0.17.0 (kopf 25,
pistole 10 …), nicht die von v0.17.1.

## Testplan v0.17.0 – Trefferzahl je Waffe und Körperteil – offen

- **Soll:** Jede Schusswaffe trennt ein Glied nach der Trefferzahl aus Kevins Tabelle ab: halbe Grenze = offener
  Bruch, Grenze = getroffenes Stück und alles darunter ab. Darunter passiert nichts (auch nicht per Zufall).
  Nahkampf, Granaten, Rammen und die Spielfigur bleiben wie in v0.16.2.
- **Ist (v0.16.2):** Kugeln trennen nur Hand oder Fuß ab, per Zufallswurf oder ab 100 Punkten; der Rest des Glieds
  bleibt immer dran (Kürzung auf Maske …924F).
- **Wie es entscheidet:** Der Zähler gilt je Glied (ein Zähler für den ganzen Arm / das ganze Bein, alle Waffen
  zusammen). Welches Stück „getroffen“ ist, sagt das Spiel (rumpfnächstes gesetztes Stück). Die Höhle vergleicht den
  Zähler mit der Grenze dieses Stücks – aber nur, wenn Waffe und Variante in ihrer Liste stehen (= ihre Tabelle hat in
  `treffer-tabelle.ini` einen Wert). Nach einem Abriss setzt das Spiel den Zähler auf 0.
- **Schwelle 100 bleibt** (`treffer_schwelle=0`): Pistolen, MPs, Sturmgewehre und DMR haben Chance 0, bei ihnen
  beginnt alles erst bei 100 Punkten. Stufen unter 100 fallen deshalb auf 100 (Hand ab bei 100 statt 80, kein Bruch
  an Hand und Fuß, Bruch an Unterarm/Oberarm bei 100). Grund und Alternative: „Preis und Rückweg“.
- **Kopf:** Schwelle und Weg unverändert. Aber die Punkte je Treffer gelten auch für den Kopf-Zähler (9-mm-Pistole 10
  statt 8 Treffer bis 100, Schrot 2 Schüsse statt 1, MG 4 statt 1; ganze Liste im CHANGELOG, „Kopf und Schwelle“).
- Nicht im Spiel getestet.

### Installieren v0.17.0 (macht der Leiter, Spiel beendet)

1. `D:\gta6-mods\vorlagen\installieren.ps1 -Mod D:\gta6-mods\in-arbeit\better-gore -Version 0.17.0 -Grund "v0.17.0 Trefferzahl je Waffe und Koerperteil"`
   (kopiert nur die `.asi`).
2. `releases\v0.17.0\treffer-tabelle.ini` von Hand nach `<Spiel>\shvi\` legen, **neben** `better-gore.ini`. Fehlt sie,
   gelten die eingebauten Standardwerte (gleiche Zahlen) und im Log steht `treffer-tabelle-datei: fehlt …`.
3. Eingespielte `better-gore.ini` vorher sichern, dann diese Zeilen (alles andere bleibt, wie es ist):

| Zeile | für v0.17.0 | Grund |
|---|---|---|
| `treffer_tabelle` | **`treffer_tabelle=1`** ergänzen | Hauptschalter (fehlt die Zeile, gilt 1 ohnehin) |
| `treffer_bruch_stufe` | **`treffer_bruch_stufe=1`** ergänzen | Bruch ab halber Grenze |
| `treffer_schwelle` | **`treffer_schwelle=0`** ergänzen | Schwelle des Spiels bleibt 100 (fehlt die Zeile, gilt 0 ohnehin) |
| `messung_treffer` | `1` (bleibt) | liefert die `treffer …`-Zeilen für die Auswertung |
| `tabellen_log` | **`0`** | Messung 1 ist erledigt |
| `messung_liegen` | **`0`** | Messung 4 ist erledigt |
| `messung_brocken` | **`0`** | Messung 6 ist erledigt (keine Skript-Verweise, keine Speicher-Suche mehr) |

Achtung: fehlen die drei `messung_*`/`tabellen_log`-Zeilen in der eingespielten ini, gelten jetzt die neuen
Standardwerte (0); stehen sie noch auf 1, bleiben die Messungen an.

### Ablauf (Kevin spielt normal; zu jedem Schritt die Uhrzeit merken; je Schritt eine frische Leiche oder ein frisches Glied)

Alle Trefferzahlen gelten aus der Nähe (erste Entfernungsstufe). Aus der Ferne zählt ein Treffer weniger.

| Nr | Schritt | Erwartete Log-Zeile | Gefunden | Kevin gesehen | Ja/Nein |
|---|---|---|---|---|---|
| 0 | Spiel starten, Spielstand laden | `treffer-tabelle-datei: gelesen (…)`, `treffer-grenzen: hand=80/40 …`, `treffer-hoehle: an, <modul>+0x26D8BD1 … vorher 48 8D 8C 24 E0 00 00 00 gelesen E9 … 90 90 90`, `treffer-schwelle: aus (ini treffer_schwelle=0) …`, `treffer-tabelle: an, 13 tabellen gesetzt (9 davon mit neuem wert), 62 waffen-varianten …`, `treffer-tabelle-zeile tabelle=0335A6FD gruppe=mg … zuwachs=25/13/13 … als_kugelwaffe=1`, `treffer-liste: N eintraege in der hoehle …` (N > 0); **keine** Zeile mit `FEHLER` | | – | |
| 1 | Pistole: 10 Schüsse auf EINEN Unterschenkel | `treffer …` mit +10 je Schuss am Bein-Index (2 oder 3); beim 10. Schuss (100 Punkte) `bruch_stufe` in `bilanz-treffer` +1, `stuecke_neu=bruch_…` | | Bruch bei Schuss Nr. … | |
| 2 | weiter bis 20 Schüsse, selber Unterschenkel | bei 200 Punkten `kuerzung_offen` +1, `teile_neu` mit Unterschenkel + Fuß, Rücksetzer am Bein-Index | | Unterschenkel + Fuß ab bei Schuss Nr. … | |
| 3 | Schrotflinte aus der Nähe: 2 Schüsse auf einen Unterschenkel | je Schuss +54 (6 × 9); nach Schuss 2 (108) `bruch_stufe` steigt | | Bruch nach Schuss Nr. … | |
| 4 | weiter bis 4 Schüsse | nach Schuss 4 (216) `kuerzung_offen` +1, Unterschenkel + Fuß in `teile_neu` | | ab nach Schuss Nr. … | |
| 5 | Schrotflinte: 5 Schüsse auf EINEN Oberschenkel (frisches Bein) | nach Schuss 5 (270 ≥ 250) `kuerzung_offen` +1, alle drei Stücke des Beins in `teile_neu` | | ganzes Bein ab nach Schuss Nr. … | |
| 6 | Sturmgewehr: Dauerfeuer auf einen Unterschenkel | +20 je Treffer; Bruch ab 5, ab bei 10 Treffern (`schuesse` kann bei Dauerfeuer zu niedrig sein) | | ab nach ca. … Schüssen | |
| 7 | Pistole auf einen Unterarm | Bruch bei Schuss 10 (100 ≥ 70; darunter nichts, weil Schwelle 100), Unterarm + Hand ab bei 14 (140) | | Bruch / ab bei Schuss Nr. … | |
| 8 | Pistole auf einen Oberarm (frischer Arm) | Bruch bei Schuss 10, ganzer Arm ab bei 18 (180) | | Bruch / ab bei Schuss Nr. … | |
| 9 | Pistole auf eine Hand (frischer Arm) | Schuss 1–9: nichts (kein Wurf gewonnen, Zähler steigt); Schuss 10 (100 ≥ 80): Hand ab, `kuerzung_offen` +1 | | Hand ab bei Schuss Nr. … (nicht früher!) | |
| 10 | Pistole auf einen Fuß (frisches Bein) | Fuß ab bei Schuss 10 (100) | | Fuß ab bei Schuss Nr. … (nicht früher!) | |
| 11 | MG (AdB M350 oder Goodwin LMG 6), kurze Feuerstöße auf einen Unterschenkel | +25 je Treffer; Bruch ab 4 Treffern (100), ab bei 8 (200); **nicht** beim ersten Treffer | | ab nach ca. … Treffern | |
| 12 | Gegenprobe Nahkampf: Leiche oder NPC mit Schläger/Machete auf Arme und Beine schlagen | `durchgelassen_fremd` steigt; `kuerzung_offen`, `bruch_stufe`, `unter_grenze` steigen dabei **nicht** | | wie in v0.16.2 (Hand/Fuß kann abgehen) | |
| 13 | Gegenprobe Granate an einer Gruppe | bekannte Zeilen `explosion …` wie v0.16.1; `kuerzung_durchlauf` steigt dabei **nicht** | | Glieder ab wie bisher | |
| 14 | Gegenprobe Rammen über 60 km/h | bekannte Zeilen `fahrzeug-wurf-glied …` wie v0.16.1; `kuerzung_durchlauf` steigt dabei **nicht** | | Glied ab / Bruch wie bisher | |
| 15 | Gegenprobe Spielfigur: sich anschießen lassen | `kuerzung_spieler` steigt (wenn der Schütze eine Waffe der Liste hat), `kuerzung_offen` und `bruch_stufe` dabei nicht | | Spielfigur verliert nichts | |
| 16 | Kopf: Pistole auf den Kopf einer Leiche, Schüsse zählen | `treffer …` mit +10 je Schuss am Kopf-Index (5 oder 6); `schwellen: kopf=100` unverändert | | Kopf ab? bei Schuss Nr. … (v0.16.2 zum Vergleich: 8 Schüsse bis 100) | |
| 17 | Spiel beenden | letzte `bilanz-treffer: …` (kommt alle 60 s) | | – | |

### Auswerten (kein Abschreiben)

`python D:\gta6-mods\in-arbeit\better-gore\werkzeug\log-auswerten.py D:\VIctory-scripthook\shvi\shvi.log --kein-tsv`

Abschnitt „v0.17.0“: Start-Zeilen, Prüftabelle Ja/Nein, gesetzte Tabellen, Verlauf von `bilanz-treffer`, Treffer gegen
die Grenzen (welches Stück der Zähler hergibt). Das Log danach nach `messungen\` kopieren (**nie** nach `build\`).

### Befund → Bedeutung → Folge

| Befund im Log / im Spiel | Bedeutung | Folge |
|---|---|---|
| `treffer-hoehle: FEHLER …` | Signatur oder Live-Bytes passen nicht; nichts geschrieben, Spiel läuft wie v0.16.2 (nur mit neuen Punkten je Treffer) | FEHLER-Zeile samt gelesener Bytes melden; vor neuem Bau Live-Bytes mit der exe vergleichen |
| `treffer-tabelle: FEHLER …` oder `N tabellen gesetzt` ≠ 13 | Tabellen-Schreiben unvollständig oder Konflikt mit `[wucht_waffe]` | `treffer-tabelle-zeile`-Zeilen ansehen, ini prüfen |
| `treffer-tabelle-datei: fehlt …` | Datei liegt nicht neben `better-gore.ini` | Datei hinlegen; bis dahin gelten die eingebauten Werte (gleiche Zahlen) |
| keine Zeile `treffer-liste:` oder `liste=0` | Liste leer: jede Waffe läuft unverändert durch | `treffer-tabelle`-Zeilen prüfen (Tabellen nicht gesetzt?) |
| `durchgelassen_fremd` steigt bei Pistole/Gewehr/Schrot, `kuerzung_offen` und `unter_grenze` bleiben 0 | Schlüssel passt nicht: `[E+0x78]`/`[E+0x7C]` sind im Spiel nicht Variante/Waffe wie gelesen | anhalten und melden; Verhalten ist dann wie v0.16.2 mit neuen Punkten |
| `kuerzung_durchlauf` bleibt 0 bei Kugel-Treffern auf Glieder | Höhle wird nicht erreicht (anderer Zweig) | anhalten, Prämisse prüfen (Sammelpunkt), nichts nachschieben |
| `plus` je Schuss ≠ erwartet (Pistole 10, Sturmgewehr 20, Schrot 54, MG 25) | Tabelle nicht gesetzt oder andere Ereigniszahl je Schuss | `treffer-tabelle-zeile` der Waffe ansehen; bei Schrot `schrot_ereignisse_je_schuss` in der ini anpassen |
| `kuerzung_offen` steigt, `teile_neu` zeigt das Stück, Kevin sieht es ab | Soll erreicht | Zahlen in `treffer-tabelle.ini` nach Geschmack ändern |
| `kuerzung_offen` steigt, aber kein Rücksetzer und Kevin sieht nichts | Das Spiel nimmt das Stück später nicht an (Sperre hinter der Kürzung) | anhalten; Lesung des Wegs hinter 0x1426D8BD9 nötig |
| `bruch_stufe` steigt, Kevin sieht keinen Bruch | Bruch-Stück wird bei Kugeln nicht angezeigt (offener Punkt der Lesung) | `treffer_bruch_stufe=0`; Abriss bleibt |
| nach einem Bruch geht das Glied bei der Grenze nicht mehr ab | Bruch sperrt den Abriss | `treffer_bruch_stufe=0` und melden |
| Hand/Fuß geht bei einer Waffe der Liste vor der Grenze ab | Abriss kommt über einen anderen Weg als die Kürzung …924F | Waffe und Zeile melden |
| falsches Glied reagiert (Kevin trifft links, rechts geht ab) | Zähler-Index und Stück meinen nicht dasselbe Glied (offener Punkt) | melden; Höhle müsste den gestiegenen Zähler statt des Stücks nehmen |
| Kevin will Bruch an Hand/Fuß/Arm schon unter 100 Punkten | geht mit Schwelle 100 bei Chance-0-Waffen nicht | Kevin entscheidet: `treffer_schwelle=auto` (Preis s. u.) oder Grenzen in der ini auf ≥ 100 legen |
| MG trennt beim ersten Treffer ganze Stücke ab | Tabelle 0335A6FD nicht gesetzt (Zeile `… gruppe=mg …` fehlt) | ini prüfen (`mg = 25`) |
| Nahkampf anders als in v0.16.2 | Höhle lässt ihn nicht durch (`durchgelassen_fremd` steigt nicht) | `treffer_tabelle=0` und melden |
| Kopf braucht bei der Pistole 10 statt 8 Treffer | bekannte Folge der Punkte je Treffer (gilt je Tabelle, nicht je Körperteil) | Kevin entscheidet: so lassen, `pistole`-Wert ändern oder vierte Höhle beauftragen |
| `kuerzung_spieler` > 0 und Spielfigur verliert trotzdem etwas | Ausnahme greift nicht | `treffer_tabelle=0` und melden |
| Granate oder Rammen anders als in v0.16.1 | unsere Höhle stört die anderen (Reihenfolge) | `treffer_tabelle=0`, Start-Zeilen der drei Höhlen melden |

### Preis und Rückweg (v0.17.0)

| Schalter | Was | Preis | Rückweg |
|---|---|---|---|
| `treffer_tabelle=1` | Punkte je Treffer aus `treffer-tabelle.ini` + Höhle an 0x1426D8BD1, nur für Schusswaffen mit gesetzter Tabelle | bei diesen Waffen gehen Hand/Fuß nicht mehr per Zufall beim ersten Treffer ab; alle Waffen zählen in denselben Zähler je Glied; der Kopf-Zähler steigt mit den neuen Punkten (Pistole 10 statt 8 Treffer bis 100) | `treffer_tabelle=0` = exakt wie v0.16.2 (keine Höhle, Tabellen im Original) |
| `treffer_bruch_stufe=1` | offener Bruch ab `bruch_bei` × Grenze | Bruch wird bei jedem weiteren Treffer neu gesetzt; Anzeige bei Kugeln ist ungetestet | `treffer_bruch_stufe=0` = unter der Grenze passiert nichts |
| `treffer_schwelle=0` (Standard) | Glieder-Schwelle des Spiels bleibt 100 | Stufen unter 100 Punkten fallen bei Chance-0-Waffen auf 100 (Hand ab bei 100 statt 80; kein Bruch an Hand/Fuß; Bruch Unterarm/Oberarm bei 100) | – |
| `treffer_schwelle=auto` | Schwelle 100 → kleinste Grenze (40), nach dem Wächter des Spiels | gilt auch für Rumpf-Zähler, Nahkampf und alle anderen Waffen; ein sicherer Wurf an Rumpf oder Glied kann früher den Kopf-Weg des Spiels auslösen (Block 0x1426D89D2, Bedingung `[rsp+0x54]` offen) | `treffer_schwelle=0`; beim Entladen stellt der Mod den alten Wert zurück |
| `mg = 25` (treffer-tabelle.ini) | MGs als normale Kugelwaffe, Tabelle ohne Explosions-Faktor/-Reichweite/-Chance | MG trennt nicht mehr sofort ab; über 5 m nur noch 13 Punkte und Chance 0,3 wie im Spiel | `mg = unveraendert` = wie v0.16.2 (800 Punkte, Höhle lässt MG durch) |
| `treffer-tabelle.ini` | Grenzen je Körperteil, Wucht je Waffengruppe, `bruch_bei`, `schrot_ereignisse_je_schuss` | Lesefehler → ganze Datei verworfen, eingebaute Werte gelten (Zeile im Log) | Datei löschen oder Original aus `releases\v0.17.0\` zurücklegen |
| ganze Version | – | – | `installieren.ps1 … -Version 0.16.2` (oder 0.16.1); beim Entladen stellt v0.17.0 Höhle, Tabellen und Schwelle selbst zurück |

## Messplan v0.16.2 (Mess-Version, nur Lesen + Log) – offen

- Soll: Kevin spielt normal; das Log beweist je Schritt, was die Zähler, die Leiche und die Brocken tun.
- v0.16.2 ändert am Spiel nichts gegenüber v0.16.1 (gleiche Patches und Höhlen). Einzige Nebenwirkung:
  `messung_brocken=1` lässt ScriptHook in den 15 s nach einem Abriss Skript-Verweise für die Gegenstände der Welt anlegen
  (anders ist die Liste nicht zu bekommen); die Speicher-Suche (a) läuft 20 s nach Start und 5 s nach dem ersten Abriss in
  kleinen Häppchen (8 MB je Bild). Ruckelt es dabei spürbar: `messung_brocken=0`, Rest bleibt.
- Nicht im Spiel getestet. Erster Blick nach dem Start: keine Zeile mit `FEHLER`, dazu `schwellen:`, `treffer-messung: an`,
  `liegen-messung: an`, `brocken-messung: an`.

### Installieren v0.16.2 (macht der Leiter, Spiel beendet)

`D:\gta6-mods\vorlagen\installieren.ps1 -Mod D:\gta6-mods\in-arbeit\better-gore -Version 0.16.2 -Grund "v0.16.2 Mess-Version (Tabellen, Schwellen, Treffer, Liegen, Brocken)"`

Der Installer kopiert nur die `.asi`. Die ini von Hand (vorher sichern): `releases\v0.16.2\better-gore.ini` ist die
eingespielte ini vom 15.12.2026 mit genau diesen Änderungen:

| Zeile | jetzt | für die Messung | Grund |
|---|---|---|---|
| `tabellen_log` | `0` | **`1`** | Messung 1 (einmal beim Start, ca. 2 Zeilen je Waffe) |
| `messung_glieder` | `0` | `0` (bleibt) | Messung 3 liest die Zähler selbst; `1` brächte nur die alten `glieder`-Zeilen dazu |
| `messung_treffer` | fehlt | **`messung_treffer=1`** ergänzen | Messung 3 (fehlt die Zeile, gilt 1 ohnehin) |
| `messung_liegen` | fehlt | **`messung_liegen=1`** ergänzen | Messung 4 (fehlt die Zeile, gilt 1 ohnehin) |
| `messung_liegen_objekte` | fehlt | **`messung_liegen_objekte=0`** ergänzen | Gegenstände in 5 m je Sekunde; aus wegen der Skript-Verweise |
| `messung_brocken` | fehlt | **`messung_brocken=1`** ergänzen | Messung 6 (fehlt die Zeile, gilt 1 ohnehin) |

### Ablauf (Kevin spielt normal, Reihenfolge egal; zu jedem Schritt die Uhrzeit merken)

| Nr | Schritt (Kevin spielt normal) | Erwartete Log-Zeile | Gefunden | Kevin gesehen | Ja/Nein |
|---|---|---|---|---|---|
| 0 | Spiel starten, Spielstand laden | `schwellen: kopf=… glieder=…`, `waffe-kv …` (je Waffe), `tabelle-kv …`, `brocken-fx-suche lauf=1 fertig`, ggf. `brocken-fx lauf=1 … min=… max=…` | | – | |
| 1 | Pistole: 5 Schüsse auf EIN Bein einer Leiche | 5 Fenster `treffer nr=… waffe=<Pistole> … tot=1 … plus=…` mit Zuwachs bei Index 2 oder 3 | | Bein ab nach Schuss Nr. … | |
| 2 | Schrotflinte: 4 Schüsse auf EINEN Unterschenkel | `treffer … waffe=<Schrot> … plus=…` (ein Schuss = eine Erhöhung mit Summe), bei Abriss `teile_neu=0x…` + `liegen-start` + `brocken-start` | | ab nach Schuss Nr. … | |
| 3 | Pistole: 3 Schüsse auf den Kopf | `treffer … plus=…` mit Zuwachs bei Index 5/6 oder `diff=0,0,0,0,0,0,0` gar nicht (dann `ped=keiner`) | | Kopf ab? | |
| 4 | Schrotflinte: 1 Schuss auf den Kopf | wie 3 | | Kopf ab? | |
| 5 | Ein Gewehr: einige Schüsse auf ein Glied | `treffer … waffe=<Gewehr> …` | | | |
| 6 | Eine MP: einige Schüsse auf ein Glied | `treffer … waffe=<MP> …` (`schuesse` kann bei Dauerfeuer zu niedrig sein) | | | |
| 7 | Hand oder Fuß mit der Schrotflinte abtrennen, 2 Minuten daneben stehen bleiben | `liegen-start nr=…`, jede Sekunde `liegen nr=…`, am Ende `liegen-ende … dauer_s=… grund=…`; `brocken-start`, `brocken-neu …`, `brocken … lebte_ms=… ablauf_gesetzt_ms=…` | | Glied weg bei Sekunde …; Brocken weg bei Sekunde …; Knochen am Stumpf weg bei Sekunde …; Leiche weg bei Sekunde … | |
| 8 | Arm oder Bein mit einer Granate abtrennen, 2 Minuten daneben stehen bleiben | wie 7 (dazu die bekannten Zeilen `explosion …`) | | wie 7 | |
| 9 | Spiel beenden | `bilanz: … treffer(…) liegen(…) schwellen(…)`, `bilanz-brocken: …` (Bilanz kommt alle 60 s) | | – | |

### Auswerten (kein Abschreiben)

`python D:\gta6-mods\in-arbeit\better-gore\werkzeug\log-auswerten.py D:\VIctory-scripthook\shvi\shvi.log`

Zählt die Zeilen je Art (Spalte „Gefunden“), schreibt `waffenliste.tsv` neu (Messung 1) und druckt die Tabellen für
Schwellen, Treffer, Liegen und Brocken. `--kein-tsv` lässt die Waffenliste in Ruhe, `--ab hh:mm` nimmt nur einen
Ausschnitt, `--alle-liegen` zeigt jede Sekunden-Zeile.

### Lesehilfe

- Treffer: `bewegt=0` bei einer Waffe → ihre Kugeln bewegen die Zähler nicht (Frage aus recherche-treffer.md).
  `plus` geteilt durch den Zuwachs der Tabelle = Ereignisse je Schuss.
- Liegen: `grund=ped_weg` im Moment von Kevins „weg“ → das Stück hängt an der Leiche; Ped und Eintrag bleiben, Kevin
  sieht es trotzdem verschwinden → Partikel oder eigener Gegenstand (dann Messung 6); `grund=eintrag_weg` → der
  Rücksetzer lief.
- Brocken: `brocken … schon_da=0 baustein=ok grund=weg` mit `ablauf_gesetzt_ms` ≈ `lebte_ms` (2000–3000) → die Brocken
  sind Gegenstände mit Ablaufzeit (Kandidat 0 belegt). `neu=0` in jedem Fenster, obwohl Kevin Brocken sieht → keine
  Gegenstände der Welt.

## Wie es funktioniert
Siehe Kopf von `src/better_gore.cpp` und `recherche-sperre.md`. Ein einziger 4-Byte-Wert (`cmp eax, 10000` in 0x1433AB0B0)
wird beim Start per eindeutiger Signatur gefunden, geprüft (muss 10000 sein) und auf den ini-Wert gesetzt; beim Entladen
zurück. Gore-Tabellen der Waffen: Zuwachs mal Faktor, alle 30 s geprüft, beim Entladen zurück.

## Test v0.16.1 – Ergebnis (11.12.2026 18:21–ca. 18:40, vodka-11): erledigt, Ja
Kevin: „es hat funktioniert … die Leute, die man jetzt mit hoher Geschwindigkeit rammt, die verlieren wirklich jetzt
Gliedmaßen“. Startzeile ohne FEHLER (Höhle bei +0x26D8BE2 gesetzt). Bilanz im `shvi.log`:
`wurf_durchlauf=95 wurf_abriss=43 wurf_bruch=43 wurf_unter_tempo=9 wurf_spieler=0`, teile_neu glied=33 abschnitt=34,
abschnitt_mit_wurf_abriss=32. Abrisse bei 147–341 km/h gemessen, bei 85 km/h ein NPC nur Bruch (halb-Takt).
Nicht getrennt im Log: ob der Abriss beim Kontakt mit dem Auto oder beim Aufprall auf ein Objekt entsteht (die Höhle
nimmt alle drei Aufprall-Waffen CEF2385B/2335D2E1/4C9EF866; Todesursache fast immer 2335D2E1 = Fahrzeug).
Langsam über Bein/Kopf rollen bringt weiter nichts (Rad-Weg braucht Rad-Zeit, Grenze 64–77).

## Backlog (Kevin 11.12.2026, für das nächste Update – noch nichts gebaut)
| Wunsch | Was dazu belegt ist |
|---|---|
| Tempo-Stufen realistischer (Liste Tempo → Effekt, dann Werte festlegen) | Heute nur eine Schwelle `fahrzeug_abriss_ab_kmh=60` + `halb` |
| Abgetrennte Glieder / Gehirn bleiben liegen statt schnell zu verschwinden | nichts gelesen |
| Leichen, denen Glieder fehlen, aufheben können | nichts gelesen |
| Fahrrad-/Motorradfahrer verlieren beim schnellen Anrempeln Glieder | Fahrzeug-Wurf läuft nur für NPCs in Zustand 3–6 (16. Lesung); Fahrer nicht geprüft |
| Aufprall gegen Baum/Wand macht Schaden bis Abriss | Aufprall-Waffen CEF2385B/4C9EF866 nimmt die Höhle schon an, aber nur nach eigenem Fahrzeugtempo |
| Über Bein/Kopf fahren wirkt (Abriss, Kopf platzt) | Quetsch-Funktion 0x142D8AEE0: Bruch ab ~10–17, Abriss ab ~64–77, Grenzen 80/100/220/350 aus 0x141A10520 |
| Ganzes Glied bleibt als ein Stück | nichts gelesen |
| Messung: Abriss durch Auto-Kontakt oder Objekt-Aufprall trennen (Waffen-Hash je Wurf loggen) | Höhle kennt den Hash, loggt ihn nicht |
| Abriss schon im Moment des Auto-Kontakts statt 0,3–1 s danach (Kevin 11.12.: „beim Rammen noch alles dran, am Boden ab“) | Log ped 31D8: Kontakt 18:24:47.048, Tod .313, erster Abriss bis .564, zweiter bis 48.071; Wurf läuft erst in Zustand 3–6 |

## Alter Testplan v0.16.1 – Rammen trennt ein ganzes Glied ab

- Soll (Kevin, v0.10 + 11.12.): ab etwa 60 km/h reißt ein tödlicher Aufprall praktisch immer sichtbar ein Glied ab;
  Brüche kommen weiter vor („beides“); Kugeln und Granaten wie bisher; unter 60 km/h wie im Original.
- Ist (v0.15, Original): 5 gerammte NPCs, 9 Bruch-Bits, kein Glied ab.
- Gelesen (15. Lesung): der Bruch kommt als Bit 0xF..0x16 aus dem Fahrzeug-Wurf und geht mit der Maske an denselben
  Aufruf 0x1433A8E00 wie die Granaten-Stücke. Die Höhle tauscht das Bit dort gegen die drei Stücke des Glieds.

### Installieren v0.16.1 (macht der Leiter, Spiel beendet)

`D:\gta6-mods\vorlagen\installieren.ps1 -Mod D:\gta6-mods\in-arbeit\better-gore -Version 0.16.1 -Grund "v0.16.1 Hoehle am Fahrzeug-Wurf, Stelle 0x1426D8BE2"`

In `D:\VIctory-scripthook\shvi\better-gore.ini` (vorher sichern):

| Zeile | jetzt | für den Test | Grund |
|---|---|---|---|
| `fahrzeug_x3` | `0` | **`1`** | Wurf immer gewonnen (mit `fahrzeug_wurf=voll`); sonst nur 25 % je Treffer |
| `fahrzeug_wurf` | `voll` | `voll` (bleibt) | |
| `fahrzeug_immer` | `0` | `0` (bleibt) | nicht belegt nötig; erst wenn NPCs ohne `wurf_durchlauf` bleiben |
| `fahrzeug_aufprall` | `0` | `0` (bleibt) | |
| `fahrzeug_ganzes_glied` | `0` | `0` (bleibt) | |
| `fahrzeug_wurf_glied` | fehlt | **`fahrzeug_wurf_glied=halb`** ergänzen | fehlt die Zeile, gilt `halb` ohnehin |
| `fahrzeug_abriss_ab_kmh` | fehlt | **`fahrzeug_abriss_ab_kmh=60`** ergänzen | fehlt die Zeile, gilt 60 ohnehin |

### Ablauf

| Nr | Schritt (Kevin spielt normal) | Erwartete Log-Zeile / Beobachtung | Gefunden | Kevin gesehen | Ja/Nein |
|---|---|---|---|---|---|
| 1 | Spiel geladen | `better-gore: geladen v0.16.1` | | | |
| 2 | Spiel geladen | `better-gore: fahrzeug-wurf-glied: an (halb), …+0x26D8BE2 hoehle bei …, ab 60 km/h, …, ersetzter befehl liest …+0x6E08B2C, vorher 8B 05 44 FF 72 04, gelesen E9 … 90, dahinter E8 …` (`FEHLER` → nichts geändert, nicht testen) | | | |
| 3 | Spiel geladen | `fahrzeug-wurf: an (voll), …` (wenn `fahrzeug_x3=1`), `fahrzeug-immer: aus`, `explosion-mehrere-glieder: an (wechsel) …`, `fahrzeug-messung: an, …` | | | |
| 4 | 5–10 NPCs mit deutlich über 60 km/h rammen, danach **jeden** kurz ansehen: Glied ab / Bruch / nichts | je neuem Stück (0,5 s später) `teile-neu ped=… klasse=abschnitt … wurf_hoehle=abriss … verwalter_knochen=a->b (gestiegen)` bzw. `klasse=glied … wurf_hoehle=bruch` | | | |
| 5 | 2–3 NPCs **langsam** (unter 40 km/h) tödlich überfahren, vorher 3 s langsam fahren | `teile-neu … klasse=glied … wurf_hoehle=unter_tempo`; kein Glied ab (nur Bruch wie im Original) – außer Rad auf dem Körperteil (Quetsch-Weg, `spur=quetsch_…`) | | | |
| 6 | Gegenprobe: 1 Granate neben eine Leiche, Pistole auf eine Leiche | Granate wie v0.14 (`explosion-teile … hoehle_explosion=+1`); bei beiden `wurf_durchlauf` **unverändert** | | | |
| 7 | Nach einer Minute | `bilanz-fahrzeug: … wurf_hoehle=halb wurf_durchlauf=N wurf_abriss=A wurf_bruch=B wurf_unter_tempo=U wurf_spieler=0 scharf=…` | | | |

### Auswertung (per Skript zählen, steht auch in `bilanz-fahrzeug`)

| Befund | Bedeutung | Folge |
|---|---|---|
| `wurf_abriss>0` **und** `teile-neu … klasse=abschnitt … wurf_hoehle=abriss` **und** `verwalter_knochen` gestiegen **und** Kevin: „Glied ab“ | Höhle wirkt, Stücke angenommen und sichtbar | **gelöst**; danach nur noch Feinwahl `halb`/`1`, Tempo, `fahrzeug_x3` |
| `wurf_durchlauf=0` trotz Rammen | der Fahrzeug-Wurf lief nicht oder wurde nie gewonnen | Startzeilen 2/3 prüfen; `fahrzeug_x3=1`? Bleibt es 0: `fahrzeug_immer=1` (nur ini), sonst an 0x1426D8269 (dil) weiterlesen |
| einzelne gerammte NPCs ohne jede `teile-neu`-Zeile, `wurf_durchlauf` sonst > 0 | für diese NPCs kein gewonnener Wurf | `fahrzeug_immer=1` probieren (nur ini) |
| `wurf_unter_tempo>0`, `wurf_abriss=0`, Kevin war schnell | Byte „scharf“ kam nicht an (`scharf=0` in der Bilanz, oder Startzeile `tempo-befehle fehlen`) | Tempo-Messung prüfen; Gegenprobe `fahrzeug_abriss_ab_kmh=0` |
| `wurf_abriss>0`, aber keine `klasse=abschnitt`-Zeile (`neu` leer oder nur `glied`) | 0x1433A8E00/0x1433A9730 hat die Stücke abgelehnt (Ped-Tags, Teil-Daten, Knochen schon weg) | dort für diesen Ped weiterlesen, nicht raten |
| `klasse=abschnitt` gebucht, `verwalter_knochen` **gleich** | gebucht, aber der Abarbeiter hat keine Knochen eingetragen | hinter der Buchung weiterlesen (0x14582EA00 → 0x1433A9B50) |
| `klasse=abschnitt` + `verwalter_knochen` gestiegen, Kevin sieht **nichts** | Darstellung hängt hinter dem Verwalter | dahinter weiterlesen (Ragdoll-Schalter 0x142D8CDF0 / Modell-Tausch 0x1409956D0) |
| `teile-neu … basis=null… klasse=abschnitt spur=aufprall_stempel`, `wurf_fenster=+0/…` | Abschnitt aus dem Handler-Weg beim ersten Aufprall (Messlücke der 14. Lesung, jetzt sichtbar) | zählen; mit `verwalter_knochen` und Kevins Blick klären, ob der sichtbar ist |
| `wurf_spieler>0` | ein Fahrzeug-Wurf traf die Spielfigur, die Höhle hat nichts getan | so gewollt |
| Schritt 6: `wurf_durchlauf` steigt bei Kugeln/Granaten | Erkennung zu weit | sofort `fahrzeug_wurf_glied=0`, melden |
| Absturz beim Rammen | Höhle verdächtig | `fahrzeug_wurf_glied=0`, Absturzbericht sichern |

Hinweise: `wurf_fenster` und `wurf_hoehle` gelten für alle NPCs im selben halben Sekunden-Fenster zusammen (wie bei
den Granaten). `halb` zählt global: 1., 3., 5. … gewonnener Wurf = Abriss. Die `teile-neu`-Zeile kommt 0,5 s nach dem
Ereignis (sie wartet auf den Verwalter).

### Preis und Rückweg (v0.16.0)

| Schalter | Wert | Preis | Rückweg |
|---|---|---|---|
| `fahrzeug_wurf_glied` | `halb` (Standard) / `1` | zweite Code-Höhle (seit v0.16.1: 6 Byte Spielcode bei 0x1426D8BE2 → Sprung, keine Unwind-Daten; sie ruft aber nichts auf). Gilt für **jeden** gewonnenen Fahrzeug-Wurf: auch NPC-Fahrzeuge, auch NPCs, die überleben (der Wurf verlangt „tödlich oder schwer verletzt“), auch die Aufprall-„Waffen“ CEF2385B/4C9EF866 (Zusammenstoß mit Nicht-Fahrzeugen, z. B. Boden). Umgeht für dieses Ereignis die Kürzung des Spiels, auch deren Sonderfall „gar kein Abschnitt“ (Bedeutung nicht gelesen). Das Glied zerfällt in drei Stücke (wie `explosion_glied_teile=alle`). Mehrere Würfe je NPC → mehrere Glieder möglich | `fahrzeug_wurf_glied=0` = Original-Bytes |
| `fahrzeug_abriss_ab_kmh` | `60` | Maß ist das höchste Tempo des **eigenen** Fahrzeugs der letzten 2 s; Folgetreffer später als 2 s nach dem letzten schnellen Moment bleiben Bruch; ohne die zwei Tempo-Befehle bleibt die Höhle unscharf | `0` = keine Grenze |
| `fahrzeug_x3` + `fahrzeug_wurf=voll` | `1` (Standard neu) | jeder solche Treffer gewinnt den Wurf – auch langsam: unter der Tempo-Grenze dann **mehr Brüche** als im Original (jeder statt jeder vierte); mit `halb` kann ein NPC bei vielen Treffern mehrere Glieder verlieren | `fahrzeug_x3=0` (25 % wie im Original; Rechnung aus v0.15: dann etwa jeder zweite gerammte NPC ein Glied) oder `fahrzeug_wurf=3` (76 %) |
| `fahrzeug_immer` | `0` | – (aus) | `1` ließe auch den allerersten Kontakt am stehenden NPC würfeln |

Risiko wie bisher: Prüfsummen des Spiels nicht untersucht (v0.14-Höhle läuft seit 11.12. ohne Auffälligkeit).

## Test v0.15.0 – Ergebnis (11.12.2026 17:36–17:41, larp, alle Fahrzeug-Schalter Original)

Log `shvi.log` per Skript gezählt (Zeilen mit `better-gore:` ab 17:36).

| Prüfpunkt | Erwartete Log-Zeile | Gefunden (Anzahl) | Kevin gesehen | Ja/Nein |
|---|---|---|---|---|
| Rammen 120–285 km/h: Quelle der Brüche | `teile-neu … klasse=glied spur=…` | 7× `klasse=glied spur=keine quetsch=gelesen wert_jetzt=-1.0 merker=0 zustand=5/6 tot=1` (Stücke 0xF ×2, 0x10, 0x11 ×2, 0x13 ×2); 0× mit Quetsch-Spur oder Stempel | offene Brüche an Armen/Beinen, nie ein Glied ab | Quelle = **Fahrzeug-Wurf** der Gore-Entscheidung (0x1426D8506 bzw. Nebenzweig 0x1426D86DB), nach der Auswertungsregel; kein Beweis des Aufrufers |
| Rammen: Abriss | `teile-neu … klasse=abschnitt` | 0 in `teile-neu`; aber 1× `tod … teile=0x100 (stueck)` (Stück 8) und 1× `tod … teile=0x220000` beim ersten Aufprall mit `abriss_vorbereitet=ja` – ohne `teile-neu` (Messlücke, 14. Lesung Punkt 4) | nicht festgehalten, ob dieser NPC angesehen wurde | offen |
| Rad langsam drauf (5–8 km/h): Bruch-Stufe | `quetsch … stufe=bruch`, `teile-neu … spur=quetsch_bruch` | 8× / 4×; Bruch bei `wert_max` 11,7 / 13,7 / 16,5 | Bruch | Ja (Original) |
| Rad langsam drauf: Abriss-Stufe | `quetsch … stufe=eintrag_weg…`, `teile-neu … klasse=abschnitt spur=quetsch_eintrag_weg` | 10× / 3× (Stücke 0xA, 0xD, 0x7); Abriss bei `wert_max` 64,4 und 76,9 | „irgendwann geplatzt“ | Ja (Original, bleibt unverändert) |
| Tode | `tod …` | 5 (alle `2335D2E1`) | | |

Folgerung: Rammen = Fahrzeug-Wurf (`spur=keine`), Rad = Quetsch-Stufen (Bruch ~12–17, Abriss ~64–77). Der Rad-Weg
funktioniert im Original.

## Vorgeschichte: `fahrzeug_wurf_abriss` (1 Byte) – nicht gebaut (Gegenlesen 11.12.2026, 14. Lesung)

Kevin hat danach Weg H gewählt; gebaut als v0.16.0 (oben).

- Soll (Kevin): schnelles Rammen trennt sichtbar ein Glied ab; Brüche sollen auch vorkommen („beides“).
- Geplant war Kandidat (c): Byte 0x1426D8505 `01` → `00` (`fahrzeug_wurf_abriss=0|1|halb`).
- Gelesen (alles belegt, Adressen in recherche-quetsch-stufen.md „14. Lesung“):
  1. Aufruf, Argumente, Byte und Signatur (1 Treffer) stimmen. Der Weg läuft im Original nur für NPCs am Boden
     (Zustand 3–6) – passt zur Messung.
  2. Hinter dem Aufruf geht es bei `[rsp+0x50] != 0` durch den Zähler-Weg **in die Waffenklassen-Kürzung**
     (0x1426D8B90..0x1426D8BDD). `[rsp+0x50] != 0` ist für normale NPCs/Leichen der Normalfall (im Spiel gemessen:
     Zähler bewegen sich, die v0.14-Höhle läuft – beides ist nur auf diesem Weg erreichbar).
  3. Die Kürzung lässt für Nicht-Explosions-Waffen nur die Stücke 3/6/9/12 (Hand/Fuß) stehen. Die Bruch-Stücke
     (0xF..0x16) rührt sie nicht an – darum kommen die Brüche heute durch.
  4. Modus 0 liefert für die Teile, die heute brechen, Stück 4/7/0xA/0xD (Unterarm/Unterschenkel) oder – für die
     Gruppe 0xF/0x11/0x13/0x15, die eigene Tags hat – 5/8/0xB/0xE oder gar keins. Alle werden gestrichen.
- Ergebnis: mit `00` entfallen die Brüche, ein Glied geht trotzdem nicht ab. → nach der Abbruchregel des Auftrags
  nicht gebaut. [Vermutung, stark gestützt] nur an einer Stelle: dass die Fahrzeug-„Waffe“ nicht zur
  Explosions-Klasse zählt (Schadensart ist Laufzeitdatum).

### Wege von damals (Kevin hat H gewählt; M ist in v0.16.0 mit eingebaut)

| Weg | Änderung | Wirkung | Preis | Rückweg |
|---|---|---|---|---|
| M – nur messen | `teile-neu` auch für die ersten Bits eines NPC, Verwalter-Knochen in der Zeile | klärt, wie oft der erste Aufprall schon einen Abschnitt bucht (v0.15: 1 von 5 Toden, Stück 8) und ob er sichtbar ist | ein Bau, ein Testlauf; kein Spielcode | – |
| H – Höhle am Fahrzeug-Wurf | Code-Höhle bei 0x1426D84F4 wie v0.14: Stücke des getroffenen Glieds in die Maske, Kürzung für diesen Fall umgehen | ganzes Glied ab bei jedem gewonnenen Wurf (25 % je Folgetreffer am liegenden NPC); `halb` per Zähler in der Höhle möglich | zweite Höhle im Spielcode; Ausstieg hinter der Kürzung muss erst gelesen werden (der einfache Ausstieg 0x1426D873F ist nicht zustandsgleich); wirkt weiter nur an NPCs am Boden | Schalter aus = Original-Bytes |
| K – Kürzung öffnen | Maske `0xFFFF924F` → `0xFFFFFFFF` + Byte `00` | Unterarm/Unterschenkel-Stück ab | gilt auch für Kugeln (heute nur Hand/Fuß) → verletzt „Kugeln unverändert“ | 4 + 1 Byte zurück |
| S – Hand/Fuß | 6 Byte: Modus 0 mit Verschiebung 1 | Hand/Fuß ab statt Bruch | kein ganzes Glied; erfüllt das Soll nicht | 6 Byte zurück |

## Alter Testplan v0.15.0 – messen: woher kommt der Bruch beim Rammen?

- Soll (Kevin 11.12.): beim schnellen Rammen geht sichtbar ein Glied ab (wie bei durchdrehenden Reifen auf dem Bein).
- Ist (Trennlauf 17:04–17:14, alle Fahrzeug-Schalter außer `fahrzeug_aufprall` aus): nur Brüche (Stücke 0x15, 0x11,
  0xF), kein Glied ab. Die Brüche macht das Spiel selbst, nicht der Mod.
- Gelesen (recherche-quetsch-stufen.md, 13. Lesung):
  - Die Quetsch-Funktion 0x142D8AEE0 hat zwei Stufen: **Bruch** (Modus 1, Stücke 0xF..0x16, Aufruf 0x142D8BE37) und
    **Abriss** (Modus 0, das getroffene Stück, ohne Kürzung). Die Grenze T liefert 0x141A10520 je Körperteil-Tag:
    80 / 100 / 220 / 350, und nur wenn das Fahrzeug schwer genug ist (Masse > 209 / 700 / 1200), sonst −1.
  - Der Kontakt-Wert `[Eintrag+0x34]` wächst **nur**, solange ein Rad auf dem Körperteil steht (Weg A:
    `dt·0,036 · Masse · (1,7·|v| + …) / n`), und klingt mit `dt·0,5` je Bild ab. Ein kurzer Stoß bei 337 km/h hat
    kaum Rad-Zeit auf dem Teil → der Wert erreicht T nicht. Das erklärt „Reifen durchdrehen → Glied ab“.
  - Modus 1 (Bruch) rufen genau vier Stellen: 0x14382AFB0 (Handler, 20 %), 0x142D79AB2 (20 %), 0x142D8BE37
    (Bruch-Stufe, fest), 0x1426D8506 (Fahrzeug-Wurf, fest).
  - **Nicht eindeutig:** welche der vier den Bruch beim Rammen macht. Handler sehr unwahrscheinlich (8 von 8 Modus 1
    bei 20 % Chance). Übrig: Bruch-Stufe oder Fahrzeug-Wurf [Vermutung].
- Folge (Abbruchregel des Auftrags): **nichts am Spielcode gebaut.** v0.15.0 misst, welche Stelle es ist.

| Nr | Schritt (Kevin spielt normal) | Erwartete Log-Zeile / Beobachtung | Gefunden | Kevin gesehen | Ja/Nein |
|---|---|---|---|---|---|
| 1 | Spiel geladen | `better-gore: geladen v0.15.0` | | | |
| 2 | Spiel geladen | `better-gore: fahrzeug-messung: an, … quetsch-eintraege komp+0xA70 (nur lesen), ruecksetzer erkannt` (`NICHT erkennbar (spielzeit fehlt)` → Messung unvollständig, nicht testen) | | | |
| 3 | Spiel geladen | `fahrzeug-wurf: aus`, `fahrzeug-immer: aus`, `fahrzeug-ganzes-glied: aus`; `fahrzeug-aufprall: aus` (wenn die ini auf 0 steht) bzw. `an … gelesen 12` (ini noch 1) | | | |
| 4 | Spiel geladen | `explosion-mehrere-glieder: an (wechsel) …` und `explosion-ansatz: an …` wie in v0.14.0 | | | |
| 5 | 5–10 NPCs schnell rammen (60 bis 300+ km/h), danach jeden kurz ansehen: Bruch / Glied ab / nichts | je neuem Stück `teile-neu ped=… nr=… klasse=glied\|abschnitt spur=… quetsch=gelesen wert_jetzt=… merker=… tempo=…`; dazu `quetsch ped=… wert_max=… stufe=…` | | | |
| 6 | Einen liegenden NPC **langsam** überrollen (Rad über Arm/Bein) | `quetsch ped=… wert_max=… stufe=ueber_10\|bruch\|eintrag_weg(…)`; `wert_max` ist die Zahl, die mit T (80/100/220/350) zu vergleichen ist | | | |
| 7 | Reifen 3 s auf einem Bein durchdrehen lassen (Kevins v0.9-Fall, Glied ab) | `quetsch … stufe=eintrag_weg(abriss_oder_ablauf)` und `teile-neu … klasse=abschnitt spur=quetsch_eintrag_weg` | | | |
| 8 | Gegenprobe: 1 Granate neben eine Leiche, Pistole auf eine Leiche | `teile-neu … spur=explosion` bzw. `spur=schuss`; Granaten-Wirkung wie v0.14.0 | | | |
| 9 | Nach einer Minute | `bilanz-fahrzeug: aufprall_abriss=… quetsch_ruecksetzer=… quetsch(zeilen=… bruch=… eintrag_weg=…) teile_neu(zeilen=… glied=… abschnitt=… spur_quetsch=… spur_stempel=… spur_keine=…)` | | | |

Auswertung je `teile-neu`-Zeile aus Schritt 5 (per Skript zählen, steht auch in `bilanz-fahrzeug`):

| Zeile | Bedeutung | Folge |
|---|---|---|
| `klasse=glied spur=quetsch_bruch` (Bruch-Merker 0→1 im selben Fenster) | Quelle = Bruch-Stufe 0x142D8BE37 | Kandidat (b): Bruch-Stufe auf Modus 0 (1 Byte), oder (a): Grenze senken; `wert_max` aus Schritt 6/7 sagt, wie weit |
| `klasse=glied spur=keine` oder `spur=aufprall_stempel`, `quetsch=gelesen`, kein Quetsch-Eintrag | Quelle = Fahrzeug-Wurf 0x1426D8506 (oder 0x142D79AB2) [Indiz, kein Beweis des Aufrufers] | Kandidat (c): Fahrzeug-Wurf auf Modus 0 (1 Byte) |
| `klasse=glied spur=aufprall_stempel` und `fahrzeug_aufprall=1` | Handler 0x14382AFB0 möglich | Lauf mit `fahrzeug_aufprall=0` wiederholen (trennt Handler von den anderen) |
| `klasse=abschnitt spur=quetsch_eintrag_weg` | Abriss-Stufe lief (echter Abriss) | Soll erreicht – dann fehlt beim Rammen nur der Wert → Kandidat (a) |
| `quetsch=unbekannt` | Einträge nicht lesbar (Layout stimmt im Spiel nicht) | Messung reparieren, nichts schließen |
| `quetsch-ruecksetzer …` | Weg B hat den Wert auf 0 gesetzt (kein vorbereiteter Abriss) | zählt nicht als Abriss; häuft es sich → Weg B lesen |
| keine `teile-neu`-Zeile, Kevin sieht Bruch | NPC außerhalb der Messung (Abtastung 250 ms, nur NPCs in der Nähe des Spielers) | Lauf wiederholen, näher bleiben |

Achtung: `spur` ist ein zeitliches Indiz (gleiches 250-ms-Fenster), kein Beweis, welche Funktion gerufen hat. Sehr kurze
Quetsch-Einträge (kürzer als ein Blick) kann die Messung verpassen.

### Kandidaten nach der Messung (nicht gebaut, Kevin entscheidet)

| Kandidat | Stelle | Änderung | Preis | Rückweg |
|---|---|---|---|---|
| (a) Grenze senken | 0x141A10520, vier Ladebefehle (0x141A10A45, 0x141A10B3D, 0x141A10A35, 0x141A10B2A) | disp32 auf eine vorhandene kleinere Konstante (20,0 bei 0x146159CE0 oder 10,0 bei 0x146159BD0); die Konstanten selbst sind geteilt (bis 1278 Leser) und bleiben | gilt für jeden Rad-Kontakt, auch langsames Überrollen und Parken auf einer Leiche; Funktion hat zwei weitere Aufrufer (0x142D79278, 0x143BAC877) – Wirkung dort nicht gelesen; hilft beim Rammen nur, wenn `wert_max` dort überhaupt über die neue Grenze kommt (Messung) | Schalter aus = Original-disp32 |
| (b) Bruch-Stufe → Abriss | 0x142D8BE36 `01` → `00` (Signatur 1 Treffer bei 0x142D8BE2B) | Bruch-Stufe trennt das getroffene Stück ab statt zu brechen | jeder Bruch durch Rad-Kontakt wird ein Abriss, es gibt dann keinen Bruch mehr auf diesem Weg; das Stück ist das getroffene (Fuß/Unterarm möglich), nicht das ganze Glied | Schalter aus = `01` |
| (c) Fahrzeug-Wurf → Abriss | 0x1426D8505 `01` → `00` (Signatur 1 Treffer bei 0x1426D84F8) | der Wurf der Gore-Entscheidung trennt das Stück ab statt „ganzes Glied“ (Modus 1) | wirkt nur zusammen mit dem Wurf (im Original selten, 25 % und nur am Boden); ändert auch Kevins v0.9.1-Fall „ganzes Bein ab“ | Schalter aus = `01` |
| ganzes Glied in der Abriss-Stufe | 0x142D8C005 (8 Byte, Code-Höhle wie v0.14) | [eigene Lösung], ungetestet | zweite Höhle im Spielcode | Schalter aus |

## Test v0.14.0 – Code-Höhle: mehrere Glieder je Explosion (erledigt: Ja)

Ergebnis 11.12. (Kevin): „funktioniert eindeutig“. Log: `bilanz: … hoehle_durchlauf=3 hoehle_explosion=3`. Der Plan
darunter bleibt als Beleg. Offen ist nur Kevins Wahl `wechsel` / `15` und `alle` / `ansatz`.

- Soll (Kevin 11.12.): 2–3 Granaten neben/auf einer Leiche trennen alle vier Glieder ab.
- Ist (v0.13.0, 16:15–16:22): 13 Granaten auf eine Leiche, 6 ohne Wirkung; die Stücke hingen am echten Treffer-Teil,
  nicht an unserem Knochen.
- Gelesen (recherche-explosion.md, 12. Lesung): (1) der Glied-Block 0x1426D8B14 wird bei jedem gewonnenen Wurf erreicht,
  auch wenn das Treffer-Teil Rumpf war; (2) Stücke 3/6/9/12 sind Hand/Fuß, 5/8/11/14 das Stück am Rumpf – Vorschlag C
  wie geschrieben hätte nur Hände und Füße abgetrennt; (3) das Spiel streicht 5/8/11/14 für Explosions-Waffen ohne
  Kennzeichen wieder aus der Maske – deshalb kamen Oberschenkel/Oberarm (v0.9, v0.13) nie an [Vermutung, gestützt].
- v0.14.0: Höhle an 0x1426D8B14 (nur Schadensart 7) verodert die Stücke der gewählten Glieder direkt in die Maske
  (`explosion_mehrere_glieder=wechsel`: links, dann rechts → 2 Granaten); `explosion_ansatz=1` nimmt die Streichung weg.

| Nr | Schritt (Kevin spielt normal) | Erwartete Log-Zeile / Beobachtung | Gefunden | Kevin gesehen | Ja/Nein |
|---|---|---|---|---|---|
| 1 | Spiel geladen | `better-gore: geladen v0.14.0` | | | |
| 2 | Spiel geladen | `better-gore: explosion-ansatz: an, …+0x26D8BC9 maske FFFFB6DF -> FFFFFFFF, gelesen FFFFFFFF` | | | |
| 3 | Spiel geladen | `better-gore: explosion-mehrere-glieder: an (wechsel), …+0x26D8B14 hoehle bei …, teile alle, stueck-maske jetzt 0xE38 (glieder 0x05), …, gelesen E9 … 90 90 90 90` | | | |
| 4 | Spiel geladen | `better-gore: waffe … art=7 … glied_ansatz=0` bei der Granate (Variante C24E18BF) – beweist die Streichung; `=1` → `explosion_ansatz` war für die Granate nicht nötig | | | |
| 5 | Eine Leiche, **2 Granaten einzeln** (ca. 3 s Abstand) 1–2 m daneben | je Granate `explosion nr=…`, `explosion-teile … neu=0x… maske_hoehle=0x05` bzw. `0x0A`, `hoehle_explosion=+1`, danach `explosion-hoehle: naechste maske …`; **nach 2 Granaten alle vier Glieder ab** | | | |
| 6 | Zweite Leiche, 2 Granaten **direkt auf** den Körper | wie 5 (der Block läuft auch, wenn das Treffer-Teil Rumpf ist) | | | |
| 7 | Lebender NPC, 1 Granate daneben | `explosion-teile … tot=0 … neu=0x…`; Preis: auch ein NPC, der überlebt, verliert die Glieder der Maske | | | |
| 8 | Gegenprobe Kugeln: Pistole/Schrotflinte auf Leiche | `hoehle_durchlauf` steigt, `hoehle_explosion` **nicht**; kein zusätzliches Glied | | | |
| 9 | Nach einer Minute | `bilanz: … hoehle_durchlauf=N hoehle_explosion=M` | | | |

Auswertung je `explosion-teile`-Zeile (per Skript zählen):

| Zeile | Bedeutung | Folge |
|---|---|---|
| `hoehle_explosion=+1` (oder mehr) und `neu` enthält die Stücke der Maske (0x05 → 0xE38, 0x0A → 0x71C0) | Höhle lief als Explosion, Spiel hat die Stücke angenommen | Ja |
| `hoehle_explosion=+1`, `neu` ohne 5/8/11/14 (z. B. 0x618 statt 0xE38) | Ansatz-Stück wurde doch gestrichen oder abgelehnt | Zeile 2/4 prüfen; Kevin: Glied ab Ellbogen/Knie? |
| `hoehle_durchlauf=+1`, `hoehle_explosion=+0`, zaehler4 gestiegen | Höhle lief, Schadensart war nicht 7 | Waffe prüfen (`waffe … art=`) |
| `hoehle_durchlauf=+0`, zaehler4 gestiegen | Block nicht erreicht: Wurf verloren (Zähler unter der Schwelle) oder 0x144E72540 wahr | 12. Lesung a): dort weiterlesen, nicht raten |
| `neu=0x0`, `hoehle_explosion=+1`, Glieder laut `teile_vorher` noch dran | 0x1433A8E00 hat alles abgelehnt (Sperrbits, Ped-Tags, Gore-Schalter) | 0x1433A9730 für diesen Ped lesen |
| Startzeile 3 mit `FEHLER` | nichts geändert | Text der Zeile nennt den Grund |

Hinweis: die +-Werte gelten für das Fenster der Explosion (alle NPCs zusammen, auch Kugeln in derselben Sekunde).

### Preis und Rückweg (v0.14.0)
- **Höhle** (`explosion_mehrere_glieder`): 9 Byte Spielcode werden durch einen Sprung ersetzt (bisher nur Werte). Beim
  Schreiben werden alle anderen Threads kurz angehalten. Gilt für **jedes** Explosions-Ereignis (Schadensart 7) an jedem
  NPC, auch an lebenden und an weit entfernten Rändern der Explosion, sobald der Gore-Wurf gewonnen ist. Keine
  Unwind-Daten für die Höhle (Absturzbericht dort unlesbar). `wechsel` braucht die Explosions-Erkennung des Mods
  (40 m um den Spieler); weiter weg bleibt die Maske stehen. Die Spielfigur ist ausgenommen (Zeiger-Vergleich in der
  Höhle; belegt: 0x1426D8AF2 liest die Ped-Id aus `[r13+0x9C]`, das ist das Objekt, das `shvi::entity_ptr` liefert;
  im Spiel noch nicht gesehen – greift der Vergleich nicht, fehlt nur die Ausnahme). Rückweg: `explosion_mehrere_glieder=0`.
- **`explosion_glied_teile=alle`**: das Glied zerfällt in drei Stücke (Hand, Unterarm, Oberarm). `ansatz` = ein Stück,
  wirkt aber nur, wenn `explosion_ansatz` greift.
- **`explosion_ansatz=1`** (nicht Teil von Kevins Auftrag, laut 12. Lesung nötig): alle Waffen der Explosions-Klasse
  (Schadensart 7 oder Gore-Tabelle mit `alle_teile`) dürfen die Stücke am Rumpf abtrennen – auch ohne Höhle über das eine
  Treffer-Teil. 4 Byte. Rückweg: `explosion_ansatz=0`.
- **`explosion_gezielt` Standard jetzt 0**: neben der Höhle ohne Nutzen (die Glieder wählt die Höhle; reihum nahm nur die
  Unterarm/Unterschenkel-Treffer weg, was Kevin in v0.9 abgelehnt hatte). Eine vorhandene ini mit `explosion_gezielt=1`
  gilt weiter – beim Installieren auf 0 stellen oder so lassen (schadet nicht).
- Risiko wie bisher: Prüfsummen des Spiels nicht untersucht.

## Test v0.13.0 – messen: Explosion je Teil, Aufprall „gebucht oder ab?“ (erledigt)

Ergebnis 11.12. 16:15–16:22 (Auswertung des Leiters, Log seitdem überschrieben):

| Prüfpunkt | Erwartete Log-Zeile | Gefunden | Kevin gesehen | Ja/Nein |
|---|---|---|---|---|
| Granaten bis nur der Rumpf bleibt (Erwartung ≈ 4–6) | `explosion-teile …` | 13 Granaten auf eine Leiche, 6 davon `keins`; Stück-Bits 3,4,5 / 6,7,8 / 9,A,B / C,D,E, am Ende fehlte nur 0xB; erste Granate auf frischem Ped: 0x38 und 0x7200 | Stücke gehen ab, aber nicht die von unserem Knochen | Nein (Soll 2–3) |
| Rammen mit `fahrzeug_ganzes_glied` 0 / halb / immer | `aufprall-ergebnis … klasse=abschnitt` | nie `abschnitt`, nur `klasse=glied` | Bruch, kein Glied ab | Nein – Aufprall **angehalten** (2 wirkungslose Fixes) |

Der Plan darunter bleibt als Beleg.

### Alter Testplan v0.13.0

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
- v0.16.0 im Spiel (11.12.): `fahrzeug-wurf-glied: FEHLER signatur 0 mal gefunden (erwartet 1) - nichts geaendert`.
  Ursache belegt (Live-Bytes aus vodka, Abbild+0x26D8BC0): bei 0x1426D8BE8 steht `E8 33 74 91 FD 0F 1F 40 00`
  (Thunk-Aufruf + NOP) statt `65 48 8B 0C 25 58 00 00 00`. v0.16.1 (gebaut, nicht getestet): Stelle 0x1426D8BE2,
  Signatur ohne die 9 Bytes, Höhle nutzt nur rax + Flags; Höhlen-Bytes zurückgelesen und 560 Fälle nativ ausgeführt.
- v0.16.0 (11.12., gebaut, nicht getestet): 15. Lesung – eine Stelle hinter der Kürzung (0x1426D8BE8) reicht; Bruch-Bit
  + Aufprall-Waffe = Fahrzeug-Wurf; Höhlen-Bytes offline zurückgelesen und ausgeführt (19 Fälle). Log v0.15 je NPC:
  3 von 5 gerammten NPCs mit Bruch-Bits (4, 4, 1), 2 ohne → Standard `fahrzeug_x3=1`.
- v0.15.0 (11.12. 17:36–17:41): Rammen = Fahrzeug-Wurf (7× `klasse=glied spur=keine`), Rad = Quetsch-Stufen (Bruch
  ~12–17, Abriss ~64–77, Original funktioniert). 14. Lesung: Kandidat (c) (Fahrzeug-Wurf auf Modus 0) kann nicht
  sichtbar abtrennen (Waffenklassen-Kürzung streicht die Stücke) → v0.16.0 nicht gebaut. Messlücke: erste Bits eines
  NPC erscheinen nicht als `teile-neu` (1× Stück 8 und 1× 0x11+0x15 nur in der `tod`-Zeile).
- v0.14.0 (11.12.): Granaten – Kevin: „funktioniert eindeutig“; `hoehle_durchlauf=3`, `hoehle_explosion=3` → **Ja**.
- Trennlauf Rammen (11.12. 17:04–17:14, v0.14.0, `fahrzeug_x3=0`, `fahrzeug_immer=0`, `fahrzeug_ganzes_glied=0`,
  `fahrzeug_aufprall=1`): weiter Brüche → die Brüche kommen **vom Spiel**, nicht von unseren Fahrzeug-Schaltern.
  Im Log: 3 Stempel unter 500 ms, 1 Rücksetzer (`vor_ms=667`, wurde bis v0.14 als „abriss vorbereitet“ mitgezählt);
  neue Stück-Bits 0x15, 0x11, 0xF (alle Modus 1 = Bruch); NPC beim Rammen in unter 250 ms von Zustand 0 auf 5;
  lebende NPCs (Zustand 3) trotz `fahrzeug_aufprall=1`: nichts.
- 13. Lesung (recherche-quetsch-stufen.md): Quetsch-Stufen, Grenze 80/100/220/350, Wert wächst nur unter einem Rad;
  vier Stellen mit Modus 1; Quelle beim Rammen nicht eindeutig → v0.15.0 = Mess-Version, kein Spielcode-Patch.
  `fahrzeug_aufprall` (v0.11): wirkt nur auf Aufträge des Handlers, an lebenden NPCs nie eine Wirkung gemessen →
  Standard im Code jetzt 0.
- v0.13.0 (11.12. 16:15–16:22): Granaten: 13 Stück auf eine Leiche, 6 ohne Wirkung, Stücke am echten Treffer-Teil statt
  an unserem Knochen → Nein. 12. Lesung: 3/6/9/12 = Hand/Fuß; Ansatz-Stücke 5/8/11/14 streicht das Spiel für
  Explosions-Waffen ohne Kennzeichen → v0.14.0 (Höhle + `explosion_ansatz`). Rammen über `fahrzeug_ganzes_glied`
  0/halb/immer: nie `abschnitt`, nur `glied` = Bruch → Aufprall angehalten.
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
| Tempo-Stufen für v0.17 festlegen (Vorschlag liegt bei Kevin) | Kevin | 1 |
| v0.17: Stufen bauen + Waffen-Hash je Wurf loggen | Claude | 2 |
| Backlog-Punkte oben einzeln lesen (erst Lesung, dann bauen) | Claude | 3 |
| Granaten: `wechsel` (2 Granaten) / `15` (1 Granate) / `alle` oder `ansatz` festlegen | Kevin | 4 |

Erledigt (alt): v0.16.1 installiert 18:21, getestet, Rammen bestätigt; v0.13.0 installiert 16:11, getestet 16:15–16:22; v0.14.0 installiert und getestet; v0.15.0 installiert,
getestet 17:36–17:41 (siehe Ergebnisse).

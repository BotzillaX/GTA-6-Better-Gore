# Changelog

Alle wichtigen Änderungen an Better Gore stehen hier.

Das Format folgt [Keep a Changelog](https://keepachangelog.com/de/1.1.0/), die Versionen folgen
[Semantic Versioning](https://semver.org/lang/de/).

## [Unreleased]

## [0.24.0] - 15.12.2026

Aufräum-Version **ohne neue Funktion**. Kevin hat am 15.12.2026 alle Funktionen im Spiel bestätigt (Treffer-Tabelle mit
Kopf-Schwelle und Stärke-Tasten, Leichen mit fehlendem Glied tragen, Brocken bleiben 30 s, jeder Treffer zeigt seinen
Einschuss-Effekt, dazu alles bis v0.16.1). Raus ist, was im Spiel wirkungslos war oder nur Fragen gemessen hat, die
gelöst sind. Quelltext 7586 → 5123 Zeilen. **Gebaut, NICHT installiert.**

### Entfernt
- **`brocken_bleiben_s` / `brocken_bleiben_code`** (v0.19 Daten-Weg an den `ptxu_GameObject`-Verhalten, v0.20 Höhle an
  0x1433571A5): im Spiel wirkungslos für die Gore-Brocken (`gegenstaende=0`).
- **`brocken_partikel_daten` / `brocken_partikel_regeln` / `brocken_partikel_geteilt` / `messung_partikel_leben`**
  (v0.21 Lebens-Kurven der Emitter-Regeln): Kurven standen auf 30 s, Brocken verschwanden wie vorher. Der Durchlauf
  über Effekt-Pakete und Regeln ist mit raus (nichts anderes braucht ihn). Folge: die Zeile `partikel-start` zeigt je
  Regel nur noch `gameobject=0|1`, nicht mehr `schluessel … modus …`.
- **`messung_hochheben_grund`** (v0.19 / v0.20): beide Mess-Höhlen (0x145ED2150, 0x141B47A00), der Ring und die
  Trage-Art-Stelle 0x140A34F96. **`messung_hochheben`** (v0.18, Zeilen `hochheben-leiche`) ebenfalls. Die Frage ist
  mit `leiche_tragen_trotz_glied` gelöst.
- **`messung_brocken`** (v0.16.2: Speicher-Suchlauf nach `ptxu_GameObject` und Gegenstands-Fenster; der Suchlauf machte
  harte Ruckler) und **`messung_liegen` / `messung_liegen_objekte`** (v0.16.2).
- Dazu alles, was nur diese Teile brauchte: ihre Signaturen, Zähler, Bilanz-Zeilen (`bilanz-hochheben`,
  `bilanz-hochheben-grund`, `bilanz-hochheben-ziel`, `bilanz-brocken`, `bilanz-brocken-bleiben`,
  `bilanz-partikel-leben`), der Teil `liegen(…)` in der Zeile `bilanz:`, die Schalter in der Zeile `gestartet (…)`,
  zwei Includes (`psapi.h`, `unordered_set`). Der Code steht weiter in der Git-Historie und in `releases\v0.23.0\`;
  was die Teile gefunden haben, steht in den Einträgen 0.16.2–0.22.0 unten und in `recherche-*.md`.

### Geändert
- **`messung_einschuss` und `messung_partikel_start`: Standard jetzt 0** (im Code und in der Beispiel-ini). Beide
  bleiben als billige Zähler, die den Preis der zwei Fixes zeigen. Die Höhle am Partikel-Start (0x144ADA46A) bleibt
  wegen `brocken_partikel_code=1` drin, mit denselben Bytes; nur das Loggen ist geschaltet.
- **Beispiel-ini:** `messung_fahrzeug`, `messung_explosion`, `messung_treffer` stehen dort jetzt auf 0 (`messung_glieder`
  und `tabellen_log` waren es schon). Der Code dieser älteren Messungen ist unverändert; fehlt die Zeile in einer ini,
  gilt für diese drei weiter 1. `log` bleibt 1.
- Alte ini-Dateien mit den entfernten Schlüsseln laufen weiter: der Leser übergeht jede Zeile, die er nicht kennt
  (geprüft: v0.24.0 mit der Beispiel-ini von v0.23.0 → gleiche Patches, keine Fehlerzeile).
- README neu für Spieler (alle Funktionen, alle Schalter mit Standard / Preis / Rückweg, `treffer-tabelle.ini`,
  bekannte Grenzen). `treffer-tabelle.md`: Tabellen auf die Zahlen der heutigen `treffer-tabelle.ini` gebracht.
  STAND.md: aktueller Stand und Testplan v0.24.0 oben.
- Datenschutz: Windows-Benutzername aus drei Pfaden entfernt (`recherche-brocken.md`, `recherche-liegenbleiben.md`,
  `recherche-treffer.md`: `<Spielordner>\game_scarlett_master.exe`). `.gitignore`: `messungen/`.

### Geprüft
- **Keine Regression an den bleibenden Stellen – Byte-Vergleich v0.23.0 gegen v0.24.0.** Wegwerf-Programm im
  Temp-Ordner [eigene Lösung]: es bindet die ganze `better_gore.cpp` ein, legt `game_scarlett_master.exe`
  (Build 1794606036) abschnittsweise an eine feste Adresse, lässt das echte `ScriptMain` laufen (also die echte
  Reihenfolge der Patches) und listet danach jedes geänderte Byte des Abbilds und die ganze Seite jeder Höhle. Drei
  Läufe je Version: (A) ohne ini = Standard, (B) alle wählbaren Patches an (`fahrzeug_immer`, `fahrzeug_aufprall`,
  `fahrzeug_ganzes_glied=immer`, `explosion_mehrere_glieder=15`, `fahrzeug_wurf_glied=1`, `treffer_schwelle=auto`,
  `leiche_tragen_trotz_glied=2`, `brocken_partikel_nur_gameobject=1`, `brocken_partikel_s=45`), (C) wie B mit `log=0`.
  Ergebnis: die Listen sind **Byte für Byte gleich** – mit einer Ausnahme, die so sein muss: in Lauf C steht an
  0x144BBDA14 der Explosions-Knochen von `explosion_glieder` (seit v0.7 per Zufall mit Uhr-Startwert gewählt); er
  wechselt auch zwischen zwei Läufen derselben Version (v0.23.0 dreimal: drei verschiedene Knochen der Liste)
  (9 / 12 / 13 Stellen, je 4 Höhlen:
  Explosion 0x1426D8B14, Fahrzeug-Wurf 0x1426D8BE2, Treffer 0x1426D8BD1, Partikel-Start 0x144ADA46A; dazu
  0x140D0DA98 `B7 ED FF FF` → `00 00 00 00`, 0x141325143 → 6 × `90`, Leichen-Fenster, Wurf, Ansatz-Maske). Nach
  `shvi_plugin_unload` ist das Abbild in beiden Versionen wieder gleich dem Original (0 geänderte Bytes).
  Grenze der Prüfung: die exe auf der Platte ist nicht das geladene Abbild des Emulators (TLS-Stellen), Daten des
  laufenden Spiels (Gore-Tabellen, Schwellen, Waffen-Liste der Treffer-Höhle) gibt es dort nicht. **Das beweist die
  Bytes, nicht die Wirkung im Spiel.**
- Quelltext-Vergleich: außer den gestrichenen Blöcken sind nur die Zeilen geändert, die die gestrichenen Teile
  aufriefen oder nannten (Start, Schleifen, Entladen, Bilanz, ini). Reihenfolge der Patches im Start und beim
  Entladen unverändert. Keine Kennung (`g_…`, `k…`, Funktion) steht nur noch einmal im Code.
- Bau mit `bauen.ps1` (ohne `-Neu`): 0 Warnungen (/W4), Simulator-Test grün. Beispiel-ini aus einem Simulator-Lauf in
  leerem Ordner (enthält keinen entfernten Schalter), `treffer-tabelle.ini` dazu, `SHA256SUMS.txt` neu geschrieben.

### Bekannt
- `werkzeug\log-auswerten.py` ist unverändert: es wertet weiter die alten Logs in `messungen\` aus. Die Abschnitte
  „Liegen“ und „Brocken“ bleiben bei Logs ab v0.24.0 leer.
- `build\shvi\better-gore.ini` ist weiter eine alte Beispiel-ini (der Simulator schreibt sie nur, wenn sie fehlt).
- Die `.pdb`-Dateien in `releases\` enthalten Temp-Pfade des Linkers mit dem Windows-Benutzernamen
  (`C:\Users\<Name>\AppData\Local\Temp\lnk{…}.tmp`). Nicht geändert (alte Releases bleiben, wie sie sind).

## [0.23.0] - 15.12.2026

Einschuss-Effekt nur bei jedem 3.–4. Schuss: **eine Lese-Messung und (Kevins Entscheidung) der Fix F2** aus
recherche-einschuss.md. **Gebaut, NICHT installiert, NICHT im Spiel getestet.**

### Hinzugefügt
- **`einschuss_jeder_treffer=1`** (Standard 1, 0 = Original): 6 Bytes bei 0x141325143 `0F 85 4D 01 00 00`
  (`jne 0x141325296`) → `90 90 90 90 90 90`. Das Sprungziel ist nur das Funktions-Ende (dasselbe Ende wie bei „kein
  Effekt-Hash“ und „zu weit weg“); dahinter hängt nichts, was ein Start braucht. Durchfallen = der Weg „kein Eintrag
  in der Nähe“. Nach den NOPs liest nichts das Ergebnis der Prüfung (Flags: `test r12,r12`; eax: 0x14132515C bzw.
  Aufruf 0x14132521E). Der Historie-Eintrag wird weiter beim Start geschrieben (0x141325D89). Sicherungen wie
  `leiche_tragen_trotz_glied`: Signatur 22 Bytes genau 1 Treffer, Live-Bytes, kein gs:, gleiche Länge,
  WriteCodeStopped, Restore beim Entladen; offline vorher/nachher mit capstone dekodiert. Log
  `einschuss-jeder-treffer: an, stelle …+0x1325143, vorher 0F 85 4D 01 00 00, jetzt 90 90 90 90 90 90`.
  Quelle: recherche-einschuss.md „F2“; Sprung per NOP entfernen wie larp-gore-limit
  (https://github.com/Jose76Tron/larp-gore-limit/blob/main/src/gore_limit.cpp). Wahl der Stelle **[eigene Lösung]**.
  **Preis:** jeder Treffer jeder Waffe (auch NPCs) belegt einen der 512 Effekt-Plätze und Partikel aus den 5952; bei
  viel Dauerfeuer können andere Effekte ausfallen, fps können sinken.
- **`messung_einschuss=1`** (Standard 1, braucht `log=1`, nur Lesen, 1 Lauf je Sekunde, keine Höhle, kein Schreiben):
  - `einschuss-speicher: effekte=N/512 (hoechst M) emitter=N/1024 (hoechst M) emitter_art1=N/512 (hoechst M)
    partikel=N/5952 (hoechst M, wunsch W)` + Marken `EFFEKTE_VOLL` / `EMITTER_VOLL` / `PARTIKEL_GEKUERZT`.
    Gesetztes Bit = belegt (Vergabe 0x1407B8090 / 0x14017F570: erstes 0-Bit). Partikel = vergebene Plätze des fertigen
    Puffers, wie der Spiel-eigene Leser 0x1403A90E0; `wunsch` über 5952 = Emitter bekamen weniger als gewünscht.
  - `einschuss-historie: aktiv=N/256 neu=+K (einschuss-effekte: aktiv=A neu=+G doppelt_im_umkreis=D) uhr=…, juengste:
    hash=0x… alter=… s zeit=… s abstand_zum_spieler=… m info=0x… umkreis=… m | …` (bis 4 Einträge). Ein Block-Lesen von
    12 KiB aus `[0x147BBA960]`.
  - `einschuss-info hash=0x… zeit=… s umkreis=… m entfernung=… umkreis_ding=… m effekte=n (…)`: einmal nach dem Laden
    je Partikel-Info (Liste `[0x149E49600]`, Anzahl u16 `[0x149E49608]`, 16 Bytes je Eintrag), 16 Zeilen je Sekunde,
    am Ende `einschuss-infos: fertig …`.
  - `einschuss-schuesse: +N in 1.0 s, historie neu=+K (einschuss-effekte +G, aktiv A, doppelt_im_umkreis D), effekte
    +E (jetzt x/512), geschaetzt R einschuss-effekte je s, sperre=aus (patch)|original`. Schüsse = vorhandener
    Zähler aus `IS_PED_SHOOTING` (seit v0.2), kein neuer Native-Aufruf.
  - alle 60 s `bilanz-einschuss: …` (Höchstwerte, Sekunden mit vollem Speicher).
  - Alle Adressen im Mod über 6 Signaturen (je genau 1 Treffer, offline geprüft). Zeilen-Aufbau, `uhr`, Schätzung
    **[eigene Lösung]**.

### Bekannt
- Die Historie wird nur 1× je Sekunde abgetastet: `neu` ist eine Untergrenze. Exakt sind `zeit`, `aktiv` und
  `doppelt_im_umkreis` im Augenblick der Lesung.
- `brocken_partikel_s` bleibt im Code und in der Beispiel-ini 30.
- Bau mit `bauen.ps1`: 0 Warnungen (/W4), Simulator-Test grün. Beispiel-ini aus Simulator-Lauf in leerem Ordner,
  `treffer-tabelle.ini` dazu, `SHA256SUMS.txt` neu geschrieben. Der Simulator hat kein Spiel-Modul: Patch und Messung
  laufen dort nicht.

## [0.22.0] - 15.12.2026

Vierter Versuch, die Fleischbrocken länger liegen zu lassen – diesmal **eine Stelle, die misst und (per Schalter)
begrenzt**: dort, wo das Spiel die Lebenszeit in jeden neuen Partikel schreibt. Der wirkungslose Daten-Weg von
v0.21 (A1) ist im Standard aus. **Gebaut, NICHT installiert, NICHT im Spiel getestet.**

### Hinzugefügt
- **Sechste Code-Höhle an 0x144ADA46A** (`vmovss [rsi+0x98],xmm13`, 8 Bytes `C5 7A 11 AE 98 00 00 00` → `jmp` + 3
  `nop`; Vorschlag A2 aus recherche-brocken.md). xmm13 = Kehrwert der Lebenszeit in 1/s, **nach** Kurve und
  Evolution. Die Höhle (130 Bytes): ersetzter Befehl, Regel R = `[rbx+0x90]`, früher Ausstieg bei R == 0 oder
  `[R+0x411] != 1` (kein Modell-Partikel); sonst Zähler (`lock xadd`), Ring mit 32 Plätzen (Regel-Zeiger +
  Original-Kehrwert), und – wenn eingeschaltet – Kehrwert auf höchstens 1/Ziel (Lebenszeit mindestens Ziel, nie
  kürzer als Original; 0, negativ, unendlich, NaN bleiben). Ziel und Art-Maske liegen als Werte in der Höhlen-Seite.
  Quelle: recherche-brocken.md „Lesung 15.12. (3)“ + „(4)“ (capstone auf der exe); Höhlen-Technik = Höhlen seit
  v0.14 (AllocNear, WriteCodeStopped, Live-Bytes, Restore – alle im Spiel); `lock xadd` / `lock inc`: Intel SDM
  Band 2; Vergleich positiver floats über ihre Bits: IEEE 754. Aufbau, Ring, Grenz-Regel **[eigene Lösung]**.
- **`messung_partikel_start=1`** (Standard an, braucht `log=1`): höchstens 1 Zeile je Sekunde, nur bei neuen Starts:
  `partikel-start: +N modell-partikel (stichprobe S), lebenszeit original min=… max=… s, ohne_ende=… unklar=…
  (regeln: 0x…[schluessel 0x… modus N | gameobject=0|1]=n, …), begrenzt=+M, ziel=30 s`; alle 60 s
  `bilanz-partikel-start: hoehle=an modell_partikel=… begrenzt=… ziel_s=… nur_gameobject=… messung=… zeilen=…`.
  Der Mod liest je Bild nur den Zähler (1 Lesezugriff) und bei neuen Starts höchstens 32 Ring-Plätze.
- **`brocken_partikel_code=1`** (Standard an): die Höhle begrenzt mit dem Ziel aus `brocken_partikel_s`.
- **`brocken_partikel_nur_gameobject=0`**: 1 = nur Regeln mit ptxu_GameObject (Art-Bit 26) verlängern **[eigene
  Lösung]** – Rückweg, falls andere Modell-Partikel (z. B. Trümmer) störend lange bleiben.
- **`brocken_partikel_daten=0`**: 1 = der Daten-Weg von v0.21 (Lebens-Kurven beschreiben). Standard **aus**.

### Geändert
- **`brocken_partikel_s` Standard 30** (vorher 0) und jetzt gemeinsames Ziel für Code- und Daten-Weg; höchstens 120.
- A1 (Kurven beschreiben) läuft nur noch mit `brocken_partikel_daten=1`. Kevins ini-Wert `brocken_partikel_s=30`
  bleibt gültig. Grund: Lauf 15.12. – 40 Kurven standen auf 30–37,5 s (`geschrieben=40 fremd_geaendert=0 fehler=0`),
  die Brocken verschwanden wie vorher. Der Code bleibt drin. `messung_partikel_leben` unverändert.
- `leiche_tragen_trotz_glied` bleibt Standard 1 (im Spiel bestätigt).

### Nicht gebaut
- **Zähler „durch Alter gestorben“ gegen „anders entfernt“**: keine einzelne klare Stelle gefunden. Gelesen: zwei
  weitere Setzer des „tot“-Bits (`or word [P+0x8A],0x2008` bei 0x144AD2D7A und 0x1451D92D7) und fünf ungeklärte
  Byte-Formen; die Stelle, an der tote Partikel aus der Liste gehen, ist nicht gefunden. Nur beschrieben:
  recherche-brocken.md „Lesung 15.12. (4)“.

### Geprüft
- Bau mit `bauen.ps1` (ohne `-Neu`): 0 Warnungen (/W4), Simulator-Test grün. Beispiel-ini aus Simulator-Lauf in
  leerem Ordner, `treffer-tabelle.ini` dazu, `SHA256SUMS.txt` neu geschrieben. Der Simulator hat kein Spiel-Modul:
  **die Höhle selbst läuft dort nicht** (Zeile `FEHLER spiel-modul … nicht gefunden`, wie bei allen Höhlen).
- Offline gegen `game_scarlett_master.exe`: Signatur 1 Treffer (0x144ADA45A, Stelle +16), kein Byte 0x65, nichts
  RIP-relatives in den 8 Bytes, kein Sprung des Spiels in 0x144ADA46B–71 (alle rel32 der .text + alle Sprünge der
  Funktion). Register: rax / rdx / r8 und Flags frei (je Weg zuerst geschrieben), ecx bleibt unberührt.
- Höhlen-Bytes mit capstone zurückgelesen: 28 Befehle, 130 Bytes, alle fünf RIP-Ziele (Ziel 0xC0, Maske 0xC4,
  Zähler 0xC8 / 0xD0, Ring 0x100) und alle Sprünge stimmen; kein SSE-Legacy-Befehl, kein xmm/ymm außer dem
  ersetzten `vmovss`.
- **Die echten Höhlen-Bytes liefen auf der CPU** (Wegwerf-Programm im Temp-Ordner: derselbe Quelltext zwischen den
  Marken `<pstart-cave-emitter>`, ein MASM-Rahmen lädt alle Register, ymm0–15 und Flags mit Zufall und liest sie
  danach zurück) gegen ein Modell in C: 19 200 Läufe, 0 Abweichungen. Fälle: Kehrwert 0, 1 (denormal), 1/120,
  1/30 ± 1 Bit, 0,3193, 0,44, 100, 1e30, FLT_MAX, +inf, NaN (3 Formen), −0, −0,4, −inf; Ziel 30 / 120 / 1 s / aus;
  `r411` 0 / 1 / 2 / 3 / 255; Regel-Zeiger 0; Art-Maske 6 Muster × Schalter; Flags alle gesetzt / alle gelöscht.
  Geprüft je Lauf: `[P+0x98]`, Rest des Partikels, Regel, Emitter-Instanz, beide Zähler, Ring-Platz, Rest der
  Seite, alle Register außer rax / rdx / r8, alle ymm. **Das beweist die Bytes, nicht die Wirkung im Spiel.**

### Preis (Kevin entscheidet)
- Die Höhle läuft bei **jedem** neuen Partikel des Spiels (Rauch, Funken, Blut …): 4 Befehle mehr; für
  Modell-Partikel rund 20 Befehle und zwei `lock`-Befehle. Messbar sollte das nicht sein, gemessen ist es nicht.
- Mit `brocken_partikel_code=1` leben **alle** Modell-Partikel mindestens 30 s, nicht nur Gore (Rückweg:
  `brocken_partikel_nur_gameobject=1`, kleineres Ziel, oder `brocken_partikel_code=0`). Mehr lebende Partikel:
  5952 Plätze für alle Effekte, dazu die Grenze je Emitter – was bei vollem Speicher ausfällt, ist nicht gelesen.
  Ausblenden / Größen-Kurven laufen über das Alter und werden mitgestreckt [Vermutung].
- Rückweg ganz: `brocken_partikel_code=0` + `messung_partikel_start=0` = keine Stelle geändert; oder v0.21.0.

## [0.21.0] - 15.12.2026

Drei Teile: (A0) **Messung** der Partikel-Lebenszeit, (A1) **Daten-Änderung** dazu hinter einem Schalter (Standard
aus), (C) **Hochheben-Fix** als Schalter (ein Vergleichswert im Spielcode). Die zwei wirkungslosen Brocken-Wege und
die Mess-Höhlen fürs Hochheben sind im Standard aus. **Gebaut, NICHT installiert, NICHT im Spiel getestet.**

### Hinzugefügt
- **`messung_partikel_leben=1`** (A0, nur Lesen, braucht `log=1`): einmal 5 s nach dem Start und wieder, wenn ein
  Effekt-Paket kommt oder geht (Prüfung 1 × je Sekunde, 3 Lesezugriffe). Lauf in Zeitscheiben von höchstens 0,3 ms je
  Bild: Partikel-Regeln mit `ptxu_GameObject` (Kenn-Bit 26) → alle Emitter-Regeln → Ereignisse der Effekt-Regeln. Je
  Paar (Partikel-Regel, Emitter-Regel, Effekt-Regel) **eine** Zeile `partikel-leben regel_schluessel=… modus=… r411=…
  emitter=… kurve_kennung=… punkte=N p0_min=… p0_max=… geteilt_mit=N_anderen_effekten fremde_partikel_regeln=N
  effekt_regel=… evolution=0|1 gewaehlt=0|1`, dazu `partikel-leben-summe: …`. Falsche Kennung → `kurve unbekannt`;
  Anzahl 0 → `gemeinsame_vorgabe min=… max=…` (nur gelesen).
  Quelle: recherche-brocken.md „Lesung 15.12. (3)“; heute nachgelesen (capstone): Ereignis-Liste ist eine
  Zeiger-Liste mit erlaubten Null-Einträgen (0x140308CD0–D00), `[E+0x50]` / `[E+0x58]` / `[E+0x30]` (0x140308D10–41),
  Kurve Platz 2 und min / max (0x144AD9F6D–9C, 0x144ADA057). Lauf-Technik = Lauf von v0.19 (im Spiel gelaufen).
  Drei Phasen, Paket-Wächter, Zeilen-Format [eigene Lösung].
- **`brocken_partikel_s=0`** (A1, Standard **aus**; > 0 = Ziel in Sekunden, höchstens 120): je gewählter
  Emitter-Regel jeden Stützpunkt der Lebens-Kurve nur nach oben: min = max(min, Ziel), max = max(max, Ziel × 1,25).
  Original je Stützpunkt gemerkt; alle 5 s Nachprüfung (Spiel hat zurückgesetzt → wieder setzen; fremder Wert →
  Finger weg); beim Entladen zurück; Paket weg → vergessen, nichts schreiben. Vor jedem Schreiben: Paket-Platz noch
  belegt, Kurven-Zeiger, Kennung 0x9FC4652B, Anzahl gleich. **Nie** bei Anzahl 0 (gemeinsame Vorgabe).
  Quelle: Merken / Schreiben / Nachprüfen / Zurück = Daten-Weg v0.19 und Gore-Tabellen v0.2 (im Spiel).
  - `brocken_partikel_regeln=` Liste von `regel_schluessel` (Hex, Komma). Leer = alle Regeln mit `r411=1` **und**
    `modus=2` (belegt: nur dann wird der Partikel als Modell gezeichnet) [eigene Lösung].
  - `brocken_partikel_geteilt=0`: Emitter-Regel, die auch eine nicht gewählte Partikel-Regel benutzt, bleibt
    unverändert (Zähler `(geteilt)`). 1 = trotzdem setzen [eigene Lösung].
  - Log: `brocken-partikel: an, ziel … s, emitter gesetzt=N, stuetzpunkte=N, uebersprungen (vorgabe)=N, (geteilt)=N,
    (kurve unbekannt)=N, …`, je Emitter `brocken-partikel-emitter … p0 vorher min=… max=… -> …`, bzw.
    `brocken-partikel: aus …`; alle 60 s `bilanz-partikel-leben: …`.
- **`leiche_tragen_trotz_glied=1`** (C, Standard **an**): 4 Bytes bei 0x140D0DA98 (Vergleichswert von
  `test qword [Eintrag+0x28], imm32`, Befehl bleibt 8 Bytes). 1 = `B7 ED FF FF` → `00 00 00 00` (kein fehlendes Stück
  sperrt). 2 = → `27 C9 FF FF` (Unterarm / Unterschenkel = Stücke 4, 7, 10, 13 erlaubt; rumpfnahe Stücke 5, 8, 11, 14
  sperren weiter). 0 = Original. Signatur `48 F7 40 28 B7 ED FF FF BB 4C 00 00 00 0F 85` genau 1 Treffer, Live-Bytes
  geprüft, Schreiben mit angehaltenen Threads, zurück beim Entladen. Quelle: recherche-hochheben.md „Lesung 15.12.
  (3)“; 1-Wert-Patch gleicher Länge = Leichenfenster v0.1 / `explosion_ansatz` v0.14 (im Spiel); [eigene Lösung].
  Log: `leiche-tragen: an (modus 1|2), stelle …+0xD0DA98, vorher B7 ED FF FF, jetzt …` / `leiche-tragen: FEHLER … nichts
  geaendert` / `leiche-tragen: aus …`.
- Zeile `hochheben-leiche` trägt zusätzlich `verwalter_maske=0x… sperre_4C=ja|nein sperre_nach_patch=ja|nein`
  (`[Eintrag+0x28]` aus dem Verwalter, den der Mod schon liest; keine neue Stelle).

### Geändert
- **Standard 0:** `brocken_bleiben_s`, `brocken_bleiben_code` (15.12.: wirkungslos für Gore-Brocken, `gegenstaende=0`,
  siehe recherche-brocken.md) und `messung_hochheben_grund` (Mess-Höhlen v0.19 / v0.20). Der Code bleibt drin.
  `messung_hochheben` bleibt 1 (nur die billige Zeile je Leiche).
- Ring-Auswertung von v0.20 (`hochheben-ziel`, `hochheben-ring`): Rollen getauscht – Leiche = 5. Argument, Träger = r9.
- Die Adress-Suche des Paket-Wegs steht jetzt in einer Funktion für beide Läufe; je Bild arbeitet höchstens einer.

### Berichtigt (gegen die Lesung)
- Der Vergleichswert 0xFFFFEDB7 ist **~0x1248**, nicht ~0x1249 (capstone zeigt `-0x1249`; −x = ~x + 1). Frei sind
  also die Stücke 3, 6, 9, 12; **Bit 0 sperrt im Original mit**. Deshalb ist Modus 2 = `27 C9 FF FF` (Original ohne
  die Bits 4, 7, 10, 13) und nicht `26 C9 FF FF` / `20 49 00 00`. Ein `static_assert` im Quelltext hält die Rechnung.
  Warum eine Leiche ohne Kopf trotzdem tragbar ist, ist nicht gelesen ([Vermutung]: der Kopf setzt Bit 0 dieser Maske
  nicht) – `verwalter_maske` zeigt es.

### Nicht gebaut
- **Zähler „partikel-pool belegt=N von 5952“**: die Lesung belegt nur die Größe (`[0x146DCC388]` = 0x1740), keinen
  Belegt-Zähler. Ohne belegte Stelle keine Zeile (keine Vermutung als Messung).

### Geprüft
- Bau mit `bauen.ps1`: 0 Warnungen (/W4), Simulator-Test grün. Beispiel-ini aus Simulator-Lauf in leerem Ordner,
  `treffer-tabelle.ini` dazu, `SHA256SUMS.txt` neu geschrieben.
- Offline gegen `game_scarlett_master.exe`: Signatur des Hochheben-Patches 1 Treffer (0x140D0DA94), kein Byte 0x65;
  vorher / Modus 1 / Modus 2 mit capstone dekodiert: je `test qword [rax+0x28], imm` 8 Bytes, `mov ebx,0x4C`, `jne`.
- Der echte Quelltext zwischen den Marken `<life-walk>` lief als Wegwerf-Programm gegen nachgebaute Pakete: 7 Zeilen,
  Summen, Setzen 2 → 60 / 75, Vorgabe / geteilt / unbekannt übersprungen, Zurücksetzen durch das Spiel, fremder Wert,
  Filter, Paket weg, Entladen – alles grün. **Das beweist die Logik, nicht den Aufbau im laufenden Spiel.**

### Preis (Kevin entscheidet)
- `brocken_partikel_s`: mehr lebende Partikel (5952 Plätze für **alle** Effekte, dazu eine Grenze je Emitter – was
  bei vollem Speicher ausfällt, ist nicht gelesen); Ausblenden / Größen-Kurven laufen über das Alter und werden
  mitgestreckt [Vermutung]; ohne Liste trifft es alle Modell-Partikel mit `ptxu_GameObject`, nicht nur Gore; wirkt
  nicht bei Anzahl 0 oder wenn eine Evolution den Wert ersetzt. Rückweg: `brocken_partikel_s=0`.
- `leiche_tragen_trotz_glied`: gilt für **alle** Interaktionen, die diese Prüfung benutzen (7 Aufrufer von
  0x140D0D810), nicht nur fürs Tragen; die Trage-Animation ohne die Knochen ist ungelesen (verdrehte Stümpfe, Griff
  ins Leere möglich); danach können Nachbar-Zweige (0x4B, 0x4D) oder die Trage-Prüfung selbst ablehnen. Rückweg: `=0`.

## [0.20.0] - 15.12.2026

Zwei Teile: (A) **Messung, kein Fix** – wer wird beim Hochheben geprüft und welche Trage-Art wählt das Spiel für eine
Leiche; (B) **Code-Weg** für `brocken_bleiben_s`: jeder Gegenstand aus einem Partikel-Effekt lebt mindestens die
Ziel-Zeit. **Gebaut, NICHT installiert, NICHT im Spiel getestet.**

### Hinzugefügt
- **`brocken_bleiben_code=1`** (gilt bei `brocken_bleiben_s` > 0, mit und ohne `log`): fünfte Code-Höhle an
  0x1433571A5 (7 Bytes `44 8B 87 84 00 00 00` = `mov r8d,[rdi+0x84]` → `jmp` + 2 `nop`). Die Höhle führt den Befehl
  aus, zählt den Gegenstand, merkt die Original-Zeit und setzt r8d = max(Original, Ziel in ms). Nichts lebt kürzer
  als im Original. Quelle: recherche-brocken.md „Lesung 15.12. (2)“ (Kandidat 3b, nur verlängern); Höhlen-Technik =
  die Höhlen von v0.14 / v0.16.1 / v0.17 / v0.19; Zusammenbau [eigene Lösung].
- Log dazu: `brocken-bleiben: an, ziel 60 s, weg=code, stelle …`; alle 60 s
  `bilanz-brocken-bleiben: weg=code hoehle=an gegenstaende=N (+n) verlaengert=M (+m) letzte_original_ms=… ziel_ms=…`.
  Abweichung beim Start: `brocken-bleiben: FEHLER weg=code …`, dann wird **nichts** geändert.
- **Messung Hochheben, zweite Stufe** (weiter `messung_hochheben_grund=1`, braucht `log=1`, **nur Merken**): die
  Prüf-Stelle 0x141B47A00 merkt Ziel, Träger und Aufrufer der letzten 32 Prüfungen; neue dritte Stelle 0x140A34F96
  (7 Bytes `44 8B 07 48 8B 4E 08` → `jmp` + 2 `nop`) merkt Figur und gewählte Trage-Art (Ring von 16). Zeilen:
  `hochheben-ziel: an (nur merken) …`, je Leiche in 4 m bei Änderung
  `hochheben-ziel: leiche id=… fehlende_teile=… pruefung_lief=ja|nein … aufrufer=… trage_art=0x…|keine_probe …`,
  `hochheben-ring: neuer aufrufer der pruefung …`, alle 60 s `bilanz-hochheben-ziel: …`.
  Quelle: recherche-hochheben.md „Lesung 15.12. (2)“; `push m64` / `pop m64` ohne Flag und Register = Intel SDM;
  Ring als geschlossene Liste [eigene Lösung].

### Geändert
- Zeile `brocken-bleiben: an, ziel … s` des Daten-Wegs trägt jetzt `weg=daten`; `unplausibel=` heißt
  `modus2_oder_unplausibel=`. Zeile `brocken-bleiben-verhalten` sagt bei Modus 2: „kein spawn-aufruf in der exe, kein
  gegenstand; min/max werden nicht gelesen“.
- Start-Zeile `gestartet (…)` nennt `brocken_bleiben_code`.

### Nicht gebaut
- **`leiche_tragen_trotz_glied`**: die Entscheidungsstelle ist nicht eindeutig (Lauf v0.19.0: kein Grund gezählt, die
  Prüfung lief für die Leiche ohne Unterschenkel fast nicht mehr). Eine Vermutung wird nicht als Fix eingebaut.

### Geprüft
- Bau mit `bauen.ps1`: 0 Warnungen (/W4), Simulator-Test grün.
- Offline gegen `game_scarlett_master.exe` (Build 1794606036): beide neuen Signaturen je 1 Treffer, kein Byte 0x65,
  nichts RIP-relatives in den ersetzten Bytes, kein Sprung des Spiels in die Bytes hinter dem ersten.
- Die echten Höhlen-Bytes liefen auf der CPU (Wegwerf-Programm, gleicher Quelltext zwischen den Marken
  `stay-cave-emitter` / `why-cave-emitter`): Brocken-Höhle 10 Werte (0 … 0xFFFFFFFF) mit beiden Zählern, Ring der
  Prüfungen 70 Läufe, Ring der Trage-Art 40 Läufe – 0 Abweichungen; mit capstone zurückgelesen.

### Preis (Kevin entscheidet)
- `brocken_bleiben_code`: gilt für **alle** Gegenstände aus Partikel-Effekten (Modus 0 und 1), nicht nur Gore; mehr
  liegende Gegenstände = mehr Last; **keine Obergrenze der Anzahl**. Ob die Gore-Brocken überhaupt solche Gegenstände
  sind (oder reine Partikel, Modus 2), ist **nicht belegt** – das zeigt der Zähler. Rückweg: `brocken_bleiben_code=0`
  oder `brocken_bleiben_s=0`.
- Messung Hochheben: eine dritte geänderte Stelle im Spielcode, je Prüfung ein paar Befehle mehr (rund 47 Prüfungen je
  Sekunde). Rückweg: `messung_hochheben_grund=0`.

## [0.19.0] - 15.12.2026

Zwei Teile: (A) **Messung, kein Fix** – welcher Ablehn-Grund entsteht, wenn eine Leiche ohne Arm / Bein nicht
hochgehoben werden kann; (B) **erster Versuch**, dass Fleischbrocken und Knochen länger liegen bleiben
(`brocken_bleiben_s`). **Gebaut, NICHT installiert, NICHT im Spiel getestet.**

### Hinzugefügt
- **`messung_hochheben_grund=1`** (braucht `log=1`): vierte Code-Höhle, **nur Zählen**, an zwei Stellen:
  Grund-Schreiber 0x145ED2150 (5 Bytes `48 85 D2 74 5B` → `jmp`) mit Tabelle Zähler[Grund 0..255], und Trage-Prüfung
  0x141B47A00 (8 Bytes `4C 8B A4 24 B8 00 00 00` → `jmp` + 3 `nop`) mit einem Zähler „Prüfung lief“. Danach laufen die
  ersetzten Befehle unverändert, Rücksprung hinter die Stelle. Am Ablauf des Spiels ändert sich nichts.
  Quelle: recherche-hochheben.md „Lesung 15.12.“; Höhlen-Technik = die drei Höhlen von v0.14 / v0.16.1 / v0.17 (im
  Spiel bestätigt); Ablage von rax / rdx im Home Space der Funktion = x64-Aufrufregel von Microsoft; Aufbau der Höhle
  [eigene Lösung].
- Log dazu: `hochheben-grund: an (nur zaehlen) …`; höchstens 1× je Sekunde und nur bei neuen Zählern
  `hochheben-grund: 0x70=+3 0x14=+1 pruefung=+12 leichen_4m: glied_fehlt=1 ohne_fehlendes_glied=0 unbekannt=0`
  (ohne Grund: `kein_grund`; ohne Leiche in 4 m gesammelt alle 10 s); alle 60 s `bilanz-hochheben-grund: …`.
  Abweichung beim Start: `hochheben-grund: FEHLER …`, dann wird **nichts** geändert.
- `hochheben-leiche` hat zwei neue Felder: `C10=0x.. c10_bit3=ja|nein` (byte `[C+0x10]`; Bit 3 lässt den Filter
  0x140AC8650 Trage-Einträge verwerfen – in v0.18 nicht gemessen).
- **`brocken_bleiben_s=60`** (0 = aus = Original, höchstens 600; wirkt mit und ohne `log`): Kandidat 2 aus
  recherche-brocken.md als Daten-Änderung. Jedes Partikel-Verhalten `ptxu_GameObject` mit **Modus 1** bekommt min / max
  der Lebensdauer (`[B+0x50]` / `[B+0x54]`, Sekunden) mindestens auf den ini-Wert; nie kleiner als vorher. Original wird
  gemerkt, alle 5 s nachgeprüft (neu geladene Pakete, zurückgesetzte Werte), beim Entladen zurückgeschrieben.
  **Ohne Speicher-Suchlauf:** der Mod geht den Weg des Spiels (Paket-Tabelle → Partikel-Regeln → Verhalten,
  recherche-brocken.md „Lesung 15.12. – direkter Weg“), höchstens 0,3 ms je Bild, solange ein Lauf dauert
  [eigene Lösung aus belegten Bausteinen; Merken / Schreiben / Zurückschreiben wie `Keep` seit v0.2].
- Log dazu: `brocken-bleiben: bereit, …`; je Verhalten einmal `brocken-bleiben-verhalten adr=… modus=… min=… max=… ->
  gesetzt | unveraendert (…)`; nach dem ersten Lauf und bei jeder Änderung `brocken-bleiben: an, ziel 60 s, verhalten
  gesetzt=N (vorher min/max a..b s), modus0=… …`; alle 60 s (nur mit `log=1`) `bilanz-brocken-bleiben: …`.
  Fehlt ein Baustein: `brocken-bleiben: FEHLER …`, dann wird nichts geschrieben.

### Geändert
- Eingebaute Standard-Tabelle (`kHitDefaultIni`, gilt nur, wenn `treffer-tabelle.ini` fehlt oder unlesbar ist) auf die
  Zahlen der aktuellen Datei gebracht: kopf 40, pistole 33, pistole_schwer 50, revolver 43, mp 33, sturmgewehr 67,
  dmr 117, schrot 84, schrot_zweitmunition 84, mg 83.
- Die vtable-Suche für `ptxu_GameObject` (seit v0.16.2) steht jetzt in einer eigenen Funktion; `messung_brocken` und
  `brocken_bleiben_s` benutzen dieselbe.
- Startzeile `gestartet (…)` nennt die zwei neuen Schalter.

### Preis
- `brocken_bleiben_s`: **alle** Effekte, die Gegenstände auf diese Art in die Welt legen, behalten sie länger – nicht
  nur Gore. Mehr liegende Gegenstände = mehr Last. **Keine Obergrenze der Anzahl** (die Pool-Grenze des Spiels ist
  nicht gelesen). Wirkt nicht bei Modus 0 und nicht bei Brocken, die reine Partikel sind. Die Arbeit selbst: 0,3 ms je
  Bild während eines Laufs, dann 5 s Pause; mit `log=0` wacht der Mod dafür jedes Bild auf (wie schon mit
  `staerke_tasten=1`). Zwischen letzter Prüfung und Schreiben kann ein anderer Thread das Paket entladen (Lücke von
  wenigen Mikrosekunden; die vtable wird direkt vor jedem Schreiben neu gelesen).
- `messung_hochheben_grund`: zwei geänderte Stellen im Spielcode; je Aufruf rund 12 Befehle mehr. Die Zähler sind nicht
  gesperrt – schreiben zwei Threads im selben Moment, kann eine Zählung fehlen. Ein Grund über 0xFF zählt unter seinem
  unteren Byte. Der Grund-Schreiber wird auch von anderen Prüfungen benutzt; die Zeile zeigt alle.
- Rückweg: `brocken_bleiben_s=0`, `messung_hochheben_grund=0`, oder v0.18.0 aus `releases\`.

### Geprüft
- Signaturen gegen die exe (Build 1794606036): alle sechs neuen je genau 1 Treffer, kein Byte 65 (Grund-Schreiber
  0x145ED2150, Prüfung 0x141B479F0, Paket-Tabelle 0x142983BD0, Masken 0x1455B39D9, Regel-Schleife 0x1409CA8E2,
  Paket-Schleife 0x1418C7F87).
- Höhlen-Stellen: kein RIP-relativer Teil in den ersetzten Bytes (das rel8-`je` wird als rel32 nachgebaut); kein
  rel32-Sprung der .text und kein rel8-Sprung der beiden Funktionen zielt auf 0x145ED2151–54 oder 0x141B47A01–07; kein
  bedingter Sprung auf den Funktionsanfang; alle neun Aufrufer des Schreibers reservieren ≥ 0x20 Bytes und greifen
  selbst nicht auf `[rsp..rsp+0x1F]` zu.
- Höhle (58 + 32 Bytes, 13 + 5 Befehle) mit capstone zurückdisassembliert: kein `call` / `push` / `pop` / `ret`, kein
  Präfix 65; Zählen mit `mov` / `lea` / `mov` (kein Flag berührt).
- Lauf der echten Höhlen-Bytes auf der CPU in einem Testrahmen **[eigene Lösung, Wegwerf-Werkzeug, nicht im
  Mod-Ordner]**: 3 000 000 Fälle (je 1 500 000 pro Teil, davon 374 694 mit rdx = 0) gegen ein getrennt geschriebenes
  Modell, 0 Abweichungen; alle Register, Flags (ohne AF, das `test` offen lässt), 0x400 Stack-Plätze, alle 256 Zähler
  und der Prüf-Zähler gleich. Drei Gegenproben mit absichtlich falschen Bytes wurden erkannt.
- Bau mit `vorlagen\bauen.ps1`: 0 Fehler, 0 Warnungen (/W4), Simulator-Test bestanden. Beispiel-ini aus einem
  Simulator-Lauf in leerem Ordner (enthält die neuen Schalter), `SHA256SUMS.txt` danach neu geschrieben.
- **Nicht geprüft (nur im Spiel möglich):** Live-Bytes der zwei Stellen unter dem Emulator; ob der direkte Weg im
  laufenden Spiel Verhalten findet; ob die Brocken-Effekte Modus 1 haben; ob 60 s sichtbar wirken.

## [0.18.0] - 15.12.2026

Stärke-Tasten mit Anzeige (Kevin: „ein F-Tasten-Schalter, der für alle Waffen die Wahrscheinlichkeit für kaputte
Körperteile erhöht oder senkt, mit Anzeige, wie viele Schüsse jede Waffe braucht“) und die Lese-Messung
`messung_hochheben`. **Gebaut, NICHT installiert, NICHT im Spiel getestet.** Kein neuer Patch am Spielcode, keine neue
Höhle, keine neue feste Adresse.

### Hinzugefügt
- **Globale Stärke in Stufen** 25 / 50 / 75 / 100 / 150 / 200 / 300 / 400 %. Die Stufe multipliziert die Wucht jeder
  Gruppe mit Zahl aus `treffer-tabelle.ini` (gerundet, mindestens 1 Punkt); Grenzen, Schwellen und die Gruppen
  `unveraendert` bleiben. Ein Wechsel ruft einmal `ApplyGoreFactors` auf – dieselbe Funktion wie beim Start (Schreibweg
  seit v0.5 im Spiel bestätigt). Die Original-Werte für das Entladen bleiben die des Spiels (`Keep` merkt sich nur den
  neuen eigenen Wert). [eigene Lösung] aus belegten Bausteinen, Quellen im Kopf von `better_gore.cpp`,
  „Strength keys v0.18“.
- **Zwei Tasten**, Standard **F3 = stärker, F2 = schwächer** (`taste_staerker=`, `taste_schwaecher=`, F1–F12, 0/leer =
  aus). Erster Druck zeigt nur die Anzeige, weitere Drücke ändern die Stufe; die Anzeige bleibt 6 s nach dem letzten
  Druck. Nur wenn das Spielfenster vorn ist. Tasten kommen über `keyboard_register` des ScriptHook, so wie beim
  Ultimate Trainer (`plugin_main.cpp:48`, `input.cpp:362-367, 493-515, 319-325`).
- **Anzeige** rechts oben (unter der Ecke): Titel „Better Gore – Stärke 150 %“, Tasten-Hinweis, Tabelle je
  Waffen-Gruppe mit Kopf / Hand / Fuß / Unterschenkel / Oberschenkel = Schüsse aus der Nähe, gerechnet mit dem Wert, der
  nach dem Schreiben wirklich in der Tabelle steht (× Ereignisse je Schuss bei Schrot). Die Gruppe der Waffe in der Hand
  ist hervorgehoben. Unten die acht Stufen, die aktuelle markiert. Gezeichnet mit `UI_DRAW_RECT` / `UI_DRAW_TEXT` über
  `shvi::ui::Submit` + `shvi::vi::EngineBackend`, wie das Trainer-Menü (`menu.cpp:176-198, 1066`; SDK `vi_ui.hpp:37-45`).
- **Stufe bleibt nach Neustart**: `<Spiel>\shvi\better-gore-staerke.txt` (eine Zahl). Fehlt oder unlesbar = 100 %.
- `staerke_tasten=1|0` (better-gore.ini). 0 = Funktion aus, Stärke fest 100 %, Datei wird nicht gelesen.
- Log: `staerke-selbsttest: ok`, `staerke: an, stufe=…`, `staerke-wechsel: A% -> B% (tabellen neu gesetzt=N)`, je Gruppe
  `staerke-zeile …` (nach dem Start und nach jedem Wechsel), zweite Zeile `bilanz-treffer: staerke=… staerke_wechsel=N
  anzeige_gezeigt=N`; `treffer-tabelle-zeile` endet jetzt auf `staerke=N%`. Fehler: `staerke: FEHLER …`.
- **`messung_hochheben=1`** (nur Lesen, braucht `log=1`): für tote Figuren im Umkreis von 4 m, höchstens ein Lauf je
  Sekunde und 8 Leichen je Lauf, **ohne Tastendruck**, eine Zeile `hochheben-leiche …` beim ersten Sehen und bei jeder
  Änderung: fehlende Teile (D+0x180), C+0x14 / C+0x3C / C+0x41, daraus grund1E / grund1F / grund22, Trageflag Bit 3 und
  Bit 6, carriable. Bit-Lage am 15.12. noch einmal gegen die exe gelesen (0x141B47D0F–0x141B47D32, 0x1453D8250): stimmt
  mit `recherche-hochheben.md` Punkt 5. Kein Hook, kein Fix. Zähler: `bilanz-hochheben: …`.
- Simulator-Test: prüft jetzt auch `staerke-selbsttest: ok` (Schüsse je Körperteil für Pistole und Schrot bei
  25/50/100/400 %, gegen von Hand gerechnete Zahlen).

### Geändert
- `Keep()` merkt sich beim erneuten Schreiben einer bekannten Stelle den neuen eigenen Wert (vorher nur beim ersten
  Schreiben). Nötig, damit das Entladen nach einem Stufen-Wechsel die Spiel-Werte zurückschreibt.
- Tabellen der Treffer-Tabelle werden auch dann geschrieben, wenn der Zielwert gleich dem Spiel-Wert ist (sonst bliebe
  nach einem Wechsel der Wert der vorigen Stufe stehen).
- Ohne `log=1` wacht der Skript-Faden bei `staerke_tasten=1` jedes Bild auf (Tasten, Anzeige); alles andere läuft im
  alten Takt (100 ms / 1 s).

### Preis
- Je Tastendruck mit Wechsel ein Tabellen-Lauf (laut Quelltext rund 1 ms, nicht neu gemessen) und ein kleiner
  Datei-Schreibvorgang. Im Leerlauf je Bild zwei atomare Lesezugriffe. Solange die Anzeige sichtbar ist: rund 90
  Zeichen-Aufrufe je Bild und alle 250 ms eine Waffen-Abfrage.
- F2 und F3 gehen weiter auch an das Spiel (der Mod schluckt sie nicht). Im Emulator-Quelltext und in `bindings.ini`
  sind beide frei; was das Spiel selbst mit F2/F3 macht, ist nicht im Spiel belegt.
- Die Anzeige rechnet Glieder mit der Spiel-Schwelle 100 als Untergrenze und den Kopf mit `[grenzen] kopf` (wenn
  `kopf_schwelle=1`). Sie zeigt gerechnete Schüsse, keine gemessenen.
- Rückweg: `staerke_tasten=0` (oder `better-gore-staerke.txt` löschen = 100 %); `messung_hochheben=0`.

## [0.17.1] - 15.12.2026

Kopf eigene Zahl (Kevin: „Sturmgewehr ein Kopfschuss, realistisch, Anzahl nicht mehr hoch“).

### Hinzugefügt
- `kopf_schwelle=1` (better-gore.ini): senkt die Kopf-Schwelle des Spiels (int32 0x1477B1670, 100) auf `[grenzen] kopf`
  der `treffer-tabelle.ini` (40). Gleicher Baustein wie `treffer_schwelle` (Wächter abwarten, nur senken, beim Entladen
  zurück). Quelle: `recherche-treffer.md`, Frage 5, Weg „fest nach Zahl“. [eigene Lösung]

### Geändert
- `treffer-tabelle.ini`: Kugelwaffen ×3,33 (pistole 33, pistole_schwer 50, revolver 43, mp 33, sturmgewehr 67, dmr 117,
  mg 83), schrot und schrot_zweitmunition 84, kopf 40.

### Preis
- Die Kopf-Schwelle gilt für alle Waffen und Figuren (auch die Spielfigur, auch Zähler 5). Nicht im Spiel belegt, Stand Bau.
- Rückweg: `kopf_schwelle=0`.

## [0.17.0] - 15.12.2026

Trefferzahl je Waffe und Körperteil (Kevins Tabelle, `treffer-tabelle.md` / `treffer-tabelle.ini`). Ein Schalter:
`treffer_tabelle=1` (Standard an), `0` = exakt wie v0.16.2. Quellen: recherche-treffer.md („17. Lesung“),
recherche-explosion.md. **Gebaut, NICHT installiert, NICHT im Spiel getestet** – der Simulator kann weder die Höhle
noch das Schreiben der Tabellen noch die Schwelle ausführen.
Am selben Tag vor dem ersten Einspielen nachgebessert: Treffer-Liste in der Höhle (Nahkampf und fremde Waffen
unverändert), MG als Kugelwaffe mit 25 Punkten, Glieder-Schwelle standardmäßig nicht mehr gesenkt.

### Hinzugefügt

- **Punkte je Treffer aus `treffer-tabelle.ini`** (liegt neben `better-gore.ini`; fehlt die Datei oder hat sie einen
  Lesefehler, gelten die eingebauten Standardwerte = dieselben Zahlen). Geschrieben wird über den vorhandenen Weg
  `ApplyGoreFactors` / Keep / Restore (seit v0.5 im Spiel bestätigt). Die Entfernungsstufen behalten ihr Verhältnis
  zur ersten Stufe. Schrot: gewünschte Punkte je Schuss ÷ `schrot_ereignisse_je_schuss` (6, gemessen 15.12.),
  aufgerundet. Nicht angefasst: Explosiv-Tabellen (jede Tabelle, die eine Waffe mit Schadensart 7 benutzt), Nahkampf,
  6FECAF45, und alles, was die Wege von v0.14 / v0.16.1 setzen. Start-Zeilen: `treffer-tabelle-datei: …`,
  `treffer-grenzen: …`, je Tabelle `treffer-tabelle-zeile …`, einmal `treffer-tabelle: an, N tabellen gesetzt (…),
  M waffen-varianten …`.
- **Maschinengewehre als normale Kugelwaffe** (Tabelle 0335A6FD, nur AdB M350 und Goodwin LMG 6, Schadensart 4, mit
  keiner Explosiv-Waffe geteilt): Gruppe `mg = 25` in `treffer-tabelle.ini` (Vorschlag aus treffer-tabelle.md,
  Entscheidung 1; Kevin kann ändern). Die Tabelle bekommt 25/13/13 statt 800/800/800 und zählt nicht mehr zur
  Explosions-Klasse des Mods: kein `gore_explosion`-Faktor, keine `explosion_reichweite`, keine `explosion_chance` –
  Grenzen und Chancen ihrer Stufen sind wieder die des Spiels (5/30/70 m, 1,0/0,3/0,1). Zeile im Log:
  `treffer-tabelle-zeile tabelle=0335A6FD … als_kugelwaffe=1`. `mg = unveraendert` (oder `mg = 0`) = wie v0.16.2:
  Tabelle bleibt bei 800, die Höhle lässt MG-Treffer unverändert durch.
- **Dritte Code-Höhle** an 0x1426D8BD1 (8 Byte `48 8D 8C 24 E0 00 00 00` = `lea rcx,[rsp+0xE0]`, Rücksprung
  0x1426D8BD9), der Sammelpunkt hinter der Waffenklassen-Kürzung. Sie entscheidet nur, wenn alles zutrifft:
  Kürzungs-Maske 0xFFFFFFFFFFFF924F (keine Explosions-Klasse), keine der drei Aufprall-Waffen des Fahrzeug-Wurfs,
  **Waffe und Variante stehen in der Treffer-Liste**, nicht die Spielfigur. Je Glied: Zähler ≥ Grenze des getroffenen
  Stücks → dieses Stück und alles darunter ab; Zähler ≥ `bruch_bei` × Grenze → Bruch-Stück (`treffer_bruch_stufe=1`);
  darunter werden die Stück-Bits des Glieds gestrichen.
  Bausteine: Sprung/Höhle/`AllocNear`/`WriteCodeStopped`/Restore wie v0.14 und v0.16.1 (im Spiel bestätigt);
  Zähler C+0x118+4·i, Stück-Nummern und Bruch-Stücke 0xF+2i / 0x10+2i aus recherche-treffer.md und der Höhle v0.16.1;
  Waffen-Test `[E+0x7C]` wie im Spiel bei 0x1426E0055.
  **[eigene Lösung]** ist die Entscheidungslogik selbst (Grenze je Stück, „rumpfnächstes gesetztes Stück = getroffen“,
  Stück + alles darunter): dafür gibt es keine fertige Vorlage, weil das Spiel nur „Hand/Fuß oder nichts“ kennt.
  Start-Zeile: `treffer-hoehle: an, <modul>+0x26D8BD1 … nur waffen der treffer-liste … vorher <bytes> gelesen <bytes>`.
- **Treffer-Liste in der Höhle** (Nachbesserung vor dem ersten Einspielen): die Höhle entscheidet nur für
  Waffen-Varianten, deren Gore-Tabelle der Mod wirklich gesetzt hat. Alles andere – Nahkampf (BC77FF03), 6FECAF45,
  Tabellen mit `unveraendert`, unbekannte Waffen – läuft mit der Kürzung des Spiels unverändert durch, wie v0.16.2.
  Schlüssel = Varianten-Hash `[E+0x78]` und Waffen-Hash `[E+0x7C]`, genau die zwei Werte, mit denen das Spiel selbst
  die Variante sucht (0x1426D871E → 0x1452F7100 → 0x140540CA0, Vergleich mit Variante+0x20; Variante 0 = erste
  Variante). Der Mod füllt die Liste aus demselben Waffen-Speicher, den er seit v0.5 liest, erst nachdem die Tabellen
  gesetzt sind; bis dahin läuft jede Waffe unverändert durch. Die Liste wächst nur (Eintrag zuerst, Anzahl danach).
  **[eigene Lösung]**: die Vergleichs-Schleife in der Höhle (höchstens 240 Einträge) – eine fertige Vorlage gibt es
  nicht; sie besteht aus sieben einfachen Befehlen und ist wie der Rest geprüft. Zeile:
  `treffer-liste: N eintraege in der hoehle …`.
- **Glieder-Schwelle des Spiels** (int32 bei 0x1477B1678, Wert 100, ein Leser 0x1426D87BC, ein Schreiber = Einmal-Init
  0x1426D9D28): der Schalter `treffer_schwelle=auto` kann sie auf die kleinste Grenze der Tabelle (40) senken, wartet
  dafür auf den Wächter des Spiels (0x1477B167C), senkt nur, stellt beim Entladen zurück. **Standard ist `0` = nicht
  anfassen** (Grund unter „Kopf und Schwelle“). **[eigene Lösung]**: das Warten auf den Wächter.
- Zähler in der neuen Zeile `bilanz-treffer: hoehle=… kuerzung_durchlauf=… kuerzung_offen=… bruch_stufe=…
  unter_grenze=… kuerzung_spieler=… kuerzung_ohne_zaehler=… durchgelassen_fremd=… liste=… tabellen_gesetzt=…
  schwelle_gesetzt=… (schwellen)`. Eigene Zeile, weil `bilanz` an der Längen-Grenze des Logs ist.
- ini-Schalter `treffer_tabelle`, `treffer_bruch_stufe`, `treffer_schwelle` (je mit Was / Preis / Rückweg in der ini).
- `werkzeug\log-auswerten.py`: Abschnitt „v0.17.0“ (Start-Zeilen, Ja/Nein-Prüftabelle, gesetzte Tabellen, Verlauf von
  `bilanz-treffer`, Treffer gegen die Grenzen mit Stück-Namen).

### Geändert

- Standardwerte (auch in der Release-ini): `tabellen_log=0`, `messung_liegen=0`, `messung_brocken=0` (vorher 1);
  `messung_treffer=1` bleibt.
- `treffer-tabelle.ini`: `mg = 25` (vorher `unveraendert`); `schrot_ereignisse_je_schuss = 6` (vorher 1; gemessen
  15.12.: ein Schuss aus der Nähe = +120 = 6 × 20 im selben Bild), neu `schrot_zweitmunition_ereignisse_je_schuss = 1`
  **[Annahme, nicht gemessen]**. Eine Gruppe darf jetzt auch `0` heißen (= `unveraendert`).
- Reihenfolge beim Start: die neue Höhle kommt zuletzt hinein und beim Entladen zuerst heraus, weil die Signaturen der
  Höhlen v0.14 / v0.16.1 ihre 8 Bytes mit abdecken.

### Kopf und Schwelle (was sich gegenüber v0.16.2 ändert und was nicht)

- Die **Kopf-Schwelle** (0x1477B1670) fasst der Mod nie an. Die Kopf-Zähler (Index 5 und 6) werden nur mit ihr
  verglichen (`cmp ebx,2 ; cmovb rdx,rcx` bei 0x1426D87C3), nie mit der Glieder-Schwelle.
- Die **Glieder-Schwelle** gilt für die Zähler 0–4 (Arme, Beine, Rumpf) und für jede Waffe. „Zähler ≥ Schwelle“ macht
  den Wurf sicher, und ein gewonnener Wurf kann über den Block 0x1426D89D2 den Kopf-Weg 0x1426E0180 auslösen (setzt
  Stück 0), auch bei einem Treffer an Rumpf oder Glied. Mit 40 statt 100 wäre das früher möglich, und Nahkampf hätte
  an einem Glied mit 40–99 Punkten einen sicheren Wurf. Deshalb ist `treffer_schwelle=0` der Standard: **die Schwelle
  bleibt 100, hier ändert sich nichts.**
- Preis davon: Pistolen, MPs, Sturmgewehre und DMR haben in ihrer Tabelle die Chance 0. Bei ihnen passiert unter 100
  Punkten nichts. Stufen unter 100 fallen deshalb auf 100: Hand ab bei 100 statt 80 (ohne Bruch davor), Fuß ohne
  Bruch-Stufe, Bruch an Unterarm (70) und Oberarm (90) erst bei 100. Alle Grenzen ab 100 gelten genau. Waffen mit
  Chance (Schrot 0,1; Revolver 0,2; Scharfschützen und MG 1,0 aus der Nähe) können die Stufen darunter erreichen.
- **Was sich am Kopf trotzdem ändert:** die Punkte je Treffer gelten je Tabelle, nicht je Körperteil. Eine gesetzte
  Tabelle bringt auch den Kopf-Zähler anders schnell an seine 100 (aus der Nähe gerechnet): 9-mm-Pistole 10 statt 8
  Treffer, .50 7 statt 3, Revolver 8 statt 4, MP 10 statt 20, DMR 3 statt 5, Schrot 2 Schüsse statt 1, Zweitmunition
  2 statt 5, MG 4 statt 1; Sturmgewehr, Scharfschütze, Anti-Material gleich. Das lässt sich über Daten nicht trennen.
  Exakt wie v0.16.2 ginge nur mit einer vierten Höhle an der Zähler-Addition (0x1426D8750) – nicht gebaut, Kevin
  entscheidet. Hinweis aus der Messung: ein Kopf-Zähler von 112 hat den Kopf einer Leiche nicht abgetrennt; was die
  100 am Kopf sichtbar bewirkt, ist offen. Dasselbe gilt für den Rumpf-Zähler.

### Folgen, die man kennen muss (Preis)

- Bei Schusswaffen mit gesetzter Tabelle gehen Hand und Fuß nicht mehr per Zufall beim ersten Treffer ab, sondern
  erst bei ihrer Grenze.
- Nahkampf und alle Waffen außerhalb der Liste: in der Höhle unverändert (Zähler `durchgelassen_fremd`). Sie lesen
  aber dieselben Glied-Zähler wie bisher – wer ein Bein erst mit der Pistole auf über 100 Punkte bringt und dann
  zuschlägt, hat wie in v0.16.2 einen sicheren Wurf.
- Eine Waffe mit zwei Varianten (z. B. Girardi ES9: Tabelle 8193A7EC und 6FECAF45) wird je Variante behandelt: die
  Variante ohne gesetzte Tabelle läuft unverändert durch.
- Schrot: 50 ÷ 6 aufgerundet = 9 je Kugel-Ereignis = 54 je Schuss aus der Nähe (statt 50); treffen weniger Kugeln,
  zählt der Schuss entsprechend weniger.
- MG mit 25: Unterschenkel Bruch nach 4, ab nach 8 Treffern aus der Nähe; über 5 m zählt ein Treffer 13.
- Der Bruch wird bei jedem weiteren Treffer neu gesetzt, bis das Glied ab ist. Alle Waffen zählen in denselben Zähler
  je Glied; der Zähler gilt für das ganze Glied, nicht je Stück.
- Bis zum ersten Bild nach dem Start kennt die Höhle die Spielfigur noch nicht; in dieser Zeit ist aber auch die Liste
  noch leer, also läuft alles unverändert durch.

### Geprüft

- Signatur `84 C0 75 11 48 8D 8C 24 E0 00 00 00 48 23 51 60 E8` gegen die exe (Build 1794606036): genau 1 Treffer
  (0x1426D8BCD), auch mit den Patches von v0.14 / v0.16.1 im Abbild; kein Präfix 65 in Signatur oder Stelle. Beim Start
  prüft der Mod zusätzlich die Live-Bytes der Stelle, den Kürzungs-Kopf davor und das Aufrufziel dahinter
  (`mov [rcx+0x60],rdx; ret`); bei Abweichung `FEHLER`-Zeile und kein Schreiben.
- Höhle (jetzt 1422 Byte, 223 Befehle) mit capstone vollständig zurückdisassembliert: kein `call`/`push`/`pop`/`ret`,
  kein gs:/Präfix 65; geschrieben werden nur rax, r8, r9, rcx (der ersetzte Befehl), rdx (nur `or` mit Stück-Bits),
  Flags, der Slot `[rsp+0x140]` und die eigenen Zähler; jeder Sprung bleibt in der Höhle oder geht zum Rücksprung.
- Lauf der echten Höhlen-Bytes auf der CPU in einem Testrahmen **[eigene Lösung, Wegwerf-Werkzeug, gelöscht – ein
  Emulator-Paket durfte nicht installiert werden]**: 1 200 000 Fälle gegen ein getrennt geschriebenes Modell, 0
  Abweichungen, alle sieben Zähler gleich; Listen mit 0, 1, 2, 60, 239 und 240 Einträgen, richtige Waffe mit falscher
  Variante und umgekehrt, Schlüssel hinter dem Listen-Ende; übrige Register (auch r10, r11) und Slots unverändert.
- Bau mit `vorlagen\bauen.ps1`: 0 Fehler, 0 Warnungen, Simulator-Test bestanden (3 erwartete Zeilen, darunter
  `treffer-grenzen: hand=80/40 unterarm=140/70 oberarm=180/90 fuss=100/50 unterschenkel=200/100 oberschenkel=250/125`).

### Nicht gebaut (mit Grund)

- **Kopf-Grenze 25** aus der Tabelle: nicht gebaut (Auftrag). Die Zeile `kopf` wird gelesen und nur angezeigt.
- Kopf-Zähler exakt wie v0.16.2 trotz neuer Punkte je Treffer: bräuchte eine vierte Höhle (s. o.).
- Zähler je Stück (Hand, Unterarm, Oberarm getrennt): das Spiel hat nur einen Zähler je Glied; ein eigener Zähler wäre
  frei erfunden.
- Trefferzahl für Nahkampf: die Tabelle hat keine Stufen, der Zähler bewegt sich nicht (treffer-tabelle.md, Fall C).

### Verlust

- Beim ersten Bau mit `bauen.ps1 -Neu` wurde `build\` gelöscht und damit das dort abgelegte Messlog des ersten Laufs
  von v0.16.2 (`build\shvi-v0.16.2-20261215.log`). Es gibt keine Kopie. Seine Zahlen stehen in treffer-tabelle.md und
  waffenliste.tsv. Der zweite Lauf ist aus dem Live-Log gesichert: `messungen\shvi-v0.16.2-lauf2-20261215.log`.
  Lehre: Messlogs gehören nach `messungen\`, nie nach `build\`.

## [0.16.2] - 15.12.2026

Reine Mess-Version. Sie ändert keinen Spielcode zusätzlich und schreibt in keine neuen Spieldaten; alle Patches und
Höhlen von v0.16.1 sind unverändert. Neu sind nur Lesezugriffe (jeder über `RdOk`, bei Fehlschlag steht `unbekannt` im
Log) und Log-Zeilen. Quellen: recherche-treffer.md, recherche-liegenbleiben.md, recherche-brocken.md.
**Gebaut, NICHT installiert, NICHT im Spiel getestet** (der Simulator kann die Messungen nicht ausführen).

### Hinzugefügt

- **Messung 1** (`tabellen_log=1`): je Gore-Tabelle eine Zeile `tabelle-kv …`, je Waffe und Variante eine Zeile
  `waffe-kv …` (Schlüssel=Wert): Kennzeichen-Byte `[[W+0x30]+0x10]+0x16E` mit den Bits 0x08/0x10/0x20/0x40, Gruppe,
  Schadensart, Tabelle, `alle_teile` (GD+0xC), `kopf_chance` (GD+0x10), Grenze/Chance/Zuwachs je Stufe (jetzt und
  Original). Die alten Zeilen `waffe`/`tabelle` bleiben.
- **Messung 2**: Zeile `schwellen: kopf=… glieder=…` mit den laufenden Werten der beiden Schwellen (int32 bei
  0x1477B1670 / 0x1477B1678, über eine Signatur an 0x1426D87B2 aufgelöst, 1 Treffer); einmal je Sekunde geprüft,
  bei Änderung `schwellen-wechsel: …`.
- **Messung 3** (`messung_treffer=1`): je Schuss-Fenster (bis 300 ms nach dem letzten Schuss) und je NPC/Leiche im
  Umkreis von 30 m, bei dem sich etwas bewegt hat, eine Zeile `treffer …` mit den 7 Zählern (C+0x118+4·i) vorher/nachher,
  Differenz, Zahl getrennter Erhöhungen (je Bild gelesen) und Rücksetzern. Bewegt sich nichts: `treffer … ped=keiner`.
- **Messung 4** (`messung_liegen=1`): je NPC mit neuem Abriss `liegen-start …`, dann jede Sekunde `liegen …` (höchstens
  120 s, höchstens 16 NPCs), am Ende `liegen-ende … dauer_s=… grund=ped_weg|eintrag_weg|zeitgrenze`. Dazu der
  Aufräum-Baustein (+0x38/+0x3C/+0x10, Zugriff 0x144E591D0), Spielzeit, Peds im Umkreis von 5 m, Gegenstände weltweit.
  `messung_liegen_objekte=1` (Standard 0) zählt zusätzlich die Gegenstände im Umkreis von 5 m.
- **Messung 6** (`messung_brocken=1`, recherche-brocken.md „Kandidat 0“): (a) Suche nach allen Partikel-Verhalten
  `ptxu_GameObject` im Speicher (20 s nach Start und 5 s nach dem ersten Abriss), Zeile `brocken-fx …` mit Dauer
  min/max; (b) nach jedem Abriss 15 s lang neue Gegenstände im Umkreis von 5 m (höchstens 32): `brocken-neu …` und beim
  Verschwinden `brocken … lebte_ms=… ablauf_gesetzt_ms=…` (Ablaufzeit = Objekt-Baustein+0x18, Zugriff 0x1450449C0).
- `bilanz`-Zeile um `treffer(…)`, `liegen(…)`, `schwellen(…)` ergänzt; neue Zeile `bilanz-brocken: …`.
- Festes Werkzeug `werkzeug\log-auswerten.py`: liest `shvi.log`, schreibt `waffenliste.tsv` neu (Messung 1) und druckt
  Tabellen für die Messungen 2, 3, 4 und 6.

### Geprüft

- Alle neuen Signaturen gegen die exe (Build 1794606036) gezählt: je genau 1 Treffer (Schwellen 0x1426D87B2,
  Aufräum-Baustein 0x144E591D0, Objekt-Baustein 0x1450449C0, Kennung von ptxu_GameObject 0x1429800E0; Zeiger darauf
  genau einmal in den Daten bei 0x1463068A0). Kein gs:-Befehl in einer Signatur.
- Bau: 0 Fehler, 0 Warnungen, Simulator-Test bestanden.

### Nicht gebaut (mit Grund)

- Gegenstände im Umkreis „vor dem Abriss“: die Liste gibt es nur über `world_get_all`, und ScriptHook legt dabei für
  jeden gelisteten Gegenstand einen Skript-Verweis im Spiel an. Deshalb ist die Zählung in Messung 4 standardmäßig aus;
  Messung 6 braucht die Liste und hält sie nur während der 15 s nach einem Abriss offen (Preis steht in der ini).
- `[[X+0x10]+0x35E] & 2` (recherche-treffer.md): der Weg zu X ist nicht bis zu einer lesbaren Adresse belegt.
- Zuordnung eines Brocken-Gegenstands zu seinem Partikel-Verhalten und die Unterscheidung „Zweig A/B“: dafür ist kein
  Lesepfad belegt. Die Messung beweist nur „Gegenstand mit Ablaufzeit: ja/nein“.
- Dauerfeuer: Schüsse werden über die Flanke von `IS_PED_SHOOTING` gezählt und können bei Automatik zu niedrig sein
  (`schuesse` ist dann eine Untergrenze).

## [0.16.1] - 11.12.2026

v0.16.0 kam im Spiel nicht hinein: `fahrzeug-wurf-glied: FEHLER signatur 0 mal gefunden (erwartet 1) - nichts
geaendert`. Ursache (belegt mit den Live-Bytes aus dem laufenden Spiel): der Emulator ersetzt im geladenen Abbild den
TLS-Zugriff `65 48 8B 0C 25 58 00 00 00` (mov rcx,gs:[0x58]) bei 0x1426D8BE8 durch `E8 33 74 91 FD 0F 1F 40 00`
(Aufruf eines Emulator-Thunks + NOP). Die exe auf der Platte stimmt dort nicht mit dem Spiel überein.
recherche-quetsch-stufen.md, „16. Lesung“.

### Behoben

- `fahrzeug_wurf_glied`: Stelle der Höhle von 0x1426D8BE8 auf den Sammelpunkt 0x1426D8BE2 verlegt (`mov eax,[rip+x]`,
  6 Byte, im Spiel wie in der exe `8B 05 44 FF 72 04`) → `jmp` + 1 NOP, Rücksprung 0x1426D8BE8. Die Höhle benutzt nur
  noch rax und die Flags (rcx bleibt unberührt, weil der Thunk dahinter nicht gelesen ist) und führt den ersetzten
  Befehl am Ende mit absolutem Ziel aus (`mov rax,imm64 ; mov eax,[rax]`; das Ziel wird aus den gelesenen Bytes
  berechnet). Für den Rückbau merkt sich das Plugin die sechs gelesenen Bytes.
- Signatur der Stelle ohne gs:-Befehl (die 9 Bytes sind Platzhalter) und ohne die Bytes, die `explosion_ansatz`
  ändert; geprüft gegen die exe (1 Treffer) und gegen die Live-Bytes (passt). Original-Prüfung nur auf `8B 05`.
- Startzeile nennt zusätzlich das Ziel des ersetzten Befehls, die sechs Bytes vorher und fünf Bytes dahinter
  (im Spiel `E8 …` = der Thunk-Aufruf).

### Geprüft

- Alle 19 Signaturen des Mods: keine enthält einen gs:/fs:-Befehl oder ein festes Byte 65 (außer den jetzt
  ausgeblendeten 9 Bytes). `kSigCave` und `kSigBlastAttach` enthalten die Bytes ihres eigenen Patches – gewollt
  (Original-Prüfung vor dem Schreiben), aber keine Signatur enthält Bytes eines *anderen* Patches.
- Höhlen-Bytes zurückgelesen (296 Byte, 44 Befehle, nur rax/Flags) und im Test-Rahmen ausgeführt: 560 Fälle, alle
  richtig, rcx/rdx unverändert, eax = geladener Wert mit oberer Hälfte 0, Zähler stimmen.

### Lehre

- Offline-exe ≠ geladenes Abbild bei TLS-Zugriffen. Vor jeder neuen Höhle die Live-Bytes der Stelle lesen.

## [0.16.0] - 11.12.2026

**Im Spiel wirkungslos** (Höhle nicht eingebaut, nichts geändert) – siehe 0.16.1.

Kevins „Weg H“ (11.12.2026): Code-Höhle am Fahrzeug-Wurf der Gore-Entscheidung – schnelles Rammen soll sichtbar ein
ganzes Glied abtrennen, Brüche sollen weiter vorkommen, Kugeln bleiben unverändert. Vorprüfung im Maschinencode:
recherche-quetsch-stufen.md, „15. Lesung“. Der zuerst geplante 1-Byte-Patch `fahrzeug_wurf_abriss` wurde nicht gebaut
(14. Lesung: die Waffenklassen-Kürzung hätte die Stücke gestrichen).

### Hinzugefügt

- `fahrzeug_wurf_glied=halb|1|0` (Standard `halb`) [eigene Loesung]: zweite Code-Höhle, hinter der Waffenklassen-Kürzung
  (0x1426D8BE8, 9 Byte `65 48 8B 0C 25 58 00 00 00` → `jmp` + 4 NOP). Hat die Teile-Maske eines Ereignisses ein
  Bruch-Bit (Stück 0xF..0x16 – das setzt in dieser Funktion nur der gewonnene Fahrzeug-Wurf) und ist die Waffe eine der
  drei Aufprall-„Waffen“ (CEF2385B / 2335D2E1 / 4C9EF866, derselbe Vergleich wie im Spiel bei 0x1426E0055), setzt die
  Höhle die drei Stücke dieses Glieds (0xF/0x10 → 3,4,5 · 0x11/0x12 → 6,7,8 · 0x13/0x14 → 9,10,11 · 0x15/0x16 →
  12,13,14) und löscht die Bruch-Bits. `halb`: jedes zweite Ereignis bleibt ein Bruch. Die Höhle benutzt nur rcx
  und die Flags (beides an der Stelle frei), ruft nichts auf und fasst den Stack nicht an; die Spielfigur ist
  ausgenommen. Bausteine wie die v0.14-Höhle (Speicher in ±2 GB, Signatur genau 1 Treffer + Original-Bytes, Threads
  angehalten beim Schreiben, Rückbau beim Entladen). Die Höhlen-Bytes wurden vor dem Bau zurückgelesen und in einem
  Test-Rahmen ausgeführt (19 Fälle).
- `fahrzeug_abriss_ab_kmh=60` (0 = keine Grenze): die Höhle wirkt nur, solange das Plugin ein Byte „scharf“ setzt –
  höchstes Tempo des eigenen Fahrzeugs in den letzten 2 s über der Grenze. Darunter bleibt alles Original (Bruch).
- Messung (schließt die Messlücke aus der 14. Lesung): `teile-neu` auch für die ersten Bits eines bis dahin unverletzten
  NPC (`basis=null(maske_vorher_unlesbar)`; `basis=erstsicht`, wenn der NPC die Bits beim ersten Blick schon hatte);
  jede `teile-neu`-Zeile kommt 0,5 s später und nennt `verwalter_knochen=vorher->nachher (gestiegen|gleich)`,
  `wurf_hoehle=abriss|bruch|unter_tempo|keine|aus` und `wurf_fenster=+a/+b/+u`.
- `bilanz-fahrzeug` mit `erstbits= erstsicht= verwalter_mehr= abschnitt_mit_wurf_abriss=` und den Höhlen-Zählern
  `wurf_durchlauf= wurf_abriss= wurf_bruch= wurf_unter_tempo= wurf_spieler= scharf=`.
- Startzeile `fahrzeug-wurf-glied: an (halb|immer), …+0x26D8BE8 hoehle bei …, ab NN km/h, …`.

### Geändert

- Standard `fahrzeug_x3=1` (war 0 seit v0.15; `fahrzeug_wurf=voll` wie bisher): der Fahrzeug-Wurf ist dann immer
  gewonnen. Grund: mit den 25 % des Originals hatten im Lauf v0.15 zwei von fünf gerammten NPCs keinen einzigen
  gewonnenen Wurf – für „praktisch immer“ zu wenig. Preis: auch unter der Tempo-Grenze dann bei jedem solchen Treffer
  ein Bruch. Eine vorhandene ini gilt weiter (dort steht `fahrzeug_x3=0`). `fahrzeug_immer` bleibt 0.
- `aufprall-ergebnis` wird jetzt auch gemessen, wenn die Maske vor dem Stempel nicht lesbar war (zählt als 0).
- Der Verwalter wird für die Messung je 250-ms-Takt nur noch einmal gelesen, nicht je NPC.

### Unverändert

- Granaten-Teil (v0.14: `explosion_mehrere_glieder`, `explosion_ansatz`) und der Quetsch-/Rad-Weg.

## [0.15.0] - 11.12.2026

Mess-Version fürs Rammen. Kein neuer Patch im Spielcode: die Lesung (recherche-quetsch-stufen.md, „13. Lesung“) konnte
die Quelle der Brüche beim Rammen nicht eindeutig eingrenzen. Der Granaten-Teil aus v0.14.0 ist unverändert.

### Hinzugefügt

- Messung der Quetsch-Einträge des Spiels [eigene Loesung] (ini `messung_fahrzeug`, braucht `log=1`, nur Lesen per
  ReadProcessMemory): Liste `[Komponente+0xA70]`, Blöcke zu 0x410 Byte, Eintrag +0 Körperteil, +0x34 Kontakt-Wert,
  +0x38 Bruch-Merker (gelesen in 0x142D8AEE0). Nicht lesbar → `quetsch=unbekannt`, kein Absturz.
- Log-Zeile `quetsch ped=… wert_max=… wert_jetzt=… teil=… eintraege=a->b bruch_merker=a->b stufe=… tempo=…`:
  Maximum des Kontakt-Werts seit der letzten Zeile; `stufe=bruch` (Merker 0→1), `eintrag_weg(abriss_oder_ablauf)`,
  `ueber_10`, `keine`.
- Log-Zeile `teile-neu ped=… neu=0x… nr=… klasse=glied|abschnitt spur=… quetsch=gelesen|unbekannt …`: je neuem
  Stück-Bit, mit der zeitlich passenden Spur (`quetsch_bruch`, `quetsch_eintrag_weg`, `aufprall_stempel`,
  `quetsch_ruecksetzer`, `explosion`, `schuss`, `keine`).
- Log-Zeile `quetsch-ruecksetzer ped=… vor_ms=…` und zweite Bilanz-Zeile `bilanz-fahrzeug: …`.

### Geändert

- Standard im Code jetzt Original (aus): `fahrzeug_x3=0`, `fahrzeug_immer=0`, `fahrzeug_aufprall=0`,
  `fahrzeug_ganzes_glied=0`. Die Schalter bleiben; eine vorhandene ini gilt weiter. Grund: Trennlauf 11.12.
  17:04–17:14 – die Brüche beim Rammen macht das Spiel selbst; `fahrzeug_aufprall` hat an lebenden NPCs nie eine
  gemessene Wirkung gehabt.
- Startzeile `fahrzeug-messung: an, …` nennt zusätzlich `quetsch-eintraege komp+0xA70 (nur lesen)` und
  `ruecksetzer erkannt|NICHT erkennbar (spielzeit fehlt)`.

### Behoben

- Überzählung von `aufprall-abriss vorbereitet`: der Rücksetzer der Quetsch-Funktion (0x142D8CD01, setzt den Zeitstempel
  auf „jetzt − 500 ms“) wurde als vorbereiteter Abriss gezählt. Er bekommt jetzt die eigene Zeile `quetsch-ruecksetzer`;
  `aufprall-abriss vorbereitet` nennt `quelle=aufprall(handler_oder_0x142D78DD0)|unklar(takt_zu_lang)|unbekannt`.

## [0.14.0] - 11.12.2026

Kevins „Weg 2“ (11.12.2026): Code-Höhle nur für Explosionen. Vorprüfung im Maschinencode: recherche-explosion.md,
Abschnitt „12. Lesung / Vorprüfung v0.14“.

### Hinzugefügt

- `explosion_mehrere_glieder=wechsel|0|1..15` (Standard `wechsel`) [eigene Loesung]: Code-Höhle am Glied-Block der
  Gore-Entscheidung (0x1426D8B14, 9 Byte `89 F7 41 8A 77 0A 49 89 EC` → `jmp` + 4 NOP). Die Höhle führt die drei
  Original-Befehle aus, fragt mit der Aufruffolge des Spiels (0x141700F81, `call 0x1452F70D0`) die Schadensart ab und
  verodert nur bei Art 7 (Explosion) die Stücke der gewählten Glieder in die Teile-Maske (`or [rsp+0x140], Maske` – das
  tut auch 0x141B77B50 des Spiels). Glieder-Bits: 1 linker Arm, 2 rechter Arm, 4 linkes Bein, 8 rechtes Bein;
  `wechsel` = abwechselnd 5 und 10 je erkannter Explosion (zwei Granaten für alle vier), `15` = alle vier je Explosion.
  Vorab-Prüfung: Signatur genau 1 Treffer, die 9 Bytes müssen das Original sein, die Aufruffolge genau 1 Treffer und der
  Kopf der aufgerufenen Funktion bekannt; sonst `FEHLER`-Zeile und keine Änderung. Speicher für die Höhle innerhalb
  ±2 GB (VirtualQuery/VirtualAlloc wie shvi `trampoline.cpp`); beim Schreiben sind alle anderen Threads angehalten
  (Muster MinHook); beim Entladen erst Original zurück, dann Höhle frei.
  Die Spielfigur ist ausgenommen: die Höhle vergleicht r13 (der Ped der Entscheidung) mit dem Zeiger, den das Plugin
  jede Runde aus `shvi::entity_ptr` hineinschreibt, und ändert dann nichts.
- `explosion_glied_teile=alle|ansatz` (Standard `alle`): je Glied alle drei Stücke (Hand/Unterarm/Oberarm bzw.
  Fuß/Unterschenkel/Oberschenkel) oder nur das Stück am Rumpf.
- `explosion_ansatz=1` (Standard an) [eigene Loesung]: Die Gore-Entscheidung streicht für Explosions-Waffen ohne
  Kennzeichen die Stücke am Rumpf wieder aus der Maske (`and 0xFFFFB6DF`, 0x1426D8BC6). Der Mod setzt den 4-Byte-Wert
  auf `0xFFFFFFFF` (Signatur 1 Treffer, alter Wert geprüft, beim Entladen zurück). Ohne das kann auch die Höhle nur
  Unterarm + Hand bzw. Unterschenkel + Fuß abtrennen.
- Messung: Startzeilen `explosion-mehrere-glieder: an (wechsel|maske 0x..), …+0x26D8B14 hoehle bei …` und
  `explosion-ansatz: an, …`; jede `explosion-teile`-Zeile endet auf `maske_hoehle=0x.. hoehle_durchlauf=+n
  hoehle_explosion=+m`; nach jeder Explosion im Wechsel `explosion-hoehle: naechste maske 0x..`; Minuten-`bilanz` mit
  `hoehle_durchlauf= hoehle_explosion=` (Zähler in der Höhle: wie oft durchlaufen, wie oft Explosion erkannt).
- Tabellen-Log: `waffe … glied_ansatz=0|1` – das Kennzeichen, das 0x1426E03E0 für die Streichung liest.

### Geändert

- `explosion_gezielt` Standard 0 (war 1): neben der Höhle ohne Nutzen; die Messung v0.13 (13 Granaten, 6 ohne Wirkung)
  zeigte, dass die Oberschenkel/Oberarm-Knochen nicht ankamen. Der Schalter bleibt, alte ini-Dateien gelten weiter.
- Korrektur der Stück-Nummern (12. Lesung): 3/6/9/12 = Hand/Fuß, 4/7/10/13 = Unterarm/Unterschenkel, 5/8/11/14 = Stück am
  Rumpf. Die Angabe `rumpfnah=` in `aufprall-ergebnis` (Bits 3/6/9/12) heißt damit in Wahrheit „Hand/Fuß“; die Zeile
  selbst ist unverändert.

## [0.13.0] - 11.12.2026

Nur Messung plus Vorschlag A aus recherche-explosion.md. Kein neuer Byte-Patch im Spielcode.

### Hinzugefügt

- `messung_explosion=1` (Standard an, braucht `log=1`): je erkannter Explosion (steigende Flanke
  IS_EXPLOSION_IN_SPHERE, 40 m um den Spieler) eine Zeile `explosion nr=… knochen=… peds=… ziel=…` und je NPC/Leiche im
  Umkreis von 12 m um die Explosion nach höchstens 1 s eine Zeile
  `explosion-teile ped=… tot=… dist=… knochen=<hash> (<name>) teile_vorher=0x… teile_nachher=0x… neu=0x… (stueck n | ganzes_glied n | keins) zaehler4 a -> b glied_vorher_dran=ja|nein abbildung=gelernt|vermutet verwalter_knochen=… verwalter_maske=0x… spieler_dist=…`.
  `dist` ist die kleinste Testkugel um den NPC, in der die Explosion liegt (Stufen 1/2/3/5/8/12 m), kein genauer Wert.
  Bilanz: `explosionen=… (zeilen=… stueck=… ganzes_glied=… keins_glied_fehlte=… keins_glied_dran=… keins_kein_ereignis=… unbekannt=…)`.
- `explosion_gezielt=1` (Standard an) [eigene Loesung]: Der Knochen am vorhandenen Patch 0x144BBDA14 wechselt nicht mehr
  alle 100 ms per Zufall. Er steht fest, bis eine Explosion gesehen und ausgewertet ist, und geht dann reihum weiter:
  Oberschenkel links/rechts, Oberarm links/rechts. Grund (recherche-explosion.md, 11. Lesung): eine Explosion trennt je
  NPC genau ein Teil; der Zufall zielte oft auf ein schon fehlendes Glied (Rechnung: ≈ 20 Explosionen je Leiche, reihum 4).
  Welche Stück-Nummer ein Knochen ergibt, sind Laufzeitdaten und **nicht belegt** – deshalb reihum statt „nach Maske“.
  Ein Knochen wird nur übersprungen, wenn die Messung selbst zweimal gesehen hat, dass genau dieser Knochen genau dieses
  eine Stück-Bit gesetzt hat (`explosion-abbildung …`), und das Bit beim nächstgelegenen NPC der letzten Explosion schon
  gesetzt ist. Zeile je Wechsel: `explosion-gezielt: naechster knochen …`. `0` = Verhalten bis v0.12 (Uhr).
- Aufprall-Messung (`messung_fahrzeug`): `aufprall-ergebnis` hat zusätzlich
  `teile_nr=0x13,0x15 klasse=abschnitt|glied|… rumpfnah=ja|nein verwalter_knochen=N verwalter_maske=0x… verwalter_knochen_vorher=M dist=… aufprall_bit40=a->b aufprall_4F0=a->b`
  (recherche-aufprall-anzeige.md Punkt 5). Verwalter = `[0x14AB56D88]`, per Signatur an der Lesestelle 0x14582EA17
  gefunden (1 Treffer), nur gelesen; scheitert die Auflösung oder ein Lesezugriff, steht `verwalter=unbekannt` da.
  Bilanz: `glied=… abschnitt=… rumpfnah=… verwalter_mehr=…`.

### Geändert

- Mit `explosion_gezielt=1` gilt `explosion_ganze_glieder` nicht mehr (es sind immer nur Oberschenkel/Oberarm).
  Preis: nie nur Unterschenkel/Unterarm ab. Kevin hatte „nur Oberschenkel/Oberarm“ in v0.9.0 abgelehnt (damals per
  Zufall); Rückweg `explosion_gezielt=0`.
- Mit `log=0` und `explosion_gezielt=1` fragt der Mod jetzt einmal je Bild nach einer Explosion (3 Spielbefehle), sonst
  könnte der Knochen nicht weiterschalten.
- Die `fahrzeug-messung`-Startzeile endet auf `…, teile ok, verwalter ok`; die `gestartet`-Zeile nennt die neuen Schalter.

## [0.12.0] - 11.12.2026

### Hinzugefügt

- `fahrzeug_ganzes_glied=immer|halb|0` (Standard `immer`): Der Aufprall-Abriss des Spiels wählt selbst, was abgeht
  (recherche-sperre.md, 10. Lesung): 20 % das ganze Glied (Teile 0xF..0x16), 80 % nur den getroffenen Abschnitt
  (Teile 3..14), den ein zweiter Wurf noch am Glied entlang verschiebt (0x14382AF4B, 0x145ECB060, 0x145874BB0). Der Mod
  lässt den Vergleich `0,2 ≥ Wurf` die vorhandene Konstante 1,0 (0x145FC6ED8, `immer`) bzw. 0,5 (0x145FC6EDC, `halb`)
  lesen – ein disp32 bei 0x14382AF56. Vorab-Prüfung: Signatur genau 1 Treffer, altes Ziel 0,2, neues 1,0/0,5; beim
  Entladen zurück. Kugeln und Explosionen laufen nicht durch den Kollisions-Handler 0x1438289A0.
- Messung (`messung_fahrzeug=1`): je vorbereitetem Aufprall-Abriss 1 s später
  `aufprall-ergebnis ped=… teile_neu=0x… (ganzes_glied|stueck|anderes|keins) teile_jetzt=0x… ganzes_glied=ja|nein fix_glied=…`
  aus der Teile-Maske des NPC (D+0x180, nur gelesen). `aufprall-abriss vorbereitet` hat `teile_vorher=0x…`, die
  `tod`-Zeile `teile=0x… (…)`, die Bilanz `(ganzes_glied=… stueck=… keins=…)`.

## [0.11.0] - 11.12.2026

### Hinzugefügt

- `fahrzeug_aufprall=1` (Standard an): Kollisionen haben einen eigenen Abriss außerhalb der Gore-Entscheidung
  (recherche-sperre.md, 9. Lesung). Der Kollisions-Handler bereitet ihn schon beim ersten Aufprall vor (0x14382A8F3 →
  Maske info+0x158, Auftrags-Flag 0x1000), der Auftrags-Abarbeiter verwirft ihn aber, wenn der NPC beim Aufprall nicht
  schon im Zustand 5/6 war (`test byte [info+0x230], 2` bei 0x144BC489D). Der Mod ändert ein Byte (0x144BC48A3:
  Maske `02` → `12`, Bit 0x10 = „Treffer-Teil vorhanden“, bei jeder Kollision gesetzt). Vorab-Prüfung: Signatur genau
  1 Treffer, altes Byte muss `02` sein; beim Entladen zurück. Kugeln und Explosionen kommen an dieser Stelle nie vorbei
  (Auftrags-Flag 0x1000 nur hinter der Aufprall-Prüfung 0x142D7B1D0).
- `messung_fahrzeug=1` (Standard an, braucht `log=1`): Zeile `aufprall-abriss vorbereitet …`, sobald das Spiel bei einem
  NPC einen Aufprall-Abriss vorbereitet (Komponente+0xA60 ändert sich), und die `tod`-Zeile hat jetzt
  `tempo=… km/h zustand_vorher=… abriss_vorbereitet=ja|nein fix=an|aus`. Bilanz zählt `aufprall_abriss=`.

### Geändert

- `fahrzeug_immer` und `fahrzeug_wurf` bleiben unverändert drin; im Test 11.12. 14:37–14:38 waren sie für das Anfahren
  wirkungslos (4 Tode, kein Glied ab).

## [0.10.0] - 11.12.2026

### Hinzugefügt

- `fahrzeug_immer=1` (Standard an): Die Fahrzeug-Chance des Spiels (0x1426DFFE0) verlangte, dass der NPC beim Aufprall
  schon am Boden liegt (Zustand 3–6, `test byte [info+0x230], 0x0E` bei 0x1426DFFF6) – beim Anfahren war die Chance
  deshalb immer 0. Der Mod ändert ein Byte (0x1426DFFFC: Maske `0E` → `1E`), damit gilt die Chance auch für stehende
  und laufende NPCs. Vorab-Prüfung: Signatur genau 1 Treffer, altes Byte muss `0E` sein; beim Entladen zurück.
  Kugeln und Explosionen bleiben unberührt (Chance dort weiter 0). Quelle: recherche-sperre.md, 7. und 8. Lesung.
- `fahrzeug_wurf=voll|3` (Standard `voll`): `voll` lässt den Abriss-Wurf (0x1426D829B) die vorhandene Konstante 1e-6
  (0x145FC6F00) lesen statt 1/32767 – der Wurf liegt dann bei höchstens 0,033 und damit immer unter der kleinsten
  Chance des Spiels (0,25) → 100 %. `3` = wie v0.9 (Konstante 1e-5, 76 % bei Chance 0,25).

### Geändert

- Log-Zeile des Wurfs heißt jetzt `fahrzeug-wurf: an (voll|3), …` statt `fahrzeug-x3: an, …`.
- `fahrzeug_x3` bleibt der Hauptschalter für den Wurf (0 = Wurf wie im Original); alte ini-Dateien gelten weiter.

## [0.9.1] - 10.12.2026

### Geändert

- `explosion_ganze_glieder` Standard 0: Der Versuch aus v0.9.0 (nur Oberschenkel/Oberarm) brachte im Test keine ganzen
  Glieder; zurück auf den Knochen-Mix aus v0.7/v0.8.

## [0.9.0] - 10.12.2026

### Hinzugefügt

- `fahrzeug_x3=1`: Der spieleigene Fahrzeug-Abrisswurf (0x1426D8291, Chance 0,25 bis 0,95 je Aufprall) liest statt der
  Konstante 1/32767 die vorhandene Konstante 1e-5 – jede Chance zählt ×3,05. Kugeln und Explosionen haben dort Chance 0
  und bleiben unberührt (6. Lesung, nachgeprüft).
- `explosion_ganze_glieder=1`: Explosionen treffen nur Oberschenkel/Oberarm (ganzes Glied).

### Entfernt

- v0.8-Fahrzeug-Gore (`fahrzeug_gore`, `fahrzeug_ab_kmh`): wirkungslos im Test 22:13–22:15.

## [0.8.0] - 10.12.2026

### Hinzugefügt

- `explosion_reichweite=3`, `explosion_chance=2`, `gore_explosion=8`. Die Stufengrenze ist die Entfernung zur
  Explosionsmitte in m (6. Lesung).

## [0.7.0] - 10.12.2026

### Hinzugefügt

- `explosion_glieder=1` (Standard an): Verfehlt der Explosionsstrahl den Körper, nimmt das Spiel den Teil "skel_root"
  (Körpermitte, kann nicht abgehen). Der Mod tauscht diesen einen Knochen-Hash (0x144BBDA14) gegen Arm/Bein
  (Beine doppelt so oft), wechselnd alle 100 ms. Beim Entladen zurück. Grund: Labor v0.6.0 zeigte, dass Explosionen
  nur Zähler 4 erhöhen.

## [0.6.0] - 10.12.2026

### Hinzugefügt

- Labor-Messung `messung_glieder=1` (Standard aus): schreibt die 7 Glied-Zähler (C+0x118) der NPCs im Umkreis von 40 m
  bei jeder Änderung ins Log, dazu Zustand vor und 1,5 s nach jeder Explosion in 25 m. Nur Lesen, ändert nichts.
  Grund: v0.5.0 und v0.5.2 blieben bei Granaten wirkungslos; die 4. Lesung vermutet, dass Explosionen nur dann ein
  Glied treffen, wenn ihr Strahl den Ragdoll trifft.

## [0.5.2] - 10.12.2026

### Behoben

- Explosion wird über Schadensart 7 erkannt: Die Granate (C24E18BF) nutzt die geteilte Explosions-Tabelle 4EE33BD6,
  die v0.5.0 als "gemischt" übersprungen hatte (Test 21:17: keine Änderung).
- Explosions-Tabellen: oberste Stufe ohne Schadensgrenze (der Spielcode gibt 0 Gore, wenn der Schaden über der höchsten
  Stufe liegt), und der Zuwachs fällt nie mit mehr Schaden (`obergrenze_offen_explosion`).

## [0.5.0] - 10.12.2026

### Hinzugefügt

- Gore-Stärke je Waffenart: Zuwachs in den Gore-Tabellen x`gore_explosion` (Standard 4) für Tabellen nur von Wurf-/schweren Waffen, x`gore_kugeln` (Standard 1) für Schusswaffen; geteilte Tabellen bleiben. Alle 30 s geprüft, beim Entladen zurück.
- `tabellen_log`: alle Waffen und Gore-Tabellen einmal ins Log; Todesursache im Tod-Log.

## [0.4.0] - 10.12.2026

### Geändert

- Neu aufgebaut: Der Mod hebt die 10-s-Leichensperre des Spiels auf (ini `leichen_fenster_s`, -1 = keine Grenze,
  10 = Original). Fundstelle per Signatur, Wert vor dem Schreiben geprüft, beim Entladen zurückgesetzt.
- Messung schlank (ini `log`): Tode, Schüsse auf Leichen mit Zeit seit Tod, Bilanz.

### Entfernt

- EXPLODE_PED_HEAD, Kamerastrahl, Schadensspur- und hp-Messung (in v0.1–v0.3 als wirkungslos belegt).

## [0.3.0] - 10.12.2026 (Labor)

### Hinzugefügt

- Gegenprobe (ini gegenprobe_lebende=1): Schuss auf einen lebenden Ped, auf den gezielt wird, ruft einmal EXPLODE_PED_HEAD auf.
  Grund: Test v0.2 – an einer Leiche (4,8 s tot) bewirkte der Aufruf nichts; offen, ob die Funktion überhaupt wirkt.

## [0.2.0] - 10.12.2026 (Labor)

### Geändert

- Schuss auf Leiche wird über den Kamerastrahl erkannt statt über die Schadensspur (Test v0.1: 0 Leichen-Treffer gemeldet).
- Log: kann_schaden und hp beim Tod und bei jeder Änderung an der Leiche; Kopf-Knochen-Position (31086) gegen Strahl.

## [0.1.0] - 10.12.2026 (Labor)

### Hinzugefügt

- Mod aus `vorlagen\shvi-plugin` angelegt (10.12.2026).
- Messung Tod/Leichen-Treffer, EXPLODE_PED_HEAD bei Spielertreffer auf Leiche.


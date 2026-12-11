# Changelog

Alle wichtigen Änderungen an Better Gore stehen hier.

Das Format folgt [Keep a Changelog](https://keepachangelog.com/de/1.1.0/), die Versionen folgen
[Semantic Versioning](https://semver.org/lang/de/).

## [Unreleased]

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


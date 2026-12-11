# Stand: Better Gore

- **Status:** in-arbeit
- **Version:** 0.15.0 – **Mess-Version fürs Rammen**. Granaten-Teil wie 0.14.0 (unverändert). Kein neuer Patch im
  Spielcode. Neu: Messung der Quetsch-Einträge (`quetsch`, `quetsch-ruecksetzer`, `teile-neu`, `bilanz-fahrzeug`);
  Standard im Code für `fahrzeug_immer`, `fahrzeug_x3`, `fahrzeug_aufprall`, `fahrzeug_ganzes_glied` = aus (Original),
  die Schalter bleiben. Gebaut 11.12.2026, installiert, **getestet 11.12. 17:36–17:41** (Ergebnis unten).
  Rückfall: v0.14.0 in `releases\`.
- **v0.16.0 (`fahrzeug_wurf_abriss`, Kandidat (c)) ist NICHT gebaut.** Das Gegenlesen vor dem Bau
  (recherche-quetsch-stufen.md, „14. Lesung“) zeigt: Modus 0 kann an 0x1426D8506 nicht sichtbar abtrennen. Siehe
  „v0.16.0 – nicht gebaut“ unten.
- **Installierte ini (aus der `gestartet`-Zeile des Laufs 17:36):** `fahrzeug_x3=0`, `fahrzeug_immer=0`,
  `fahrzeug_aufprall=0`, `fahrzeug_ganzes_glied=0`, `explosion_gezielt=0`, `explosion_mehrere_glieder=wechsel`,
  `explosion_glied_teile=alle`, `explosion_ansatz=1`, `messung_fahrzeug=1`, `tabellen_log=0`.
- **Angelegt:** 10.12.2026 aus `vorlagen\shvi-plugin`

## Wie es funktioniert
Siehe Kopf von `src/better_gore.cpp` und `recherche-sperre.md`. Ein einziger 4-Byte-Wert (`cmp eax, 10000` in 0x1433AB0B0)
wird beim Start per eindeutiger Signatur gefunden, geprüft (muss 10000 sein) und auf den ini-Wert gesetzt; beim Entladen
zurück. Gore-Tabellen der Waffen: Zuwachs mal Faktor, alle 30 s geprüft, beim Entladen zurück.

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

## v0.16.0 – nicht gebaut (Gegenlesen 11.12.2026, 14. Lesung)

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

### Wege von hier (nichts gebaut, Kevin entscheidet)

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
| Weg wählen: M (erst messen), H (Höhle am Fahrzeug-Wurf), K, S oder Rammen ruhen lassen – Tabelle „Wege von hier“ oben | Kevin | 1 |
| Bei M: `teile-neu` für erste Bits + Verwalter-Knochen bauen (v0.16.0 als Mess-Version), installieren, ein Lauf Rammen; Kevin sieht jeden gerammten NPC kurz an | Claude baut, Leiter installiert, Kevin testet | 2 |
| Bei H: zuerst den Ausstieg hinter der Kürzung und die Leser von `[rsp+0x50]` lesen (15. Lesung), dann bauen | Claude | 2 |
| Granaten: `wechsel` (2 Granaten) / `15` (1 Granate) / `alle` oder `ansatz` festlegen | Kevin | 3 |

Erledigt (alt): v0.13.0 installiert 16:11, getestet 16:15–16:22; v0.14.0 installiert und getestet; v0.15.0 installiert,
getestet 17:36–17:41 (siehe Ergebnisse).

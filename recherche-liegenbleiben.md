# Recherche: Abgetrennte Körperteile bleiben liegen (Lesung, 15.12.2026)

Quelle: `<Spielordner>\game_scarlett_master.exe`, Build 1.0.2.1, Abbild-Basis 0x140000000,
PE-Zeitstempel 0x6AF783D4 (= 1794606036, passt zum NativeDB-Ordner). Nur gelesen, nichts geändert, Spiel nicht gestartet.
Werkzeug: Python mit capstone + pefile (Wegwerf-Skripte, gelöscht). rea/Ghidra schaffen die 120-MB-exe nicht (wie in
den früheren Recherchen). Alle Adressen sind Abbild-Adressen (RVA = Adresse − 0x140000000).

Kennzeichnung: **belegt** = im Maschinencode gelesen. **[Vermutung]** = Schluss ohne direkten Beleg. Was nicht gelesen
wurde, steht unter „Offen“.

## Soll und Ist

- Soll (Kevin): abgetrennte Stücke (Arm, Bein, Hand, Fuß, Kopf-/Gehirnstücke) bleiben liegen, Dauer und Obergrenze einstellbar.
- Ist: sie verschwinden nach kurzer Zeit.
- Prämisse, die diese Lesung angreift: „Ein abgetrenntes Stück ist ein eigener Gegenstand mit eigener Lebensdauer.“
  Ergebnis: **im gelesenen Abtrenn-Weg wird kein eigener Gegenstand erzeugt.** Eine Lebensdauer-Konstante für Stücke
  wurde nicht gefunden. Deshalb steht am Ende zuerst eine Messung und kein Patch.

## Kurzfassung

| Frage | Ergebnis | Stand |
|---|---|---|
| 1. Was ist ein Stück technisch? | Abtrennen = (a) Eintrag im Verwalter `[0x14AB56D88]` (Ped + Knochen-Hashes + Stück-Maske), (b) pro Bild wird der Knochen samt Kind-Knochen in einer Knochen-Bitmaske des Skeletts markiert (0x142019390 → 0x14006E9F0 → 0x144ECA520), (c) Ragdoll-Schalter je Knochen (Klasse 0x8255246C), (d) Stumpf über Variantentausch (0x1409956D0 → 0x142778520), (e) Partikel-Effekte über eine Warteschlange (0x141B51600 → 0x141BACA80). Kein Aufruf, der ein Objekt/Ped erzeugt. | belegt (für die gelesenen Wege) |
| 1. Verwalter-Eintrag | 0x38 Bytes, **kein Zeitstempel, keine feste Obergrenze** (wächst in 0x10er-Schritten), kein „ältestes raus“. | belegt |
| 2. Wo wird ein Stück entfernt? | Im Verwalter nur über 0x1433AB110 (ein Aufrufer: Rücksetz-Funktion 0x1433AB130) oder wenn der Ped-Zeiger stirbt. Kein Timer, keine Entfernung, kein Sichtbarkeits-Test. Eine eigene Stück-Aufräumfunktion: **nicht gefunden**. | belegt / offen |
| 3. Tunables | exe ist ohne Namen gebaut: 27 ASCII-Treffer, 0 UTF-16, keiner passend. Laufzeit-Tabellen: Effekt-Datensatz (Schlüssel 0xE4DF46D5), Teil-Daten TD, Min/Max `[0x149E408A0/A4]`. joaat-Suche nicht gemacht. | belegt / offen |
| 4. Leichen | Ped-Aufräum-Baustein (0x144E591D0) mit Startzeit +0x38 und Sperrdauer +0x3C, gesetzt von 0x140AA5AB0 (250–500 ms, 4–6 s, 7 s, 20 s, plus Zuschlag 5/20/30 s je Aufrufer). **Der Leser dieses Timers wurde nicht gefunden.** | belegt / offen |
| 5. Natives | Lokal mit Hash+RVA vorhanden: 0xF9F92877E2DC2C08 (VISE-Name `_BLOCK_PED_CLEANUP_FOR_TIME`, setzt genau diesen Ped-Timer), SET_ENTITY_AS_MISSION_ENTITY, 0x47923DFE602C8727 (`_PERSISTENCE_ADD_ENTITY`, Wirkung offen). Alle wirken auf den Ped/die Leiche, keines auf ein Stück. `_BREAK_ENTITY_FRAGMENT_AT_BONE` schließt Peds aus. SET_CORPSE_SLEEPS_ALONE und SET_PED_POPULATION_BUDGET gibt es weder lokal noch bei VISE. | belegt |
| 6. Messung | Pro abgetrenntem Ped: Verwalter-Eintrag, Ped-Zeiger, Aufräum-Timer, Objekt-/Ped-Zahl im Umkreis, Spielzeit — damit wird entschieden, ob das „Stück“ Partikel, eigener Gegenstand oder Teil der Leiche ist. | Vorschlag |

Wichtigster Satz: **Solange nicht gemessen ist, was Kevin als „Stück“ sieht, gibt es keine belegte Patch-Stelle.**

## Belegt

### Frage 1 – Verwalter und Ausführer

**Verwalter-Objekt** (Global `[0x14AB56D88]`, 24 rip-Verweise): angelegt in 0x145C5FEB0 (`mov ecx,0x28; call 0x144F97130`),
0x28 Bytes, keine vtable. +0x10 Zeiger auf Einträge, +0x18 u16 Anzahl, +0x1A u16 Kapazität, +0x20 Byte, +0x22 Wort = 0xFF.
Initialisierung 0x141E85ED0. Deckt sich mit `Keeper()` / `KeeperInfo` in `src/better_gore.cpp`.

**Eintrag (0x38 Bytes)**, gelesen in 0x1433AA720(Verwalter, Ped, Knochen-Hash, Stück-Nr.):

| Versatz | Inhalt | Beleg |
|---|---|---|
| +0x00 | Ped (überwachter/schwacher Zeiger, gesetzt über 0x145302DC0); 0 = freier Platz | 0x1433AA7DA, 0x1433AA765 |
| +0x08 / +0x0C | Kapazität / Anzahl Knochen | |
| +0x10 | u32*-Liste Knochen-Hashes | |
| +0x18 / +0x1C | Kapazität / Anzahl zweite Liste | |
| +0x20 | u32*-Liste aufgelöster Knochen-Index, mit −1 vorbelegt | 0x1433AA8C8 |
| +0x28 | u64 Stück-Maske (`or [rdi+r13*8+0x28]`) | 0x1433AA8E5 |
| +0x30 | gemerkter Skelett-Daten-Zeiger, bei jedem neuen Knochen auf 0 | 0x1433AA8CF |

- Suche linear über alle Einträge nach dem Ped; freier Platz wird über 0x145EDBA70 zurückgesetzt und wiederverwendet.
- Ist alles voll: `lea edx,[r8+0x10]; call 0x141E3C480` (0x1433AA7A6) → Liste wächst um 16. **Keine feste Obergrenze, kein Verdrängen.**
- **Kein Zeitfeld im Eintrag.**

**Pro-Bild-Aktualisierung 0x142019390** (Hülle 0x143D75730, als Job angemeldet bei 0x141F30761, Job-Hash 0xCA39C943):
für jeden Eintrag mit Ped: Skelett = 0x1451E6CF0(Ped); wenn `[skel+0x1B8] != [Eintrag+0x30]`, werden die Knochen-Hashes
über 0x1400746E0 neu in Indizes aufgelöst (−1 wenn nicht vorhanden). Danach für jeden Index ≥ 0:
0x14006E9F0(skel, Index) → 0x144ECA520. Diese Funktion setzt in einer Bitmaske (`or dword [rax+r9*4], r8d`, 0x144ECA567)
die Bits des Knochens **und rekursiv aller Kind-Knochen** (Selbstaufruf 0x144ECA5D3). 0x14006E9F0 ist allgemein
(10 Aufrufer, auch Fahrzeugteile 0x1404579F0).
→ belegt: der abgetrennte Knochen wird am Ped **jedes Bild neu markiert, solange der Eintrag existiert**.
→ [Vermutung, gestützt]: die Maske blendet den Knochen am Ped aus (Darstellung). Gestützt durch die Physik-Seite unten.

**Ausführer 0x1433A9B50** (ganz gelesen, 0x1433A9B50–0x1433AA5D5), Reihenfolge:
1. Prüfungen 0x145044930, 0x1433A9730.
2. Je Knochen der Teil-Daten TD (0x140997150): Verwalter-Eintrag 0x1433AA720 (wenn `[TD+0x74]==0`), Knochen-Griff
   0x14016A100 in eine Liste, Ragdoll-Schalter 0x142D92C70 (rekursiv über Kind-Knochen → 0x142D8CDF0 setzt die
   bool-Variable Klasse 0x8255246C über 0x144F7BD40).
3. 0x1402E5B80 plant Rückruf **0x1433AA600**: läuft über die am Ped **angehängten** Gegenstände (0x1450ED6C0,
   `[+0x18]` erstes Kind, `[+0x20]` nächstes, Knochen `[+0x148]`). Hängt einer an einem abgetrennten Knochen
   (0x142D8CEE0): `test byte [child+0x151],4` → 0x141363E10 (**löschen** nach Gegenstandstyp), sonst
   0x14031EBD0 → 0x14300BD10 (**ablösen**).
4. Stumpf: `[TD+0x68]`, 0x1409956D0 sucht die Variante, 0x1407A0E80 → 0x1407A0F00 (Anfrage-Art 0x20), Rückrufe
   0x1433AA930 / 0x1433AAB50 → 0x1419E4E60 → 0x142778520 (Ped-Variante anwenden).
5. 0x141B514E0 → Effekt-Warteschlange (siehe unten).
6. Nachricht 0xC8A63DFC → 0x1441371B0 (Baustein mit „erledigt“-Bitfeld +0x68, je Teil 0..14 Knochen-Hash + zweiter
   Hash aus sortierter Tabelle `[0x1499FAF60]`, → 0x141BEB230 → 0x141327FB0). [Vermutung]: Ton.
7. Ende: `or byte [ragdollcomp+0x10],0x40` und `[+0x4F0]` = 0x140E4D270(min `[0x149E408A0]`, max `[0x149E408A4]`).

**In dieser Funktion steht kein Aufruf, der ein Objekt oder einen Ped erzeugt.**

`[comp+0x4F0]` wird nur in 0x1417E00D0 (0x1417E01C8) gelesen: auf Min/Max begrenzt, dann zeitgesteuerte Aufgabe über
0x1417E1060(1000, t) für einen noch lebenden Ped. [Vermutung]: Verblutezeit. Keine Stück-Lebensdauer. Die Min/Max-Werte
liegen im BSS (Laufzeit, in der Datei nicht lesbar).

**Effekt-Weg:** 0x141B514E0(Ped, Kontext, Knochen-Griffe, n) holt je Knochen die Lage (Ped-vtable +0x110/+0x108) und
legt über **0x141B51600** einen 0x54-Byte-Auftrag in eine sperrfreie Warteschlange (0x14A9B0590 frei, 0x14A9B0598 Daten,
0x14A9B05A4 Schrittweite, 0x14A9B05A8 wartend, 0x14A9B05B0 Folge-Liste). Aufrufer: 0x141B515AE, 0x141B515E4,
0x141E6D454 (in 0x141E6D1D0), 0x1433A955E (in 0x1433A8E00).
Abnehmer 0x141BAC8E0 (ein Aufrufer 0x143D831C4) → **0x141BACA80(Auftrag)**: +0 Opfer, +4 Täter, +0x34 Teil-Nummer,
+0x40 Knochen-Griff. Wählt über 0x141BAD2E0 einen Eintrag aus einem Datensatz (0x144057690(Hash), Ersatz 0x70627CF8,
Standard-Schlüssel 0xE4DF46D5). Eintrag: +0 Wahrscheinlichkeit, +4/+8/+0xC Effekt-Hashes, +0x10 Knochen, +0x20/+0x30
Vektoren, **+0x40 Höchstabstand** (quadriert verglichen bei 0x141BACD05), +0x44 Größe, +0x54 Wahrscheinlichkeit, +0x58 Ton.
Startet einen Partikel-Effekt (0x141BAD1E0 → 0x14108D5B0 anlegen, 0x140B6C9D0 starten), Ton 0x141564C90, Blut am Täter
0x14589BDE0.
Teil-Nummer 0x17 → Sonderweg 0x14589C200: Daten-Eintrag über 0x141BAE1C0, Abstandsprüfungen (`[e+4]` quadriert, `[e+0xC]`),
Effekt-Definition 0x14108C650(`[e+8]`); wenn `[e+0x10] > 0` eine Schleife (0x14589C4CE–0x14589C608) mit Zufallsanzahl
zwischen den Bytes `[def+0x44]` und `[def+0x45]`, je Durchlauf Zufallsrichtung (Streuung `[def+0x48]`, Weite `[def+0x4C]`)
und **0x14108C750**. 0x14108C750 selbst nicht gelesen; steht direkt neben den Partikel-Funktionen 0x14108C650/0x14108D5B0.
→ [Vermutung]: Teil 0x17 = Schwarm aus N Partikel-Stücken (passt zu „Gehirnstücke“). Deren Lebensdauer stünde dann in
den Effekt-Daten (Spieldateien), nicht in der exe.

**Physik-Seite:** 0x144EE33C0, 0x1400763F0 (unter 0x144EE3000) sowie 0x14513FF40 / 0x145567050 (unter 0x1448AAA10) lesen
die bool-Variable 0x8255246C je Knochen; für abgetrennte Knochen wird der Form-Zeiger genullt
(`mov qword [rbp+rax+8],0`, 0x144EE3B97). → [Vermutung, gestützt]: das Glied am Ped verliert seine Kollision.

**Gegenlesen des fremden Hinweises (fxceless/bbc-mods):** Verwalter-Global RVA 0x0AB56D88 und Ausführen RVA 0x033A8E00
stimmen mit unserer Lesung überein (belegt). Anfrage-Konstruktor RVA 0x01BFC6F0 nicht gelesen; unsere früheren Berichte
nennen 0x141BFC770 (0x80 Bytes daneben) — offen, welche der beiden der Funktionsanfang ist. Zur Stück-Liste half der
Hinweis nicht: der Verwalter ist die einzige Liste, und sie enthält Peds, keine Stücke.

### Frage 2 – Wo wird entfernt?

- Verwalter-Eintrag: nur 0x1433AB110 (suchen + zurücksetzen), einziger Aufrufer 0x1433AB171 in **0x1433AB130**. Diese
  setzt auch Ragdoll-Schalter zurück (0x142D92D00), wendet die Standard-Variante neu an (0x1419E4E60) und leert Listen
  bei Baustein(0x14528EE90)+0x298/+0x2A8. Aufrufer: 0x1421C4935 (Funktion 0x1421C4520), 0x142963A29 (Funktion 0x142963850).
  Das ist „Ped wieder heil machen“, kein Aufräumen nach Zeit.
- Sonst nur indirekt: Ped-Zeiger im Eintrag wird 0, wenn der Ped gelöscht wird.
- Die 12 Aufrufer der Eintrag-Suche 0x140456DE0 prüfen nur Anzahl/Masken-Bits (`test byte [e+0x28],3`, `cmp [e+0xC],0`).
- **Im Verwalter gibt es belegt: keinen Timer, keine Höchstzahl, keine Entfernungs- und keine Sichtbarkeits-Bedingung.**
- Einzige gefundene Entfernungs-Bedingung im Abtrenn-Weg: Höchstabstand `[Effekt-Eintrag+0x40]` beim **Starten** eines
  Effekts (0x141BACD05) — entscheidet, ob ein Effekt entsteht, nicht wann er endet.
- Angehängte Gegenstände am abgetrennten Knochen werden im Rückruf 0x1433AA600 sofort gelöscht (Bit 4 in `[+0x151]`)
  oder abgelöst. Was mit abgelösten danach passiert (0x14300BD10), ist nicht gelesen; die Funktion enthält ab
  0x14300BDF4 gs:-Befehle (**keine Patch-Stelle**).

### Frage 3 – Tunables

- Zeichenketten-Suche über die ganze Datei (ASCII ab 5 Zeichen und UTF-16) nach lifetime, gib, dismember, sever, gore,
  chunk, despawn, cleanup, fadeout, corpse, detach, limb, persist, bodypart, stump: 27 ASCII-Treffer, 0 UTF-16.
  Keiner gehört zum Abtrennen (nur „Cleanup“, „Persistent“, „VicBodyPart“, „skindirt.%s.corpsestrength“, Xbox-Dienste).
- Laufzeit-Tabellen, die ein Mod ändern könnte (alle erst nach Messung sinnvoll):
  Effekt-Datensatz (Schlüssel 0xE4DF46D5; Felder siehe oben), Teil-Daten TD (0x80 Bytes je Teil, `[TD+0x68]` Stumpf,
  `[TD+0x74]` Schalter), Min/Max `[0x149E408A0]` / `[0x149E408A4]`.

### Frage 4 – Leichen

- Ped-Baustein über 0x144E591D0(Ped-Id) (Spalte +0x34; 192 Aufrufer).
- **0x140AA5AB0(Baustein, Zuschlag-ms)** (9 Aufrufer): `[+0x38]` = Spielzeit `[0x14ABBEF40]`, `[+0x3C]` = Zufall + Zuschlag.
  Zufall (ab 0x140AA5B11): 4000–6000, wenn 0x144EF62D0 / 0x140625170 wahr; sonst wenn Bit 8 in `[+0x10]` nicht gesetzt
  250–500; sonst 20000 oder 7000 (je nach 0x14511B740 `[+0xA]`).
- Aufrufer mit Zuschlag: 0x140AA589C (0, Anlegen), 0x140F4B7EB (5000), 0x141C2C0B1 (20000), 0x142F2BFC1 und 0x142F2C053
  (30000, dazu `or byte [+0x10],1`), 0x145E8F587 (Native, siehe Frage 5). Nicht gelesen: 0x142F49CED, 0x1437FDC3C, 0x1446C6733.
- Schon bekannt und vom Mod gepatcht: Leichen-Sperre 0x1433AB0B0 (`cmp eax,0x2710` bei 0x1433AB0F6).
- 0x144E58CE0 (Aufrufer 0x1400404FE): Ped-Zähler nach Kategorien 0..12 mit Budgets — nur angelesen.
- Hängt das Stück an der Leiche? Belegt ist nur: der Verwalter-Eintrag (und damit das Ausblenden des Glieds am Ped)
  lebt genau so lange wie der Ped. Ob ein sichtbares loses Stück mit der Leiche verschwindet: offen (Messung).

### Frage 5 – Natives (auch Zusatz Community-Kandidaten)

Lokale Quellen: NativeDB `D:\VIctory-build\shvi-core-bfb9a3e\src\nativedb\db\1794606036\natives.json` (Zeile = L…),
SDK `D:\VIctory-build\shvi-core-bfb9a3e\src\sdk\include\shvi\natives_full.hpp` (SDK:Zeile).
VISE-Katalog `profiles/natives.1.0.2.1.json` (letilav0/VISE, 6 829 Einträge) wurde nur gelesen; die RVAs dort sind
für alle unten genannten Hashes gleich den lokalen.

| Kandidat | Lokal bekannt? | Handler gelesen: was passiert wirklich | Wirkt auf Stück? |
|---|---|---|---|
| `PED::_BLOCK_PED_CLEANUP_FOR_TIME` (Name nur VISE) | ja, **ohne Namen**: 0xF9F92877E2DC2C08, RVA 0x04BC6E90, `void (Ped, float)`, SDK:60689 | 0x144BC6E90 → 0x145E8F540(Ped, Sek.): nur wenn Sek. > 0 und Baustein 0x144E591D0 vorhanden → `0x140AA5AB0(Baustein, (int)(Sek.×1000.0))` (Konstante 1000.0 bei 0x146159C28). Setzt also Startzeit +0x38 und Sperrdauer +0x3C des **Ped**-Aufräum-Bausteins. | nein, nur Ped/Leiche (belegt) |
| `ENTITY::_PERSISTENCE_ADD_ENTITY` (Name nur VISE) | ja, ohne Namen: 0x47923DFE602C8727, RVA 0x04BD3480, `BOOL (Entity, Any)`, SDK:43644 | 0x144BD3480 → 0x144BE6010: wenn die 16-Byte-Referenz ≠ 0: `0x142655130(obj, lo\|hi<<32, 0, 0, &null16)`, dann `0x14265A350(obj)`, gibt 1 zurück. Innere Funktionen **nicht gelesen** → welches Feld gesetzt wird, ist offen. | offen; Eingang ist ein Entity-Handle |
| `SET_ENTITY_AS_MISSION_ENTITY` | ja, mit Namen: 0xF7D1A79123E63D77, RVA 0x03C12F00, L33159, SDK:4791 (siehe auch `wissen\natives-belegt.md`) | nicht neu gelesen | nur auf ein Entity-Handle |
| `SET_CORPSE_SLEEPS_ALONE` | **nein** (nicht lokal, nicht in VISE) | — | — |
| `SET_PED_POPULATION_BUDGET` | **nein** (VISE hat nur VEHICLE::SET_VEHICLE_POPULATION_BUDGET 0x9A7EE6A1D6661AD0, RVA 0x03CD8BC0) | — | — |
| `ENTITY::_BREAK_ENTITY_FRAGMENT_AT_BONE` (Name nur VISE) | ja, ohne Namen: 0x6794003CE830F2E7, RVA 0x03C05E80, `void (Entity,int,BOOL)`, SDK:46504 | 0x143C05E80 → 0x143C364B0: Skelett 0x144E258F0, Knochen-Index 0x144E25CF0, „schon gebrochen“ 0x144E3F970, dann 0x14149A140(frag, idx, 1) bzw. 0x140F458B0. Wächter 0x143C36610 verlangt `byte [entity+0x30] != 3` → **nicht für Peds**. 0x14149A140 enthält gs:-Befehle. | nein |
| `_IS_FRAGMENT_BONE_BROKEN` (Name nur VISE) | ja, ohne Namen: 0xD336C4798690C1D2, RVA 0x03C0EBB0, `BOOL (Entity,int)`, SDK:56909 | 0x143C0EBB0 → 0x143C2BB90 → 0x144E3F970 (`cmp word [[x+0x180]+idx*2],-1`) | nur Abfrage |

Weitere lokal mit Namen vorhandene, thematisch nahe Natives: ONLY_CLEAN_UP_OBJECT_WHEN_OUT_OF_RANGE 0x0E606D855241B7F6
RVA 0x04C16020 (L64035, SDK:13221); SET_CORPSE_RAGDOLL_FRICTION 0x8794E410D8CADCC5 RVA 0x04BD5ED0 (L89264, SDK:16234);
SET_PED_AS_NO_LONGER_NEEDED (L30773), SET_ENTITY_AS_NO_LONGER_NEEDED (L32470), SET_OBJECT_AS_NO_LONGER_NEEDED (L28622).
Nur bei VISE mit Namen gesehen (nicht gelesen): PED::_RESET_PED_LIMB_HEALTH 0x2DBA2FFFBC28D8D8 RVA 0x04BD4F10,
ENTITY::_ADD_ENTITY_CLEANUP_HANDLE 0x8800EF23D36DDD49, ENTITY::_SET_ENTITY_AS_MISSION_ENTITY_DEFERRED 0x6F6F1BF6D2B4DF2C RVA 0x03CD7120.

Hinweis: VISE-Namen mit Unterstrich sind fremde Benennungen, keine belegten Originalnamen. Belegt ist jeweils nur,
was der Handler tut. Keines dieser Natives ist bisher im Spiel getestet.

## Vermutung

1. [Vermutung] Was Kevin als „abgetrenntes Stück“ sieht, ist eines von dreien:
   a) Partikel-Stücke aus dem Effekt-Datensatz (Sonderweg Teil 0x17 bzw. Effekt-Hashes +4/+8/+0xC) — Lebensdauer in
      den Effekt-Daten der Spieldateien;
   b) ein vorher am Glied **angehängter** Gegenstand, der in 0x1433AA600 abgelöst wird (Kleidung/Zubehör);
   c) gar kein loses Stück: das Glied wird nur am Ped ausgeblendet, und „verschwindet“ meint die Leiche selbst.
2. [Vermutung] Die Knochen-Bitmaske aus 0x144ECA520 ist die Ausblend-Maske der Darstellung.
3. [Vermutung] Der Leser von Baustein+0x38/+0x3C liegt in einer Funktion, die den Baustein nicht über 0x144E591D0 holt
   (z. B. Durchlauf über die ganze Baustein-Spalte), deshalb fand ihn die Suche um die Aufrufer nicht.

## Offen (genau: was durchsucht wurde, wo weiterlesen)

| Offen | Durchsucht | Weiterlesen bei |
|---|---|---|
| Wo ein loses Stück entsteht/verschwindet | 0x1433A8E00, 0x1433A9B50 (ganz), 0x1433AA720, 0x1433AA600, 0x142019390, 0x141B514E0/0x141B51600, 0x141BACA80, 0x14589C200 (bis Schleife), alle 24 Verweise auf den Verwalter, 12 Aufrufer von 0x140456DE0 | 0x14108C750 (Schleifen-Ziel Teil 0x17), 0x14300BD10/0x143B00180 (abgelöste Gegenstände), zweiter Ausführer 0x141E6D1D0, dritter Weg 0x1455B7C10, Leser der Knochen-Bitmaske |
| Leser des Ped-Aufräum-Timers (+0x38/+0x3C) | Byte-Muster sub/cmp/add mit Versatz 0x38/0x3C in 48-Byte-Fenstern über ganz .text; 0x140AA5600–0x140AA6400; 0x14079DD00–0x14079F900; Fenster hinter allen 175 Aufrufstellen von 0x144E591D0 | Schreib-Haltepunkt bzw. Log auf `[Baustein+0x38]` im laufenden Spiel; 0x144E58CE0 ganz lesen; Aufrufer 0x142F49CED, 0x1437FDC3C, 0x1446C6733 |
| Wirkung `_PERSISTENCE_ADD_ENTITY` | Handler bis 0x144BE6010 | 0x142655130, 0x14265A350 |
| joaat-Hashes von Tunable-Namen | nicht gemacht | Kandidatenliste hashen, als imm32 in .text suchen |
| Konstruktor 0x141BFC6F0 gegen 0x141BFC770 | nicht gelesen | beide Anfänge über .pdata prüfen |
| Kontext 0x1421C4520, 0x142963850 (Rücksetzer-Aufrufer) | nur Aufrufstelle | ganze Funktionen |
| `wissen\spiel-fakten.md` | nur teilweise gesehen | — |
| `D:\VIctory-scripthook`, `D:\gta6-mods\geforkt\victory-mods` | nicht nach Native-Namen durchsucht (nur NativeDB + SDK) | grep nach den vier Hashes |

## Frage 6 – Messvorschlag (laufendes Spiel, nur lesen)

Haben wir das schon? Ja, teilweise: der Mod liest den Verwalter bereits (`Keeper()`), und `world_get_all` zählt
Gegenstände. Neu wären nur Log-Zeilen. Fremdes Werkzeug dafür: keines bekannt, das diese Felder kennt.

Auslöser: Verwalter-Eintrag eines Peds erscheint oder seine Maske `[e+0x28]` ändert sich. Dann einmal sofort und danach
alle 500 ms bis 120 s (oder bis Ped-Zeiger 0) eine Zeile:

`LIEGEN t=<[0x14ABBEF40]> ped=<lo:hi> eintrag=<0/1> knochen=<n> maske=<hex> pedlebt=<0/1> tot=<0/1> cl38=<..> cl3C=<..> cl10=<hex> abstand=<m> obj5m=<n> ped5m=<n> fx=<n falls zählbar>`

- `cl38/cl3C/cl10` = Felder des Bausteins aus 0x144E591D0 (Spalte +0x34); Rest = `t − cl38` gegen `cl3C`.
- `obj5m/ped5m` = Zahl der Objekte/Peds im 5-m-Umkreis der Abtrenn-Stelle (über `world_get_all`), **vor** dem Abtrennen
  und danach.
- Kevin sagt dazu nur: „Stück weg bei ungefähr Sekunde X“ und was genau er sah (Arm? Brocken? ganze Leiche?).

Auswertung (Ja/Nein):

| Beobachtung im Log | Schluss |
|---|---|
| `obj5m` +1 beim Abtrennen, später −1, Eintrag bleibt | Stück = eigener Gegenstand → Handle merken, dessen Aufräumen suchen (dann sind Natives auf dieses Handle Kandidaten) |
| `obj5m` unverändert, Eintrag und Ped bleiben, Kevin sieht Stück verschwinden | Stück = Partikel → Lebensdauer in Effekt-Daten, exe-Patch hilft nicht |
| Ped-Zeiger wird 0 im selben Moment wie „weg“ | Stück hängt an der Leiche → Leichen-Dauer ist der Hebel; `t − cl38` gegen `cl3C` zeigt, ob der Aufräum-Timer der Grund ist |
| Eintrag verschwindet, Ped bleibt | Rücksetzer 0x1433AB130 lief → Aufrufer 0x1421C4520 / 0x142963850 lesen |

## Kandidaten (kleinste Änderung zuerst)

Ehrlich vorab: **Ein Wert-Patch kann nicht genannt werden**, weil keine Lebensdauer-Konstante für Stücke gefunden wurde.
Alle Zeilen unten wirken nach heutigem Stand nur auf die Leiche. Ob das Kevins Wunsch erfüllt, entscheidet die Messung.
Abwägungen entscheidet Kevin.

| # | Stelle | Änderung | Wirkung | Preis | Rückweg |
|---|---|---|---|---|---|
| 0 | Mod, nur Log | Messzeile `LIEGEN` (oben) | Beweist, was das Stück ist und warum es geht | ein Testlauf von Kevin; Log wächst (Obergrenze 120 s je Ped) | Schalter aus |
| 1 | Native 0xF9F92877E2DC2C08 (RVA 0x04BC6E90), Aufruf aus dem Mod je totem Ped mit Verwalter-Eintrag | kein Spielcode geändert; `(Ped, Sekunden)` | belegt: setzt Sperrdauer des Ped-Aufräumens (+0x3C = Zufall + Sek.×1000). Dass die Leiche dadurch wirklich länger liegt: [Vermutung], weil der Leser des Timers fehlt | mehr Leichen gleichzeitig → Ped-Budget/fps; Native im Spiel ungetestet; Name nur von VISE | Schalter aus, Timer läuft von selbst ab |
| 2 | Native SET_ENTITY_AS_MISSION_ENTITY (0xF7D1A79123E63D77) auf die Leiche, mit Obergrenze und Zeit im Mod; Freigabe über SET_PED_AS_NO_LONGER_NEEDED | kein Spielcode geändert | [Vermutung]: Leiche wird vom Aufräumen ausgenommen (Handler nicht neu gelesen) | Missions-Peds räumt das Spiel nie selbst → Mod muss zuverlässig freigeben, sonst sammeln sich Leichen; Wechselwirkung mit unserer Leichen-Sperre 0x1433AB0B0 ungeprüft | Freigabe aller gemerkten Handles, Schalter aus |
| 3 | Effekt-Datensatz zur Laufzeit (Eintrag +0x40 Höchstabstand, +0/+0x54 Wahrscheinlichkeit) | Werte im Speicher ändern | nur: Effekte entstehen auch weiter weg / öfter. **Verlängert nichts** | mehr Partikel | alte Werte zurückschreiben |
| 4 | Stück-Lebensdauer | — | nicht benennbar | — | — |

Nicht geeignet (belegt): `_BREAK_ENTITY_FRAGMENT_AT_BONE` (schließt Peds aus, innere Funktion mit gs:-Befehlen);
Patch im Verwalter (hat keinen Timer und keine Obergrenze, es gibt dort nichts zu verlängern); 0x14300BD10 als
Patch-Stelle (gs:-Befehle ab 0x14300BDF4).

Vor jedem späteren Patch gilt wie immer: Live-Bytes lesen, keine Stelle mit gs:-Befehl (Präfix 65) als Patch-Stelle
oder Signatur.

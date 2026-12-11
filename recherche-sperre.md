# Gore-Sperre im Maschinencode (10.12.2026)

Quelle: game_scarlett_master.exe (Build 1794606036, Basis 0x140000000), gelesen mit capstone + pefile (Wegwerf-Skript,
gelöscht). Nur gelesen, nichts verändert.

## Belegt (im Code gesehen)
- 0x8133DE19 = joaat("skel_pelvis"), 0x34C53E77 = joaat("skel_head"). EXPLODE_PED_HEAD setzt den Kopf-Knochen richtig.
- Kette: 0x144BE85F0 → 0x141F9ED70 → Prüfstelle 0x14172B5C0 → 0x141C06840 → 0x1426D7BA0 (Gore-Entscheidung)
  → 0x1433A8E00 (Teile umsetzen). Leichentreffer (Treffer+9 Bit 4) laufen bei 0x141C06AD2 ebenfalls in 0x1426D7BA0.
- Würfel 0x1426D7BA0: Treffer+0xC Bit 0 → Wahrscheinlichkeit 1,0; sonst 0x141ACEE60 + Zufall (0x1426D8976).
  Bit 0 durch Waffenprüfung 0x14150B400 oder Schadenszähler je Glied C+0x118+i*4 (C = 0x144EDA820(Ped)) ≥ Schwelle
  (Tunables 0xBC5858FB / 0xBD9934FF, Standard 100,0, gespeichert 0x1477B1670 / 0x1477B1678). Nach dem Abtrennen
  C+0x118..0x124 = 0 (0x1426D8CFB–D32).
- Teile-Maske Ereignis+0x60, je Waffe beschnitten (0x1426E0370 / 03D0 / 03E0).
- Freigabe 0x1433A9680 (außer Ereignis+0x6E) = 0x1433AB0B0 && !0x144E52750. 0x1433AB0B0 = nein, wenn:
  - byte[0x14875A000] (globaler Aus-Schalter, in der Datei 0)
  - hash[[ped+0x20]+0x264] in {0, 0xF6A70676} && Zustand(ped)==6 (0x144E71070) && now − [D+0x100] > 10000 ms
    (D = [0x144DB7B80(Ped)+0x20])
  - PedAttr(ped, 0xB2F35C25) (0x14079DD90)
- Pro Teil übersprungen bei Flag in Komponente 0x144EF6280: Kopf +0x2E/+0xBA Bit 0x20; Teile 3..0x16 Bit 0x40.
- D+0x180 (u64) = Maske fehlender Teile, nur ODER, kein Zurücksetzen gefunden; blockiert keine weiteren Teile.

## Vermutung
- D+0x100 = Todeszeitpunkt → Leichen nach 10 s gesperrt.
- Lebende: „nie wieder“ = Zähler auf 0 + Zufallswurf (nicht Schrotflinte) + Ped danach tot (10-s-Regel).
- Schrotflinte setzt Bit 0 (~100 %).

## Abgleich mit Test v0.2 (20:19, Pistole?)
Schüsse auf Leiche bei 4,8 s (Hand ab), 9,4 s, 10,3 s, 23,2 s, 27,8 s. Der 9,4-s-Schuss ohne Wirkung passt nur, wenn
die Waffe den Zufallswurf verlor (keine Schrotflinte) – offen.

## Nächster Beleg
Schrotflinte auf Leichen: Treffer unter 10 s nach dem Tod vs. über 10 s (Mod loggt tot_seit + Waffe je Schuss).

## Explosionen / Schwellen (10.12.2026, zweite Lesung, capstone + pefile, Wegwerf-Skript gelöscht)

### Belegt (im Code gesehen)
- Schadensereignis E = 1. Argument von 0x1426D7BA0 (kommt aus 0x141C06840, dort xmm6 = [E+0x40]).
  E+0x40 float = Schaden, E+0x64 = Angreifer, E+0x78 / E+0x7C = Waffen-Hashes, E+0x48 = getroffene Komponente.
- Zähler-Erhöhung 0x1426D871E–0x1426D8761 (nur wenn Glied ≠ −1 und C ≠ 0):
  `W = 0x1452F7100([E+0x78],[E+0x7C])` (Waffen-Info) → `eax = W ? 0x1417AB9F0([W+0x68], Schaden) : 0`
  → `add eax,[C+i*4+0x118]; mov [C+i*4+0x118],eax` (int32).
  0x1417AB9F0: Tabelle `[[W+0x68]+0x10]`, Anzahl +0x1C, Zeiger +0x20, Einträge je 12 Byte
  {float Schadensgrenze, float Wahrscheinlichkeit, int Zählerzuwachs}; erster Eintrag mit Grenze > Schaden gewinnt.
  → Zuwachs ist **nicht** der Rohschaden, sondern ein Stufenwert aus den Waffendaten (Speicher, nicht exe).
  Kein eigener Explosions-Zweig: Kugel und Explosion laufen durch denselben Code, Unterschied nur über die Waffen-Tabelle.
- 0x141ACEE60 (Wahrscheinlichkeit) liest **dieselbe** Tabelle (Feld +4) über 0x141700FE0: zuerst Angreifer-Override
  (C(Angreifer)+0x110 → +0x44 → 0x1432ED4E0), sonst `[W+0x68]`. Kein Code-Festwert.
- Glied i = 0x141A99690(E+0x48), Komponenten-Tags: 0x5EF1D1A8→0, 0x989C16D2→1, 0xB5739701→2, 0x158F9456→3,
  0x53B8144E→5, sonst 0x9F385242 ? 6 : 4. Also 7 Zähler (C+0x118..0x130), pro Ereignis **nur ein** Glied.
- Rücksetzen nach Abtrennen: Masken-Bits 3–5→Zähler 0, 6–8→1, 9–11→2, 12–14→3 (Glied 0–3 = vier Gliedmaßen mit je 3 Teilstücken).
- Schwellen (0x1426D87B2): Glied 5,6 → 0x1477B1670 (Tunable 0xBC5858FB), alle anderen (0–4) → 0x1477B1678 (0xBD9934FF).
  Vergleich `cmp eax,[rdx]; setae` → Treffer+0xC Bit 0.
- Typ: **int32** (vcvttss2si aus Tunable-float, Standard float 100,0 bei 0x146159C58 – diese Konstante hat 1278 Leser, nicht anfassen).
- Geladen nur einmal als MSVC-„magic static“ (0x1455DB8CC/0x1455DB934 = Init_thread_header/footer),
  Wächter 0x1477B1674 / 0x1477B167C, beide Werte liegen in .data ohne Datei-Inhalt (Start 0).
  Tunable-Hashes kommen je **nur einmal** in .text vor → kein späteres Neuladen; Laufzeit-Patch nach der Erst-Init bleibt.
  Patch **vor** der Erst-Init würde überschrieben.
- Signaturen (in .text eindeutig geprüft):
  - Lesestelle: `83 C3 FB 48 8D 0D ?? ?? ?? ?? 48 8D 15 ?? ?? ?? ?? 83 FB 02 48 0F 42 D1` (0x1426D87B2);
    +6 disp → 0x1477B1670 (Ende +10), +13 disp → 0x1477B1678 (Ende +17).
  - Init B: `B9 FF 34 99 BD E8 ?? ?? ?? ?? C5 FA 2C C0 48 8D 0D ?? ?? ?? ?? 89 05 ?? ?? ?? ??` (0x1426D9D4D);
    +17 → Wächter 0x1477B167C (Ende +21), +23 → Wert 0x1477B1678 (Ende +27). Init A analog mit `B9 FB 58 58 BC` (0x1426D9D01).
  - Zähler-Add: `03 84 8A 18 01 00 00 89 84 8A 18 01 00 00` (0x1426D875A).
- Masken-Kürzung (0x1426D8B9B): 0x1426E0370 wahr (Ped-Flag oder Waffen-Info+0x30→+0x10→+0x16E Bit 0x20) → `&0x…8007` (keine Glieder);
  sonst 0x1426E03D0 = !0x141700F30 → `&0x924F` (je Glied nur 1. Teilstück); sonst 0x1426E03E0 (Bit 0x40 nicht gesetzt) → `&0xB6DF`
  (letztes Teilstück weg). 0x141700F30 wahr bei Tabelle+0xC ≠ 0 oder Schadensart (Waffen-Info+0x10→+0x1C) == 7.

### Vermutung
- Granate: Zuwachs je Explosion ~34–50 → erst der 3. Wurf erreicht 100 (passt zur Beobachtung 10.12.).
- Ein Explosions-Ereignis trifft je Ped eine Komponente → höchstens ein Glied pro Explosion; darum „höchstens ein Teil“.
- Glied 5/6 = Kopf/Hals, 4 = Rumpf (aus Rücksetz-Bits und eigener Schwelle geschlossen, Tag-Namen nicht gefunden).
- Schadensart 7 = Explosion? (GTA-V-Zählung wäre 5) – offen.

### Kleinste Änderung (Vorschlag, Kevin entscheidet)
- int32 bei 0x1477B1678 (über Lesestelle-Signatur) von 100 auf 25 setzen, **nachdem** Wächter 0x1477B167C ≠ 0 und ≠ −1
  ist (oder Wert schreiben und Wächter auf 0x80000000 setzen = „schon initialisiert“, belegt durch MSVC-CRT thread_safe_statics).
  Vorher prüfen: Wert == 100. Rückweg: 100 zurückschreiben.
- Preis: gilt für **alle** Waffen und lebende wie tote Peds (Kugeln trennen Arme/Beine dann auch ~4× früher). Kopf (0x1477B1670) unverändert.
- Nur-Explosion wäre: Zählerzuwachs (Feld +8) in der Waffen-Tabelle der Granate im Speicher ×4 – Hash/Tabelle noch nicht belegt.
- 1–2 Teile pro Granate: mit Schwelle 25 wahrscheinlich 1 Glied beim 1. Wurf; mehr als 1 Glied pro Ereignis gibt der Code nicht her (nur ein Glied je Ereignis).

## Waffen-Gore-Tabellen (Laufzeit) (10.12.2026, dritte Lesung, capstone + pefile, Wegwerf-Skript gelöscht)

### Belegt (im Code gesehen)
- **0x1452F7100(a, b)** = „Waffen-Variante holen“: `X = 0x1452F7180(b)` = `[0x140081790(b) + 0x28]`; dann in `X+0x110`
  (Zeiger-Array, Anzahl u16 `X+0x118`) das Element mit `[W+0x20] == a` (0x140540CA0, linear); `a == 0` → erstes Element.
- **E+0x78..+0x8F** = 24-Byte-Waffen-Kennung `{u32 a (Varianten-Hash), u32 b (Waffen-Hash), 16 Byte Zusatz}`, als Block kopiert
  in 0x14172B330 (aus Ereignis-Konstruktor 0x141F9DE60, 4. Argument). Beweis für b = joaat("WEAPON_…"): 0x14283BE30 baut
  `{0, 0x364A29EC}` = joaat("weapon_exhaustion") (Hash-Treffer per Skript). Weitere feste Kennungen: 0x141A10C20 → b=0xCEF2385B,
  0x140295DE0 → 0x4C9EF866, 0x14033D4D0 → 0x2335D2E1 (Namen unbekannt), jeweils a=0.
- Drei „Stores“ gleicher Bauart (Kopf: +8 Typ-Hash, +0x14 Anzahl u32, +0x18 Zeiger auf u32-Offsets, +0x20/+0x21 sortiert;
  Eintrag = `[PoolBase] + Offset`, Offset 0 = leer; Eintrag +0x10 Daten, +0x19 aktiv, +0x1A „neu auflösen“, +0x20 Name-Hash):
  - Waffen (Typ 0xE3F5F1A0), global **0x14A922FC0**, Schlüssel = Waffen-Hash b; Eintrag+0x28 = X (aufgelöst in 0x1418432D0).
  - Varianten W (Typ 0x251FF994), global **0x14A922FA0**; X+0x110 wird in 0x141901440 aus diesem Store befüllt.
  - Gore-Profile (Typ 0xA2D991F8), global **0x1485682A8**, erzeugt 0x145D4CE50, Eintrag registriert 0x141AC68F0 (Größe 0x28).
  - PoolBase (Zeiger) **0x14AB83EC0**. Alle vier Globale liegen in .data ohne Datei-Inhalt (zur Laufzeit gefüllt).
- **[W+0x68]** = Eintrag im Gore-Profil-Store, gesetzt in 0x141789ED0: `0x14178A400(&W+0x68, [D+0x88])`, D = [W+0x10]
  (Variantendaten). Suche **per Hash** → mehrere Varianten können **dasselbe** Profil teilen. Profil-Daten GD = [Eintrag+0x10]:
  +8 Name-Hash, +0xC Byte (≠0 → alle Teilstücke erlaubt, 0x141700F30), +0x1C Anzahl, +0x20 Zeiger auf 12-Byte-Stufen.
  Angreifer-Override (0x141700FE0: C(Angreifer)+0x110 → +0x44 Hash → 0x1432ED4E0) zeigt in **denselben** Store.
- Schadensart = `[[W+0x10]+0x1C]` (Getter 0x1452F70D0, Flag-Bit 2 → fest 2). Vergleiche im Code: 2,3,4,5,6,7,8,9,0xA,0xB,0xC,
  0xF,0x10,0x11; Gore-Code: `==7` (0x141700F30, volle Teilstücke), `(t & ~2) == 4` (0x1426D9A2F).
- Neu-Auflösen: Store-Methode (vtable 0x1463E9900, Slot 3 = 0x1432C8590) ruft 0x141789ED0 für jeden Eintrag mit +0x1A=1
  → W+0x68 wird neu gesetzt (Zeiger), die Stufen-Tabelle selbst wird dabei **nicht** neu geschrieben. Entfernen eines Profils:
  0x1432C7E70 (per Hash, über vtable 0x1463E45D0). Leser der Tabelle nur 0x1417AB9F0 (Feld +8) und 0x141ACEE60 (Feld +4);
  keine Prüfsumme dort gesehen.
- Signaturen (in .text eindeutig, je 1 Treffer):
  - Waffen-Store: `48 8B 15 ?? ?? ?? ?? 48 85 D2 0F 84 ?? ?? ?? ?? 80 7A 20 01 89 CE` (0x1400817A5, disp +3, Ende +7)
  - Varianten-Store: `48 8B 05 ?? ?? ?? ?? 85 C9 0F 94 C2 48 85 C0 41 0F 94 C0 41 08 D0` (0x1419019BA, disp +3, Ende +7)
  - Gore-Store + PoolBase: `48 8B 35 ?? ?? ?? ?? 48 85 F6 74 ?? 48 83 C6 10 8B 56 04 48 85 D2 74 ?? 4C 8B 46 08 4C 8B 0D ?? ?? ?? ??`
    (0x1432ED4E6; Gore-Store disp +3/Ende +7, PoolBase disp +0x1F/Ende +0x23)
  - 0x1452F7100: `41 56 56 57 53 48 83 EC 28 89 CB 89 D1 E8 ?? ?? ?? ?? 48 85 C0 74 ?? 48 89 C6 85 DB`
  - W+0x68-Auflösung: `8B 90 88 00 00 00 48 8D 4E 68 E8` (0x141789FB2)

### Vermutung
- Explosion: Kennung kommt aus dem Quell-Objekt (z. B. [obj+0xC8] in 0x141CA4220) → b = Waffe des Geschosses (Granate),
  nicht WEAPON_EXPLOSION (deren Hash 0x2024F4E8 steht nirgends in .text). Nicht bewiesen, welcher der 17 Aufrufer von
  0x141F9ED70 Explosionen sind.
- Schadensart-Nummern (welche = Explosion/Kugel/Nahkampf) nicht belegt; GTA-V-Zählung passt nicht sicher.
- Tabellen liegen im Heap und sind schreibbar (vor dem Schreiben VirtualQuery prüfen). DLC-Neuladen legt evtl. neue GD an → Änderung weg.

### Empfehlung (Kevin entscheidet)
- Aufzählen: Gore-Store direkt durchlaufen (jede Tabelle genau einmal = von selbst entdoppelt). Zuordnung Waffe→Profil:
  Waffen-Store (Hash b) → X → alle W in X+0x110 → [W+0x68]; Profil mit Waffen gemischter Klassen → nicht skalieren oder melden.
- Klassifizieren über Waffen-Hash-Listen (joaat("weapon_grenade") usw., belegt als Schlüssel) + Schadensart mitloggen.
- Nur Feld +8 (Zuwachs) skalieren = gezielte Wirkung auf Zähler/Schwelle; Feld +4 (Wahrscheinlichkeit) ändert den Zufallswurf
  auch unter der Schwelle (stärker, kappen auf 1,0). Original (GD, Index, +4, +8) merken; beim Entladen nur zurückschreiben,
  wenn der Wert noch unserer ist; regelmäßig GD-Zeiger/Wert prüfen und neu anwenden.

## Explosionen: wohin der Treffer geht (4. Lesung)
(10.12.2026, capstone + pefile, Wegwerf-Skript gelöscht.) H = 3. Argument von 0x1426D7BA0 (Treffer-Satz), E = 1. Argument.

### Belegt (im Code gesehen)
- **Korrektur:** Das Glied für den Zähler kommt aus **H+0x48** (0x1426D86F9: r15 = r8 = H), nicht aus E+0x48.
  H+0x48 = 64-Bit-Teil-Handle {u32 Physik-Objekt, u16 Unterteil, u16 Teil}. Gesetzt nur in 0x14172B5C0:
  `H+0x48 = 0x1453752A0(E+0x38)`, ist E+0x38 = 0 → `0xFFFFFFFF00000000` (= „kein Teil“). Dort auch H+0xA = 0.
- Abzutrennende Teile: 0x1426D8ABC `0x1433A8D00(Ergebnis, E+0x50)` → **genau ein** Teilstück (0x141A99A80) aus dem Teil
  E+0x50, plus Glied-Bits H+0xA (1/2/4/8 → Teilstück 3/6/9/12; H+0xA ist für Explosionen 0). Der Zähler entscheidet nur
  die Wahrscheinlichkeit (H+0xC Bit 0 → 1,0), **nicht welches** Teil abgeht. „Ergebnis+0x60“ (Maske) ist ein lokales Objekt
  (rsp+0xE0), nicht E+0x60 (E+0x60 = Quell-Handle, E+0x64 = Angreifer).
- Explosionsweg: 0x141A68D00 → 0x140ECB270 (Info-Satz) → 0x14152D830 (setzt Info+0x80 Bit 0, Info+0x1C8 = Teil,
  Info+0x230 Bit 0x10 + Info+0x240 nur bei Treffersatz) → 0x141AC9120 → 0x140ECB010 (Auftrag Typ 2) → 0x140253310
  (Info+0x80 Bit 0) → 0x1418B0290 → **0x144BBD8D0** → 0x14172B3D0/0x14172B5C0. Kein eigener „Explosions-Abtrenn“-Code.
- Teil der Explosion (0x141A6BFD1–0x141A6C094): Standard `0xFFFFFFFF00000000`; nur wenn `[[rsp+0x90]+0x60]` gleich dem
  Physik-Handle des Peds ist (`[[0x1450F21C0(ped)]+0x28]+0x10`), wird dessen Treffer-Teil übernommen (und E+0x38 gesetzt).
  Sonst setzt 0x144BBD9FD E+0x50 = Knochen **0x6686685C = joaat("skel_root")** und H+0x48 bleibt „kein Teil“.
- Folge ohne Treffer-Teil: Glied = 0x141A99690(0xFFFFFFFF00000000) → −1 oder 4/6 (Rumpf/Kopf), **nie Arm/Bein 0–3**;
  Teil = skel_root → nichts abtrennbar. Mit Treffer-Teil: Zähler und Teil gehören zum getroffenen Glied (Zuwachs 400 → sofort ab).
- Zähler-Zuwachs (0x1417AB9F0) nimmt immer `[W+0x68]` aus E+0x78/7C. Angreifer-Override (0x141700FE0: `[C(Angreifer)+0x110]`
  → +0x44) gilt **nur** für die Wahrscheinlichkeit 0x141ACEE60, nicht für den Zuwachs.
- Zähler nur, wenn `[rsp+0x50]` = !0x144E52850(ped) && !0x144E725B0(ped) (Bedeutung offen).
- C ohne Spielaufruf: `id = u32 [ped+0x9C]`; wenn `(id & 0x3E0000) != 0x60000` → keins; `row = (id & 0x1FFFF) * u32[0x14ABBEECC] + 0x20`;
  `slot = u16 [ u64[0x14ABBEED8] + row*2 ]`; 0xFFFF → keins; `P = u64[0x14ABBEEE8]`; `C = [P+0x200] + slot * [P+0x208]`.
  Zähler: int32 C+0x118 + i*4, i = 0..6. Signatur 0x144EDA820 (eindeutig): `89 C8 25 00 00 3E 00 3D 00 00 06 00 75 ?? 81 E1 FF FF
  01 00 0F AF 0D ?? ?? ?? ?? 48 8B 05 ?? ?? ?? ?? 83 C1 20 0F B7 04 48 48 3D FF FF 00 00 74 ?? 48 8B 0D ?? ?? ?? ?? 48 0F AF 81
  08 02 00 00 48 03 81 00 02 00 00 C3` (Ziele: +0x17 → stride, +0x1E → Tabelle, +0x34 → Pool, je disp32 + Ende).
  Aufruf wäre `void* __fastcall f(uint32 id)`, reine Leseroutine – Nachbau per ReadProcessMemory ist sicherer.

### Vermutung
- `[rsp+0x90]` ist der Sicht-/Strahltest der Explosion. Lebende Peds: Strahl trifft nicht das Ragdoll-Objekt → kein Teil
  → nichts ab (Test 21:25). Leiche: Ragdoll aktiv → Strahl trifft z. B. die Hand → Hand ab (Test 21:25).
- Pro Explosion und Ped ein Ereignis → höchstens **ein** Teilstück; „1–2 Glieder“ bräuchte 2 Ereignisse.
- Ped-Adresse aus dem shvi-Ref: ob shvi einen Zeiger liefert, nicht geprüft.

### Empfehlung (Kevin entscheidet)
- Weitere Tabellen-Änderungen helfen bei Explosionen nicht (sie ändern nur die Wahrscheinlichkeit, nicht das Teil). v0.5.2-Werte
  lassen oder zurücknehmen.
- Erst messen: C+0x118..0x130 der Peds im Umkreis vor/nach der Granate loggen. Erwartung: lebend kein Glied 0–3 wächst.
- Kleinster Test ohne Code-Patch [Vermutung]: Ped kurz vor der Explosion ragdollen (SET_PED_TO_RAGDOLL) – wenn dann Glieder
  abgehen, ist die Strahl-Erklärung bestätigt. Preis: Ragdoll vor der Explosion verändert das Spielgefühl.

## 5. Lesung: woher „skel_root“ bei Explosionen kommt (10.12.2026)
(capstone + pefile, Wegwerf-Skript gelöscht.) Messung v0.6.0 vorher: Explosionen erhöhten nur Zähler 4, nie 0–3.
- 0x144BBD9EA–0x144BBDA24: `rbp = info+0x1C8` (Treffer-Teil); ist er „kein Teil“ (`bzhi 48 Bit == 0xFFFF00000000`), ruft
  das Spiel `0x14016A100(&out, r15, 0x6686685C)` (`41 B8 5C 68 86 66` = `mov r8d, joaat("skel_root")`) und schreibt das
  Ergebnis nach info+0x1C8. → Bone-Hash → Teil-Handle. Mit anderem Bone-Hash bekommt die Explosion dieses Teil.
- Erreichbar: nur per `jmp` aus 0x1418B0290 (+0x60); 0x1418B0290 wird gerufen von 0x14025335F (jmp, Explosionsweg
  0x140253310) und 0x1418B0150 (call, Bedeutung offen [Vermutung: weiterer Schadensweg]).
- Signatur (1 Treffer im ganzen Image): `48 B9 00 00 00 00 FF FF 00 00 C4 E2 F8 F5 C5 48 39 C8 75 ?? 48 8D AC 24 ?? ?? ?? ??
  4C 89 FA 41 B8 5C 68 86 66`, imm32 bei +33 (0x144BBDA14, 4-Byte-ausgerichtet).
- Knochen-Hashes = joaat(Name), alle als Konstanten im Code: skel_l_calf AF6F89C0, skel_r_calf D1BD2D01, skel_l_thigh
  3314F242, skel_r_thigh 364E7F26, skel_l_forearm 052EA8FA, skel_r_forearm B409B89D, skel_l_upperarm 3363E579,
  skel_r_upperarm 0295D8F8 (z. B. Liste 0x1417A4CD0ff.).

## 6. Lesung: Glied-Bits H+0xA, E+0x40, Fahrzeug-Abriss (10.12.2026)
(capstone + pefile, Wegwerf-Skripte gelöscht. Nur gelesen.)

### Belegt (im Code gesehen)
**H+0xA (Glied-Bits)** – drei Schreiber, alle im Aufbau 0x14172B5C0 → 0x14128F0B0 → 0x14128F700 (H = r8/rsi):
- **0x1426D0AE0** (Aufruf 0x14128F907, Args E, H): nur wenn `!(E+0x10 & 2)` und `0x140DBC1B0(Schadensart, 0)` wahr
  (0x1426D0B3E). 0x140DBC1B0 = `(t & ~2) == 4 || (t == 5 && !flag)` → **nur Schadensart 4, 5, 6**; **7 (Explosion) nie**.
  Dann `H+0x48 = [E+0x68]` (0x1426D0B0C, überschreibt den Wert aus 0x14172B5C0; E+0x68 = info+0x1C8) und Tag-Abfrage am
  getroffenen Teil (vtable+0x68 des Objekts [0x14A9B33C0]), else-if-Kette: 0x4D03E6F8 → Bit 2, 0x4CFCCF7C → Bit 1,
  0x9D3BFA5C → Bit 8, 0x85FF402F → Bit 4 (`or [rbx+0xA],cl` 0x1426D0E0B). Danach H+9 Bit 0x20/0x10 (Tag 0x53B8144E),
  `[r8] |= 4` bei Tag 0xF534A97E.
- **0x141F9DFE0** (Aufruf 0x14128F96A): Knochen-Hash des Teils [E+0x68] (0x140302820): skel_l_upperarm/l_forearm/
  **SKEL_L_HAND (A49BBD43)** → Bit 1; skel_r_upperarm/r_forearm/**SKEL_R_HAND (B35ABA83)** → Bit 2; Bedingung
  Schadensart 4/5/6 (0x140DBC1B0) und `[0x1406B8D70(0x144FAB120(ped))+0x31] == 1`. Setzt zusätzlich **H+0xC Bit 0**
  (= Wahrscheinlichkeit 1,0), H+0xB |= 0x10.
- 0x1426D22A0 (0x1426D2390) setzt nur H+0xA Bit 0x20 (nicht 1/2/4/8).
**Teilstück-Nummern** (0x141A99A80, Tag → Teilstück): 3 = 4CFCCF7C, 4 = 72756AF6, 5 = 8F1C3F76 | 6 = 4D03E6F8, 7 = 23396E61,
8 = 0A143295 | 9 = 85FF402F, 10 = D203C972, 11 = 6E61B8F5 | 12 = 9D3BFA5C, 13 = 2371BF1D, 14 = 14673419; 1 = 9F385242 (Kopf).
→ 3/6/9/12 = jeweils das **oberste (rumpfnahe) Teilstück** der vier Gliedmaßen. Bit 1 = **linker Arm** (Glied 0),
Bit 2 = **rechter Arm** (Glied 1) (aus den Knochen-Hashes in 0x141F9DFE0). Bit 4/8 = Beine (Glied 2/3).
Die Bits fügen also das Teilstück hinzu, **auf dem der Treffer liegt**, wenn es selbst ein Glied-Ansatz ist – keine
„zusätzlichen“ Glieder.
**E+0x40 = Entfernung (m), nicht Schaden:**
- 0x14172B530 schreibt E+0x40 (6. Arg von 0x14172B3D0). Explosion 0x144BBD8D0: Wert aus 0x141091AD0 =
  `|Punkt − info+0x1D0|` (rsqrt-Newton), E+0x44 = Entfernung / [info+0x6C] (Radius). 0x14172B160: ebenfalls
  `|info+0x1D0 − Ped-Pos|`. 16 von 17 Aufrufern von 0x141F9ED70 übergeben **FLT_MAX** (0x7F7FFFFF).
- 0x1417AB9F0: kein Eintrag mit Grenze > Wert → **0** (0x1417ABA34). Gore-Stufen = **Reichweiten-Stufen**; FLT_MAX → Zuwachs 0.
- Schaden steht in **E+0x70** (= info+0x1F8, 0x14152DA2F; Kollisionen übergeben 1000,0 = 0x447A0000, 0x14382A886).
  Korrektur zu Lesung 2: „E+0x40 = Schaden“ war falsch.
**Fahrzeug-Abriss läuft doch in 0x1426D7BA0:**
- Waffe beim Zusammenstoß: 0x143BAF0C0 (aus Kollisions-Handler 0x1438289A0, 0x143828EED): Gegner-Typ `[e+0x30]==2`
  → **0x2335D2E1**, sonst 0x4C9EF866 (0x143BAF341).
- Zähler können sich dabei **nicht** bewegen: [W+0x68] = 0 → 0x1417AB9F0 gibt 0 zurück (0x1417AB9F3) → `add 0`.
  Unsere Zähler-Messung beweist also **nicht**, dass 0x1426D7BA0 nicht lief.
- 0x1426D8260 `call 0x1426DFFE0` = eigene Fahrzeug-Wahrscheinlichkeit, nur für Waffe 0xCEF2385B / **0x2335D2E1** /
  0x4C9EF866 (0x1426E0055). Bedingungen: info+0x230 & 0xE; kein Ausschluss über 0x144DB7B80→0x1401781C0;
  `[info+0x1F8] > 1,0`; info+0x230 & 0x10 (Treffer-Teil vorhanden); 0x1450F21C0(ped) ≠ 0. Formel mit x = [info+0x324]:
  `x ≤ 35 → p = 0,25`; sonst `p = 0,5 + 0,45 · min(1, (x − 35) / 465)` (Konstanten 35,0 @0x14615BC14, 0,00215 / −0,0753,
  0,45, 0,5, 0,25 @0x146159CA4).
- Wurf (0x1426D8269–0x1426D82A7): nur wenn `dil == 1`; `r = (LCG & 0x7FFF) · (1/32767)` (0x14615A2AC);
  `p > r` → Abriss. dil = `(0x141365D70(ped) ≥ 5) && !Masken-Bit 36 && [rsp+0x46]`.
- Abriss: Teil H+0x48 ohne Tag 0x169C62D9 → `0x1433A8D00(Maske, H+0x48, 0, 1)` (0x1426D8506); mit Tag 0x169C62D9 →
  Bein-Teilstück 0x13 oder 0x15 je nach näherer Wade (skel_r_calf D1BD2D01 / skel_l_calf AF6F89C0, 0x1426D86DB).
- Signaturen (je 1 Treffer im ganzen Image geprüft):
  - Fahrzeug-Wurf: `81 E1 FF 7F 00 00 C5 F2 2A C1 C5 FA 59 05 09 20 A8 03 C5 F8 2E F8 0F 86` (0x1426D8291), disp32 bei +14
    (0x1426D829F), nächster Befehl 0x1426D82A3.
  - p-Grundwert 0,25: `C5 FA 10 05 ?? ?? ?? ?? C5 F8 28 74 24 30 48 83 C4 48 5B 5F 5E 41 5E C3` (0x1426E010F), disp32 bei +4,
    nächster Befehl 0x1426E0117.
  - Waffen-Prüfung: `3D 5B 38 F2 CE 74 07 3D E1 D2 35 23 75 0E` (0x1426E0055).
**Andere Aufrufer von 0x1433A8E00/0x1433A8D00** (geprüft, kein Fahrzeugweg): 0x144C93E10 (Bitliste [x+0x30], vtable
0x14670C4B0, Befehl/Netz), 0x144BC47B0 (verzögerte Aufträge, info+0x81 Bit 0x10), 0x141E47340 (Kopf-Explosion bei
Kugel-Waffen, Wahrscheinlichkeit 0x1432EEB00).

### Vermutung
- x = [info+0x324] = Aufprall-Stärke (Impuls/Masse-Wert) → schwere Fahrzeuge > 35 → höhere p (Panzer „fast immer“).
  Schreiber nicht gefunden.
- dil-Bedingung (`0x141365D70 ≥ 5`) = Ped liegt schon/ist Ragdoll → erklärt „langsam überfahren ja, Anfahren 40–90 km/h nie“.
- Bit 4 = linkes Bein, Bit 8 = rechtes Bein (Symmetrie zu den Armen, Tag-Namen nicht geknackt).
- Entity-Typ 2 = Fahrzeug, 0xCEF2385B / 0x4C9EF866 = weitere Kollisionsarten (Namen nicht geknackt).

### Empfehlung (Kevin entscheidet)
- **Fahrzeug ×3 (eine 4-Byte-Änderung, nur Fahrzeug/Objekt-Kollisionen):** disp32 bei 0x1426D829F `09 20 A8 03` →
  `CD BB A8 03` (zeigt auf vorhandene .rdata-Konstante 1e-5 @0x146163E70 statt 1/32767). Wurf-Wert dann 0…0,328 statt 0…1
  → jede p wird ×3,05 (ab p ≥ 0,33 immer). Vorher prüfen: Bytes == Original. Rückweg: Original zurückschreiben.
  Preis/Risiko: `.text` schreiben (VirtualProtect), Code-Integritätsprüfung nicht untersucht; wirkt nicht auf Kugeln/Explosionen.
- Alternative nur für „leichte“ Fahrzeuge (x ≤ 35): disp32 bei 0x1426E0113 `8D 9B A7 03` → `AD 9B A7 03` (0,25 → 0,75 @0x146159CC4).
- **Explosion + Glied-Bits:** kein Datenweg. Bits kommen nur aus Tag/Knochen des getroffenen Teils und sind für
  Schadensart 7 im Code gesperrt (0x1426D0B3E). Explosion trifft ohnehin skel_root. Nur-Explosion ginge nur mit Code-Höhle
  [eigene Lösung] – nicht empfohlen.

## 7. Lesung: warum Anfahren 40–90 km/h nie abtrennt (11.12.2026)
(capstone + pefile, Wegwerf-Skript `t.py` aus abgebrochenem Lauf nachgeprüft und weiterbenutzt, danach gelöscht. Nur gelesen.)

### Belegt (im Code gesehen)
**Kern: die Fahrzeug-Chance verlangt, dass der Ped beim Aufprall SCHON in Zustand 3–6 ist.**
- 0x1426DFFF6 `test byte [info+0x230], 0xE` / `jne` (sonst p = 0). info = `[E+0x28]`.
- info+0x230 wird in **0x14152DAD0** aus dem **getroffenen Ped** (Typ `[ent+0x30]==3`) als Schnappschuss gebaut, wenn das
  Schadens-Info entsteht (Kollision: 0x14382A8AE → 0x14152D830 → 0x14152D9B0 → 0x14152DAD0):
  Bit 0x1 = 0x1400C0280(ped), **Bit 0x2 = Zustand ∈ {5,6}** (0x144E23920), **Bit 0x4 = Zustand == 4** (0x144E71090),
  **Bit 0x8 = Zustand == 3** (0x144EB1320). Zustand = Byte-Tabelle `[0x147C331D8][id & 0x1FFFF]` (0x144E23950),
  als Ganzes neu aufgebaut in 0x142DB2CC0.
  → `& 0xE` ≠ 0 ⇔ Ped-Zustand ∈ {3,4,5,6} **im Moment des Zusammenstoßes**. Erster Aufprall auf stehenden/laufenden Ped
  → p = 0 → Würfel (auch ×3) kann nie treffen. Liegt der Ped schon (zweiter Kontakt, Reifen drehen) → p > 0. Passt zu
  allen drei Spieltests.
- info+0x230 Bit 0x10 = „Treffer-Teil vorhanden“ (0x14152D950: gesetzt wenn 7. Arg ≠ 0). Kollision 0x14382A88E übergibt
  `lea [rsp+0x1A0]` → **gesetzt**. info+0x1F8 = Schaden (0x14152DA2F, aus 5. Arg) = **1000,0** (0x14382A886) → `> 1,0` erfüllt.
  Teil info+0x1C8 = Kontakt-Teil der Kollision (`[rsp+0x78]`, 0x14382A85B → 0x14152DA58).
- Frühausstieg 0x1426E0036: Komponente da && Zustand == 3 && `[C+0x14] & 4` → p = 0 (betrifft stehende Peds nicht).
- Konstanten nachgeprüft: 1,0 @0x145FC6ED8, 35,0 @0x14615BC14, 0,00215 @0x146161888, −0,0753 @0x14616188C,
  0,45 @0x14615D09C, 0,5 @0x145FC6EDC, 0,25 @0x146159CA4. Formel der 6. Lesung stimmt.

**dil / [rsp+0x46] (Frage 1) – Korrektur zur 6. Lesung:**
- `cmp eax,5` (0x1426D8071) prüft **nicht** 0x141365D70, sondern den letzten Aufruf davor: **0x1414FD870(id)** =
  `[[C+0x20]+0xB4]` (C = Komponente 0x144DB7B80, Standard 6 ohne Komponente). Stufe 0–6, andere Leser vergleichen mit
  3/4/5/6 und kappen mit `[[C+0x20]+0xB0]` (0x141FC7910). Bedeutung nicht geknackt.
- dil = `(Stufe ≥ 5) && !Masken-Bit 36 ([r12] = 4. Arg, Startwert 0x2140 aus 0x14128F11D) && [rsp+0x46]`.
- [rsp+0x46] = A | B | `(H+8 & 0x14)` (0x1426D8044, 0x1426D8104):
  - A = 0x141365D70(ped) = Gesundheits-Komponente da, `0 < Gesundheit ≤ Y` und nicht tot. Gesundheit = `[[X+0x68]+0x40]`
    (0x144E3FA80; ≤ 0 = tot, 0x144E3FA60), Y = 0x1407BC500(ped) (Typ 3) = Verletzt-Schwelle [Vermutung zum Namen].
  - B = 0x144E23920 = Zustand ∈ {5,6}.
  - H+8 Bit 4 = **dieser Treffer tötet** (0x1426D372C, wenn 0x141034010(neue Gesundheit) = `x ≥ 0,0001` falsch);
    H+8 Bit 0x10 = **auf Verletzt-Schwelle geklemmt** (0x1426D3503: Gesundheit = Y − 0,1). Geschrieben in 0x1426D22A0;
    Reihenfolge belegt: 0x141F9ED70 → 0x14161DAD0 → 0x1426D22A0 (0x141F9EE07), danach `jmp 0x141C06840` (0x141F9EE1B)
    → 0x1426D7BA0, **dasselbe H**.
- dil sperrt **jedes** Gore, nicht nur den Fahrzeug-Wurf: `jne 0x1426D9560` überspringt auch den Zähler-Weg 0x1426D86E0.
  Für Kugeln öffnen es dieselben Bits (tödlich/verletzt) – darum kein Unterschied Kugel/Fahrzeug an dieser Stelle.

**Frage 2:** info+0x324 – 18 Schreibstellen im Image (z. B. 0x140C5BC24, 0x14126F8C8), keine sicher dem Info-Objekt
zugeordnet → offen. Für den Befund unerheblich (p = 0 kommt vorher).
**Frage 3:** Teil = Kontakt-Teil der Kollision (siehe oben), nicht skel_root (skel_root-Ersatz nur bei „kein Teil“).
**Frage 4:** 0x1433A8D00/0x1433A8E00/0x1433AB0B0 in dieser Lesung nicht neu gelesen (6. Lesung: keine Fahrzeug-Sonderregel;
0x1433AB0B0 = Leichen-Sperre, vom Mod schon gepatcht).

### Vermutung
- Zustände 3–6 = Ragdoll/Physik-Zustände (5/6 eher sterbend/tot). Grundlage: Spieltests + Zustand 6 wird nach dem Gore
  (0x141C06AE3) gesondert behandelt. Nicht im Code benannt.
- Beim tödlichen Anfahren ist dil = 1 (H+8 Bit 4 über den Normalweg 0x1426D3470). Offen: Sonderweg `E+0x10 & 2`
  (0x1426D33BF) setzt stattdessen nur Bit 8 → dann bliebe dil = 0. Erst der Test zeigt es.
- Panzer: mehr Folgekontakte mit dem schon liegenden Ped (und vermutlich größeres x) → „öfter“.

### Empfehlung (Kevin entscheidet)
- **Patch A (1 Byte, empfohlen):** 0x1426DFFFC Bit-Maske `0E` → `1E` (Datei-Offset 0x26DF3FC).
  Signatur (genau 1 Treffer im Image): `F6 81 30 02 00 00 0E 75 08 EB 67` bei 0x1426DFFF6, Byte +6.
  Wirkung: Bedingung gilt auch mit Bit 0x10 („Treffer-Teil vorhanden“), das ohnehin bei 0x1426E00A2 Pflicht ist →
  Zustand 3–6 wird für das Info-Objekt nicht mehr verlangt. Fall „kein Info“ (r9b & 0x34) bleibt unverändert.
- **Patch B (Alternative, 1 Byte):** 0x1426DFFFD `75` → `EB` (immer weiter, wenn Info da). Gleiche Signatur, Byte +7.
- Nebenwirkungen: 0x1426DFFE0 hat genau einen Aufrufer (0x1426D8260) und liefert für alle Waffen außer CEF2385B / 2335D2E1 /
  4C9EF866 weiter 0 → **Kugeln und Explosionen unverändert**. Nicht tödliche Rempler trennen weiter nichts (dil braucht
  tödlich/verletzt). Mit Würfel ×3 wird jeder tödliche Aufprall fast sicher (p 0,25…0,95 ×3 = 0,75…1,0) ein Teil
  abtrennen, auch langsam, wenn er tötet → evtl. Würfel auf ×1 zurück (Kevin entscheidet).
- Risiko: `.text` schreiben wie beim Würfel-Patch; Code-Integritätsprüfung nicht untersucht. Rückweg: Byte zurück.
  Vorher prüfen: Byte == Original.
- Bleibt auch mit Patch A nichts ab → dil (Sonderweg Bit 8 oder Stufe < 5) ist die zweite Sperre; die geht nur mit Code-Höhle
  [eigene Lösung], nicht mit einem Byte.

## 8. Lesung: Chance-Werte und Wurf-Konstante für v0.10.0 (11.12.2026)
(capstone + pefile, Wegwerf-Skripte gelöscht. Nur gelesen.)

### Belegt (im Code gesehen)
- **Patch A nachgeprüft:** `F6 81 30 02 00 00 0E 75 08 EB 67` genau 1 Treffer im ganzen Image (0x1426DFFF6), auch mit
  `??` an Stelle des Masken-Bytes. rcx (1. Arg) und r14 (5. Arg, `[rsp+0x90]`) von 0x1426DFFE0 sind **dasselbe**
  Info-Objekt: Aufrufer 0x1426D824C `mov rcx,[r14+0x28]` (r14 = E) und 0x1426D825B `mov [rsp+0x20],rbp`, rbp = 9. Arg
  von 0x1426D7BA0 (`[rsp+0x2D0]`) = `[E+0x28]` (0x141C0694A → `[rsp+0x88]` → 0x141C06ACA / 0x141C06D3C).
  → Maske 0x1E lässt genau die Fälle durch, die bei 0x1426E00A2 (Bit 0x10 Pflicht) ohnehin weiterkommen.
- **Werte von p (0x1426E00BC–0x1426E0117):** x = `[info+0x324]`; `x ≤ 35` (auch NaN) → 0,25; sonst
  `t = 0,00215·x − 0,0753`, `t < 0` → 0,5, sonst `0,5 + 0,45·min(1, t)`. Kleinster Wert ≠ 0 ist also **0,25**.
- **info+0x324 = Treffersatz+0xE4:** Info-Konstruktor 0x140ECB270 baut bei info+0x240 ein Unterobjekt (0x1454CD380,
  setzt +0xE0..+0xE7 = 0 bei 0x1454CD422). 0x14152D950 (Bit 0x10 setzen) baut aus dem übergebenen Treffer einen
  Zwischensatz (0x14122A6B0, setzt +0xE0..+0xE7 = 0 bei 0x14122A758; 0x140E4BB70 schreibt +0xE4 nicht) und kopiert ihn
  nach info+0x240 (0x1454F9DD0, kopiert +0xD8..+0xE7 bei 0x1454F9F74). Der Kollisions-Handler 0x1438289A0 (Info auf
  dem Stapel, `[rsp+0x3D0]`) und 0x14152D830 schreiben info+0x324 nicht.
  → Beim Verlassen des Kollisions-Handlers ist x = 0,0.
- **Wurf:** `vucomiss p, r; jbe <nein>` mit `r = n · k`, n = 0..32767. Mit k = 1e-5 ist r ≤ 0,32767: p = 0,25 gewinnt bei
  n ≤ 25000 → 25001/32768 = **76,3 %**; p ≥ 0,5 immer.
- **Konstante 1e-6:** 0x145FC6F00 (.rdata, 4-Byte-ausgerichtet, Bytes `BD 37 86 35`), von 2683 skalaren
  Float-Befehlen gelesen (120 davon `vmulss`, z. B. 0x140003571). Mit k = 1e-6 ist r ≤ 0,0328 < 0,25 → p ≥ 0,25 gewinnt
  **immer**; p = 0 (Kugeln, Explosionen) verliert weiter immer (`0 ≤ r` → jbe). Neuer disp32 bei 0x1426D829F:
  Ziel − 0x1426D82A3 (Verschiebung gegenüber dem Original −0x1933AC).
- larp lädt das Image mit denselben RVAs (shvi.log 11.12. 13:01: `fahrzeug-x3: an, larp-image-…+0x26D829F`).

### Vermutung
- x bleibt bis zur Abfrage 0 (kein späterer Schreiber gefunden; 18 Float-Schreiber auf `+0x324` und 110 auf `+0xE4` im
  Image, keiner sicher diesem Objekt zugeordnet) → Fahrzeug-Chance im Spiel praktisch immer 0,25. „Schwere Fahrzeuge
  öfter“ käme dann nur aus mehr Folgekontakten, nicht aus x.

### Umsetzung v0.10.0
- `fahrzeug_immer=1`: Byte 0x1426DFFFC `0E` → `1E`. `fahrzeug_wurf=voll`: disp32 0x1426D829F → 1e-6; `=3` → 1e-5.

## 9. Lesung: warum v0.10 beim Anfahren nichts abtrennt – der eigene Abriss der Kollision (11.12.2026)
(capstone + pefile, Wegwerf-Skripte gelöscht. Nur gelesen.) Anlass: Test Kevin 11.12. 14:37–14:38 mit v0.10 (beide
Patches „an“ im Log), NPCs mit bis ~340 km/h angefahren, 4 Tode (`2335D2E1` ×3, `4C9EF866` ×1), kein Glied ab.

### Belegt (im Code gesehen)
**Keine Obergrenze beim Fahrzeug:** 0x1426DFFE0 prüft nur `[info+0x1F8] > 1,0` (0x1426E0097); die Formel steigt mit x bis
0,95 (`min(1, …)`, 0x1426E00E8). Schaden der Kollision ist fest 1000,0 (0x14382A886), unabhängig vom Tempo. Die
Stufen-Obergrenze (0x1417AB9F0) gilt nur für Waffen mit Gore-Tabelle; Fahrzeug-„Waffen“ haben keine ([W+0x68] = 0).
**Sonderweg `E+0x10 & 2` kommt bei Kollisionen nicht vor:** E+0x10 = info+0x1E8 (0x144BBDD01 → 0x14172B551), das ist
info+0x1E0 (0x144BBD95E, ggf. | 0x200) = Flags des Erzeugers (0x14152DA51). Der Kollisions-Handler übergibt 0
(0x143828E81) bzw. 0x800000000000 (0x14382A813) → Bit 1 nie gesetzt. Tödlicher Treffer im Normalweg setzt H+8 Bit 4
(0x1426D372C). Die Vermutung der 8. Lesung (Bit 8 statt 4) ist für Kollisionen damit widerlegt.

**Kollisionen haben einen eigenen Abriss, außerhalb der Gore-Entscheidung 0x1426D7BA0:**
- Handler 0x1438289A0, getroffener Ped (Typ 3, 0x143828BCA) nur bei `|Aufprall| > 15,0` (0x143828DDB, Wert = 5. Arg
  = `[Kontakt+0x5C]` aus 0x14382FF91; Einheit nicht belegt).
- 0x14382A8DA: Komponente 0x1450F21C0(ped) (ECS-Zeile +0x38, Pool +0x380/+0x388) muss da sein.
- 0x14382A8F3: **0x142D7B1D0(Komp, Kontakt-Teil)** = „abtrennbar“: ≥ 500 ms seit `Komp+0xA60` (0x142D7B1F1, Hilfsroutine
  0x144DC06C0 = ms seit, Zeit u32 @0x14ABBEF40), Teilstück 0x141A99A80(Teil, 0) ≠ 0x40, Freigabe 0x1433A9680,
  Teil-Sperrbits 0x144EF6280 (+0x2E/+0xBA) nicht gesetzt.
- 0x14382AF4B–0x14382AF87: Wurf `0,2 ≥ LCG·1/32767` (0,2 @0x146159F8C) → 20 % ganzes Glied (0x141A99A80 Modus 1:
  Glied-Tags → 0xF/0x11/0x13/0x15, Unterteil-Tags → 0x10/0x12/0x14/0x16), sonst das getroffene Teilstück (3..14, Kopf 1).
- 0x14382AFB0 `0x1433A8D00` → Maske; 0x14382AFCC **info+0x158 = Maske**; 0x14382AFD4 **Komp+0xA60 = jetzt**;
  edx = 0x1000 → 0x14382A99B `0x141AC9120(info, 0x1000)` → Auftrag mit `info+0x80 |= 0x1000` (0x141AC9278).
- **Auftrags-Abarbeiter 0x144BC4887:**
  `test byte [info+0x81],0x10; je kein` → `test byte [Auftrag+0x568],4; jne ab` → **`test byte [info+0x230],2; je kein`**
  (0x144BC489D) → Maske info+0x158 (0x144BC49B9) → 0x1433A8E00 (0x144BC4B1B, Variante 0x144BC4C1D).
  info+0x230 Bit 2 = Ped-Zustand ∈ {5,6} beim Bau des Info (0x14152DAD0 / 0x144E23920, 7. Lesung).
  → **Das Spiel bereitet den Abriss beim ersten Aufprall vor, verwirft ihn aber, wenn der Ped beim Aufprall noch nicht
  im Zustand 5/6 war.** Überfahren eines liegenden/sterbenden Peds geht, Anfahren eines stehenden nie – passt zu allen
  Tests seit v0.7. v0.9/v0.10 haben nur den Wurf in der Gore-Entscheidung geändert, nicht diesen Weg.
- Wer das Auftrags-Flag 0x1000 setzt (alle 30 Aufrufer von 0x141AC9120 geprüft): nur 0x14382A99B, 0x142D79AEE
  (0x142D78DD0), 0x142D8B257/0x142D8C020 (0x142D8AEE0), 0x1424FE4B7 (0x1424FC9B0) – alle hinter 0x142D7B1D0
  (Aufprall-Abriss), 0x142D78DD0/0x142D8AEE0 erzeugen selbst `2335D2E1` (0x14033D4D0). Kugeln bauen keinen Auftrag
  (0x141F9ED70 direkt), Explosion übergibt 0 (0x141A6C241). 0x142B8248A (0x10200), 0x143BAE0C3 (0x200/0x400/0x800/
  0x8000), 0x144696DD9 (0x4200), 0x143CA170F (0x2000) haben kein 0x1000.
- Signatur (genau 1 Treffer im ganzen .text, auch mit `??` am Masken-Byte):
  `F6 81 81 00 00 00 10 0F 84 ?? ?? ?? ?? F6 86 68 05 00 00 04 75 0D F6 81 30 02 00 00 ?? 0F 84` (0x144BC4887),
  Masken-Byte +28 = 0x144BC48A3 (Datei-Offset 0x4BC3CA3), Original `02`.
- Messbausteine (je 1 Treffer): 0x1450F21C0 `89 C8 25 00 00 3E 00 3D 00 00 06 00 75 ?? 81 E1 FF FF 01 00 0F AF 0D … 83 C1
  38 … 48 0F AF 81 88 03 00 00 48 03 81 80 03 00 00 C3`; 0x144DC06C0 `8B 15 ?? ?? ?? ?? E9 05 00 00 00 CC CC CC CC CC 89 C8
  F7 D8 39 D1 F7 D1 0F 47 C1 01 D0 C3` (disp +2 → 0x14ABBEF40); 0x144E23950 `81 E1 FF FF 01 00 81 F9 FF FF 01 00 74 0C 48 8B
  05 ?? ?? ?? ?? 0F B6 04 08 C3` (disp +17 → 0x147C331D8).

### Vermutung
- Auftrag+0x568 Bit 4 ist ein zweiter Weg in den Abriss; Schreiber nicht gefunden (Block wird nur als Ganzes kopiert,
  0x144BC3F05). Falls beim Anfahren ein Abriss vorbereitet wurde, war das Bit in Kevins Test nicht gesetzt.
- Ob der Kontakt beim Anfahren mit 340 km/h ein Glied-Teil ist (sonst bereitet 0x142D7B1D0 nichts vor), ist nicht
  gelesen – genau das zeigt die Messung (`abriss_vorbereitet=ja/nein`).
- Warum der Fahrzeug-Wurf in der Gore-Entscheidung (v0.10) nichts bringt, bleibt offen (dil-Stufe `[[C+0x20]+0xB4] ≥ 5`
  nicht gemessen); für den Abriss beim Anfahren ist er nach dieser Lesung nicht der Weg.

### Umsetzung v0.11.0
- `fahrzeug_aufprall=1`: Byte 0x144BC48A3 `02` → `12` (Bit 0x10 = „Treffer-Teil vorhanden“, bei jeder Kollision gesetzt,
  0x14382A88E → 0x14152D976). Preis: hier fragt das Spiel nicht nach „tödlich“ – ein harter Aufprall (> 15,0) kann
  auch einem Überlebenden ein Glied nehmen.
- `messung_fahrzeug=1`: je Ped Komp+0xA60 lesen (neu = Abriss vorbereitet), Zustand vor dem Tod, Spieler-Tempo.

## 10. Lesung: was nach dem Auftrag 0x1000 passiert – Knochen ja, Glied nein (11.12.2026)
(capstone + pefile, Wegwerf-Skripte gelöscht. Nur gelesen.) Anlass: Test Kevin 11.12. 15:05–15:08 mit v0.11
(`fahrzeug-aufprall: an … gelesen 12`): 10× `aufprall-abriss vorbereitet` bei 62–341 km/h, 4 Tode `2335D2E1` mit
`abriss_vorbereitet=ja`, kein Glied ab; zweimal schauen Knochen aus einem Körperteil.

### Belegt (im Code gesehen)
**Abriss-Satz R** (Konstruktor 0x141BFC6F0): R+0 Ped-Id, R+0x50 Teil, R+0x60 Maske (u64), R+0x68 = 0xE4DF46D5
(Gore-Datensatz-Hash), **R+0x6C/+0x6D/+0x6E = 0**. Auftrags-Abarbeiter: R = rsp+0x90 (0x144BC47F4), 0x141BFC6F0(R)
(0x144BC48B2), R+0x60 = info+0x158 (0x144BC49B9), dann 0x1433A8E00(Objekt, R) (0x144BC4B1B / 0x144BC4C1D).
Gore-Entscheidung (Kugeln, Explosionen, Fahrzeug-Wurf): R = rsp+0xE0, **R+0x6D = 1** (0x1426D7D8B, eindeutig).

**0x1433A8E00 (Abriss ausführen):** Ped aus R+0 (sonst nichts), Maske R+0x60 ≠ 0, Freigabe 0x1433A9680 (außer R+0x6E).
Schleife über die Teile 0..23 (Liste 0x1463FA6C0 = 0,1,…,23), je gesetztem Masken-Bit r13:
- r13 ≤ 1 (Kopf): eigener Weg (Tags 0x378AD10C/0x2F9EEF6E, Kopf-Sperrbits 0x144EF6280 +0x2E/+0xBA Bit 0x20).
- 3 ≤ r13 ≤ 0x16: Sperrbits 0x144EF6280 +0x2E/+0xBA Bit 0x40 → überspringen. Dann
  - R+0x6D == 1 (Gore-Entscheidung): 0x1433A9730(Objekt, r13, R+0x68, Ped) (0x1433A909E);
  - R+0x6D == 0 (**Aufprall**): 0x1433A9B50(Objekt, r13, R) (0x1433A93F8) = zusätzlich 0x145044930(Typ, Id) muss
    falsch sein, dann dieselbe 0x1433A9730, danach optional Teil-Modell/Knochen-Arbeit (0x142D92C70 je Knochen der
    Teil-Daten +0x48, Modell [Teil-Daten+0x68]); Rückgabe 1, sobald 0x1433A9730 durch ist (0x1433AA5D2).
  - Erfolg → Bit bleibt in rbx; **nur für r13 ≥ 0xF** zusätzlich 0x140997150 → 0x145028560 → 0x144F82240(…, Winkel
    45°–60° zufällig: 45,0 @0x146159B90, 60,0 @0x146159AE0, ×π/180 @0x146159B38, 2) (0x1433A940B–0x1433A94BC).
- r13 == 0x17: eigener Weg (0x140997150 mit 0x17).
- Ende: 0x141328020 + **0x145CEEFC0(Ped, Maske) = D+0x180 |= angewendete Teile** (0x1433A9632; D = [Komp+0x20],
  Komp = 0x145049640(Id), gleicher Code wie 0x144DB7B80); bei rbx ≠ 0 Ereignis 0x145895480(R) (virtuell).
- 0x1433A9730 (Prüfung je Teil): Ped-Tags verbieten einzelne Teile (z. B. 0xE44451CC für 4/5/0xF/0x10, 0xEE21E2CB für
  7/8/0x11/0x12, 0x4D88DE50 für 0xA/0xB/0x13/0x14, 0x5B065133 für 0xD/0xE/0x15/0x16), 0x1452DF110, Teil-Daten
  0x140997150(r13, Ped, R+0x68) ≠ 0.

**Welches Teil der Aufprall abtrennt (0x14382AF4B–0x14382AFB0):**
- `setae dil` = `0,2 ≥ LCG·1/32767` → dil = 1 in 20 %. 0x145ECB060(1) = zweiter Wurf → Verschiebung 1…4
  (Schwellen-Konstanten in 0x145ECB06E/0x145ECB0A7/0x145ECB0B7). 0x1433A8D00(R, Kontakt-Teil, Verschiebung, dil):
  Teil = 0x141A99A80(Teil, dil); 0x145874BB0(R, Teil, Verschiebung).
- dil = 1 → ganzes Glied/Unterglied (0xF..0x16). 0x145874BB0: Teil − 3 ≥ 12 → 0x141B77B50 = Bit setzen, **keine
  Verschiebung**.
- dil = 0 → getroffener Abschnitt (3..14, je Glied drei: 3/6/9/12 rumpfnah, 4/7/10/13 Mitte, 5/8/11/14 Ende);
  0x145874BB0 **ersetzt** die Maske je nach Verschiebung durch den Nachbar-Abschnitt (Bitgruppen 0x1248 / 0x2490,
  Verschiebung 1…4 → −2…+2 Abschnitte, z. B. rumpfnah + 3 → Mitte, + 4 → Ende).
- Gore-Entscheidung zum Vergleich: Fahrzeug-Wurf 0x1426D8506 `0x1433A8D00(R, Teil, 0, 1)` = **immer ganzes Glied**
  (dieser Weg gab Kevin mit v0.9.1 „ganzes Bein ab“); Zähler-Weg (Kugeln/Explosionen) 0x1426D8ABC `(R, Teil, 0, 0)` =
  getroffener Abschnitt ohne Verschiebung.
- Konstanten nachgeprüft: 0,2 @0x146159F8C (`CD CC 4C 3E`), 1/32767 @0x14615A2AC, 1,0 @0x145FC6ED8, 0,5 @0x145FC6EDC.
  float32: 32767 · (1/32767) = 1,0 genau → mit Schwelle 1,0 gilt `1,0 ≥ Wurf` immer (`setae` bei Gleichheit wahr).
- Signatur (genau 1 Treffer in .text): `48 8B 05 ?? ?? ?? ?? C5 FA 10 0D ?? ?? ?? ?? 89 C1 48 C1 E8 20 48 69 C9 A7 FA DC
  5C 48 01 C1 48 89 0D ?? ?? ?? ?? 81 E1 FF 7F 00 00 C5 EA 2A C1 C5 FA 59 05 ?? ?? ?? ?? C5 F8 2E C8 40 0F 93 C7`
  (0x14382AF4B), disp32 der Schwelle bei +11 (0x14382AF56), Befehlsende +15.
- Teile-Maske lesbar (Messung): 0x144DB7B80 eindeutig: `idx = (Id>>17)&0x1F; E = 0x14ABBF3B0 + idx·0x238; n = u32[E+0x14];
  col = u8[E+0x4D]; slot = u16[[E+0x20] + ((Id&0x1FFFF)·n + col)·2]; Komp = [[E+0x30]+col·16] + slot·[[E+0x30]+col·16+8]`;
  Maske = u64 [[Komp+0x20]+0x180].

### Vermutung
- Die Knochen, die Kevin sah, sind der 80-%-Zweig „getroffener Abschnitt“ (Abschnitt weg, Rest des Glieds hängt, Knochen
  sichtbar). Nicht belegt, welche Optik zu welchem Bit gehört; die v0.12-Messung (`aufprall-ergebnis … (stueck|ganzes_glied)`)
  zeigt es zusammen mit Kevins Blick.
- Die übrigen 8 von 10 vorbereiteten Abrissen ohne sichtbare Wirkung: entweder Abschnitt klein/weit weggeflogen, oder
  0x1433A8E00 hat abgelehnt (0x145044930, Ped-Tags in 0x1433A9730, Teil-Sperrbits). Die Messung trennt das: „keins“ = abgelehnt.
- Zerquetschen (Kevins Idee) kommt in diesem Weg nicht vor: keine Abfrage eines zweiten Kontakts zwischen Vorbereitung
  (0x14382AF4B) und Ausführung (0x1433A8E00) gefunden. 0x145044930 (nur im Aufprall-Weg) ist für Peds 0x144E59120
  (Komponente Zeile +0x12, Bitmaske) – Bedeutung offen.

### Umsetzung v0.12.0
- `fahrzeug_ganzes_glied=immer` (Standard): disp32 0x14382AF56 → 1,0 (Verschiebung −0x1930B4 → Ziel 0x145FC6ED8);
  `=halb` → 0,5 (0x145FC6EDC); `=0` Original. Kugeln/Explosionen laufen nicht durch 0x1438289A0.
- `messung_fahrzeug=1`: je vorbereitetem Abriss 1 s später `aufprall-ergebnis … teile_neu=0x… (ganzes_glied|stueck|keins)`.

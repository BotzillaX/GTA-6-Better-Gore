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

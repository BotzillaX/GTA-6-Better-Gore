# Stand: Better Gore

- **Status:** in-arbeit
- **Version:** 0.4.0 – Leichen-Sperre (10 s nach dem Tod) im Spielcode auf ini-Wert, Standard: keine Grenze
- **Angelegt:** 10.12.2026 aus `vorlagen\shvi-plugin`

## Wie es funktioniert
Siehe Kopf von `src/better_gore.cpp` und `recherche-sperre.md`. Ein einziger 4-Byte-Wert (`cmp eax, 10000` in 0x1433AB0B0)
wird beim Start per eindeutiger Signatur gefunden, geprüft (muss 10000 sein) und auf den ini-Wert gesetzt; beim Entladen
zurück. Danach keine Kosten pro Bild (Messung nur mit log=1).

## Nächster Test (v0.4.0)

| Prüfpunkt | Erwartete Log-Zeile | Gefunden | Kevin gesehen | Ja/Nein |
|---|---|---|---|---|
| Mod geladen | `better-gore: geladen v0.4.0` | | – | |
| Patch gesetzt | `leichen-fenster: larp-image-...+0x... 10000 ms -> 2147483647 ms, gelesen 2147483647` | | – | |
| Leiche nach >10 s | `schuss auf leiche ... tot_seit=20.0s ... (ohne mod gesperrt)` | | Teil ab? | |
| Leistung | – | | Ruckler bei vielen Leichen? | |

## Letzter Test v0.4.0 (10.12.2026 20:47–20:55) – BESTÄTIGT
- Patch-Zeile: `larp-image-b99f876b74d4a77f.dll+0x33AB0EF (build 1794606036) 10000 ms -> 2147483647 ms, gelesen 2147483647`.
- Schüsse auf Leichen nach 18–246 s (6 im Log, alle „ohne mod gesperrt“). Kevin: auch nach 40 s gehen Teile ab.
- Granate auf schon zerlegte Leiche: 1. und 2. ohne sichtbare Änderung, 3. riss viel mehr vom Bein weg (Knochen sichtbar).
  [Vermutung] Schadenszähler je Glied erreicht erst nach 3 Granaten die Schwelle 100. Nächstes Ziel: Explosionen ~4x mehr Gore.

## Verlauf der Labortests (10.12.2026)
- v0.1 (20:05–20:13): 58 Schüsse, 31 Tode, 0 Leichen-Treffer über die Schadensspur.
- v0.2 (20:17–20:20): Zielen erkennt 5/5 Schüsse auf Leichen; Hand ab bei 4,8 s, danach nichts. EXPLODE_PED_HEAD ohne Wirkung.
- v0.3 (20:26–20:28): EXPLODE_PED_HEAD an Lebenden: ~100 Schaden, kein Gore → verworfen.
- Kontrolle (20:38–20:41): Polizist: Beine ab bei 0,3 s / 4,3 s nach Tod, Hände bei 24,8 s / 28,3 s nicht → 10-s-Regel.

## Offene Punkte
- Granaten/andere Waffen: Zufallswurf + Schwellen-Tunables 0xBC5858FB / 0xBD9934FF (Standard 100) – erst nach v0.4-Test.
- Messung erkennt nicht jeden Schuss auf Leichen (Zielen-Native), nur Anhaltspunkt.

## Nächster Schritt

| Was | Wer | Reihenfolge |
|---|---|---|
| v0.4.0 testen: Leichen nach >10 s beschießen (Schrotflinte + andere Waffe), auf Ruckler achten | Kevin | 1 |
| Log auswerten: Patch-Zeile, tot_seit je Schuss | Claude | 2 |

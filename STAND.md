# Stand: Better Gore

- **Status:** in-arbeit (Labor)
- **Version:** 0.3.0 (Gegenprobe EXPLODE_PED_HEAD an Lebenden)

Test v0.2 (20:17–20:20): Radfahrer tot 20:19:16, erster Schuss auf Leiche nach 4,8 s → Hand ab (Kevin), Mod-Aufruf
EXPLODE_PED_HEAD ohne sichtbare Wirkung; 4 weitere Schüsse bis 28 s → nichts. Zielen erkannte 5/5, Kamerastrahl lag 2–3 m
daneben. kann_schaden=1, hp=0 unverändert. Knochen 31086 liefert Körpermitte (gilt in VI nicht).
- **Angelegt:** 10.12.2026 aus `vorlagen\shvi-plugin`

## Nächster Test (v0.2.0)

Was wird getestet: Erkennt der Mod Schüsse auf Leichen über den Kamerastrahl, und platzt der Kopf mit EXPLODE_PED_HEAD?
Schaltet das Spiel bei Leichen den Schaden ab (kann_schaden), und bewegt sich ihr Leben noch (hp)?

| Prüfpunkt | Erwartete Log-Zeile | Gefunden (Anzahl) | Kevin gesehen | Ja/Nein |
|---|---|---|---|---|
| Mod geladen | `better-gore: geladen v0.2.0` | | – | |
| Natives da | `gestartet ... kamera=1 zielen=1 kann_schaden=1 knochen_pos=1` | | – | |
| Schuss auf Leiche erkannt | `schuss auf leiche ... -> kopf_platzen=aufgerufen` | | Kopf weg? | |
| Leichen-Schaden | `tod ... kann_schaden=` / `leiche zustand` | | – | |

## Letzter Test

- **Datum:** 10.12.2026 20:05–20:13 (v0.1.0)
- **Stand:** Spiel 1.0.2.1, larp cnf10, ScriptHook VI bfb9a3e
- **Ergebnis:** 58 Schüsse, 31 Tode, **0 Leichen-Treffer** (weder Spieler noch Ped noch Objekt). Die Schadensspur einer
  Leiche ändert sich nie, deshalb wurde EXPLODE_PED_HEAD nie aufgerufen. Häufigster Knochen beim Tod: -230541489.

## Offene Punkte

- Kopf-Knochen-ID in GTA VI (31086 aus GTA V ist [Vermutung]).
- Gliedmaßen und Granaten: erst nach dem Kopf.

## Nächster Schritt

| Was | Wer | Reihenfolge |
|---|---|---|
| v0.2.0 testen: Leichen mit Schrotflinte (Kopf und Körper), Granate auf Leiche | Kevin | 1 |
| Log auswerten: strahl_kopf/kann_schaden/hp | Claude | 2 |

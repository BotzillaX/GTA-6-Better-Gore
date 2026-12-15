# Treffer-Tabelle für v0.17 – Entwurf (15.12.2026)

> **Stand v0.24.0 (15.12.2026):** Die Treffer-Tabelle ist gebaut und von Kevin im Spiel bestätigt. Die Zahlen in den
> Tabellen der Abschnitte 3 bis 6 sind per Skript auf die heutige `treffer-tabelle.ini` gebracht: kopf 40, pistole 33,
> pistole_schwer 50, revolver 43, mp 33, sturmgewehr 67, dmr 117, schrot 84, schrot_zweitmunition 84, mg 83
> (scharfschuetze 100 und anti_material 250 wie zuvor). Der Fließtext (Begründungen, „Probe gegen Kevins Vorgaben“,
> Sonderfälle, offene Entscheidungen) ist der Entwurf vom Vormittag des 15.12. und nennt noch die ersten Zahlen
> (Pistole 10, Schrot 50, Kopf 25). Er bleibt als Herleitung stehen.
>
> **Rechnung der Tabellen (wie die Anzeige der Tasten F2 / F3 im Mod):** Treffer = Punkte-Grenze / Punkte je Schuss,
> aufgerundet. Für Arme und Beine gilt dabei mindestens die Spiel-Schwelle 100 (`treffer_schwelle=0`): unter 100 Punkten
> trennt eine Kugel nichts ab und bricht nichts. Deshalb steht z. B. bei der Hand (Grenze 80) dieselbe Zahl wie beim Fuß
> (Grenze 100). Waffen, deren Tabelle eine Zufalls-Chance hat (Schrot, Revolver, Scharfschütze, MG), können per Zufall
> früher wirken. Das ist nicht eingerechnet. Mit einer anderen Stärke-Stufe (F2 / F3) ändern sich alle Zahlen.

Für Kevin zum Prüfen und Ändern. Die Zahlen stehen in `treffer-tabelle.ini`. Diese Datei erklärt sie und zeigt, was dabei
herauskommt. Nichts davon ist gebaut. Das Spiel wurde nicht gestartet.

Quellen: `recherche-treffer.md` (Mechanik), `waffenliste.tsv` (187 Waffen-Varianten, 20 Gore-Tabellen, Log 15.12.),
`build\shvi-v0.16.2-20261215.log` (Messung). Die Matrix-Tabellen unten sind per Skript aus der ini und der tsv erzeugt,
nicht abgeschrieben.

**Kennzeichnung:** [gemessen] = steht im Log. [belegt] = aus dem Spielcode gelesen. [Vorschlag] = meine Zahl, Kevin
entscheidet. [Annahme] = nicht geprüft.

## 1. So rechnet das Spiel (kurz)

1. Jeder Gegner hat **einen Zähler je Glied**: linker Arm, rechter Arm, linkes Bein, rechtes Bein, Kopf. Hand, Unterarm
   und Oberarm teilen sich also einen Zähler, genauso Fuß, Unterschenkel und Oberschenkel. [belegt]
2. Jeder Treffer zählt Punkte dazu. Treffer **verschiedener Waffen addieren sich** im selben Zähler. [belegt]
3. Wie viele Punkte ein Treffer bringt, steht in der **Gore-Tabelle** der Waffe. Mehrere Waffen teilen sich eine Tabelle.
   Sie haben dann zwingend dieselben Werte. Es gibt 20 Tabellen für 187 Varianten. [belegt]
4. Die Punkte **sinken mit der Entfernung**. Jede Tabelle hat 1 bis 4 Entfernungs-Stufen. Weiter weg als die letzte
   Stufe zählt ein Treffer gar nicht mehr. [belegt]
5. Die Tabelle kennt **kein Körperteil**. Ein Treffer bringt am Kopf gleich viele Punkte wie am Bein. Der Unterschied je
   Körperteil kommt deshalb aus einer **Grenze je Teil**: `Trefferzahl = Grenze(Teil) / Wucht(Waffe)`, aufgerundet.
6. Bei halber Grenze: offener Bruch am getroffenen Glied. Bei voller Grenze: das getroffene Stück ist ab, mit allem
   darunter. Der Kopf hat keinen Bruch. [Vorschlag, Bau über eine neue Höhle laut recherche-treffer.md]
7. Ist ein Stück wirklich ab, setzt das Spiel den Zähler dieses Glieds auf 0. Ein Bruch setzt ihn nicht zurück. [belegt]
8. Folge aus 1: Wer erst 10× auf den Oberschenkel schießt und dann auf den Unterschenkel, hat dort schon 10 Treffer
   Vorsprung. Getrennte Zahlen je Stück gibt das Spiel nicht her.

## 2. Was gemessen ist

| Was | Wert | Stand |
|---|---|---|
| Klose K17, Nähe (1,0–2,8 m) | 14 Punkte je Zähl-Ereignis | [gemessen] |
| Spiel-Schwelle Kopf und Glieder | 100 und 100 | [gemessen] |
| Ereignisse je Pistolenschuss | 104 Schüsse → 114 Ereignisse (1,1 je Schuss). Einzelschüsse: 30× ein Ereignis, 7× zwei, 3× keins | [gemessen] |
| Pistole aus 7,5 m und 10,7 m | 2 Schüsse, Zähler blieb stehen (Tabelle sagt 8). Kann ein Fehlschuss sein | [gemessen, ungeklärt] |
| Kopf-Zähler 112 bei Schwelle 100 | Kopf blieb dran (Gegner war schon tot) | [gemessen, ungeklärt] |
| Alle anderen Waffen | nur die Tabellenwerte aus dem Log, kein Schuss gemessen | offen |
| Schrot: Ereignisse je Schuss | nicht gemessen | offen |

Wichtig: Ein Pistolenschuss zählt manchmal doppelt. „20 Treffer“ in der Tabelle sind deshalb im Spiel eher 18 Schüsse.

## 3. Grenzen je Körperteil [Vorschlag]

Punkte, bis das Teil ab ist. Halbe Punkte = Bruch. Die letzten zwei Spalten zeigen „Treffer bis ab (bis Bruch)“.

| Körperteil | Grenze (ab) | Bruch ab | Pistole 33 | Schrot 84 |
|---|---|---|---|---|
| Kopf | 40 | – | 2 | 1 |
| Hand | 80 | 40 | 4 (4) | 2 (2) |
| Unterarm | 140 | 70 | 5 (4) | 2 (2) |
| Oberarm | 180 | 90 | 6 (4) | 3 (2) |
| Fuß | 100 | 50 | 4 (4) | 2 (2) |
| Unterschenkel | 200 | 100 | 7 (4) | 3 (2) |
| Oberschenkel | 250 | 125 | 8 (4) | 3 (2) |

Begründung:

| Körperteil | Warum diese Grenze |
|---|---|
| Kopf | 40 | – | 2 | 1 |
| Hand | 80 | 40 | 4 (4) | 2 (2) |
| Fuß | 100 | 50 | 4 (4) | 2 (2) |
| Unterarm | 140 | 70 | 5 (4) | 2 (2) |
| Oberarm | 180 | 90 | 6 (4) | 3 (2) |
| Unterschenkel | 200 | 100 | 7 (4) | 3 (2) |
| Oberschenkel | 250 | 125 | 8 (4) | 3 (2) |

Der Rumpf steht nicht in der Tabelle. Er kann im Spiel nicht abgehen.

## 4. Wucht je Waffengruppe [Vorschlag]

Punkte je Treffer aus der Nähe. Die Gruppen sind so geschnitten, wie die Gore-Tabellen im Spiel wirklich liegen.
„Spiel“ = Wert der Tabelle heute.

| Gruppe (ini) | Tabelle(n) | Spiel | Wucht | Kopf | Unterschenkel | Begründung |
|---|---|---|---|---|---|---|
| pistole | 8193A7EC | 14 [gemessen] | **33** | 2 | 7 | Kevins Vorgabe direkt: Kopf 2–3, Bein etwa 20. |
| pistole_schwer | FBBDDDD9 | 35 | **50** | 1 | 4 | .50 ist deutlich stärker als 9 mm. Kopf trotzdem nicht mit 1 Schuss (Kevin: Pistole 1× reicht nicht). |
| revolver | A6601DDB | 25 | **43** | 1 | 5 | .357 liegt zwischen 9 mm und .50. |
| mp | C136448C | 5 | **33** | 2 | 7 | Gleiche Munition wie die Pistole, also gleiche Wucht je Kugel. Die Feuerrate macht die MP ohnehin schneller. Wer das zu schnell findet: Zahl senken. |
| sturmgewehr | 23D20805, 1A798EFE | 20 | **67** | 1 | 3 | Gewehrkugel = doppelte Pistole. Der Spielwert passt, die Tabellen bleiben unberührt. |
| dmr | 5E270EC8 | 20 | **117** | 1 | 2 | Großes Kaliber, Einzelfeuer. Kopf mit 1 Schuss ist hier logisch. |
| schrot | 355266B5 | 20 | **84 je Schuss** | 1 | 3 | Kevins Vorgabe direkt: Kopf 1, Unterschenkel 4, Bruch nach 2. |
| schrot_zweitmunition | AFC59404 | 20 | **84 je Schuss** | 1 | 3 | Zweite Variante von Shotgun und Comshot 12. [Annahme] Flintenlaufgeschoss. Gleiche Wucht wie Schrot. |
| scharfschuetze | FC160F9A, 196BCBA8 | 100 | **100** | 1 | 2 | Der Spielwert passt, die Tabellen bleiben unberührt. |
| anti_material | 432559EC | 100 | **250** | 1 | 1 | Fairview FF-50, [Annahme] .50 BMG. Ein Treffer reißt jedes Teil ab. |
| mg | 0335A6FD | 100, im Mod 800 | **83** | 1 | 3 | Seit v0.17 normale Kugelwaffe (Entscheidung 1, Kevin 15.12.). `mg = unveraendert` = wie v0.16.2 (800 Punkte). |
| explosiv | 4EE33BD6 | 100, im Mod 800 | bleibt | – | – | Bleibt wie in v0.14/v0.16. Nicht anfassen. |
| nahkampf | BC77FF03 | keine Stufen | bleibt | – | – | Zähler bewegt sich nicht. Siehe Sonderfall C. |
| ohne_zuwachs | 6FECAF45 | 0 | bleibt | – | – | Zählt nie. Siehe Sonderfall A. |

Gruppen aus `waffenliste.tsv`, die keine eigene Zeile haben: Wurfwaffen und Werfer stecken in „explosiv“ oder haben keine
Tabelle. Unbewaffnet, Messer, Bälle, Benzinkanister, Coil Shocker und Arras Flasher haben keine Gore-Tabelle (Sonderfall A).
Die Spiel-Gruppe „mg“ (451B04BC) kommt im Log nicht vor. Die beiden MGs liegen in der Gruppe „heavy“ (A27A4F9F).

### Probe gegen Kevins Vorgaben

| Vorgabe | Ergebnis |
|---|---|
| Pistole Kopf: 1× reicht nicht, 2–3× ja | 3 (9 mm), 2 (.50 und .357) |
| Schrot Kopf: 1× reicht | 1 |
| Pistole Bein: etwa 20× | Unterschenkel 20, Oberschenkel 25, Fuß 10 |
| Schrot 4× Bein → Bein zur Hälfte weg | Unterschenkel ab nach 4 Schüssen |
| Bruch bei halber Zahl | Schrot Unterschenkel: Bruch nach 2. Pistole: nach 10 |

## 5. Volle Matrix aus der Nähe

Lesart: Zahl = Treffer, bis das Teil ab ist. In Klammern = Treffer bis zum Bruch. Ist beides gleich, geht das Teil sofort
ab. „Var.“ = Zahl der Varianten dieser Waffe in dieser Tabelle. Gleiche Namen mit mehreren Hashes stehen in einer Zeile.
Die Zahlen gelten, wenn der Zähler bei 0 startet und nur diese Waffe trifft.
Schrot: Werte **je Schuss**. Ein Schuss löst 6 Zähl-Ereignisse aus [gemessen 15.12., Girardi Verro]. Der Mod rechnet
um: Tabellenwert = Wucht / Ereignisse je Schuss, aufgerundet (84 / 6 = 14 je Ereignis).



**Pistolen 9 mm / .38 – 33 Punkte**

| Waffe | Hash | Var. | Tabelle | Wucht | Kopf | Hand | Unterarm | Oberarm | Fuß | Unterschenkel | Oberschenkel |
|---|---|---|---|---|---|---|---|---|---|---|---|
| Duke 1922 | 63701876 | 1 | 8193A7EC | 33 | 2 | 4 (4) | 5 (4) | 6 (4) | 4 (4) | 7 (4) | 8 (4) |
| Girardi ES18 | B46F4EFE | 1 | 8193A7EC | 33 | 2 | 4 (4) | 5 (4) | 6 (4) | 4 (4) | 7 (4) | 8 (4) |
| Girardi ES9 | 362C337E | 1 | 8193A7EC | 33 | 2 | 4 (4) | 5 (4) | 6 (4) | 4 (4) | 7 (4) | 8 (4) |
| Hawk & Little .38 | B0942FB7 | 1 | 8193A7EC | 33 | 2 | 4 (4) | 5 (4) | 6 (4) | 4 (4) | 7 (4) | 8 (4) |
| Klose K17 | 5875B5DC | 2 | 8193A7EC | 33 | 2 | 4 (4) | 5 (4) | 6 (4) | 4 (4) | 7 (4) | 8 (4) |
| Klose K17 MCD | 58A6DAA2 | 2 | 8193A7EC | 33 | 2 | 4 (4) | 5 (4) | 6 (4) | 4 (4) | 7 (4) | 8 (4) |
| Schlamm DRX | 9FCAD864 | 1 | 8193A7EC | 33 | 2 | 4 (4) | 5 (4) | 6 (4) | 4 (4) | 7 (4) | 8 (4) |
| Scorpio Nipper .38 | A0F6D6A7 | 1 | 8193A7EC | 33 | 2 | 4 (4) | 5 (4) | 6 (4) | 4 (4) | 7 (4) | 8 (4) |
| Wortham WCR1 | 40C2BFB8 | 1 | 8193A7EC | 33 | 2 | 4 (4) | 5 (4) | 6 (4) | 4 (4) | 7 (4) | 8 (4) |

**Schwere Pistolen .50 – 50 Punkte**

| Waffe | Hash | Var. | Tabelle | Wucht | Kopf | Hand | Unterarm | Oberarm | Fuß | Unterschenkel | Oberschenkel |
|---|---|---|---|---|---|---|---|---|---|---|---|
| Fairview Kalinga .50 | 29EB8AE0 | 2 | FBBDDDD9 | 50 | 1 | 2 (2) | 3 (2) | 4 (2) | 2 (2) | 4 (2) | 5 (3) |
| Pistol | 7F0243FE | 2 | FBBDDDD9 | 50 | 1 | 2 (2) | 3 (2) | 4 (2) | 2 (2) | 4 (2) | 5 (3) |

**Revolver .357 und größer – 43 Punkte**

| Waffe | Hash | Var. | Tabelle | Wucht | Kopf | Hand | Unterarm | Oberarm | Fuß | Unterschenkel | Oberschenkel |
|---|---|---|---|---|---|---|---|---|---|---|---|
| Duke Mustang .357 | 63900E61 | 1 | A6601DDB | 43 | 1 | 3 (3) | 4 (3) | 5 (3) | 3 (3) | 5 (3) | 6 (3) |
| Hawk & Little Morgan | 796A1F2A | 1 | A6601DDB | 43 | 1 | 3 (3) | 4 (3) | 5 (3) | 3 (3) | 5 (3) | 6 (3) |
| Scorpio Akulus | A96D4140 | 1 | A6601DDB | 43 | 1 | 3 (3) | 4 (3) | 5 (3) | 3 (3) | 5 (3) | 6 (3) |

**Maschinenpistolen – 33 Punkte**

| Waffe | Hash | Var. | Tabelle | Wucht | Kopf | Hand | Unterarm | Oberarm | Fuß | Unterschenkel | Oberschenkel |
|---|---|---|---|---|---|---|---|---|---|---|---|
| AdB PD-90 | 78F78BAD | 1 | C136448C | 33 | 2 | 4 (4) | 5 (4) | 6 (4) | 4 (4) | 7 (4) | 8 (4) |
| BZI Vatra | 5EA6E528 | 1 | C136448C | 33 | 2 | 4 (4) | 5 (4) | 6 (4) | 4 (4) | 7 (4) | 8 (4) |
| Deever Tech DSG | 3B209582 | 1 | C136448C | 33 | 2 | 4 (4) | 5 (4) | 6 (4) | 4 (4) | 7 (4) | 8 (4) |
| Schlamm DW-9 | 42A2194A | 1 | C136448C | 33 | 2 | 4 (4) | 5 (4) | 6 (4) | 4 (4) | 7 (4) | 8 (4) |
| Vom Feuer VF5 | 9B877501 | 1 | C136448C | 33 | 2 | 4 (4) | 5 (4) | 6 (4) | 4 (4) | 7 (4) | 8 (4) |
| Vom Feuer VF5C | EDDA1BF8 | 1 | C136448C | 33 | 2 | 4 (4) | 5 (4) | 6 (4) | 4 (4) | 7 (4) | 8 (4) |
| Wortham W-10 | 241C85A2 | 1 | C136448C | 33 | 2 | 4 (4) | 5 (4) | 6 (4) | 4 (4) | 7 (4) | 8 (4) |
| Zhang Wu Type 9 | 817F229B | 1 | C136448C | 33 | 2 | 4 (4) | 5 (4) | 6 (4) | 4 (4) | 7 (4) | 8 (4) |

**Sturmgewehre – 67 Punkte**

| Waffe | Hash | Var. | Tabelle | Wucht | Kopf | Hand | Unterarm | Oberarm | Fuß | Unterschenkel | Oberschenkel |
|---|---|---|---|---|---|---|---|---|---|---|---|
| Assault Rifle | A13BCF8E | 1 | 1A798EFE | 67 | 1 | 2 (2) | 3 (2) | 3 (2) | 2 (2) | 3 (2) | 4 (2) |
| Vom Feuer VF-G1 | B371B958 | 1 | 1A798EFE | 67 | 1 | 2 (2) | 3 (2) | 3 (2) | 2 (2) | 3 (2) | 4 (2) |
| AdB FRA | D20C3144 | 1 | 23D20805 | 67 | 1 | 2 (2) | 3 (2) | 3 (2) | 2 (2) | 3 (2) | 4 (2) |
| Assault Rifle | A13BCF8E | 1 | 23D20805 | 67 | 1 | 2 (2) | 3 (2) | 3 (2) | 2 (2) | 3 (2) | 4 (2) |
| Duke 556 | 298D4E30 | 1 | 23D20805 | 67 | 1 | 2 (2) | 3 (2) | 3 (2) | 2 (2) | 3 (2) | 4 (2) |
| Hillinger Heathen | 1CDD313E | 1 | 23D20805 | 67 | 1 | 2 (2) | 3 (2) | 3 (2) | 2 (2) | 3 (2) | 4 (2) |
| Kozlov Hind | 01B42DD9 | 1 | 23D20805 | 67 | 1 | 2 (2) | 3 (2) | 3 (2) | 2 (2) | 3 (2) | 4 (2) |
| Kozlov KZ-59 | 5DD5E66D | 1 | 23D20805 | 67 | 1 | 2 (2) | 3 (2) | 3 (2) | 2 (2) | 3 (2) | 4 (2) |
| Vom Feuer VF-G1 | B371B958 | 1 | 23D20805 | 67 | 1 | 2 (2) | 3 (2) | 3 (2) | 2 (2) | 3 (2) | 4 (2) |

**Halbautomatische Gewehre (DMR) – 117 Punkte**

| Waffe | Hash | Var. | Tabelle | Wucht | Kopf | Hand | Unterarm | Oberarm | Fuß | Unterschenkel | Oberschenkel |
|---|---|---|---|---|---|---|---|---|---|---|---|
| Hawk & Little Mediator | E685E32F | 1 | 5E270EC8 | 117 | 1 | 1 (1) | 2 (1) | 2 (1) | 1 (1) | 2 (1) | 3 (2) |
| Hillinger M306 | ACBF3E81 | 1 | 5E270EC8 | 117 | 1 | 1 (1) | 2 (1) | 2 (1) | 1 (1) | 2 (1) | 3 (2) |
| Hillinger M306 TMR | CF339C0D | 1 | 5E270EC8 | 117 | 1 | 1 (1) | 2 (1) | 2 (1) | 1 (1) | 2 (1) | 3 (2) |
| Wortham W-14 | 77080F3E | 1 | 5E270EC8 | 117 | 1 | 1 (1) | 2 (1) | 2 (1) | 1 (1) | 2 (1) | 3 (2) |

**Schrotflinten (je Schuss gewünscht) – 84 Punkte**

| Waffe | Hash | Var. | Tabelle | Wucht | Kopf | Hand | Unterarm | Oberarm | Fuß | Unterschenkel | Oberschenkel |
|---|---|---|---|---|---|---|---|---|---|---|---|
| Fortune & Son Gorse 425 | 73C0E6BD | 1 | 355266B5 | 84 | 1 | 2 (2) | 2 (2) | 3 (2) | 2 (2) | 3 (2) | 3 (2) |
| Fortune & Son Moreland 850 | F238661C | 1 | 355266B5 | 84 | 1 | 2 (2) | 2 (2) | 3 (2) | 2 (2) | 3 (2) | 3 (2) |
| Girardi AZ1200 | 2E40179C | 1 | 355266B5 | 84 | 1 | 2 (2) | 2 (2) | 3 (2) | 2 (2) | 3 (2) | 3 (2) |
| Girardi Super400 | A4C51AAE | 1 | 355266B5 | 84 | 1 | 2 (2) | 2 (2) | 3 (2) | 2 (2) | 3 (2) | 3 (2) |
| Girardi Verro | 218CBD7D | 1 | 355266B5 | 84 | 1 | 2 (2) | 2 (2) | 3 (2) | 2 (2) | 3 (2) | 3 (2) |
| Goodwin Comshot 12 | 8A47693C | 1 | 355266B5 | 84 | 1 | 2 (2) | 2 (2) | 3 (2) | 2 (2) | 3 (2) | 3 (2) |
| Kozlov KVGA-12 | 62315124 | 1 | 355266B5 | 84 | 1 | 2 (2) | 2 (2) | 3 (2) | 2 (2) | 3 (2) | 3 (2) |
| Mason & Keen Longshot | 6EE185AC | 1 | 355266B5 | 84 | 1 | 2 (2) | 2 (2) | 3 (2) | 2 (2) | 3 (2) | 3 (2) |
| Mason & Keen Shortstraw | DD26FA33 | 1 | 355266B5 | 84 | 1 | 2 (2) | 2 (2) | 3 (2) | 2 (2) | 3 (2) | 3 (2) |
| Shotgun | E33BF980 | 1 | 355266B5 | 84 | 1 | 2 (2) | 2 (2) | 3 (2) | 2 (2) | 3 (2) | 3 (2) |
| Shrewsbury Drifter | 3A7F4DE1 | 1 | 355266B5 | 84 | 1 | 2 (2) | 2 (2) | 3 (2) | 2 (2) | 3 (2) | 3 (2) |
| Shrewsbury Hobo | F6A49C8C | 1 | 355266B5 | 84 | 1 | 2 (2) | 2 (2) | 3 (2) | 2 (2) | 3 (2) | 3 (2) |

**Schrotflinten, zweite Variante – 84 Punkte**

| Waffe | Hash | Var. | Tabelle | Wucht | Kopf | Hand | Unterarm | Oberarm | Fuß | Unterschenkel | Oberschenkel |
|---|---|---|---|---|---|---|---|---|---|---|---|
| Goodwin Comshot 12 | 8A47693C | 1 | AFC59404 | 84 | 1 | 2 (2) | 2 (2) | 3 (2) | 2 (2) | 3 (2) | 3 (2) |
| Shotgun | E33BF980 | 1 | AFC59404 | 84 | 1 | 2 (2) | 2 (2) | 3 (2) | 2 (2) | 3 (2) | 3 (2) |

**Scharfschützengewehre – 100 Punkte**

| Waffe | Hash | Var. | Tabelle | Wucht | Kopf | Hand | Unterarm | Oberarm | Fuß | Unterschenkel | Oberschenkel |
|---|---|---|---|---|---|---|---|---|---|---|---|
| Fairview FF-SR | 2F824957 | 1 | 196BCBA8 | 100 | 1 | 1 (1) | 2 (1) | 2 (1) | 1 (1) | 2 (1) | 3 (2) |
| Fortune & Son Laird 350 | 13A8DC79 | 1 | FC160F9A | 100 | 1 | 1 (1) | 2 (1) | 2 (1) | 1 (1) | 2 (1) | 3 (2) |
| Shrewsbury SM-69 | 3DB03763 | 1 | FC160F9A | 100 | 1 | 1 (1) | 2 (1) | 2 (1) | 1 (1) | 2 (1) | 3 (2) |
| Shrewsbury SMS-01 | C4E9D4ED | 1 | FC160F9A | 100 | 1 | 1 (1) | 2 (1) | 2 (1) | 1 (1) | 2 (1) | 3 (2) |

**Anti-Material-Gewehr – 250 Punkte**

| Waffe | Hash | Var. | Tabelle | Wucht | Kopf | Hand | Unterarm | Oberarm | Fuß | Unterschenkel | Oberschenkel |
|---|---|---|---|---|---|---|---|---|---|---|---|
| Fairview FF-50 | F6F083A9 | 1 | 432559EC | 250 | 1 | 1 (1) | 1 (1) | 1 (1) | 1 (1) | 1 (1) | 1 (1) |
| (ohne Namen) | 5AAE9333 | 1 | 432559EC | 250 | 1 | 1 (1) | 1 (1) | 1 (1) | 1 (1) | 1 (1) | 1 (1) |
| (ohne Namen) | 6AF53031 | 1 | 432559EC | 250 | 1 | 1 (1) | 1 (1) | 1 (1) | 1 (1) | 1 (1) | 1 (1) |

**Maschinengewehre – 83 Punkte**

| Waffe | Hash | Var. | Tabelle | Wucht | Kopf | Hand | Unterarm | Oberarm | Fuß | Unterschenkel | Oberschenkel |
|---|---|---|---|---|---|---|---|---|---|---|---|
| AdB M350 | D1882243 | 1 | 0335A6FD | 83 | 1 | 2 (2) | 2 (2) | 3 (2) | 2 (2) | 3 (2) | 4 (2) |
| Goodwin LMG 6 | F2FB85F4 | 1 | 0335A6FD | 83 | 1 | 2 (2) | 2 (2) | 3 (2) | 2 (2) | 3 (2) | 4 (2) |


## 6. Mittlere und weite Entfernung je Gruppe

Die Entfernungs-Stufen jeder Tabelle bleiben, wie das Spiel sie hat. Nur die Punkte werden im selben Verhältnis
mitgezogen (ini: `entfernung = spiel`). Beispiel Pistole: Spiel 14/8/8 → neu 33/19/19.
Die Meter-Angaben sind die Grenzen aus der Tabelle. [Annahme] Einheit Meter. Gemessen ist nur die erste Stufe der Pistole.


| Gruppe | Tabelle | Entfernung | Punkte | Kopf | Hand | Unterarm | Oberarm | Fuß | Unterschenkel | Oberschenkel |
|---|---|---|---|---|---|---|---|---|---|---|
| pistole | 8193A7EC | 0–5 m | 33 | 2 | 4 (4) | 5 (4) | 6 (4) | 4 (4) | 7 (4) | 8 (4) |
| pistole | 8193A7EC | 5–15 m | 19 | 3 | 6 (6) | 8 (6) | 10 (6) | 6 (6) | 11 (6) | 14 (7) |
| pistole | 8193A7EC | 15–25 m | 19 | 3 | 6 (6) | 8 (6) | 10 (6) | 6 (6) | 11 (6) | 14 (7) |
| pistole | 8193A7EC | über 25 m | 0 | zählt nicht | | | | | | |
| pistole_schwer | FBBDDDD9 | 0–5 m | 50 | 1 | 2 (2) | 3 (2) | 4 (2) | 2 (2) | 4 (2) | 5 (3) |
| pistole_schwer | FBBDDDD9 | 5–15 m | 29 | 2 | 4 (4) | 5 (4) | 7 (4) | 4 (4) | 7 (4) | 9 (5) |
| pistole_schwer | FBBDDDD9 | 15–25 m | 21 | 2 | 5 (5) | 7 (5) | 9 (5) | 5 (5) | 10 (5) | 12 (6) |
| pistole_schwer | FBBDDDD9 | über 25 m | 0 | zählt nicht | | | | | | |
| revolver | A6601DDB | 0–5 m | 43 | 1 | 3 (3) | 4 (3) | 5 (3) | 3 (3) | 5 (3) | 6 (3) |
| revolver | A6601DDB | 5–15 m | 34 | 2 | 3 (3) | 5 (3) | 6 (3) | 3 (3) | 6 (3) | 8 (4) |
| revolver | A6601DDB | 15–25 m | 17 | 3 | 6 (6) | 9 (6) | 11 (6) | 6 (6) | 12 (6) | 15 (8) |
| revolver | A6601DDB | über 25 m | 0 | zählt nicht | | | | | | |
| mp | C136448C | 0–5 m | 33 | 2 | 4 (4) | 5 (4) | 6 (4) | 4 (4) | 7 (4) | 8 (4) |
| mp | C136448C | 5–15 m | 33 | 2 | 4 (4) | 5 (4) | 6 (4) | 4 (4) | 7 (4) | 8 (4) |
| mp | C136448C | 15–25 m | 33 | 2 | 4 (4) | 5 (4) | 6 (4) | 4 (4) | 7 (4) | 8 (4) |
| mp | C136448C | über 25 m | 0 | zählt nicht | | | | | | |
| sturmgewehr | 23D20805 | 0–5 m | 67 | 1 | 2 (2) | 3 (2) | 3 (2) | 2 (2) | 3 (2) | 4 (2) |
| sturmgewehr | 23D20805 | 5–15 m | 50 | 1 | 2 (2) | 3 (2) | 4 (2) | 2 (2) | 4 (2) | 5 (3) |
| sturmgewehr | 23D20805 | 15–35 m | 34 | 2 | 3 (3) | 5 (3) | 6 (3) | 3 (3) | 6 (3) | 8 (4) |
| sturmgewehr | 23D20805 | über 35 m | 0 | zählt nicht | | | | | | |
| sturmgewehr | 1A798EFE | 0–5 m | 67 | 1 | 2 (2) | 3 (2) | 3 (2) | 2 (2) | 3 (2) | 4 (2) |
| sturmgewehr | 1A798EFE | 5–15 m | 50 | 1 | 2 (2) | 3 (2) | 4 (2) | 2 (2) | 4 (2) | 5 (3) |
| sturmgewehr | 1A798EFE | 15–35 m | 34 | 2 | 3 (3) | 5 (3) | 6 (3) | 3 (3) | 6 (3) | 8 (4) |
| sturmgewehr | 1A798EFE | über 35 m | 0 | zählt nicht | | | | | | |
| dmr | 5E270EC8 | 0–5 m | 117 | 1 | 1 (1) | 2 (1) | 2 (1) | 1 (1) | 2 (1) | 3 (2) |
| dmr | 5E270EC8 | 5–15 m | 88 | 1 | 2 (2) | 2 (2) | 3 (2) | 2 (2) | 3 (2) | 3 (2) |
| dmr | 5E270EC8 | 15–35 m | 59 | 1 | 2 (2) | 3 (2) | 4 (2) | 2 (2) | 4 (2) | 5 (3) |
| dmr | 5E270EC8 | über 35 m | 0 | zählt nicht | | | | | | |
| schrot | 355266B5 | 0–4 m | 84 | 1 | 2 (2) | 2 (2) | 3 (2) | 2 (2) | 3 (2) | 3 (2) |
| schrot | 355266B5 | 4–50 m | 42 | 1 | 3 (3) | 4 (3) | 5 (3) | 3 (3) | 5 (3) | 6 (3) |
| schrot | 355266B5 | über 50 m | 0 | zählt nicht | | | | | | |
| schrot_zweitmunition | AFC59404 | 0–5 m | 84 | 1 | 2 (2) | 2 (2) | 3 (2) | 2 (2) | 3 (2) | 3 (2) |
| schrot_zweitmunition | AFC59404 | 5–15 m | 84 | 1 | 2 (2) | 2 (2) | 3 (2) | 2 (2) | 3 (2) | 3 (2) |
| schrot_zweitmunition | AFC59404 | 15–25 m | 84 | 1 | 2 (2) | 2 (2) | 3 (2) | 2 (2) | 3 (2) | 3 (2) |
| schrot_zweitmunition | AFC59404 | 25–50 m | 84 | 1 | 2 (2) | 2 (2) | 3 (2) | 2 (2) | 3 (2) | 3 (2) |
| schrot_zweitmunition | AFC59404 | über 50 m | 0 | zählt nicht | | | | | | |
| scharfschuetze | FC160F9A | 0–10 m | 100 | 1 | 1 (1) | 2 (1) | 2 (1) | 1 (1) | 2 (1) | 3 (2) |
| scharfschuetze | FC160F9A | 10–20 m | 75 | 1 | 2 (2) | 2 (2) | 3 (2) | 2 (2) | 3 (2) | 4 (2) |
| scharfschuetze | FC160F9A | 20–60 m | 34 | 2 | 3 (3) | 5 (3) | 6 (3) | 3 (3) | 6 (3) | 8 (4) |
| scharfschuetze | FC160F9A | 60–120 m | 34 | 2 | 3 (3) | 5 (3) | 6 (3) | 3 (3) | 6 (3) | 8 (4) |
| scharfschuetze | FC160F9A | über 120 m | 0 | zählt nicht | | | | | | |
| scharfschuetze | 196BCBA8 | 0–10 m | 100 | 1 | 1 (1) | 2 (1) | 2 (1) | 1 (1) | 2 (1) | 3 (2) |
| scharfschuetze | 196BCBA8 | 10–20 m | 75 | 1 | 2 (2) | 2 (2) | 3 (2) | 2 (2) | 3 (2) | 4 (2) |
| scharfschuetze | 196BCBA8 | 20–60 m | 51 | 1 | 2 (2) | 3 (2) | 4 (2) | 2 (2) | 4 (2) | 5 (3) |
| scharfschuetze | 196BCBA8 | 60–120 m | 34 | 2 | 3 (3) | 5 (3) | 6 (3) | 3 (3) | 6 (3) | 8 (4) |
| scharfschuetze | 196BCBA8 | über 120 m | 0 | zählt nicht | | | | | | |
| anti_material | 432559EC | 0–200 m | 250 | 1 | 1 (1) | 1 (1) | 1 (1) | 1 (1) | 1 (1) | 1 (1) |
| anti_material | 432559EC | über 200 m | 0 | zählt nicht | | | | | | |
| mg | 0335A6FD | 0–5 m | 83 | 1 | 2 (2) | 2 (2) | 3 (2) | 2 (2) | 3 (2) | 4 (2) |
| mg | 0335A6FD | 5–30 m | 42 | 1 | 3 (3) | 4 (3) | 5 (3) | 3 (3) | 5 (3) | 6 (3) |
| mg | 0335A6FD | 30–70 m | 42 | 1 | 3 (3) | 4 (3) | 5 (3) | 3 (3) | 5 (3) | 6 (3) |
| mg | 0335A6FD | über 70 m | 0 | zählt nicht | | | | | | |


Auffällig: Die erste Stufe der Schrotflinte endet schon bei 4 m. Ab 4 m zählt ein Schuss nur noch 42 Punkte: der
Unterschenkel braucht dann 5 Schüsse statt 3, der Kopf geht weiter mit 1 Schuss. Die Pistole braucht ab 5 m 3 Kopftreffer
statt 2 (Entscheidung 5). Die Entfernungs-Stufen selbst sind im Spiel noch nicht nachgemessen (offen, siehe STAND.md).

## 7. Sonderfälle

Alle Varianten, die nicht in der Matrix stehen. Matrix und diese Tabelle zusammen ergeben 187 Varianten (per Skript
gezählt). „×n“ = n Varianten.


| Fall | Varianten | Waffen |
|---|---|---|
| MG, Tabelle 0335A6FD (v0.16.2: 800 Punkte, Explosions-Klasse; seit v0.17 Kugelwaffe mit eigener Wucht, steht jetzt auch in der Matrix) | 2 | AdB M350 (D1882243); Goodwin LMG 6 (F2FB85F4) |
| Explosiv, Tabelle 4EE33BD6 (800 Punkte, bleibt) | 12 | Deever Tech GLR40 (7115D13A); Frag Grenade (C24E18BF); Hauners H-AT (1FEF3CBD, 5DDF8E20) ×4; Hillinger Boomer (9A605B86); Sticky Bomb (25EAE03C); 163B0DF6, 27F25C0E, 33B3A657, B6BBBE49 |
| Nahkampf mit Tabelle BC77FF03 (0 Stufen, Kopf-Chance 0,4) | 29 | Aluminum Bat (A856495A); Baseball Bat (29E48687); Baton (304358ED); Claw Hammer (3BB4EDF6, 573FE73A, F59F9D17); Cleaver (D5B28DE0); Club Hammer (92B24A47); Crowbar (D39BACD9); Golf Club (0208AC5F, 1D1EABBB, 2B14D923, 6D3C24F6, 74FBF8D2); Machete (ED6E6008); Mallet (72E7B75C); Pipe (2EDAFB4B); Pipe Wrench (2ADA4BA0, DC972F17); Pool Cue (25DCBACC); Shovel (57DF654F, CD41EFD4, FB1F3128); Sledgehammer (027DF103); Spade (44B3E022); Tennis Racket (7B806ACE); Torque Wrench (C64CC482); Wrench (535741A4, 6531E559) |
| Tabelle 6FECAF45 (Zuwachs 0) | 8 | Duke 556 (298D4E30); Fortune & Son Gorse 425 (73C0E6BD); Fortune & Son Laird 350 (13A8DC79); Fortune & Son Moreland 850 (F238661C); Girardi ES18 (B46F4EFE); Girardi ES9 (362C337E); Scorpio Nipper .38 (A0F6D6A7); Wortham W-22 (5694B416) |
| ohne Tabelle: Nahkampf-Gruppe D49321D4 (Messer, Schlagring, Zweit-Varianten) | 18 | Brass Knuckles (E9578D10); Bushcraft Knife (8D6185FC); Chef's Knife (98E79C22); Combat Knife (4969611C); Diving Knife (EC26DA4A); EDC Knife (BB98E9A9); Fillet Knife (1F1A340C); Golf Club (0208AC5F, 1D1EABBB, 2B14D923, 6D3C24F6, 74FBF8D2); Hunting Knife (6B992EEE); Pool Cue (25DCBACC); Survival Knife (A17B7528); Switchblade (3DEF9F33); Tennis Racket (7B806ACE); Vegetable Knife (8A545EC9) |
| ohne Tabelle: unbewaffnet A00FC1E4 | 14 | 05671924, 117C38E9, 36570765, 49D27B05, 51F46B13, 5595784F, 7CE5574E, AA9A07A0, CA18897A, D09C7B82, E55C5763, E7A06CE9, ED1CDFF9, F0C8AEDA |
| ohne Tabelle: Explosion/Feuer (Klasse explosion) | 9 | Flash Grenade (82ACE2D4); Molotov (517AB3F0); 0015E293, 153CA05F, 4E585B87, 750A50D2, 7834603F, B6579B91, CEA17E4B |
| ohne Tabelle: benannte Sonderwaffen und Gegenstände | 12 | Arras Bullhead (9C7767FE); Arras Flasher (CECD88AB); Basketball (665A20B5); Coil Shocker (F591E1D5); Easter Egg (B77A8708); Football (300AEA9F); Gas Can (A2FB1CAE) ×2; Hillinger Boomer (9A605B86); Mini Football (9BFBEA47); Volleyball (C35C9BF1); Wheee Disc (48281305) |
| ohne Tabelle: unbenannte Hashes (Gruppe 00000000 oder 24EE960D) | 23 | 0555971D, 0D058A12, 12913194, 2335D2E1, 25AE43EE, 2A840BC3, 2E1BE8A9, 2F98FEF7, 38CAF4D1, 402A95E0, 4C9EF866, 5909133F, 59AF43D5, 7635EFA6, 85E41350, 8CC22E4A, A4360175, A7C6FE59, ACED139B, BC06B800, CEF2385B, E8C3DDF6, F9F74865 |


### A. Waffen ohne Gore-Tabelle oder mit Zuwachs 0

- Ohne Tabelle bewegt sich kein Zähler. Für diese Waffen kann die Treffer-Tabelle nichts einstellen. Das betrifft alle
  Messer, Schlagring, Fäuste, Bälle, Benzinkanister, Molotov, Blendgranate, Coil Shocker, Arras Flasher, Arras Bullhead
  und die unbenannten Hashes ohne Tabelle.
- Tabelle 6FECAF45 hat eine Stufe mit Grenze 0 und Zuwachs 0. Sie zählt nie. Darin liegen sieben Zweit-Varianten mit
  Schadensart 5 (Laird 350, Duke 556, ES9, ES18, Nipper .38, Gorse 425, Moreland 850) und als einzige Hauptvariante das
  **Wortham W-22**. [Annahme] Schadensart 5 = Sondermunition. Vorschlag: so lassen. Das W-22 (Kleinkaliber) trennt dann
  nichts ab. Wer das ändern will, ändert alle acht Varianten zugleich und muss auch die Stufen-Grenze setzen.
- Vier Tabellen haben im Log keine Waffe (2971702F, 3C5995EC, C2D1A864, C68F092F). Sie bleiben unverändert.

### B. Explosions-Waffen – nicht anfassen

Tabelle 4EE33BD6 (Granaten, Haftbombe, Hauners H-AT, GLR40, Boomer) steht seit v0.14 auf 800 Punkte. Das bleibt. Die
Treffer-Tabelle gilt für sie nicht. Achtung: 800 Punkte liegen über jeder neuen Grenze, auch über der Kopf-Grenze 25.
Das war mit Schwelle 100 schon so, es ändert sich also nichts.
Die MGs (Tabelle 0335A6FD) laufen im Mod heute auch als Explosions-Waffe mit 800 Punkten: 1 Treffer genügt für alles.
Das ist für eine Kugelwaffe nicht logisch → Entscheidung 1.

### C. Nahkampf [Vorschlag, heute nicht baubar]

Tabelle BC77FF03 (29 Varianten) hat **keine** Entfernungs-Stufen. Der Zähler bewegt sich bei Schlägen also nicht.
[Vermutung aus recherche-treffer.md] Nur der Geschoss-Weg gibt überhaupt eine echte Entfernung weiter. Eine Trefferzahl
für Nahkampf braucht deshalb einen eigenen Zähler im Mod ([eigene Lösung], später). Der Kopf hat bei dieser Tabelle eine
eigene Chance des Spiels von 0,4 je Treffer. Die bleibt.

Wunschwerte für später, damit die Richtung klar ist:

| Art | Waffen | Wucht | Kopf | Unterarm | Unterschenkel | Regel |
|---|---|---|---|---|---|---|
| stumpf leicht | Baton, Pool Cue, Golf Club, Tennis Racket | 8 | nie ab | Bruch nach 9 | Bruch nach 13 | Bruch ja, Abtrennen nein |
| stumpf schwer | Schläger, Hämmer, Schraubenschlüssel, Rohr, Brechstange, Schaufel, Spaten, Sledgehammer | 15 | nie ab | Bruch nach 5 | Bruch nach 7 | Bruch ja, Abtrennen nein |
| scharf schwer | Machete, Cleaver | 25 | 1 | ab nach 6 | ab nach 8 | Bruch und Abtrennen |
| Messer | alle Messer (keine Tabelle) | – | – | – | – | Stich trennt nichts ab |

### D. Waffen, die sich eine Tabelle teilen (nicht getrennt einstellbar)

| Tabelle | Wer hängt zusammen | Konflikt | Kompromiss [Vorschlag] |
|---|---|---|---|
| 8193A7EC | 9-mm-Pistolen (K17, K17 MCD, ES9, ES18, Duke 1922, DRX), dazu Nipper .38 und die Revolver Wortham WCR1 und Hawk & Little .38 | Zwei Revolver zählen wie eine 9-mm-Pistole | 10 für alle. .38 ist nicht stärker als 9 mm, das passt. |
| FBBDDDD9 | Fairview Kalinga .50 und die Waffe „Pistol“ | „Pistol“ ist [Annahme] eine Standard-Pistole, bekommt aber .50-Wucht | 15 für beide. Der Abstand zur 9 mm ist klein gehalten. |
| A6601DDB | Duke Mustang .357, Hawk & Little Morgan, Scorpio Akulus | Verschiedene Kaliber, ein Wert | 13 für alle. |
| C136448C | alle 8 Maschinenpistolen | Kleine und große MP gleich | 10 für alle. |
| 23D20805 + 1A798EFE | alle Sturmgewehre | 5,56 und 7,62 gleich | 20 für alle. Beide Tabellen bekommen denselben Wert, sonst zählt die Zweit-Variante anders. |
| 5E270EC8 | W-14, M306, M306 TMR, Mediator | Im Menü stehen sie bei den Scharfschützen, im Spiel in der Gewehr-Gruppe | Eigene Wucht 35 zwischen Sturmgewehr und Scharfschütze. |
| 355266B5 | alle 12 Schrotflinten | Abgesägte, Pump, Automatik und Doppelflinte gleich. Die Automatik (KVGA-12) ist damit am stärksten | 50 für alle. Kevins Vorgabe gilt für „die Schrotflinte“. |
| 432559EC | Fairview FF-50 und die unbenannten Waffen 5AAE9333, 6AF53031 | 250 gilt auch für zwei Waffen, die wir nicht kennen | [Annahme] fest montierte schwere Waffen. Wenn das stört: Gruppe auf 100 lassen. |
| 0335A6FD | AdB M350, Goodwin LMG 6 | Hängen an der Explosions-Klasse des Mods | Entscheidung 1. |
| 4EE33BD6 | alle Explosiv-Waffen | – | bleibt. |
| BC77FF03 | 27 stumpfe Varianten, dazu Machete und Cleaver | Scharf und stumpf in einer Tabelle | Später nach Variante trennen (Machete und Cleaver haben die eigene Variante 28950C71), nicht nach Tabelle. |

Über Tabellen hinweg gilt außerdem: Alle Waffen zählen in denselben Zähler. 5 Pistolentreffer und 3 Schrotschüsse aufs
selbe Bein ergeben 50 + 150 = 200 Punkte → Unterschenkel ab.

### E. Technische Folgen für den Bau (damit keine Zahl der Mechanik widerspricht)

- Alle Werte sind ganze Zahlen. Kleinster sinnvoller Tabellenwert ist 1.
- Die Kopf-Grenze wird die Spiel-Schwelle für Zähler 5 und 6. Sie gilt für alle Waffen und alle Gegner zugleich.
- Die Glieder-Grenzen prüft die neue Höhle selbst. Die Spiel-Schwelle für Glieder muss dafür auf oder unter die
  kleinste Bruch-Grenze (Hand: 40). [Vorschlag für den Bau]
- Waffen mit dem Kennzeichen „sofort sicher“ (kz08) sind nur Explosions-Varianten. Keine Kugelwaffe hat es. [gemessen]

## 8. Offene Entscheidungen für Kevin

| Nr. | Frage | Möglichkeiten | Empfehlung |
|---|---|---|---|
| 1 | MGs (M350, LMG 6): als Explosions-Waffe lassen oder als Kugelwaffe einstellen? | (a) lassen: 1 Treffer reißt alles ab, wie v0.16. (b) Wucht 25: Kopf 1, Hand 4, Unterarm 6, Oberarm 8, Fuß 4, Unterschenkel 8, Oberschenkel 10. Preis von (b): die MG-Einstellung aus v0.14 wird zurückgenommen | (b), in der ini `mg = 25`. Passt zu „gilt für alle Waffen“. |
| 2 | Kopf: feste Zahl über die Schwelle oder Zufall über die Kopf-Chance? | (a) Schwelle 25: fest, gilt aber für alle Waffen, auch Explosion und Zähler 5. (b) Chance je Tabelle: nicht fest | (a). Vorher messen, warum der Kopf bei Zähler 112 dran blieb. |
| 3 | Ein Zähler je Glied: Treffer auf Oberschenkel zählen für den Unterschenkel mit | (a) hinnehmen. (b) eigener Zähler je Stück im Mod: mehr Code, mehr Risiko | (a). Im Spiel fällt es kaum auf. |
| 4 | Nahkampf jetzt oder später? | (a) v0.17 nur Schusswaffen, Nahkampf später mit eigenem Zähler. (b) gleich mitbauen | (a). Stumpf dann nur Bruch, Machete und Cleaver trennen ab. |
| 5 | Entfernung: Abfall des Spiels behalten oder flacher machen? | (a) wie Spiel: Pistole ab 5 m 5 Kopftreffer, Schrot ab 4 m 8 Schüsse aufs Bein. (b) flacher, zum Beispiel mittel 80 %, weit 60 % | (a) zuerst. Die mittlere Stufe ist noch nicht einmal sauber gemessen. |

## Nächster Schritt: wer, welche Reihenfolge

| Was | Wer | Reihenfolge |
|---|---|---|
| Zahlen in `treffer-tabelle.ini` prüfen, Entscheidungen 1–5 | Kevin | 1 |
| Schrot messen: Ereignisse je Schuss (nah, auf Bein und Kopf). Dazu Pistole auf 6–12 m | Kevin spielt, Claude wertet per `werkzeug\log-auswerten.py` aus | 2 |
| `schrot_ereignisse_je_schuss` eintragen, v0.17 nach der ini bauen | Claude | 3 |

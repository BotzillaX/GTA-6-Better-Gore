#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""log-auswerten.py - wertet die Mess-Zeilen von Better Gore v0.16.2 / v0.17.0 aus (REGELN 3.7: per Skript, nie abschreiben).

Festes Werkzeug, bleibt im Repo. Liest NUR. [eigene Loesung] aus der Python-Standardbibliothek (re, argparse, csv);
ein fertiges Werkzeug fuer diese Zeilen gibt es nicht (werkzeuge\\log-zaehlen.ps1 zaehlt nur das erste Wort je Zeile).

Aufruf:
    python log-auswerten.py D:\\VIctory-scripthook\\shvi\\shvi.log [--ab 14:50] [--tsv <pfad>] [--namen <weapon_list.inc>]
                            [--kein-tsv] [--alle-liegen]

Was es tut:
    Messung 1  Zeilen "waffe-kv ..." / "tabelle-kv ..."  -> schreibt waffenliste.tsv neu (Standard: neben dem Mod-Ordner)
    Messung 2  Zeilen "schwellen: ..." / "schwellen-wechsel: ..." -> druckt sie
    Messung 3  Zeilen "treffer ..."                      -> Tabelle je Zeile + Zusammenfassung je Waffe
    Messung 4  Zeilen "liegen-start / liegen / liegen-abriss / liegen-ende / liegen-voll" -> Tabelle je verfolgtem Ped
    Messung 6  Zeilen "brocken-fx / brocken-start / brocken-neu / brocken / brocken-fenster-ende" -> Tabellen je Verhalten
               und je verfolgtem Gegenstand (lebte_ms, ablauf_gesetzt_ms) + Zusammenfassung je Modell
    v0.17.0    Zeilen "treffer-tabelle-datei / treffer-grenzen / treffer-tabelle / treffer-tabelle-zeile / treffer-hoehle /
               treffer-schwelle / bilanz-treffer" -> Startpruefung (Ja/Nein), gesetzte Tabellen, Zaehler der Hoehle im Verlauf,
               und je treffer-Zeile: welche Grenzen der Zaehler erreicht hat und welche Stuecke neu fehlen
    dazu       Zahl der Zeilen je Art (Spalte "Gefunden" im Messplan, STAND.md) und die letzte bilanz-Zeile

Zeilenform im Log (ScriptHook VI): "[hh:mm:ss.mmm] [plugin] better-gore: <art> schluessel=wert ..."
Zaehler-Index: 0 linker Arm, 1 rechter Arm, 2 linkes Bein, 3 rechtes Bein, 4 Rumpf/Rest, 5 Tag 0x53B8144E, 6 Kopf
(recherche-treffer.md, Frage 1).

Waffen-Namen: fertig\\notwehr\\src\\weapon_list.inc (117 Waffen aus enVI logic.rs:173-291). Ob der Hash im Waffen-Speicher
des Spiels derselbe ist wie der Gegenstands-Hash dort, zeigt erst das Log: Zeilen ohne Namen bleiben mit leerem Namen stehen.
"""
import argparse
import csv
import os
import re
import sys
from collections import Counter, OrderedDict, defaultdict

PRAEFIX = "better-gore: "
ZEILE = re.compile(r"^\[(?P<zeit>\d\d:\d\d:\d\d)(?:\.\d+)?\][^\n]*?" + re.escape(PRAEFIX) + r"(?P<rest>.*)$")
KV = re.compile(r"(\w+)=(\S+)")
GLIED = ["l_arm", "r_arm", "l_bein", "r_bein", "rumpf", "tag5", "kopf"]
# Kategorie-Namen wie in der bisherigen waffenliste.tsv (Index = enVI logic.rs:138-149)
KATEGORIE = {0: "Nahkampf", 1: "Pistolen", 2: "Maschinenpistolen", 3: "Sturmgewehre", 4: "Schrotflinten", 5: "Maschinengewehre",
             6: "Scharfschuetzengewehre", 7: "Schwere Waffen", 8: "Wurfwaffen", 9: "Sonstiges"}
# Gruppen-Hashes = joaat("group_...") aus better_gore.cpp (kGunGroups, kGroupThrown, kGroupHeavy) + v0.1-Log (unarmed)
GRUPPE = {"18D5FA97": "pistol", "33431399": "shotgun", "39D5C192": "rifle", "C6E9A5C5": "smg", "451B04BC": "mg",
          "B7BBD827": "sniper", "5C4C5883": "thrown", "A27A4F9F": "heavy", "A00FC1E4": "unarmed"}
NAMEN_STANDARD = r"D:\gta6-mods\fertig\notwehr\src\weapon_list.inc"
SPALTEN = ["waffe", "name", "kategorie_envi", "kategorie", "gruppe", "gruppe_name", "variante", "art", "klasse", "tabelle", "kz",
           "kz08", "kz10", "kz20", "kz40", "alle_teile", "kopf_chance", "stufen", "grenze", "chance", "zuwachs",
           "grenze_original", "chance_original", "zuwachs_original", "im_log"]


def lies_namen(pfad):
    """{HASH: (name, kategorie_index)} aus weapon_list.inc; fehlt die Datei: leer."""
    namen = OrderedDict()
    if not pfad or not os.path.isfile(pfad):
        return namen
    muster = re.compile(r'\{0x([0-9A-Fa-f]{8})u?,\s*(\d+),\s*"([^"]*)"')
    with open(pfad, encoding="utf-8", errors="replace") as f:
        for zeile in f:
            m = muster.search(zeile)
            if m:
                namen[m.group(1).upper()] = (m.group(3), int(m.group(2)))
    return namen


def lies_log(pfad, ab):
    """Liste (zeit, art, text, {schluessel: wert}) aller Zeilen des Mods, ab dem LETZTEN 'geladen v' (= letzter Spielstart)."""
    zeilen = []
    with open(pfad, encoding="utf-8", errors="replace") as f:
        for roh in f:
            m = ZEILE.match(roh.rstrip("\r\n"))
            if not m:
                continue
            rest = m.group("rest")
            art = rest.split(" ", 1)[0].rstrip(":")
            if art == "geladen" and not ab:
                zeilen = []  # nur der letzte Start zaehlt (ausser mit --ab)
            if ab and m.group("zeit")[:5] < ab:
                continue
            zeilen.append((m.group("zeit"), art, rest, dict(KV.findall(rest))))
    return zeilen


def liste7(text):
    try:
        werte = [int(x) for x in text.split(",")]
    except (ValueError, AttributeError):
        return None
    return werte if len(werte) == 7 else None


def tabelle(kopf, zeilen):
    """Druckt eine einfache Text-Tabelle (Spaltenbreite nach Inhalt)."""
    if not zeilen:
        print("  (keine Zeilen)")
        return
    breite = [max(len(str(z[i])) for z in [kopf] + zeilen) for i in range(len(kopf))]
    print("  " + "  ".join(str(k).ljust(b) for k, b in zip(kopf, breite)))
    print("  " + "  ".join("-" * b for b in breite))
    for z in zeilen:
        print("  " + "  ".join(str(w).ljust(b) for w, b in zip(z, breite)))


def waffen_name(namen, hash8):
    return namen.get(hash8.upper(), ("", None))[0]


def messung1(zeilen, namen, tsv, schreiben, quelle):
    waffen = [kv for _, art, _, kv in zeilen if art == "waffe-kv"]
    tabellen = [kv for _, art, _, kv in zeilen if art == "tabelle-kv"]
    print(f"\n== Messung 1: Waffen und Gore-Tabellen ==  waffe-kv={len(waffen)}  tabelle-kv={len(tabellen)}")
    if not waffen:
        print("  Keine waffe-kv-Zeilen im Log (tabellen_log=1 und log=1 gesetzt? Spiel bis ins Spiel geladen?) - waffenliste.tsv NICHT angefasst.")
        return {}
    zeilen_out = []
    gesehen = set()
    for kv in waffen:
        h = kv.get("waffe", "").upper()
        gesehen.add(h)
        name, kat = namen.get(h, ("", None))
        z = {s: kv.get(s, "") for s in SPALTEN}
        z.update(waffe=h, name=name, kategorie_envi="" if kat is None else kat, kategorie=KATEGORIE.get(kat, ""),
                 gruppe_name=GRUPPE.get(kv.get("gruppe", "").upper(), ""), im_log=1)
        zeilen_out.append(z)
    fehlen = 0
    for h, (name, kat) in namen.items():
        if h in gesehen:
            continue
        fehlen += 1
        z = {s: "" for s in SPALTEN}
        z.update(waffe=h, name=name, kategorie_envi=kat, kategorie=KATEGORIE.get(kat, ""), im_log=0)
        zeilen_out.append(z)
    mit_namen = sum(1 for z in zeilen_out if z["im_log"] == 1 and z["name"])
    print(f"  Varianten im Log: {len(waffen)}, davon mit Namen: {mit_namen}; Namen ohne Log-Zeile: {fehlen}")
    for bit in ("kz08", "kz10", "kz20", "kz40"):
        print(f"  {bit}=1: {sum(1 for kv in waffen if kv.get(bit) == '1')} Varianten", end="")
    print(f"  kz=unbekannt: {sum(1 for kv in waffen if kv.get('kz') == 'unbekannt')}")
    kopf = ["tabelle", "waffen", "klasse", "alle_teile", "kopf_chance", "faktor", "stufen", "grenze", "chance", "zuwachs", "zuwachs_original"]
    tabelle(kopf, [[kv.get(k, "") for k in kopf] for kv in tabellen])
    if schreiben:
        os.makedirs(os.path.dirname(os.path.abspath(tsv)), exist_ok=True)
        with open(tsv, "w", encoding="utf-8", newline="") as f:
            f.write(f"# waffenliste.tsv - erzeugt von werkzeug\\log-auswerten.py aus den Zeilen 'better-gore: waffe-kv' in {quelle}\n")
            f.write("# Eine Zeile je Waffe und Variante. kz = Kennzeichen-Byte [[W+0x30]+0x10]+0x16E; kz08 = sofort sicher (0x14150B430),\n")
            f.write("# kz10 = Regelbaum, kz20 = Kuerzung ...8007, kz40 = glied_ansatz; kopf_chance = GD+0x10; alle_teile = GD+0xC.\n")
            f.write("# Stufen mit '/' getrennt, schwaechste zuerst; *_original = Werte des Spiels, ohne = mit den Faktoren des Mods.\n")
            f.write("# im_log=0: Name aus fertig\\notwehr\\src\\weapon_list.inc, zu dem es im Log keine Zeile gab. Nicht von Hand aendern.\n")
            w = csv.DictWriter(f, fieldnames=SPALTEN, delimiter="\t", lineterminator="\n")
            w.writeheader()
            w.writerows(zeilen_out)
        print(f"  geschrieben: {tsv} ({len(zeilen_out)} Zeilen)")
    # Zuwachs je Waffe fuer Messung 3: Menge der Zuwachs-Werte (jetzt) ueber alle Varianten und Stufen
    zuwachs = defaultdict(set)
    for kv in waffen:
        for teil in kv.get("zuwachs", "").split("/"):
            if teil.lstrip("-").isdigit() and int(teil) > 0:
                zuwachs[kv.get("waffe", "").upper()].add(int(teil))
    return zuwachs


def messung2(zeilen):
    print("\n== Messung 2: Schwellen ==")
    treffer = [(zeit, text) for zeit, art, text, _ in zeilen if art in ("schwellen", "schwellen-wechsel")]
    if not treffer:
        print("  (keine schwellen-Zeile: log=1 und messung_treffer=1 oder tabellen_log=1 noetig)")
    for zeit, text in treffer:
        print(f"  {zeit}  {text}")


def messung3(zeilen, namen, zuwachs):
    alle = [(zeit, kv) for zeit, art, _, kv in zeilen if art == "treffer"]
    print(f"\n== Messung 3: Treffer ==  Zeilen={len(alle)}  Fenster={len({kv.get('nr') for _, kv in alle})}")
    print("  diff/erh je Index: " + " ".join(f"{i}={g}" for i, g in enumerate(GLIED)) + "   erh = getrennte Erhoehungen (je Bild)")
    kopf = ["zeit", "nr", "waffe", "name", "schuesse", "ped", "tot", "ziel", "dist", "diff", "erhoehungen", "ruecksetzer", "teile_neu",
            "ereignisse(plus/zuwachs)"]
    aus = []
    je_waffe = defaultdict(lambda: {"fenster": set(), "schuesse": {}, "zeilen": 0, "bewegt": 0, "plus": [0] * 7, "erh": [0] * 7,
                                    "keiner": 0, "einzel": Counter()})
    for zeit, kv in alle:
        w = kv.get("waffe", "").upper()
        s = je_waffe[w]
        s["fenster"].add(kv.get("nr"))
        s["schuesse"][kv.get("nr")] = int(kv.get("schuesse", "0") or 0)
        if kv.get("ped") == "keiner":
            s["keiner"] += 1
            aus.append([zeit, kv.get("nr", ""), w, waffen_name(namen, w), kv.get("schuesse", ""), "keiner", "", "", "", "", "", "", "", ""])
            continue
        plus, erh = liste7(kv.get("plus")), liste7(kv.get("erhoehungen"))
        s["zeilen"] += 1
        ereignisse = ""
        if plus and erh:
            if any(erh):
                s["bewegt"] += 1
            for i in range(7):
                s["plus"][i] += plus[i]
                s["erh"][i] += erh[i]
                if erh[i] == 1 and kv.get("schuesse") == "1":
                    s["einzel"][plus[i]] += 1  # Zuwachs eines einzelnen Schusses in EINEM Bild
            z = sorted(zuwachs.get(w, ()))
            if z and sum(plus):
                ereignisse = " ".join(f"{sum(plus) / g:.2f}(bei {g})" for g in z[:4])
        aus.append([zeit, kv.get("nr", ""), w, waffen_name(namen, w), kv.get("schuesse", ""), kv.get("ped", ""), kv.get("tot", ""),
                    kv.get("ziel", ""), kv.get("dist", ""), kv.get("diff", ""), kv.get("erhoehungen", ""), kv.get("ruecksetzer", ""),
                    kv.get("teile_neu", ""), ereignisse])
    tabelle(kopf, aus)
    print("\n  Zusammenfassung je Waffe (plus = Summe aller Erhoehungen je Index, erh = Zahl getrennter Erhoehungen je Index):")
    kopf = ["waffe", "name", "fenster", "schuesse", "ped-zeilen", "davon_bewegt", "fenster_ohne_ped", "plus", "erh", "plus_je_schuss",
            "einzelschuss_zuwachs(wert:anzahl)", "zuwachs_laut_tabelle"]
    aus = []
    for w, s in je_waffe.items():
        schuesse = sum(s["schuesse"].values())
        gesamt = sum(s["plus"])
        aus.append([w, waffen_name(namen, w), len(s["fenster"]), schuesse, s["zeilen"], s["bewegt"], s["keiner"],
                    ",".join(map(str, s["plus"])), ",".join(map(str, s["erh"])), f"{gesamt / schuesse:.1f}" if schuesse else "",
                    " ".join(f"{k}:{v}" for k, v in sorted(s["einzel"].items())) or "-",
                    "/".join(map(str, sorted(zuwachs.get(w, ())))) or "unbekannt"])
    tabelle(kopf, aus)
    print("  Lesehilfe: bewegt=0 bei allen Zeilen einer Waffe -> ihre Kugeln bewegen den Zaehler nicht. plus_je_schuss geteilt durch")
    print("  den Zuwachs der Tabelle = Ereignisse je Schuss (Schrot: mehrere Kugeln im selben Bild zaehlen als EINE Erhoehung mit Summe).")


def messung4(zeilen, alle_zeilen_zeigen):
    peds = OrderedDict()
    voll = 0
    for zeit, art, _, kv in zeilen:
        if art == "liegen-voll":
            voll += 1
        if art not in ("liegen-start", "liegen", "liegen-abriss", "liegen-ende") or "nr" not in kv:
            continue
        peds.setdefault(kv["nr"], []).append((zeit, art, kv))
    print(f"\n== Messung 4: Liegen ==  verfolgte Peds={len(peds)}  liegen-voll={voll}")
    kopf = ["nr", "ped", "start", "basis", "dauer_s", "grund", "zeilen", "knochen", "maske", "tot", "ped5m start->ende",
            "obj5m start/min/max/ende", "obj_gesamt start->ende", "cl38/cl3C/cl10 (Start)", "rest_ms start->letzte", "abstand_max",
            "versatz_max"]
    aus = []
    for nr, ereignisse in peds.items():
        start = next((e for e in ereignisse if e[1] == "liegen-start"), None)
        ende = next((e for e in ereignisse if e[1] == "liegen-ende"), None)
        lauf = [e for e in ereignisse if e[1] in ("liegen-start", "liegen")]
        letzte = lauf[-1][2] if lauf else {}
        s = start[2] if start else {}
        e = ende[2] if ende else {}

        def zahl_max(schluessel):
            werte = []
            for _, _, kv in lauf:
                try:
                    werte.append(float(kv.get(schluessel, "")))
                except ValueError:
                    pass
            return f"{max(werte):.1f}" if werte else ""

        aus.append([nr, s.get("ped", e.get("ped", "")), start[0] if start else "", s.get("basis", ""), e.get("dauer_s", "laeuft/abgeschnitten"),
                    e.get("grund", ""), e.get("zeilen", len(lauf)), letzte.get("knochen", ""), letzte.get("maske", ""), letzte.get("tot", ""),
                    f"{s.get('ped5m', '')}->{e.get('ped5m_ende', letzte.get('ped5m', ''))}",
                    f"{e.get('obj5m_start', s.get('obj5m', ''))}/{e.get('obj5m_min', '')}/{e.get('obj5m_max', '')}/{e.get('obj5m_ende', '')}",
                    f"{s.get('obj_gesamt', '')}->{e.get('obj_gesamt', letzte.get('obj_gesamt', ''))}",
                    f"{s.get('cl38', '')}/{s.get('cl3C', '')}/{s.get('cl10', '')}", f"{s.get('rest_ms', '')}->{letzte.get('rest_ms', '')}",
                    zahl_max("abstand"), zahl_max("versatz")])
    tabelle(kopf, aus)
    print("  obj5m=-1: nicht gemessen (messung_liegen_objekte=0). Lesehilfe (recherche-liegenbleiben.md, Frage 6): grund=ped_weg im Moment")
    print("  von Kevins 'weg' -> Stueck haengt an der Leiche; eintrag und ped bleiben, Kevin sieht es verschwinden -> Partikel/anderes;")
    print("  grund=eintrag_weg -> Ruecksetzer 0x1433AB130 lief; obj5m +1/-1 -> eigener Gegenstand.")
    # Verlauf: nur Zeilen, in denen sich etwas ausser Zeit/Abstand geaendert hat
    wichtig = ["eintrag", "knochen", "maske", "tot", "cl", "cl38", "cl3C", "cl10", "obj5m", "ped5m", "existiert"]
    for nr, ereignisse in peds.items():
        print(f"\n  Verlauf nr={nr} (nur Aenderungen{', alle Zeilen' if alle_zeilen_zeigen else ''}):")
        kopf = ["zeit", "art", "s", "t"] + wichtig + ["rest_ms", "obj_gesamt", "abstand", "versatz"]
        aus = []
        vorher = None
        for zeit, art, kv in ereignisse:
            if art == "liegen-abriss":
                aus.append([zeit, art, kv.get("s", ""), "", "", kv.get("knochen", ""), kv.get("maske", "")] + [""] * (len(kopf) - 7))
                continue
            if art == "liegen-ende":
                aus.append([zeit, f"ende grund={kv.get('grund', '')}", kv.get("dauer_s", ""), kv.get("t", ""), kv.get("eintrag", "")]
                           + [""] * (len(kopf) - 5))
                continue
            jetzt = tuple(kv.get(k, "") for k in wichtig)
            if alle_zeilen_zeigen or jetzt != vorher:
                aus.append([zeit, art, kv.get("s", ""), kv.get("t", "")] + list(jetzt)
                           + [kv.get("rest_ms", ""), kv.get("obj_gesamt", ""), kv.get("abstand", ""), kv.get("versatz", "")])
            vorher = jetzt
        tabelle(kopf, aus)


def messung6(zeilen):
    fx = [(zeit, kv) for zeit, art, _, kv in zeilen if art == "brocken-fx" and "adr" in kv]
    suche = [(zeit, text) for zeit, art, text, _ in zeilen if art in ("brocken-messung", "brocken-fx-suche")]
    start = [(zeit, kv) for zeit, art, _, kv in zeilen if art == "brocken-start"]
    neu = {(kv.get("fenster"), kv.get("obj")): (zeit, kv) for zeit, art, _, kv in zeilen if art == "brocken-neu"}
    weg = [(zeit, kv) for zeit, art, _, kv in zeilen if art == "brocken" and "obj" in kv]
    print(f"\n== Messung 6: Brocken ==  brocken-fx={len(fx)}  fenster={len(start)}  brocken-neu={len(neu)}  brocken={len(weg)}")
    for zeit, text in suche:
        print(f"  {zeit}  {text[:230]}")
    print("\n  (a) Partikel-Verhalten ptxu_GameObject (min/max = Dauer in s, [Verhalten+0x50]/[+0x54]):")
    kopf = ["zeit", "lauf", "adr", "modus", "schalter", "min", "max", "modelle", "plausibel"]
    tabelle(kopf, [[zeit] + [kv.get(k, "") for k in kopf[1:]] for zeit, kv in fx])
    print("\n  (b) Fenster nach einem Abriss:")
    kopf = ["zeit", "fenster", "ped", "t", "ort", "obj_gesamt", "obj_gelesen", "obj_ohne_verweis", "gemerkt"]
    tabelle(kopf, [[zeit] + [kv.get(k, "") for k in kopf[1:]] for zeit, kv in start])
    print("\n  Gegenstaende (eine Zeile je 'brocken'; nach_ms/t/art/cc/baustein aus der passenden 'brocken-neu'-Zeile):")
    kopf = ["weg_um", "fenster", "obj", "modell", "schon_da", "nach_ms", "art", "baustein", "grund", "lebte_ms", "lebte_spiel_ms",
            "ablauf_gesetzt_ms", "rest_ms_zuletzt", "ablauf_wechsel", "schalter", "modus", "dist"]
    aus = []
    je_modell = defaultdict(lambda: {"n": 0, "weg": 0, "mit_ablauf": 0, "lebte": [], "gesetzt": []})
    fertig = set()
    for zeit, kv in weg:
        n = neu.get((kv.get("fenster"), kv.get("obj")), ("", {}))[1]
        fertig.add((kv.get("fenster"), kv.get("obj")))
        aus.append([zeit, kv.get("fenster", ""), kv.get("obj", ""), kv.get("modell", ""), kv.get("schon_da", ""), n.get("nach_ms", ""),
                    n.get("art", ""), n.get("baustein", ""), kv.get("grund", ""), kv.get("lebte_ms", ""), kv.get("lebte_spiel_ms", ""),
                    kv.get("ablauf_gesetzt_ms", ""), kv.get("rest_ms_zuletzt", ""), kv.get("ablauf_wechsel", ""), kv.get("schalter", ""),
                    kv.get("modus", ""), kv.get("dist", "")])
        m = je_modell[(kv.get("modell", ""), kv.get("schon_da", ""))]
        m["n"] += 1
        m["weg"] += kv.get("grund") == "weg"
        for schluessel, ziel in (("lebte_ms", "lebte"), ("ablauf_gesetzt_ms", "gesetzt")):
            try:
                m[ziel].append(int(kv.get(schluessel, "")))
            except ValueError:
                pass
        m["mit_ablauf"] += kv.get("ablauf_gesetzt_ms", "").lstrip("-").isdigit()
    tabelle(kopf, aus)
    offen = [k for k in neu if k not in fertig]
    if offen:
        print(f"  ohne 'brocken'-Zeile (noch verfolgt oder Log abgeschnitten): {len(offen)}")

    def spanne(werte):
        return f"{min(werte)}..{max(werte)}" if werte else "-"

    print("\n  Zusammenfassung je Modell:")
    kopf = ["modell", "schon_da", "anzahl", "davon_weg", "mit_ablaufzeit", "lebte_ms min..max", "ablauf_gesetzt_ms min..max"]
    tabelle(kopf, [[k[0], k[1], m["n"], m["weg"], m["mit_ablauf"], spanne(m["lebte"]), spanne(m["gesetzt"])] for k, m in je_modell.items()])
    print("  Lesehilfe (recherche-brocken.md, Kandidat 0): schon_da=0 + baustein=ok + ablauf_gesetzt_ms etwa gleich lebte_ms + grund=weg")
    print("  -> der Gegenstand ist ein Partikel-Gegenstand mit Ablaufzeit. ablauf_gesetzt_ms=unbekannt/0 -> keine Ablaufzeit gelesen.")
    print("  neu=0 in allen Fenstern, Kevin sieht aber Brocken -> die Brocken sind KEINE Gegenstaende der Welt (reine Partikel).")


STUECK = {3: "l_hand", 4: "l_unterarm", 5: "l_oberarm", 6: "r_hand", 7: "r_unterarm", 8: "r_oberarm", 9: "l_fuss", 10: "l_unterschenkel",
          11: "l_oberschenkel", 12: "r_fuss", 13: "r_unterschenkel", 14: "r_oberschenkel", 15: "bruch_l_arm", 16: "bruch_l_unterarm",
          17: "bruch_r_arm", 18: "bruch_r_unterarm", 19: "bruch_l_bein", 20: "bruch_l_unterschenkel", 21: "bruch_r_bein",
          22: "bruch_r_unterschenkel", 0: "kopf0", 1: "kopf1", 2: "stueck2", 23: "stueck23"}
TEILE_ARM = ["hand", "unterarm", "oberarm"]
TEILE_BEIN = ["fuss", "unterschenkel", "oberschenkel"]
ZAEHLER_17 = ["kuerzung_durchlauf", "kuerzung_offen", "bruch_stufe", "unter_grenze", "kuerzung_spieler", "kuerzung_ohne_zaehler",
              "durchgelassen_fremd"]


def stuecke(maske_text):
    """'0x1200' -> 'l_fuss+r_fuss' (Stueck-Nummern: recherche-explosion.md 12. Lesung, Bruch-Stuecke: recherche-treffer.md Frage 4)."""
    try:
        maske = int(maske_text, 16)
    except (TypeError, ValueError):
        return ""
    return "+".join(STUECK.get(i, f"bit{i}") for i in range(64) if maske >> i & 1) or "-"


def messung17(zeilen):
    """v0.17.0: Treffer-Tabelle, Hoehle an der Kuerzung, Glieder-Schwelle."""
    print("\n== v0.17.0: Trefferzahl je Waffe und Koerperteil ==")
    erste = lambda art: next(((zeit, text, kv) for zeit, a, text, kv in zeilen if a == art), None)
    alle = lambda art: [(zeit, text, kv) for zeit, a, text, kv in zeilen if a == art]
    start = next((text for _, a, text, _ in zeilen if a == "gestartet"), "")
    schalter = dict(KV.findall(start.replace(",", " ").replace(")", " ")))
    print(f"  Schalter: treffer_tabelle={schalter.get('treffer_tabelle', '(fehlt: Version vor 0.17)')} "
          f"treffer_bruch_stufe={schalter.get('treffer_bruch_stufe', '-')} treffer_schwelle={schalter.get('treffer_schwelle', '-')}")
    for art in ("treffer-tabelle-datei", "treffer-grenzen", "treffer-tabelle", "treffer-hoehle", "treffer-liste", "treffer-schwelle"):
        gefunden = alle(art)
        if not gefunden:
            print(f"  {art}: (keine Zeile)")
        for zeit, text, _ in gefunden:
            print(f"  {zeit}  {text[:400]}")
    # Startpruefung als Ja/Nein
    hoehle = erste("treffer-hoehle")
    tab = erste("treffer-tabelle")
    gesetzt = [t for _, t, _ in alle("treffer-schwelle") if "glieder-schwelle des spiels" in t and "->" in t]
    pruef = []
    pruef.append(["Hoehle drin", "treffer-hoehle: an, ...", "Ja" if hoehle and ": an," in hoehle[1] else "Nein"])
    pruef.append(["Live-Bytes vorher = Original", "vorher 48 8D 8C 24 E0 00 00 00",
                  "Ja" if hoehle and "vorher 48 8D 8C 24 E0 00 00 00" in hoehle[1] else "Nein"])
    pruef.append(["Sprung steht", "gelesen E9 .. .. .. .. 90 90 90",
                  "Ja" if hoehle and re.search(r"gelesen E9 [0-9A-F]{2} [0-9A-F]{2} [0-9A-F]{2} [0-9A-F]{2} 90 90 90", hoehle[1]) else "Nein"])
    pruef.append(["Tabellen gesetzt", "treffer-tabelle: an, N tabellen gesetzt", "Ja" if tab and ": an," in tab[1] else "Nein"])
    liste = alle("treffer-liste")
    eintraege = max([int(m.group(1)) for _, t, _ in liste for m in [re.search(r"treffer-liste: (\d+) eintraege", t)] if m] or [0])
    pruef.append(["Waffenliste der Hoehle gefuellt (sonst laeuft JEDE Waffe unveraendert durch)", "treffer-liste: N eintraege in der hoehle",
                  f"Ja ({eintraege})" if eintraege else "Nein"])
    if schalter.get("treffer_schwelle", "0") == "0":
        aus_zeile = [t for _, t, _ in alle("treffer-schwelle") if ": aus" in t]
        pruef.append(["Schwelle des Spiels NICHT angefasst (treffer_schwelle=0)", "treffer-schwelle: aus (ini treffer_schwelle=0)",
                      "Ja" if aus_zeile and not gesetzt else "Nein"])
    else:
        pruef.append(["Schwelle gesenkt (kommt erst nach dem ersten Treffer im Spiel)", "treffer-schwelle: glieder-schwelle des spiels 100 -> 40",
                      "Ja" if gesetzt else "Nein"])
    fehler = [text for _, _, text, _ in zeilen if "FEHLER" in text and "treffer" in text.split(" ", 1)[0]]
    pruef.append(["keine FEHLER-Zeile der Treffer-Teile", "(keine)", "Ja" if not fehler else f"Nein ({len(fehler)})"])
    print()
    tabelle(["Pruefpunkt", "erwartete Zeile", "Ja/Nein"], pruef)
    zl = alle("treffer-tabelle-zeile")
    if zl:
        print("\n  Gesetzte Tabellen (zuwachs = neu, original = Spiel):")
        kopf = ["tabelle", "gruppe", "wucht", "ereignisse_je_schuss", "je_ereignis", "zuwachs", "original", "waffen", "quelle", "als_kugelwaffe"]
        tabelle(kopf, [[kv.get(k, "") for k in kopf] for _, _, kv in zl])
    # Zaehler der Hoehle: nur Zeilen, in denen sich etwas bewegt hat
    bil = alle("bilanz-treffer")
    print(f"\n  bilanz-treffer: {len(bil)} Zeilen; Verlauf (nur Aenderungen, Zuwachs seit der Zeile davor in Klammern):")
    aus, davor = [], None
    for zeit, _, kv in bil:
        werte = [int(kv.get(k, "0") or 0) for k in ZAEHLER_17]
        if davor is None or werte != davor:
            aus.append([zeit, kv.get("hoehle", "")] + [f"{w} (+{w - (davor[i] if davor else 0)})" for i, w in enumerate(werte)] +
                       [kv.get("liste", ""), kv.get("schwelle_gesetzt", ""), kv.get("glieder", "")])
        davor = werte
    tabelle(["zeit", "hoehle"] + ZAEHLER_17 + ["liste", "schwelle_gesetzt", "glieder_schwelle"], aus)
    # je treffer-Zeile: erreichte Grenzen je Glied + neu fehlende Stuecke
    grenzen = erste("treffer-grenzen")
    if not grenzen:
        print("  (keine treffer-grenzen-Zeile: die Spalte 'erreicht' braucht sie)")
        return
    lim = {}
    for teil in TEILE_ARM + TEILE_BEIN:
        try:
            ab, bruch = grenzen[2].get(teil, "").split("/")
            lim[teil] = (int(ab), int(bruch))
        except ValueError:
            pass
    print("\n  Treffer gegen die Grenzen (nur Zeilen, in denen ein Arm- oder Bein-Zaehler stieg oder ein Stueck neu fehlt).")
    print("  erreicht = was der Zaehler NACH dem Fenster hergibt: 'teil:ab' = Grenze erreicht, 'teil:bruch' = Bruch-Stufe.")
    print("  Welches Koerperteil getroffen wurde, steht nicht im Log - das sagt Kevin (Spalte 'Kevin gesehen' im Testplan).")
    aus = []
    for zeit, _, kv in alle("treffer"):
        plus, nach = liste7(kv.get("plus")), liste7(kv.get("nachher"))
        vor = liste7(kv.get("vorher"))
        neu = kv.get("teile_neu", "")
        if not plus or not nach or (not any(plus[:4]) and neu in ("", "0x0")):
            continue
        for i in range(4):
            if not plus[i] and neu in ("", "0x0"):
                continue
            if not plus[i] and not (kv.get("ruecksetzer", "-") != "-" and str(i) in kv.get("ruecksetzer", "").split(",")):
                continue
            hoechst = (vor[i] if vor else 0) + plus[i]  # Stand vor einem Ruecksetzer im selben Fenster
            teile = TEILE_ARM if i < 2 else TEILE_BEIN
            erreicht = [f"{t}:{'ab' if hoechst >= lim[t][0] else 'bruch'}" for t in teile if t in lim and hoechst >= lim[t][1]]
            aus.append([zeit, kv.get("nr", ""), kv.get("waffe", ""), kv.get("schuesse", ""), kv.get("dist", ""), GLIED[i], plus[i], hoechst,
                        nach[i], " ".join(erreicht) or "unter allen Grenzen", kv.get("ruecksetzer", ""), neu, stuecke(neu)])
    tabelle(["zeit", "nr", "waffe", "schuesse", "dist", "glied", "plus", "hoechststand", "nachher", "erreicht", "ruecksetzer", "teile_neu",
             "stuecke_neu"], aus)
    print("  Lesehilfe: stuecke_neu mit bruch_* = Bruch-Stufe gesetzt; l_/r_ + fuss/unterschenkel/oberschenkel/hand/unterarm/oberarm = ab.")
    print("  Ein Ruecksetzer (Zaehler wieder 0) kommt nur, wenn wirklich ein Stueck 3..14 angenommen wurde.")


def main():
    p = argparse.ArgumentParser(description="Better Gore v0.16.2 / v0.17.0: Mess-Zeilen aus shvi.log auswerten (nur lesen).")
    p.add_argument("log", help="Pfad zu shvi.log")
    p.add_argument("--ab", default="", help="nur Zeilen ab hh:mm (sonst: ab dem letzten 'geladen v')")
    p.add_argument("--tsv", default=os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "waffenliste.tsv"),
                   help="Ziel fuer die Waffenliste (Standard: <mod>\\waffenliste.tsv)")
    p.add_argument("--namen", default=NAMEN_STANDARD, help="weapon_list.inc mit den Waffen-Namen")
    p.add_argument("--kein-tsv", action="store_true", help="waffenliste.tsv nicht schreiben, nur drucken")
    p.add_argument("--alle-liegen", action="store_true", help="bei Messung 4 jede Sekunden-Zeile zeigen, nicht nur Aenderungen")
    a = p.parse_args()
    if not os.path.isfile(a.log):
        sys.exit(f"Log nicht gefunden: {a.log}")
    try:
        sys.stdout.reconfigure(encoding="utf-8")
    except (AttributeError, ValueError):
        pass
    zeilen = lies_log(a.log, a.ab)
    namen = lies_namen(a.namen)
    version = next((text for _, art, text, _ in zeilen if art == "geladen"), "(keine 'geladen'-Zeile im Ausschnitt)")
    print(f"Log: {a.log}\nZeilen des Mods im Ausschnitt: {len(zeilen)}   {version}\nWaffen-Namen: {len(namen)} aus {a.namen}")
    arten = Counter(art for _, art, _, _ in zeilen)
    print("\n== Zeilen je Art (Spalte 'Gefunden' im Messplan) ==")
    for art in ("geladen", "gestartet", "schwellen", "schwellen-wechsel", "waffe-kv", "tabelle-kv", "treffer-messung", "treffer",
                "liegen-messung", "liegen-start", "liegen", "liegen-abriss", "liegen-ende", "liegen-voll", "brocken-messung",
                "brocken-fx-suche", "brocken-fx", "brocken-start", "brocken-neu", "brocken", "brocken-fenster-ende", "bilanz",
                "bilanz-brocken", "treffer-tabelle-datei", "treffer-grenzen", "treffer-tabelle", "treffer-tabelle-zeile", "treffer-hoehle",
                "treffer-schwelle", "treffer-liste", "bilanz-treffer"):
        print(f"  {art:<22} {arten.get(art, 0)}")
    fehler = [(zeit, text) for zeit, _, text, _ in zeilen if "FEHLER" in text]
    print(f"  Zeilen mit FEHLER  {len(fehler)}")
    for zeit, text in fehler:
        print(f"    {zeit}  {text[:200]}")
    zuwachs = messung1(zeilen, namen, a.tsv, not a.kein_tsv, a.log)
    messung2(zeilen)
    messung3(zeilen, namen, zuwachs)
    messung4(zeilen, a.alle_liegen)
    messung6(zeilen)
    messung17(zeilen)
    bilanz = [(zeit, text) for zeit, art, text, _ in zeilen if art == "bilanz"]
    print("\n== letzte bilanz-Zeile ==")
    print(f"  {bilanz[-1][0]}  {bilanz[-1][1]}" if bilanz else "  (keine)")
    brocken = [(zeit, text) for zeit, art, text, _ in zeilen if art == "bilanz-brocken"]
    if brocken:
        print(f"  {brocken[-1][0]}  {brocken[-1][1]}")
    treffer17 = [(zeit, text) for zeit, art, text, _ in zeilen if art == "bilanz-treffer"]
    if treffer17:
        print(f"  {treffer17[-1][0]}  {treffer17[-1][1]}")


if __name__ == "__main__":
    main()

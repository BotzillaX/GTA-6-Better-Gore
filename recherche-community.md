# Recherche Community (15.12.2026) – was andere Gore-/Kampf-Mods machen

Nur gelesen, nichts übernommen. **Alle fremden Adressen sind ungeprüfte Behauptungen aus fremdem Quelltext** – vor
jeder Nutzung an unserer exe (Xbox 1.0.2.1) gegenlesen. PS5-Adressen gelten nicht für unsere Datei.

## Kurzfassung

| Thema | Ergebnis |
|---|---|
| „Better Fighting“ | Unter diesem Namen nichts gefunden. Nächste Verwandte: Brutal Fistfights VI (Ridz, ohne Quelltext), Fight-Club-VI (eyedeuh, nur DLL). |
| GoreVI (Ridz) | Kein Quelltext. „Full limb destruction“ und „Post-mortem damage“ nur als Behauptung auf der Seite. [Vermutung] = Leichenfenster + Oberarm/Oberschenkel-Filter. |
| Glieder-Filter für Kugeln | Im PS5-Projekt VI-Patch belegt (dort NOP auf den Bit-Filter). Für Xbox hat es niemand veröffentlicht – unsere Stelle 0x1426D8BAE ist die eigene Lesung. |
| Abklingzeit je Ped | larp-gore-limit (Xbox, MIT) entfernt fünf Abklingzeit-Sprünge. Für „mehrere Treffer“ wichtig – prüfen, ob sie unsere Zähler bremsen. |
| Stücke bleiben liegen | Niemand hat dazu etwas veröffentlicht. Nur Native-Kandidaten (Namen unbelegt). |

## Quellen

### Kampf
- Brutal Fistfights VI (Ridz): https://gta6-mods.fr/en/brutal-fistfights/ – Treffer-Stopp, Schaden steigt je Treffer
  (0 % → +5 je Treffer → Deckel 35 %), Gesichtsverletzungen. Nur Beschreibung.
- Fight-Club-VI: https://github.com/eyedeuh/Fight-Club-VI – „All rights reserved“, nur README.
- Nahkampf-Natives (nur Namen, VISE-Katalog https://github.com/letilav0/VISE/blob/main/profiles/natives.1.0.2.1.json):
  `_SET_PED_MELEE_MOVESET`, `_SET_PED_MELEE_ABILITY`, `_SET_PED_MELEE_ATTACK_TIMER`, `_SET_PED_MELEE_TARGET_RANGE`,
  `SET_AI_MELEE_WEAPON_DAMAGE_MODIFIER`; Notiz `_SET_DAMAGE_MODIFIER_FOR_DAMAGE_TYPE(ped, 2 /*MELEE*/, mult)` in
  https://github.com/letilav0/VISE/blob/main/docs/re-deep/inventory-weapons-combat-1.0.2.1.md

### Gore mit Quelltext
- **ZiZc3/VI-Patch** (PS5): https://github.com/ZiZc3/VI-Patch/blob/HEAD/src/patches.h
  - Leichenfenster `cmp ecx, 10000` → Maximum (wie unser v0.4).
  - Abtrenn-Chance `max(Spielchance, DM_CH)`, nur echte Waffentreffer (`[rcx+0x78] != 0`), sonst platzen Köpfe beim
    Verbluten (Issue #186).
  - Ganzer Arm/ganzes Bein: Bit-Filter `and [rbp-0x80], rcx` → NOP (PS5 0x50F3BB8).
  - Explosion: Gliederketten-Wurf `jae` → `jmp` („hand -> forearm -> upper arm“).
  - Offen dort: waffenabhängige Chance (Issue #196), Blut-Lebensdauer (Issue #184, Ablaufstelle nicht gefunden).
- **Jose76Tron/larp-gore-limit** (Xbox 1.0.2.1, MIT, 13.12.): https://github.com/Jose76Tron/larp-gore-limit/blob/main/src/gore_limit.cpp
  - RVA 0x4AEF88E, 0x4AEFBCC, 0x4AF0044: `jb` → NOP (Abklingzeit je Ped: Kugel, Typ 1, Explosion)
  - RVA 0x4AF0E50, 0x4AF0EB8: `77 xx` → NOP (zweite Abklingzeit im Glieder-Prüfer)
  - RVA 0x4AF0F3A, 0x4AF0F7A, 0x4AF0FA9, 0x4AF0FCD: 10000 → 0x7FFFFFFF (Leichenfenster)
- **fxceless/bbc-mods, Kettensäge** (GPL-3.0): https://github.com/fxceless/bbc-mods/blob/main/mods/chainsaw/src/rva.rs
  - Ruft den Abtrenn-Weg direkt: Verwalter RVA 0x0AB56D88, Anfrage-Konstruktor 0x01BFC6F0, Bit setzen 0x01B77B50,
    Ausführen 0x033A8E00 (die letzten zwei decken sich mit unserer Lesung 0x141B77B50 / 0x1433A8E00).
  - Anfrage +0x6E = 1 umgeht laut Kommentar die Prüfung bei 0x1433A8EDD (passt zu unserem R+0x6E „Wurf entfällt“).
  - Stück-Nummern wie bei uns: Kopf 0; 3/4/5, 6/7/8 Arme; 9/10/11, 12/13/14 Beine.
  - Kommentare wirken KI-geschrieben („verified!“) – nur als Hinweis.

### Native-Kandidaten (Namen mit `_` sind inoffiziell, Wirkung unbelegt)
- Bruch/Abtrennen: `ENTITY::_BREAK_ENTITY_FRAGMENT_AT_BONE`, `_IS_FRAGMENT_BONE_BROKEN`, `PED::_RESET_PED_LIMB_HEALTH`
- Verbleib: `PED::_BLOCK_PED_CLEANUP_FOR_TIME`, `ENTITY::_PERSISTENCE_ADD_ENTITY`, `SET_ENTITY_AS_MISSION_ENTITY`,
  `SET_CORPSE_SLEEPS_ALONE`, `SET_PED_POPULATION_BUDGET`
- Blut: `_ADD_BLOOD_POOLS_FOR_PED`, `_ADD_BLOOD_POOL_AT_COORDS`, `APPLY_PED_DAMAGE_PACK`
- Kein Native mit DISMEMBER/GORE/SEVER/GIB in VISE- oder ScriptHook-VI-Katalog.

## Lücken
GitHub-Code-Suche ohne Anmeldung nicht möglich; portwatch-vi.xyz und chiev Seite 2–5 nicht gelesen; Kommentare zu
GoreVI nicht lesbar. GoreVI.asi ist noch nicht statisch gelesen (Plan Schritt 0).

## Was wir daraus mitnehmen (noch nichts gebaut)
1. Die Abklingzeiten aus larp-gore-limit an unserer exe gegenlesen: bremsen sie Mehrfach-Treffer am selben Ped?
2. Regel aus VI-Patch #186 beachten: nur echte Waffentreffer zählen lassen, sonst platzen Köpfe beim Verbluten.
3. Für „liegen bleiben“ die Verbleib-Natives als möglichen fertigen Weg prüfen, bevor Spielcode geändert wird.

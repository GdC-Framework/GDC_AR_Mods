"""Moves the GDC missions from Reforger Lobby Community to the original Reforger Lobby.

For each mission of the list below:
  - game mode (PS_GameModeCoop of the mission layers): writes the GDC values of the RL settings that are missing
    (no hard freeze, no automatic briefing-to-game switch, unclaimed slots kept, base game group menu kept, chat
    open). A value already set by the mission is kept and reported;
  - addons.json (GDC_AR_Missions/_ServerConfigs): removes GDC RL-CVON (it brought Reforger Lobby Community) and lists,
    right after GDC Core, the PSCore + Reforger Lobby pair with a fixed version, then GDC RL Fixes.

Dry run by default: prints what would change. --apply writes the files (line endings kept).
Close the Workbench before --apply: it would overwrite the layers when saving the world.

    python Tools/RLMigration/migrate_missions.py [--apply] [--only "Entre Deux"]
"""
import argparse
import json
import re
import sys
from pathlib import Path

REPO = Path(__file__).resolve().parents[2]
WORLDS = REPO / "GDC_AR_Missions/GDC_Missions/worlds/tanin69"
CONFIGS = REPO / "GDC_AR_Missions/_ServerConfigs/tanin69"

# Mission: (layer holding the game mode, server config folder or None)
MISSIONS = {
    "Ca Flume": ("Ca Flume/Ca_Flume_Layers/default.layer", "Ca Flume"),
    "Easy Csorgy": ("Easy Csorgy/Easy_Csorgy_Layers/managers.layer", "Easy Csorgy"),
    "Entre Deux": ("Entre Deux/Entre_Deux_Layers/default.layer", "Entre Deux"),
    "Gulf Coast 01": ("Gulf Coast Mission 01/GulfCoast_mission01_Layers/default.layer", "Gulf Coast Mission 01"),
    "Gulf Coast 02": ("Gulf Coast Mission 02/GulfCoast_mission02_Layers/default.layer", "Gulf Coast Mission 02"),
    "Gulf Coast 03": ("Gulf Coast Mission 03/GulfCoast_mission03_Layers/default.layer", "Gulf Coast Mission 03"),
    "Gulf Coast 04": ("Gulf Coast Mission 04/GulfCoast_mission04_Layers/default.layer", "Gulf Coast Mission 04"),
    "Gulf Coast 05": ("Gulf Coast Mission 05/GulfCoast_mission05_Layers/default.layer", "Gulf Coast Mission 05"),
    "Gulf Coast 06": ("Gulf Coast Mission 06/GulfCoast_mission06_Layers/default.layer", "Gulf Coast Mission 06"),
    "Gulf Coast 06b": ("Gulf Coast Mission 06b/GulfCoast_mission06b_Layers/default.layer", "Gulf Coast Mission 06b"),
    "ZFR Fish Trap": ("Liberate ZFR - Fish Trap/Liberate_ZFR_2_Fish_Trap_Layers/default.layer",
                      "Liberate ZFR - Fish Trap"),
    "ZFR Sabotage": ("Liberate ZFR - Sabotage/Liberate_ZFR_1_Sabotage_Layers/default.layer",
                     "Liberate ZFR - Sabotage"),
    "ZPR 1": ("Liberate ZPR 1 - Mal Ambushe/Liberate_ZPR_1_Mal_Ambushe_Layers/default.layer",
              "Liberate ZPR 1 - Mal Ambushe"),
    "ZPR 2": ("Liberate ZPR 2 - Papers please/Liberate_ZPR_2_Papers_Please_Layers/default.layer",
              "Liberate ZPR 2 - Papers please"),
    "ZPR 3": ("Liberate ZPR 3 - Nid de frelons/Liberate_ZPR_3_Nid_de_frelons_Layers/managers.layer",
              "Liberate ZPR 3 - Nid de frelons"),
    "ZPR 3b": ("Liberate ZPR 3b - Nid de frelons 2nde chance/"
               "Liberate_ZPR_3b_Nid_de_frelons_2nde_chance_Layers/managers.layer",
               "Liberate ZPR 3b - Nid de frelons 2nde chance"),
    "ZPR 4": ("Liberate ZPR 4 - Vol au dessus nid de coucou/Liberate_ZPR_4_Vol_Coucou_Layers/managers.layer",
              "Liberate ZPR 4 - Vol au dessus nid de coucou"),
    "Marsoc 01": ("Marsoc 01/Marsoc_01_Layers/default.layer", "Marsoc 01"),
    "Murabat": ("Murabat_Dernier_Bastion/Murabat_Layers/default.layer", "Murabat_Dernier_Bastion"),
    "Return To Babaorum": ("Return To Babaorum/RTB_Layers/default.layer", "Return To Babaorum"),
    "Davay": ("_En cours/Davai_duy_na_Gruwice/Davay_duy_na_Gruwice_Layers/default.layer",
              "_En cours/Davai_duy_na_Gruwice"),
    "Puree de poix": ("_En cours/Puree de poix/Puree_de_poix_Layers/default.layer", "_En cours/Puree de poix"),
    "Plus grave": ("_Tests/plus_grave_Layers/default.layer", None),
    "Simply City": ("_Tests/Simply City_Layers/game/framework.layer", None),
}

# GDC values, same as the mission skeleton (MM Tools, Configs/GDC MM/MissionSkeleton.conf)
GAME_MODE_VALUES = {
    "m_iHardFreezeTime": "0",
    "m_bStageTimerEnabled": "0",
    "m_bRemoveRedundantUnits": "0",
    "m_bDisableVanillaGroupMenu": "0",
    "m_bDisableChat": "0",
}

BRIDGE_ID = "BCA23F9DDF701E02"  # GDC RL-CVON, brings Reforger Lobby Community
CORE_ID = "663710CD8BEB01D4"
LOBBY_MODS = [
    {"modId": "1337133713371337", "name": "PSCore", "version": "1.6.13"},
    {"modId": "5EAF2B0473DB5A99", "name": "Reforger Lobby", "version": "1.6.121"},
    {"modId": "67DDBE71BC69D657", "name": "GDC RL Fixes"},
]


def newline_of(text):
    return "\r\n" if "\r\n" in text else "\n"


def entity_block(lines, start):
    """Index of the line closing the entity opened at lines[start] (braces in quoted strings ignored)."""
    depth = 0
    for i in range(start, len(lines)):
        stripped = re.sub(r'"[^"]*"', '""', lines[i])
        depth += stripped.count("{") - stripped.count("}")
        if depth == 0:
            return i
    raise ValueError("unclosed entity")


def migrate_layer(path, apply):
    raw = path.read_bytes().decode("utf-8")
    nl = newline_of(raw)
    lines = raw.split(nl)
    starts = [i for i, line in enumerate(lines) if re.match(r"\s*PS_GameModeCoop ", line)]
    if len(starts) != 1:
        return [f"ERROR: {len(starts)} PS_GameModeCoop in the layer"], False

    start = starts[0]
    end = entity_block(lines, start)
    indent = re.match(r"\s*", lines[start]).group(0) + " "

    # Direct properties of the entity: depth 1 inside its block, "name value" lines
    props = {}
    last_prop = None
    depth = 0
    for i in range(start, end):
        stripped = re.sub(r'"[^"]*"', '""', lines[i])
        if depth == 1:
            m = re.match(re.escape(indent) + r"(\w+) (.*)$", lines[i])
            if m and not stripped.rstrip().endswith("{"):
                props[m.group(1)] = m.group(2)
                last_prop = i
        depth += stripped.count("{") - stripped.count("}")
    if last_prop is None:
        return ["ERROR: no property line found in the game mode"], False

    notes, added = [], []
    for key, value in GAME_MODE_VALUES.items():
        if key in props:
            if props[key] != value:
                notes.append(f"kept {key} {props[key]} (GDC value: {value})")
        else:
            added.append(f"{indent}{key} {value}")
    if added:
        notes.append("adds " + ", ".join(a.strip() for a in added))
        lines[last_prop + 1:last_prop + 1] = added
        if apply:
            path.write_bytes(nl.join(lines).encode("utf-8"))
    return notes or ["game mode already up to date"], bool(added)


def migrate_addons(path, apply):
    raw = path.read_bytes().decode("utf-8")
    nl = newline_of(raw)
    data = json.loads(raw)
    mods = data["mods"]
    ids = [m["modId"] for m in mods]
    if LOBBY_MODS[1]["modId"] in ids:
        return ["addons.json already lists Reforger Lobby"], False
    if CORE_ID not in ids:
        return ["ERROR: addons.json without GDC Core"], False

    mods = [m for m in mods if m["modId"] != BRIDGE_ID]
    core = next(i for i, m in enumerate(mods) if m["modId"] == CORE_ID)
    mods[core + 1:core + 1] = [dict(m) for m in LOBBY_MODS]
    data["mods"] = mods
    text = json.dumps(data, indent=4, ensure_ascii=False)
    if raw.endswith(("\n", "\r\n")):
        text += "\n"
    text = text.replace("\n", nl)
    if apply:
        path.write_bytes(text.encode("utf-8"))
    return [("removes GDC RL-CVON, " if BRIDGE_ID in ids else "") + "adds PSCore 1.6.13, Reforger Lobby 1.6.121, "
            "GDC RL Fixes after GDC Core: " + " > ".join(m["name"] for m in mods)], True


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--apply", action="store_true", help="write the files (dry run otherwise)")
    parser.add_argument("--only", action="append", help="mission name from the list (repeatable)")
    args = parser.parse_args()

    names = args.only or list(MISSIONS)
    unknown = [n for n in names if n not in MISSIONS]
    if unknown:
        sys.exit(f"Unknown mission(s): {', '.join(unknown)}. Known: {', '.join(MISSIONS)}")

    errors = changed = 0
    for name in names:
        layer, config = MISSIONS[name]
        print(f"== {name}")
        results = [migrate_layer(WORLDS / layer, args.apply)]
        if config:
            results.append(migrate_addons(CONFIGS / config / "addons.json", args.apply))
        else:
            results.append((["no addons.json"], False))
        for notes, did in results:
            changed += did
            for note in notes:
                errors += note.startswith("ERROR")
                print("   " + note)
    print(f"\n{'Written' if args.apply else 'Dry run'}: {changed} file(s) {'changed' if args.apply else 'to change'}, "
          f"{errors} error(s).")
    sys.exit(1 if errors else 0)


if __name__ == "__main__":
    main()

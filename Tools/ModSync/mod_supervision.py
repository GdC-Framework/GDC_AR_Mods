"""Supervision of the addons GDC depends on, around the game -> Workbench sync (sync_workbench_mods.py).

What is not specific to GDC is done by the gdc-enfusion-mcp tools, called by the gdc-mod-supervision skill:
addon_snapshot (keep the old versions), addon_diff and addon_exposure (what changed, what GDC relies on),
mod_conflicts (conflicts between the mods of a server list). This script keeps what is GDC's own: the scope,
the state of the last supervision, the checks and the load order rule.

Commands:
  scope   lists the supervised addons: the GDC root projects and all their dependencies, recursively
  before  run BEFORE the sync: shows the sync plan for the supervised addons (writes last_run.json)
  after   run AFTER the sync: the supervised addons whose version differs from the last supervision (with the
          published changelog and whether a snapshot of the old version exists), the addons new in the scope,
          and the checks (obsolete .pak, dependency versions, MissionTests addon list, load order rule).
          Writes report.json.
  candidate  preventive supervision of an addon not in the modset yet (downloaded folder): its dependencies and
          what it changes in the game. Local only; writes candidate_<GUID>.json.
  order   checks server mod lists against the load order rule (MM Tools ServerMods.conf); --apply rewrites the
          repo's _ServerConfigs lists by the rule first
  save    records the current versions as supervised (state.json), once the report is published

Settings, in supervision/config.json: roots (GDC projects), extra (mods no GDC project requires but the missions load),
families (mods that coordinate with each other: their internal conflicts are not reported), not_in_mission_tests and
mission_tests_via_dependency (mods absent on purpose from the MissionTests list), order of GDC Core's dependencies.
The load order rule itself is ServerMods.conf, in GDC_MM_Tools; a summary is in README.md. A 'version' added by hand to
a list, to get around a broken update, is kept by order --apply.
'before' matters: the sync replaces the whole folder of a mod, and without a snapshot nothing can be compared.
supervision/conflicts.txt keeps the conflicts of the last supervision, to spot the new ones. A call to the previous
version of a function is detected in the text: a conditional call counts as a call.

Needs gdc-enfusion-mcp: run it with C:/Dev/Enfusion/gdc-enfusion-mcp/.venv/Scripts/python.exe.
The game and the Workbench may stay open: the script only reads.
"""
import argparse
import datetime
import json
import os
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import sync_workbench_mods as sync  # noqa: E402

try:
    from gdc_enfusion_mcp import config as emcp_config
    from gdc_enfusion_mcp.formats.pak import read_file, read_index
    from gdc_enfusion_mcp.tools.addon_compare import snapshots_of
    from gdc_enfusion_mcp.tools.mod_conflicts import MODDED_CLASS, resolve_order
except ImportError:
    sys.exit("gdc_enfusion_mcp not found: run this script with C:/Dev/Enfusion/gdc-enfusion-mcp/.venv/Scripts/python.exe")

REPO = Path(__file__).resolve().parents[2]
# The mods with their own repository, cloned next to this one
MOD_REPOS = [REPO.parent / name for name in
             ("GDC_Core", "GDC_Equipment", "GDC_RL_Fixes", "GDC_RL_CVON", "GDC_MM_Tools", "GDC_AR_Lib")]
# Private mission repository of tanin69 (missions, their server configs, MissionTests): used when it is there
MISSIONS_REPO = REPO.parent / "GDC_Missions_tanin"
if MISSIONS_REPO.is_dir():
    MOD_REPOS.append(MISSIONS_REPO)
SUPERVISION_DIR = Path(__file__).resolve().parent / "supervision"
STATE_FILE = SUPERVISION_DIR / "state.json"
CONFIG_FILE = SUPERVISION_DIR / "config.json"
# Run data: outside the repo, only useful on this PC. Old versions are kept by addon_snapshot, in its own folder.
WORK_DIR = Path(sync.MY_GAMES) / "GDC_ModSupervision"
LAST_RUN = WORK_DIR / "last_run.json"
GAME_PATH = Path(os.environ.get("ENFUSION_GAME_PATH", r"C:\Program Files (x86)\Steam\steamapps\common\Arma Reforger"))
MISSION_TESTS_SCRIPT = MISSIONS_REPO / "Tools" / "MissionTests" / "run_mission_test.ps1"

GPROJ_ID_RE = re.compile(r'^\s*ID\s+"([^"]+)"', re.MULTILINE)
GPROJ_GUID_RE = re.compile(r'^\s*GUID\s+"([0-9A-F]{16})"', re.MULTILINE)
GPROJ_TITLE_RE = re.compile(r'^\s*TITLE\s+"([^"]*)"', re.MULTILINE)
GPROJ_DEPS_RE = re.compile(r"Dependencies\s*\{([^}]*)\}", re.MULTILINE)


# --- Projects and addons ---------------------------------------------------------------------------------------

def read_gproj(path):
    text = Path(path).read_text(encoding="utf-8-sig", errors="replace")
    deps = GPROJ_DEPS_RE.search(text)

    def first(regex):
        match = regex.search(text)
        return match.group(1) if match else ""

    return {"id": first(GPROJ_ID_RE), "guid": first(GPROJ_GUID_RE), "title": first(GPROJ_TITLE_RE),
            "dependencies": re.findall(r'"([0-9A-F]{16})"', deps.group(1)) if deps else []}


def local_projects():
    """GDC projects of the repositories, by GUID (the Tools test projects are not GDC addons)."""
    projects = {}
    for repo in [REPO, *MOD_REPOS]:
        if not repo.is_dir():
            sys.exit(f"{repo.name} repository not found: clone it in {repo.parent}")
        for gproj in repo.rglob("addon.gproj"):
            if ".git" in gproj.parts or "Tools" in gproj.relative_to(repo).parts:
                continue
            info = read_gproj(gproj)
            if info["guid"]:
                info["folder"] = gproj.parent
                projects[info["guid"]] = info
    return projects


def load_config():
    with open(CONFIG_FILE, encoding="utf-8") as file:
        return json.load(file)


# Rule of the server mod lists, shared with the MM Tools plugin "Server Config" (GDC_MMServerModsConfig)
LIST_RULE_FILE = REPO.parent / "GDC_MM_Tools" / "GDC AR Mission Maker Tools" / "Configs" / "GDC MM" / "ServerMods.conf"
CONF_TOKEN_RE = re.compile(r'"(?:[^"\\]|\\.)*"|[{}]|[^\s{}"]+')


def parse_conf(text):
    """Enfusion .conf text as nested dicts: an object's properties by name, a "key { ... }" block holding items as a
    list (quoted strings, or objects written 'Class "{GUID}" { ... }', their class under "_class")."""
    tokens = CONF_TOKEN_RE.findall(text)

    def unquote(token):
        return token[1:-1] if token.startswith('"') else token

    def body(i):
        props, items = {}, []
        while i < len(tokens) and tokens[i] != "}":
            token = tokens[i]
            nxt = tokens[i + 1] if i + 1 < len(tokens) else ""
            after = tokens[i + 2] if i + 2 < len(tokens) else ""
            if token.startswith('"'):                           # string item of a list
                items.append(unquote(token))
                i += 1
            elif nxt.startswith('"') and after == "{":            # Class "{GUID}" { ... }: object item of a list
                value, i = body(i + 3)
                value["_class"] = token
                items.append(value)
            elif nxt == "{":                                     # key { ... }
                value, i = body(i + 2)
                props[token] = value
            elif after.startswith('"') and i + 3 < len(tokens) and tokens[i + 3] == "{":  # key Class "{GUID}" { ... }
                value, i = body(i + 4)
                value["_class"] = nxt
                props[token] = value
            else:                                                # key value
                props[token] = unquote(nxt)
                i += 2
        result = items if items and not props else props
        return result, i + 1

    root, _ = body(2 if len(tokens) > 1 and tokens[1] == "{" else 0)
    return root


def load_list_rule():
    """The list rule of the MM Tools config, in the shape OrderRule uses."""
    conf = parse_conf(LIST_RULE_FILE.read_text(encoding="utf-8-sig"))

    def mods(value):
        return [{"modId": m["m_sModId"], "name": m.get("m_sName", m["m_sModId"])} for m in (value or [])
                if isinstance(m, dict)]

    pinned, after_pinned = {}, {}
    for lobby in conf.get("m_aLobbies") or []:
        lobby_pinned = mods(lobby.get("m_aPinned"))
        pinned.update({m["modId"]: m["name"] for m in lobby_pinned})
        unpinned = mods(lobby.get("m_aUnpinned"))
        for m in unpinned:
            # One mod of a lobby listed: all of them must be
            after_pinned[m["modId"]] = {"name": m["name"],
                                        "with": [o["modId"] for o in lobby_pinned + unpinned if o is not m]}
    load_before = conf.get("m_LoadBefore") or {}
    return {
        "sequence": mods(conf.get("m_aBase")),
        "lobby_after": int(conf.get("m_iLobbyAfterBase", 1)),
        "pinned_after_core": pinned,
        "after_pinned": after_pinned,
        "ace": load_before.get("m_sModId", ""),
        "after_ace": {m["modId"]: m["name"] for m in mods(conf.get("m_aLoadAfter"))},
    }


def resolve_scope(config, projects, workbench, game):
    """Supervised addons by GUID: roots and their recursive dependencies.

    Each entry: guid, name, gproj_id, version, source (local/workbench/game/missing), roots (GDC roots needing it).
    """
    scope = {}
    pending = []
    for root_id in config["roots"]:
        root = next((p for p in projects.values() if p["id"] == root_id), None)
        if not root:
            print(f"  ! root project '{root_id}' not found in the repo")
            continue
        pending.append((root["guid"], root["id"]))
    # Addons no root depends on but GDC missions load (the lobby): supervised with their dependencies
    for guid, reason in config.get("extra", {}).items():
        pending.append((guid, reason))

    while pending:
        guid, root_id = pending.pop()
        if guid in sync.VANILLA_IDS:
            continue
        if guid in scope:
            if root_id not in scope[guid]["roots"]:
                scope[guid]["roots"].append(root_id)
            continue
        entry = {"guid": guid, "roots": [root_id], "local": guid in projects}
        wb, gm = workbench.get(guid), game.get(guid)
        if wb:
            entry.update(name=wb.name, version=wb.version, source="workbench", folder=wb.folder,
                         gproj_id=gproj_id_of(wb.path), dependencies=wb.dependencies)
        elif gm:
            entry.update(name=gm.name, version=gm.version, source="game only", folder=gm.folder,
                         gproj_id=gproj_id_of(gm.path), dependencies=gm.dependencies)
        elif guid in projects:
            p = projects[guid]
            entry.update(name=p["title"] or p["id"], version="local", source="local", folder=str(p["folder"]),
                         gproj_id=p["id"], dependencies=p["dependencies"])
        else:
            entry.update(name=guid, version="", source="missing", folder="", gproj_id="", dependencies=[])
        if guid in projects:
            # A GDC project's own dependencies come from its source, not from its published copy
            entry["dependencies"] = projects[guid]["dependencies"]
        scope[guid] = entry
        pending.extend((dep, root_id) for dep in entry["dependencies"])
    return scope


def gproj_id_of(folder):
    gproj = sync.project_file(folder)
    return read_gproj(gproj)["id"] if gproj else ""


def addon_paks(folder):
    return sorted(Path(folder).glob("*.pak"))


def base_game_paths():
    paths = set()
    for pak in (GAME_PATH / "addons").rglob("*.pak"):
        try:
            paths.update(e.path.lower() for e in read_index(pak))
        except Exception:  # noqa: BLE001 - an unreadable pak only reduces the check
            pass
    return paths


# --- Checks ----------------------------------------------------------------------------------------------------

def mission_tests_addons():
    if not MISSION_TESTS_SCRIPT.is_file():
        return None
    text = MISSION_TESTS_SCRIPT.read_text(encoding="utf-8")
    match = re.search(r"^\$addons\s*=\s*'([^']*)'", text, re.MULTILINE)
    if not match:
        return None
    addons = set(match.group(1).split(","))
    # The lobby addons the -Lobby switch puts in place of the LOBBY placeholder
    lobbies = re.search(r"^\$lobbyAddons\s*=\s*@\{([^}]*)\}", text, re.MULTILINE)
    if lobbies:
        for value in re.findall(r"=\s*'([^']*)'", lobbies.group(1)):
            addons.update(value.split(","))
    return addons


def run_checks(scope, workbench, config):
    issues = []
    for entry in scope.values():
        if entry["source"] == "missing":
            issues.append({"addon": entry["name"], "check": "missing",
                           "detail": f"dependency of {', '.join(entry['roots'])} found neither in the Workbench nor in the game"})
            continue
        if entry["source"] == "game only" and not entry["local"]:
            issues.append({"addon": entry["name"], "check": "missing from Workbench",
                           "detail": "present in the game only: run the sync"})
        wb = workbench.get(entry["guid"])
        if not wb:
            continue
        stale = wb.stale_paks()
        if stale:
            issues.append({"addon": wb.name, "check": "obsolete pak", "detail": ", ".join(stale)})
        if not wb.is_complete():
            issues.append({"addon": wb.name, "check": "incomplete", "detail": "missing manifest or corrupted flag"})
        # Minimum versions required by this addon's dependencies
        data = json.loads((Path(wb.path) / "ServerData.json").read_text(encoding="utf-8-sig"))
        for dep in (data.get("revision") or {}).get("dependencies") or []:
            installed = workbench.get(dep.get("assetId", ""))
            wanted = dep.get("version", "")
            if installed and wanted and (sync.parse_version(installed.version) or ()) < (sync.parse_version(wanted) or ()):
                issues.append({"addon": wb.name, "check": "dependency version",
                               "detail": f"needs {installed.name} {wanted}, Workbench has {installed.version}"})

    tests = mission_tests_addons()
    if tests is not None:
        left_out = set(config.get("not_in_mission_tests", [])) | set(config.get("mission_tests_via_dependency", {}))
        for entry in scope.values():
            if entry.get("gproj_id") and entry["gproj_id"] not in tests and entry["gproj_id"] not in left_out:
                issues.append({"addon": entry["name"], "check": "MissionTests addon list",
                               "detail": f"'{entry['gproj_id']}' missing from $addons in run_mission_test.ps1"})
    return issues


# --- Commands --------------------------------------------------------------------------------------------------

def load_state():
    if STATE_FILE.is_file():
        with open(STATE_FILE, encoding="utf-8") as file:
            return json.load(file)
    return {"artifact_url": "", "supervised_at": "", "versions": {}}


def context():
    projects = local_projects()
    workbench = sync.read_addons(sync.WORKBENCH_ADDONS)
    game = sync.read_addons(sync.GAME_ADDONS)
    scope = resolve_scope(load_config(), projects, workbench, game)
    return projects, workbench, game, scope


def cmd_scope(_args):
    _, _, _, scope = context()
    for entry in sorted(scope.values(), key=lambda e: e["name"].lower()):
        print(f"  {entry['name']:<45} {entry['version']:<14} {entry['source']:<10} needed by {', '.join(sorted(entry['roots']))}")
    print(f"\n{len(scope)} supervised addon(s).")


def cmd_before(_args):
    """The sync plan for the supervised addons. The old versions are kept with the addon_snapshot tool."""
    _, workbench, game, scope = context()
    updates, additions, notes = sync.build_plan(game, workbench)
    WORK_DIR.mkdir(parents=True, exist_ok=True)
    planned = []
    for source, wb in updates:
        if source.id not in scope:
            continue
        kind = "GDC addon" if scope[source.id]["local"] else "kept" if wb.version in kept_versions(wb.id) else "NOT KEPT"
        print(f"  update  {wb.name} {wb.version} -> {source.version} ({kind})")
        planned.append({"guid": wb.id, "name": wb.name, "from": wb.version, "to": source.version})
    for source, _ in additions:
        print(f"  new     {source.name} {source.version} (added by the sync)")
        planned.append({"guid": source.id, "name": source.name, "from": "", "to": source.version})
    for note in notes:
        print(f"  note    {note}")
    LAST_RUN.write_text(json.dumps({"date": datetime.datetime.now().isoformat(timespec="seconds"),
                                    "planned": planned, "notes": notes}, indent=1), encoding="utf-8")
    out_of_scope = [s.name for s, _ in updates if s.id not in scope]
    print(f"\n{len(planned)} supervised addon(s) will change, {len(out_of_scope)} other(s): {', '.join(out_of_scope) or '-'}")
    print(f"Snapshots (addon_snapshot): {emcp_config.snapshot_dir()}")


def kept_versions(guid):
    """Versions of an addon kept by the addon_snapshot tool."""
    return {version for version, _, _ in snapshots_of(guid)}


def cmd_after(args):
    projects, workbench, game, scope = context()
    state = load_state()
    previous = state.get("versions", {})
    changed = []
    for entry in sorted(scope.values(), key=lambda e: e["name"].lower()):
        wb = workbench.get(entry["guid"])
        old_version = previous.get(entry["guid"], {}).get("version", "")
        if not wb or not old_version or old_version == wb.version:
            continue
        item = {"guid": wb.id, "name": wb.name, "gproj_id": entry["gproj_id"], "from": old_version,
                "to": wb.version, "gdc": entry["local"], "roots": sorted(entry["roots"])}
        # Changelog of the installed version as published, or a link to it (ACE: GitHub release)
        server_data = json.loads((Path(wb.path) / "ServerData.json").read_text(encoding="utf-8-sig"))
        item["installed_changelog"] = ((server_data.get("revision") or {}).get("changelog") or "").strip()
        # Our own addons: their history is in git and CHANGELOG.md
        item["old_kept"] = None if entry["local"] else old_version in kept_versions(wb.id)
        changed.append(item)

    new_entries = [e["name"] for e in scope.values() if e["guid"] not in previous and e["source"] != "missing"]
    report = {"date": datetime.datetime.now().isoformat(timespec="seconds"),
              "previous_supervision": state.get("supervised_at", ""),
              "scope": [{k: e[k] for k in ("guid", "name", "gproj_id", "version", "source", "roots", "local")}
                        for e in sorted(scope.values(), key=lambda e: e["name"].lower())],
              "changed": changed, "new_in_scope": sorted(new_entries) if previous else [],
              "checks": run_checks(scope, workbench, load_config()) + order_checks(projects, workbench, game)}
    if LAST_RUN.is_file():
        report["sync_run"] = json.loads(LAST_RUN.read_text(encoding="utf-8"))
    out = Path(args.output) if args.output else WORK_DIR / "report.json"
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text(json.dumps(report, indent=1, default=sorted), encoding="utf-8")

    for item in changed:
        kept = {None: "GDC addon", True: "old version kept", False: "old version NOT kept"}[item["old_kept"]]
        print(f"  changed {item['name']}: {item['from']} -> {item['to']}  ({kept}; needed by {', '.join(item['roots'])})")
    for name in report["new_in_scope"]:
        print(f"  new     {name}")
    for issue in report["checks"]:
        print(f"  check   {issue['addon']}: {issue['check']} - {issue['detail']}")
    if not previous:
        print("  note    first supervision: no previous versions recorded, nothing compared")
    print(f"\n{len(scope)} supervised, {len(changed)} changed, {len(report['checks'])} check issue(s). Report: {out}")


SERVER_CONFIG = REPO / "GDC_AR_Missions" / "_ServerConfigs" / "addons.json"


# --- Load order rule (MM Tools ServerMods.conf) ---------------------------------------------------------------

class OrderRule:
    """The load order rule of the server mod lists and the checks that go with it."""

    def __init__(self, projects, workbench, game):
        self.rule = load_list_rule()
        self.core_dependency_order = load_config()["load_order"]["core_dependency_order"]
        self.projects, self.workbench, self.game = projects, workbench, game
        self.sequence = [e["modId"] for e in self.rule["sequence"]]
        self.core = self.sequence[0]
        # Lobby mods the rule wants with a fixed version, right after GDC Core (never dropped). None in the GDC rule
        self.pinned = list(self.rule.get("pinned_after_core", {}))
        # Lobby mods listed without a version, right after the pinned ones (PSCore, Reforger Lobby, GDC RL Fixes)
        self.after_pinned = self.rule.get("after_pinned", {})
        self.missions = {g for g, p in projects.items() if MISSIONS_REPO in Path(p["folder"]).parents}

    def dependencies(self, guid):
        if guid in self.projects:
            return self.projects[guid]["dependencies"]
        addon = self.workbench.get(guid) or self.game.get(guid)
        return addon.dependencies if addon else []

    def closure(self, guids):
        return set(resolve_order(list(guids), self.dependencies, ignored=sync.VANILLA_IDS)[0])

    def name(self, guid):
        if guid in self.projects:
            return self.projects[guid]["title"] or self.projects[guid]["id"]
        addon = self.workbench.get(guid) or self.game.get(guid)
        return addon.name if addon else guid

    def expected_sequence(self, ids):
        """GDC sequence with the pinned mods listed in ids inserted right after GDC Core, then the addons that
        follow them."""
        pinned = [g for g in self.pinned if g in ids] + [g for g in self.after_pinned if g in ids]
        cut = self.rule["lobby_after"]
        return self.sequence[:cut] + pinned + self.sequence[cut:]

    def reorder(self, entries, full_list):
        """Entries ({modId, name[, version]}) rearranged by the rule, each kept whole. A mission list keeps top-level
        mods only: entries that are dependencies of other entries are dropped, except the lobby mods, placed right after
        GDC Core, and the ones with a fixed version. The global list (full_list) holds every mod, dependencies included, in the
        resolved load order."""
        ids = [e["modId"] for e in entries]
        by_id = {e["modId"]: e for e in entries}
        gdc = set(self.sequence) | self.missions
        brought_by_gdc = self.closure([g for g in ids if g in gdc]) - gdc
        others = [g for g in ids if g not in gdc and g not in brought_by_gdc and g not in self.pinned
                  and g not in self.after_pinned]
        if not full_list:
            # Drop entries another entry already brings (TilW comes with GDC AR Lib, for instance), except pinned ones:
            # a version fixed by hand works around a broken update
            others = [g for g in others if by_id.get(g, {}).get("version")
                      or not any(g in self.closure([o]) - {o} for o in others if o != g)]
        top = others + [g for g in self.expected_sequence(ids) if g in ids] + [g for g in ids if g in self.missions]
        if full_list:
            top = resolve_order(top, self.dependencies, ignored=sync.VANILLA_IDS)[0]
        result = []
        for g in top:
            entry = dict(by_id.get(g, {"modId": g}))
            entry["name"] = entry.get("name") or self.name(g)
            result.append(entry)
        return result

    def check_list(self, entries, full_list=False):
        """Problems of a mod list against the rule, as sentences. The global list (full_list) holds every mod without
        fixed versions: the pinned mods' versions are checked in mission lists only."""
        ids = [e["modId"] for e in entries]
        problems = []
        order, _ = resolve_order(ids, self.dependencies, ignored=sync.VANILLA_IDS)
        # Pinned mods count only when listed by hand: a lobby brought by GDC RL-CVON is not checked
        present = [g for g in self.expected_sequence(ids) if g in order]
        if [g for g in order if g in present] != present:
            problems.append("GDC sequence out of order: " + " > ".join(self.name(g) for g in order if g in present))
        for entry in entries:
            if not full_list and entry["modId"] in self.pinned and not entry.get("version"):
                problems.append(f"{self.name(entry['modId'])} listed without a fixed version")
        if not full_list:
            for g, spec in self.after_pinned.items():
                listed = [w for w in spec["with"] if w in ids]
                if listed and g not in ids:
                    problems.append(f"{spec['name']} missing: list it with {self.name(listed[-1])}")
        ace = self.rule["ace"]
        if ace in order:
            rank = {g: i for i, g in enumerate(order)}
            last_ace = max(rank[g] for g in self.closure([ace]))
            for g, label in self.rule["after_ace"].items():
                if g in rank and rank[g] < last_ace:
                    culprit = next((self.name(e) for e in ids if g in self.closure([e])), "?")
                    problems.append(f"{label} loads before ACE (brought by {culprit})")
        missions = [g for g in ids if g in self.missions]
        if missions and ids[-len(missions):] != missions:
            problems.append("the mission addon is not last")
        return problems

    def check_core_dependencies(self):
        deps = self.projects[self.core]["dependencies"] if self.core in self.projects else []
        problems = []
        for first, second in self.core_dependency_order:
            if first in deps and second in deps and deps.index(first) > deps.index(second):
                problems.append(f"GDC Core addon.gproj lists {self.name(second)} before {self.name(first)}")
        return problems


def order_checks(projects, workbench, game):
    """Load order rule problems, as check issues: GDC Core's dependency order and every repo server list."""
    rule = OrderRule(projects, workbench, game)
    issues = [{"addon": "GDC Core", "check": "load order rule", "detail": p} for p in rule.check_core_dependencies()]
    for path in server_lists():
        data = json.loads(path.read_text(encoding="utf-8-sig"))
        entries = data["mods"] if "mods" in data else data.get("game", {}).get("mods", [])
        issues += [{"addon": str(path.relative_to(REPO.parent)), "check": "load order rule", "detail": p}
                   for p in rule.check_list(entries, path == SERVER_CONFIG)]
    return issues


def server_lists():
    root = MISSIONS_REPO / "_ServerConfigs"
    # Mission server configs (MM Tools Server Config plugin) mirror the world path, at any depth (<author>/<mission>/,
    # <author>/_En cours/<mission>/...); the global list is in this repository
    return [SERVER_CONFIG] + sorted(root.rglob("*.json"))


def cmd_order(args):
    projects, workbench, game, _ = context()
    rule = OrderRule(projects, workbench, game)
    # Absolute paths: the global list is recognised by comparing with SERVER_CONFIG
    files = [Path(f).resolve() for f in args.files] if args.files else server_lists()
    issues = 0
    for problem in rule.check_core_dependencies():
        print(f"  ! {problem}")
        issues += 1
    for path in files:
        data = json.loads(path.read_text(encoding="utf-8-sig"))
        entries = data["mods"] if "mods" in data else data.get("game", {}).get("mods", [])
        label = path.relative_to(REPO.parent) if REPO.parent in path.parents else path
        full = path == SERVER_CONFIG
        if args.apply:
            new = rule.reorder(entries, full)
            if [e["modId"] for e in new] != [e["modId"] for e in entries]:
                added = [e["name"] for e in new if e["modId"] not in {x["modId"] for x in entries}]
                dropped = [e["name"] for e in entries if e["modId"] not in {x["modId"] for x in new}]
                if "mods" in data:
                    data["mods"] = new
                else:
                    data["game"]["mods"] = new
                path.write_text(json.dumps(data, indent=4, ensure_ascii=False) + "\n", encoding="utf-8")
                print(f"  rewritten {label}" + (f" (added: {', '.join(added)})" if added else "")
                      + (f" (dropped: {', '.join(dropped)})" if dropped else ""))
            entries = new
        for problem in rule.check_list(entries, full):
            print(f"  ! {label}: {problem}")
            issues += 1
    print(f"\n{len(files)} list(s) checked, {issues} problem(s).")
    return 1 if issues else 0


def cmd_candidate(args):
    """Preventive supervision of an addon that is not in the modset yet: its dependencies and what it changes in the
    game. The conflicts it would create come from the mod_conflicts tool. Local use only, nothing is published."""
    _, workbench, game, scope = context()
    folder = Path(args.folder)
    if not (folder / "ServerData.json").is_file():
        print(f"{folder}: no ServerData.json, not a downloaded addon folder")
        return 1
    candidate = sync.Addon(folder.name, str(folder), json.loads((folder / "ServerData.json").read_text(encoding="utf-8-sig")))
    if candidate.id in scope:
        print(f"{candidate.name} is already in the modset")
        return 1
    # Other downloaded addons next to the candidate (its dependencies, fetched with it) count as available
    nearby = sync.read_addons(str(folder.parent))

    deps, pending, seen = {"in_modset": [], "new": [], "missing": []}, list(candidate.dependencies), set()
    new_addons = {candidate.id: candidate}
    while pending:
        guid = pending.pop()
        if guid in seen or guid in sync.VANILLA_IDS:
            continue
        seen.add(guid)
        if guid in scope:
            deps["in_modset"].append(scope[guid]["name"])
            continue
        found = nearby.get(guid) or workbench.get(guid) or game.get(guid)
        if not found:
            deps["missing"].append(guid)
            continue
        deps["new"].append(f"{found.name} {found.version}")
        new_addons[guid] = found
        pending.extend(found.dependencies)

    # What the candidate and its new dependencies change in the game
    game_paths = base_game_paths()
    footprint = []
    for addon in new_addons.values():
        entries = [e for pak in addon_paks(addon.path) for e in read_index(pak)]
        scripts = [e for e in entries if e.path.lower().endswith(".c")]
        modded = sorted({m.group(1) for e in scripts
                         for m in MODDED_CLASS.finditer(read_file(e).decode("utf-8", errors="replace"))})
        replaced = sorted(e.path for e in entries if e.path.lower() in game_paths)
        footprint.append({"name": addon.name, "version": addon.version, "scripts": len(scripts),
                          "modded_classes": modded, "base_game_files": replaced})

    report = {"candidate": {"guid": candidate.id, "name": candidate.name, "version": candidate.version,
                            "gproj_id": gproj_id_of(candidate.path), "folder": str(folder)},
              "dependencies": deps, "footprint": footprint}
    out = WORK_DIR / f"candidate_{candidate.id}.json"
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text(json.dumps(report, indent=1, ensure_ascii=False), encoding="utf-8")

    print(f"Candidate: {candidate.name} {candidate.version} ({candidate.id}, project ID '{report['candidate']['gproj_id']}')")
    print(f"  dependencies in the modset: {', '.join(sorted(deps['in_modset'])) or '-'}")
    print(f"  new dependencies: {', '.join(sorted(deps['new'])) or '-'}")
    if deps["missing"]:
        print(f"  MISSING dependencies (download them next to the candidate): {', '.join(deps['missing'])}")
    for item in footprint:
        print(f"  footprint {item['name']}: {item['scripts']} scripts, {len(item['modded_classes'])} modded classes"
              f" ({', '.join(item['modded_classes'][:10])}{'...' if len(item['modded_classes']) > 10 else ''}), "
              f"{len(item['base_game_files'])} base game files replaced or modified")
    ids = ",".join(a.id for a in new_addons.values())
    print(f"\n  Conflicts: mod_conflicts tool, server_config {SERVER_CONFIG}, mods [\"{folder}\"]")
    print("  Compile test with it (Workbench closed):\n"
          f"  powershell -ExecutionPolicy Bypass -File \"{MISSION_TESTS_SCRIPT}\" -Compile "
          f"-ExtraAddonsDir \"{folder.parent}\" -ExtraAddons \"{ids}\"")
    print(f"\nDetails: {out}")
    return 0


def cmd_save(args):
    _, _, _, scope = context()
    state = load_state()
    state["supervised_at"] = datetime.date.today().isoformat()
    state["versions"] = {e["guid"]: {"name": e["name"], "version": e["version"]}
                         for e in scope.values() if e["source"] != "missing"}
    if args.artifact_url:
        state["artifact_url"] = args.artifact_url
    # Known conflicts are kept as the mod_conflicts output, in supervision/conflicts.txt
    state.pop("known_conflicts", None)
    STATE_FILE.write_text(json.dumps(state, indent=1, ensure_ascii=False) + "\n", encoding="utf-8")
    print(f"State saved: {len(state['versions'])} versions, {STATE_FILE}")


def main():
    # Addon names and paths are not all ASCII; the Windows console would otherwise stop the script
    sys.stdout.reconfigure(encoding="utf-8", errors="replace")
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = parser.add_subparsers(dest="command", required=True)
    sub.add_parser("scope").set_defaults(func=cmd_scope)
    sub.add_parser("before").set_defaults(func=cmd_before)
    after = sub.add_parser("after")
    after.add_argument("--output", help="report.json path (default: in the work folder)")
    after.set_defaults(func=cmd_after)
    order = sub.add_parser("order")
    order.add_argument("files", nargs="*", help="server mod lists or server configs (default: the repo's _ServerConfigs lists)")
    order.add_argument("--apply", action="store_true", help="rewrite the repo's lists by the rule before checking them")
    order.set_defaults(func=cmd_order)
    candidate = sub.add_parser("candidate")
    candidate.add_argument("folder", help="downloaded folder of the candidate addon (its dependencies may sit next to it)")
    candidate.set_defaults(func=cmd_candidate)
    save = sub.add_parser("save")
    save.add_argument("--artifact-url", help="URL of the published report page")
    save.set_defaults(func=cmd_save)
    args = parser.parse_args()
    return args.func(args)


if __name__ == "__main__":
    sys.exit(main())

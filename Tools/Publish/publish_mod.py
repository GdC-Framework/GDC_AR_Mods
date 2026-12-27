"""Publishes an update of a GDC mod to the Workshop from the command line, in two separate steps.

  list                      the mods of the GDC repositories, with their Workshop version
  prepare <mod> <version>   checks, clean copy of the last commit, packing, report. Sends nothing.
  send <mod> <version>      sends what 'prepare' packed. Needs --confirm "<mod> <version>".

The mod is given by its TITLE, ID or GUID. The change note is the '### <version>' entry of the mod in the
CHANGELOG.md of its repository, or the file given with --notes.

What is packed is the last commit, never the working files. The Workbench must be closed: both steps use the default
profile, which holds the Bohemia login. The Workbench exits with code 0 even when it fails: its log decides.

Example, from the root of the repository:
  set PY=C:\\Dev\\Enfusion\\gdc-enfusion-mcp\\.venv\\Scripts\\python.exe
  %PY% Tools/Publish/publish_mod.py prepare "GDC Core" 2.10.0
  %PY% Tools/Publish/publish_mod.py send "GDC Core" 2.10.0 --confirm "GDC Core 2.10.0"

Good to know:
  - The first publication of a mod, and any change of name, description, images or visibility, are done by hand in the
    Workbench (Publish Project). An update keeps those of the previous publication.
  - Write the change note first: '### 2.10.0 - not published' under the title of the mod, then the list. 'send' puts the
    date; commit it afterwards. Only thumbnail.png is taken from the working files, when Git ignores it.
  - 'send' refuses if the package changed, if the mod has new commits, or if the commit is not pushed.
  - A published version cannot be replaced: publish a new one. After NOT CONFIRMED, look at the Workshop page first.
  - Publish first the mods that the others depend on: GDC Core, GDC Equipment, then the missions.
  - The Workbench packs the last addon loaded: the mods a project needs to compile, when its addon.gproj does not
    declare them, are listed in publish.json. The repositories searched are in REPOS.
  - Packages are in %LOCALAPPDATA%/GDC/publish, one folder per mod, replaced by each 'prepare'.
"""
import argparse
import datetime
import hashlib
import io
import json
import os
import re
import shutil
import subprocess
import sys
import tarfile
import time
import urllib.error
import urllib.request
from pathlib import Path

try:
    from gdc_enfusion_mcp.formats.pak import read_file, read_index
except ImportError:
    sys.exit("gdc_enfusion_mcp not found: run this script with C:/Dev/Enfusion/gdc-enfusion-mcp/.venv/Scripts/python.exe")

REPO = Path(__file__).resolve().parents[2]
CONFIG_FILE = Path(__file__).resolve().parent / "publish.json"
# The mods with their own repository, cloned next to this one
REPOS = [REPO, *(REPO.parent / name for name in
                 ("GDC_Core", "GDC_Equipment", "GDC_RL_Fixes", "GDC_RL_CVON", "GDC_MM_Tools", "GDC_AR_Lib"))]
# Private mission repository of tanin69: used when it is there
if (REPO.parent / "GDC_Missions_tanin").is_dir():
    REPOS.append(REPO.parent / "GDC_Missions_tanin")
STEAM = Path(r"C:\Program Files (x86)\Steam\steamapps\common")
GAME = Path(os.environ.get("ENFUSION_GAME_PATH", STEAM / "Arma Reforger"))
WORKBENCH = Path(os.environ.get("ENFUSION_WORKBENCH_PATH", STEAM / "Arma Reforger Tools")) / "Workbench" / "ArmaReforgerWorkbenchSteamDiag.exe"
WB_PROFILE = Path.home() / "Documents" / "My Games" / "ArmaReforgerWorkbench"
# Short path: some mission files have long names
WORK_DIR = Path(os.environ["LOCALAPPDATA"]) / "GDC" / "publish"
WORKSHOP_URL = "https://reforger.armaplatform.com/workshop/"

VERSION_RE = re.compile(r"^\d+\.\d+\.\d+$")
MAX_NOTE = 30000
SENT_OK = ("Project uploaded successfully", "Publishing successful")
SENT_KO = ("Uploading failed", "Failed to publish bundle", "Creating bundle failed", "Failed to create bundle", "Validating bundle failed",
           "Problem with dependencies. Exiting", "Fetching previous data failed", "Publish Addon:")
# Any script error stops the packing; these files must never ship
FORBIDDEN = re.compile(r"GDC_EnfusionMCP|GDC_EMCP_", re.IGNORECASE)


class Stop(Exception):
    """A check failed: nothing more is done."""


# --- Repo ------------------------------------------------------------------------------------------------------

def git(repo, *args, binary=False):
    out = subprocess.run(["git", "-C", str(repo), "-c", "core.quotepath=off", *args], capture_output=True)
    if out.returncode:
        raise Stop(f"git {' '.join(args[:3])}: {out.stderr.decode('utf-8', 'replace').strip()}")
    return out.stdout if binary else out.stdout.decode("utf-8")


def repo_mods():
    """The mods of the last commit of each repository, test projects excluded."""
    mods = []
    for repo in REPOS:
        if not (repo / ".git").exists():
            raise Stop(f"{repo.name} repository not found: clone it in {repo.parent}")
        for path in git(repo, "ls-tree", "-r", "--name-only", "-z", "HEAD").split("\0"):
            if not path.endswith("/addon.gproj") or path.startswith("Tools/"):
                continue
            text = git(repo, "show", f"HEAD:{path}")
            field = lambda name: (re.search(rf'^\s*{name}\s+"([^"]*)"', text, re.MULTILINE) or [None, ""])[1]
            deps = re.search(r"Dependencies\s*\{([^}]*)\}", text)
            mods.append({"title": field("TITLE"), "id": field("ID"), "guid": field("GUID"), "repo": repo, "folder": path.rsplit("/", 1)[0],
                         "deps": re.findall(r"[0-9A-F]{16}", deps[1]) if deps else []})
    return mods


def find_mod(name):
    found = [m for m in repo_mods() if name.lower() in (m["title"].lower(), m["id"].lower(), m["guid"].lower())]
    if len(found) != 1:
        raise Stop(f"mod '{name}' not found in the last commit (see 'list')")
    return found[0]


def export(mod, target):
    """Clean copy of the mod as of the last commit of its repository, with the line endings of the repo (git archive also restores the
    Git LFS files)."""
    folder = mod["folder"]
    data = git(mod["repo"], "-c", "core.autocrlf=false", "archive", "--format=tar", "HEAD", folder, binary=True)
    with tarfile.open(fileobj=io.BytesIO(data)) as tar:
        tar.extractall(target, filter="data")
    copy = target / folder
    for file in copy.rglob("*"):
        if file.is_file() and file.stat().st_size < 1024 and file.read_bytes().startswith(b"version https://git-lfs"):
            raise Stop(f"Git LFS file not downloaded: {file.relative_to(copy)} (git lfs pull)")
    return copy


# --- Workshop --------------------------------------------------------------------------------------------------

def workshop(guid):
    """State of the mod on its public Workshop page, None if it has no page."""
    # The site caches each address for minutes: a new query string gives the current page
    request = urllib.request.Request(f"{WORKSHOP_URL}{guid}?t={time.time()}", headers={"User-Agent": "Mozilla/5.0"})
    try:
        page = urllib.request.urlopen(request, timeout=30).read().decode("utf-8")
    except urllib.error.HTTPError as error:
        if error.code == 404:
            return None
        raise
    data = re.search(r'__NEXT_DATA__"[^>]*>(.*?)</script>', page, re.DOTALL)
    asset = json.loads(data[1])["props"]["pageProps"].get("asset") if data else None
    if not asset:
        return None
    return {"name": asset["name"], "version": asset["currentVersionNumber"], "size": asset["currentVersionSize"],
            "updated": asset["updatedAt"][:10], "visibility": "private" if asset["private"] else "unlisted" if asset["unlisted"] else "public"}


def as_tuple(version):
    return tuple(int(n) for n in version.split("."))


def check_version(mod, version):
    if not VERSION_RE.match(version):
        raise Stop(f"version '{version}': three numbers expected, e.g. 2.10.0")
    online = workshop(mod["guid"])
    if not online:
        raise Stop("no Workshop page: the first publication is done by hand, in the Workbench")
    if as_tuple(version) <= as_tuple(online["version"]):
        raise Stop(f"version {version} is not newer than the Workshop's {online['version']}")
    return online


# --- Change note -----------------------------------------------------------------------------------------------

def changelog_entry(text, title, version):
    """(start, end) of the heading line and the text of the entry, None if missing."""
    section = re.search(rf"^## {re.escape(title)}\s*$(.*?)(?=^## |\Z)", text, re.MULTILINE | re.DOTALL)
    if not section:
        return None
    entry = re.search(rf"^(### {re.escape(version)}\b[^\r\n]*)(.*?)(?=^### |\Z)", section[1], re.MULTILINE | re.DOTALL)
    if not entry:
        return None
    return section.start(1) + entry.start(1), section.start(1) + entry.end(1), entry[2].strip()


def change_note(mod, version, notes):
    if notes:
        note = Path(notes).read_text(encoding="utf-8-sig").strip()
    else:
        entry = changelog_entry((mod["repo"] / "CHANGELOG.md").read_text(encoding="utf-8"), mod["title"], version)
        note = entry[2] if entry else ""
    if not note:
        raise Stop(f"no change note: write '### {version} - not published' under '## {mod['title']}' in the CHANGELOG.md of {mod['repo'].name}, or use --notes")
    if len(note) > MAX_NOTE:
        raise Stop(f"change note too long: {len(note)} characters, {MAX_NOTE} at most")
    return note


def date_changelog(mod, version):
    """Puts today's date (UTC) on the entry of the version."""
    changelog = mod["repo"] / "CHANGELOG.md"
    text = changelog.read_bytes().decode("utf-8")
    entry = changelog_entry(text, mod["title"], version)
    if not entry:
        return False
    heading = f"### {version} - {datetime.datetime.now(datetime.timezone.utc):%Y-%m-%d}"
    changelog.write_bytes((text[:entry[0]] + heading + text[entry[1]:]).encode("utf-8"))
    return True


# --- Workbench -------------------------------------------------------------------------------------------------

def check_workbench_closed():
    tasks = subprocess.run(["tasklist", "/fo", "csv", "/nh"], capture_output=True, text=True, errors="replace").stdout
    if "ArmaReforgerWorkbench" in tasks:
        raise Stop("the Workbench is open: close it first")


def run_workbench(gproj, addons_dirs, addons, options, timeout):
    """Runs the Workbench without its window; returns the path and the text of its log."""
    logs = WB_PROFILE / "logs"
    before = set(logs.glob("logs_*"))
    cmd = [str(WORKBENCH), "-gproj", str(gproj), "-addonsDir", ",".join(str(d) for d in addons_dirs)]
    if addons:
        cmd += ["-addons", ",".join(addons)]
    cmd += ["-wbModule=ResourceManager", "-noSplash", *options]
    process = subprocess.Popen(cmd, cwd=str(GAME), stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    try:
        process.wait(timeout)
    except subprocess.TimeoutExpired:
        process.kill()  # only the instance started here
        process.wait()
        raise Stop(f"the Workbench did not finish in {timeout // 60} min; log folder: {logs}")
    new = sorted(set(logs.glob("logs_*")) - before)
    if not new:
        raise Stop(f"no Workbench log found in {logs}")
    log = new[-1] / "console.log"
    return log, log.read_text(encoding="utf-8", errors="replace")


# --- Content ---------------------------------------------------------------------------------------------------

def sha256(data):
    return hashlib.sha256(data).hexdigest()


def pak_content(pak):
    """Hash of each file; text files are compared without their line endings, which depend on the Git copy."""
    content = {}
    for entry in read_index(pak):
        data = read_file(entry)
        content[entry.path.replace("\\", "/").lstrip("/")] = sha256(data if b"\0" in data else data.replace(b"\r\n", b"\n"))
    return content


def downloaded_copy(guid):
    """Downloaded copy of the mod in the Workbench profile and its version."""
    for folder in (WB_PROFILE / "addons").glob(f"*_{guid}"):
        versions = [m[1] for m in (re.match(r"data\.pak_(\d+\.\d+\.\d+)_manifest\.json$", f.name) for f in folder.iterdir()) if m]
        if versions and (folder / "data.pak").exists():
            return folder, max(versions, key=as_tuple)
    return None, None


def print_files(label, files, limit=40):
    print(f"  {label}: {len(files)}")
    for name in files[:limit]:
        print(f"    {name}")
    if len(files) > limit:
        print(f"    ... and {len(files) - limit} more (full list in prepared.json)")


# --- Commands --------------------------------------------------------------------------------------------------

def cmd_list(_args):
    for mod in sorted(repo_mods(), key=lambda m: m["title"]):
        online = workshop(mod["guid"])
        state = f"{online['version']} ({online['updated']}, {online['visibility']})" if online else "not on the Workshop, or private"
        print(f"{mod['title']:36} {mod['guid']}  {state}")
    return 0


def cmd_prepare(args):
    mod = find_mod(args.mod)
    check_workbench_closed()
    online = check_version(mod, args.version)
    note = change_note(mod, args.version, args.notes)
    commit = git(mod["repo"], "rev-parse", "HEAD").strip()

    work = WORK_DIR / mod["guid"]
    if work.exists():
        shutil.rmtree(work)
    source, packed = work / "src", work / "pack"
    packed.mkdir(parents=True)
    (work / "note.txt").write_text(note, encoding="utf-8")

    # The mod and the GDC mods it needs come from the last commit of their repository, never from an older Workshop copy
    project = export(mod, source)
    # .gitignore leaves out the Workshop thumbnail of some mods: it then comes from the working folder
    thumbnail = mod["repo"] / mod["folder"] / "thumbnail.png"
    if not (project / "thumbnail.png").exists() and thumbnail.exists():
        shutil.copy2(thumbnail, project)
    extra = json.loads(CONFIG_FILE.read_text(encoding="utf-8"))["extra_addons"].get(mod["title"], {})
    mods = {m["guid"]: m for m in repo_mods()}
    companions, todo = [], [*extra, *mod["deps"]]
    while todo:
        guid = todo.pop()
        if guid in mods and guid != mod["guid"] and guid not in companions:
            companions.append(guid)
            todo += mods[guid]["deps"]
    dirs = [export(mods[guid], source) for guid in companions] + [WB_PROFILE / "addons", GAME / "addons"]

    leftovers = [f for f in project.rglob("*") if FORBIDDEN.search(f.name)]
    if leftovers:
        raise Stop(f"gdc-enfusion-mcp scripts left in the mod: {leftovers[0].relative_to(project)}")

    print(f"Packing {mod['title']} {args.version} from commit {commit[:7]}...", flush=True)
    start = time.time()
    # The Workbench packs the LAST addon loaded, and loads the -gproj project before the -addons ones. With extra
    # addons, the project is therefore the base game, and the mod closes the list.
    gproj, addons = project / "addon.gproj", []
    if extra:
        gproj, addons = GAME / "addons" / "data" / "ArmaReforger.gproj", [*extra, mod["guid"]]
        dirs.insert(0, project)
    log, text = run_workbench(gproj, dirs, addons,
                              ["-packAddon", "-packAddonDir", str(packed), "-packAddonCacheDir", str(work / "cache")], 1800)
    errors = [line for line in text.splitlines() if re.search(r"^\S*\s*SCRIPT\s+\(E\)|cannot be packed", line)]
    if errors:
        raise Stop("packing refused, script errors:\n  " + "\n  ".join(errors[:15]) + f"\n  log: {log}")
    for name in ("addon.gproj", "data.pak", "resourceDatabase.rdb", "thumbnail.png"):
        if not (packed / name).exists():
            raise Stop(f"packing failed: {name} missing; log: {log}")
    if (packed / "addon.gproj").read_bytes().split() != (project / "addon.gproj").read_bytes().split():
        raise Stop(f"the Workbench packed another addon: {packed / 'addon.gproj'} is not the mod's; log: {log}")

    content = pak_content(packed / "data.pak")
    in_source = {f.relative_to(project).as_posix() for f in project.rglob("*") if f.is_file()}
    # Images and documents stay out of the pack on purpose: the game uses the .edds
    skipped = sorted(f for f in in_source - set(content) if not f.endswith((".meta", ".png", ".md", ".rdb", ".gproj")))
    old_folder, old_version = downloaded_copy(mod["guid"])
    old = pak_content(old_folder / "data.pak") if old_folder else {}
    diff = {"added": sorted(set(content) - set(old)), "removed": sorted(set(old) - set(content)),
            "changed": sorted(f for f in content if f in old and content[f] != old[f])}
    files = {f.name: {"size": f.stat().st_size, "sha256": sha256(f.read_bytes())} for f in packed.iterdir() if f.is_file()}
    pending = [line for line in git(mod["repo"], "status", "--porcelain", "--", mod["folder"]).splitlines() if line]
    prepared = {"title": mod["title"], "guid": mod["guid"], "version": args.version, "commit": commit, "from_changelog": not args.notes,
                "gproj": str(gproj), "addons_dirs": [str(d) for d in dirs], "addons": addons, "files": files,
                "compared_with": old_version, **diff, "not_packed": skipped, "uncommitted": pending,
                "log": str(log)}
    (work / "prepared.json").write_text(json.dumps(prepared, indent=1, ensure_ascii=False), encoding="utf-8")

    print(f"\n{mod['title']} {args.version}: ready ({time.time() - start:.0f} s), NOTHING SENT")
    print(f"  Workshop: {online['name']} {online['version']} of {online['updated']}, {online['visibility']}")
    print(f"  Pack: {len(content)} files, {sum(f['size'] for f in files.values()) / 1e6:.1f} MB (Workshop: {online['size'] / 1e6:.1f} MB)")
    print(f"  Folder: {work}")
    if old_version and old_version != online["version"]:
        print(f"  WARNING: compared with {old_version}, the copy on this PC, not with the Workshop's {online['version']}")
    if old_version:
        print_files(f"Added since {old_version}", diff["added"])
        print_files(f"Removed since {old_version}", diff["removed"])
        print_files(f"Changed since {old_version}", diff["changed"])
    else:
        print("  No downloaded copy on this PC: nothing to compare with")
    if skipped:
        print_files("WARNING: files of the mod left out by the Workbench", skipped)
    if pending:
        print_files("WARNING: uncommitted changes, NOT in the pack", pending, 15)
    if not is_pushed(mod["repo"], commit):
        print("  WARNING: the commit is not pushed; 'send' will refuse")
    print("  Change note:\n" + "\n".join("    " + line for line in note.splitlines()))
    return 0


def is_pushed(repo, commit):
    return bool(git(repo, "branch", "-r", "--contains", commit).strip())


def cmd_send(args):
    mod = find_mod(args.mod)
    expected = f"{mod['title']} {args.version}"
    if args.confirm != expected:
        raise Stop(f'nothing sent: publishing cannot be undone, add --confirm "{expected}"')
    work = WORK_DIR / mod["guid"]
    if not (work / "prepared.json").exists():
        raise Stop("nothing prepared for this mod: run 'prepare' first")
    prepared = json.loads((work / "prepared.json").read_text(encoding="utf-8"))
    if prepared["version"] != args.version:
        raise Stop(f"the prepared version is {prepared['version']}, not {args.version}")
    for name, info in prepared["files"].items():
        if not (work / "pack" / name).exists() or sha256((work / "pack" / name).read_bytes()) != info["sha256"]:
            raise Stop(f"{name} changed since 'prepare': run it again")
    if git(mod["repo"], "diff", "--name-only", prepared["commit"], "HEAD", "--", mod["folder"]).strip():
        raise Stop("the mod has newer commits than the prepared pack: run 'prepare' again")
    if not is_pushed(mod["repo"], prepared["commit"]):
        raise Stop("the packed commit is not pushed")
    check_workbench_closed()
    check_version(mod, args.version)

    print(f"Sending {expected}...", flush=True)
    log, text = run_workbench(prepared["gproj"], prepared["addons_dirs"], prepared["addons"],
                              ["-publishAddon", "-publishAddonDir", str(work / "pack"), "-publishAddonVersion", args.version,
                               "-publishAddonChangeNoteFile", str(work / "note.txt")], 3600)
    failures = [line for line in text.splitlines() if any(k in line for k in SENT_KO)]
    if failures or not any(k in text for k in SENT_OK):
        raise Stop("NOT CONFIRMED by the Workbench log. Look at the Workshop page before trying again.\n  "
                   + "\n  ".join(failures[:10]) + f"\n  log: {log}")
    print("Sent, says the Workbench log. Waiting for the Workshop page...", flush=True)
    for _ in range(40):
        online = workshop(mod["guid"])
        if online and online["version"] == args.version:
            break
        time.sleep(15)
    else:
        raise Stop(f"sent, but the page does not show {args.version} after 10 min: {WORKSHOP_URL}{mod['guid']}")
    print(f"PUBLISHED: {online['name']} {online['version']}, {online['visibility']}, {online['size'] / 1e6:.1f} MB")
    if prepared["from_changelog"] and date_changelog(mod, args.version):
        print(f"CHANGELOG.md of {mod['repo'].name}: date set, to commit")
    else:
        print("CHANGELOG.md: not changed (note given with --notes)")
    return 0


def main():
    sys.stdout.reconfigure(encoding="utf-8", errors="replace")
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = parser.add_subparsers(dest="command", required=True)
    sub.add_parser("list").set_defaults(func=cmd_list)
    for name, func in (("prepare", cmd_prepare), ("send", cmd_send)):
        command = sub.add_parser(name)
        command.add_argument("mod", help="TITLE, ID or GUID of the mod")
        command.add_argument("version", help="new version, e.g. 2.10.0")
        command.set_defaults(func=func)
        if name == "prepare":
            command.add_argument("--notes", help="change note file, instead of the CHANGELOG.md entry")
        else:
            command.add_argument("--confirm", help='"<mod title> <version>", to really publish')
    args = parser.parse_args()
    try:
        return args.func(args)
    except Stop as stop:
        print(f"STOP: {stop}")
        return 1


if __name__ == "__main__":
    sys.exit(main())

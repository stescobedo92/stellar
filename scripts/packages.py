"""Prepare and check Stellar release metadata. No credentials or network required."""

import argparse
import hashlib
import json
import re
import shutil
import subprocess
import tarfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
PORT = Path("ports/stellar")
HISTORY = Path("versions/s-/stellar.json")
BASELINE = Path("versions/baseline.json")
VERSION = r"(?:0|[1-9][0-9]{0,4})\.(?:0|[1-9][0-9]{0,4})\.(?:0|[1-9][0-9]{0,4})"


def git(*args, cwd=ROOT):
    return subprocess.check_output(["git", *args], cwd=cwd).decode().strip()


def read(path):
    return json.loads(path.read_text(encoding="utf-8"))


def write(path, data):
    path.write_text(json.dumps(data, indent=2, ensure_ascii=False) + "\n", encoding="utf-8", newline="\n")


def check_version(version):
    if not re.fullmatch(VERSION, version) or max(map(int, version.split("."))) > 65535:
        raise ValueError("Expected three numeric version components in [0, 65535]")
    major, minor, patch = version.split(".")
    header = (ROOT / "include/ste/version.hpp").read_text(encoding="utf-8")
    for key, value in (("MAJOR", major), ("MINOR", minor), ("PATCH", patch), ("STRING", f'"{version}"')):
        if f"#define STELLAR_VERSION_{key} {value}" not in header.splitlines():
            raise ValueError("version.hpp does not match the requested version")
    for path, line in (("CMakeLists.txt", f"VERSION {version}"), ("conanfile.py", f'version = "{version}"')):
        if line not in (s.strip() for s in (ROOT / path).read_text(encoding="utf-8").splitlines()):
            raise ValueError(f"{path} does not match the requested version")


def check_registry():
    manifest = read(ROOT / PORT / "vcpkg.json")
    baseline = read(ROOT / BASELINE)["default"]["stellar"]
    history = read(ROOT / HISTORY)["versions"]
    current = (manifest["version"], manifest.get("port-version", 0))
    if current != (baseline["baseline"], baseline["port-version"]):
        raise ValueError("Registry baseline does not match the port")
    seen = set()
    for row in history:
        key = row["version"], row["port-version"]
        tree = row["git-tree"]
        if key in seen or not re.fullmatch(r"[0-9a-f]{40}", tree) or git("cat-file", "-t", tree) != "tree":
            raise ValueError("Invalid or duplicate registry entry")
        if key == current and tree != git("rev-parse", "HEAD:ports/stellar"):
            raise ValueError("Current port tree differs from the registry")
        seen.add(key)
    if current not in seen:
        raise ValueError("Current port is missing from the registry")


def check_archive(path, sha):
    """Check the entire source tree against the tested commit, ignoring tar metadata."""
    if not re.fullmatch(r"[0-9a-f]{40}", sha) or git("rev-parse", "HEAD") != sha:
        raise ValueError("Archive must be built from the checked-out commit")
    expected = {}
    for entry in git("ls-tree", "-r", "-z", sha).rstrip("\0").split("\0"):
        meta, name = entry.split("\t", 1)
        mode, kind, oid = meta.split()
        if kind != "blob" or mode not in {"100644", "100755"}:
            raise ValueError(f"Unexpected Git entry {name}")
        expected[name] = (oid, mode == "100755")
    with tarfile.open(path, "r:gz") as archive:
        for item in archive:
            if item.isdir():
                continue
            name = item.name.partition("/")[2]
            if not item.isfile() or name not in expected:
                raise ValueError(f"Unexpected archive entry {name}")
            oid, executable = expected.pop(name)
            # Hash the uncompressed blob using Git's native object format.
            with archive.extractfile(item) as blob:
                actual = subprocess.check_output(["git", "hash-object", "--stdin"], cwd=ROOT,
                                                 input=blob.read()).decode().strip()
            if oid != actual or executable != bool(item.mode & 0o111):
                raise ValueError(f"Source mismatch for {name}")
    if expected:
        raise ValueError("Archive is incomplete")


def update_port(repo, version, sha, digest):
    if not re.fullmatch(r"[0-9a-f]{128}", digest):
        raise ValueError("Expected a SHA-512 digest")
    history = read(repo / HISTORY) if (repo / HISTORY).exists() else {"versions": []}
    if any(item.get("version") == version for item in history["versions"]):
        raise ValueError("Version already recorded. Never rewrite registry history.")
    port = repo / PORT
    port.mkdir(parents=True, exist_ok=True)
    source = ROOT / PORT
    manifest = read(source / "vcpkg.json")
    manifest["version"] = version
    manifest.pop("port-version", None)
    recipe = (source / "portfile.cmake").read_text(encoding="utf-8")
    for key, replacement in (("REF", f'"{sha}"'), ("SHA512", digest)):
        recipe, count = re.subn(rf"^    {key} +.*$", f"    {key:<12}{replacement}", recipe, flags=re.M)
        if count != 1:
            raise ValueError(f"Expected one {key} entry")
    write(port / "vcpkg.json", manifest)
    (port / "portfile.cmake").write_text(recipe, encoding="utf-8", newline="\n")
    if repo != ROOT:
        shutil.copyfile(source / "usage", port / "usage")
    git("add", "--", PORT, cwd=repo)
    tree = git("rev-parse", git("write-tree", cwd=repo) + ":ports/stellar", cwd=repo)
    history["versions"].insert(0, {"git-tree": tree, "version": version, "port-version": 0})
    (repo / HISTORY).parent.mkdir(exist_ok=True)
    write(repo / HISTORY, history)
    baseline = read(repo / BASELINE)
    baseline["default"]["stellar"] = {"baseline": version, "port-version": 0}
    write(repo / BASELINE, baseline)
    git("add", "--", HISTORY, BASELINE, cwd=repo)


def prepare_conan(repo, version, url, digest):
    import yaml  # Installed with the pinned Conan requirements.

    base = repo / "recipes/stellar"
    recipe = base / "all"
    recipe.mkdir(parents=True, exist_ok=True)
    for path, key, value in (
        (base / "config.yml", "versions", {"folder": "all"}),
        (recipe / "conandata.yml", "sources", {"url": url, "sha256": digest}),
    ):
        data = yaml.safe_load(path.read_text(encoding="utf-8")) if path.exists() else {}
        entries = data.setdefault(key, {})
        if version in entries and entries[version] != value:
            raise ValueError("Refusing to replace a previously published source")
        entries[version] = value
        path.write_text(yaml.safe_dump(data, sort_keys=False), encoding="utf-8", newline="\n")
    shutil.copyfile(ROOT / "packaging/conan/conanfile.py", recipe / "conanfile.py")
    for name in ("conanfile.py", "CMakeLists.txt", "src/smoke.cpp"):
        target = recipe / "test_package" / name
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(ROOT / "test_package" / name, target)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("action", choices=("check", "verify", "port", "conan", "local-conan"))
    parser.add_argument("--version")
    parser.add_argument("--archive", type=Path)
    parser.add_argument("--repo", type=Path, default=ROOT)
    args = parser.parse_args()
    version = args.version if args.version is not None else re.search(
        r'^#define STELLAR_VERSION_STRING "([^"]+)"$', (ROOT / "include/ste/version.hpp").read_text(),
        flags=re.M).group(1)
    check_version(version)
    if args.action == "check":
        check_registry()
        print(version)
        return
    if not args.archive:
        parser.error("--archive is required")
    sha = git("rev-parse", "HEAD")
    check_archive(args.archive, sha)
    repo = args.repo.resolve()
    if args.action == "port":
        update_port(repo, version, sha, hashlib.sha512(args.archive.read_bytes()).hexdigest())
    elif args.action in {"conan", "local-conan"}:
        url = (args.archive.resolve().as_uri() if args.action == "local-conan"
               else f"https://github.com/stescobedo92/stellar/archive/{sha}.tar.gz")
        prepare_conan(repo, version, url, hashlib.sha256(args.archive.read_bytes()).hexdigest())


if __name__ == "__main__":
    main()

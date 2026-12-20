"""Check the paired guides and compare every executable with its recorded stdout."""

import argparse
import json
import os
from pathlib import Path
import re
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
SITE = ROOT / "docs/site"


def guides(folder):
    result = {}
    for page in folder.glob("*.md"):
        text = page.read_text(encoding="utf-8")
        snippets = re.findall(r"<<< @/public/examples/(\S+)", text)
        outputs = re.findall(r'<RunOutput name="(\w+)"', text)
        sections = re.findall(r"^## .*\{#([\w-]+)\}", text, re.MULTILINE)
        result[page.name] = (snippets, outputs, sections)
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--preview-include", type=Path, required=True)
    args = parser.parse_args()
    pages = guides(SITE)
    if not pages or pages != guides(SITE / "en"):
        raise SystemExit("The two locales must have matching pages, snippets and outputs")
    expected = json.loads((SITE / "results.json").read_text(encoding="utf-8"))
    examples = sorted((SITE / "public/examples").glob("*.cpp"))
    outputs = {name for _, names, _ in pages.values() for name in names}
    images = {p.stem for p in (SITE / "public/output").glob("*.png")}
    if not ({p.stem for p in examples} == outputs == images == set(expected)):
        raise SystemExit("Each example needs a guide, a screenshot and recorded text")

    with tempfile.TemporaryDirectory() as folder:
        exe = Path(folder) / "demo"
        for src in examples:
            headers = args.preview_include if src.stem == "preview" else ROOT / "include"
            subprocess.run([os.environ.get("CXX", "g++"), "-std=c++23", "-pthread", "-I", headers,
                            src, "-o", exe], check=True, timeout=90)
            result = subprocess.run([exe], capture_output=True, check=True, timeout=15, encoding="utf-8")
            if result.stdout != expected[src.stem] + "\n":
                raise SystemExit(f"Unexpected output for {src.name}: {result.stdout!r}")
            print(f"Verified {src.name}")


if __name__ == "__main__":
    main()

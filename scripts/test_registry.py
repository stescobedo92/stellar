"""Install the committed registry into a clean consumer and run its smoke test."""

import argparse
from pathlib import Path
import subprocess
import sys
import tempfile

from packages import ROOT, git, write


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("vcpkg", type=Path, help="Path to a bootstrapped vcpkg checkout")
    parser.add_argument("--registry", type=Path, default=ROOT)
    args = parser.parse_args()
    registry = args.registry.resolve()
    vcpkg = args.vcpkg.resolve()
    executable = "vcpkg.exe" if sys.platform == "win32" else "vcpkg"
    with tempfile.TemporaryDirectory(prefix="stellar-consumer-") as temp:
        root = Path(temp)
        build = root / "build"
        write(root / "vcpkg.json", {"name": "stellar-consumer", "version": "1.0.0", "dependencies": ["stellar"]})
        write(root / "vcpkg-configuration.json", {
            "default-registry": {"kind": "builtin", "baseline": git("rev-parse", "HEAD", cwd=vcpkg)},
            "registries": [{
                "kind": "git", "repository": registry.as_uri(), "reference": "HEAD",
                "baseline": git("rev-parse", "HEAD", cwd=registry), "packages": ["stellar"],
            }],
        })
        subprocess.run([vcpkg / executable, "install", "--no-binarycaching", "--disable-metrics"],
                       cwd=root, check=True)
        subprocess.run(["cmake", "-S", ROOT / "test_package", "-B", build, "-G", "Ninja",
                        "-DCMAKE_BUILD_TYPE=Release", "-DVCPKG_MANIFEST_INSTALL=OFF",
                        f"-DVCPKG_INSTALLED_DIR={root / 'vcpkg_installed'}",
                        f"-DCMAKE_TOOLCHAIN_FILE={vcpkg / 'scripts/buildsystems/vcpkg.cmake'}"], check=True)
        subprocess.run(["cmake", "--build", build], check=True)
        subprocess.run([build / ("stellar_smoke.exe" if sys.platform == "win32" else "stellar_smoke")], check=True)


if __name__ == "__main__":
    main()

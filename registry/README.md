# Stellar vcpkg registry

The repository root hosts the [Stellar port](../ports/stellar) and the
[version database](../versions). The following manifest installs Stellar
0.2.0 using a pinned registry baseline.

## Install in manifest mode

Save `vcpkg-configuration.json` next to your project's `vcpkg.json`.

```json
{
  "default-registry": {
    "kind": "builtin",
    "baseline": "62159a45e18f3a9ac0548628dcaf74fcb60c6ff9"
  },
  "registries": [
    {
      "kind": "git",
      "repository": "https://github.com/stescobedo92/stellar",
      "baseline": "21f8188d77000e1e882cdc6133da177b2e405c5c",
      "reference": "master",
      "packages": ["stellar"]
    }
  ]
}
```

Add `stellar` to the dependencies in `vcpkg.json`.

```json
{
  "name": "my-app",
  "version": "0.0.1",
  "dependencies": ["stellar"]
}
```

Run `vcpkg install` from the directory containing both files. Configure
CMake with the vcpkg toolchain and link the imported target to your
application.

```cmake
find_package(stellar CONFIG REQUIRED)
target_link_libraries(my_app PRIVATE stellar::stellar)
```

```sh
cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE="$VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake"
cmake --build build
```

To upgrade, choose a newer Stellar registry baseline containing the desired
version. The port downloads the source commit recorded in
[`portfile.cmake`](../ports/stellar/portfile.cmake) and checks its SHA-512 digest.

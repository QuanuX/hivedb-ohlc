<div align="center">
  <a href="https://quanux.org/HiveDB"><img src="assets/hivedb-hero-terminal.svg" width="100%" alt="QuanuX HiveDB · OHLC bars · Rebuild a bar at the moment of decision."></a>
  <img src="assets/hivedb-pillars-matrix.svg" width="100%" alt="Arrival 1 · 100 ns · 12 · The first observed tick → Arrival 2 · 110 ns · 15 · High and close are 15 → Arrival 3 · 105 ns · 9 · A late low changes the bar">
  <img src="assets/hivedb-formal-specs.svg" width="100%" alt="HiveDBOHLC · HiveDB::ohlc · CMake 3.31+   /   POSIX">
</div>

<div align="center">

# QuanuX HiveDB · OHLC bars

**What did the candle look like before the late low?**

[Worked example](#worked-example) · [Install](#rolling-install) · [Build from source](#build-from-source) · [HiveDB core](https://github.com/QuanuX/HiveDB) · [Downloads](https://quanux.org/HiveDB#install)

</div>

A chart can be correct at session close and misleading at the time a strategy traded. Give the bar an arrival boundary so the strategy review and the corrected chart can coexist.

## Worked example

Take three `(exchange_ns, value)` pairs in arrival order, `(100, 12)`, `(110, 15)` and `(105, 9)`. Over the inclusive interval `[100, 110]`, a cutoff of 2 yields open 12, high 15, low 12 and close 15. Through arrival 3 the low drops to 9. The close stays at 15 because the late print belongs in the middle of the interval.

[Bar provider](plugins/modules/ohlc.c) · `HIVEDB_OHLC_V1` · D01 and D02

The module orders open and close by exchange time, breaking ties by arrival sequence. A valid interval with no visible ticks returns `HIVEDB_PLUGIN_EMPTY`. A reversed interval is invalid.

## Rolling install

This selection builds **HiveDBOHLC 0.2.0** in the HiveDB rolling distribution. The RC4 bundle pairs the 0.2.0 extensions with the 0.1.0 native SDK. On Linux or macOS, provide CMake 3.31+, a C++26 toolchain and the [prerequisites below](#build-from-source).

```sh
conda create -n hivedb --override-channels -c QuanuX/label/rolling hivedb
conda activate hivedb
hive-plugins install --plugin ohlc
```

This installs the module. The read host must load the file explicitly. To install the host separately, use `hive-plugins install --plugin runtime`. Use the paths printed by the installer if your prefix or release changes. To select this frozen beta in a fresh environment, use `-c QuanuX/label/beta hivedb=0.2.0rc4` in place of the rolling channel and package above.

## Build from source

This component requires HiveDBPluginApi 0.2.0 EXACT CONFIG. Use `prerequisites` for the installed prefixes separated by semicolons and `prefix` for a new installation directory.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_INSTALL_PREFIX="$prefix" -DCMAKE_PREFIX_PATH="$prerequisites"
cmake --build build --parallel
cmake --install build
```

Import the module target in a consuming project and resolve its installed file for your host. The example sets a path for an existing executable target named `review`.

```cmake
find_package(HiveDBOHLC 0.2.0 EXACT CONFIG REQUIRED)
target_compile_definitions(review PRIVATE
  "HIVE_MODULE_PATH=\"$<TARGET_FILE:HiveDB::ohlc>\"")
```

Keep this prefix separate from earlier combined HiveDBPlugins installations. Use a consistent core mode and compatible toolchain across linked packages.

## Ownership and license

**Copyright © 2026 QuanuX.** QuanuX develops and maintains HiveDB and does not accept outside contributions.

QuanuX licenses this component under the [GNU Affero General Public License, version 3 only](LICENSE) (`AGPL-3.0-only`). See [NOTICE](NOTICE) for attribution.

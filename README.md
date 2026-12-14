# DRI+ 3.1

Dynasty Recruiting Intelligence for **College Football 27 offline dynasties**, updated for the **December 10, 2026 title update**.

This repository contains the source for two manager builds. The installable packages and the regular DRI+ 3.1 mod are distributed separately. GitHub's **Download ZIP** gives you source code.

## Choose your mod manager

| Manager | DLL version | Installation |
| --- | --- | --- |
| Football Mod Manager (FBMM) | **3.1.0.4** | Install the unopened `DRI-3.1-FBMM-Dec10-2026.zip` under **DLL mods** and enable `DRIPlus3-FBMM`. |
| Frosty / MMC | **3.1.0.3** | Extract the December T2 package and put its `DRIPlus3.dll` in the manager's `Plugins` folder. |

Use one manager per session. Enable the **regular December 10 DRI+ 3.1 mod** in that manager as well. It supplies the tuning files. Launch through the manager and wait for DRI's **Ready** message before opening a prepared offline dynasty. Back up your save before switching managers.

The FBMM release uses the same DLL as FBMM T1. If you have T1 enabled, keep that copy. The message `DRI+ 3.1 | Ready | FBMM T1` is expected. FBMM's **Loaded** status tells you the DLL loaded. DRI confirms its own startup separately.

## For contributors

- [Current release, package checksums and supported game builds](docs/CURRENT-RELEASE.md)
- [Build both targets and run the portable tests](docs/BUILD.md)
- [Review compatibility and diagnose startup](docs/COMPATIBILITY.md)
- [Validation results and remaining live checks](docs/PREPARATION-CHECKS.md)
- [Open issue with placeholder player records](docs/issues/001-staff28-placeholder.md)
- [Contribution workflow](CONTRIBUTING.md)

| Source | Responsibility |
| --- | --- |
| `source/fbmm_host.c`, `source/fbmm_policy.h` | Native FBMM startup, session checks, data folders and Ready dialog |
| `frosty/`, `source/launcher.c` | Frosty plugin, watcher and launcher |
| `source/combined.c`, `source/launcher_monitor.inc` | Shared component startup and monitoring |
| `source/r3/` | Recruiting, transfers, NIL, grades and coaching carousel |
| `source/positions_dev/`, `source/roster/` | Position changes, development, roster and specialist coverage |
| `source/capacity/`, `source/reserve/` | Enrollment capacity and reservations |
| `scripts/`, `tests/`, `frosty/Tests/` | Build scripts, portable tests and managed checks |

The [source manifest](docs/release-source-manifest.json) records the shared release files. The [November 3.0 baseline](https://github.com/grismosw79/dri-plus-3/tree/1514cc6e9e6aebbb32e474d322f25418cc6074e7) remains available for comparison. Historical tests may require external fixtures. Game captures, user saves, private diagnostics and compiled files stay outside this tree.

The source is public for review and compatibility collaboration. Submit proposed fixes through pull requests. No open-source license has been selected.

# DRI+ 3.1 verification

The shared source builds the December 10 targets for Football Mod Manager 3.1.0.4 and Frosty / MMC 3.1.0.3. The two entry points use the same DRI+ gameplay code. The FBMM build selects its session host with `DRI_FBMM`. The Frosty target keeps the original launcher entry point and data directory.

## Results

| Check | Observed result |
| --- | --- |
| Shared FBMM build | Zig 0.13.0 produced a Windows x64 DLL. All seven PE sections matched the release. The only file differences were in the build timestamp. |
| Shared Frosty build | The Windows x64 DLL and monitor compiled. Payload hashes were synchronized in a separate test checkout. |
| Portable test runner | All 10 programs passed. These include 272 game identity checks, 77 monitor scenarios and 49 FBMM startup and monitoring scenarios. |
| Managed Frosty tests | 28 startup checks and 40 packaged release checks passed using the RC3 stubs and .NET Framework 4.6.2 references. |
| Extended checks | The 17 existing checks plus the FBMM session suite passed with local test data. The portable runner covers the subset that needs no private fixtures. |
| Package check | The tested T1 and public FBMM ZIPs are byte-identical. Each contains exactly one native DLL. |
| FBMM package services | Versions 0.1.842 and 0.1.890 accepted the release, retained the enabled flag after reload, detected a duplicate and preserved the enabled flag on replacement. |
| December captures | All 778 offline checks matched each of the EA and Steam captures, including 49 field tables. |

The portable FBMM tests model Windows calls and the game's initialization result. The package tests ran in isolated directories using the released manager components. Neither test starts College Football 27.

## Live checks still needed

A successful FBMM retry was reported after updating the manager. The specific manager version and storefront for that retry are unconfirmed. On each storefront, use a backup of a prepared offline dynasty. Check Ready, the recruiting board, the roster, a weekly advance, a separate save and reload, then offseason transitions. Record the version and mod order with any failure.

## Public files

The [manifest](release-source-manifest.json) hashes the source, build and test files in this tree. It includes historical test source retained for reference. The prior comment attribution remains removed. User saves, save-derived fixtures, diagnostic records, compiled payloads and full game captures are excluded. The [November verification record](https://github.com/grismosw79/dri-plus-3/blob/1514cc6e9e6aebbb32e474d322f25418cc6074e7/docs/PREPARATION-CHECKS.md) remains in Git history.

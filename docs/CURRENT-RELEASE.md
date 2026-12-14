# DRI+ 3.1 release record

College Football 27, December 10, 2026 title update. Both Windows x64 packages use the same DRI+ 3.1 recruiting, portal, roster, coaching and player development policies. The regular December 10 mod provides the FTCs and is required separately.

## Football Mod Manager 3.1.0.4

The public filename is `DRI-3.1-FBMM-Dec10-2026.zip`. Its contents match the tested FBMM T1 ZIP byte for byte. The package contains only `DRIPlus3-FBMM/DRIPlus3-FBMM.dll`. The native Game DLL starts DRI within the game. It uses the FBMM Game DLL Loader and has no Frosty plugin dependency.

1. Close CFB27 and Frosty. Update FBMM and select CFB27.
2. Enable the regular DRI+ 3.1 mod in the mod list. For a manual DLL install, choose **Install DLL mods** and select the unopened ZIP. For a Community install, look for the package directly under **DLL mods**.
3. Enable one copy of **DRIPlus3-FBMM**. Existing T1 users can keep their current copy.
4. Launch through FBMM. Wait for `DRI+ 3.1 | Ready | FBMM T1` before loading a copy of your prepared dynasty.

## Frosty / MMC 3.1.0.3

Use the December T2 package with `Plugins/DRIPlus3.dll`. This managed plugin prepares the native runtime and monitor. Keep a single DRI plugin installed and launch through Frosty. Close the game completely before changing managers.

Both builds use `%LOCALAPPDATA%\DRIPlus\CFB27\Runtime` for logs and the HC-Hire, HS-Plan, EPS1 and Portal caches. Keep those folders when switching managers.

## Release file checksums

| File | SHA-256 |
| --- | --- |
| FBMM release ZIP | 51ca75e82671f9a661deed00a1c5e179623e6d1eb737feda22ba8bd722cc2ac1 |
| FBMM native DLL | 9bc580cced140b9e1e5901d97a322508ea9fac74e0780603eaa438de37cb6c88 |
| Frosty T2 managed plugin | 50ea48f95912b415e71306151ed3021569384ea208d830c2cf8c20e13b7f4013 |
| Frosty T2 runtime DLL | 2eb8c637c0f63946930b2d03ad521200f69acff3af350da3e91c4144f3711c59 |
| Frosty T2 monitor EXE | 04312c690947a9b2a14136b0ec5a658c8cd21149fe8e24177238b020dbc05df0 |

## Supported December executable hashes

| Capture | SHA-256 |
| --- | --- |
| EA | 90ccbc56dc1b491d977e70bcb056fe508be943458fa0ef79315a32eb85a4c8cf |
| Steam | 4775ba59bf6990e882b971082baa837a0aa3850717d9c40648e357bddd7705bd |

The runtime also checks the expected game layout. An executable identity match alone cannot establish compatibility with another mod or game update.

## Validation

The initial FBMM install error was followed by a successful retry after a manager update. The specific version used for that retry was not recorded. The package services for 0.1.842 and 0.1.890 both passed isolated import and reload checks. Both December captures matched the 778 offline compatibility checks. Live weekly advancement, save and reload, and a separate Steam FBMM session remain unconfirmed.

See [preparation checks](PREPARATION-CHECKS.md) and the [November 3.0 release record](https://github.com/grismosw79/dri-plus-3/blob/1514cc6e9e6aebbb32e474d322f25418cc6074e7/docs/CURRENT-RELEASE.md).

# Building DRI+ 3.1

Run the commands from the repository root. Both manager targets use Python 3 and Zig **0.13.0** to produce native Windows x64 binaries. Replace the sample Zig path with the full path to your executable. Build outputs are ignored by Git.

## Football Mod Manager

```sh
python3 scripts/build_fbmm.py --zig /absolute/path/to/zig
```

The script defines `DRI_FBMM` and links the shared gameplay code with the native session host. Output is `Output/DRIPlus3-FBMM.dll`. FBMM loads this DLL via its Game DLL Loader. The managed editor SDK and Frosty assemblies are unnecessary for this target.

For a local import test, package just this DLL with its stable folder name.

```sh
python3 -c "from zipfile import ZipFile, ZIP_DEFLATED; z = ZipFile('Output/DRI-FBMM-local.zip', 'w', ZIP_DEFLATED); z.write('Output/DRIPlus3-FBMM.dll', 'DRIPlus3-FBMM/DRIPlus3-FBMM.dll'); z.close()"
```

Import the intact local ZIP under **DLL mods** using a separate test setup. FBMM identifies an installation by its inner folder. A second import with the same folder can be rejected as a duplicate. Preserve the official package for rollback and label development builds distinctly before sharing.

## Frosty / MMC

```sh
python3 scripts/build.py --zig /absolute/path/to/zig
python3 scripts/sync_frosty_payload.py
```

These commands create the runtime DLL and monitor EXE in `Runtime/`. The first command updates the runtime hash in `source/dll_hash.h`. The second synchronizes both payload hashes in `frosty/DRIPlus3.cs` and `frosty/BUILD.ps1`. Use a disposable checkout for build experiments so local hash changes stay separate from the published pins. The launcher-only option requires an existing matching runtime.

On Windows, supply the supported installation's FrostyCore.dll and FrostySdk.dll and use the .NET Framework compiler.

```powershell
powershell -File frosty/BUILD.ps1 -MmcFolder 'C:\path\to\MMC' -CandidateRuntime '.\Runtime'
```

The installable managed plugin is `frosty/build/DRIPlus3.dll`. Only this file goes in Frosty's Plugins folder.

## Tests

On Linux with GCC, Python 3 and pthreads, run the self-contained checks.

```sh
python3 scripts/run_portable_checks.py
```

The runner builds seven C tests and runs three Python test drivers. Logs go to `build/portable-checks/`. It exits on a failed check. These tests use synthetic inputs and modeled Windows services.

For the managed Frosty tests, build and synchronize the native Frosty payloads first. Use a .NET 8 SDK and the .NET Framework 4.6.2 reference directory containing mscorlib.dll, System.dll and System.Core.dll.

```sh
python3 frosty/Tests/build_offline.py --dotnet /absolute/path/to/dotnet --references /path/to/net462 --output build/managed-checks
```

With a newer .NET SDK that has no .NET 8 runtime, the offline test executables can run with `DOTNET_ROLL_FORWARD=Major`. The build uses RC3 API stubs. Never distribute those test assemblies.

Additional historical and scenario tests under tests, source/r3/Tests and Emergency-Tests can require private save-derived fixtures, Windows or separate tooling. Those inputs are excluded. See [validation](PREPARATION-CHECKS.md) for the exact coverage.

# CppADCodeGen Windows/MSVC Branch

This branch is based on upstream `joaoleal/CppADCodeGen` `master` at:

```text
80430a64e863ed09c2293db5408998089ef8afcb
```

It carries the Windows changes needed by MUPEE:

- Windows system helpers for paths, directories, DLL extensions, and process execution.
- `WindowsDynamicLib` / `WindowsDynamicLibModel` / Windows `DynamicModelLibraryProcessor` loader.
- `MsvcCompiler`, using `cl.exe` and `link.exe`, with `vswhere` / `vcvars64.bat` discovery.
- MSVC source-generation fixes for exported ABI types, generated sparsity buffers, and Windows header collisions.
- Dense `ReverseOne` sweep support plus the raw `ReverseOne` entry point used by the MUPEE experiments.

Smoke test on Windows:

```cmd
tools\run_windows_smoke.cmd
```

CMake install test:

```cmd
cmake -S . -B build-cmake ^
  -G "Visual Studio 17 2022" -A x64 ^
  -DCPPAD_INCLUDE_DIR="E:\CppADCG-win\Muppe_cppadcg_windows_port\include" ^
  -DCMAKE_INSTALL_PREFIX="%CD%\_install" ^
  -DCREATE_DOXYGEN_DOC=OFF ^
  -DENABLE_THREAD_POOL_TESTS=OFF

cmake --build build-cmake --target install --config Release
```

Use `_install` as the local install prefix on Windows. The upstream repository has an `INSTALL` file, and Windows paths are case-insensitive, so an `install` directory collides with that file.

To publish this local branch to your GitHub fork:

```cmd
git remote add windows <your-fork-url>
git push -u windows windows-msvc
```

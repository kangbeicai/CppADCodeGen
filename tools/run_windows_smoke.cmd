@echo off
setlocal EnableExtensions

set "ROOT=%~dp0.."
set "CPPAD_INCLUDE=%ROOT%\..\Muppe_cppadcg_windows_port\include"
set "VCVARS=C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat"
if not exist "%VCVARS%" (
  echo vcvars64.bat not found: %VCVARS% 1>&2
  exit /b 1
)

call "%VCVARS%" >nul
if errorlevel 1 exit /b %errorlevel%

pushd "%ROOT%"
if not exist build mkdir build
cl /nologo /std:c++17 /EHsc /utf-8 /I"%ROOT%\include" /I"%CPPAD_INCLUDE%" ^
  tools\windows_smoke.cpp /Fe:build\windows_smoke.exe
if errorlevel 1 (
  popd
  exit /b %errorlevel%
)

build\windows_smoke.exe
set "RC=%ERRORLEVEL%"
popd
exit /b %RC%

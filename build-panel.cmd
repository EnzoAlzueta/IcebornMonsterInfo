@echo off
setlocal
cd /d "%~dp0"
for /f "usebackq delims=" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "PANEL_VS=%%i"
if not defined PANEL_VS exit /b 1
call "%PANEL_VS%\VC\Auxiliary\Build\vcvars64.bat" || exit /b 1
if not exist build mkdir build
pushd build || exit /b 1
cl /nologo /W4 /WX /EHsc /std:c++20 /O2 /c ..\src\hp_panel.cpp ..\src\hp_reader.cpp || exit /b 1
lib /nologo /out:monster_info_panel.lib hp_panel.obj hp_reader.obj || exit /b 1
cl /nologo /W4 /WX /EHsc /std:c++20 /O2 /MT /LD ..\src\suite_module.cpp ..\src\hp_reader.cpp ..\src\hp_panel.cpp /Fe:monster_info.dll || exit /b 1
cl /nologo /W4 /WX /EHsc /std:c++20 /O2 ..\tools\native_trial.cpp monster_info_panel.lib advapi32.lib psapi.lib /Fe:native_trial.exe || exit /b 1
cl /nologo /W4 /WX /EHsc /std:c++20 /O2 ..\tests\reader_test.cpp monster_info_panel.lib /Fe:reader_test.exe || exit /b 1
reader_test.exe || exit /b 1
cl /nologo /W4 /WX /EHsc /std:c++20 /O2 ..\tests\replay_host.cpp monster_info_panel.lib /Fe:replay_host.exe || exit /b 1
popd
python -B tests\verify_panel.py
exit /b %errorlevel%

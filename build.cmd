@echo off
setlocal
pushd "%~dp0Code\WinterJourney" || exit /b 1
if not exist Build\plates.pak (echo Restore the official 1.4.4 assets first; see README.md. & exit /b 1)
for /f "usebackq delims=" %%v in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSROOT=%%v"
if not defined VSROOT (echo MSVC x64 and a Windows SDK are required. & exit /b 1)
call "%VSROOT%\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
set "out=..\..\out"
if not exist "%out%" mkdir "%out%" || exit /b 1
cl /nologo /std:c++17 /O2 /EHsc /DWINTER_JOURNEY check_route.cpp /Fo"%out%\route.obj" /Fe"%out%\check_route.exe" || exit /b 1
"%out%\check_route.exe" || exit /b 1
cl /nologo /std:c++17 /O2 /EHsc Cast\check_parcel.cpp /Fo"%out%\parcel.obj" /Fe"%out%\check_parcel.exe" || exit /b 1
"%out%\check_parcel.exe" || exit /b 1
fxc /nologo /Ges /O3 /T vs_5_0 /E quadVS /Fo ..\RibbonRink\Build\quadVS.cso ..\RibbonRink\rink.hlsl || exit /b 1
for %%s in (icePS copyPS) do fxc /nologo /Ges /O3 /T ps_5_0 /E %%s /Fo ..\RibbonRink\Build\%%s.cso ..\RibbonRink\rink.hlsl || exit /b 1
fxc /nologo /Ges /O3 /T vs_5_0 /E forestVS /Fo ..\GlacierElves\Build\forestVS.cso ..\GlacierElves\workshop.hlsl || exit /b 1
fxc /nologo /Ges /O3 /T vs_5_0 /E journeyVS /Fo Build\journeyVS.cso journey.hlsl || exit /b 1
for %%s in (journeyPS stageComposite atmospherePS dissolvePS) do fxc /nologo /Ges /O3 /T ps_5_0 /E %%s /Fo Build\%%s.cso journey.hlsl || exit /b 1
for %%s in (forestComposite forestPS) do fxc /nologo /Ges /O3 /D WINTER_COMBINED=1 /T ps_5_0 /E %%s /Fo Build\%%s.cso ..\GlacierElves\workshop.hlsl || exit /b 1
fxc /nologo /Ges /O3 /T ps_5_0 /E forestPS /Fo Build\workshopDay.cso ..\GlacierElves\workshop.hlsl || exit /b 1
fxc /nologo /Ges /O3 /D RINK_FESTIVE=1 /T vs_5_0 /E actorVS /Fo Build\festiveVS.cso ..\RibbonRink\rink.hlsl || exit /b 1
fxc /nologo /Ges /O3 /D RINK_FESTIVE=1 /D RINK_NOVELTY=1 /T ps_5_0 /E actorPS /Fo Build\festivePS.cso ..\RibbonRink\rink.hlsl || exit /b 1
rc /nologo /fo "%out%\player.res" player.rc || exit /b 1
cl /nologo /std:c++17 /MT /O2 /W4 /EHsc /DUNICODE /D_UNICODE /DWINTER_JOURNEY ..\RibbonRink\main.cpp "%out%\player.res" /Fo"%out%\main.obj" /Fe"%out%\WinterPostcards.exe" /link /SUBSYSTEM:WINDOWS /OPT:REF /OPT:ICF d3d11.lib dxgi.lib windowscodecs.lib ole32.lib user32.lib gdi32.lib shell32.lib bcrypt.lib advapi32.lib || exit /b 1
copy /y "%out%\WinterPostcards.exe" "%out%\WinterPostcards.scr" >nul || exit /b 1
if /i "%~1"=="--motion" (
    if not exist NorthVillage\Proof\Builders mkdir NorthVillage\Proof\Builders || exit /b 1
    for %%f in (Street\check_road.cpp Street\check_gait.cpp Street\check_walk_motion.cpp Village\GaitStudy\motion.cpp Village\check_market_flow.cpp NorthVillage\check_builders.cpp Fire\check_meadow.cpp Wildlife\forest_check.cpp Cast\check_town.cpp Cast\check_snowball_boot.cpp Cast\check_snowball_tracks.cpp ..\GlacierElves\check_ladder.cpp ..\RibbonRink\skate_cloth.cpp) do (
        call :motion "%%~ff" "%cd%\%out%" || exit /b 1
    )
    python -B ..\RibbonRink\skate_inputs.py || exit /b 1
    call :motion "%cd%\..\RibbonRink\skate_check.cpp" "%cd%\%out%" "%cd%\..\RibbonRink\Build\Skate145" || exit /b 1
)
popd
exit /b 0

:motion
pushd "%~dp1" || exit /b 1
cl /nologo /std:c++17 /O2 /EHsc /DWINTER_JOURNEY /DGAIT145 "%~nx1" /Fo"%~2\%~n1.obj" /Fe"%~2\%~n1.exe" || exit /b 1
if not "%~3"=="" cd /d "%~3" || exit /b 1
"%~2\%~n1.exe" || exit /b 1
popd
exit /b 0

@echo off
setlocal
rem World opened at start, inside GDC Missions (empty: no world). An .ent dropped on this .bat wins.
set "WORLD=worlds\tanin69\Le_maquis_de_Tyrone\Le_maquis_de_Tyrone.ent"

rem Starts the Workbench on GDC Missions with the GDC modset, in a load order the Launcher cannot give:
rem GDC RL Fixes (defines PS_LOBBY), PSCore and Reforger Lobby BEFORE GDC AR Lib and TILW.
rem The Launcher passes the ticked addons sorted by title, so GDC AR Lib (and TILW with it) loads first
rem and TILW compiles without its lobby code (vehicle crews, tickets, respawn...).
rem Addons are searched in the -addonsDir folders in order: the first folder holding an addon wins.

rem Repository root: two levels above this file
set "REPO=%~dp0..\.."
for %%I in ("%REPO%") do set "REPO=%%~fI"
rem The mods with their own repository, cloned next to this one
for %%I in ("%REPO%\..") do set "REPOS=%%~fI"

set "STEAM=C:\Program Files (x86)\Steam\steamapps\common"
set "WORKBENCH=%STEAM%\Arma Reforger Tools\Workbench\ArmaReforgerWorkbenchSteamDiag.exe"
set "GAME_ADDONS=%STEAM%\Arma Reforger\addons"
set "WB_ADDONS=%USERPROFILE%\Documents\My Games\ArmaReforgerWorkbench\addons"

set "PROJECT=%REPO%\GDC_AR_Missions\GDC_Missions\addon.gproj"

rem Repository sources first, then the Workbench profile, then the base game (required).
rem Every GDC addon comes from its sources, never from the Workshop copy in the profile.
set "DIRS=%REPO%\GDC_AR_ModPack\GDC_AR_Core"
set "DIRS=%DIRS%,%REPO%\GDC_AR_ModPack\GDC_AR_Equipment"
set "DIRS=%DIRS%,%REPO%\GDC_AR_ModPack\GDC_AR_Terrains"
set "DIRS=%DIRS%,%REPO%\GDC_AR_ModPack\GDC_RL_CVON"
set "DIRS=%DIRS%,%REPO%\GDC_AR_ModPack\GDC_RL_Fixes"
set "DIRS=%DIRS%,%REPOS%\GDC_AR_Lib\GDC_AR_Lib"
set "DIRS=%DIRS%,%REPO%\GDC_AR_Misc\GDC_AR_Compositions"
set "DIRS=%DIRS%,%REPO%\GDC_AR_Misc\GDC_AR_Loadouts"
set "DIRS=%DIRS%,%REPOS%\GDC_MM_Tools\GDC AR Mission Maker Tools"
set "DIRS=%DIRS%,%WB_ADDONS%"
set "DIRS=%DIRS%,%GAME_ADDONS%"

rem Load order, by GUID; each addon brings its dependencies
rem GDC RL Fixes (brings Reforger Lobby and PSCore)
set "ADDONS=67DDBE71BC69D657"
rem PSCore
set "ADDONS=%ADDONS%,1337133713371337"
rem Reforger Lobby
set "ADDONS=%ADDONS%,5EAF2B0473DB5A99"
rem GDC AR Lib
set "ADDONS=%ADDONS%,690756F509F253EB"
rem TILW Mission Framework
set "ADDONS=%ADDONS%,61F0E6AB2D06B1C6"
rem GDC Core
set "ADDONS=%ADDONS%,663710CD8BEB01D4"
rem GDC Equipment
set "ADDONS=%ADDONS%,663E97A021C36ABF"
rem GDC Mission Maker Local (brings GDC Mission Maker Tools)
set "ADDONS=%ADDONS%,36906B30BD5BCFFC"
rem Winter Everon
set "ADDONS=%ADDONS%,6A5518CA38D53144"
rem FIA/US/USSR Winter Uniforms
set "ADDONS=%ADDONS%,67300C6D4707EBC8"

rem World to open: the .ent dropped on this .bat (or given as first argument), else WORLD
if not "%WORLD%"=="" set "WORLD=%REPO%\GDC_AR_Missions\GDC_Missions\%WORLD%"
if not "%~1"=="" set "WORLD=%~f1"
set "LOAD="
if not "%WORLD%"=="" set LOAD=-load "%WORLD%"

rem No parenthesised block here: the ")" of "(x86)" in the paths would close it
if exist "%WORKBENCH%" goto launch
echo Workbench not found: "%WORKBENCH%"
pause
exit /b 1

:launch
start "" "%WORKBENCH%" -gproj "%PROJECT%" -addonsDir "%DIRS%" -addons "%ADDONS%" -wbModule=WorldEditor -run %LOAD%
endlocal

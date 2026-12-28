@echo off
rem Configures and builds the port without prompts. Output: out\build\release\Ratatouille.exe
rem usage: tools\build.bat [cmake --build arguments, such as -j 8 or --target symbols]
setlocal
call "%~dp0env.bat" || exit /b 1
cd /d "%~dp0.."
if not exist out\build\release\build.ninja call tools\configure.bat || exit /b 1
cmake --build out\build\release %* || exit /b 1
if not exist out\build\release\Ratatouille.dll echo BUILD OK& exit /b 0
rem The exe rebuilds the DLL itself when a stamp file disagrees or the DLL is older than the exe. This build's DLL
rem is the current one: no stamp, and a fresh time.
del out\build\release\Ratatouille_built.txt 2>nul
copy /b out\build\release\Ratatouille.dll+,, out\build\release\Ratatouille.dll >nul
echo BUILD OK

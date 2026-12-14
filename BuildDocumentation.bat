@echo off
setlocal enabledelayedexpansion

rem Builds the WBFL developer documentation: the general pages in devdocs and
rem every library's devdocs. It isn't part of the solution build.
rem
rem   BuildDocumentation              builds everything
rem   BuildDocumentation CoordGeom    builds one project (devdocs for the general pages)
rem
rem Projects link to each other through Doxygen tag files, and some link both
rem ways (EAF and ReportManager, every library and the general pages), so the
rem build has two passes. Pass 1 writes every project's tag file and nothing
rem else; it's quick and silent, because links aren't resolved yet. Pass 2 deletes each project's API folder (old pages and
rem images left there confuse Doxygen's image search) and builds the HTML.
rem Each project's output is in its devdocs\API\html folder.

set ROOT=%~dp0
set ONLY=%~1
set ERROR_COUNT=0

where doxygen >nul 2>nul
if errorlevel 1 (
    echo ERROR: doxygen was not found on the PATH.
    exit /b 1
)

rem The projects: the general pages, then each folder with a devdocs\Doxyfile.dox
set PROJECTS=devdocs
for /d %%D in ("%ROOT%*") do (
    if exist "%%D\devdocs\Doxyfile.dox" set PROJECTS=!PROJECTS! %%~nxD
)

if not "%ONLY%"=="" (
    set FOUND=
    for %%P in (%PROJECTS%) do if /i "%%P"=="%ONLY%" set FOUND=%%P
    if "!FOUND!"=="" (
        echo ERROR: no documentation project named %ONLY%. The projects are:
        echo %PROJECTS%
        exit /b 1
    )
)

echo ============================================================
echo Pass 1: tag files
echo ============================================================
for %%P in (%PROJECTS%) do (
    call :ProjectDir %%P
    pushd "!DIR!"
    (type Doxyfile.dox & echo QUIET=YES& echo WARNINGS=NO& echo GENERATE_HTML=NO& echo HAVE_DOT=NO& echo TAGFILES=) | doxygen - >nul 2>nul
    if errorlevel 1 (
        echo ERROR: doxygen failed writing the tag file for %%P
        set /a ERROR_COUNT+=1
    )
    popd
)

rem Every project declares the outer WBFL namespace. Remove it from the tag files so
rem each project writes its own WBFL namespace page instead of linking to another
rem project's, which doesn't exist. Links to WBFL::System etc. are unaffected.
powershell -NoProfile -Command "Get-ChildItem '%ROOT%devdocs\*.tag','%ROOT%*\devdocs\*.tag' | ForEach-Object { $t = [IO.File]::ReadAllText($_.FullName); $t = [regex]::Replace($t, '(?s)\s*<compound kind=\"namespace\">\s*<name>WBFL</name>.*?</compound>', ''); [IO.File]::WriteAllText($_.FullName, $t) }"

echo ============================================================
echo Pass 2: documentation
echo ============================================================
for %%P in (%PROJECTS%) do (
    if "%ONLY%"=="" (call :Build %%P) else if /i "%%P"=="%ONLY%" call :Build %%P
)

echo ============================================================
if %ERROR_COUNT% equ 0 (
    echo Documentation built. Open devdocs\API\html\index.html for the WBFL introduction.
) else (
    echo Completed with %ERROR_COUNT% failure^(s^).
)
echo ============================================================

endlocal
exit /b %ERROR_COUNT%

:ProjectDir
if /i "%1"=="devdocs" (set DIR=%ROOT%devdocs) else (set DIR=%ROOT%%1\devdocs)
exit /b 0

:Build
call :ProjectDir %1
echo --- %1
pushd "%DIR%"
if exist API rmdir /s /q API
(type Doxyfile.dox & echo QUIET=YES) | doxygen -
if errorlevel 1 (
    echo ERROR: doxygen failed for %1
    set /a ERROR_COUNT+=1
)
popd
exit /b 0

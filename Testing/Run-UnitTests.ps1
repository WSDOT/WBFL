<#
.SYNOPSIS
Runs WBFL's unit tests and reports the tests that failed and the test DLLs that leaked memory.

.DESCRIPTION
Runs the unit test DLLs of WBFL.sln from a build that already exists (build WBFL.sln first), each DLL in its own process,
so each leak report covers one library. In a Debug build every test DLL writes <DLL>.leaks.txt as its process
exits (System/LeakReport.h); the script reads them and lists each DLL that leaked, as an error line that
Visual Studio's Output window opens on a double-click. The exit code is 0 only when every test passed and
nothing leaked.

Visual Studio's Tools menu runs it as "WBFL Unit Tests and Leak Check" (see devdocs/Testing.md).

.PARAMETER Configuration
Debug (the default; the only configuration with leak reports) or Release.

.PARAMETER TestCaseFilter
A vstest filter, e.g. "FullyQualifiedName~TestLogger".

.EXAMPLE
powershell -NoProfile -ExecutionPolicy Bypass -File "$env:ARPDIR\WBFL\Testing\Run-UnitTests.ps1"
#>
param(
   [ValidateSet('Debug', 'Release')][string]$Configuration = 'Debug',
   [string]$TestCaseFilter = ''
)

$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'TestTools.ps1')
if (-not $env:ARPDIR) { throw 'ARPDIR is not set' }
$out = Join-Path $env:ARPDIR "WBFL\RegFreeCOM\x64\$Configuration"
$dlls = @(Get-WBFLTestDlls (Join-Path $env:ARPDIR 'WBFL') $out)
if (-not $dlls) { throw "No unit test DLLs in $out; build WBFL.sln ($Configuration x64) first" }
$results = Join-Path $out 'TestResults'
New-Item -ItemType Directory -Force $results | Out-Null

# remove the last run's leak reports, so a DLL that doesn't run can't leave an old one behind
Get-ChildItem $out -Filter '*.leaks.txt' | Remove-Item

Write-Output "Running $(@($dlls).Count) unit test DLLs ($Configuration) in $out"
$filters = @(); if ($TestCaseFilter -ne '') { $filters += $TestCaseFilter }
$testExit = Invoke-UnitTests -Dlls $dlls -ResultsDirectory $results -Filters $filters -LogFile (Join-Path $results 'tests.log')

$leaked = 0
if ($Configuration -eq 'Debug')
{
   $leaked = Write-LeakReports $out
   if ($leaked -eq 0) { Write-Output 'Leak check: no leaks.' }
   else { Write-Output "Leak check: $leaked test DLL(s) leaked memory. Double-click a line above to open its report; devdocs/Testing.md says how to find the allocation." }
}
else
{
   Write-Output 'Leak check: skipped (Release builds have no leak reports).'
}

if ($testExit -ne 0) { Write-Output "Unit tests: some failed; the full log is $(Join-Path $results 'tests.log')"; exit 1 }
if ($leaked -ne 0) { exit 1 }
Write-Output 'Unit tests: all passed.'

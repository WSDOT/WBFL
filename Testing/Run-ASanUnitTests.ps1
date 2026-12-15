<#
.SYNOPSIS
Builds WBFL with AddressSanitizer and runs its unit tests.

.DESCRIPTION
AddressSanitizer (ASan) finds memory errors as they happen: reads and writes past the end of an array,
use after free, double frees. A test that touches memory it doesn't own fails at that line, instead of
passing with corrupted memory.

The ASan build goes in a separate git worktree (default ASAN\WBFL next to %ARPDIR%), so it never replaces the normal
Debug build that the applications use. The worktree is checked out at a commit of this repository
(default: the current HEAD); uncommitted changes aren't included. The worktree is created on the first run.

Steps:
  1. create or update the worktree, and link its packages folder to this repository's (or copy it, on a drive
     that can't hold a junction, such as exFAT)
  2. build WBFL.sln, Debug x64, with /p:EnableASAN=true (Directory.Build.targets turns off /RTC and /ZI)
  3. run every *UnitTests.dll with the ASan run time on the path, skipping the tests in ASanKnownFailures.txt
  4. report the failed tests and any ASan reports (in the worktree's ASanLogs folder)

ASan isn't available for Release here, and it doesn't detect leaks on Windows: Run-UnitTests.ps1 checks for leaks
(the leak report doesn't work in an ASan build, because ASan replaces the debug heap).

Visual Studio's Tools menu runs it as "WBFL Unit Tests under ASan" (see devdocs/Testing.md).

.PARAMETER Root
The folder that holds the worktree; it plays the part of ARPDIR for the ASan build. Default: a folder named ASAN
next to %ARPDIR% (for ARPDIR=F:\ARP, F:\ASAN). It is kept out of %ARPDIR% so that searches of the source don't find a second copy.

.PARAMETER Commit
The commit to build. Default HEAD of this repository.

.PARAMETER NoBuild
Runs the tests of the last ASan build without building.

.PARAMETER MaxCpuCount
The most projects to build at once (MSBuild /m). Default: one per processor. Lower it on a computer short of memory.

.PARAMETER TestCaseFilter
An extra vstest filter, e.g. "FullyQualifiedName~TestLogger".

.EXAMPLE
powershell -NoProfile -ExecutionPolicy Bypass -File "$env:ARPDIR\WBFL\Testing\Run-ASanUnitTests.ps1"
#>
param(
   [string]$Root = '',
   [string]$Commit = 'HEAD',
   [switch]$NoBuild,
   [int]$MaxCpuCount = 0,
   [string]$TestCaseFilter = ''
)

$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'TestTools.ps1')
if (-not $env:ARPDIR) { throw 'ARPDIR is not set' }
$repo = Join-Path $env:ARPDIR 'WBFL'
if ($Root -eq '') { $Root = Join-Path (Split-Path ([System.IO.Path]::GetFullPath($env:ARPDIR).TrimEnd('\')) -Parent) 'ASAN' }
$worktree = Join-Path $Root 'WBFL'
$logs = Join-Path $worktree 'ASanLogs'

function Invoke-Git { & git -c safe.directory=* @args; if ($LASTEXITCODE -ne 0) { throw "git $args failed" } }

# --- Visual Studio: an installation with the C++ tools and ATL ----------------------------------------
$vs = Get-VisualStudio
$msbuild = $vs.MSBuild
$asanBin = $vs.ToolBin
if (-not (Test-Path (Join-Path $asanBin 'clang_rt.asan_dbg_dynamic-x86_64.dll'))) { throw "The ASan run time isn't in $asanBin" }

# --- 1. the worktree --------------------------------------------------------------------------------
$sha = (& git -c safe.directory=* -C $repo rev-parse $Commit).Trim()
if (-not $NoBuild)
{
   if (-not (Test-Path $worktree))
   {
      New-Item -ItemType Directory -Force $Root | Out-Null
      Invoke-Git -C $repo worktree add --detach $worktree $sha
   }
   else
   {
      $dirty = & git -c safe.directory=* -C $worktree status --porcelain --untracked-files=no
      if ($dirty) { throw "The ASan worktree $worktree has changes; it is only for ASan builds" }
      Invoke-Git -C $worktree checkout -q --detach $sha
   }
   # NuGet packages aren't in git: use this repository's, through a junction where the drive allows one (NTFS),
   # or else a copy (exFAT, for example), refreshed on each run
   $packages = Join-Path $worktree 'packages'
   $repoPackages = Join-Path $repo 'packages'
   # cmd does the redirection: in Windows PowerShell, 2>&1 on a native command turns its message into a
   # terminating error under ErrorActionPreference Stop
   if (-not (Test-Path $packages)) { cmd /c "mklink /J `"$packages`" `"$repoPackages`" >nul 2>nul" }
   $isLink = (Test-Path $packages) -and ((Get-Item $packages).Attributes -band [System.IO.FileAttributes]::ReparsePoint)
   if (-not $isLink)
   {
      & robocopy "$repoPackages" "$packages" /MIR /NFL /NDL /NJH /NJS /NP | Out-Null
      if ($LASTEXITCODE -ge 8) { throw "Couldn't copy $repoPackages to $packages" }
   }
}
if ($NoBuild) { $sha = (& git -c safe.directory=* -C $worktree rev-parse HEAD).Trim() } # the commit last built there
Write-Output "ASan worktree $worktree at $($sha.Substring(0, 9))"

# --- 2. build -------------------------------------------------------------------------------------
$env:ARPDIR = $Root
New-Item -ItemType Directory -Force $logs | Out-Null
if (-not $NoBuild)
{
   $buildLog = Join-Path $logs 'build.log'
   & $msbuild (Join-Path $worktree 'WBFL.sln') /p:Configuration=Debug /p:Platform=x64 /p:EnableASAN=true /p:LinkIncremental=false /p:WBFLConformance=false $(if ($MaxCpuCount -gt 0) { "/m:$MaxCpuCount" } else { '/m' }) /nologo /v:minimal "/flp:LogFile=$buildLog;Verbosity=normal"
   if ($LASTEXITCODE -ne 0) { throw "The ASan build failed; see $buildLog" }
}

# --- 3. run the tests -------------------------------------------------------------------------------
$env:PATH = "$asanBin;$env:PATH"
Get-ChildItem $logs -Filter 'asan.*' -ErrorAction SilentlyContinue | Remove-Item
$env:ASAN_OPTIONS = "log_path=`"$(Join-Path $logs 'asan')`"" # quoted: ASan separates options with ':', as in F:

$filters = @()
$known = Join-Path $PSScriptRoot 'ASanKnownFailures.txt'
if (Test-Path $known)
{
   foreach ($line in [System.IO.File]::ReadAllLines($known))
   {
      $name = ($line -replace '#.*$', '').Trim()
      if ($name -ne '') { $filters += "FullyQualifiedName!=$name" }
   }
}
if ($TestCaseFilter -ne '') { $filters += $TestCaseFilter }

$out = Join-Path $worktree 'RegFreeCOM\x64\Debug'
$dlls = @(Get-WBFLTestDlls $worktree $out)
if (-not $dlls) { throw "No unit test DLLs in $out" }
$testExit = Invoke-UnitTests -Dlls $dlls -ResultsDirectory (Join-Path $logs 'TestResults') -Filters $filters -LogFile (Join-Path $logs 'tests.log')

# --- 4. ASan reports --------------------------------------------------------------------------------
$reports = Get-ChildItem $logs -Filter 'asan.*' -ErrorAction SilentlyContinue
if ($reports)
{
   Write-Output "ASan found memory errors ($($reports.Count) report(s)) in $logs :"
   foreach ($r in $reports) { Get-Content $r.FullName | Select-String -Pattern 'ERROR: AddressSanitizer|^\s+#[0-3] ' | Select-Object -First 5 | ForEach-Object { '   ' + $_.Line.Trim() } }
   exit 1
}
if ($testExit -ne 0) { exit $testExit }
Write-Output 'No ASan reports.'

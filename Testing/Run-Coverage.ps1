<#
.SYNOPSIS
Measures the line coverage of WBFL's unit tests and lists the changed lines that no test runs.

.DESCRIPTION
Runs unit test DLLs of an existing Debug build (build WBFL.sln first) under OpenCppCoverage, then:
  - writes an HTML report (open index.html) and a Cobertura XML file;
  - writes each library's line coverage, file by file;
  - lists every changed line that no test runs, as a "file(line): warning: ..." line that Visual Studio's Output
    window opens on a double-click. "Changed" means different from -Base (default HEAD, so: the uncommitted
    changes), including new files. A line that ends with a "// coverage: <reason>" comment is excluded and listed
    separately, as devdocs/Testing.md requires. A lone closing brace that doesn't run right after an excluded line
    (a switch's or function's end, which the compiler places after the excluded code) is excluded with it. The totals
    count excluded lines separately too.

Unit test sources and code generated from XML schemas (Schema folders, such as Units\Schema) aren't measured.

The exit code is 0 only when every test passed and every changed line ran.

OpenCppCoverage is installed on first use, for the current user only (no administrator rights): the pinned setup
program is downloaded from the project's GitHub releases, checked against the SHA-512 below, and run silently into
%LOCALAPPDATA%\Programs\OpenCppCoverage. An installation already on the PATH or in Program Files is used as is.

OpenCppCoverage runs the tests under a debugger, so CHECKs that a test triggers on purpose break into it; the run
carries on, and the script judges the tests by vstest's results, not by OpenCppCoverage's exit code. It measures
lines, not branches.

Visual Studio's Tools menu runs it as "WBFL Unit Test Coverage" and asks for the arguments (see devdocs/Testing.md).

.PARAMETER Library
A library folder of WBFL, such as Math: runs <Library>UnitTests.dll and reports <Library>\ and Include\<Library>\.
Several are separated by commas. Empty (the default): every unit test DLL of WBFL.sln, every library.

.PARAMETER Base
The git revision the changed lines are measured from. Default: HEAD.

.PARAMETER OutputFolder
Default: RegFreeCOM\x64\Debug\Coverage under WBFL.

.EXAMPLE
powershell -NoProfile -ExecutionPolicy Bypass -File "$env:ARPDIR\WBFL\Testing\Run-Coverage.ps1" -Library Math
#>
param(
   [string[]]$Library = @(),
   [string]$Base = 'HEAD',
   [string]$OutputFolder = ''
)

$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'TestTools.ps1')
if (-not $env:ARPDIR) { throw 'ARPDIR is not set' }
$wbfl = Join-Path $env:ARPDIR 'WBFL'
$bin = Join-Path $wbfl 'RegFreeCOM\x64\Debug'
if (-not $OutputFolder) { $OutputFolder = Join-Path $bin 'Coverage' }

# The OpenCppCoverage release this script installs, and the SHA-512 of its setup program (the same value as the
# Chocolatey community package's). Change both together.
$occVersion = '0.9.9.0'
$occSetupUrl = "https://github.com/OpenCppCoverage/OpenCppCoverage/releases/download/release-$occVersion/OpenCppCoverageSetup-x64-$occVersion.exe"
$occSetupSha512 = 'B06E280A89D89F6901E79C58159348B68165B6101B6C5FA4B6AB4D80668B38F9231A4EE623C1B451C15DD3883E3F4E4FC8FC75DA6993FB11409E8CCEFA3574A6'

function Get-OpenCppCoverage
{
   $onPath = Get-Command 'OpenCppCoverage.exe' -ErrorAction SilentlyContinue
   if ($onPath) { return $onPath.Source }
   $userDir = Join-Path $env:LOCALAPPDATA 'Programs\OpenCppCoverage'
   foreach ($dir in @((Join-Path $env:ProgramFiles 'OpenCppCoverage'), $userDir))
   {
      $exe = Join-Path $dir 'OpenCppCoverage.exe'
      if (Test-Path $exe) { return $exe }
   }

   Write-Host "OpenCppCoverage isn't installed; installing $occVersion for this user in $userDir" # not Write-Output: the function returns the path
   $download = Join-Path ([IO.Path]::GetTempPath()) "OpenCppCoverageSetup-$([guid]::NewGuid())"
   New-Item -ItemType Directory $download | Out-Null
   $setup = Join-Path $download "OpenCppCoverageSetup-x64-$occVersion.exe"
   [Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
   Invoke-WebRequest -UseBasicParsing $occSetupUrl -OutFile $setup
   $hash = (Get-FileHash $setup -Algorithm SHA512).Hash
   if ($hash -ne $occSetupSha512)
   {
      Remove-Item $download -Recurse -Force
      throw "The downloaded OpenCppCoverage setup program doesn't match the pinned SHA-512 (got $hash); it wasn't run"
   }
   $p = Start-Process -FilePath $setup -Wait -PassThru -ArgumentList '/VERYSILENT', '/SUPPRESSMSGBOXES', '/NORESTART', '/SP-', '/CURRENTUSER', "/DIR=`"$userDir`""
   Remove-Item $download -Recurse -Force
   $exe = Join-Path $userDir 'OpenCppCoverage.exe'
   if ($p.ExitCode -ne 0 -or -not (Test-Path $exe)) { throw "The OpenCppCoverage setup program failed (exit code $($p.ExitCode))" }
   return $exe
}

# The changed lines of the files under the given folders: file (full path) -> set of line numbers.
# New, untracked files count as changed in full.
function Get-ChangedLines([string[]]$Folders)
{
   $changed = @{}
   $ErrorActionPreference = 'Continue'
   $diff = @(& git -c safe.directory=* -C $wbfl diff -U0 --no-color $Base -- @Folders 2>&1 | ForEach-Object { "$_" })
   $untracked = @(& git -c safe.directory=* -C $wbfl ls-files --others --exclude-standard -- @Folders 2>&1 | ForEach-Object { "$_" })
   $ErrorActionPreference = 'Stop'
   $file = $null
   foreach ($line in $diff)
   {
      if ($line -match '^\+\+\+ b/(.+)$') { $file = Join-Path $wbfl ($Matches[1] -replace '/', '\'); continue }
      if ($line -match '^\+\+\+ /dev/null') { $file = $null; continue }
      if ($file -and $line -match '^@@ -\S+ \+(\d+)(?:,(\d+))? @@')
      {
         $start = [int]$Matches[1]; $count = if ($Matches[2]) { [int]$Matches[2] } else { 1 }
         if (-not $changed.ContainsKey($file)) { $changed[$file] = New-Object 'System.Collections.Generic.HashSet[int]' }
         for ($n = $start; $n -lt $start + $count; $n++) { [void]$changed[$file].Add($n) }
      }
   }
   foreach ($rel in $untracked)
   {
      if ($rel -notmatch '\.(cpp|h|hpp|inl)$') { continue }
      $file = Join-Path $wbfl ($rel -replace '/', '\')
      $set = New-Object 'System.Collections.Generic.HashSet[int]'
      $count = [IO.File]::ReadAllLines($file).Count
      for ($n = 1; $n -le $count; $n++) { [void]$set.Add($n) }
      $changed[$file] = $set
   }
   return $changed
}

$occ = Get-OpenCppCoverage
$vs = Get-VisualStudio

$allDlls = @(Get-WBFLTestDlls $wbfl $bin)
if (-not $allDlls) { throw "No unit test DLLs in $bin; build WBFL.sln (Debug x64) first" }
if ($Library.Count)
{
   $dlls = @()
   foreach ($lib in $Library)
   {
      $dll = Join-Path $bin "$($lib)UnitTests.dll"
      if (-not (Test-Path $dll)) { throw "$dll doesn't exist; is $lib a WBFL library with unit tests, and is the Debug build done?" }
      $dlls += $dll
   }
   # Include/<Library>* also takes headers beside the library's folder, such as Include/MathEx.h
   $folders = @(foreach ($lib in $Library) { $lib; "Include/$lib"; "Include/$lib*.h" })
}
else
{
   $dlls = $allDlls
   $folders = @('.')
}

New-Item -ItemType Directory -Force $OutputFolder | Out-Null
$runs = Join-Path $OutputFolder 'runs'
if (Test-Path $runs) { Remove-Item $runs -Recurse -Force }
New-Item -ItemType Directory $runs | Out-Null

# one OpenCppCoverage run per test DLL (each in its own process, as Run-UnitTests.ps1 does), merged afterwards
$failed = 0; $broken = @(); $total = 0
$log = Join-Path $OutputFolder 'tests.log'
if (Test-Path $log) { Remove-Item $log }
foreach ($dll in $dlls)
{
   $name = [IO.Path]::GetFileNameWithoutExtension($dll)
   Write-Output "Measuring $name"
   # Only the test DLL (for header-only code such as MathEx.h) and its library: measuring every WBFL DLL the tests
   # load makes a run take many minutes instead of seconds.
   $libraryDll = Join-Path $bin "WBFL$($name -replace 'UnitTests$', '').dll"
   $occArgs = @('--quiet', '--cover_children', '--sources', $wbfl, '--modules', $dll, '--modules', $libraryDll,
                '--excluded_sources', (Join-Path $wbfl '*UnitTests*'), '--excluded_sources', (Join-Path $wbfl '*\Schema\*'),
                '--export_type', "binary:$(Join-Path $runs "$name.cov")", '--', $vs.VSTest, $dll)
   $ErrorActionPreference = 'Continue'
   $lines = @(& $occ @occArgs 2>&1 | ForEach-Object { "$_" })
   $ErrorActionPreference = 'Stop'
   Add-Content -Path $log -Value (@("===== $name") + $lines)
   $counts = @{}
   foreach ($line in $lines)
   {
      if ($line -match '^\s*(Total tests|Failed):\s*(\d+)') { $counts[$Matches[1]] = [int]$Matches[2] }
      elseif ($line -match '^\s*Failed ') { Write-Output "$name : $($line.Trim())" }
   }
   if (-not $counts.ContainsKey('Total tests')) { $broken += $name; Write-Output "$name : the test run didn't finish; see $log" }
   $total += [int]$counts['Total tests']; $failed += [int]$counts['Failed']
}

$cobertura = Join-Path $OutputFolder 'coverage.cobertura.xml'
$html = Join-Path $OutputFolder 'html'
if (Test-Path $html) { Remove-Item $html -Recurse -Force }
$mergeArgs = @('--quiet')
foreach ($cov in Get-ChildItem $runs -Filter '*.cov') { $mergeArgs += @('--input_coverage', $cov.FullName) }
$mergeArgs += @('--export_type', "cobertura:$cobertura", '--export_type', "html:$html")
$ErrorActionPreference = 'Continue'
& $occ @mergeArgs 2>&1 | Out-Null
$ErrorActionPreference = 'Stop'
if (-not (Test-Path $cobertura)) { throw "OpenCppCoverage didn't write $cobertura; see $log" }

# line hits by full path (Cobertura file names have no drive letter)
$drive = Split-Path $wbfl -Qualifier
$hits = @{}
[xml]$xml = Get-Content -LiteralPath $cobertura -Raw
foreach ($class in $xml.SelectNodes('//class'))
{
   $file = "$drive\$($class.filename)"
   if (-not $hits.ContainsKey($file)) { $hits[$file] = @{} }
   foreach ($line in $class.SelectNodes('lines/line'))
   {
      $n = [int]$line.number; $h = [int]$line.hits
      if (-not $hits[$file].ContainsKey($n) -or $hits[$file][$n] -lt $h) { $hits[$file][$n] = $h }
   }
}

# whether a line that no test runs is excluded: it ends with a "// coverage: <reason>" comment, or it is a lone
# closing brace right after an excluded line (the compiler places a switch's or function's end there)
$sources = @{}
function Get-Exclusion([string]$file, [int]$n)
{
   if (-not $sources.ContainsKey($file)) { $sources[$file] = if (Test-Path -LiteralPath $file) { [IO.File]::ReadAllLines($file) } else { @() } }
   $text = $sources[$file]
   if ($n -lt 1 -or $text.Count -lt $n) { return $null }
   if ($text[$n - 1] -match '//\s*coverage:\s*(.+)$') { return $Matches[1].Trim() }
   if ($text[$n - 1] -match '^\s*\};?\s*$' -and $hits[$file].ContainsKey($n - 1) -and $hits[$file][$n - 1] -eq 0)
   {
      $reason = Get-Exclusion $file ($n - 1)
      if ($reason) { return "the end of an excluded block ($reason)" }
   }
   return $null
}

# coverage by file, for the libraries asked for
# a file is reported if its path starts with <Library>\ or Include\<Library> (the folder and the headers beside it)
if ($Library.Count) { $prefixes = @(foreach ($lib in $Library) { "$wbfl\$lib\"; "$wbfl\Include\$lib" }) }
else { $prefixes = @("$wbfl\") }
Write-Output ''
Write-Output 'Line coverage (lines run / lines):'
$sumRun = 0; $sumAll = 0; $sumExcluded = 0
foreach ($file in ($hits.Keys | Sort-Object))
{
   $match = $false
   foreach ($p in $prefixes) { if ($file.StartsWith($p, [StringComparison]::OrdinalIgnoreCase)) { $match = $true } }
   if (-not $match) { continue }
   $run = 0; $excludedLines = 0
   foreach ($n in $hits[$file].Keys)
   {
      if ($hits[$file][$n] -gt 0) { $run++ }
      elseif (Get-Exclusion $file $n) { $excludedLines++ }
   }
   $all = $hits[$file].Count - $excludedLines
   $sumRun += $run; $sumAll += $all; $sumExcluded += $excludedLines
   if ($run -lt $all) { Write-Output ("  {0,5}/{1,-5} {2}" -f $run, $all, $file.Substring($wbfl.Length + 1)) }
}
$percent = if ($sumAll) { 100.0 * $sumRun / $sumAll } else { 100.0 }
Write-Output ("  Total: {0}/{1} lines ({2:N1}%), not counting {3} excluded with a reason; files not listed are fully covered" -f $sumRun, $sumAll, $percent, $sumExcluded)

# changed lines that no test runs
$changed = Get-ChangedLines $folders
$notRun = 0; $excluded = 0
Write-Output ''
Write-Output "Changed lines (since $Base) that no test runs:"
foreach ($file in ($changed.Keys | Sort-Object))
{
   if (-not $hits.ContainsKey($file)) { continue }
   foreach ($n in ($changed[$file] | Sort-Object))
   {
      if (-not $hits[$file].ContainsKey($n) -or $hits[$file][$n] -gt 0) { continue }
      $reason = Get-Exclusion $file $n
      if ($reason)
      {
         Write-Output "$file($n): message: excluded from coverage: $reason"
         $excluded++
      }
      else
      {
         Write-Output "$file($n): warning: changed line not run by any test"
         $notRun++
      }
   }
}
if ($notRun -eq 0) { Write-Output "  none$(if ($excluded) { " ($excluded excluded with a reason)" })" }

Write-Output ''
Write-Output "Tests: $total run, $failed failed ($(@($dlls).Count) test DLLs). Report: $(Join-Path $html 'index.html')"
if ($failed -or $broken) { Write-Output "Some tests failed; the full log is $log"; exit 1 }
if ($notRun) { Write-Output "$notRun changed line(s) aren't run by any test."; exit 1 }
Write-Output 'Coverage: every changed line runs.'

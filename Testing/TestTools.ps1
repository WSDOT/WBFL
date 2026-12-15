# Shared by the scripts in this folder (dot-sourced): finding Visual Studio and reading the test results.

# The Visual Studio installation with the C++ tools and ATL (vswhere -latest alone can find Build Tools without ATL)
function Get-VisualStudio
{
   $vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
   $vs = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.ATL -property installationPath
   if (-not $vs) { throw 'No Visual Studio installation with the C++ ATL component was found' }
   $tools = Get-ChildItem (Join-Path $vs 'VC\Tools\MSVC') -Directory | Sort-Object Name | Select-Object -Last 1
   [pscustomobject]@{
      Path    = $vs
      MSBuild = Join-Path $vs 'MSBuild\Current\Bin\MSBuild.exe'
      VSTest  = Join-Path $vs 'Common7\IDE\CommonExtensions\Microsoft\TestWindow\vstest.console.exe'
      ToolBin = Join-Path $tools.FullName 'bin\Hostx64\x64'
   }
}

# The unit test DLLs of WBFL.sln in a build folder. Other repositories' test DLLs can build into the same folder
# (BSDev StrutTie's does), so the list comes from the solution, not from the folder.
function Get-WBFLTestDlls([string]$RepoRoot, [string]$Folder)
{
   $sln = [System.IO.File]::ReadAllText((Join-Path $RepoRoot 'WBFL.sln'))
   $names = [regex]::Matches($sln, '"([^"\\]+UnitTests)\.vcxproj"|\\([^"\\]+UnitTests)\.vcxproj"') | ForEach-Object { if ($_.Groups[1].Success) { $_.Groups[1].Value } else { $_.Groups[2].Value } } | Sort-Object -Unique
   foreach ($name in $names)
   {
      $dll = Join-Path $Folder "$name.dll"
      if (Test-Path $dll) { $dll } else { Write-Warning "$name.dll isn't in $Folder" }
   }
}

# Runs the test DLLs one after another, each with its own vstest.console run and so in its own process, and writes
# the failed tests and a summary. Returns 0 if every test passed (the lines go to the host, not the output).
# One process per DLL keeps each leak report to one library. Not in parallel: the COM test DLLs (COGO, Geometry,
# RCCapacity) register the COM classes they use in HKEY_CURRENT_USER when they start and remove them when they
# finish, so one that finishes first would remove classes another still uses.
function Invoke-UnitTests([string[]]$Dlls, [string]$ResultsDirectory, [string[]]$Filters, [string]$LogFile)
{
   $vs = Get-VisualStudio
   if (Test-Path $LogFile) { Remove-Item $LogFile }
   $total = 0; $passed = 0; $failed = 0; $broken = @()
   foreach ($dll in $Dlls)
   {
      $name = Split-Path $dll -Leaf
      $testArgs = @($dll, '/logger:trx', "/ResultsDirectory:$ResultsDirectory")
      if ($Filters) { $testArgs += "/TestCaseFilter:$([string]::Join('&', $Filters))" }
      # tests write debug assertion messages to stderr; under 'Stop' PowerShell 5.1 would end the script on them
      $ErrorActionPreference = 'Continue'
      $lines = @(& $vs.VSTest @testArgs 2>&1 | ForEach-Object { "$_" })
      $exit = $LASTEXITCODE
      $ErrorActionPreference = 'Stop'
      Add-Content -Path $LogFile -Value (@("===== $name") + $lines)
      $counts = @{}
      foreach ($line in $lines)
      {
         if ($line -match '^\s*(Total tests|Passed|Failed):\s*(\d+)') { $counts[$Matches[1]] = [int]$Matches[2] }
         elseif ($line -match '^\s*Failed ') { Out-Host -InputObject "$name : $($line.Trim())" }
      }
      $total += [int]$counts['Total tests']; $passed += [int]$counts['Passed']; $failed += [int]$counts['Failed']
      if ($exit -ne 0 -and -not $counts['Failed']) { $broken += $name; Out-Host -InputObject "$name : the test run failed (exit code $exit); see $LogFile" }
   }
   Out-Host -InputObject "Total tests: $total  Passed: $passed  Failed: $failed  ($(@($Dlls).Count) test DLLs)"
   if ($failed -ne 0 -or $broken) { return 1 }
   return 0
}

# Reads the leak reports (<test DLL>.leaks.txt, see System/LeakReport.h) in a folder. Writes a line for each test DLL
# that leaked, in the form "file(1): error: ...", which Visual Studio's Output window opens on a double-click.
# Returns the number of test DLLs that leaked; the lines go to the host, not the output.
function Write-LeakReports([string]$Folder)
{
   $leaked = 0
   foreach ($file in Get-ChildItem $Folder -Filter '*.leaks.txt' | Sort-Object Name)
   {
      $lines = [System.IO.File]::ReadAllLines($file.FullName)
      if ($lines -contains 'Detected memory leaks!')
      {
         $blocks = @($lines | Where-Object { $_ -match '^\{\d+\} (normal|client) block' })
         $bytes = 0
         foreach ($b in $blocks) { if ($b -match '(\d+) bytes long') { $bytes += [int64]$Matches[1] } }
         Out-Host -InputObject "$($file.FullName)(1): error: $($file.Name -replace '\.leaks\.txt$', '.dll') leaked $($blocks.Count) block(s), $bytes bytes"
         $leaked++
      }
      elseif ($lines | Where-Object { $_ -like 'This test DLL shared its process*' })
      {
         Out-Host -InputObject "$($file.FullName)(1): warning: shared a test process; its leaks are in another DLL's report"
      }
   }
   return $leaked
}

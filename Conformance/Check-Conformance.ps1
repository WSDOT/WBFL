<#
.SYNOPSIS
Checks C++ sources against the WBFL error-handling standard (devdocs "Error Handling.md").

.DESCRIPTION
Reports code that breaks the standard's mechanical rules. Existing violations are listed in a baseline
file, so only new ones fail: the build runs this script on each project's sources and fails on a
violation that isn't in the baseline.

A line whose comment contains "conformance: <reason>" is a deliberate exception and isn't reported.
A file containing "// conformance-file: boundary" may use catch(...).

Rules:
  TypedPrecondition    PRECONDITION that should be PRECONDITION_INDEX, _NOT_NULL or _RANGE
  TernaryPrecondition  PRECONDITION containing ?: (only part of it is captured)
  StdThrow             throw std::... (WBFL throws its own exceptions)
  RawAssert            assert, ASSERT, ATLASSERT, _ASSERT, _ASSERTE (use PRECONDITION or CHECK)
  RethrowCopy          throw e; of the caught exception (use throw;)
  PointerException     throw new, or catch by pointer other than MFC's CException*
  CatchAll             catch(...) outside a file marked as a boundary
  NoexceptPrecondition PRECONDITION inside a noexcept function
  WhatAsAnsi           what() converted as ANSI text (it is UTF-8)

.PARAMETER Files
The files to check (the build passes the project's sources and headers).

.PARAMETER Root
The repository root. Paths in the baseline are relative to it. Default %ARPDIR%\WBFL.

.PARAMETER Baseline
The baseline file. Defaults to Conformance\Baseline.txt under Root.

.PARAMETER UpdateBaseline
Checks every .cpp and .h file in the repository (git ls-files) and rewrites the baseline with what it finds.

.PARAMETER Report
Checks every .cpp and .h file in the repository and lists every violation, baseline or not, without failing.

.EXAMPLE
powershell -NoProfile -ExecutionPolicy Bypass -File %ARPDIR%\WBFL\Conformance\Check-Conformance.ps1 -UpdateBaseline
#>
param(
   [string[]]$Files = @(),
   [string]$FileList = '',
   [string]$Root = '',
   [string]$Baseline = '',
   [switch]$UpdateBaseline,
   [switch]$Report
)

$ErrorActionPreference = 'Stop'
if ($Root -eq '') { if (-not $env:ARPDIR) { throw 'ARPDIR is not set; pass -Root' }; $Root = Join-Path $env:ARPDIR 'WBFL' }
$Root = [System.IO.Path]::GetFullPath($Root).TrimEnd('\')
if ($Baseline -eq '') { $Baseline = Join-Path $Root 'Conformance\Baseline.txt' }

# --- the rules ---------------------------------------------------------------------------------------

$rxSuppress = [regex]'//.*\bconformance:'
$rxPrecondition = [regex]'\bPRECONDITION\s*\((.*)\)\s*;'
$rxAnyPrecondition = [regex]'\bPRECONDITION\w*\s*\('
$rxIndexCompare = [regex]'<\s*[\w\.\->:\(\)\[\]]*\b(size|Count|GetCount\w*|length|Length|GetSize)\s*\(\s*\)\s*$'
$rxNullCompare = [regex]'(!=\s*(nullptr|NULL)\s*$)|(^\s*(nullptr|NULL)\s*!=)'
$rxHungarianPointer = [regex]'^\s*(m_)?p[A-Z]\w*\s*$'
$rxRange = [regex]'^\(.*<=?.*(&&).*<=?.*\)$'
$rxTernary = [regex]'\?[^:]*:'
$rxStdThrow = [regex]'\bthrow\s+std::'
$rxRawAssert = [regex]'(?<![\w:])(assert|ASSERT|ATLASSERT|_ASSERT|_ASSERTE)\s*\('
$rxThrowNew = [regex]'\bthrow\s+new\b'
$rxCatchPointer = [regex]'\bcatch\s*\(\s*(const\s+)?([\w:]+)\s*\*'
$rxCatchAll = [regex]'\bcatch\s*\(\s*\.\.\.\s*\)'
$rxCatchVar = [regex]'\bcatch\s*\([^)]*?[\s&\*](\w+)\s*\)'
$rxThrowName = [regex]'\bthrow\s+(\w+)\s*;'
$rxNoexcept = [regex]'\bnoexcept\b(?!\s*\(\s*false\s*\))'
$rxWhatAnsi = [regex]'\b(CString|CStringW|CA2T|A2T|CA2W|A2W|CA2CT|A2CT)\s*\([^;]*\.what\s*\(\s*\)'
$rxBoundaryFile = [regex]'//\s*conformance-file:\s*boundary'

function Remove-CommentsAndStrings([string]$line)
{
   # strings and character literals become empty, then a // comment is dropped
   $s = [regex]::Replace($line, '"(\\.|[^"\\])*"', '""')
   $s = [regex]::Replace($s, "'(\\.|[^'\\])+'", "''")
   $i = $s.IndexOf('//')
   if ($i -ge 0) { $s = $s.Substring(0, $i) }
   return $s
}

function Get-Violations([string]$path)
{
   $violations = New-Object System.Collections.Generic.List[object]
   $lines = [System.IO.File]::ReadAllLines($path)
   $text = [string]::Join("`n", $lines)
   $isBoundary = $rxBoundaryFile.IsMatch($text)

   $inBlockComment = $false
   $catchVar = $null
   $catchDepth = -1
   $noexceptDepth = -1     # brace depth at which a noexcept function body ends; -1 when not in one
   $pendingNoexcept = $false
   $depth = 0

   for ($n = 0; $n -lt $lines.Length; $n++)
   {
      $raw = $lines[$n]
      $line = $raw

      # block comments
      if ($inBlockComment)
      {
         $end = $line.IndexOf('*/')
         if ($end -lt 0) { continue }
         $line = $line.Substring($end + 2)
         $inBlockComment = $false
      }
      while (($start = $line.IndexOf('/*')) -ge 0)
      {
         $end = $line.IndexOf('*/', $start + 2)
         if ($end -lt 0) { $line = $line.Substring(0, $start); $inBlockComment = $true; break }
         $line = $line.Substring(0, $start) + ' ' + $line.Substring($end + 2)
      }

      $code = Remove-CommentsAndStrings $line
      $suppressed = $rxSuppress.IsMatch($raw)
      $found = New-Object System.Collections.Generic.List[string]

      if ($code.TrimStart().StartsWith('#define')) { continue } # macro definitions are the standard's own

      # --- preconditions
      $m = $rxPrecondition.Match($code)
      if ($m.Success)
      {
         $cond = $m.Groups[1].Value.Trim()
         if ($rxIndexCompare.IsMatch($cond)) { $found.Add('TypedPrecondition: an index check; use PRECONDITION_INDEX(i, count)') }
         elseif ($rxNullCompare.IsMatch($cond) -or $rxHungarianPointer.IsMatch($cond)) { $found.Add('TypedPrecondition: a null check; use PRECONDITION_NOT_NULL(p)') }
         elseif ($rxRange.IsMatch($cond)) { $found.Add('TypedPrecondition: a range check; use PRECONDITION_RANGE(v, lo, hi)') }
      }
      $m = $rxAnyPrecondition.Match($code)
      if ($m.Success -and $rxTernary.IsMatch($code.Substring($m.Index)))
      {
         $found.Add('TernaryPrecondition: only part of a ?: condition is captured; split it')
      }
      if ($m.Success -and $noexceptDepth -ge 0)
      {
         $found.Add('NoexceptPrecondition: a precondition in a noexcept function terminates the program')
      }

      # --- throwing and catching
      if ($rxStdThrow.IsMatch($code)) { $found.Add('StdThrow: throw a WBFL exception, not a std:: one') }
      if ($rxRawAssert.IsMatch($code)) { $found.Add('RawAssert: use PRECONDITION or CHECK') }
      if ($rxThrowNew.IsMatch($code)) { $found.Add('PointerException: throw by value') }
      $m = $rxCatchPointer.Match($code)
      if ($m.Success -and $m.Groups[2].Value -notmatch '^C\w*Exception$') { $found.Add('PointerException: catch by reference') }
      if ($rxCatchAll.IsMatch($code) -and -not $isBoundary) { $found.Add('CatchAll: catch(...) only at boundaries and in guards') }

      $m = $rxCatchVar.Match($code)
      if ($m.Success -and -not $rxCatchAll.IsMatch($code)) { $catchVar = $m.Groups[1].Value; $catchDepth = $depth }
      $m = $rxThrowName.Match($code)
      if ($m.Success -and $catchVar -and $m.Groups[1].Value -eq $catchVar) { $found.Add('RethrowCopy: rethrow with throw; (throw ' + $catchVar + '; slices and copies)') }

      if ($rxWhatAnsi.IsMatch($code)) { $found.Add('WhatAsAnsi: what() is UTF-8; use GetErrorMessage() or XBase::DescribeException') }

      # --- track noexcept function bodies by brace depth
      if ($rxNoexcept.IsMatch($code) -and $noexceptDepth -lt 0 -and $code -notmatch ';\s*$') { $pendingNoexcept = $true }
      $opens = $code.Length - $code.Replace('{', '').Length
      $closes = $code.Length - $code.Replace('}', '').Length
      if ($opens -gt 0 -and $pendingNoexcept) { $noexceptDepth = $depth; $pendingNoexcept = $false }
      $depth += $opens - $closes
      if ($noexceptDepth -ge 0 -and $depth -le $noexceptDepth -and $closes -gt 0) { $noexceptDepth = -1 }
      if ($catchVar -and $depth -le $catchDepth -and $closes -gt 0) { $catchVar = $null } # the catch block ended
      if ($pendingNoexcept -and $code -match ';\s*$') { $pendingNoexcept = $false } # a declaration, not a definition

      if (-not $suppressed)
      {
         foreach ($f in $found)
         {
            $violations.Add([pscustomobject]@{ Line = $n + 1; Rule = $f.Substring(0, $f.IndexOf(':')); Message = $f; Text = $raw.Trim() })
         }
      }
   }
   return $violations
}

function Get-RelativePath([string]$path)
{
   $full = [System.IO.Path]::GetFullPath($path)
   if ($full.StartsWith($Root + '\', [System.StringComparison]::OrdinalIgnoreCase)) { return $full.Substring($Root.Length + 1) }
   return $null # outside the repository: not checked
}

function Get-Key([string]$relative, $v) { return ($relative.ToLowerInvariant() + '|' + $v.Rule + '|' + ($v.Text -replace '\s+', ' ')) }

function Get-RepositoryFiles
{
   $list = & git -c safe.directory=* -C $Root ls-files -- '*.cpp' '*.h' ':!Depreciated' ':!Examples' 2>$null
   return $list | ForEach-Object { Join-Path $Root ($_ -replace '/', '\') }
}

# --- modes ---------------------------------------------------------------------------------------------

if ($UpdateBaseline -or $Report)
{
   $all = @{}
   $total = 0
   foreach ($file in Get-RepositoryFiles)
   {
      if (-not (Test-Path $file)) { continue }
      $relative = Get-RelativePath $file
      foreach ($v in Get-Violations $file)
      {
         $total++
         if ($Report) { Write-Output ("{0}({1}): {2}" -f $relative, $v.Line, $v.Message) }
         $key = Get-Key $relative $v
         if ($all.ContainsKey($key)) { $all[$key]++ } else { $all[$key] = 1 }
      }
   }
   if ($UpdateBaseline)
   {
      $out = New-Object System.Collections.Generic.List[string]
      $out.Add('# Conformance baseline: existing violations of the error-handling standard, which the build doesn''t report.')
      $out.Add('# Written by Check-Conformance.ps1 -UpdateBaseline. Each line: count|path|rule|code. Remove lines as the code is fixed.')
      foreach ($key in ($all.Keys | Sort-Object)) { $out.Add(('{0}|{1}' -f $all[$key], $key)) }
      [System.IO.File]::WriteAllLines($Baseline, $out, (New-Object System.Text.UTF8Encoding($false)))
      Write-Output ("Baseline written: {0} violations in {1} entries" -f $total, $all.Count)
   }
   exit 0
}

# build mode: check the given files against the baseline
if ($FileList -ne '' -and (Test-Path $FileList)) { $Files += [System.IO.File]::ReadAllLines($FileList) }
$known = @{}
if (Test-Path $Baseline)
{
   foreach ($entry in [System.IO.File]::ReadAllLines($Baseline))
   {
      if ($entry.StartsWith('#') -or $entry.Trim() -eq '') { continue }
      $bar = $entry.IndexOf('|')
      $known[$entry.Substring($bar + 1)] = [int]$entry.Substring(0, $bar)
   }
}

$errors = 0
$seen = @{}
foreach ($file in ($Files | Where-Object { $_ -match '\.(cpp|h)$' } | Sort-Object -Unique))
{
   if (-not (Test-Path $file)) { continue }
   $relative = Get-RelativePath $file
   if ($null -eq $relative -or $seen.ContainsKey($relative.ToLowerInvariant())) { continue }
   $seen[$relative.ToLowerInvariant()] = $true
   $used = @{}
   foreach ($v in Get-Violations $file)
   {
      $key = Get-Key $relative $v
      $used[$key] = 1 + $(if ($used.ContainsKey($key)) { $used[$key] } else { 0 })
      $allowed = $(if ($known.ContainsKey($key)) { $known[$key] } else { 0 })
      if ($used[$key] -gt $allowed)
      {
         # MSBuild and Visual Studio show this format in the error list
         Write-Output ("{0}({1}): error CONFORMANCE: {2} [see WBFL devdocs, Error Handling; end the line with // conformance: <reason> if it's deliberate]" -f [System.IO.Path]::GetFullPath($file), $v.Line, $v.Message)
         $errors++
      }
   }
}
if ($errors -gt 0) { exit 1 }
exit 0

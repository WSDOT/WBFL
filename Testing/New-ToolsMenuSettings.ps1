<#
.SYNOPSIS
Writes a Visual Studio settings file that adds the WBFL test scripts to the Tools menu.

.DESCRIPTION
Importing a .vssettings file replaces the whole External Tools list, so this script starts from the list this
computer's Visual Studio already has (its CurrentSettings.vssettings), adds "WBFL Unit Tests and Leak Check",
"WBFL Unit Tests under ASan" and "WBFL Unit Test Coverage" if they aren't there, and writes the result. Import it with Tools > Import and
Export Settings > Import selected environment settings, with only External Tools ticked.
See devdocs "Testing.md", "Adding them to the Tools menu".

.PARAMETER Path
The settings file to write. Default: "WBFL Test Tools.vssettings" on the Desktop.

.PARAMETER Version
Visual Studio's major version. Default: 18.
#>
param(
   [string]$Path = (Join-Path ([Environment]::GetFolderPath('Desktop')) 'WBFL Test Tools.vssettings'),
   [int]$Version = 18
)

$ErrorActionPreference = 'Stop'

$current = Get-ChildItem (Join-Path $env:LOCALAPPDATA "Microsoft\VisualStudio\$Version.0_*\Settings\CurrentSettings.vssettings") -ErrorAction SilentlyContinue |
   Sort-Object LastWriteTime -Descending | Select-Object -First 1
if (-not $current) { throw "No settings found for Visual Studio $Version. Start it once, then run this again." }

[xml]$settings = Get-Content -LiteralPath $current.FullName -Raw -Encoding UTF8
$category = $settings.SelectSingleNode("//Category[@name='Environment_ExternalTools']")
if (-not $category) { throw "$($current.FullName) has no External Tools." }
$tools = $category.SelectSingleNode('ExternalTools')
if (-not $tools) { $tools = $category.AppendChild($settings.CreateElement('ExternalTools')) }

$indexes = @($tools.SelectNodes('UserCreatedTool/Index') | ForEach-Object { [int]$_.InnerText })
$next = if ($indexes.Count) { ($indexes | Measure-Object -Maximum).Maximum + 1 } else { 0 }

$added = 0
# Coverage asks for its arguments (e.g. -Library Math); Visual Studio appends them to the command
foreach ($entry in @(@{ Title = 'WBFL Unit Tests and Leak Check'; Script = 'Run-UnitTests.ps1'; Prompt = 'false' },
                     @{ Title = 'WBFL Unit Tests under ASan'; Script = 'Run-ASanUnitTests.ps1'; Prompt = 'false' },
                     @{ Title = 'WBFL Unit Test Coverage'; Script = 'Run-Coverage.ps1'; Prompt = 'true' }))
{
   if ($tools.SelectSingleNode("UserCreatedTool[Title='$($entry.Title)']")) { continue }

   $values = [ordered]@{
      Arguments          = "-NoProfile -ExecutionPolicy Bypass -Command `"& (Join-Path `$env:ARPDIR 'WBFL\Testing\$($entry.Script)')`""
      CloseOnExit        = 'true'
      Command            = '%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe'
      Index              = "$next"
      InitialDirectory   = ''
      IsGUIapp           = 'false'
      NameID             = '0'
      Package            = '{00000000-0000-0000-0000-000000000000}'
      PromptForArguments = $entry.Prompt
      SaveAllDocs        = 'true'
      Title              = $entry.Title
      Unicode            = 'false'
      UseOutputWindow    = 'true'
      UseTaskList        = 'false'
   }
   $tool = $settings.CreateElement('UserCreatedTool')
   foreach ($name in $values.Keys)
   {
      $element = $settings.CreateElement($name)
      $element.InnerText = $values[$name]
      [void]$tool.AppendChild($element)
   }
   [void]$tools.AppendChild($tool)
   $next++
   $added++
}

# The file to import holds only the External Tools list, inside its group as Visual Studio writes it
# (the import wizard lists nothing to import without the group)
[xml]$out = '<UserSettings><ApplicationIdentity version="' + "$Version.0" + '"/><ToolsOptions/>' +
   '<Category name="Environment_Group" RegisteredName="Environment_Group"/></UserSettings>'
[void]$out.DocumentElement.LastChild.AppendChild($out.ImportNode($category, $true))
$out.Save($Path)

$titles = @($tools.SelectNodes('UserCreatedTool/Title') | ForEach-Object { $_.InnerText })
Write-Host "Wrote $Path ($added added; the list has $($titles.Count) tools: $($titles -join ', '))."
if ($added -eq 0) { Write-Host 'All the WBFL tools are already on the Tools menu; there is nothing to import.' }

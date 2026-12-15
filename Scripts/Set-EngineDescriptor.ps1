<#
.SYNOPSIS
  Copies the DazToUnreal.uplugin template for one Unreal Engine version over the plugin's descriptor.

.DESCRIPTION
  DazToUnreal.Build.cs links modules from some engine plugins directly. Those plugin references must be
  non-optional for the engine being built, and the set differs by engine version. Build.cs checks the
  descriptor and fails the build on a mismatch. It never edits the descriptor. Run this script before
  building or packaging for a different engine version.

  Templates live in UnrealPlugin/Descriptors/ (outside the plugin folder, so they are not packaged):
    DazToUnreal.UE5_0.uplugin.json  UE 5.0 - 5.3
    DazToUnreal.UE5_4.uplugin.json  UE 5.4 - 5.7  (MLDeformerFramework, NeuralMorphModel required)
    DazToUnreal.UE5_8.uplugin.json  UE 5.8+       (also MetaHumanCharacter, Mutable, HairStrands required)
  The script also sets "EngineVersion" to "<Major>.<Minor>.0". It changes nothing else.

  The descriptor is REPLACED, not merged. Edits to it belong in the templates. If the current descriptor
  matches none of the templates (EngineVersion aside), the script refuses, because writing would discard
  those edits. -Force writes anyway.

  Under Perforce the descriptor is read-only until it is opened. The script refuses to write a read-only
  file, so p4 edit it first. The script never clears the read-only bit. -WhatIf works on an unopened file.

.EXAMPLE
  pwsh -File Scripts/Set-EngineDescriptor.ps1 -EngineVersion 5.7
.EXAMPLE
  pwsh -File Scripts/Set-EngineDescriptor.ps1 -EngineVersion 5.8 -WhatIf
#>
[CmdletBinding(SupportsShouldProcess)]
param(
    [Parameter(Mandatory)]
    [ValidatePattern('^\d+\.\d+$')]
    [string]$EngineVersion,

    # Write even when the current descriptor matches no template (its local edits are lost).
    [switch]$Force
)

$ErrorActionPreference = 'Stop'

$Major, $Minor = $EngineVersion.Split('.') | ForEach-Object { [int]$_ }
if ($Major -ne 5) { throw "No descriptor template for UE $EngineVersion (templates cover UE 5.x)." }
$TemplateName = if ($Minor -ge 8) { 'UE5_8' } elseif ($Minor -ge 4) { 'UE5_4' } else { 'UE5_0' }

$RepoRoot = Split-Path -Parent $PSScriptRoot
$TemplateDir = Join-Path $RepoRoot 'UnrealPlugin/Descriptors'
$TemplatePath = Join-Path $TemplateDir "DazToUnreal.$TemplateName.uplugin.json"
$TargetPath = Join-Path $RepoRoot 'UnrealPlugin/DazToUnreal/DazToUnreal.uplugin'

$Utf8NoBom = [System.Text.UTF8Encoding]::new($false)
$Text = [System.IO.File]::ReadAllText($TemplatePath, $Utf8NoBom)
$null = $Text | ConvertFrom-Json   # fail before writing if the template is not valid JSON

$VersionLine = [regex]'"EngineVersion":\s*"[^"]*"'
if ($VersionLine.Matches($Text).Count -ne 1) { throw "$TemplatePath must contain exactly one EngineVersion field." }
$Text = $VersionLine.Replace($Text, "`"EngineVersion`": `"$Major.$Minor.0`"")

$Current = [System.IO.File]::ReadAllText($TargetPath, $Utf8NoBom)
if ($Current -ceq $Text) {
    Write-Host "DazToUnreal.uplugin already matches template $TemplateName for UE $EngineVersion. Nothing written."
    return
}

# Refuse to discard local edits: the current descriptor must equal SOME template, EngineVersion aside.
$Blank = '"EngineVersion": ""'
$CurrentBlank = $VersionLine.Replace($Current, $Blank)
$Known = Get-ChildItem -LiteralPath $TemplateDir -Filter 'DazToUnreal.UE5_*.uplugin.json' | Where-Object {
    $VersionLine.Replace([System.IO.File]::ReadAllText($_.FullName, $Utf8NoBom), $Blank) -ceq $CurrentBlank
}
if (-not $Known -and -not $Force) {
    throw "$TargetPath matches none of the templates in $TemplateDir, so it has local edits that applying $TemplateName would discard. Put those edits in the templates, or re-run with -Force to discard them."
}

if ($PSCmdlet.ShouldProcess($TargetPath, "Apply template $TemplateName (UE $EngineVersion)")) {
    if ((Get-Item -LiteralPath $TargetPath).IsReadOnly) {
        throw "$TargetPath is read-only (Perforce). Run 'p4 edit' on it first, then re-run this script."
    }
    [System.IO.File]::WriteAllText($TargetPath, $Text, $Utf8NoBom)
    Write-Host "Applied $TemplateName to $TargetPath (EngineVersion $Major.$Minor.0)."
}

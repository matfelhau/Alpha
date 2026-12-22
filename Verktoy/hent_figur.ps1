# Kopierer Unreals egen mannequin fra den lokale installasjonen til Content/Characters.
# Mappen er ignorert av git: filene tilhoerer Epic og skal ikke lastes opp.
param([string]$Unreal = 'C:\Users\mathi\Epic Games\UE_5.9')
$ErrorActionPreference = 'Stop'
$fra = Join-Path $Unreal 'Templates\TemplateResources\High\Characters\Content\Mannequins'
$til = Join-Path (Split-Path $PSScriptRoot) 'Content\Characters\Mannequins'
if (-not (Test-Path -LiteralPath $fra)) { throw "Fant ikke $fra" }
foreach ($del in 'Meshes', 'Materials', 'Textures', 'Rigs', 'Anims\Unarmed', 'Anims\Death') {
	$mal = Join-Path $til $del
	New-Item -ItemType Directory -Force $mal | Out-Null
	Copy-Item -Path (Join-Path $fra "$del\*") -Destination $mal -Recurse -Force
}
"Kopiert til $til"

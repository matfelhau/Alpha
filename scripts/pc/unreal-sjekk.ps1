<#
Bygger spillet, kjører testene og setter resultatet på commiten i GitHub som «Unreal (PC)».
GitHub har ikke Unreal, så dette må kjøres på PC-en for hver PR som endrer spillet. Se docs/COLLAB.md.

  powershell -ExecutionPolicy Bypass -File scripts\pc\unreal-sjekk.ps1
  powershell -ExecutionPolicy Bypass -File scripts\pc\unreal-sjekk.ps1 -IkkeMeld      # bare lokalt
  powershell -ExecutionPolicy Bypass -File scripts\pc\unreal-sjekk.ps1 -IkkeMeld -Tester Hordespill.Horde.

Unreal finnes med -Unreal, miljøvariabelen UE_ROOT eller standardmappen til Epic Games Launcher.
Kjør aldri skriptet på en PR fra noen andres kopi av repoet: det bygger og kjører koden i PR-en.
#>
param(
    [string]$Unreal = $env:UE_ROOT,
    [string]$Tester = 'Hordespill.',
    [switch]$IkkeMeld
)
$ErrorActionPreference = 'Stop'

# «Unreal (PC)» betyr at alle testene er kjørt, så et utvalg kan aldri melde resultatet.
if ($Tester -ne 'Hordespill.' -and -not $IkkeMeld) { throw 'Et utvalg av testene kan bare kjøres med -IkkeMeld.' }

$rot = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
$prosjekt = Join-Path $rot 'Hordespill.uproject'
$versjon = (Get-Content $prosjekt -Raw | ConvertFrom-Json).EngineAssociation

if (-not $Unreal) {
    $Unreal = @("$env:USERPROFILE\Epic Games\UE_$versjon", "$env:ProgramFiles\Epic Games\UE_$versjon") |
        Where-Object { Test-Path $_ } | Select-Object -First 1
}
if (-not $Unreal -or -not (Test-Path "$Unreal\Engine\Build\BatchFiles\Build.bat")) {
    throw "Fant ikke Unreal $versjon. Sett UE_ROOT til mappen som inneholder Engine."
}

$sha = git -C $rot rev-parse HEAD
if ($LASTEXITCODE -ne 0) { throw 'Dette er ikke et git-repo.' }

if (-not $IkkeMeld) {
    # Resultatet gjelder en bestemt commit, så den må være akkurat det som testes.
    if (git -C $rot status --porcelain) { throw 'Det ligger endringer som ikke er commitet. Commit dem, eller bruk -IkkeMeld.' }
    if (-not (Get-Command gh -ErrorAction SilentlyContinue)) { throw 'GitHub CLI (gh) mangler. Installer med: winget install GitHub.cli, og logg inn med: gh auth login' }
    Push-Location $rot
    try { $repo = gh repo view --json nameWithOwner --jq .nameWithOwner } finally { Pop-Location }
    if (-not $repo) { throw 'gh fant ikke repoet. Er du logget inn? Sjekk med: gh auth status' }
}

function Meld([string]$tilstand, [string]$tekst) {
    Write-Host "Unreal (PC): $tilstand - $tekst"
    if ($IkkeMeld) { return }
    gh api "repos/$repo/statuses/$sha" -f "state=$tilstand" -f 'context=Unreal (PC)' -f "description=$tekst" --silent
    if ($LASTEXITCODE -ne 0) { throw "Kunne ikke sette status på $sha. Ved HTTP 403 mangler gh-nøkkelen skrivetilgang til «Commit statuses». Ellers: sjekk at commiten er pushet." }
}

Meld 'pending' 'Bygger og tester på PC-en'
$ferdig = $false
try {
    # Uten -NoHotReloadFromIDE nekter Unreal å bygge mens spillet eller editoren er åpen (Live Coding).
    & "$Unreal\Engine\Build\BatchFiles\Build.bat" HordespillEditor Win64 Development "-Project=$prosjekt" -WaitMutex -NoHotReloadFromIDE | Out-Host
    if ($LASTEXITCODE -ne 0) {
        Meld 'failure' 'Bygget feilet'; $ferdig = $true
        exit 1
    }

    $logg = Join-Path $rot 'Saved\Logs\unreal-sjekk.log'
    foreach ($forsok in 1, 2) {
        if (Test-Path $logg) { Remove-Item $logg }
        & "$Unreal\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" $prosjekt -unattended -nullrhi -nosplash -nosound -nopause `
            "-abslog=$logg" "-ExecCmds=Automation RunTests $Tester;Quit" | Out-Host
        $kode = $LASTEXITCODE

        # Testresultatene leses fra loggen, og exit-koden fanger krasj. «Error:» brukes ikke, for Unreals egne selvtester skriver slike linjer.
        $linjer = @(Get-Content $logg)
        $resultater = @($linjer | Select-String 'Test Completed\. Result=\{(\w+)\}')
        $feilet = @($resultater | Where-Object { $_.Matches[0].Groups[1].Value -ne 'Success' })
        $avsluttet = @($linjer | Select-String 'TEST COMPLETE\. EXIT CODE: 0').Count -gt 0
        $feilet | ForEach-Object { Write-Host $_.Line }

        # Unreal kan avslutte normalt uten sluttlinjen. Da prøves testene én gang til. Krasj og røde tester prøves aldri på nytt.
        if ($avsluttet -or $kode -ne 0 -or $feilet.Count -gt 0 -or $resultater.Count -eq 0) { break }
        if ($forsok -eq 1) { Write-Host 'Sluttlinjen mangler i loggen. Kjører testene én gang til.' }
    }

    if ($resultater.Count -eq 0) { $tilstand = 'failure'; $tekst = 'Bygget virker, men ingen tester ble kjørt' }
    elseif ($feilet.Count -gt 0) { $tilstand = 'failure'; $tekst = "$($feilet.Count) av $($resultater.Count) tester feilet" }
    elseif ($kode -ne 0) { $tilstand = 'failure'; $tekst = "Unreal avsluttet med feilkode $kode" }
    elseif (-not $avsluttet) { $tilstand = 'failure'; $tekst = 'Testkjøringen stoppet før den var ferdig' }
    else { $tilstand = 'success'; $tekst = "Bygget virker, $($resultater.Count) tester er grønne"; if ($forsok -eq 2) { $tekst += ' på andre forsøk' } }
    Meld $tilstand $tekst; $ferdig = $true
    if ($tilstand -ne 'success') { exit 1 }
}
finally {
    if (-not $ferdig) { Meld 'error' 'Sjekken stoppet uventet på PC-en' }
}

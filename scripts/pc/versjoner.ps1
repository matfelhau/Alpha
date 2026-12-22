<#
Tar vare på hver versjon av spillet, installerer nye og går tilbake til gamle.
Alt byttes på samme måte, så «gå tilbake» er prøvd hver gang en ny versjon legges inn.

  versjoner.ps1 meny                                            # det «Gå tilbake.bat» åpner
  versjoner.ps1 bytt -Navn v1                                   # uten spørsmål
  versjoner.ps1 lagre -Navn v3 -Kilde <mappe> -Sha <sha> -Nytt "..."
  versjoner.ps1 installer -Navn v3                              # nekter til dagens versjon har tag og full kopi
  versjoner.ps1 sjekk -Navn v2                                  # kontrollerer sjekksummene

Lageret inneholder modeller og innkjøpte pakker, og skal aldri inn i git. Saved røres ikke, så innstillingene følger med.
Skriptet sletter aldri en lagret versjon.
Prøvene ligger i versjoner.test.ps1.
#>
param(
    [Parameter(Position = 0)][ValidateSet('meny', 'bytt', 'lagre', 'installer', 'sjekk')][string]$Handling = 'meny',
    [string]$Navn, [string]$Kilde, [string]$Sha, [string]$Nytt = '',
    [string]$Rot = 'D:\Hordespill', [string]$Lager = 'D:\Hordespill-versjoner',
    # Bare for prøver: stopper midt i byttet, som ved strømbrudd.
    [int]$AvbrytEtter = -1
)
$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'
[Console]::OutputEncoding = [Text.Encoding]::UTF8
$bytte = Join-Path $Rot '.bytte'
$laas = $null
$merke = Join-Path $Rot 'installert.txt'
# Dette ligger i spillmappen, men hører ikke til en versjon.
$utenfor = '^(\.git|\.bytte.*|Saved|Intermediate|DerivedDataCache|Import|Meshy_AI_.*|installert\.txt|G. tilbake\.bat)$'

function Deler([string]$mappe) { @(Get-ChildItem -LiteralPath $mappe -Force | Where-Object { $_.Name -notmatch $utenfor } | ForEach-Object Name) }

function Filer([string]$mappe) {
    $lengde = (Resolve-Path -LiteralPath $mappe).ProviderPath.TrimEnd('\').Length + 1
    foreach ($del in Deler $mappe) {
        Get-ChildItem -LiteralPath (Join-Path $mappe $del) -Recurse -File -Force |
            ForEach-Object { $_.FullName.Substring($lengde) } |
            Where-Object { $_ -notmatch '^Plugins\\[^\\]+\\Intermediate\\' -and $_ -notmatch '\.gammel-\d+$' }
    }
}

function Summer([string]$mappe) {
    $ut = @{}
    foreach ($fil in Filer $mappe) { $ut[$fil] = (Get-FileHash -LiteralPath (Join-Path $mappe $fil) -Algorithm SHA256).Hash }
    $ut
}

function LesSummer([string]$navn) {
    $ut = @{}
    foreach ($linje in [IO.File]::ReadAllLines((Join-Path $Lager "$navn\sjekksummer.txt"))) { $ut[$linje.Substring(66)] = $linje.Substring(0, 64) }
    $ut
}

function Avvik($vil, $har) {
    @($vil.Keys | Where-Object { $har[$_] -ne $vil[$_] }) + @($har.Keys | Where-Object { -not $vil.ContainsKey($_) })
}

function Kontroller([string]$navn) {
    if (-not (Test-Path "$Lager\$navn\sjekksummer.txt")) { throw "Versjonen $navn er ikke lagret." }
    $feil = @(Avvik (LesSummer $navn) (Summer "$Lager\$navn\spill"))
    if ($feil.Count) { throw "Kopien av $navn er skadet ($($feil.Count) filer, første: $($feil[0])). Ingenting er byttet." }
}

function Kopier([string]$fra, [string]$til) {
    foreach ($fil in Filer $fra) {
        $maal = Join-Path $til $fil
        [void][IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($maal))
        [IO.File]::Copy((Join-Path $fra $fil), $maal)
    }
}

function Lagre([string]$navn, [string]$fra, [string]$sha, [string]$nytt, [string]$tag) {
    $maal = Join-Path $Lager $navn
    if (Test-Path $maal) { throw "$navn finnes alt i $Lager. En lagret versjon endres aldri." }
    # Halvferdige kopier heter noe annet, så de aldri vises som en versjon.
    $uferdig = Join-Path $Lager ("uferdig-$navn-" + (Get-Date -f 'yyyyMMdd-HHmmss'))
    Kopier $fra "$uferdig\spill"
    $har = Summer "$uferdig\spill"
    if (@(Avvik (Summer $fra) $har).Count) { throw "Kopien ble ikke lik originalen. Den ligger i $uferdig." }
    [IO.File]::WriteAllLines("$uferdig\sjekksummer.txt", [string[]]($har.Keys | Sort-Object | ForEach-Object { "$($har[$_])  $_" }))
    [IO.File]::WriteAllLines("$uferdig\versjon.txt", [string[]]@("tag=$tag", "sha=$sha", "dato=$(Get-Date -f 'yyyy-MM-dd HH:mm')", "nytt=$nytt"))
    Rename-Item -LiteralPath $uferdig $navn
}

function Info([string]$navn) {
    $ut = @{ navn = $navn }
    foreach ($linje in [IO.File]::ReadAllLines("$Lager\$navn\versjon.txt")) { $n, $v = $linje -split '=', 2; $ut[$n] = $v }
    $ut
}

function Versjoner {
    if (-not (Test-Path $Lager)) { return }
    Get-ChildItem -LiteralPath $Lager -Directory | Where-Object { $_.Name -notlike 'uferdig-*' -and (Test-Path "$($_.FullName)\sjekksummer.txt") } |
        ForEach-Object { Info $_.Name } | Sort-Object { $_.dato }, { $_.navn }
}

function Installert { if (Test-Path $merke) { ([IO.File]::ReadAllText($merke)).Trim() } }

function KrevLukket {
    $prosjekt = Join-Path $Rot 'Hordespill.uproject'
    $aapne = @(Get-CimInstance Win32_Process -Filter "Name LIKE 'UnrealEditor%'" | Where-Object { $_.CommandLine -and $_.CommandLine.Replace('/', '\').IndexOf($prosjekt, [StringComparison]::OrdinalIgnoreCase) -ge 0 })
    if ($aapne.Count) { throw 'Spillet er åpent. Lukk det og prøv igjen.' }
}

function Flytt([string]$fra, [string]$til) {
    for ($i = 0; ; ++$i) {
        try { Move-Item -LiteralPath $fra $til; return } catch { if ($i -ge 5) { throw } ; Start-Sleep -Milliseconds 400 }
    }
}

# Bare én kjøring om gangen per spillmappe. Låsen er det åpne håndtaket, ikke filen, så den slippes også når kjøringen krasjer.
function TaLaas {
    try { $script:laas = [IO.FileStream]::new("$Rot\.bytte.laas", 'OpenOrCreate', 'ReadWrite', 'None') }
    catch {
        $feil = $_.Exception
        while ($feil.InnerException) { $feil = $feil.InnerException }
        if ($feil.HResult -eq 0x80070020) { throw 'Et bytte pågår allerede. Ingenting er endret.' }
        throw $feil
    }
}

function SlippLaas {
    if (-not $script:laas) { return }
    $script:laas.Dispose()
    # Har en annen kjøring alt tatt låsen, blir filen liggende til den er ferdig.
    Remove-Item -LiteralPath "$Rot\.bytte.laas" -Force -ErrorAction SilentlyContinue
}

# Gir sluttkoden. PowerShell 5.1 gjør ellers advarsler fra git til feil.
function KjorGit {
    $ErrorActionPreference = 'Continue'
    git -C $Rot @args 2>$null | Out-Null
    $LASTEXITCODE
}

# Det som er staged, finnes bare i indeksen og er ikke med i kopiene.
function KrevIngenStaged {
    if (-not (Test-Path "$Rot\.git")) { return }
    $kode = KjorGit diff --cached --quiet
    if ($kode -eq 1) { throw "Det ligger endringer i $Rot som er lagt til i git (staged), men ikke committet. Commit dem eller ta dem ut med «git restore --staged .» først. Ingenting er byttet." }
    if ($kode) { throw "Git kunne ikke lese $Rot (kode $kode). Ingenting er byttet." }
}

# Git skal vise riktig versjon. Ingen gren flyttes, og filene røres ikke.
function SettGit([string]$sha) {
    if (-not $sha -or -not (Test-Path "$Rot\.git") -or (KjorGit cat-file -e "$sha^{commit}")) { return }
    # Indeksen byttes før HEAD. Da er den lik en av dem hvis vi ble avbrutt her, og ellers har noen lagt til noe.
    if ((KjorGit diff --cached --quiet) -and (KjorGit diff --cached --quiet $sha)) {
        throw 'Filene er byttet, men noe ble lagt til i git (staged) underveis. Commit det eller ta det ut, og kjør på nytt for å fullføre.'
    }
    if ((KjorGit read-tree $sha) -or (KjorGit update-ref --no-deref HEAD $sha)) { throw 'Filene er byttet, men git kunne ikke oppdateres. Kjør på nytt for å fullføre.' }
    [void](KjorGit update-index -q --refresh)
}

# Et bytte som ble avbrutt, tas tilbake til versjonen som lå der. Er alt flyttet, fullføres det.
function Rydd {
    if (-not (Test-Path $bytte)) { return }
    if (Test-Path "$bytte\plan.txt") {
        $plan = @([IO.File]::ReadAllLines("$bytte\plan.txt"))
        $fra = "$($plan -match '^fra ')" -replace '^fra '
        $til = "$($plan -match '^til ')" -replace '^til '
        if (Test-Path "$bytte\ferdig") {
            [IO.File]::WriteAllText($merke, $til)
            SettGit (Info $til).sha
        }
        else {
            Write-Host 'Forrige bytte ble avbrutt. Henter tilbake versjonen som lå der ...'
            foreach ($del in $plan -match '^(inn|ut) ') {
                $handling, $navn = $del -split ' ', 2
                $her = Join-Path $Rot $navn
                if ($handling -eq 'inn' -and -not (Test-Path -LiteralPath "$bytte\ny\$navn") -and (Test-Path -LiteralPath $her)) { Flytt $her "$bytte\ny\$navn" }
                if (Test-Path -LiteralPath "$bytte\gammel\$navn") { Flytt "$bytte\gammel\$navn" $her }
            }
        }
        # Noe kan være endret etter at kopien ble kontrollert. Bare det som også ligger i lageret, kan slettes.
        $rest = Summer "$bytte\gammel"
        if ($rest.Count -and (-not $fra -or @(Avvik (LesSummer $fra) $rest).Count)) {
            $vare = "$Rot\.bytte-endret-" + (Get-Date -f 'yyyyMMdd-HHmmss-fff')
            Flytt "$bytte\gammel" $vare
            Write-Host "Noe ble endret mens byttet pågikk. Filene som lå der, er tatt vare på i $vare."
        }
        Remove-Item -LiteralPath "$bytte\plan.txt"
    }
    # Bare kopier nå: alt som er igjen her, ligger også i lageret.
    Remove-Item -LiteralPath $bytte -Recurse -Force
}

function Bytt([string]$navn) {
    KrevLukket
    Rydd
    KrevIngenStaged
    Write-Host "Kontrollerer $navn ..."
    Kontroller $navn

    $naa = Installert
    $har = Summer $Rot
    $fra = $naa
    if ($naa -and (Test-Path "$Lager\$naa\sjekksummer.txt") -and -not @(Avvik (LesSummer $naa) $har).Count) { Kontroller $naa }
    elseif ($har.Count) {
        $kopi = 'kopi-' + (Get-Date -f 'yyyyMMdd-HHmmss')
        $fra = $kopi
        Write-Host "Det som ligger der nå, er ikke lagret. Tar vare på det som $kopi ..."
        $sha = git -C $Rot rev-parse HEAD 2>$null
        Lagre $kopi $Rot "$sha" "Kopi tatt før byttet til $navn" ''
    }

    Write-Host 'Kopierer ...'
    [void](New-Item -ItemType Directory -Force "$bytte\ny", "$bytte\gammel")
    Kopier "$Lager\$navn\spill" "$bytte\ny"
    if (@(Avvik (LesSummer $navn) (Summer "$bytte\ny")).Count) { throw 'Kopien ble ikke riktig. Ingenting er byttet.' }

    KrevLukket
    KrevIngenStaged
    $inn = @(Deler "$bytte\ny")
    $ut = @(Deler $Rot | Where-Object { $inn -notcontains $_ })
    [IO.File]::WriteAllLines("$bytte\plan.uferdig", [string[]](@("fra $fra", "til $navn") + @($inn | ForEach-Object { "inn $_" }) + @($ut | ForEach-Object { "ut $_" })))
    Move-Item -LiteralPath "$bytte\plan.uferdig" "$bytte\plan.txt"
    $steg = 0
    try {
        foreach ($del in $inn + $ut) {
            $her = Join-Path $Rot $del
            if (Test-Path -LiteralPath $her) { Flytt $her "$bytte\gammel\$del" }
            if ($steg++ -eq $AvbrytEtter) { Write-Host 'PRØVE: avbrutt midt i byttet'; [Environment]::Exit(9) }
            if ($inn -contains $del) { Flytt "$bytte\ny\$del" $her }
        }
        [IO.File]::WriteAllText("$bytte\ferdig", '')
    }
    catch {
        Write-Host "Noe holder på en fil: $($_.Exception.Message)"
        Rydd
        throw 'Byttet ble tatt tilbake. Lukk programmer som bruker spillmappen, og prøv igjen.'
    }
    # Setter merket og git, og fjerner den gamle kopien. Blir det avbrutt her, gjør neste kjøring det ferdig.
    Rydd
    Write-Host "Ferdig. $navn ligger i $Rot."
}

# Teksten til versjonsloggen i spillet. Kilder uten Config\Versions.json (v1-v3) bruker -Nytt.
function LoggTekst([string]$navn, [string]$fra, [string]$ellers) {
    $fil = Join-Path $fra "Config\Versions.json"
    if (-not (Test-Path -LiteralPath $fil)) { return $ellers }
    $liste = [IO.File]::ReadAllText($fil) | ConvertFrom-Json
    $ny = @($liste)[0]
    if ($ny.version -ne $navn) { throw "Øverst i Config\Versions.json står $($ny.version), ikke $navn. Før inn $navn før den lagres." }
    if (-not $ny.title -or -not @($ny.changes).Count) { throw "$navn mangler title eller changes i Config\Versions.json." }
    "$($ny.title): $(@($ny.changes) -join '; ')"
}

function KrevSikret {
    $naa = Installert
    if (-not $naa) { throw "$merke mangler, så jeg vet ikke hvilken versjon som ligger der. Lagre den først." }
    Kontroller $naa
    $info = Info $naa
    if (-not $info.tag) { throw "$naa har ingen tag." }
    $paa = @(git -C $Rot ls-remote origin "refs/tags/$($info.tag)^{}")
    if ($LASTEXITCODE -ne 0 -or -not $paa.Count -or ($paa[0] -split '\s')[0] -ne $info.sha) { throw "Taggen $($info.tag) er ikke på GitHub med commit $($info.sha)." }
}

try {
    switch ($Handling) {
        'sjekk' { Kontroller $Navn; Write-Host "$Navn er hel." }
        'lagre' {
            if (-not $Navn -or -not $Kilde -or -not $Sha) { throw 'Trenger -Navn, -Kilde og -Sha.' }
            Lagre $Navn $Kilde $Sha (LoggTekst $Navn $Kilde $Nytt) "spill-$Navn"
            Write-Host "$Navn er lagret i $Lager\$Navn."
        }
        'installer' { KrevLukket; TaLaas; Rydd; KrevSikret; Bytt $Navn }
        'bytt' { TaLaas; Bytt $Navn }
        'meny' {
            KrevLukket
            TaLaas
            Rydd
            $alle = @(Versjoner)
            if (-not $alle.Count) { throw 'Fant ingen lagrede versjoner.' }
            $naa = Installert
            Write-Host "`n  Versjoner av spillet`n"
            for ($i = 0; $i -lt $alle.Count; ++$i) {
                $v = $alle[$i]
                Write-Host ("  {0}. {1}  {2}  {3}{4}" -f ($i + 1), $v.navn, $v.dato, $v.nytt, $(if ($v.navn -eq $naa) { '  <- denne har du nå' }))
            }
            $svar = Read-Host "`n  Skriv nummeret du vil ha, eller trykk Enter for å avbryte"
            $tall = 0
            if (-not $svar) { Write-Host '  Ingenting er endret.' }
            elseif (-not [int]::TryParse($svar, [ref]$tall) -or $tall -lt 1 -or $tall -gt $alle.Count) { throw 'Det nummeret finnes ikke. Ingenting er endret.' }
            else { Bytt $alle[$tall - 1].navn }
        }
    }
    SlippLaas
    exit 0
}
catch { SlippLaas; Write-Host "`n  $($_.Exception.Message)" -ForegroundColor Yellow; exit 1 }

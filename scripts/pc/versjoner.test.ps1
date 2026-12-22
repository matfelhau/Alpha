<#
Prøver versjoner.ps1 i en midlertidig mappe. Rører aldri D:\Hordespill eller D:\Hordespill-versjoner.

  powershell -NoProfile -ExecutionPolicy Bypass -File scripts\pc\versjoner.test.ps1
  ... -Skript <fil>    # prøver en annen utgave av skriptet
#>
param([string]$Skript = (Join-Path $PSScriptRoot 'versjoner.ps1'))
$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'
Add-Type -Namespace Prove -Name Nt -MemberDefinition '[DllImport("ntdll.dll")] public static extern int NtSuspendProcess(IntPtr h); [DllImport("ntdll.dll")] public static extern int NtResumeProcess(IntPtr h);'

$grunn = Join-Path ([IO.Path]::GetTempPath()) ('versjoner-prove-' + [guid]::NewGuid().ToString('N'))
$script:feil = 0
$script:startet = @()

function Skriv([string]$fil, [string]$tekst) {
    [void][IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($fil))
    [IO.File]::WriteAllText($fil, $tekst)
}
function Les([string]$fil) { [IO.File]::ReadAllText($fil) }
function Sjekk([bool]$sant, [string]$hva) { if (-not $sant) { throw $hva } }
function Git {
    $ErrorActionPreference = 'Continue'
    $ut = git.exe -C $rot @args 2>$null
    if ($LASTEXITCODE) { throw "git $args ga $LASTEXITCODE" }
    $ut
}

function Start-Skript([string]$argumenter) {
    $i = New-Object Diagnostics.ProcessStartInfo 'powershell.exe', "-NoProfile -ExecutionPolicy Bypass -File `"$Skript`" $argumenter -Rot `"$rot`" -Lager `"$lager`""
    $i.UseShellExecute = $false
    $i.CreateNoWindow = $true
    $i.RedirectStandardInput = $true
    $i.RedirectStandardOutput = $true
    $i.StandardOutputEncoding = [Text.Encoding]::UTF8
    $p = [Diagnostics.Process]::Start($i)
    $script:startet += $p
    $p
}
function Vent-Skript($p) {
    $p.StandardInput.Close()
    $lest = $p.StandardOutput.ReadToEndAsync()
    if (-not $p.WaitForExit(60000)) { throw 'Skriptet ble aldri ferdig' }
    [pscustomobject]@{ kode = $p.ExitCode; tekst = $lest.Result }
}
function Kjor([string]$argumenter) { Vent-Skript (Start-Skript $argumenter) }
function KjorGreit([string]$argumenter) { $r = Kjor $argumenter; Sjekk ($r.kode -eq 0) "«$argumenter» ga $($r.kode): $($r.tekst)" }
# Menyen rydder opp etter et avbrutt bytte. Uten svar bytter den ingenting selv.
function Rydd-Meny { Kjor 'meny' }

# Stopper et bytte til v1 midt i flyttingen: Config, Content og Kilde er flyttet, Source holdes igjen.
function Start-HalvtBytte {
    $hold = [IO.File]::Open("$rot\Source\a.txt", 'Open', 'Read', 'Read')
    try {
        $p = Start-Skript 'bytt -Navn v1'
        $frist = (Get-Date).AddSeconds(60)
        while (-not (Test-Path "$rot\.bytte\gammel\Kilde")) {
            if ($p.HasExited -or (Get-Date) -gt $frist) { throw 'Byttet kom aldri til flyttingen' }
            Start-Sleep -Milliseconds 5
        }
        [void][Prove.Nt]::NtSuspendProcess($p.Handle)
        Sjekk (Test-Path "$rot\Source\a.txt") 'Byttet ble ikke stoppet i tide'
    }
    finally { $hold.Close() }
    $p
}

# Stopper etter at alt er flyttet, men før installert.txt er skrevet.
function Avbryt-EtterFerdig {
    $hold = [IO.File]::Open("$rot\installert.txt", 'Open', 'Read', 'Read')
    try { $r = Kjor 'bytt -Navn v1' } finally { $hold.Close() }
    Sjekk ($r.kode -ne 0) 'Byttet skulle ha stoppet'
    Sjekk (Test-Path "$rot\.bytte\ferdig") 'Byttet stoppet før alt var flyttet'
}

function KrevVersjon([string]$navn) {
    Sjekk ((Les "$rot\installert.txt").Trim() -eq $navn) "installert.txt er ikke $navn"
    foreach ($del in 'Config', 'Content', 'Kilde', 'Source') { Sjekk ((Les "$rot\$del\a.txt") -eq "$del $navn") "$del er ikke fra $navn" }
    Sjekk ((Git rev-parse HEAD) -eq $commit[$navn]) "HEAD er ikke $navn"
    Sjekk (-not (Git status --porcelain)) "git status er ikke ren: $(Git status --porcelain)"
    Sjekk (-not (Test-Path "$rot\.bytte")) '.bytte ligger igjen'
    Sjekk (-not (Test-Path "$rot\.bytte.laas")) 'Låsfilen ligger igjen'
}
function Lagring { (Get-ChildItem "$rot\Saved\SaveGames" -File | Sort-Object Name | ForEach-Object { "$($_.Name) $((Get-FileHash $_.FullName).Hash) $($_.LastWriteTimeUtc.Ticks)" }) -join "`n" }

# Hver prøve får egen spillmappe og eget lager, med v2 installert.
function Prove([string]$navn, [scriptblock]$kode) {
    $mappe = Join-Path $grunn ([guid]::NewGuid().ToString('N').Substring(0, 8))
    $script:rot = "$mappe\spill"
    $script:lager = "$mappe\lager"
    $script:commit = @{}
    [void](New-Item -ItemType Directory $rot, $lager)
    try {
        Git init -q | Out-Null
        foreach ($v in @('user.name', 'Test'), @('user.email', 'test@example.invalid'), @('core.autocrlf', 'false'), @('commit.gpgsign', 'false')) { Git config $v[0] $v[1] }
        Skriv "$rot\.gitignore" "Saved/`n.bytte*`ninstallert.txt`n"
        foreach ($v in 'v1', 'v2') {
            foreach ($del in 'Config', 'Content', 'Kilde', 'Source') { Skriv "$rot\$del\a.txt" "$del $v" }
            Git add .
            Git commit -q -m $v
            $commit[$v] = Git rev-parse HEAD
            KjorGreit "lagre -Navn $v -Kilde `"$rot`" -Sha $($commit[$v]) -Nytt $v"
        }
        Skriv "$rot\installert.txt" 'v2'
        Skriv "$rot\Saved\SaveGames\Progress.sav" ([guid]::NewGuid().ToString())
        Skriv "$rot\Saved\SaveGames\Progress_Backup.sav" ([guid]::NewGuid().ToString())
        $script:lagring = Lagring
        & $kode
        Sjekk ((Lagring) -eq $lagring) 'Saved\SaveGames er endret'
        Write-Host "ok    $navn"
    }
    catch { ++$script:feil; Write-Host "FEIL  $navn`n      $($_.Exception.Message)" }
    finally {
        foreach ($p in $script:startet) { if (-not $p.HasExited) { $p.Kill(); $p.WaitForExit() } }
        $script:startet = @()
    }
}

Prove 'SaveGames er uendret etter bytte fram og tilbake' {
    KjorGreit 'bytt -Navn v1'; KrevVersjon 'v1'
    Sjekk ((Lagring) -eq $lagring) 'SaveGames endret av første bytte'
    KjorGreit 'bytt -Navn v2'; KrevVersjon 'v2'
}

Prove 'SaveGames er uendret etter avbrutte bytter' {
    foreach ($steg in 0, 2, 4) {
        Sjekk ((Kjor "bytt -Navn v1 -AvbrytEtter $steg").kode -eq 9) "Ble ikke avbrutt etter $steg"
        Sjekk ((Lagring) -eq $lagring) "SaveGames endret av avbrudd etter $steg"
        [void](Rydd-Meny); KrevVersjon 'v2'
    }
}

Prove 'En kjøring til under flyttingen stopper uten å røre noe' {
    $p = Start-HalvtBytte
    $r = Kjor 'bytt -Navn v2'
    Sjekk ($r.kode -eq 1 -and $r.tekst -match 'Et bytte pågår allerede') "Den andre kjøringen ble ikke avvist: $($r.tekst)"
    Sjekk ((Test-Path "$rot\.bytte\gammel\Kilde") -and (Les "$rot\Config\a.txt") -eq 'Config v1') 'Den andre kjøringen flyttet filer'
    [void][Prove.Nt]::NtResumeProcess($p.Handle)
    $r = Vent-Skript $p
    Sjekk ($r.kode -eq 0) "Det første byttet feilet: $($r.tekst)"
    KrevVersjon 'v1'
}

Prove 'Menyen holder låsen mens den venter på svar' {
    $p = Start-Skript 'meny'
    # Overskriften skrives rett før menyen spør.
    do { $linje = $p.StandardOutput.ReadLine() } until ($null -eq $linje -or $linje -match '^\s+2\. v2')
    $r = Kjor 'bytt -Navn v1'
    Sjekk ($r.kode -eq 1 -and $r.tekst -match 'Et bytte pågår allerede') "Ble ikke avvist: $($r.tekst)"
    Sjekk ((Vent-Skript $p).kode -eq 0) 'Menyen feilet'
    KrevVersjon 'v2'
}

Prove 'En drept kjøring stenger ikke for den neste' {
    $p = Start-HalvtBytte
    $p.Kill(); $p.WaitForExit()
    [void](Rydd-Meny); KrevVersjon 'v2'
    KjorGreit 'bytt -Navn v1'; KrevVersjon 'v1'
}

Prove 'Avbrudd etter siste flytting gir riktig merke og HEAD' {
    Avbryt-EtterFerdig
    [void](Rydd-Meny); KrevVersjon 'v1'
}

Prove 'Staged innhold som er ulikt disken, stopper byttet' {
    Skriv "$rot\Source\a.txt" 'bare i indeksen'
    Git add Source/a.txt
    Skriv "$rot\Source\a.txt" 'på disken'
    $r = Kjor 'bytt -Navn v1'
    Sjekk ((Git show :Source/a.txt) -eq 'bare i indeksen') 'Det som var staged, er borte'
    Sjekk ($r.kode -eq 1 -and $r.tekst -match 'staged') "Ble ikke avvist: $($r.tekst)"
    Sjekk ((Les "$rot\Source\a.txt") -eq 'på disken' -and (Les "$rot\installert.txt") -eq 'v2') 'Noe ble byttet'
    Sjekk ((Git rev-parse HEAD) -eq $commit['v2']) 'HEAD er flyttet'
    Sjekk (-not (Test-Path "$rot\.bytte")) 'Byttet kom i gang'
}

Prove 'Staged etter et avbrudd går ikke tapt når byttet fullføres' {
    Avbryt-EtterFerdig
    Skriv "$rot\ny.txt" 'bare i indeksen'
    Git add ny.txt
    Remove-Item "$rot\ny.txt"
    $r = Rydd-Meny
    Sjekk ((Git show :ny.txt) -eq 'bare i indeksen') 'Det som var staged, er borte'
    Sjekk ($r.kode -eq 1 -and $r.tekst -match 'staged') "Ble ikke avvist: $($r.tekst)"
    Git rm -q --cached ny.txt
    [void](Rydd-Meny); KrevVersjon 'v1'
}

Prove 'Filer som endres under byttet, blir tatt vare på' {
    $p = Start-HalvtBytte
    Skriv "$rot\.bytte\gammel\Config\a.txt" 'endret underveis'
    [void][Prove.Nt]::NtResumeProcess($p.Handle)
    $r = Vent-Skript $p
    Sjekk ($r.kode -eq 0) "Byttet feilet: $($r.tekst)"
    $funnet = @(Get-ChildItem $rot -Recurse -File -Force | Where-Object { $_.FullName -notlike "$rot\.git\*" } | Where-Object { (Les $_.FullName) -eq 'endret underveis' })
    Sjekk ($funnet.Count -eq 1) 'Den endrede filen er slettet'
    KrevVersjon 'v1'
}

Prove 'Bytte fra flere toppmapper til én, og tilbake' {
    $en = Join-Path (Split-Path $rot) 'en'
    Skriv "$en\Source\a.txt" 'Source v3'
    KjorGreit "lagre -Navn v3 -Kilde `"$en`" -Sha $('0' * 40) -Nytt v3"
    KjorGreit 'bytt -Navn v3'
    Sjekk ((Les "$rot\installert.txt").Trim() -eq 'v3') 'installert.txt er ikke v3'
    Sjekk ((Les "$rot\Source\a.txt") -eq 'Source v3') 'Source er ikke fra v3'
    foreach ($del in 'Config', 'Content', 'Kilde', '.gitignore') { Sjekk (-not (Test-Path "$rot\$del")) "$del ligger igjen" }
    KjorGreit 'bytt -Navn v2'; KrevVersjon 'v2'
}

if (Test-Path $grunn) { Remove-Item -LiteralPath $grunn -Recurse -Force }
if ($script:feil) { Write-Host "$($script:feil) prøver feilet"; exit 1 }
Write-Host 'Alle prøvene er grønne'
exit 0

# Baut die Firmware und spielt sie auf das 4-Zoll-Board (ESP32-4848S040).
#   .\flashen.ps1              bauen und flashen, Port wird gesucht
#   .\flashen.ps1 -Sichern     vorher den ganzen Flash (16 MB) in sicherung\ speichern
#   .\flashen.ps1 -NurBauen    nur bauen
#   .\flashen.ps1 -Monitor     danach die Meldungen des Boards zeigen (Ende mit Strg+T, dann X)
param([string]$Port, [switch]$Sichern, [switch]$NurBauen, [switch]$Monitor,
      [string]$Idf)
# Ordner von ESP-IDF 6.1: Parameter -Idf, sonst Datei esp-idf-pfad.txt, sonst Umgebungsvariable IDF_PATH
$pfad = Join-Path $PSScriptRoot 'esp-idf-pfad.txt'
if (-not $Idf -and (Test-Path $pfad)) { $Idf = (Get-Content $pfad -TotalCount 1).Trim() }
if (-not $Idf) { $Idf = $env:IDF_PATH }
if (-not $Idf -or -not (Test-Path "$Idf\export.ps1")) { Write-Host "ESP-IDF 6.1 nicht gefunden: '$Idf'. Pfad mit -Idf angeben oder in esp-idf-pfad.txt eintragen."; exit 1 }
if (-not $NurBauen -and -not $Port) {
    $funde = @(Get-CimInstance Win32_PnPEntity | Where-Object { $_.Name -match 'CH340.*\((COM\d+)\)' } |
        ForEach-Object { [regex]::Match($_.Name, 'COM\d+').Value })
    if ($funde.Count -ne 1) {
        Write-Host "Gefundene CH340-Anschlüsse: $($funde.Count) $funde"
        Write-Host 'Genau ein Board per USB anschließen oder den Port angeben: .\flashen.ps1 -Port COM5'
        exit 1
    }
    $Port = $funde[0]
}
$env:MSYSTEM = $null
. "$Idf\export.ps1" *> $null
Push-Location $PSScriptRoot
try {
    if ($Sichern -and -not $NurBauen) {
        New-Item -ItemType Directory -Force sicherung | Out-Null
        $datei = "sicherung\flash-$(Get-Date -Format 'yyyy-MM-dd-HHmmss').bin"
        python -m esptool --chip esp32s3 --port $Port --baud 921600 read-flash 0 0x1000000 $datei
        if ($LASTEXITCODE) { Write-Host 'Sicherung fehlgeschlagen, es wurde nichts geflasht.'; exit 1 }
        Write-Host "Gesichert: $datei"
    }
    idf.py build
    if ($LASTEXITCODE -or $NurBauen) { exit $LASTEXITCODE }
    idf.py -p $Port flash
    if ($LASTEXITCODE) { exit $LASTEXITCODE }
    if ($Monitor) { idf.py -p $Port monitor }
} finally { Pop-Location }

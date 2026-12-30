# Legt die zuletzt aufgespielte Firmware für die Installationsseite ab (docs\).
# Es wird bewusst nicht der letzte Bau genommen, sondern die Fassung, die schon auf einem Board war.
#   .\webflasher.ps1
$ErrorActionPreference = 'Stop'
$bau = Join-Path $PSScriptRoot 'build'
$docs = Join-Path (Split-Path $PSScriptRoot) 'docs'
$teile = @(
    @{ quelle = 'bootloader\bootloader.bin'; name = 'bootloader.bin'; offset = 0 },
    @{ quelle = 'partition_table\partition-table.bin'; name = 'partition-table.bin'; offset = 0x8000 },
    @{ quelle = 'oszi_trainer_flashed.bin'; name = 'oszi_trainer.bin'; offset = 0x10000 })
foreach ($t in $teile) {
    $q = Join-Path $bau $t.quelle
    if (-not (Test-Path $q)) { Write-Host "Fehlt: $q. Zuerst .\flashen.ps1 ausführen."; exit 1 }
}
$app = [IO.File]::ReadAllBytes((Join-Path $bau 'oszi_trainer_flashed.bin'))
$version = [Text.Encoding]::ASCII.GetString($app, 48, 32).Trim([char]0)
New-Item -ItemType Directory -Force "$docs\firmware" | Out-Null
foreach ($t in $teile) { Copy-Item (Join-Path $bau $t.quelle) "$docs\firmware\$($t.name)" -Force }
$manifest = [ordered]@{
    name = 'Oszi-Trainer'
    version = $version
    new_install_prompt_erase = $true
    new_install_improv_wait_time = 0
    builds = @([ordered]@{
        chipFamily = 'ESP32-S3'
        parts = @($teile | ForEach-Object { [ordered]@{ path = "firmware/$($_.name)"; offset = $_.offset } })
    })
}
[IO.File]::WriteAllText("$docs\manifest.json", ($manifest | ConvertTo-Json -Depth 6), (New-Object Text.UTF8Encoding $false))
Write-Host "Installationsseite: Firmware $version abgelegt in $docs"

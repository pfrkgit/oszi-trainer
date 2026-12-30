# Bildschirmfotos der Oberfläche am PC erzeugen: test\bau\bilder\*.png
# Braucht die Visual Studio Build Tools 2022 und managed_components (einmal "idf.py build").
$ErrorActionPreference = 'Stop'
$vs = & "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -property installationPath
$bau = Join-Path $PSScriptRoot 'bau'
$fw = Split-Path $PSScriptRoot
$lv = Join-Path $fw 'managed_components\lvgl__lvgl'
New-Item -ItemType Directory -Force "$bau\lvgl", "$bau\bilder" | Out-Null
$lib = "$bau\lvgl.lib"
$bat = "@call `"$vs\VC\Auxiliary\Build\vcvars64.bat`" >nul 2>nul`r`n"
$opt = "/nologo /std:c11 /utf-8 /O2 /MP /D_CRT_SECURE_NO_WARNINGS /DLV_CONF_INCLUDE_SIMPLE /I`"$PSScriptRoot`" /I`"$lv`" /I`"$lv\src`""
if (-not (Test-Path $lib)) {
    # Gleiche Dateinamen in verschiedenen Ordnern gibt es bei LVGL nicht, ein Ordner genügt
    $c = Get-ChildItem "$lv\src" -Recurse -Filter *.c | Where-Object { $_.FullName -notmatch '\\(drivers|libs)\\' -or $_.FullName -match '\\libs\\(bin_decoder|fsdrv)\\' }
    ($c | ForEach-Object { '"' + $_.FullName + '"' }) -join "`r`n" | Set-Content -Encoding Default "$bau\lvgl.rsp"
    $bat += "@cd /d `"$bau\lvgl`"`r`n@cl $opt /w /c @..\lvgl.rsp >..\lvgl.log`r`n@if errorlevel 1 exit /b 1`r`n@dir /b *.obj >..\obj.rsp`r`n@lib /nologo /out:..\lvgl.lib @..\obj.rsp`r`n@if errorlevel 1 exit /b 1`r`n"
}
$quellen = (@('scopebuddy_lessons.c', 'einstellhilfe.c', 'ui.c', 'ui_einstellungen.c', 'fortschritt.c', 'schrift\schrift_16.c', 'schrift\schrift_20.c', 'schrift\schrift_28.c') | ForEach-Object { "`"$fw\main\$_`"" }) -join ' '
$bat += "@cd /d `"$bau`"`r`n@cl $opt /W3 /I`"$PSScriptRoot\ersatz`" /I`"$fw\main\include`" /Fe:bilder.exe `"$PSScriptRoot\bilder.c`" `"$PSScriptRoot\ersatz\nvs_ersatz.c`" $quellen lvgl.lib`r`n@if errorlevel 1 exit /b 1`r`n@chcp 65001 >nul`r`n@cd bilder`r`n@..\bilder.exe`r`n"
[IO.File]::WriteAllText("$bau\bilder.bat", $bat, [Text.Encoding]::GetEncoding(850))
cmd /c "$bau\bilder.bat"
$ergebnis = $LASTEXITCODE
Add-Type -AssemblyName System.Drawing
Get-ChildItem "$bau\bilder\*.bmp" | ForEach-Object {
    $b = [Drawing.Image]::FromFile($_.FullName); $b.Save(($_.FullName -replace 'bmp$', 'png'), 'Png'); $b.Dispose(); Remove-Item $_.FullName
}
exit $ergebnis

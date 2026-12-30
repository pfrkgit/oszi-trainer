# Lektionen, Einstellhilfe und Profile am PC prüfen. Braucht die Visual Studio Build Tools 2022.
$ErrorActionPreference = 'Stop'
$vs = & "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -property installationPath
$bau = Join-Path $PSScriptRoot 'bau'
New-Item -ItemType Directory -Force "$bau\t" | Out-Null # eigener Ordner, damit bilder.ps1 gleichzeitig laufen kann
$haupt = Join-Path (Split-Path $PSScriptRoot) 'main'
$bat = @"
@call "$vs\VC\Auxiliary\Build\vcvars64.bat" >nul 2>nul
@cd /d "$bau"
@cl /nologo /std:c11 /utf-8 /W3 /O2 /D_CRT_SECURE_NO_WARNINGS /Fo:t\ /I"$PSScriptRoot\ersatz" /I"$haupt\include" /Fe:test_lektionen.exe "$PSScriptRoot\test_lektionen.c" "$haupt\scopebuddy_lessons.c" "$haupt\einstellhilfe.c" "$haupt\rmt_folge.c"
@if errorlevel 1 exit /b 1
@chcp 65001 >nul
@.\test_lektionen.exe
@if errorlevel 1 exit /b 1
@cl /nologo /std:c11 /utf-8 /W3 /O2 /D_CRT_SECURE_NO_WARNINGS /Fo:t\ /I"$PSScriptRoot\ersatz" /I"$haupt\include" /Fe:test_profile.exe "$PSScriptRoot\test_profile.c" "$PSScriptRoot\ersatz\nvs_ersatz.c" "$haupt\fortschritt.c"
@if errorlevel 1 exit /b 1
@.\test_profile.exe
"@
$datei = Join-Path $bau 'test.bat'
[IO.File]::WriteAllText($datei, $bat, [Text.Encoding]::GetEncoding(850))
cmd /c $datei
exit $LASTEXITCODE

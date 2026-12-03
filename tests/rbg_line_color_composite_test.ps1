param([Parameter(Mandatory=$true)][string]$Overlay)
$ErrorActionPreference='Stop'
$repo=Split-Path $PSScriptRoot -Parent
$scratch=Join-Path ([IO.Path]::GetTempPath()) ('lagi-rbg-line-'+[guid]::NewGuid())
New-Item -ItemType Directory $scratch | Out-Null
$shader=Get-Content -Raw "$repo/shaders/rbg_ratio_composite_f.cg"
[IO.File]::WriteAllText("$scratch/rbg_ratio_composite_host.inc",($shader -replace ':TEX(?:COORD|UNIT)\d+',''))
& cl /nologo /O2 /std:c++20 /EHsc "/I$repo/include" "/I$scratch" "$PSScriptRoot/rbg_line_color_composite_test.cpp" "/Fe:$scratch/test.exe" "/Fo:$scratch/test.obj"
if($LASTEXITCODE){throw 'Line-color fixture compile failed'}
& "$scratch/test.exe" "$Overlay"
if($LASTEXITCODE){throw 'Line-color fixture failed'}

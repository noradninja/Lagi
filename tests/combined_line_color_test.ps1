param([Parameter(Mandatory=$true)][string]$Overlay)
$ErrorActionPreference='Stop'
$repo=Split-Path $PSScriptRoot -Parent
$scratch=Join-Path ([IO.Path]::GetTempPath()) ('lagi-combined-line-'+[guid]::NewGuid())
New-Item -ItemType Directory $scratch | Out-Null
$shader=Get-Content -Raw "$repo/shaders/rbg_ratio_composite_f.cg"
[IO.File]::WriteAllText("$scratch/rbg_ratio_composite_host.inc",($shader -replace '\s*:\s*(?:TEX(?:COORD|UNIT)\d+|WPOS)\b',''))
$shader=Get-Content -Raw "$repo/shaders/stochastic_f.cg"
[IO.File]::WriteAllText("$scratch/nbg1_dot_host.inc",($shader -replace '\s*:\s*(?:TEX(?:COORD|UNIT)\d+|WPOS)\b',''))
& cl /nologo /O2 /std:c++20 /EHsc "/I$repo/include" "/I$scratch" "$PSScriptRoot/combined_line_color_test.cpp" "/Fe:$scratch/test.exe" "/Fo:$scratch/test.obj"
if($LASTEXITCODE){throw 'Combined line-color fixture compile failed'}
& "$scratch/test.exe" "$Overlay"
if($LASTEXITCODE){throw 'Combined line-color fixture failed'}

param([Parameter(Mandatory=$true)][string]$DiscDirectory)
$ErrorActionPreference='Stop'
$repo=Split-Path $PSScriptRoot -Parent
$scratch=Join-Path ([IO.Path]::GetTempPath()) ('lagi-ceiling-'+[guid]::NewGuid())
New-Item -ItemType Directory $scratch | Out-Null
& cmake "-DREPO=$repo" "-DSOURCE=$repo/extern/Azel/AzelLib/battle/BTL_A5/BTL_A5_2_env.cpp" "-DSCRATCH=$scratch" -P "$PSScriptRoot/garil_ceiling_beam_fixture.cmake"
if($LASTEXITCODE){throw 'Ceiling source adaptation failed'}
& cl /nologo /O2 /std:c++20 /EHsc "/I$repo/include" "/I$scratch" "$PSScriptRoot/garil_ceiling_beam_test.cpp" "/Fe:$scratch/test.exe" "/Fo:$scratch/test.obj"
if($LASTEXITCODE){throw 'Ceiling fixture compile failed'}
& "$scratch/test.exe" "$DiscDirectory/BTL_A5_2.PRG" "$DiscDirectory/COMMON.DAT" "$DiscDirectory/1ST_READ.PRG" "$DiscDirectory/SCRBTLA5.CGB"
if($LASTEXITCODE){throw 'Ceiling fixture failed'}

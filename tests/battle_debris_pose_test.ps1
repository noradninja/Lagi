param([string]$Build='build/phase2d-20261201')
$ErrorActionPreference='Stop'
$scratch=Join-Path ([IO.Path]::GetTempPath()) ('lagi-battle-debris-'+[guid]::NewGuid())
New-Item -ItemType Directory $scratch | Out-Null
$source=Get-Content -Raw "$Build/azel_upstream/battle_battleDebris.cpp"
$functions=@()
foreach($name in @('debrisInitBones','debrisInitBonesZeroRotation')) {
 $start=$source.IndexOf("static void $name(")
 if($start -lt 0){throw "Missing production $name"}
 $brace=$source.IndexOf('{',$start);$level=1;$end=$brace+1
 while($level -gt 0 -and $end -lt $source.Length){if($source[$end] -eq '{'){$level++};if($source[$end] -eq '}'){$level--};$end++}
 $functions+=$source.Substring($start,$end-$start)
}
Set-Content -LiteralPath "$scratch/battle_debris_pose_reference.inc" -Value ($functions -join "`n")
& cl /nologo /std:c++17 /EHsc /W4 /WX "/I$scratch" "$PSScriptRoot/battle_debris_pose_test.cpp" "/Fe:$scratch/test.exe" "/Fo:$scratch/test.obj"
if($LASTEXITCODE){throw 'Production debris fixture compile failed'}
& "$scratch/test.exe"
if($LASTEXITCODE){throw 'Production debris fixture failed'}
Write-Output 'PASS production typed debris hierarchy traversal (matrix service mocks; not rendering parity)'

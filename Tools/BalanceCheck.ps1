# 실제 세이브와 랭킹 서버를 건드리지 않고 게임 갱신 코드를 같은 조건으로 비교한다.
param([string] $MSBuild = 'MSBuild.exe')
$ErrorActionPreference = 'Stop'
$Root = Split-Path $PSScriptRoot
$Work = Join-Path $Root ('out\Balance-' + [guid]::NewGuid().ToString('N').Substring(0, 10))
$Src = Join-Path $Work 'DietSurvivor'
New-Item -ItemType Directory -Path $Src | Out-Null
Write-Output $Work
Get-Content "$Root\DietSurvivor.slnx" | Where-Object { $_ -notmatch 'RankingServer/' } |
    Set-Content "$Work\DietSurvivor.slnx" -Encoding UTF8
foreach ($Name in 'Assets','Game','Core','Graphics','Shaders','UI','main.cpp','DietSurvivor.vcxproj') {
    Copy-Item "$Root\DietSurvivor\$Name" $Src -Recurse
}
Copy-Item "$PSScriptRoot\BalanceCheck.inl" "$Src\Core"
function Set-TrialCode($File, $Old, $New) {
    $Path = Join-Path $Src $File
    $Source = [IO.File]::ReadAllText($Path)
    if ([regex]::Matches($Source, [regex]::Escape($Old)).Count -ne 1) { throw "Check $File - $Old" }
    [IO.File]::WriteAllText($Path, $Source.Replace($Old, $New), [Text.UTF8Encoding]::new($true))
}
foreach ($Type in 'EnemyManager','UpgradeManager','FieldItems','PickupManager') {
    Set-TrialCode "Game\$Type.h" 'private:' 'private: friend class Application;'
}
Set-TrialCode 'Core\Application.cpp' '#include "Application.h"' ('#include "Application.h"' + [Environment]::NewLine + '#include <fstream>')
Set-TrialCode 'Core\Application.cpp' 'LoadProfile(ProfileStore::DefaultPath());' '#include "BalanceCheck.inl"'
Set-TrialCode 'Core\Application.cpp' 'FinishRun();' 'return;'
Set-TrialCode 'Core\ApplicationUpgrades.cpp' 'bSaveFailed = !Store.Save(ActiveSlot, Profile);' 'bSaveFailed = false;'
& $MSBuild "$Work\DietSurvivor.slnx" /p:Platform=x64 /p:Configuration=Release /p:TrackFileAccess=false /m /nologo /v:quiet
if ($LASTEXITCODE) { throw 'Build failed' }
$App = Start-Process "$Work\x64\Release\DietSurvivor.exe" -WorkingDirectory $Work -WindowStyle Hidden -PassThru -Wait
if ($App.ExitCode) { throw "Balance test failed - $($App.ExitCode)" }
$Rows = Import-Csv "$Work\balance.csv"
if ($Rows.Count -ne 36) { throw 'Incomplete test' }
$Rows | Group-Object difficulty,trained | ForEach-Object {
    $Seconds = ($_.Group | Measure-Object seconds -Average).Average
    $Wins = ($_.Group | Measure-Object win -Sum).Sum
    Write-Output "$($_.Name)   seconds $([math]::Round($Seconds))   wins $Wins/6"
}

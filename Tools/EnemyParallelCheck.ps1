# Visual Studio x64 개발자 PowerShell에서 실행한다. 실험용 분기는 복사본에만 넣는다.
$ErrorActionPreference = 'Stop'
$Root = Split-Path $PSScriptRoot
$Work = Join-Path $Root ('out\EnemyParallel-' + [guid]::NewGuid().ToString('N').Substring(0, 10))
New-Item -ItemType Directory -Path $Work | Out-Null
foreach ($Name in 'Game','Core','Graphics') {
    Copy-Item "$Root\DietSurvivor\$Name" $Work -Recurse
}
Copy-Item "$PSScriptRoot\EnemyParallelCheck.cpp" $Work

function Add-ExperimentHook($Name, $Marker, $Code) {
    $Path = Join-Path $Work "Game\$Name"
    $Source = [IO.File]::ReadAllText($Path)
    if ([regex]::Matches($Source, [regex]::Escape($Marker)).Count -ne 1) {
        throw "Check experiment hook in $Name"
    }
    [IO.File]::WriteAllText($Path, $Source.Replace($Marker, $Code + [Environment]::NewLine + $Marker), [Text.UTF8Encoding]::new($true))
}

Add-ExperimentHook 'EnemyManager.h' '    void SpawnEvent(' '    friend class EnemyParallelCheck; class EnemyParallelCheck* Experiment = nullptr;'
Add-ExperimentHook 'EnemyManager.cpp' '    const auto ActiveCount = GetEnemyCount();' @'
    if (Experiment)
    {
        Experiment->Dispatch(*this, DeltaTime, PlayerEnd, View);
        return Damage;
    }
'@

Push-Location $Work
try {
    & cl.exe /nologo /std:c++20 /utf-8 /EHsc /W4 /O2 /MD /DNDEBUG /DNOMINMAX EnemyParallelCheck.cpp Game\Enemy.cpp Game\World.cpp winmm.lib
    if ($LASTEXITCODE) { throw 'Compilation failed' }
    & .\EnemyParallelCheck.exe
    if ($LASTEXITCODE) { throw 'Enemy update check failed' }
    Write-Output "CSV $Work\EnemyParallel.csv"
} finally {
    Pop-Location
}

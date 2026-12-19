# 개발 PC에서만 사용하는 비교 도구. 사용 중인 솔루션과 세이브를 건드리지 않는다.
param(
    [ValidateSet('Base','Grid','Batch','Instance')]
    [string[]] $Stages = @('Base','Grid','Batch','Instance'),
    [string] $MSBuild = 'MSBuild.exe'
)
$ErrorActionPreference = 'Stop'
$Root = Split-Path $PSScriptRoot
$Base = 'c31206b436d4f178f01df34f1ff42d68b01dd9d2'
$Work = Join-Path $Root ('out\Bench-' + [guid]::NewGuid().ToString('N').Substring(0, 10))
New-Item -ItemType Directory -Path $Work | Out-Null
Write-Output $Work
$Encoding = [Text.UTF8Encoding]::new($true)

# 계측 코드는 임시 복제본에만 삽입하며 대상 코드가 바뀌었으면 중단한다.
function Set-TestSnippet($File, $Old, $New) {
    $Full = Join-Path $Src $File
    $Content = [IO.File]::ReadAllText($Full)
    if (!$Content.Contains($Old)) { throw "Missing marker in $File - $Old" }
    [IO.File]::WriteAllText($Full, $Content.Replace($Old, $New), $Encoding)
}
if ($Stages -contains 'Base' -or $Stages -contains 'Grid') {
    git -C $Root archive --format=zip --output="$Work\base.zip" $Base DietSurvivor DietSurvivor.slnx
    if ($LASTEXITCODE) { throw 'Baseline commit unavailable' }
    Expand-Archive -LiteralPath "$Work\base.zip" -DestinationPath "$Work\Original"
}
foreach ($Stage in $Stages) {
    $Folder = Join-Path $Work $Stage
    $Src = Join-Path $Folder 'DietSurvivor'
    $Source = if ($Stage -eq 'Base') { "$Work\Original" } else { $Root }
    New-Item -ItemType Directory -Path $Src | Out-Null
    # 측정용 복사본에는 게임만 포함한다.
    Get-Content "$Source\DietSurvivor.slnx" | Where-Object { $_ -notmatch 'RankingServer/' } |
        Set-Content "$Folder\DietSurvivor.slnx" -Encoding UTF8
    foreach ($Name in 'Assets','Game','Core','Graphics','Shaders','UI','main.cpp','DietSurvivor.vcxproj') {
        $From = $Source
        if ($Stage -eq 'Grid' -and $Name -in @('Graphics','Shaders')) { $From = "$Work\Original" }
        Copy-Item "$From\DietSurvivor\$Name" $Src -Recurse
    }
    if ($Stage -eq 'Grid') {
        # 기존 렌더러에 필요한 동기식 로딩 선언만 교체하고 현재 메뉴 멤버는 유지한다.
        Copy-Item "$Work\Original\DietSurvivor\Core\Application.cpp" "$Src\Core\Application.cpp" -Force
        Set-TestSnippet 'Core\Application.h' 'HRESULT InitializeGraphics(int ShowCommand);' 'HRESULT LoadAtlas();'
    }
    Copy-Item "$PSScriptRoot\CombatBenchmark.inl" "$Src\Core"
    foreach ($File in 'Core\Application.h','Game\EnemyManager.h','Game\ProjectileManager.h') {
        Set-TestSnippet $File 'private:' "private:`n    friend class CombatBenchmark;"
    }
    Set-TestSnippet 'Core\Application.cpp' 'int Application::Run(' "#include `"CombatBenchmark.inl`"`nint Application::Run("
    Set-TestSnippet 'Core\Application.cpp' 'LoadProfile(ProfileStore::DefaultPath());' 'return CombatBenchmark::Run(*this);'
    Set-TestSnippet 'Game\EnemyManager.cpp' '#include "EnemyManager.h"' "#include `"EnemyManager.h`"`nunsigned long long TestSweeps = 0;"
    Set-TestSnippet 'Game\EnemyManager.cpp' 'const auto HitTime =' "++TestSweeps;`n        const auto HitTime ="
    $Sprite = 'Graphics\SpriteRenderer.cpp'
    Set-TestSnippet $Sprite '#include "SpriteRenderer.h"' "#include `"SpriteRenderer.h`"`nunsigned long long TestDraws = 0;"
    if ($Stage -in @('Grid','Base')) {
        Set-TestSnippet $Sprite 'DeviceContext->DrawIndexed(' "++TestDraws;`n    DeviceContext->DrawIndexed("
    } else {
        $Call = 'DeviceContext->DrawIndexedInstanced(QuadIndexCount, Count, 0, 0, 0);'
        $Draw = if ($Stage -eq 'Batch') {
            'for (UINT I = 0; I < Count; ++I) { ++TestDraws; DeviceContext->DrawIndexedInstanced(QuadIndexCount, 1, 0, 0, I); }'
        } else { "++TestDraws; $Call" }
        Set-TestSnippet $Sprite $Call $Draw
    }
    & $MSBuild "$Folder\DietSurvivor.slnx" /p:Platform=x64 /p:Configuration=Release /p:TrackFileAccess=false /m /nologo /v:quiet
    if ($LASTEXITCODE) { throw "Build failed - $Stage" }
    $Bin = "$Folder\x64\Release"
    $Process = Start-Process -FilePath "$Bin\DietSurvivor.exe" -WorkingDirectory $Bin -WindowStyle Hidden -Wait -PassThru
    if ($Process.ExitCode) { throw "$Stage failed with code $($Process.ExitCode)" }
    $Data = Import-Csv "$Bin\metrics.csv"
    if ($Data.Count -ne 2) { throw "Missing results - $Stage" }
    Write-Output $Stage
    Get-Content "$Bin\metrics.csv"
    $Data | Select-Object @{Name='stage';Expression={$Stage}},* | Export-Csv "$Work\results.csv" -Append -NoTypeInformation
}
foreach ($Group in (Import-Csv "$Work\results.csv" | Group-Object enemies)) {
    if (($Group.Group.hit_hash | Sort-Object -Unique | Measure-Object).Count -ne 1 -or
        ($Group.Group.pixel_hash | Sort-Object -Unique | Measure-Object).Count -ne 1) {
        throw "Hit or pixel mismatch - $($Group.Name)"
    }
}

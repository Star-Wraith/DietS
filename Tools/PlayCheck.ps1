# 실제 세이브와 랭킹 서버를 건드리지 않고 실제 시간으로 전투, 정산, 재시작, 재실행을 확인한다.
param([string] $MSBuild = 'MSBuild.exe', [switch] $MenusOnly)
$ErrorActionPreference = 'Stop'
$Root = Split-Path $PSScriptRoot
$Work = Join-Path $Root ('out\Play-' + [guid]::NewGuid().ToString('N').Substring(0, 10))
$Src = Join-Path $Work 'DietSurvivor'
New-Item -ItemType Directory -Path $Src | Out-Null
Write-Output $Work
Get-Content "$Root\DietSurvivor.slnx" | Where-Object { $_ -notmatch 'RankingServer/' } |
    Set-Content "$Work\DietSurvivor.slnx" -Encoding UTF8
foreach ($Name in 'Assets','Game','Core','Graphics','Shaders','UI','main.cpp','DietSurvivor.vcxproj') {
    Copy-Item "$Root\DietSurvivor\$Name" $Src -Recurse
}
Copy-Item "$PSScriptRoot\PlayCheck.inl" "$Src\Core"
function Set-TrialCode($File, $Old, $New) {
    $Path = Join-Path $Src $File
    $Source = [IO.File]::ReadAllText($Path)
    if ([regex]::Matches($Source, [regex]::Escape($Old)).Count -ne 1) { throw "Check $File - $Old" }
    [IO.File]::WriteAllText($Path, $Source.Replace($Old, $New), [Text.UTF8Encoding]::new($true))
}
foreach ($Type in 'EnemyManager','UpgradeManager','FieldItems','PickupManager') {
    Set-TrialCode "Game\$Type.h" 'private:' 'private: friend class Application;'
}
Set-TrialCode 'Core\Application.cpp' '#include "Application.h"' ('#include "Application.h"' + [Environment]::NewLine + '#include <fstream>' + [Environment]::NewLine + '#include "../UI/Layout.h"')
Set-TrialCode 'Core\Application.cpp' 'LoadProfile(ProfileStore::DefaultPath());' @'
#include "PlayCheck.inl"
    if (!bReload)
    {
        AppliedSettings.Music = AppliedSettings.Effects = 0;
        if (!Store.SaveSettings(AppliedSettings)) return 54;
    }
    Sound.SetOptions(0, 0);
'@
Set-TrialCode 'Core\Application.cpp' 'FrameTimer.Tick();' @'
        const int Check = Drive();
        if (Check != 0) return Check < 0 ? 0 : Check;
        FrameTimer.Tick();
'@
Set-TrialCode 'Core\Application.cpp' 'GraphicsRenderer.BeginFrame();' @'
        GraphicsRenderer.BeginFrame();
        Microsoft::WRL::ComPtr<ID3D11RenderTargetView> FrameTarget;
        if (!Capture.empty()) GraphicsRenderer.GetDeviceContext()->OMGetRenderTargets(1, FrameTarget.GetAddressOf(), nullptr);
'@
Set-TrialCode 'Core\Application.cpp' 'Result = GraphicsRenderer.EndFrame();' @'
        if (!Capture.empty())
        {
            if (!SaveFrame(FrameTarget.Get())) return 55;
            Capture.clear();
            FrameTarget.Reset();
        }
        Result = GraphicsRenderer.EndFrame();
'@

# 수신하지 않는 로컬 포트를 확보해 오프라인 정산과 재시작을 검사한다.
$Hold = [Net.Sockets.TcpClient]::new()
try {
    $Hold.Client.Bind([Net.IPEndPoint]::new([Net.IPAddress]::Loopback,0))
    $Port = $Hold.Client.LocalEndPoint.Port
    Set-TrialCode 'Core\RankProtocol.h' 'Port = 39215;' "Port = $Port;"
    & $MSBuild "$Work\DietSurvivor.slnx" /p:Platform=x64 /p:Configuration=Release /p:TrackFileAccess=false /m /nologo /v:quiet
    if ($LASTEXITCODE) { throw 'Build failed' }
    $Modes = if ($MenusOnly) { 'menu' } else { 'menu','win','loss','reload' }
    foreach ($Mode in $Modes) {
        Write-Output "Running $Mode"
        $App = Start-Process "$Work\x64\Release\DietSurvivor.exe" -ArgumentList $Mode -WorkingDirectory $Work -WindowStyle Hidden -PassThru
        $Timeout = if ($Mode -eq 'win') { 1260000 } else { 180000 }
        if (!$App.WaitForExit($Timeout)) { $App.Kill(); throw "Timeout - $Mode" }
        if ($App.ExitCode) { throw "Play test failed - $Mode - $($App.ExitCode)" }
        if ($Mode -eq 'menu') {
            if ((Import-Csv "$Work\menu.csv").Count -ne 3) { throw 'Incomplete menu checks' }
            Write-Output 'PASS menu'
            continue
        }
        Get-Content "$Work\$Mode.csv" -Tail 3
        $Last = (Import-Csv "$Work\$Mode.csv" | Select-Object -Last 1).event
        if ($Last -ne $(if ($Mode -eq 'reload') { 'reload' } else { 'restart' })) { throw "Incomplete - $Mode" }
    }
} finally {
    $Hold.Dispose()
}

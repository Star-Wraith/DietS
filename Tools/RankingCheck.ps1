# Debug/Release 게임과 별개로 복사본을 빌드한다. 임시 포트와 DB, 세이브를 사용한다.
param([string] $MSBuild = 'MSBuild.exe')
$ErrorActionPreference = 'Stop'
$Root = Split-Path $PSScriptRoot
$Work = Join-Path $Root ('out\Ranking-' + [guid]::NewGuid().ToString('N').Substring(0, 10))
$Src = Join-Path $Work 'DietSurvivor'
New-Item -ItemType Directory -Path $Src | Out-Null
Write-Output $Work
Copy-Item "$Root\DietSurvivor.slnx" $Work
foreach ($Name in 'Assets','Game','Core','Graphics','Shaders','UI','main.cpp','DietSurvivor.vcxproj') {
    Copy-Item "$Root\DietSurvivor\$Name" $Src -Recurse
}
New-Item -ItemType Directory -Path "$Work\RankingServer" | Out-Null
Copy-Item "$Root\RankingServer\RankingServer.cpp","$Root\RankingServer\RankingServer.vcxproj" "$Work\RankingServer"
Copy-Item "$PSScriptRoot\RankingCheck.inl" "$Src\Core"
function Set-RankingSnippet($File, $Old, $New) {
    $Path = Join-Path "$Src\Core" $File
    $Content = [IO.File]::ReadAllText($Path)
    if (!$Content.Contains($Old)) { throw "Missing marker in $File" }
    [IO.File]::WriteAllText($Path, $Content.Replace($Old, $New), [Text.UTF8Encoding]::new($true))
}
$Local = [Net.IPAddress]::Loopback
$Probe = [Net.Sockets.TcpListener]::new($Local,0)
$Probe.Start()
$Port = $Probe.LocalEndpoint.Port
$Probe.Stop()
Set-RankingSnippet 'RankProtocol.h' 'Port = 39215;' "Port = $Port;"
Set-RankingSnippet 'Application.cpp' '#include "Application.h"' ('#include "Application.h"' + [Environment]::NewLine + '#include "../UI/Layout.h"')
Set-RankingSnippet 'Application.cpp' 'LoadProfile(ProfileStore::DefaultPath());' '#include "RankingCheck.inl"'
& $MSBuild "$Work\DietSurvivor.slnx" /p:Platform=x64 /p:Configuration=Release /p:TrackFileAccess=false /m /nologo /v:quiet
if ($LASTEXITCODE) { throw 'Test build failed' }
$Bin = "$Work\x64\Release"
function Test-RankingGame($Mode) {
    $App = Start-Process "$Bin\DietSurvivor.exe" -ArgumentList $Mode -WorkingDirectory $Bin -WindowStyle Hidden -PassThru
    if (!$App.WaitForExit(20000)) { $App.Kill(); throw "Timeout - $Mode" }
    if ($App.ExitCode) { throw "Game check $Mode failed - $($App.ExitCode)" }
    Write-Output "PASS $Mode"
}
Test-RankingGame 'offline'
foreach ($Mode in 'online','restart') {
    $Server = Start-Process "$Bin\RankingServer.exe" -ArgumentList "$Port check.sqlite3" -WorkingDirectory $Bin -WindowStyle Hidden -PassThru
    try {
        $Ready = $false
        for ($I = 0; $I -lt 60; $I++) {
            if ($Server.HasExited) { throw 'Ranking server failed to start' }
            $Peer = [Net.Sockets.TcpClient]::new()
            try { $Peer.Connect($Local,$Port); $Ready = $true; break }
            catch { Start-Sleep -Milliseconds 50 }
            finally { $Peer.Dispose() }
        }
        if (!$Ready) { throw 'Ranking server startup timeout' }
        # 일부만 도착한 연결 하나가 다른 요청을 가로막지 않아야 한다.
        $Idle = [Net.Sockets.TcpClient]::new()
        try {
            $Idle.Connect($Local,$Port)
            $Idle.GetStream().WriteByte(68)
            $Peer = [Net.Sockets.TcpClient]::new()
            try {
                $Peer.Connect($Local,$Port)
                $Stream = $Peer.GetStream()
                $Stream.ReadTimeout = 1200
                foreach ($Byte in 68,83,1,2,0,2,2,0) { $Stream.WriteByte($Byte) }
                foreach ($Byte in 68,83,1,3,0,2,2,0) {
                    if ($Stream.ReadByte() -ne $Byte) { throw 'Fragmented query failed' }
                }
            } finally { $Peer.Dispose() }
        } finally { $Idle.Dispose() }
        Test-RankingGame $Mode
    } finally {
        if (!$Server.HasExited) { $Server.Kill(); $Server.WaitForExit() }
    }
}
# 가짜 서버가 첫 응답 도중 끊기고 다음 조회에는 응답하지 않는 경우를 검사한다.
$Mock = [Net.Sockets.TcpListener]::new($Local,$Port)
$Mock.Start()
try {
    $App = Start-Process "$Bin\DietSurvivor.exe" -ArgumentList 'offline' -WorkingDirectory $Bin -WindowStyle Hidden -PassThru
    try {
        foreach ($Step in 1,2,3) {
            $Accept = $Mock.AcceptTcpClientAsync()
            if (!$Accept.Wait(6500)) { throw "No request at step $Step" }
            $Peer = $Accept.Result
            try {
                $Stream = $Peer.GetStream()
                $Stream.ReadTimeout = 3500
                if ($Stream.ReadByte() -ne 68) { throw 'Missing request' }
                if ($Step -eq 1) {
                    # 올바른 헤더와 본문 한 바이트까지만 돌려주고 접속을 닫는다.
                    foreach ($Byte in 68,83,1,3,0,2,0) { $Stream.WriteByte($Byte) }
                } elseif ($Step -eq 2) {
                    # 응답을 기다리는 클라이언트가 기한이 지나면 먼저 연결을 닫아야 한다.
                    while ($Stream.ReadByte() -ne -1) {}
                } else {
                    # 허용된 본문 길이를 넘는 응답도 무시해야 한다.
                    foreach ($Byte in 68,83,1,3,255,255) { $Stream.WriteByte($Byte) }
                }
            } finally { $Peer.Dispose() }
        }
        if (!$App.WaitForExit(6000) -or $App.ExitCode) { throw 'Interrupted connection check failed' }
        Write-Output 'PASS disconnect, timeout and invalid length'
    } finally {
        if (!$App.HasExited) { $App.Kill(); $App.WaitForExit() }
    }
} finally { $Mock.Stop() }

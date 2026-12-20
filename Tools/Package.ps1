# Release x64 빌드 후 실행한다. 배포 파일 누락이나 기존 폴더 덮어쓰기를 방지한다.
param([string] $Name = 'DietSurvivor-Day14-1-x64')
$ErrorActionPreference = 'Stop'
if ($Name -notmatch '^[A-Za-z0-9_-]+$') { throw 'Use a simple release name.' }
$Root = Split-Path $PSScriptRoot
$Source = Join-Path $Root 'x64\Release'
$Output = Join-Path $Root "out\$Name"
$Files = 'DietSurvivor.exe','RankingServer.exe','ColorVS.cso','ColorPS.cso','Assets\Textures\DietAtlas.png'
foreach ($File in $Files) {
    if ((Get-Item -LiteralPath (Join-Path $Source $File)).Length -eq 0) { throw "Empty file - $File" }
}
if ((Test-Path $Output) -or (Test-Path "$Output.zip")) { throw 'Choose a new name with -Name.' }
New-Item -Path "$Output\Assets\Textures" -ItemType Directory | Out-Null
foreach ($File in $Files) {
    Copy-Item -LiteralPath (Join-Path $Source $File) -Destination (Join-Path $Output $File)
}
$Guide = @"
DietSurvivor · Release x64
빌드 이름  $Name

압축을 모두 풀고 DietSurvivor.exe를 실행하세요. Assets 폴더와 두 셰이더 파일을 함께 두세요.
Windows x64, DirectX 11과 Shader Model 5.0 지원 장치, Microsoft Visual C++ v14 x64 런타임이 필요합니다.

1~3으로 슬롯을 선택하고 처음에는 이름을 입력한 뒤 Enter를 누르세요.
타이틀에서 Enter로 시작합니다. WASD나 방향키로 이동하고 Space로 구릅니다.
공격은 자동입니다. 레벨업 시 1~3으로 카드를 선택하세요. P 또는 Esc로 일시정지합니다.

로컬 랭킹은 선택 기능입니다. 같은 PC에서 RankingServer.exe를 먼저 실행해 두세요.
승리나 패배 시 닉네임과 이번 판 기록을 등록합니다. 등록 중에는 종료를 기다려 주세요.
타이틀 K로 랭킹을 열고 1~3으로 난이도 선택, F5로 새로고침, Esc로 돌아갑니다.
서버 종료는 콘솔에서 Ctrl+C입니다. 서버가 없을 때 끝낸 판은 나중에 자동 등록되지 않습니다.
Ranking.sqlite3는 슬롯과 독립적이므로 슬롯을 지워도 기존 랭킹은 남습니다.

저장 데이터는 %LOCALAPPDATA%\DietSurvivor에 있습니다.
개발 버전과 같은 저장 폴더를 사용합니다. 기존 기록이 있으면 별도 슬롯을 선택하세요.
"@
$Guide | Set-Content -LiteralPath "$Output\Readme.txt" -Encoding UTF8
Compress-Archive -LiteralPath $Output -DestinationPath "$Output.zip" -CompressionLevel Optimal
Get-Item -LiteralPath "$Output.zip" | Select-Object FullName,Length

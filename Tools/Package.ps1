# Release x64 빌드 후 실행한다. 배포 파일 누락이나 기존 폴더 덮어쓰기를 방지한다.
param([string] $Name = 'DietSurvivor-Windows-x64')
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
DietSurvivor  |  플레이 가이드
Windows x64  ·  $Name
=============================================================

1. 처음 실행할 때
   ZIP 전체를 쓰기 가능한 폴더에 풀고 DietSurvivor.exe를 실행하세요.
   서버 없이 혼자서도 끝까지 플레이하고 진행 기록을 저장할 수 있습니다.

   ① 1~3으로 슬롯을 선택하세요. 새 슬롯에서는 닉네임을 입력하고
      Enter를 누르세요. 빈칸으로 확정하면 기본 이름을 사용합니다.
   ② 타이틀에서 Enter를 눌러 시작하세요. 공격은 자동입니다.
   ③ 음식 군단을 피해 15분을 버틴 뒤 대형 햄버거를 처치하면 승리합니다.

2. 조작
   이동          WASD 또는 방향키
   구르기        Space  |  멈춰 있으면 마지막 이동 방향으로 구릅니다.
   일시정지      P 또는 Esc  |  다시 누르면 이어집니다.
   강화 선택     1~3 또는 카드 클릭  |  R로 남은 리롤을 사용합니다.
   결과 화면     R 재시작  /  T 타이틀  /  Q 종료 확인

   타이틀 메뉴는 마우스로도 선택할 수 있습니다.
   G 훈련 상점  /  D 난이도  /  O 설정  /  L 슬롯 변경
   B 도감       /  H 기록    /  K 로컬 랭킹

3. 첫 판에서 시도해 보세요
   · 파란 구슬로 레벨을 올리고 무기와 패시브를 선택하세요.
   · 커다란 엘리트가 떨어뜨리는 상자는 강화 기회를 1~3번 줍니다.
   · 토마토를 5레벨로 키우고 단백질 쉐이크를 얻은 뒤 상자를 여세요.
     진화 무기인 폭발 토마토는 상자에서만 후보로 나옵니다.
   · 모은 골드로 훈련 상점에서 추가 목숨이나 리롤을 구매하세요.
   · 보통을 클리어하면 어려움이, 어려움을 클리어하면 지옥이 열립니다.

4. 저장과 설정
   저장 위치    %LOCALAPPDATA%\DietSurvivor
   위 경로를 파일 탐색기의 주소창에 붙여 넣으면 열립니다.
   개발 버전도 같은 폴더를 사용합니다. 기존 기록을 유지하려면 빈 슬롯을 고르세요.
   슬롯 오른쪽 위의 X를 누르고 삭제를 확정하면 해당 진행 기록이 사라집니다.
   세 슬롯이 공유하는 환경 설정과 서버에 등록된 랭킹은 유지됩니다.
   음량은 조절하면서 미리 들을 수 있습니다. 변경을 저장하려면 적용을 누르세요.

5. 로컬 랭킹을 사용하려면
   같은 PC에서 RankingServer.exe를 먼저 실행하고 콘솔을 열어 두세요.
   승패가 결정되면 닉네임과 이번 판 기록을 등록합니다. 등록 결과를 기다려 주세요.
   타이틀에서 K를 누른 뒤 1~3으로 난이도를 선택하세요. F5로 새로고침하고
   Esc로 돌아갑니다. 서버를 종료할 때는 서버 콘솔에서 Ctrl+C를 누르세요.
   서버가 꺼져 있을 때 끝낸 판은 나중에 자동으로 등록되지 않습니다.

6. 실행이 되지 않을 때
   · Windows x64와 DirectX 11, Shader Model 5.0 지원 그래픽 장치가 필요합니다.
   · VCRUNTIME 또는 MSVCP 관련 오류가 나면 Microsoft Visual C++ v14
     재배포 가능 패키지(x64)를 설치하세요. 런타임은 ZIP에 포함되어 있지 않습니다.
   · 화면이 열리지 않으면 ZIP을 새 폴더에 다시 풀고 아래 파일을 확인하세요.
     DietSurvivor.exe 옆에 ColorVS.cso, ColorPS.cso와 Assets 폴더가 필요합니다.
     Assets\Textures\DietAtlas.png의 위치와 이름을 유지하세요.
"@
$Guide | Set-Content -LiteralPath "$Output\Readme.txt" -Encoding UTF8
Compress-Archive -LiteralPath $Output -DestinationPath "$Output.zip" -CompressionLevel Optimal
Get-Item -LiteralPath "$Output.zip" | Select-Object FullName,Length

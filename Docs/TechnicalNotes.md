# DietSurvivor 기술 문서

[게임 소개와 실행 방법](../README.md) · [충돌](#충돌) · [렌더링](#렌더링) · [성능 측정](#성능-측정) · [스레드](#스레드) · [성장과 저장](#성장과-저장) · [랭킹](#랭킹) · [검증과 디버깅](#검증과-디버깅)

적이 몰리는 후반에도 **같은 투사체가 같은 적을 맞히고, 같은 순서로 그려지는가?** 이를 확인하기 위해 전투 상태를 고정하고 충돌 후보 수, CPU 경과 시간, 스프라이트 제출 횟수를 따로 측정했다. 최적화의 정확성은 최초 명중 결과와 렌더 타깃의 픽셀을 비교해 확인했다.

| 결정 | 근거 | 적용 범위 |
| --- | --- | --- |
| 공간 격자 채택 | 1,000마리 장면에서 이동 원 검사 97.1% 감소 | 투사체·범위 공격의 후보 검색 |
| 인스턴싱 채택 | 같은 장면에서 프레임당 평균 684.77회에서 1회로 제출 감소 | 같은 텍스처를 연속 사용한 Direct3D 스프라이트 |
| 적 갱신 단일 스레드 유지 | 60Hz 간격에서 4스레드 이득이 중앙값 기준 4µs | 병렬 버전은 측정 도구에서만 실행 |
| 로딩·랭킹 작업 분리 | CPU 디코딩은 그래픽 초기화와 겹치고 네트워크 응답은 완료 후 처리 | 시작 시 PNG 한 장과 선택형 로컬 랭킹 |

## 한 프레임의 흐름

[main.cpp](../DietSurvivor/main.cpp)에서 COM을 초기화하고 [Application::Run](../DietSurvivor/Core/Application.cpp)이 창과 그래픽 장치를 준비한다. 매 프레임 Win32 메시지 처리 후 입력을 읽는다. [Timer](../DietSurvivor/Core/Timer.cpp)는 측정용 실제 시간과 최대 0.1초로 제한한 게임 갱신 시간을 구분한다.

| 담당 | 읽거나 변경하는 상태 |
| --- | --- |
| [Window](../DietSurvivor/Core/Window.cpp) · [Input](../DietSurvivor/Core/Input.cpp) | 키를 누른 순간과 유지 상태, 마우스를 누르고 놓은 좌표, 포커스 상실을 기록한다. UI 입력은 1280×720 기준의 논리 좌표로 되돌린다. |
| [Application](../DietSurvivor/Core/Application.h) · [UpdateControls](../DietSurvivor/Core/ApplicationControls.cpp) | 메뉴와 확인창을 우선 처리한다. 타이틀, 일시정지, 사망, 승리, 강화 선택, 보스전·일반 전투 순으로 상태를 판별한다. |
| [Player](../DietSurvivor/Game/Player.cpp) · [World](../DietSurvivor/Game/World.cpp) | 이동·구르기·피격을 처리한다. 플레이어를 따라가는 카메라는 맵 끝에서 멈춘다. |
| [EnemyManager](../DietSurvivor/Game/EnemyManager.cpp) · [Enemy](../DietSurvivor/Game/Enemy.cpp) | 웨이브, 소환, 적 탄환과 명중 이벤트를 관리한다. 개별 적은 이동과 공격 상태를 갱신한다. |
| [ProjectileManager](../DietSurvivor/Game/ProjectileManager.cpp) · [WeaponManager](../DietSurvivor/Game/WeaponManager.cpp) | 기존 탄을 먼저 이동시킨 뒤 이번 프레임의 발사와 범위 공격을 계산한다. 새로 발사한 탄은 다음 프레임부터 이동한다. |
| [FieldItems](../DietSurvivor/Game/FieldItems.cpp) · [PickupManager](../DietSurvivor/Game/PickupManager.cpp) | 기물·특수 아이템·상자와 경험치·골드를 구분한다. 기존 전리품 수거 후 처치 이벤트에서 새 구슬을 생성한다. |

`UpdatePlaying`에서만 생존 시간을 누적한다. 카드 선택과 일시정지 중에도 메시지와 화면 처리는 계속된다. 보스가 살아 있으면 선택이 끝난 뒤 보스전으로 복귀한다. 전투 판정에는 월드 좌표를 쓰고 카메라 흔들림은 렌더링용 뷰에만 적용한다.

## 충돌

### 풀에서 적을 제거해도 인덱스가 맞아야 한다

[TObjectPool](../DietSurvivor/Core/ObjectPool.h)은 객체 배열과 사용 가능한 인덱스, 활성 인덱스를 따로 둔다. 현재 적 풀은 1,000개, 플레이어 투사체 풀은 100개다. `Acquire`는 빈 인덱스를 하나 꺼내고, 여유가 없으면 실패를 기록한다. `ReleaseAt`은 활성 배열의 마지막 인덱스를 빈자리에 옮겨 중간 원소를 당기는 비용을 없앤다.

예를 들어 활성 순서가 A, B, C일 때 B를 처치하면 C의 활성 인덱스가 2에서 1로 바뀐다. `DamageEnemyAt`은 풀에 반환하기 전에 [TEnemyGrid::Remove](../DietSurvivor/Game/EnemyGrid.h)로 B의 노드를 무효화하고 C의 인덱스를 갱신한다. 그래서 같은 프레임의 다음 탄도 C를 찾을 수 있다. 여러 적에게 피해를 주는 `DamageArea`는 큰 인덱스부터 처리해 옮겨진 적에게 같은 공격을 다시 적용하지 않는다.

### 어디까지 순회하는가

1. 적이 이동하거나 새로 소환되면 격자를 무효화한다. 이후 첫 `Candidates` 요청이 활성 적을 한 번 순회해 중심을 128px 셀에 등록한다. 다음 공격들은 유효한 격자를 재사용한다.
2. `FAttackBounds`로 투사체의 시작 원과 끝 원을 감싼다. 적의 중심이 이 경계 밖에 있어도 큰 적의 몸체가 걸칠 수 있어 적의 최대 반지름만큼 검색 범위를 넓힌다.
3. 32×32 버킷에 연결된 적의 활성 인덱스를 64비트 단위 비트셋으로 모은다. 먼 셀이 같은 버킷에 대응하면 불필요한 후보가 늘 수 있다. 실제 충돌 여부는 각 후보의 원으로 다시 검사한다.
4. `FindFirstHit`은 작은 인덱스부터 확인해 가장 이른 충돌을 고른다. 시간이 같으면 먼저 검사한 적을 유지한다. 적이 한곳에 몰리거나 공격 범위가 크면 후보 수도 다시 늘어난다.

**유도 당근의 표적 검색과 충돌 검색은 다르다.** `FindTarget`은 생성 시 부여한 `SpawnId`로 기존 표적을 찾고, 사라졌으면 `FindNearestEnemy`로 다시 선택한다. 두 함수는 활성 적을 순회한다. 이후 `Track`으로 진행 방향을 바꾸고 실제로 이동한 한 프레임의 구간만 격자에 질의한다. 앞으로 휘어질 전체 경로를 예측할 필요가 없다.

### 빠른 투사체가 적을 통과하는 경우

[Collision::SweepCircle](../DietSurvivor/Game/Collision.h)은 투사체의 시작점에서 끝점까지 이동하는 동안 두 원이 처음 닿은 비율 `t`를 반환한다. 예를 들어 중심이 0에서 100까지 이동하고 적 중심이 60, 반지름 합이 10이면 양 끝점에서는 겹치지 않아도 50에서 닿는다. 이때 `t = 0.5`다.

이동 벡터를 D, 적 중심에서 시작점까지의 벡터를 M, 반지름 합을 R로 둔다. 아래의 B는 일차항 계수의 절반이다.

```math
\begin{aligned}
\lVert M+tD\rVert^2 &= R^2 \\
A &= D\cdot D,\quad B=M\cdot D,\quad C=M\cdot M-R^2 \\
At^2 + 2Bt + C &= 0 \\
t_\mathrm{first} &= \frac{-B-\sqrt{B^2-AC}}{A}
\end{aligned}
```

시작부터 겹치면 0을 반환한다. 그 외에는 거의 움직이지 않거나 멀어지는 경우, 판별식이 음수인 경우, 최초 충돌이 구간 [0, 1] 바깥인 경우를 제외한다. 이 함수에서 대상 원은 고정된다. 일반 투사체 검사는 그 프레임에 갱신한 적의 위치를 사용한다.

## 렌더링

[Application::Render](../DietSurvivor/Core/Application.cpp)는 배경과 전투 효과, 캐릭터, 화면 UI의 합성 순서에 따라 Direct2D와 Direct3D 11을 전환한다.

| 순서 | 처리 | 구현 |
| --- | --- | --- |
| 1 | 카메라 원점을 빼고 공원, 전리품, 필드 아이템, 공격 예고, 무기 효과를 그린다. | [WorldRenderer](../DietSurvivor/Graphics/WorldRenderer.cpp) · [DrawField](../DietSurvivor/Core/ApplicationField.cpp) |
| 2 | Direct2D 그리기를 끝내고 렌더 타깃을 다시 바인딩한다. 화면 안의 적과 플레이어를 스프라이트로 제출한다. | [Renderer](../DietSurvivor/Graphics/Renderer.cpp) · [EnemyRenderer](../DietSurvivor/Graphics/EnemyRenderer.cpp) |
| 3 | Direct2D로 돌아와 체력, 피해 숫자, 획득 문구를 월드에 그린다. 변환을 초기화한 다음 HUD 또는 메뉴를 그린다. | [CombatEffects](../DietSurvivor/Graphics/CombatEffects.cpp) · [DrawHUD](../DietSurvivor/Core/ApplicationHUD.cpp) |
| 4 | `Present(1, 0)`으로 완성된 프레임을 표시한다. | [Renderer::EndFrame](../DietSurvivor/Graphics/Renderer.cpp) |

[SpriteRenderer](../DietSurvivor/Graphics/SpriteRenderer.cpp)는 공통 사각형과 개별 스프라이트의 위치·크기·UV·피격 강도를 서로 다른 입력 슬롯으로 전달한다. [정점 셰이더](../DietSurvivor/Shaders/ColorVS.hlsl)가 사각형을 변환하고 [픽셀 셰이더](../DietSurvivor/Shaders/ColorPS.hlsl)가 아틀라스를 샘플링한다.

같은 텍스처를 쓰는 연속 요청은 최대 2,048개씩 모은다. 텍스처가 바뀌거나 버퍼가 차거나 제출이 끝나면 `Flush`에서 인스턴스 데이터를 한 번에 쓰고 `DrawIndexedInstanced`를 호출한다. 반투명 가장자리의 합성 순서를 지키기 위해 임의로 재정렬하지 않는다. 텍스처나 제출량이 달라지면 호출도 늘어난다.

**화면에서의 우선순위와 획득 순서**도 분리했다. 일반 아이템은 플레이어에서 멀수록 작게 그리고 상자는 마지막에 원래 크기로 그린다. 수거 판정은 원래 위치와 충돌 반경을 사용한다. [같은 전투의 변경 전](Day142FieldBefore.png) · [변경 후](Day142FieldAfter.png)

## 성능 측정

### 재현 조건

[Benchmark.ps1](../Tools/Benchmark.ps1)이 기준 커밋 `c31206b`와 작업 트리의 복사본을 만든다. [CombatBenchmark.inl](../Tools/CombatBenchmark.inl)은 Release x64, 1280×720, 숨긴 창에서 적 7종 500마리 또는 1,000마리와 투사체 100개를 배치한다. 탄은 중심에서 등각도로 발사하고 고정 간격 1/60초로 갱신한다. 개체 수를 유지하기 위해 추가 생성, 명중 피해 처리와 탄환 회수를 생략한다.

12프레임 예열 뒤 같은 초기 상태에서 48프레임씩 세 번 측정했다. 아래는 조건별 144프레임의 산술평균이다. [DAY 14-3 재측정 CSV](Day143Benchmark.csv)에서 소수점을 반올림했다.

| 적 수 | 단계 | CPU 갱신 ms | CPU 렌더 ms | 프레임 ms | 이동 원 검사/프레임 | D3D 스프라이트 호출/프레임 |
| ---: | --- | ---: | ---: | ---: | ---: | ---: |
| 500 | Base | 0.266 | 2.340 | 16.678 | 32,002.4 | 342.96 |
| 500 | Grid | 0.077 | 2.436 | 16.679 | 946.0 | 342.96 |
| 500 | Batch | 0.079 | 2.120 | 16.679 | 946.0 | 342.96 |
| 500 | Instance | 0.080 | 2.137 | 16.679 | 946.0 | 1 |
| 1,000 | Base | 0.354 | 3.209 | 16.678 | 42,910.5 | 684.77 |
| 1,000 | Grid | 0.140 | 3.237 | 16.678 | 1,249.6 | 684.77 |
| 1,000 | Batch | 0.154 | 2.711 | 16.678 | 1,249.6 | 684.77 |
| 1,000 | Instance | 0.128 | 2.664 | 16.679 | 1,249.6 | 1 |

- **Base → Grid** — 기준 구현에서 적 관리와 격자 관련 파일만 교체했다. 1,000마리에서 `FindFirstHit` 안의 `SweepCircle` 호출은 97.1%, 적 이동·행동과 탄 이동·최초 명중 검색을 합친 CPU 시간은 60.4% 감소했다. 검사 횟수와 갱신 시간의 감소율은 다르다.
- **Batch → Instance** — 두 단계 모두 현재의 컬링과 일괄 업로드를 사용한다. Batch는 업로드 후 한 개씩 그리며 Instance는 묶음으로 그린다. 500마리에서는 오히려 Instance의 CPU 렌더 시간이 약간 길었다. [이전 측정](Day12Benchmark.csv)과 [반복 측정](Day12Repeat.csv)에서도 시간 범위가 겹쳤다. 제출 횟수 감소와 화면 일치를 근거로 인스턴싱을 유지했다.
- **측정 한계** — CPU 렌더 시간은 `BeginFrame`부터 `Render` 반환까지이고, 프레임 시간에는 `Present` 대기가 포함된다. Direct2D 호출은 스프라이트 호출 수에서 제외했다. 이 결과로 GPU 단독 시간이나 일반 플레이의 FPS 향상률을 추정할 수 없다. 이전 측정과 이번 재측정의 CPU 수치는 각각의 CSV 안에서 비교한다.

### 결과가 같은지 확인하는 방법

적 수별로 4,000개 이동 경로의 최초 명중을 전수 검사 결과와 비교한다. 이어서 네 단계의 명중 인덱스·시각 누적값(`hit_hash`)과 마지막 프레임 픽셀 체크값(`pixel_hash`)을 대조한다. 장면을 읽어 오는 대기 시간은 측정에서 제외한다. 두 적 수 모두 네 단계의 두 값이 각각 일치했다. 모든 프레임의 픽셀을 비교한 것은 아니다.

## 스레드

### 적용한 작업

[TaskPool.h](../DietSurvivor/Core/TaskPool.h)의 `TTaskPool`은 대기열에서 작업을 꺼낸 뒤 잠금을 풀고 실행한다. `std::packaged_task`가 반환값이나 예외를 보관한다. 메인 스레드는 `TryTakeCompleted`로 완료된 작업의 `future`를 가져온다.

- **로딩** — `InitializeGraphics`에서 작업 스레드 하나가 [Texture::DecodeAtlas](../DietSurvivor/Graphics/Texture.cpp)로 PNG를 읽어 WIC로 PBGRA 픽셀을 준비한다. 그동안 메인 스레드는 장치와 셰이더를 초기화하고 결과가 준비되면 텍스처를 업로드한다. 취소는 작업 중단 요청과 디코딩 구간 사이의 검사로 처리한다.
- **랭킹** — [RankClient](../DietSurvivor/Core/RankClient.cpp)는 전용 작업 스레드 하나에서 등록과 조회를 요청 순서대로 실행한다. 메인 스레드는 매 프레임 `Poll`에서 완료 여부만 확인하고, 여러 요청이 남아 있으면 이전 응답을 화면에 반영하지 않는다.

[로딩 측정 기록](Day13Loading.csv)에서 그래픽 초기화 구간의 전체 소요 시간 중앙값은 디코딩을 먼저 끝낸 경우 203.54ms, 두 작업을 겹친 경우 193.36ms였다. 각 10회 측정이며 파일 캐시를 비우지 않았다. 두 범위가 겹치므로 첫 실행에서 항상 10.18ms를 절약한다고 볼 수 없다.

### 실험에만 남긴 적 병렬 갱신

[EnemyParallelCheck.cpp](../Tools/EnemyParallelCheck.cpp)는 적 배열을 겹치지 않는 구간으로 나누고 메인 스레드도 한 구간을 처리한다. 구간별 공격 명령을 별도로 모은 뒤 모든 구간이 끝나면 순서대로 반영한다. 단일 스레드와 2·4스레드 결과를 총 7,200프레임 대조했다.

[원본 CSV](Day13EnemyParallel.csv)의 실행 순서 여섯 가지에 대해 회차별 중앙값과 p95의 중앙값을 각각 구했다. 단위는 µs다. p95는 측정 프레임의 95%가 그 시간 이내에 끝나는 지점이다. 측정 대상은 작업 제출과 대기를 포함한 `EnemyManager::Update`다.

| 실행 조건 | 1스레드 중앙값 / p95 | 2스레드 중앙값 / p95 | 4스레드 중앙값 / p95 |
| --- | ---: | ---: | ---: |
| 연속 · 160마리 | 8.9 / 9.4 | 14.65 / 21.15 | 14.5 / 22 |
| 연속 · 500마리 | 28.4 / 31.75 | 28.825 / 54 | 24.775 / 47.25 |
| 연속 · 1,000마리 | 56.35 / 61.95 | 44.75 / 87.35 | 33.8 / 67.5 |
| 60Hz 간격 · 1,000마리 | 88.325 / 131.1 | 91.25 / 127 | 84.325 / 124.8 |

연속 실행에서 1,000마리는 4스레드의 중앙값이 짧았지만 p95가 길었다. 160마리에서는 단일 스레드가 두 지표 모두 앞섰다. 프레임 사이에 대기 시간을 둔 60Hz 실험에서 4스레드의 중앙값 이득은 4µs로, 프레임 예산 16.67ms의 약 0.024%였다. 이 환경에서는 전투 내내 별도 작업 스레드와 동기화 경로를 유지할 근거가 약했다.

## 성장과 저장

[UpgradeData.h](../DietSurvivor/Game/UpgradeData.h)에 무기별 최대 레벨과 연계 패시브를 정의한다. [UpgradeManager](../DietSurvivor/Game/UpgradeManager.cpp)는 무기 5레벨, 연계 패시브 보유, 미진화 여부를 검사한다. [ApplicationUpgrades.cpp](../DietSurvivor/Core/ApplicationUpgrades.cpp)가 상자 선택임을 전달한 경우에만 최대 레벨 무기를 진화 후보로 허용한다. 후보를 섞은 뒤 진화 가능한 항목을 우선 배치한다.

| 무기 | 연계 패시브 | 진화 | 달라지는 공격 |
| --- | --- | --- | --- |
| 토마토 | 단백질 쉐이크 | 폭발 토마토 | 폭발 후 파편 4개 |
| 양배추 | 운동화 | 양배추 태풍 | 잎 3개 공전과 주기적인 태풍 |
| 비타민 | 헬스 장갑 | 종합 비타민 | 2차 파동으로 일반 적 기절 |
| 주사기 | 물통 | 슈퍼 주사기 | 관통 분열과 중독 |
| 당근 | 스마트워치 | 유도 당근 | 최대 3발 발사와 처치 후 재추적 |
| 브로콜리 | 운동 가방 | 채소 농장 | 지속 피해 범위 확대와 감속 |

[FinishRun](../DietSurvivor/Core/ApplicationMenu.cpp)은 결과 화면에서 반복 호출될 수 있다. `Loot.SettleRun()`이 처음 한 번만 정산을 허용하므로 골드, 전적, 결과음과 랭킹 등록이 중복되지 않는다. 로컬 저장을 먼저 시도하고 그 뒤에 랭킹 요청을 보낸다.

[ProfileStore](../DietSurvivor/Game/Profile.cpp)는 슬롯별 진행 기록과 공용 설정을 파일로 분리한다. 정상 이전 슬롯의 백업을 두고 임시 파일을 쓴 뒤 `MoveFileExW`로 교체한다. [설정 화면](../DietSurvivor/Core/ApplicationControls.cpp)은 편집값과 적용값을 구분한다. 음량은 미리 듣고 취소하면 적용값으로 돌아간다. 표시 모드는 확인하지 않으면 15초 뒤 원래 설정으로 복구한다.

## 랭킹

[RankProtocol.h](../DietSurvivor/Core/RankProtocol.h) · [RankSocket.cpp](../DietSurvivor/Core/RankSocket.cpp) · [RankingServer.cpp](../RankingServer/RankingServer.cpp)

1. 클라이언트가 같은 PC의 `127.0.0.1:39215`로 연결한다. 연결당 요청과 응답은 각각 하나다. 등록에는 닉네임, 난이도, 승패, 생존 시간과 처치 수를 담는다.
2. TCP는 메시지 경계를 보장하지 않으므로 6바이트 헤더를 먼저 읽고 본문 길이를 검증한다. 헤더는 `DS`, 버전, 메시지 종류, 2바이트 본문 길이로 구성한다. 정수는 상위 바이트부터 기록하고 일부만 송수신되면 나머지를 반복 처리한다. 논블로킹 소켓과 `select`를 사용하며 네트워크 기한은 1.5초다.
3. 서버는 작업 스레드 4개로 접속을 처리한다. 하나의 SQLite 연결은 뮤텍스로 보호하고 SQL 값은 매개변수로 바인딩한다. 난이도별 상위 8판을 반환한다. 승리를 먼저 배치하고 승리는 짧은 시간순, 패배는 긴 시간순으로 정렬한다. 동률이면 처치 수가 많은 순, 이후 등록 순이다.
4. 등록 직후 응답이 끊기면 서버가 이미 저장했는지 알 수 없다. 자동 재전송으로 중복 기록을 만들지 않도록 재등록은 하지 않는다. F5는 조회만 수행한다. 로컬 시연용으로, 서버는 실제 전투를 재현해 검증하지 않는다.

## 검증과 디버깅

### 실제로 해결한 문제

| 증상 | 원인을 좁힌 방법 | 수정과 확인 |
| --- | --- | --- |
| `Renderer.cpp`가 중복 출력을 만들고 소스를 찾지 못함 | 물리 경로, [프로젝트의 컴파일 목록](../DietSurvivor/DietSurvivor.vcxproj), [솔루션 탐색기 필터](../DietSurvivor/DietSurvivor.vcxproj.filters)를 대조했다. | 루트의 잘못된 등록을 제거하고 `Graphics\Renderer.cpp`만 남겼다. 입력 파일도 실제 위치인 `Core`에 맞췄다. |
| 작업 디렉터리가 달라지면 리소스를 찾기 어려움 | 실행 파일 경로와 현재 디렉터리를 구분해 PNG와 셰이더 탐색 코드를 확인했다. | [Application](../DietSurvivor/Core/Application.cpp)과 [ColorShader](../DietSurvivor/Graphics/ColorShader.cpp)가 `GetModuleFileNameW`로 실행 파일의 부모 경로를 구한다. 다른 작업 폴더에서 압축 해제본을 실행해 확인했다. |
| HUD 변경 후 네 단계의 화면 검사가 실패함 | 명중 체크값은 모두 같았지만 픽셀 체크값이 Base·Grid와 Batch·Instance 두 그룹으로 갈렸다. 구버전과 현재의 웨이브 패널 불투명도 차이를 확인했다. | [비교 도구](../Tools/Benchmark.ps1)에서 구버전 복사본의 해당 패널 불투명도만 86%에서 96%로 맞췄다. 기존 픽셀 비교를 유지한 채 두 적 수 모두 다시 통과했다. |

### 직접 재현하기

[빌드 환경](../README.md#소스-빌드)을 준비하고 Visual Studio x64 개발자 PowerShell에서 저장소 루트를 연다. 아래 명령은 각각 독립적으로 실행할 수 있다. 임시 결과물은 `out`에 생성된다. 네 단계 성능 비교에는 Git과 기준 커밋 `c31206b`를 포함한 이력이 필요하다.

| 명령 | 확인할 결과 |
| --- | --- |
| `.\Tools\Benchmark.ps1` | 적 500·1,000마리별 네 단계의 `results.csv`. 같은 적 수에서 명중 또는 픽셀 체크값이 다르면 실패한다. |
| `.\Tools\EnemyParallelCheck.ps1` | 복사본에만 병렬 분기를 삽입한다. 결과 일치 여부와 `EnemyParallel.csv`를 확인한다. |
| `.\Tools\BalanceCheck.ps1` | 난이도 3종 × 영구 훈련 유무 × 시드 6개로 36판을 빠르게 실행한다. [밸런스 조정 전후 CSV](Day13Balance.csv) |
| `.\Tools\RankingCheck.ps1` | 임시 포트·DB·슬롯으로 미연결, 등록·조회, 서버 재시작, 중단·시간 초과·잘못된 길이를 검사한다. |
| `.\Tools\PlayCheck.ps1 -MenusOnly` | 설정 변경 취소·적용, 포커스 이탈, 슬롯 삭제와 다른 슬롯 보존을 확인한다. |
| `.\Tools\PlayCheck.ps1` | 메뉴 검사와 실제 시간 전투를 수행한다. 15분 생존 외에 보스전·카드 선택·패배 검사 시간이 추가된다. |

[정상 속도 QA 기록](Day14Play.csv)에는 자동 입력으로 훈련을 최대로 올린 보통 난이도 승리와 무훈련 제자리 패배가 담겨 있다. 승리 시 게임 시간은 922.619초, 검사 시작 후 경과 시간은 951.625초였다. 카드 선택과 일시정지 중에는 생존 시간이 멈춘다. 이 두 판은 진행·정산·재시작을 확인한 사례이며 승률 표본으로 사용하지 않는다.

[실행과 조작](../README.md) · [단계별 검증 기록](../ROADMAP.md) · [코딩 규칙](../CODING_CONVENTIONS.md)

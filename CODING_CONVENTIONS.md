# DietSurvivor 코딩 규칙

DietSurvivor의 C++와 HLSL에서는 언리얼 스타일을 참고해 다음과 같이 이름을 짓는다. 새 기능을 추가할 때도 같은 규칙을 사용한다.

## 이름 짓기

| 대상 | 규칙 | 프로젝트 예시 |
| --- | --- | --- |
| 클래스와 파일 | PascalCase로 쓰고 클래스 이름을 파일명으로 사용한다. | `Player`, `Player.h`, `Player.cpp` |
| 함수 | 동작이나 질문이 드러나는 PascalCase를 사용한다. | `StartRoll()`, `IsActive()`, `GetMaxHP()` |
| 멤버 변수, 지역 변수, 매개변수 | 단어마다 첫 글자를 대문자로 쓴다. | `MoveSpeed`, `Distance`, `DeltaTime` |
| 상수 | 일반 변수와 같은 PascalCase를 사용한다. | `RollDuration`, `MaxDeltaTime` |
| bool 변수 | 소문자 `b`를 앞에 붙인다. | `bIsActive`, `bWasDown` |
| 구조체 | 타입 이름에 `F`를 붙인다. | `FDirection`, `FColorVertex`, `FSpriteConstantBuffer` |
| 열거형 | 타입 이름에 `E`를 붙이고 열거 값은 PascalCase로 쓴다. | `EMovementState::Rolling` |
| 약어 | 프로젝트에서 쓰는 표기를 유지한다. | `HP`, `MaxHP`, `FPS`, `UV`, `SRV` |

일반 C++ 클래스에는 언리얼 엔진의 상속 관계를 나타내는 `A`, `U`를 붙이지 않는다. 타입과 변수의 이름이 겹치면 변수 이름에 역할을 담는다.

```cpp
Input InputSystem;
Window MainWindow{ InputSystem };
Player MainPlayer;
Enemy TestEnemy;
EMovementState MovementState = EMovementState::Normal;
```

## 클래스 선언 순서

- 접근 지정자는 `public:` → `protected:` → `private:` 순으로 각각 한 번만 쓴다. 해당하는 멤버가 없는 구역은 생략한다.
- 각 구역에서는 내부 열거형과 구조체, 생성자와 소멸자, 일반 멤버 함수, 조회·설정 함수, 정적 상수, 멤버 변수 순으로 선언한다.
- 같은 접근 권한 안에서는 빈 줄과 역할을 설명하는 주석으로 묶음을 구분한다.
- 멤버 변수는 선언 순서대로 초기화된다. 예를 들어 [Application.h](DietSurvivor/Core/Application.h)에서는 `InputSystem`을 먼저 선언하고, 이를 참조하는 `MainWindow`를 그 뒤에 선언한다.

## 매개변수와 멤버 구분

- 멤버나 타입과 이름이 겹치는 입력에는 `In`을 붙인다. `StartX`, `DeltaTime`처럼 의미가 분명하면 그대로 쓴다.
- 함수가 결과를 채워 주는 출력 전용 참조나 포인터에는 `Out`을 붙인다. 예를 들어 위치를 돌려주는 매개변수는 `float& OutX`로 쓴다.
- bool 변수에는 `b`를 붙이고, bool을 반환하는 함수는 질문 형태로 짓는다. 예를 들어 `IsActive()`는 `bIsActive`를 반환한다.

[Enemy.cpp](DietSurvivor/Game/Enemy.cpp)의 `Spawn`은 입력과 저장할 멤버를 다음처럼 구분한다.

```cpp
X = StartX;
Y = StartY;
Width = InWidth;
Height = InHeight;
MoveSpeed = InMoveSpeed;
MaxHP = InMaxHP;
HP = InMaxHP;
bIsActive = true;
```

## 외부 API와 셰이더

- Win32, DirectX, 표준 라이브러리에서 정의한 이름은 원래 표기를 유지한다. `Message.wParam`, `WindowClass.hInstance`, `Pixels.data()`의 멤버 이름이 대표적이다.
- 진입점 `wWinMain`과 HLSL의 `main`, 시맨틱과 레지스터 슬롯은 해당 API와 프로젝트 설정을 따른다.
- 셰이더에서도 직접 정의한 구조체는 `FVertexInput`, `FPixelInput`처럼 쓴다. 입력 레이아웃을 수정할 때는 [정점 구조체](DietSurvivor/Graphics/ColorShader.h), [입력 레이아웃](DietSurvivor/Graphics/ColorShader.cpp), [정점 셰이더](DietSurvivor/Shaders/ColorVS.hlsl)의 자료형, 오프셋과 시맨틱을 함께 확인한다.

## 새 코드를 작성할 때

- 클래스 선언 위에 한국어 주석으로 클래스의 역할과 주요 책임을 적는다.
- 헤더 선언과 소스 정의에서 같은 매개변수 이름을 사용한다.
- 이름만 정리하는 변경은 기능 변경과 구분하고, 참조하는 코드까지 갱신한 뒤 x64 Debug와 Release 빌드를 확인한다.

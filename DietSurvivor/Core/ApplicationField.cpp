#include "Application.h"
#include <algorithm>
#include <cmath>
#include <cwchar>
#include <iterator>

namespace
{
    constexpr float Tau = 6.283185f;

    // 목재 보급품과 금속 테두리 보물상자를 구분한다. 개봉할 때만 뚜껑을 위로 올린다.
    void Box(Renderer& Canvas, float X, float Y, float S, UINT32 Trim, float Open = 0)
    {
        const auto Rect = [&](int A, int B, int W, int H, UINT32 Ink)
        {
            Canvas.DrawUIRect(X + A * S, Y + B * S, W * S, H * S, Ink);
        };
        Rect(-10, -1, 20, 10, 0x251937);
        Rect(-9, 0, 18, 8, 0x8A3C38);
        Rect(-8, 1, 16, 3, 0xDD6342);
        Rect(-9, 6, 18, 2, Trim);
        for (int I : { -8, 6 }) Rect(I, 0, 2, 7, Trim);
        Rect(-2, 0, 4, 4, Trim);
        Rect(-1, 1, 2, 2, 0x302438);
        Y -= Open * S * 6;
        Rect(-10, -6, 20, 6, 0x251937);
        Rect(-8, -8, 16, 2, 0x251937);
        Rect(-8, -6, 16, 4, 0xEB7B44);
        Rect(-7, -6, 14, 1, 0xFFF0BE);
        Rect(-9, -3, 18, 2, Trim);
        for (int I : { -8, 6 }) Rect(I, -6, 2, 5, Trim);
    }

    void Badge(Renderer& Canvas, EFieldItem Type, float X, float Y)
    {
        const auto Color = FieldTable[static_cast<std::size_t>(Type)].Color;
        Canvas.DrawCircle(X, Y, 21, 0x132737);
        Canvas.DrawRing(X, Y, 19, 3, Color, 1);
        if (Type == EFieldItem::Magnet)
        {
            Canvas.DrawUIRect(X - 10, Y - 9, 20, 20, 0xFA5356, 1, 5);
            Canvas.DrawUIRect(X - 4, Y - 10, 8, 14, 0x132737);
            for (int I : { -10, 4 }) Canvas.DrawUIRect(X + I, Y - 10, 6, 6, 0xBAEEFF);
        }
        else if (Type == EFieldItem::Bomb)
        {
            Canvas.DrawCircle(X - 2, Y + 2, 11, 0x6E678A);
            Canvas.DrawUIRect(X - 8, Y - 4, 5, 4, 0xFFFFFF);
            Canvas.DrawSprite(ESprite::Impact, X + 7, Y - 9, 17);
        }
        else if (Type == EFieldItem::Shield)
        {
            for (int I = 0; I < 6; ++I)
                Canvas.DrawUIRect(X - 11 + I * 2, Y - 10 + I * 2, 22.0f - 4 * I, 13, Color);
            Canvas.DrawUIRect(X - 2, Y - 7, 4, 13, 0xFFFFFF);
            Canvas.DrawUIRect(X - 6, Y - 3, 12, 4, 0xFFFFFF);
        }
        else
        {
            constexpr ESprite Icons[] = { ESprite::Coin, ESprite::Impact, ESprite::Heart, ESprite::Water,
                ESprite::Watch, ESprite::Gloves, ESprite::FireTomato, ESprite::Coin };
            Canvas.DrawSprite(Icons[static_cast<std::size_t>(Type)], X, Y, 30);
        }
    }
}

void Application::DrawField(const FWorldView& View)
{
    auto& C = GraphicsRenderer;
    const float Time = static_cast<float>(SurvivalTime);
    for (const auto& [X, Y, R] : Field.GetCrates())
    {
        if (!View.Contains(X, Y, R)) continue;
        C.DrawUIRect(X - 25, Y + 12, 50, 10, 0x152C2B, 0.4f, 5);
        // 위치에 따라 외형을 고정한다. 렌더링 중 난수를 소비하지 않는다.
        const auto Style = FieldItems::StyleAt(X, Y);
        if (Style == EProp::Bin) // 공원 쓰레기통
        {
            C.DrawUIRect(X - 18, Y - 18, 36, 38, 0x132D36, 1, 4);
            C.DrawUIRect(X - 15, Y - 15, 30, 32, 0x419C8A, 1, 3);
            for (int I : { -9, 0, 9 }) C.DrawUIRect(X + I - 2, Y - 7, 4, 20, 0x21575F);
            C.DrawUIRect(X - 21, Y - 21, 42, 10, 0x132D36, 1, 3);
            C.DrawUIRect(X - 18, Y - 19, 36, 5, 0x8ED3A8);
        }
        else if (Style == EProp::Vending) // 음료 자판기
        {
            C.DrawUIRect(X - 22, Y - 37, 44, 58, 0x30233C, 1, 4);
            C.DrawUIRect(X - 19, Y - 34, 38, 52, 0xE55156);
            C.DrawUIRect(X - 16, Y - 30, 32, 23, 0xB9EDFF);
            for (int I : { -1, 0, 1 })
                C.DrawUIRect(X + 9 * I - 3, Y - 24, 7, 14, I < 0 ? 0xF54B57 : I ? 0xFFAA4A : 0x3973CD);
            C.DrawUIRect(X - 11, Y + 6, 22, 9, 0x30233C);
            C.DrawUIRect(X + 8, Y - 4, 7, 6, 0xFFE66D);
        }
        else if (Style == EProp::Basket) // 피크닉 바구니
        {
            C.DrawRing(X, Y - 6, 13, 6, 0x5B342F, 1);
            C.DrawUIRect(X - 22, Y - 7, 44, 27, 0x522B2E, 1, 6);
            C.DrawUIRect(X - 19, Y - 4, 38, 21, 0xE59747, 1, 5);
            for (int I = 0; I < 7; ++I)
                C.DrawUIRect(X - 21 + I * 6, Y - 6, 6, 10, I % 2 ? 0xED4945 : 0xFFF6D9);
            C.DrawUIRect(X - 16, Y + 9, 32, 4, 0xA65A33);
        }
        else if (Style == EProp::Bag) // 운동용품 가방
        {
            C.DrawSprite(ESprite::Bag, X, Y, 48);
        }
        else
        {
            C.DrawUIRect(X - 21, Y - 21, 42, 42, 0x472538);
            C.DrawUIRect(X - 18, Y - 18, 36, 36, 0xB76D40);
            for (int I : { -17, -5, 7 }) C.DrawUIRect(X + I, Y - 16, 9, 33, 0xDC975A);
            for (int I : { -1, 1 })
                C.DrawLine(X - 16, Y - I * 16, X + 16, Y + I * 16, 5, 0xFFCB85, 1);
            C.DrawUIRect(X - 18, Y - 18, 36, 4, 0xFFE49C);
        }
        C.DrawSprite(ESprite::Impact, X + 18, Y - 21, 12 + 4 * std::sin(Time * 5));
    }
    for (const auto& Event : Field.GetBreaks())
    {
        constexpr UINT32 Colors[] = { 0xFFBC65, 0xA0F4DE, 0xFFE467, 0xFF9760, 0x8ECCFF };
        const auto Color = Colors[static_cast<std::size_t>(Event.Type)];
        const float T = Event.Age / 0.4f;
        for (int I = 0; I < 10; ++I)
        {
            const float A = I * Tau / 10 + Event.Body.X;
            const float X = Event.Body.X + std::cos(A) * T * (40 + 5 * I);
            const float Y = Event.Body.Y + std::sin(A) * T * 44 - 145 * T * (1 - T);
            const float W = Event.Type == EProp::Crate ? 12.0f : 5.0f;
            if (Event.Type == EProp::Vending || Event.Type == EProp::Bin)
                C.DrawLine(X, Y, X + 10 * std::cos(A), Y + 10 * std::sin(A), 3, Color, 1 - T);
            else C.DrawUIRect(X, Y, W, 5, Color, 1 - T);
        }
    }
    // 바닥 아이콘만 플레이어와의 거리에 따라 축소한다. 충돌 원과 HUD 배지는 그대로 둔다.
    constexpr float NearDistance = 120.0f;
    constexpr float FarDistance = 300.0f;
    constexpr float MinScale = 0.62f;
    const float Glint = 10 + 5 * std::sin(Time * 7);
    for (const auto& Item : Field.GetDrops())
    {
        const auto [X, Y, R] = Item.Body;
        if (Item.Type == EFieldItem::Chest || !View.Contains(X, Y, R + 25)) continue;
        const float Distance = std::hypot(X - MainPlayer.GetX(), Y - MainPlayer.GetY());
        const float Nearness = std::clamp((FarDistance - Distance) / (FarDistance - NearDistance), 0.0f, 1.0f);
        const float Scale = MinScale + (1 - MinScale) * Nearness;

        // 아이콘 중심을 기준으로 외곽선과 그림을 함께 줄이고 먼 곳의 반짝임을 없앤다.
        C.SetUITransform(Scale, X - View.X, Y - View.Y);
        const float Top = -6 + 4 * Nearness * std::sin(Time * 4 + X);
        C.DrawUIRect(-18, 13, 36, 8, 0x102935, 0.18f + 0.2f * Nearness, 4);
        Badge(C, Item.Type, 0, Top);
        if (Nearness > 0) C.DrawSprite(ESprite::Impact, 17, Top - 17, Glint, 0, Nearness);
    }
    C.SetUITransform(1.0f, -View.X, -View.Y);

    // 생성 순서와 무관하게 보물상자는 일반 아이템 위에 원래 크기로 그린다.
    for (const auto& Item : Field.GetDrops())
    {
        if (Item.Type != EFieldItem::Chest) continue;
        const auto [X, Y, R] = Item.Body;
        if (!View.Contains(X, Y, R + 25)) continue;
        const float Top = Y - 6 + 4 * std::sin(Time * 4 + X);
        C.DrawUIRect(X - 20, Y + 14, 40, 10, 0x102935, 0.4f, 5);
        C.DrawRing(X, Y, 30 + std::sin(Time * 6) * 3, 3, 0xFFF38C, 0.8f);
        Box(C, X, Top, 2.5f, 0xFFD664);
        C.DrawSprite(ESprite::Impact, X + 17, Top - 17, Glint);
    }
}

void Application::DrawFieldHUD(const FWorldView& View)
{
    auto& C = GraphicsRenderer;
    const float X = MainPlayer.GetX();
    const float Y = MainPlayer.GetY();
    const float Time = static_cast<float>(SurvivalTime);
    if (Field.Time(EFieldItem::Shield) > 0)
    {
        C.DrawCircle(X, Y, 43, 0x9385FF, 0.18f);
        C.DrawRing(X, Y, 43, 3, 0xD9D4FF, 0.95f);
    }
    if (EvolutionTime > 0)
    {
        for (int I = 0; I < 12; ++I)
        {
            const float A = I * Tau / 12 + Time * 3;
            const float R = 50 + (1.2f - EvolutionTime) * 90;
            C.DrawSprite(ESprite::Impact, X + R * std::cos(A), Y + R * std::sin(A), 28 * EvolutionTime);
        }
    }
    const float Blast = PickupText[static_cast<std::size_t>(EFieldItem::Bomb)];
    if (Blast > 0.65f) C.DrawRing(X, Y, (1.35f - Blast) * 1800, 14, 0xFFDA82, 0.75f);

    // 세계 좌표에서 카메라 가장자리까지의 교점을 구해 방향을 표시한다.
    const auto Arrow = [&](const FCircle& Body, bool bChest, ESprite Sprite)
    {
        if (View.Contains(Body.X, Body.Y, Body.Radius)) return;
        const float DX = Body.X - X, DY = Body.Y - Y;
        const float A = std::atan2(DY, DX);
        const float Scale = (std::min)(View.Width / 1280, View.Height / 720);
        const float L = View.X + 40, R = View.X + View.Width - 40;
        const float T = View.Y + 100 * Scale, B = View.Y + View.Height - 120 * Scale;
        const float Factor = (std::min)((DX > 0 ? R - X : X - L) / (std::abs(DX) + 0.001f),
            (DY > 0 ? B - Y : Y - T) / (std::abs(DY) + 0.001f));
        const float PX = std::clamp(X + DX * (std::max)(0.0f, Factor), L, R);
        const float PY = std::clamp(Y + DY * (std::max)(0.0f, Factor), T, B);
        if (bChest) Box(C, PX, PY, 1.6f, 0xFFD464);
        else C.DrawSprite(Sprite, PX, PY, 37);
        for (float Side : { -0.55f, 0.55f })
            C.DrawLine(PX + 26 * std::cos(A), PY + 26 * std::sin(A),
                PX + 26 * std::cos(A) - 13 * std::cos(A + Side),
                PY + 26 * std::sin(A) - 13 * std::sin(A + Side), 5, bChest ? 0xFFE45B : 0xFF755B, 1);
    };
    for (const auto& Drop : Field.GetDrops())
        if (Drop.Type == EFieldItem::Chest) Arrow(Drop.Body, true, ESprite::Bag);
    for (std::size_t I = 0; I < EnemySystem.GetEnemyCount(); ++I)
    {
        const auto& Target = EnemySystem.GetActiveEnemy(I);
        if (!Target.IsElite()) continue;
        const auto Body = Target.GetCollisionCircle();
        Arrow(Body, false, Target.GetSprite());
        for (int J = 0; J < 5; ++J)
        {
            const float A = Time * 3 + J * Tau / 5;
            C.DrawSprite(ESprite::Impact, Body.X + std::cos(A) * Body.Radius * 1.17f,
                Body.Y + std::sin(A) * Body.Radius * 1.17f, 14);
        }
    }

    // 타격 숫자보다 나중에 그려서 적이 몰려도 획득 내용을 알아볼 수 있게 한다.
    const int Visible = static_cast<int>(std::count_if(PickupText.begin(), PickupText.end(),
        [](float Value) { return Value > 0; }));
    int Row = 0;
    int Timers = 0;
    for (std::size_t I = 0; I < FieldTable.size(); ++I)
    {
        const auto& Info = FieldTable[I];
        const auto Item = static_cast<EFieldItem>(I);
        if (PickupText[I] > 0)
        {
            const float Left = std::clamp(X - 120, View.X, View.X + View.Width - 240);
            const float Anchor = (std::max)(View.Y + 80 + (Visible - 1) * 46, Y - 94);
            const float Top = Anchor - 14 * (1.35f - PickupText[I]) - 46 * Row++;
            const float Half = (std::min)(118.0f, 15.0f + 16.0f * std::wcslen(Info.Text));
            C.DrawUIRect(Left + 120 - Half, Top, 2 * Half, 44, 0x081625, 0.83f, 12);
            C.DrawUIText(Info.Text, Left, Top + 2, 240, 42, 0x101024, true);
            C.DrawUIText(Info.Text, Left, Top, 240, 42, Info.Color, true);
        }
        if (Field.Time(Item) <= 0) continue;
        const float Top = View.Y + 104 + Timers++ * 50;
        C.DrawUIRect(View.X + 17, Top - 21, 110, 42, 0x102532, 0.86f, 10);
        Badge(C, Item, View.X + 38, Top);
        wchar_t Text[16]{};
        swprintf_s(Text, L"%d초", static_cast<int>(std::ceil(Field.Time(Item))));
        C.DrawUIText(Text, View.X + 57, Top - 21, 69, 42, Info.Color);
    }
}

void Application::DrawChest()
{
    auto& C = GraphicsRenderer;
    constexpr UINT32 Colors[] = { 0, 0xF9A76D, 0xCAF2FF, 0xFFDB4D };
    const auto Tint = Colors[ChestTotal];
    const float Progress = 1.05f - Opening;
    const float Open = std::clamp((Progress - 0.35f) * 5, 0.0f, 1.0f);
    for (int I = 0; I < 20; ++I)
    {
        const float A = I * Tau / 20 + Progress * 1.4f;
        const float R = 105 + Open * (65 + (I % 3) * 33.0f);
        C.DrawSprite(ESprite::Impact, 640 + R * std::cos(A), 355 + R * std::sin(A), 24 * Open + 6);
    }
    Box(C, 640 + (1 - Open) * std::sin(Progress * 52) * 9, 357, 9, Tint, Open);
    C.DrawUIText(L"엘리트 보물상자", 340, 88, 600, 65, Tint, true);
    C.DrawUIText(L"SPACE 또는 클릭으로 건너뛰기", 325, 610, 630, 52, 0xFFFFFF);
}

// 전투 중 기물 파괴와 바닥 아이템 수거를 한 번씩 처리한다.
void Application::UpdateField(const FCircle& Start, const FCircle& End)
{
    const auto Strike = [this](const FCircle& Area)
    {
        if (Area.Radius > 0) Field.Strike(Area, Area);
    };
    Strike(WeaponSystem.GetPulse());
    for (const auto& Leaf : WeaponSystem.GetLeaves()) Field.Strike(Leaf.Start, Leaf.End);
    Strike(WeaponSystem.GetWave());
    if (WeaponSystem.DidStartWave()) Sound.Play(ECue::Typhoon);
    for (const auto& Area : ProjectileSystem.GetAreas()) if (Area.Damage > 0) Strike(Area.Circle);
    for (const auto& Path : WeaponSystem.GetPaths()) Field.Strike(Path.Start, Path.End);

    Field.ConsumeBreaks([this](const FPropBreak& Event)
    {
        Loot.DropGold(Event.Body, Event.Gold);
        Sound.Play(ECue::Break);
    });

    // 한 프레임에 상자를 두 개 열어 선택 횟수를 덮어쓰지 않는다.
    while (!EnemySystem.IsBossDefeated())
    {
        const auto Type = Field.Collect(Start, End, MainPlayer.GetHP() >= MainPlayer.GetMaxHP());
        if (Type == EFieldItem::Count) break;
        PickupText[static_cast<std::size_t>(Type)] = 1.35f;
        if (Type == EFieldItem::Chest)
        {
            ChestTotal = ChestRemaining = Field.RollChest();
            Opening = 1.05f;
            Sound.Play(ECue::Chest);
            break;
        }
        Sound.Play(ECue::Pickup);
        if (Type == EFieldItem::Magnet) Loot.Magnetize();
        if (Type == EFieldItem::Bomb) EnemySystem.Detonate();
        if (Type == EFieldItem::Heal) MainPlayer.Heal(MainPlayer.GetMaxHP() * 30 / 100);
        if (Type == EFieldItem::Freeze)
            EnemySystem.SetBuffs(true, Field.Time(EFieldItem::Power) > 0);
    }
    Loot.SetGoldRush(Field.Time(EFieldItem::Gold) > 0);
}

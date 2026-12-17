#pragma once

class Renderer;
struct FWorldView;

/**
 * WorldRenderer 클래스
 *
 * 카메라가 보는 공원 구역의 잔디, 산책로와 나무를 월드 좌표에 그린다.
 * 나무는 충돌 판정과 같은 좌표를 쓰고 풀과 꽃은 화면에만 표시한다.
 */
class WorldRenderer
{
public:
    static void Draw(Renderer& Canvas, const FWorldView& View);

private:
    static void DrawTile(Renderer& Canvas, int Column, int Row);
};

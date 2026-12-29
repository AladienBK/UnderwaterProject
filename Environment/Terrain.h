#pragma once
#include <windows.h>
#include <gl/gl.h>
#include "../Core/TextureManager.h"

namespace EnvTerrain {
    // حساب ارتفاع الأرض (منسوب Y) عند أي نقطة (x, z)
    float getGroundHeight(float x, float z);

    // رسم شبكة أرضية اللعب الأساسية (X: -300..220, Z: -300..300)
    void drawSeaFloorGrid(TextureManager* texMgr);
}
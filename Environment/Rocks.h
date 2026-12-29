#pragma once
#include <windows.h>
#include <gl/gl.h>
#include <gl/glu.h>
#include "../Core/TextureManager.h"
#include "../Core/Camera.h"

namespace EnvRocks {
    // تسجيل صناديق تصادم الصخور الثمانية في الكاميرا
    void registerColliders(Camera& cam);

    // رسم الصخور الثمانية المحيطية مع الخامة
    void draw(TextureManager* texMgr);
}
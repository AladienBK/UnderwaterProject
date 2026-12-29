#pragma once
#include "../Core/TextureManager.h"

namespace CRTextures {
    // التحقق من صلاحية ملف BMP قبل تحميله
    bool validBitmap(const char* path);
    // تحميل خامة BMP وتوليد Mipmaps لها
    void loadBitmap(TextureManager* texMgr, int& id, const char* name);
    // تفعيل الخامة الحالية للرسم
    void useTexture(int id);
}
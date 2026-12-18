#pragma once
#include <windows.h>
#include <gl/gl.h>
#include <gl/glu.h>
#include "TextureManager.h"
#include "Camera.h"

class Environment {
private:
    TextureManager* texMgr;
    GLuint terrainList; // Display List للأرضية والصخور والمنحدر
    bool fogEnabled;

    void drawSeaFloorGrid();       // الأرضية الأساسية مع منخفض جواد المستطيل والجرف السحيق
    void drawInfiniteOuterFloor(); // امتداد لا نهائي للأرض حتى لا تظهر مقصوصة أبداً
    void drawAbyssCanyon();        // جدران الجرف السحيق العمودية (مثل الصورة المرفقة)
    void drawRocks();              // الصخور الثمانية المحيطية
    void drawMoon();               // القمر الخافت فوق سطح البحر
    void drawWaterSurface();       // سطح الماء الشفاف العلوي
    void drawZoneBorders();        // إطارات ملونة مؤقتة لمساحة 160x160 لكل عضو

public:
    Environment();
    void init(TextureManager* manager, Camera& cam);
    void update();
    void draw();
    void handleKey(bool keys[256]);

    // دالة حساب ارتفاع الأرض في أي نقطة (متوافقة مع منخفض جواد المستطيل)
    float getGroundHeight(float x, float z) const;

    // تخفيض الإضاءة وزيادة الضباب تلقائياً عند النزول إلى منخفض جواد
    void updateLightingByDepth(float camX, float camY, float camZ);
};
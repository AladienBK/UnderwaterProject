#pragma once
#include <windows.h>
#include <gl/gl.h>
#include <gl/glu.h>
#include "../Core/TextureManager.h"
#include "../Core/Camera.h"

class Environment {
private:
    TextureManager* texMgr;
    GLuint terrainList; // Display List للأرضية والصخور والمنحدر
    bool fogEnabled;

public:
    Environment();
    void init(TextureManager* manager, Camera& cam);
    void update();
    void draw();
    void handleKey(bool keys[256]);

    // دالة حساب ارتفاع الأرض في أي نقطة (مفصولة في Terrain)
    float getGroundHeight(float x, float z) const;

    // تحديث الإضاءة والضباب (مفصولة في FogAndLighting)
    void updateLightingByDepth(float camX, float camY, float camZ);
};
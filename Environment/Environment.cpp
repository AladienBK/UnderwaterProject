#include "Environment.h"
#include "Terrain.h"
#include "OuterFloor.h"
#include "AbyssCanyon.h"
#include "Rocks.h"
#include "Moon.h"
#include "WaterSurface.h"
#include "ZoneBorders.h"
#include "FogAndLighting.h"

Environment::Environment() {
    texMgr = NULL;
    terrainList = 0;
    fogEnabled = true;
}

float Environment::getGroundHeight(float x, float z) const {
    return EnvTerrain::getGroundHeight(x, z);
}

void Environment::init(TextureManager* manager, Camera& cam) {
    texMgr = manager;

    // 1. تهيئة الضباب وتسجيل تصادم الصخور
    EnvFogAndLighting::initFog();
    EnvRocks::registerColliders(cam);

    // 2. بناء Display List لكل التضاريس الثابتة لتحسين الأداء
    terrainList = glGenLists(1);
    glNewList(terrainList, GL_COMPILE);
    EnvOuterFloor::draw();
    EnvTerrain::drawSeaFloorGrid(texMgr);
    EnvAbyssCanyon::draw();
    EnvRocks::draw(texMgr);
    glEndList();
}

void Environment::updateLightingByDepth(float camX, float camY, float camZ) {
    EnvFogAndLighting::updateLightingByDepth(camX, camY, camZ);
}

void Environment::update() {
    // جاهز مستقبلاً لتحديث حركات البيئة (مثل الأسماك، الفقاعات، الأعشاب)
}

void Environment::handleKey(bool keys[256]) {
    if (keys['F']) {
        fogEnabled = !fogEnabled;
        EnvFogAndLighting::setFogEnabled(fogEnabled);
        keys['F'] = false;
    }
}

void Environment::draw() {
    glPushMatrix();
    EnvWaterSurface::draw();
    EnvMoon::draw(fogEnabled);
    glCallList(terrainList);
    EnvZoneBorders::draw(); // مؤقتاً للتنظيم — تُحذف عند التسليم النهائي
    glPopMatrix();
}
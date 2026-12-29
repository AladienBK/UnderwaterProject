#include "ControlRoom.h"
#include "ControlRoomCommon.h"
#include "ControlRoomTextures.h"
#include "ControlRoomStructure.h"
#include "ControlRoomExterior.h"
#include "ControlRoomInterior.h"
#include "ControlRoomDoors.h"
#include "ControlRoomEffects.h"
#include <cmath>

using namespace CR;

// توجيه دوال الرسم إلى الملفات المخصصة لها
void ControlRoom::drawExterior() const { CRExterior::drawExterior(serviceTexture); }
void ControlRoom::drawRoofMotion() const { CRExterior::drawRoofMotion(serviceTexture, fanAngle, dishAngle); }
void ControlRoom::applyStationLight() const { CREffects::applyStationLight(emergency, roomTime); }
void ControlRoom::drawLamps() const { CREffects::drawLamps(emergency, roomTime); }
void ControlRoom::drawRoom() const { CRStructure::drawRoom(deckTexture, hullTexture, innerDoor.z); }
void ControlRoom::drawAirlock() const { CRStructure::drawAirlock(deckTexture, hullTexture, outerDoor.z); }
void ControlRoom::drawInterior(bool alarm) const { CRInterior::drawInterior(brushedTexture, alarm); }

void ControlRoom::drawInteriorMotion() const {
    CRInterior::drawInteriorMotion(emergency, roomTime, radarAngle,
        outerDoor.opening, innerDoor.opening,
        phase == Phase::Equalizing, entering);
}

void ControlRoom::drawStructure() const {
    drawRoom();
    drawAirlock();
    drawExterior();
}

// تحميل خامات BMP مع حفظ واستعادة إعدادات OpenGL
void ControlRoom::loadTextures() {
    glPushAttrib(GL_TEXTURE_BIT | GL_ENABLE_BIT);
    glPushClientAttrib(GL_CLIENT_PIXEL_STORE_BIT);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
    glPixelStorei(GL_PACK_ROW_LENGTH, 0);
    glPixelStorei(GL_UNPACK_SKIP_ROWS, 0);
    glPixelStorei(GL_UNPACK_SKIP_ROWS, 0);
    glPixelStorei(GL_UNPACK_SKIP_PIXELS, 0);
    glPixelStorei(GL_UNPACK_SKIP_PIXELS, 0);
    CRTextures::loadBitmap(texManager, hullTexture, "cr_hull.bmp");
    CRTextures::loadBitmap(texManager, deckTexture, "cr_deck.bmp");
    CRTextures::loadBitmap(texManager, brushedTexture, "cr_brushed.bmp");
    CRTextures::loadBitmap(texManager, serviceTexture, "cr_service.bmp");
    glPopClientAttrib();
    glPopAttrib();
}

// تهيئة الغرفة وبناء قوائم العرض الثابتة (Display Lists)
void ControlRoom::init(TextureManager* texMgr) {
    texManager = texMgr;
    loadTextures();
    if (structureList == 0)
        structureList = glGenLists(3);

    if (structureList != 0) {
        // القائمة الأولى: الهيكل الخارجي والداخلي الثابت
        glNewList(structureList, GL_COMPILE);
        drawStructure();
        glEndList();
        // القائمتان الثانية والثالثة: الديكور الداخلي (عادي / طوارئ)
        for (int mode = 0; mode < 2; ++mode) {
            glNewList(structureList + 1 + mode, GL_COMPILE);
            drawInterior(mode == 1);
            glEndList();
        }
    }
    animationStart = clockSeconds();
}

// تسجيل كل الجدران، الأبواب، والأثاث كحواجز تصادم
void ControlRoom::registerColliders(Camera& cam) {
    if (player != nullptr)
        return;
    player = &cam;

    // دالة مساعدة لتحويل إحداثيات النموذج إلى إحداثيات العالم
    auto add = [&cam](float x1, float x2, float y1, float y2, float z1, float z2) {
        return cam.addCollider(modelX + x1 * stationScale, modelX + x2 * stationScale,
            y1 * stationScale, y2 * stationScale,
            modelZ + z1 * stationScale, modelZ + z2 * stationScale);
        };

    // جدران وسقف حجرة الضغط
    add(-12, -11, 0, 11, 24, 39);
    add(11, 12, 0, 11, 24, 39);
    add(-12, 12, 11, 12, 24, 40);

    // بوابات الأبواب المنزلقة وحاجز كل باب
    auto addPortal = [&add](Door& door, float halfWidth, float top) {
        float z = door.z;
        add(-halfWidth, -doorHalfWidth, 0, top, z - 1, z);
        add(doorHalfWidth, halfWidth, 0, top, z - 1, z);
        add(-doorHalfWidth, doorHalfWidth, doorHeight, top, z - 1, z);
        door.colliderID = add(-doorHalfWidth, doorHalfWidth, 0, doorHeight, z - 1, z);
        };
    addPortal(outerDoor, 12, 11);
    addPortal(innerDoor, 26, 15);

    // جدران وسقف الغرفة الرئيسية
    add(-26, 26, 0, 15, -24, -23);
    add(-32, -31, 0, 15, -18, 18);
    add(31, 32, 0, 15, -18, 18);
    add(-26, 26, 15, 16, -24, 24);

    // الدعامات الخارجية، الخزانات، الأنابيب، والمبردات
    for (float sign : { -1.0f, 1.0f }) {
        float x = sign * 24.6f, z = sign * 17.2f;
        add(x - 1.6f, x + 1.6f, 0, 7, 24, 27.8f);
        add(x - 1.3f, x + 1.3f, 7, 16, 24, 25.55f);
        add(x - 1.6f, x + 1.6f, 0, 7, -27.8f, -24);
        add(x - 1.3f, x + 1.3f, 7, 16, -25.55f, -24);
        add(32, 35.8f, 0, 7, z - 1.6f, z + 1.6f);
        add(32, 33.55f, 7, 16, z - 1.3f, z + 1.3f);
        add(-35.8f, -32, 0, 7, z - 1.6f, z + 1.6f);
        add(-33.55f, -32, 7, 16, z - 1.3f, z + 1.3f);

        z = sign * 4.25f;
        add(-38.1f, -32, 0, 12.85f, z - 2.8f, z + 2.8f);
        add(-36, -32, 12.85f, 14.7f, z - 0.7f, z + 0.7f);
        z = sign * 6;
        add(32, 34.3f, 2.1f, 13, z - 0.65f, z + 0.65f);
        x = sign * 16;
        add(x - 4.3f, x + 4.3f, 1, 11.4f, -26.5f, -24);
        x = sign * 19;
        add(x - 4, x + 4, 16, 17.65f, -10, -2);
        x = sign * 8;
        add(x - 0.85f, x + 0.85f, 12, 14.65f, 24, 36.5f);
    }

    add(32, 33.8f, 0.35f, 2.62f, -13.5f, 13.5f);
    add(-12, 12, 3.52f, 4.48f, -25.6f, -24.6f);
    add(-12.2f, -3.8f, 16, 22.7f, -2.2f, 6.2f);
    add(7, 14, 16, 16.8f, -3.5f, -0.5f);
    add(8.5f, 9.5f, 16.8f, 23, -2.5f, -1.5f);
    add(11.5f, 12.5f, 16.8f, 21, -2.5f, -1.5f);
    add(-1, 1, 16, 18, 17, 19);
    add(-3.8f, 3.8f, 12, 12.58f, 28, 35);
    add(-3.15f, 3.15f, 16, 17.84f, -17, -11.85f);
    add(-20.1f, 20.1f, 16, 16.8f, -15.55f, -13.1f);
    for (float x : { -19.0f, 19.0f })
        add(x - 1.1f, x + 1.1f, 16, 16.7f, -13.1f, -10);

    // الزوايا المشطوفة للغرفة الثمانية
    for (int i = 0; i < 6; ++i) {
        float x = 26.0f + i, z = 24.0f - i;
        add(x, x + 1, 0, 15, z - 3, z);
        add(x, x + 1, 0, 15, -z, -z + 3);
        add(-x - 1, -x, 0, 15, z - 3, z);
        add(-x - 1, -x, 0, 15, -z, -z + 3);
        add(x, x + 1, 15, 16, -z, z);
        add(-x - 1, -x, 15, 16, -z, z);
    }

    // الشاشات، الطاولات، الكراسي، الخزائن، ولوحة العدادات
    for (int i = -2; i <= 2; ++i)
        add(i * 9 - 4.32f, i * 9 + 4.32f, 5.86f, 12.84f, -23, CRInterior::panelZ + 0.06f);
    for (float x : ceilingRows)
        add(x - 0.94f, x + 0.94f, 14.56f, 15, -20, 20);

    add(-15, 15, floorY, 3.12f, -17.65f, -13.55f);
    for (float x : CRInterior::pilotX) {
        add(x - 1.44f, x + 1.44f, floorY, 4.5f, CRInterior::chairZ - 1.15f, CRInterior::chairZ + 1.51f);
        add(x - 3.18f, x + 3.18f, 3.12f, 4.75f, -17.3f, -14.45f);
    }
    for (float side : { -1.0f, 1.0f }) {
        float x = side * 13.42f;
        add(x - 1.58f, x + 1.58f, floorY, 3.05f, -13.55f, -10.55f);
        x = side * CRInterior::stationX;
        add(x - 4.34f, x + 4.34f, floorY, 3.12f, CRInterior::stationZ - 2.07f, CRInterior::stationZ + 2.05f);
        add(x - 3.18f, x + 3.18f, 3.12f, 4.75f, CRInterior::stationZ - 1.15f, CRInterior::stationZ + 1.7f);
        float z = side * 6;
        add(28.38f, 31, floorY, 11.72f, z - 1.87f, z + 1.87f);
    }
    add(28, 31, 1.07f, 3.78f, -4.13f, 4.13f);
    for (int i = -1; i <= 1; ++i) {
        float z = i * CRInterior::rackSpacing;
        add(-31, -26.32f, floorY, 11.76f, z - 2.31f, z + 2.31f);
    }
    add(-30.6f, -27.62f, 11.76f, 13.04f, -7.65f, 7.65f);

    // حاجز طاولة الرادار الدائرية (مقسم لشرائح)
    for (int i = -int(CRInterior::radarRadius); i < int(CRInterior::radarRadius); ++i) {
        float x = float(i);
        float nearest = i < 0 ? x + 1 : x;
        float z = std::sqrt(CRInterior::radarRadius * CRInterior::radarRadius - nearest * nearest);
        add(x, x + 1, floorY, 3.17f, -z, z);
    }
}

void ControlRoom::startPhase(Phase next, double startSeconds) {
    phase = next;
    phaseStart = startSeconds;
}

void ControlRoom::updateAnimations(double elapsedSeconds) {
    auto cycleTime = [elapsedSeconds](float period) {
        return float(std::fmod(elapsedSeconds, double(period)));
        };
    roomTime = cycleTime(panelPeriod);
    radarAngle = 360.0f * cycleTime(radarPeriod) / radarPeriod;
    fanAngle = 360.0f * cycleTime(fanPeriod) / fanPeriod;
    dishAngle = 50.0f * std::sin(2 * pi * cycleTime(dishPeriod) / dishPeriod);
}

void ControlRoom::handleKey(bool keys[256]) {
    // زر C لتبديل وضع الطوارئ والأحمر
    if (keys['C'] && !wasCPressed)
        emergency = !emergency;
    wasCPressed = keys['C'];

    // زر O لتشغيل دورة حجرة الضغط (الدخول أو الخروج)
    bool pressed = keys['O'] && !wasOPressed;
    wasOPressed = keys['O'];
    if (!pressed || !player || phase != Phase::Idle)
        return;

    const ModelPosition eye = cameraInModel(*player);
    const float z = eye.z;
    if (std::fabs(eye.x) > doorHalfWidth - margin ||
        eye.y < minEyeY || eye.y > doorHeight - margin)
        return;

    if (z >= outerDoor.z + margin && z <= 49) entering = true;
    else if (z >= 14 && z <= innerDoor.z - 1 - margin) entering = false;
    else return;

    reachedEntry = false;
    pressureProgress = 0;
    startPhase(Phase::OpeningEntry, clockSeconds());
}

void ControlRoom::update() {
    const double now = clockSeconds();
    updateAnimations(now - animationStart);
    if (!player || phase == Phase::Idle)
        return;

    Door& entry = entering ? outerDoor : innerDoor;
    Door& exitDoor = entering ? innerDoor : outerDoor;
    const ModelPosition eye = cameraInModel(*player);
    const float x = std::fabs(eye.x), y = eye.y, z = eye.z;
    const bool seaSide = z >= outerDoor.z + margin;
    const bool roomSide = z <= innerDoor.z - 1 - margin;

    const double phaseEnd = phaseStart + airlockDuration;
    const float t = now >= phaseEnd ? 1.0f : float((now - phaseStart) / airlockDuration);
    float travel = t * t * (3.0f - 2.0f * t); // حركة ناعمة Smoothstep

    switch (phase) {
    case Phase::OpeningEntry:
    case Phase::OpeningExit: {
        bool first = phase == Phase::OpeningEntry;
        Door& door = first ? entry : exitDoor;
        door.opening = travel;
        if (now >= phaseEnd) {
            player->setColliderActive(door.colliderID, false);
            startPhase(first ? Phase::WaitingEntry : Phase::WaitingExit, now);
        }
        break;
    }
    case Phase::WaitingEntry: {
        if (x <= 9.5f && y >= minEyeY && y <= 9.5f && z >= 28 && z <= 35) {
            player->setColliderActive(entry.colliderID, true);
            startPhase(Phase::ClosingEntry, now);
            break;
        }
        bool onStartSide = entering ? seaSide : roomSide;
        if (!onStartSide) reachedEntry = true;
        bool backedAway = reachedEntry && (entering ? z >= 43 : z <= 20);
        bool leftArea = x > doorHalfWidth + margin || y > doorHeight + margin ||
            (entering ? z > 49 : z < 14);
        bool outsideChamber = entering && (x > 12 + margin || y > 12 + margin);
        if (outsideChamber || (onStartSide && (backedAway || leftArea))) {
            player->setColliderActive(entry.colliderID, true);
            startPhase(Phase::Cancelling, now);
        }
        break;
    }
    case Phase::ClosingEntry:
    case Phase::Cancelling:
        entry.opening = 1 - travel;
        if (now >= phaseEnd)
            startPhase(phase == Phase::Cancelling ? Phase::Idle : Phase::Equalizing, phaseEnd);
        break;
    case Phase::Equalizing:
        pressureProgress = t;
        waterLevel = entering ? 1 - t : t;
        if (now >= phaseEnd)
            startPhase(Phase::OpeningExit, phaseEnd);
        break;
    case Phase::WaitingExit: {
        bool onExitSide = entering ? roomSide : seaSide;
        bool clear = entering ? z <= 20 : z >= 43;
        if (onExitSide && (clear || x > doorHalfWidth + margin || y > doorHeight + margin)) {
            player->setColliderActive(exitDoor.colliderID, true);
            startPhase(Phase::ClosingExit, now);
        }
        break;
    }
    case Phase::ClosingExit:
        exitDoor.opening = 1 - travel;
        if (now >= phaseEnd) {
            pressureProgress = 0;
            startPhase(Phase::Idle, now);
        }
        break;
    case Phase::Idle:
        break;
    }
}

void ControlRoom::drawDoor(const Door& door) const {
    CRDoors::drawDoor(serviceTexture, door.z, door.opening, &door == &outerDoor, pressureProgress);
}

void ControlRoom::drawGlass(const float view[]) const {
    CREffects::drawGlass(view, outerDoor.z, innerDoor.z,
        outerDoor.opening, innerDoor.opening, radarAngle, emergency);
}

void ControlRoom::drawValve() const {
    CRDoors::drawValve(waterLevel);
}

void ControlRoom::drawWater(const float view[]) const {
    CREffects::drawWater(view, player, phase == Phase::Equalizing, waterLevel, pressureProgress);
}

void ControlRoom::draw() {
    glPushAttrib(GL_CURRENT_BIT | GL_ENABLE_BIT | GL_LIGHTING_BIT |
        GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_TEXTURE_BIT);
    glDisable(GL_TEXTURE_2D);
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);

    glPushMatrix();
    glScalef(stationScale, stationScale, stationScale);
    glTranslatef(-centerX, 0, -centerZ);
    glEnable(GL_NORMALIZE);
    applyStationLight();
    glEnable(GL_CULL_FACE);

    if (structureList != 0) {
        glCallList(structureList);
        glCallList(structureList + (emergency ? 2 : 1));
    }
    else {
        drawStructure();
        drawInterior(emergency);
    }

    drawLamps();
    drawRoofMotion();
    drawInteriorMotion();
    drawDoor(outerDoor);
    drawDoor(innerDoor);
    drawValve();

    // رسم الزجاج والماء في النهاية مع تفعيل الشفافية (Alpha Blending)
    glDisable(GL_TEXTURE_2D);
    GLfloat view[16];
    glGetFloatv(GL_MODELVIEW_MATRIX, view);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    glDisable(GL_LIGHTING);
    glDisable(GL_CULL_FACE);
    drawGlass(view);
    drawWater(view);

    glPopMatrix();
    glPopAttrib();
}
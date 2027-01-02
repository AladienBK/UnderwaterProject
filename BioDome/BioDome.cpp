#include "BioDome.h"
#include "BioDomeStructure.h"
#include "BioDomeMarine.h"
#include "../Core/TextureManager.h"
#include <cmath>

extern Camera camera;

using namespace BDCommon;

BioDome::BioDome() {
    texFloor = texMetal = texScreen = 0;
    staticDomeList = glassDomeList = 0;
    quadric = nullptr;

    animTime = 0.0f;
    doorOpen = false;
    doorProgress = 0.0f;
    internalLightOn = true;

    prevKeyB = prevKeyN = false;

    camPtr = nullptr;
    doorColliderID = -1;
    doorColliderActive = true;
}

BioDome::~BioDome() {
    if (quadric != nullptr) { gluDeleteQuadric(quadric); quadric = nullptr; }
    if (staticDomeList != 0) { glDeleteLists(staticDomeList, 1); staticDomeList = 0; }
    if (glassDomeList != 0) { glDeleteLists(glassDomeList, 1); glassDomeList = 0; }
}

void BioDome::init() {
    quadric = gluNewQuadric();
    gluQuadricNormals(quadric, GLU_SMOOTH);
    gluQuadricTexture(quadric, GL_TRUE);

    TextureManager texMgr;
    int floorTex = texMgr.loadBMP("assets/Environment/sand.bmp");
    int metalTex = texMgr.loadBMP("assets/Environment/rock.bmp");
    int screenTex = texMgr.loadBMP("assets/Environment/water_sky.bmp");

    texFloor = (floorTex > 0) ? (GLuint)floorTex : 0;
    texMetal = (metalTex > 0) ? (GLuint)metalTex : 0;
    texScreen = (screenTex > 0) ? (GLuint)screenTex : 0;

    initMarineLife();

    GLfloat light2Amb[] = { 0.15f, 0.28f, 0.35f, 1.0f };
    GLfloat light2Diff[] = { 0.65f, 0.90f, 1.00f, 1.0f };
    GLfloat light2Spec[] = { 0.80f, 0.95f, 1.00f, 1.0f };

    glLightfv(GL_LIGHT2, GL_AMBIENT, light2Amb);
    glLightfv(GL_LIGHT2, GL_DIFFUSE, light2Diff);
    glLightfv(GL_LIGHT2, GL_SPECULAR, light2Spec);
    glLightf(GL_LIGHT2, GL_CONSTANT_ATTENUATION, 1.0f);
    glLightf(GL_LIGHT2, GL_LINEAR_ATTENUATION, 0.012f);
    glLightf(GL_LIGHT2, GL_QUADRATIC_ATTENUATION, 0.0005f);

    buildDisplayLists();
    registerColliders(camera);
}

void BioDome::initMarineLife() {
    float fishColors[NUM_FISH][3] = {
        { 1.0f, 0.55f, 0.10f },{ 0.15f, 0.75f, 1.0f },{ 1.0f, 0.85f, 0.15f },
        { 0.95f, 0.25f, 0.45f },{ 0.30f, 0.95f, 0.55f },{ 0.85f, 0.40f, 1.0f },
        { 1.0f, 0.35f, 0.15f },{ 0.20f, 0.90f, 0.95f },{ 1.0f, 0.70f, 0.25f },
        { 0.95f, 0.30f, 0.75f },{ 1.0f, 0.90f, 0.20f },{ 0.25f, 0.85f, 1.0f }
    };

    for (int i = 0; i < NUM_FISH; i++) {
        fishes[i].r = fishColors[i][0];
        fishes[i].g = fishColors[i][1];
        fishes[i].b = fishColors[i][2];
        fishes[i].angle = i * (2.0f * PI / NUM_FISH);
        fishes[i].tailPhase = i * 1.1f;

        if (i < 4) {
            // أسماك داخل الحوض المركزي فقط
            fishes[i].isFigureEight = false;
            fishes[i].radiusX = 2.8f + (i % 2) * 1.4f;
            fishes[i].radiusZ = fishes[i].radiusX;
            fishes[i].heightY = 4.5f + i * 1.9f;
            fishes[i].speed = (i % 2 == 0 ? 0.022f : -0.018f);
            fishes[i].scale = 0.65f + (i % 2) * 0.12f;
        }
        else if (i < 8) {
            // أسماك تسبح خارج القبة الزجاجية في مسار دائري
            int idx = i - 4;
            fishes[i].isFigureEight = false;
            fishes[i].radiusX = 48.0f + idx * 3.5f;
            fishes[i].radiusZ = fishes[i].radiusX;
            fishes[i].heightY = 12.0f + idx * 3.2f;
            fishes[i].speed = (idx % 2 == 0 ? 0.0025f : -0.0020f);
            fishes[i].scale = 1.35f + (idx % 2) * 0.25f;
        }
        else {
            // أسماك تسبح خارج القبة الزجاجية في مسار ∞
            int idx = i - 8;
            fishes[i].isFigureEight = true;
            fishes[i].radiusX = 52.0f + idx * 2.5f;
            fishes[i].radiusZ = 46.0f + idx * 2.0f;
            fishes[i].heightY = 18.0f + idx * 2.5f;
            fishes[i].speed = 0.0020f + idx * 0.001f;
            fishes[i].scale = 1.45f;
        }
    }

    for (int i = 0; i < NUM_BUBBLES; i++) {
        if (i < 30) {
            // فقاعات داخل الحوض المركزي
            float a = i * 2.399f;
            float dist = 1.0f + (i % 5) * 0.9f;
            bubbles[i].baseX = cosf(a) * dist;
            bubbles[i].baseZ = sinf(a) * dist;
            bubbles[i].minY = 1.9f;
            bubbles[i].maxY = 12.5f;
        }
        else {
            // فقاعات خارج القبة الزجاجية
            int idx = i - 30;
            float a = (idx * 17.0f + 115.0f) * PI / 180.0f;
            float dist = 46.0f + (idx % 4) * 2.2f;
            bubbles[i].baseX = cosf(a) * dist;
            bubbles[i].baseZ = sinf(a) * dist;
            bubbles[i].minY = 0.5f;
            bubbles[i].maxY = 22.0f + (idx % 5) * 3.0f;
        }
        float t = (float)(i % 10) / 10.0f;
        bubbles[i].y = bubbles[i].minY + t * (bubbles[i].maxY - bubbles[i].minY);
        bubbles[i].speed = 0.015f + (i % 6) * 0.012f;
        bubbles[i].radius = (i < 30) ? (0.12f + (i % 3) * 0.04f) : (0.18f + (i % 4) * 0.07f);
        bubbles[i].wobblePhase = i * 0.7f;
    }

    for (int i = 0; i < NUM_SEAWEED; i++) {
        if (i < 12) {
            // أعشاب داخل الحوض المركزي
            float a = i * (2.0f * PI / 12.0f);
            float dist = 2.0f + (i % 3) * 1.1f;
            seaweeds[i].x = cosf(a) * dist;
            seaweeds[i].z = sinf(a) * dist;
            seaweeds[i].height = 4.2f + (i % 4) * 1.1f;
            seaweeds[i].width = 0.45f;
        }
        else {
            // أعشاب خارج القبة الزجاجية حولها
            int idx = i - 12;
            float deg = 115.0f + (idx * 310.0f / 24.0f);
            float a = deg * PI / 180.0f;
            float dist = 46.5f + (idx % 3) * 2.8f;
            seaweeds[i].x = cosf(a) * dist;
            seaweeds[i].z = sinf(a) * dist;
            seaweeds[i].height = 5.0f + (idx % 5) * 1.5f;
            seaweeds[i].width = 0.85f;
        }
        seaweeds[i].phase = i * 0.55f;
        seaweeds[i].r = 0.08f + (i % 3) * 0.05f;
        seaweeds[i].g = 0.52f + (i % 4) * 0.10f;
        seaweeds[i].b = 0.28f + (i % 3) * 0.08f;
    }

    float coralPalette[4][3] = {
        { 0.95f, 0.35f, 0.25f },{ 0.90f, 0.25f, 0.55f },
        { 0.65f, 0.30f, 0.85f },{ 0.20f, 0.80f, 0.70f }
    };
    for (int i = 0; i < NUM_CORALS; i++) {
        if (i < 6) {
            // مرجان داخل الحوض المركزي
            float a = i * (2.0f * PI / 6.0f) + 0.3f;
            corals[i].x = cosf(a) * 3.0f;
            corals[i].z = sinf(a) * 3.0f;
            corals[i].scale = 0.75f + (i % 2) * 0.2f;
        }
        else {
            // مرجان خارج القبة الزجاجية
            int idx = i - 6;
            float deg = 120.0f + (idx * 300.0f / 10.0f);
            float a = deg * PI / 180.0f;
            corals[i].x = cosf(a) * 48.0f;
            corals[i].z = sinf(a) * 48.0f;
            corals[i].scale = 1.4f + (idx % 3) * 0.35f;
        }
        corals[i].rotY = i * 37.0f;
        corals[i].r = coralPalette[i % 4][0];
        corals[i].g = coralPalette[i % 4][1];
        corals[i].b = coralPalette[i % 4][2];
    }
}

void BioDome::buildDisplayLists() {
    staticDomeList = glGenLists(1);
    glNewList(staticDomeList, GL_COMPILE);
    BDStructure::drawFloorAndBase(texFloor, texMetal);
    BDStructure::drawMetalFrame(quadric);
    BDStructure::drawAirlockFrame();
    BDStructure::drawCentralTankOpaque(quadric);
    BDStructure::drawLabTables(quadric, texScreen);
    glEndList();

    glassDomeList = glGenLists(1);
    glNewList(glassDomeList, GL_COMPILE);
    BDMarine::drawGlassDome();
    glEndList();
}

int BioDome::addLocalCollider(Camera& cam, float minX, float maxX,
    float minY, float maxY, float minZ, float maxZ, bool active) {
    return cam.addCollider(
        minX + WORLD_OFFSET_X, maxX + WORLD_OFFSET_X,
        minY + WORLD_OFFSET_Y, maxY + WORLD_OFFSET_Y,
        minZ + WORLD_OFFSET_Z, maxZ + WORLD_OFFSET_Z,
        active
    );
}

void BioDome::registerColliders(Camera& cam) {
    camPtr = &cam;

    // جدران القبة الدائرية (بنصف قطر 42) — تمنع الاختراق من كل الجوانب
    addLocalCollider(cam, -21.0f, 21.0f, 0.0f, 46.0f, -43.0f, -39.5f);
    addLocalCollider(cam, -43.0f, -39.5f, 0.0f, 46.0f, -21.0f, 21.0f);
    addLocalCollider(cam, 39.5f, 43.0f, 0.0f, 46.0f, -21.0f, 21.0f);

    addLocalCollider(cam, -33.0f, -20.0f, 0.0f, 46.0f, -42.0f, -32.0f);
    addLocalCollider(cam, -42.0f, -32.0f, 0.0f, 46.0f, -33.0f, -20.0f);
    addLocalCollider(cam, 20.0f, 33.0f, 0.0f, 46.0f, -42.0f, -32.0f);
    addLocalCollider(cam, 32.0f, 42.0f, 0.0f, 46.0f, -33.0f, -20.0f);
    addLocalCollider(cam, -42.0f, -32.0f, 0.0f, 46.0f, 20.0f, 33.0f);
    addLocalCollider(cam, -33.0f, -20.0f, 0.0f, 46.0f, 32.0f, 42.0f);
    addLocalCollider(cam, 32.0f, 42.0f, 0.0f, 46.0f, 20.0f, 33.0f);
    addLocalCollider(cam, 20.0f, 33.0f, 0.0f, 46.0f, 32.0f, 42.0f);

    // الجدار الأمامي يسار ويمين فتحة الباب الموسّعة
    addLocalCollider(cam, -21.0f, -6.8f, 0.0f, 46.0f, 39.5f, 43.0f);
    addLocalCollider(cam, 6.8f, 21.0f, 0.0f, 46.0f, 39.5f, 43.0f);

    // جانبا ممر الدخول (Airlock)
    addLocalCollider(cam, -8.8f, -6.8f, 0.0f, 11.8f, 38.5f, 47.0f);
    addLocalCollider(cam, 6.8f, 8.8f, 0.0f, 11.8f, 38.5f, 47.0f);

    // تصادم الباب المنزلق (يُفتح تلقائياً عند الضغط على زر B)
    doorColliderID = addLocalCollider(cam, -6.8f, 6.8f, 0.0f, 11.0f, 42.8f, 44.2f, true);
    doorColliderActive = true;

    // الحوض المركزي والطاولات داخل القبة
    addLocalCollider(cam, -6.8f, 6.8f, 0.0f, 14.5f, -6.8f, 6.8f);
    addLocalCollider(cam, -26.2f, -21.8f, 0.0f, 3.2f, -5.2f, 5.2f);
    addLocalCollider(cam, 21.8f, 26.2f, 0.0f, 3.2f, -5.2f, 5.2f);
    addLocalCollider(cam, -19.2f, -10.8f, 0.0f, 3.2f, -26.2f, -21.8f);
    addLocalCollider(cam, 10.8f, 19.2f, 0.0f, 3.2f, -26.2f, -21.8f);
}

void BioDome::handleKey(bool keys[256]) {
    bool currB = keys['B'] || keys['b'];
    if (currB && !prevKeyB) doorOpen = !doorOpen;
    prevKeyB = currB;

    bool currN = keys['N'] || keys['n'];
    if (currN && !prevKeyN) internalLightOn = !internalLightOn;
    prevKeyN = currN;
}

void BioDome::update() {
    animTime += 0.012f;

    float doorSpeed = 0.025f;
    if (doorOpen && doorProgress < 1.0f) {
        doorProgress += doorSpeed;
        if (doorProgress > 1.0f) doorProgress = 1.0f;
    }
    else if (!doorOpen && doorProgress > 0.0f) {
        doorProgress -= doorSpeed;
        if (doorProgress < 0.0f) doorProgress = 0.0f;
    }

    if (camPtr != nullptr && doorColliderID != -1) {
        bool shouldBlock = (doorProgress < 0.7f);
        if (shouldBlock != doorColliderActive) {
            camPtr->setColliderActive(doorColliderID, shouldBlock);
            doorColliderActive = shouldBlock;
        }
    }

    float activityFactor = internalLightOn ? 1.35f : 0.75f;

    for (int i = 0; i < NUM_FISH; i++) {
        fishes[i].angle += fishes[i].speed * activityFactor;
        if (fishes[i].angle > 2.0f * PI) fishes[i].angle -= 2.0f * PI;
        else if (fishes[i].angle < -2.0f * PI) fishes[i].angle += 2.0f * PI;
    }

    for (int i = 0; i < NUM_BUBBLES; i++) {
        bubbles[i].y += bubbles[i].speed * activityFactor;
        if (bubbles[i].y >= bubbles[i].maxY) bubbles[i].y = bubbles[i].minY;
    }
}

void BioDome::applyInternalLight() {
    if (internalLightOn) {
        GLfloat light2Pos[] = { 0.0f, 30.0f, 0.0f, 1.0f };
        glLightfv(GL_LIGHT2, GL_POSITION, light2Pos);
        glEnable(GL_LIGHT2);
    }
    else {
        glDisable(GL_LIGHT2);
    }
}

void BioDome::draw() {
    glPushMatrix();
    glPushAttrib(GL_ENABLE_BIT | GL_LIGHTING_BIT | GL_CURRENT_BIT | GL_DEPTH_BUFFER_BIT);

    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);

    applyInternalLight();

    if (staticDomeList != 0) glCallList(staticDomeList);

    BDMarine::drawCeilingLamp(quadric, internalLightOn);
    BDMarine::drawCorals(quadric, corals, NUM_CORALS, animTime);
    BDMarine::drawSeaweeds(seaweeds, NUM_SEAWEED, animTime);
    BDMarine::drawAllFish(quadric, fishes, NUM_FISH, animTime);
    BDStructure::drawSlidingDoorOpaque(doorProgress);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    glDisable(GL_CULL_FACE);

    BDMarine::drawBubbles(quadric, bubbles, NUM_BUBBLES, animTime);
    BDMarine::drawSpecimenJarsGlass(quadric);
    BDMarine::drawCentralTankGlass(quadric);
    BDMarine::drawSlidingDoorGlass(doorProgress);

    if (glassDomeList != 0) glCallList(glassDomeList);

    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);

    glPopAttrib();
    glPopMatrix();
}
#include "BioDome.h"
#include "TextureManager.h"
#include <cmath>
#include "Camera.h"

// ثابت باي للحسابات الدائرية والمثلثية
static const float BIODOME_PI = 3.14159265f;

// تعريف ثوابت الموقع العالمي لمنطقة أحمد (تُستخدم في التصادم فقط)
const float BioDome::WORLD_OFFSET_X = 120.0f;
const float BioDome::WORLD_OFFSET_Y = 0.0f;
const float BioDome::WORLD_OFFSET_Z = -110.0f;

// تعريف الأبعاد الهندسية للقبة
const float BioDome::DOME_RADIUS = 32.0f;
const float BioDome::BASE_HEIGHT = 4.0f;

// =========================================================
// الباني والهادم
// =========================================================
BioDome::BioDome() {
    texFloor = 0;
    texMetal = 0;
    texScreen = 0;

    staticDomeList = 0;
    glassDomeList = 0;
    quadric = nullptr;

    animTime = 0.0f;
    doorOpen = false;
    doorProgress = 0.0f;
    internalLightOn = true;

    prevKeyB = false;
    prevKeyN = false;

    camPtr = nullptr;
    doorColliderID = -1;
    doorColliderActive = true;
}

BioDome::~BioDome() {
    if (quadric != nullptr) {
        gluDeleteQuadric(quadric);
        quadric = nullptr;
    }
    if (staticDomeList != 0) {
        glDeleteLists(staticDomeList, 1);
    }
    if (glassDomeList != 0) {
        glDeleteLists(glassDomeList, 1);
    }
}

// =========================================================
// 1.
// =========================================================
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
}

// =========================================================
// تهيئة الكائنات البحرية داخل القبة
// =========================================================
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
        fishes[i].angle = i * (2.0f * BIODOME_PI / NUM_FISH);
        fishes[i].tailPhase = i * 1.1f;

        if (i < 6) {
            fishes[i].isFigureEight = false;
            fishes[i].radiusX = 11.5f + (i % 3) * 4.5f;
            fishes[i].radiusZ = fishes[i].radiusX;
            fishes[i].heightY = 13.0f + (i * 1.8f);
            fishes[i].speed = (i % 2 == 0 ? 0.012f : -0.010f);
            fishes[i].scale = 1.0f + (i % 3) * 0.22f;
        }
        else if (i < 10) {
            int idx = i - 6;
            fishes[i].isFigureEight = true;
            fishes[i].radiusX = 17.0f + idx * 1.5f;
            fishes[i].radiusZ = 14.0f + idx * 1.2f;
            fishes[i].heightY = 17.5f + idx * 1.6f;
            fishes[i].speed = 0.011f + idx * 0.0015f;
            fishes[i].scale = 1.15f + (idx % 2) * 0.2f;
        }
        else {
            int idx = i - 10;
            fishes[i].isFigureEight = false;
            fishes[i].radiusX = 3.2f + idx * 0.9f;
            fishes[i].radiusZ = fishes[i].radiusX;
            fishes[i].heightY = 5.5f + idx * 3.0f;
            fishes[i].speed = (idx == 0 ? 0.022f : -0.018f);
            fishes[i].scale = 0.65f;
        }
    }

    for (int i = 0; i < NUM_BUBBLES; i++) {
        if (i < 25) {
            float a = i * 2.399f;
            float dist = 1.0f + (i % 5) * 0.9f;
            bubbles[i].baseX = cosf(a) * dist;
            bubbles[i].baseZ = sinf(a) * dist;
            bubbles[i].minY = 1.0f;
            bubbles[i].maxY = 8.6f;
        }
        else {
            int idx = i - 25;
            float a = (idx * 17.0f + 115.0f) * BIODOME_PI / 180.0f;
            bubbles[i].baseX = cosf(a) * 26.5f;
            bubbles[i].baseZ = sinf(a) * 26.5f;
            bubbles[i].minY = 1.0f;
            bubbles[i].maxY = 8.0f + (idx % 5) * 2.0f;
        }
        float t = (float)(i % 10) / 10.0f;
        bubbles[i].y = bubbles[i].minY + t * (bubbles[i].maxY - bubbles[i].minY);
        bubbles[i].speed = 0.0099f + (i % 6) * 0.012f;
        bubbles[i].radius = 0.16f + (i % 4) * 0.07f;
        bubbles[i].wobblePhase = i * 0.7f;
    }

    for (int i = 0; i < NUM_SEAWEED; i++) {
        if (i < 12) {
            float a = i * (2.0f * BIODOME_PI / 12.0f);
            float dist = 2.2f + (i % 3) * 1.1f;
            seaweeds[i].x = cosf(a) * dist;
            seaweeds[i].z = sinf(a) * dist;
            seaweeds[i].height = 4.2f + (i % 4) * 1.1f;
            seaweeds[i].width = 0.45f;
        }
        else {
            int idx = i - 12;
            float deg = 115.0f + (idx * 310.0f / 24.0f);
            float a = deg * BIODOME_PI / 180.0f;
            float dist = 25.0f + (idx % 3) * 1.6f;
            seaweeds[i].x = cosf(a) * dist;
            seaweeds[i].z = sinf(a) * dist;
            seaweeds[i].height = 3.5f + (idx % 5) * 1.0f;
            seaweeds[i].width = 0.65f;
        }
        seaweeds[i].phase = i * 0.55f;
        seaweeds[i].r = 0.08f + (i % 3) * 0.05f;
        seaweeds[i].g = 0.52f + (i % 4) * 0.10f;
        seaweeds[i].b = 0.28f + (i % 3) * 0.08f;
    }

    float coralPalette[4][3] = {
        { 0.95f, 0.35f, 0.25f },
        { 0.90f, 0.25f, 0.55f },
        { 0.65f, 0.30f, 0.85f },
        { 0.20f, 0.80f, 0.70f }
    };
    for (int i = 0; i < NUM_CORALS; i++) {
        if (i < 6) {
            float a = i * (2.0f * BIODOME_PI / 6.0f) + 0.3f;
            corals[i].x = cosf(a) * 3.0f;
            corals[i].z = sinf(a) * 3.0f;
            corals[i].scale = 0.75f + (i % 2) * 0.2f;
        }
        else {
            int idx = i - 6;
            float deg = 120.0f + (idx * 300.0f / 10.0f);
            float a = deg * BIODOME_PI / 180.0f;
            corals[i].x = cosf(a) * 26.8f;
            corals[i].z = sinf(a) * 26.8f;
            corals[i].scale = 1.0f + (idx % 3) * 0.25f;
        }
        corals[i].rotY = i * 37.0f;
        corals[i].r = coralPalette[i % 4][0];
        corals[i].g = coralPalette[i % 4][1];
        corals[i].b = coralPalette[i % 4][2];
    }
}

// =========================================================
// بناء قوائم العرض (Display Lists) لتحسين الأداء
// =========================================================
void BioDome::buildDisplayLists() {
    staticDomeList = glGenLists(1);
    glNewList(staticDomeList, GL_COMPILE);
    drawFloorAndBase();
    drawMetalFrame();
    drawAirlockFrame();
    drawCentralTankOpaque();
    drawLabTables();
    glEndList();

    glassDomeList = glGenLists(1);
    glNewList(glassDomeList, GL_COMPILE);
    drawGlassDome();
    glEndList();
}

// =========================================================
// 2. دالة تسجيل صناديق التصادم registerColliders(Camera& cam)
// =========================================================
int BioDome::addLocalCollider(Camera& cam, float minX, float maxX,
    float minY, float maxY,
    float minZ, float maxZ, bool active) {
    return cam.addCollider(
        minX + WORLD_OFFSET_X, maxX + WORLD_OFFSET_X,
        minY + WORLD_OFFSET_Y, maxY + WORLD_OFFSET_Y,
        minZ + WORLD_OFFSET_Z, maxZ + WORLD_OFFSET_Z,
        active
    );
}

void BioDome::registerColliders(Camera& cam) {
    camPtr = &cam;

    addLocalCollider(cam, -16.0f, 16.0f, 0.0f, 36.0f, -33.0f, -29.5f);
    addLocalCollider(cam, -33.0f, -29.5f, 0.0f, 36.0f, -16.0f, 16.0f);
    addLocalCollider(cam, 29.5f, 33.0f, 0.0f, 36.0f, -16.0f, 16.0f);

    addLocalCollider(cam, -25.0f, -15.0f, 0.0f, 36.0f, -32.0f, -24.0f);
    addLocalCollider(cam, -32.0f, -24.0f, 0.0f, 36.0f, -25.0f, -15.0f);
    addLocalCollider(cam, 15.0f, 25.0f, 0.0f, 36.0f, -32.0f, -24.0f);
    addLocalCollider(cam, 24.0f, 32.0f, 0.0f, 36.0f, -25.0f, -15.0f);
    addLocalCollider(cam, -32.0f, -24.0f, 0.0f, 36.0f, 15.0f, 25.0f);
    addLocalCollider(cam, -25.0f, -15.0f, 0.0f, 36.0f, 24.0f, 32.0f);
    addLocalCollider(cam, 24.0f, 32.0f, 0.0f, 36.0f, 15.0f, 25.0f);
    addLocalCollider(cam, 15.0f, 25.0f, 0.0f, 36.0f, 24.0f, 32.0f);

    addLocalCollider(cam, -16.0f, -5.2f, 0.0f, 36.0f, 29.5f, 33.0f);
    addLocalCollider(cam, 5.2f, 16.0f, 0.0f, 36.0f, 29.5f, 33.0f);

    addLocalCollider(cam, -6.5f, -5.0f, 0.0f, 9.5f, 30.0f, 37.5f);
    addLocalCollider(cam, 5.0f, 6.5f, 0.0f, 9.5f, 30.0f, 37.5f);

    doorColliderID = addLocalCollider(cam, -5.2f, 5.2f, 0.0f, 9.0f, 32.8f, 34.2f, true);
    doorColliderActive = true;

    addLocalCollider(cam, -6.8f, 6.8f, 0.0f, 14.5f, -6.8f, 6.8f);
    addLocalCollider(cam, -20.2f, -15.8f, 0.0f, 3.2f, -5.2f, 5.2f);
    addLocalCollider(cam, 15.8f, 20.2f, 0.0f, 3.2f, -5.2f, 5.2f);
    addLocalCollider(cam, -15.2f, -6.8f, 0.0f, 3.2f, -20.2f, -15.8f);
    addLocalCollider(cam, 6.8f, 15.2f, 0.0f, 3.2f, -20.2f, -15.8f);
}

// =========================================================
// 3. دالة التعامل مع الأزرار handleKey(bool keys[256])
// =========================================================
void BioDome::handleKey(bool keys[256]) {
    bool currB = keys['B'] || keys['b'];
    if (currB && !prevKeyB) {
        doorOpen = !doorOpen;
    }
    prevKeyB = currB;

    bool currN = keys['N'] || keys['n'];
    if (currN && !prevKeyN) {
        internalLightOn = !internalLightOn;
    }
    prevKeyN = currN;
}

// =========================================================
// 4. دالة التحديث update()
// =========================================================
void BioDome::update() {
    animTime += 0.03f;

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
        if (fishes[i].angle > 2.0f * BIODOME_PI) {
            fishes[i].angle -= 2.0f * BIODOME_PI;
        }
        else if (fishes[i].angle < -2.0f * BIODOME_PI) {
            fishes[i].angle += 2.0f * BIODOME_PI;
        }
    }

    for (int i = 0; i < NUM_BUBBLES; i++) {
        bubbles[i].y += bubbles[i].speed * activityFactor;
        if (bubbles[i].y >= bubbles[i].maxY) {
            bubbles[i].y = bubbles[i].minY;
        }
    }
}

// =========================================================
// دالة مساعدة لرسم متوازي مستطيلات
// =========================================================
void BioDome::drawBox(float w, float h, float d, bool useTex, float repX, float repY) {
    float hx = w * 0.5f;
    float hy = h * 0.5f;
    float hz = d * 0.5f;

    glBegin(GL_QUADS);
    glNormal3f(0.0f, 0.0f, 1.0f);
    if (useTex) glTexCoord2f(0.0f, 0.0f); glVertex3f(-hx, -hy, hz);
    if (useTex) glTexCoord2f(repX, 0.0f); glVertex3f(hx, -hy, hz);
    if (useTex) glTexCoord2f(repX, repY); glVertex3f(hx, hy, hz);
    if (useTex) glTexCoord2f(0.0f, repY); glVertex3f(-hx, hy, hz);

    glNormal3f(0.0f, 0.0f, -1.0f);
    if (useTex) glTexCoord2f(0.0f, 0.0f); glVertex3f(hx, -hy, -hz);
    if (useTex) glTexCoord2f(repX, 0.0f); glVertex3f(-hx, -hy, -hz);
    if (useTex) glTexCoord2f(repX, repY); glVertex3f(-hx, hy, -hz);
    if (useTex) glTexCoord2f(0.0f, repY); glVertex3f(hx, hy, -hz);

    glNormal3f(1.0f, 0.0f, 0.0f);
    if (useTex) glTexCoord2f(0.0f, 0.0f); glVertex3f(hx, -hy, hz);
    if (useTex) glTexCoord2f(repX, 0.0f); glVertex3f(hx, -hy, -hz);
    if (useTex) glTexCoord2f(repX, repY); glVertex3f(hx, hy, -hz);
    if (useTex) glTexCoord2f(0.0f, repY); glVertex3f(hx, hy, hz);

    glNormal3f(-1.0f, 0.0f, 0.0f);
    if (useTex) glTexCoord2f(0.0f, 0.0f); glVertex3f(-hx, -hy, -hz);
    if (useTex) glTexCoord2f(repX, 0.0f); glVertex3f(-hx, -hy, hz);
    if (useTex) glTexCoord2f(repX, repY); glVertex3f(-hx, hy, hz);
    if (useTex) glTexCoord2f(0.0f, repY); glVertex3f(-hx, hy, -hz);

    glNormal3f(0.0f, 1.0f, 0.0f);
    if (useTex) glTexCoord2f(0.0f, 0.0f); glVertex3f(-hx, hy, hz);
    if (useTex) glTexCoord2f(repX, 0.0f); glVertex3f(hx, hy, hz);
    if (useTex) glTexCoord2f(repX, repY); glVertex3f(hx, hy, -hz);
    if (useTex) glTexCoord2f(0.0f, repY); glVertex3f(-hx, hy, -hz);

    glNormal3f(0.0f, -1.0f, 0.0f);
    if (useTex) glTexCoord2f(0.0f, 0.0f); glVertex3f(-hx, -hy, -hz);
    if (useTex) glTexCoord2f(repX, 0.0f); glVertex3f(hx, -hy, -hz);
    if (useTex) glTexCoord2f(repX, repY); glVertex3f(hx, -hy, hz);
    if (useTex) glTexCoord2f(0.0f, repY); glVertex3f(-hx, -hy, hz);
    glEnd();
}

// =========================================================
// رسم الأرضية الدائرية وجدار القاعدة الحجري/المعدني
// =========================================================
void BioDome::drawFloorAndBase() {
    const int slices = 36;
    const float outerPlatformR = 37.0f;
    const float floorY = 0.12f;

    bool hasFloorTex = (texFloor != 0);
    if (hasFloorTex) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texFloor);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glColor3f(1.0f, 1.0f, 1.0f);
    }
    else {
        glColor3f(0.26f, 0.32f, 0.38f);
    }

    glBegin(GL_TRIANGLE_FAN);
    glNormal3f(0.0f, 1.0f, 0.0f);
    if (hasFloorTex) glTexCoord2f(0.0f, 0.0f);
    glVertex3f(0.0f, floorY, 0.0f);
    for (int i = 0; i <= slices; i++) {
        float a = (float)i * 2.0f * BIODOME_PI / slices;
        float x = cosf(a) * outerPlatformR;
        float z = sinf(a) * outerPlatformR;
        if (hasFloorTex) glTexCoord2f(cosf(a) * 6.0f, sinf(a) * 6.0f);
        glVertex3f(x, floorY, z);
    }
    glEnd();

    if (hasFloorTex) {
        glDisable(GL_TEXTURE_2D);
    }

    const float rOut = DOME_RADIUS;
    const float rIn = DOME_RADIUS - 1.5f;

    bool hasMetalTex = (texMetal != 0);
    if (hasMetalTex) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texMetal);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glColor3f(0.85f, 0.90f, 0.95f);
    }
    else {
        glColor3f(0.32f, 0.38f, 0.44f);
    }

    for (int i = 0; i < slices; i++) {
        if (i == 8 || i == 9) continue;

        float a1 = (float)i * 2.0f * BIODOME_PI / slices;
        float a2 = (float)(i + 1) * 2.0f * BIODOME_PI / slices;

        float c1 = cosf(a1), s1 = sinf(a1);
        float c2 = cosf(a2), s2 = sinf(a2);

        glBegin(GL_QUADS);
        glNormal3f(c1, 0.0f, s1);
        if (hasMetalTex) glTexCoord2f(0.0f, 0.0f); glVertex3f(c1 * rOut, 0.0f, s1 * rOut);
        if (hasMetalTex) glTexCoord2f(0.0f, 1.0f); glVertex3f(c1 * rOut, BASE_HEIGHT, s1 * rOut);
        glNormal3f(c2, 0.0f, s2);
        if (hasMetalTex) glTexCoord2f(1.0f, 1.0f); glVertex3f(c2 * rOut, BASE_HEIGHT, s2 * rOut);
        if (hasMetalTex) glTexCoord2f(1.0f, 0.0f); glVertex3f(c2 * rOut, 0.0f, s2 * rOut);

        glNormal3f(-c1, 0.0f, -s1);
        if (hasMetalTex) glTexCoord2f(0.0f, 0.0f); glVertex3f(c1 * rIn, 0.0f, s1 * rIn);
        glNormal3f(-c2, 0.0f, -s2);
        if (hasMetalTex) glTexCoord2f(1.0f, 0.0f); glVertex3f(c2 * rIn, 0.0f, s2 * rIn);
        if (hasMetalTex) glTexCoord2f(1.0f, 1.0f); glVertex3f(c2 * rIn, BASE_HEIGHT, s2 * rIn);
        glNormal3f(-c1, 0.0f, -s1);
        if (hasMetalTex) glTexCoord2f(0.0f, 1.0f); glVertex3f(c1 * rIn, BASE_HEIGHT, s1 * rIn);

        glNormal3f(0.0f, 1.0f, 0.0f);
        if (hasMetalTex) glTexCoord2f(0.0f, 0.0f); glVertex3f(c1 * rOut, BASE_HEIGHT, s1 * rOut);
        if (hasMetalTex) glTexCoord2f(0.0f, 1.0f); glVertex3f(c1 * rIn, BASE_HEIGHT, s1 * rIn);
        if (hasMetalTex) glTexCoord2f(1.0f, 1.0f); glVertex3f(c2 * rIn, BASE_HEIGHT, s2 * rIn);
        if (hasMetalTex) glTexCoord2f(1.0f, 0.0f); glVertex3f(c2 * rOut, BASE_HEIGHT, s2 * rOut);
        glEnd();
    }

    if (hasMetalTex) {
        glDisable(GL_TEXTURE_2D);
    }

    // 3) سكة رملية عريضة على الأطراف فقط: تبدأ من يمين شرفة الباب اليسرى وتلف للخلف حتى الشرفة اليمنى
    // ولا تغطي المنتصف ولا أمام الباب
    glColor3f(0.48f, 0.42f, 0.30f);
    for (int i = 0; i < slices; i++) {
        // استثناء منطقة شرفة الباب الأمامية وما بين الشرفتين
        if (i == 7 || i == 8 || i == 9 || i == 10) continue;
        float a1 = (float)i * 2.0f * BIODOME_PI / slices;
        float a2 = (float)(i + 1) * 2.0f * BIODOME_PI / slices;
        float rOuterSand = rIn;
        float rInnerSand = 23.5f;

        glBegin(GL_QUADS);
        glNormal3f(0.0f, 1.0f, 0.0f);
        glVertex3f(cosf(a1) * rOuterSand, 0.35f, sinf(a1) * rOuterSand);
        glVertex3f(cosf(a1) * rInnerSand, 0.20f, sinf(a1) * rInnerSand);
        glVertex3f(cosf(a2) * rInnerSand, 0.20f, sinf(a2) * rInnerSand);
        glVertex3f(cosf(a2) * rOuterSand, 0.35f, sinf(a2) * rOuterSand);
        glEnd();
    }
}

// =========================================================
// رسم الإطار المعدني الخارجي
// =========================================================
void BioDome::drawMetalFrame() {
    GLfloat metalSpec[] = { 0.7f, 0.75f, 0.8f, 1.0f };
    glMaterialfv(GL_FRONT, GL_SPECULAR, metalSpec);
    glMateriali(GL_FRONT, GL_SHININESS, 64);
    glColor3f(0.40f, 0.47f, 0.54f);

    const int numArches = 8;
    const int segments = 18;
    const float ribRadius = DOME_RADIUS + 0.25f;
    const float halfWidth = 0.45f;

    for (int k = 0; k < numArches; k++) {
        float theta = (22.5f + k * 45.0f) * BIODOME_PI / 180.0f;

        glPushMatrix();
        glRotatef(-(22.5f + k * 45.0f), 0.0f, 1.0f, 0.0f);
        glBegin(GL_QUAD_STRIP);
        for (int s = 0; s <= segments; s++) {
            float phi = (float)s * (BIODOME_PI * 0.5f) / segments;
            float x = ribRadius * cosf(phi);
            float y = BASE_HEIGHT + ribRadius * sinf(phi);
            glNormal3f(cosf(phi), sinf(phi), 0.0f);
            glVertex3f(x, y, -halfWidth);
            glVertex3f(x, y, halfWidth);
        }
        glEnd();
        glTranslatef(ribRadius - 0.1f, BASE_HEIGHT * 0.5f, 0.0f);
        drawBox(0.9f, BASE_HEIGHT, halfWidth * 2.0f);
        glPopMatrix();
        (void)theta;
    }

    float ringAnglesDeg[3] = { 18.0f, 45.0f, 72.0f };
    const int ringSlices = 36;
    for (int r = 0; r < 3; r++) {
        float phi = ringAnglesDeg[r] * BIODOME_PI / 180.0f;
        float ringR = (DOME_RADIUS + 0.2f) * cosf(phi);
        float yBottom = BASE_HEIGHT + (DOME_RADIUS + 0.2f) * sinf(phi) - 0.35f;
        float yTop = yBottom + 0.70f;

        glBegin(GL_QUAD_STRIP);
        for (int i = 0; i <= ringSlices; i++) {
            float a = (float)i * 2.0f * BIODOME_PI / ringSlices;
            float c = cosf(a), s = sinf(a);
            glNormal3f(c, 0.2f, s);
            glVertex3f(c * ringR, yBottom, s * ringR);
            glVertex3f(c * ringR, yTop, s * ringR);
        }
        glEnd();
    }

    glPushMatrix();
    glTranslatef(0.0f, BASE_HEIGHT + DOME_RADIUS - 0.2f, 0.0f);
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
    gluCylinder(quadric, 3.8f, 3.0f, 1.2f, 24, 1);
    glTranslatef(0.0f, 0.0f, 1.2f);
    gluDisk(quadric, 0.0f, 3.0f, 24, 1);
    glPopMatrix();
}

// =========================================================
// رسم إطار ممر الدخول الأمامي (Airlock)
// =========================================================
void BioDome::drawAirlockFrame() {
    glColor3f(0.30f, 0.36f, 0.42f);

    glPushMatrix();
    glTranslatef(-5.7f, 4.6f, 33.8f);
    drawBox(1.2f, 9.2f, 7.0f);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(5.7f, 4.6f, 33.8f);
    drawBox(1.2f, 9.2f, 7.0f);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(0.0f, 9.2f, 33.8f);
    drawBox(12.6f, 1.2f, 7.4f);
    glPopMatrix();

    glColor3f(0.22f, 0.28f, 0.33f);
    glPushMatrix();
    glTranslatef(0.0f, 0.14f, 34.0f);
    drawBox(10.2f, 0.12f, 7.2f);
    glPopMatrix();

    glColor3f(0.15f, 0.85f, 0.95f);
    glPushMatrix();
    glTranslatef(0.0f, 9.2f, 37.55f);
    drawBox(8.0f, 0.35f, 0.15f);
    glPopMatrix();
}

// =========================================================
// رسم الأجزاء الصلبة من حوض العينات المركزي
// =========================================================
void BioDome::drawCentralTankOpaque() {
    glColor3f(0.28f, 0.35f, 0.42f);
    glPushMatrix();
    glTranslatef(0.0f, 0.12f, 0.0f);
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
    gluCylinder(quadric, 6.8f, 6.6f, 1.8f, 32, 1);
    glTranslatef(0.0f, 0.0f, 1.8f);
    glColor3f(0.55f, 0.48f, 0.34f);
    gluDisk(quadric, 0.0f, 6.5f, 32, 1);
    glPopMatrix();

    glColor3f(0.28f, 0.35f, 0.42f);
    glPushMatrix();
    glTranslatef(0.0f, 13.0f, 0.0f);
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
    gluCylinder(quadric, 6.7f, 6.3f, 1.2f, 32, 1);
    gluDisk(quadric, 0.0f, 6.7f, 32, 1);
    glTranslatef(0.0f, 0.0f, 1.2f);
    gluDisk(quadric, 0.0f, 6.3f, 32, 1);
    glPopMatrix();

    glColor3f(0.45f, 0.52f, 0.58f);
    for (int i = 0; i < 4; i++) {
        float a = (45.0f + i * 90.0f) * BIODOME_PI / 180.0f;
        glPushMatrix();
        glTranslatef(cosf(a) * 6.55f, 1.8f, sinf(a) * 6.55f);
        glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
        gluCylinder(quadric, 0.25f, 0.25f, 11.3f, 12, 1);
        glPopMatrix();
    }
}

// =========================================================
// رسم طاولة مختبر واحدة
// =========================================================
void BioDome::drawLabTable(float x, float z, float rotY) {
    glPushMatrix();
    glTranslatef(x, 0.12f, z);
    glRotatef(rotY, 0.0f, 1.0f, 0.0f);

    glColor3f(0.75f, 0.80f, 0.84f);
    glPushMatrix();
    glTranslatef(0.0f, 2.3f, 0.0f);
    drawBox(8.0f, 0.28f, 3.6f);
    glPopMatrix();

    glColor3f(0.25f, 0.30f, 0.36f);
    float legX[2] = { -3.5f, 3.5f };
    float legZ[2] = { -1.4f, 1.4f };
    for (int ix = 0; ix < 2; ix++) {
        for (int iz = 0; iz < 2; iz++) {
            glPushMatrix();
            glTranslatef(legX[ix], 1.15f, legZ[iz]);
            drawBox(0.3f, 2.3f, 0.3f);
            glPopMatrix();
        }
    }

    glColor3f(0.35f, 0.42f, 0.48f);
    glPushMatrix();
    glTranslatef(0.0f, 0.7f, 0.0f);
    drawBox(7.0f, 0.15f, 2.8f);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(-2.2f, 2.45f, -0.5f);
    glColor3f(0.18f, 0.22f, 0.26f);
    drawBox(1.2f, 0.15f, 0.9f);
    glTranslatef(0.0f, 0.55f, -0.1f);
    drawBox(0.25f, 1.0f, 0.25f);
    glTranslatef(0.0f, 0.85f, 0.15f);
    drawBox(2.4f, 1.5f, 0.2f);
    bool hasScreenTex = (texScreen != 0);
    if (hasScreenTex) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texScreen);
        glColor3f(1.0f, 1.0f, 1.0f);
    }
    else {
        glColor3f(0.10f, 0.65f, 0.80f);
    }
    glBegin(GL_QUADS);
    glNormal3f(0.0f, 0.0f, 1.0f);
    if (hasScreenTex) glTexCoord2f(0.0f, 0.0f); glVertex3f(-1.05f, -0.60f, 0.12f);
    if (hasScreenTex) glTexCoord2f(1.0f, 0.0f); glVertex3f(1.05f, -0.60f, 0.12f);
    if (hasScreenTex) glTexCoord2f(1.0f, 1.0f); glVertex3f(1.05f, 0.60f, 0.12f);
    if (hasScreenTex) glTexCoord2f(0.0f, 1.0f); glVertex3f(-1.05f, 0.60f, 0.12f);
    glEnd();
    if (hasScreenTex) {
        glDisable(GL_TEXTURE_2D);
    }
    glPopMatrix();

    glPushMatrix();
    glTranslatef(0.4f, 2.45f, 0.2f);
    glColor3f(0.20f, 0.25f, 0.30f);
    drawBox(0.9f, 0.18f, 1.1f);
    glPushMatrix();
    glTranslatef(0.0f, 0.65f, -0.35f);
    drawBox(0.22f, 1.2f, 0.25f);
    glPopMatrix();
    glPushMatrix();
    glTranslatef(0.0f, 0.55f, 0.1f);
    drawBox(0.7f, 0.08f, 0.7f);
    glPopMatrix();
    glColor3f(0.85f, 0.88f, 0.92f);
    glPushMatrix();
    glTranslatef(0.0f, 1.05f, -0.1f);
    glRotatef(-65.0f, 1.0f, 0.0f, 0.0f);
    gluCylinder(quadric, 0.12f, 0.10f, 0.85f, 12, 1);
    glPopMatrix();
    glPopMatrix();

    glPushMatrix();
    glTranslatef(2.5f, 2.45f, 0.0f);
    glColor3f(0.32f, 0.38f, 0.45f);
    drawBox(1.8f, 0.16f, 1.0f);
    glPopMatrix();
    glPopMatrix();
}

void BioDome::drawLabTables() {
    drawLabTable(-18.0f, 0.0f, 90.0f);
    drawLabTable(18.0f, 0.0f, -90.0f);
    drawLabTable(-11.0f, -18.0f, 0.0f);
    drawLabTable(11.0f, -18.0f, 0.0f);
}

// =========================================================
// رسم مصباح السقف الداخلي
// =========================================================
void BioDome::drawCeilingLamp() {
    GLfloat noEmission[] = { 0.0f, 0.0f, 0.0f, 1.0f };
    GLfloat lampEmission[] = { 0.55f, 0.90f, 1.0f, 1.0f };

    glPushMatrix();
    glTranslatef(0.0f, BASE_HEIGHT + DOME_RADIUS - 1.2f, 0.0f);
    if (internalLightOn) {
        glMaterialfv(GL_FRONT, GL_EMISSION, lampEmission);
        glColor3f(0.75f, 0.96f, 1.0f);
    }
    else {
        glColor3f(0.25f, 0.30f, 0.35f);
    }
    gluSphere(quadric, 1.8f, 16, 12);
    glMaterialfv(GL_FRONT, GL_EMISSION, noEmission);
    glPopMatrix();
}

// =========================================================
// رسم الشعب المرجانية + الصخور والطحالب والأعشاب الإضافية ونجوم البحر
// =========================================================
void BioDome::drawCorals() {
    for (int i = 0; i < NUM_CORALS; i++) {
        const BioCoral& c = corals[i];
        float baseY = (i < 6) ? 1.9f : 0.35f;

        glPushMatrix();
        glTranslatef(c.x, baseY, c.z);
        glRotatef(c.rotY, 0.0f, 1.0f, 0.0f);
        glColor3f(c.r, c.g, c.b);

        glPushMatrix();
        glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
        gluCylinder(quadric, 0.32f * c.scale, 0.16f * c.scale, 1.5f * c.scale, 8, 1);
        glPopMatrix();

        float branchRotZ[3] = { 32.0f, -30.0f, 25.0f };
        float branchRotY[3] = { 0.0f, 120.0f, 240.0f };
        for (int b = 0; b < 3; b++) {
            glPushMatrix();
            glTranslatef(0.0f, 0.8f * c.scale, 0.0f);
            glRotatef(branchRotY[b], 0.0f, 1.0f, 0.0f);
            glRotatef(branchRotZ[b], 0.0f, 0.0f, 1.0f);
            glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
            gluCylinder(quadric, 0.18f * c.scale, 0.08f * c.scale, 1.2f * c.scale, 8, 1);
            glTranslatef(0.0f, 0.0f, 1.2f * c.scale);
            gluSphere(quadric, 0.14f * c.scale, 8, 6);
            glPopMatrix();
        }
        glPopMatrix();
    }

    // === إضافات على الشريط الرملي فقط (صخور + طحالب + أعشاب إضافية + نجوم بحر) ===
    const int numExtras = 18;
    for (int i = 0; i < numExtras; i++) {
        // توزيع على السكة الرملية فقط (115°..425° بعيداً عن شرفة الباب الأمامية)
        float deg = 115.0f + (i * 310.0f / numExtras);
        float a = deg * BIODOME_PI / 180.0f;
        float dist = 25.2f + (i % 3) * 1.9f;
        float x = cosf(a) * dist;
        float z = sinf(a) * dist;

        // 1) صخور بحرية
        glPushMatrix();
        glTranslatef(x, 0.45f + (i % 2) * 0.25f, z);
        glRotatef(i * 33.0f, 0.2f, 1.0f, 0.1f);
        glColor3f(0.28f + (i % 3) * 0.04f, 0.31f + (i % 2) * 0.03f, 0.35f);
        gluSphere(quadric, 0.85f + (i % 3) * 0.35f, 8, 6);
        glPopMatrix();

        // 2) طحالب خضراء منخفضة حول الصخور
        glPushMatrix();
        glTranslatef(x + 0.9f, 0.30f, z - 0.6f);
        glColor3f(0.09f, 0.45f + (i % 3) * 0.07f, 0.22f);
        drawBox(1.3f, 0.28f, 1.1f);
        glPopMatrix();

        // 3) أعشاب إضافية متمايلة
        glPushMatrix();
        glTranslatef(x - 0.8f, 0.25f, z + 0.7f);
        glColor3f(0.11f, 0.62f, 0.32f);
        float sway = sinf(animTime * 1.6f + i * 0.8f) * 0.35f;
        glBegin(GL_TRIANGLES);
        glNormal3f(0.0f, 0.0f, 1.0f);
        glVertex3f(-0.25f, 0.0f, 0.0f);
        glVertex3f(0.25f, 0.0f, 0.0f);
        glVertex3f(sway, 2.8f + (i % 3) * 0.9f, 0.0f);
        glEnd();
        glPopMatrix();

        // 4) نجوم البحر (حيوان مائي إضافي على الرمل)
        if (i % 3 == 0) {
            glPushMatrix();
            glTranslatef(x * 0.96f, 0.34f, z * 0.96f);
            glRotatef(i * 47.0f, 0.0f, 1.0f, 0.0f);
            glColor3f(0.96f, 0.42f, 0.18f);
            for (int arm = 0; arm < 5; arm++) {
                glPushMatrix();
                glRotatef(arm * 72.0f, 0.0f, 1.0f, 0.0f);
                glTranslatef(0.0f, 0.0f, 0.45f);
                drawBox(0.24f, 0.12f, 0.85f);
                glPopMatrix();
            }
            glPopMatrix();
        }
    }
}

// =========================================================
// رسم الأعشاب البحرية المتمايلة
// =========================================================
void BioDome::drawSeaweeds() {
    const int segs = 5;

    for (int i = 0; i < NUM_SEAWEED; i++) {
        const BioSeaweed& sw = seaweeds[i];
        float baseY = (i < 12) ? 1.9f : 0.32f;
        float segH = sw.height / segs;

        glPushMatrix();
        glTranslatef(sw.x, baseY, sw.z);
        glColor3f(sw.r, sw.g, sw.b);

        for (int blade = 0; blade < 2; blade++) {
            glPushMatrix();
            glRotatef(blade * 90.0f + i * 23.0f, 0.0f, 1.0f, 0.0f);
            glBegin(GL_QUAD_STRIP);
            glNormal3f(0.0f, 0.0f, 1.0f);
            for (int s = 0; s <= segs; s++) {
                float frac = (float)s / segs;
                float sway = sinf(animTime * 1.6f + sw.phase + frac * 1.8f) * 0.55f * frac;
                float w = sw.width * (1.0f - frac * 0.75f);
                float y = s * segH;
                glVertex3f(sway - w * 0.5f, y, 0.0f);
                glVertex3f(sway + w * 0.5f, y, 0.0f);
            }
            glEnd();
            glPopMatrix();
        }
        glPopMatrix();
    }
}

// =========================================================
// رسم سمكة واحدة
// =========================================================
void BioDome::drawSingleFish(const BioFish& f) {
    float x, z, dx, dz;
    float t = f.angle;

    if (f.isFigureEight) {
        x = f.radiusX * sinf(t);
        z = f.radiusZ * sinf(t) * cosf(t);
        dx = f.radiusX * cosf(t);
        dz = f.radiusZ * (cosf(t) * cosf(t) - sinf(t) * sinf(t));
    }
    else {
        x = f.radiusX * cosf(t);
        z = f.radiusZ * sinf(t);
        float dir = (f.speed >= 0.0f) ? 1.0f : -1.0f;
        dx = -f.radiusX * sinf(t) * dir;
        dz = f.radiusZ * cosf(t) * dir;
    }

    float y = f.heightY + sinf(animTime * 1.4f + f.tailPhase) * 0.45f;
    float headingDeg = atan2f(dx, dz) * 180.0f / BIODOME_PI;
    float tailWag = sinf(animTime * 6.5f + f.tailPhase) * 22.0f;
    float s = f.scale;

    glPushMatrix();
    glTranslatef(x, y, z);
    glRotatef(headingDeg, 0.0f, 1.0f, 0.0f);

    glColor3f(f.r, f.g, f.b);
    glBegin(GL_TRIANGLES);
    glNormal3f(0.6f, 0.5f, 0.5f);
    glVertex3f(0.0f, 0.0f, 1.2f * s);
    glVertex3f(0.0f, 0.45f * s, 0.1f * s);
    glVertex3f(0.32f * s, 0.0f, 0.1f * s);

    glNormal3f(-0.6f, 0.5f, 0.5f);
    glVertex3f(0.0f, 0.0f, 1.2f * s);
    glVertex3f(-0.32f * s, 0.0f, 0.1f * s);
    glVertex3f(0.0f, 0.45f * s, 0.1f * s);

    glNormal3f(0.6f, -0.5f, 0.5f);
    glVertex3f(0.0f, 0.0f, 1.2f * s);
    glVertex3f(0.32f * s, 0.0f, 0.1f * s);
    glVertex3f(0.0f, -0.40f * s, 0.1f * s);

    glNormal3f(-0.6f, -0.5f, 0.5f);
    glVertex3f(0.0f, 0.0f, 1.2f * s);
    glVertex3f(0.0f, -0.40f * s, 0.1f * s);
    glVertex3f(-0.32f * s, 0.0f, 0.1f * s);

    glNormal3f(0.6f, 0.5f, -0.5f);
    glVertex3f(0.0f, 0.0f, -1.1f * s);
    glVertex3f(0.32f * s, 0.0f, 0.1f * s);
    glVertex3f(0.0f, 0.45f * s, 0.1f * s);

    glNormal3f(-0.6f, 0.5f, -0.5f);
    glVertex3f(0.0f, 0.0f, -1.1f * s);
    glVertex3f(0.0f, 0.45f * s, 0.1f * s);
    glVertex3f(-0.32f * s, 0.0f, 0.1f * s);

    glNormal3f(0.6f, -0.5f, -0.5f);
    glVertex3f(0.0f, 0.0f, -1.1f * s);
    glVertex3f(0.0f, -0.40f * s, 0.1f * s);
    glVertex3f(0.32f * s, 0.0f, 0.1f * s);

    glNormal3f(-0.6f, -0.5f, -0.5f);
    glVertex3f(0.0f, 0.0f, -1.1f * s);
    glVertex3f(-0.32f * s, 0.0f, 0.1f * s);
    glVertex3f(0.0f, -0.40f * s, 0.1f * s);

    glColor3f(f.r * 0.8f, f.g * 0.8f, f.b * 0.8f);
    glNormal3f(1.0f, 0.0f, 0.0f);
    glVertex3f(0.0f, 0.42f * s, 0.30f * s);
    glVertex3f(0.0f, 0.85f * s, -0.25f * s);
    glVertex3f(0.0f, 0.25f * s, -0.55f * s);
    glEnd();

    glPushMatrix();
    glTranslatef(0.0f, 0.0f, -1.05f * s);
    glRotatef(tailWag, 0.0f, 1.0f, 0.0f);
    glColor3f(f.r * 0.85f, f.g * 0.85f, f.b * 0.85f);
    glBegin(GL_TRIANGLES);
    glNormal3f(1.0f, 0.0f, 0.0f);
    glVertex3f(0.0f, 0.0f, 0.0f);
    glVertex3f(0.0f, 0.50f * s, -0.75f * s);
    glVertex3f(0.0f, -0.50f * s, -0.75f * s);
    glEnd();
    glPopMatrix();

    glColor3f(0.05f, 0.05f, 0.08f);
    glPushMatrix();
    glTranslatef(0.16f * s, 0.12f * s, 0.72f * s);
    gluSphere(quadric, 0.07f * s, 6, 6);
    glPopMatrix();
    glPushMatrix();
    glTranslatef(-0.16f * s, 0.12f * s, 0.72f * s);
    gluSphere(quadric, 0.07f * s, 6, 6);
    glPopMatrix();
    glPopMatrix();
}

void BioDome::drawAllFish() {
    for (int i = 0; i < NUM_FISH; i++) {
        drawSingleFish(fishes[i]);
    }
}

// =========================================================
// رسم الإطار المعدني الصلب للبابين المنزلقين (زر B)
// =========================================================
void BioDome::drawSlidingDoorOpaque() {
    float slideOffset = doorProgress * 4.6f;
    float doorZ = 33.5f;

    glColor3f(0.36f, 0.43f, 0.50f);

    glPushMatrix();
    glTranslatef(-2.5f - slideOffset, 4.4f, doorZ);
    glPushMatrix(); glTranslatef(0.0f, 4.0f, 0.0f); drawBox(5.0f, 0.4f, 0.45f); glPopMatrix();
    glPushMatrix(); glTranslatef(0.0f, -4.0f, 0.0f); drawBox(5.0f, 0.4f, 0.45f); glPopMatrix();
    glPushMatrix(); glTranslatef(-2.3f, 0.0f, 0.0f); drawBox(0.4f, 8.4f, 0.45f); glPopMatrix();
    glPushMatrix(); glTranslatef(2.3f, 0.0f, 0.0f); drawBox(0.4f, 8.4f, 0.45f); glPopMatrix();
    glPopMatrix();

    glPushMatrix();
    glTranslatef(2.5f + slideOffset, 4.4f, doorZ);
    glPushMatrix(); glTranslatef(0.0f, 4.0f, 0.0f); drawBox(5.0f, 0.4f, 0.45f); glPopMatrix();
    glPushMatrix(); glTranslatef(0.0f, -4.0f, 0.0f); drawBox(5.0f, 0.4f, 0.45f); glPopMatrix();
    glPushMatrix(); glTranslatef(-2.3f, 0.0f, 0.0f); drawBox(0.4f, 8.4f, 0.45f); glPopMatrix();
    glPushMatrix(); glTranslatef(2.3f, 0.0f, 0.0f); drawBox(0.4f, 8.4f, 0.45f); glPopMatrix();
    glPopMatrix();
}

// =========================================================
// الأجزاء الشفافة
// =========================================================

// 1) فقاعات الهواء الصاعدة + قناديل بحر صغيرة شفافة (حيوان مائي إضافي)
void BioDome::drawBubbles() {
    glColor4f(0.75f, 0.94f, 1.0f, 0.45f);
    for (int i = 0; i < NUM_BUBBLES; i++) {
        const BioBubble& b = bubbles[i];
        float wx = sinf(animTime * 2.2f + b.wobblePhase) * 0.28f;
        float wz = cosf(animTime * 1.9f + b.wobblePhase) * 0.28f;

        glPushMatrix();
        glTranslatef(b.baseX + wx, b.y, b.baseZ + wz);
        gluSphere(quadric, b.radius, 8, 6);
        glPopMatrix();
    }

    // قناديل بحر صغيرة شفافة تسبح في الأطراف العليا بعيداً عن الباب
    for (int j = 0; j < 4; j++) {
        float ang = animTime * 0.18f + j * (BIODOME_PI * 0.5f) + 2.2f;
        float jx = cosf(ang) * (19.0f + (j % 2) * 3.0f);
        float jz = sinf(ang) * (19.0f + (j % 2) * 3.0f);
        float jy = 14.0f + sinf(animTime * 1.2f + j) * 1.4f + (j % 2) * 3.5f;

        glPushMatrix();
        glTranslatef(jx, jy, jz);
        glColor4f(0.90f, 0.55f, 0.98f, 0.42f);
        gluSphere(quadric, 0.95f, 12, 8);
        glColor4f(0.85f, 0.75f, 1.0f, 0.35f);
        for (int t = 0; t < 4; t++) {
            float ta = t * (BIODOME_PI * 0.5f);
            glPushMatrix();
            glTranslatef(cosf(ta) * 0.38f, -1.1f, sinf(ta) * 0.38f);
            drawBox(0.08f, 1.8f + sinf(animTime * 2.5f + t) * 0.2f, 0.08f);
            glPopMatrix();
        }
        glPopMatrix();
    }
}

void BioDome::drawSpecimenJarsGlass() {
    float tableCoords[4][3] = {
        { -18.0f,   0.0f,  90.0f },
        { 18.0f,   0.0f, -90.0f },
        { -11.0f, -18.0f,   0.0f },
        { 11.0f, -18.0f,   0.0f }
    };

    for (int t = 0; t < 4; t++) {
        glPushMatrix();
        glTranslatef(tableCoords[t][0], 0.12f, tableCoords[t][1]);
        glRotatef(tableCoords[t][2], 0.0f, 1.0f, 0.0f);
        glTranslatef(2.5f, 2.55f, 0.0f);

        for (int j = -1; j <= 1; j++) {
            glPushMatrix();
            glTranslatef(j * 0.52f, 0.0f, 0.0f);
            glColor4f(0.2f + (j + 1) * 0.3f, 0.85f, 0.65f, 0.55f);
            glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
            gluCylinder(quadric, 0.15f, 0.15f, 0.55f, 10, 1);
            glColor4f(0.75f, 0.92f, 1.0f, 0.35f);
            gluCylinder(quadric, 0.19f, 0.19f, 0.90f, 10, 1);
            glPopMatrix();
        }
        glPopMatrix();
    }
}

void BioDome::drawCentralTankGlass() {
    glColor4f(0.35f, 0.82f, 0.95f, 0.28f);
    glPushMatrix();
    glTranslatef(0.0f, 1.9f, 0.0f);
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
    gluCylinder(quadric, 6.45f, 6.45f, 11.1f, 32, 1);
    glPopMatrix();
}

void BioDome::drawSlidingDoorGlass() {
    float slideOffset = doorProgress * 4.6f;
    float doorZ = 33.5f;

    glColor4f(0.45f, 0.85f, 0.98f, 0.34f);

    glPushMatrix();
    glTranslatef(-2.5f - slideOffset, 4.4f, doorZ);
    drawBox(4.2f, 7.6f, 0.12f);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(2.5f + slideOffset, 4.4f, doorZ);
    drawBox(4.2f, 7.6f, 0.12f);
    glPopMatrix();
}

void BioDome::drawGlassDome() {
    const int slices = 36;
    const int stacks = 18;

    GLfloat glassSpec[] = { 0.9f, 0.95f, 1.0f, 1.0f };
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, glassSpec);
    glMateriali(GL_FRONT_AND_BACK, GL_SHININESS, 96);
    glColor4f(0.48f, 0.84f, 0.96f, 0.24f);

    for (int i = 0; i < stacks; i++) {
        float phi1 = (float)i * (BIODOME_PI * 0.5f) / stacks;
        float phi2 = (float)(i + 1) * (BIODOME_PI * 0.5f) / stacks;

        float y1 = BASE_HEIGHT + DOME_RADIUS * sinf(phi1);
        float y2 = BASE_HEIGHT + DOME_RADIUS * sinf(phi2);
        float r1 = DOME_RADIUS * cosf(phi1);
        float r2 = DOME_RADIUS * cosf(phi2);

        glBegin(GL_QUADS);
        for (int j = 0; j < slices; j++) {
            if (i < 2 && (j == 8 || j == 9)) continue;

            float th1 = (float)j * 2.0f * BIODOME_PI / slices;
            float th2 = (float)(j + 1) * 2.0f * BIODOME_PI / slices;

            float c1 = cosf(th1), s1 = sinf(th1);
            float c2 = cosf(th2), s2 = sinf(th2);

            glNormal3f(c1 * cosf(phi1), sinf(phi1), s1 * cosf(phi1));
            glVertex3f(c1 * r1, y1, s1 * r1);

            glNormal3f(c1 * cosf(phi2), sinf(phi2), s1 * cosf(phi2));
            glVertex3f(c1 * r2, y2, s1 * r2);

            glNormal3f(c2 * cosf(phi2), sinf(phi2), s2 * cosf(phi2));
            glVertex3f(c2 * r2, y2, s2 * r2);

            glNormal3f(c2 * cosf(phi1), sinf(phi1), s2 * cosf(phi1));
            glVertex3f(c2 * r1, y1, s2 * r1);
        }
        glEnd();
    }
}

// =========================================================
// تطبيق الإضاءة الداخلية المخصصة للقبة (GL_LIGHT2 فقط)
// =========================================================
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

// =========================================================
// 5. دالة الرسم الرئيسية draw()
// =========================================================
void BioDome::draw() {
    glPushMatrix();
    glPushAttrib(GL_ENABLE_BIT | GL_LIGHTING_BIT | GL_CURRENT_BIT | GL_DEPTH_BUFFER_BIT);

    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);

    applyInternalLight();

    if (staticDomeList != 0) {
        glCallList(staticDomeList);
    }
    drawCeilingLamp();
    drawCorals();
    drawSeaweeds();
    drawAllFish();
    drawSlidingDoorOpaque();

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    glDisable(GL_CULL_FACE);

    drawBubbles();
    drawSpecimenJarsGlass();
    drawCentralTankGlass();
    drawSlidingDoorGlass();

    if (glassDomeList != 0) {
        glCallList(glassDomeList);
    }

    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);

    glPopAttrib();
    glPopMatrix();
}
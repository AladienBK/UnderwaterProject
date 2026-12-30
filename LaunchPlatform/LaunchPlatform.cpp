#include "LaunchPlatform.h"
#include "../Core/TextureManager.h"
#include "LaunchPlatformStructure.h"
#include "LaunchPlatformRocket.h"
#include <cmath>
#include <cstdlib>

const float LaunchPlatform::ROCKET_BASE_Y = 18.0f;
const float LaunchPlatform::ROCKET_MAX_Y = 265.0f;
const float LaunchPlatform::STRAIGHT_HEIGHT = 28.0f;  // أول 28 وحدة يصعد بشكل مستقيم
const float LaunchPlatform::SINE_AMP = 26.0f;
const float LaunchPlatform::SINE_FREQ = 0.045f;

LaunchPlatform::LaunchPlatform() {
    quadric = NULL;
    staticPartsList = 0;

    texMetal = texHazard = texRocket = texCrate = -1;

    rocketLaunched = false;
    rocketFinished = false;
    rocketH = 0.0f;
    rocketX = 0.0f;
    rocketY = ROCKET_BASE_Y;
    rocketSpeed = 0.0f;
    rocketTiltZ = 0.0f;

    radarAngle = 0.0f;
    beaconAngle = 0.0f;
    clampArmAngle = 0.0f;
    flamePulse = 0.0f;

    prevKeyL = false;
    prevKeyP = false;

    cameraRef = NULL;
    rocketColliderId = -1;
    spawnCounter = 0;

    for (int i = 0; i < MAX_PARTICLES; i++) {
        particles[i].active = false;
        particles[i].life = 0.0f;
    }
}

LaunchPlatform::~LaunchPlatform() {
    if (quadric != NULL) { gluDeleteQuadric(quadric); quadric = NULL; }
    if (staticPartsList != 0) { glDeleteLists(staticPartsList, 1); staticPartsList = 0; }
}

void LaunchPlatform::init() {
    quadric = gluNewQuadric();
    gluQuadricNormals(quadric, GLU_SMOOTH);
    gluQuadricTexture(quadric, GL_TRUE);

    TextureManager texLoader;
    texMetal = texLoader.loadBMP("assets/LaunchPlatform/launch_metal.bmp");
    texHazard = texLoader.loadBMP("assets/LaunchPlatform/launch_hazard.bmp");
    texRocket = texLoader.loadBMP("assets/LaunchPlatform/launch_rocket.bmp");
    texCrate = texLoader.loadBMP("assets/LaunchPlatform/launch_crate.bmp");

    int loadedTextures[4] = { texMetal, texHazard, texRocket, texCrate };
    for (int i = 0; i < 4; i++) {
        if (loadedTextures[i] != -1) {
            glBindTexture(GL_TEXTURE_2D, (GLuint)loadedTextures[i]);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        }
    }
    glBindTexture(GL_TEXTURE_2D, 0);

    // إعداد الإضاءة الكاشفة GL_LIGHT4
    GLfloat spotAmbient[] = { 0.10f, 0.14f, 0.18f, 1.0f };
    GLfloat spotDiffuse[] = { 1.00f, 0.98f, 0.85f, 1.0f };
    GLfloat spotSpecular[] = { 1.00f, 1.00f, 0.92f, 1.0f };

    glLightfv(GL_LIGHT4, GL_AMBIENT, spotAmbient);
    glLightfv(GL_LIGHT4, GL_DIFFUSE, spotDiffuse);
    glLightfv(GL_LIGHT4, GL_SPECULAR, spotSpecular);
    glLightf(GL_LIGHT4, GL_SPOT_CUTOFF, 52.0f);
    glLightf(GL_LIGHT4, GL_SPOT_EXPONENT, 6.0f);
    glLightf(GL_LIGHT4, GL_CONSTANT_ATTENUATION, 1.0f);
    glLightf(GL_LIGHT4, GL_LINEAR_ATTENUATION, 0.0025f);
    glLightf(GL_LIGHT4, GL_QUADRATIC_ATTENUATION, 0.00003f);
    glEnable(GL_LIGHT4);

    buildStaticDisplayList();
}

void LaunchPlatform::buildStaticDisplayList() {
    staticPartsList = glGenLists(1);
    glNewList(staticPartsList, GL_COMPILE);
    LPStructure::drawPlatformStructure(quadric, texMetal, texHazard, texCrate);
    LPStructure::drawLaunchTowerBase(texMetal);
    LPStructure::drawControlCabinSolid(quadric, texMetal, texCrate);
    LPStructure::drawDivingStation(quadric, texMetal, texCrate);
    LPStructure::drawSpotlightTowers(quadric, texMetal, texCrate);
    glEndList();
}

int LaunchPlatform::addLocalCollider(Camera& cam, float minX, float maxX,
    float minY, float maxY,
    float minZ, float maxZ, bool active) {
    return cam.addCollider(
        minX + LP_WORLD_X, maxX + LP_WORLD_X,
        minY + LP_WORLD_Y, maxY + LP_WORLD_Y,
        minZ + LP_WORLD_Z, maxZ + LP_WORLD_Z,
        active
    );
}

void LaunchPlatform::registerColliders(Camera& cam) {
    cameraRef = &cam;

    // 1. الأعمدة الأربعة الداعمة للمنصة (نترك ما تحتها فارغاً للمشي)
    addLocalCollider(cam, -48.5f, -39.5f, 0.0f, 14.0f, 39.5f, 48.5f);
    addLocalCollider(cam, 39.5f, 48.5f, 0.0f, 14.0f, 39.5f, 48.5f);
    addLocalCollider(cam, -48.5f, -39.5f, 0.0f, 14.0f, -48.5f, -39.5f);
    addLocalCollider(cam, 39.5f, 48.5f, 0.0f, 14.0f, -48.5f, -39.5f);

    // 2. برج الإطلاق
    addLocalCollider(cam, -33.5f, -22.5f, 17.0f, 73.0f, -5.5f, 5.5f);

    // 3. الصاروخ (تصادم ديناميكي)
    rocketColliderId = addLocalCollider(cam, -8.5f, 8.5f, 17.0f, 60.0f, -8.5f, 8.5f, true);

    // 4. كابينة التحكم الزجاجية
    addLocalCollider(cam, 72.0f, 73.5f, 0.0f, 12.0f, -12.0f, 12.0f);
    addLocalCollider(cam, 55.0f, 73.0f, 0.0f, 12.0f, -12.5f, -11.0f);
    addLocalCollider(cam, 55.0f, 73.0f, 0.0f, 12.0f, 11.0f, 12.5f);
    addLocalCollider(cam, 54.5f, 56.0f, 0.0f, 12.0f, -12.0f, -4.0f);
    addLocalCollider(cam, 54.5f, 56.0f, 0.0f, 12.0f, 4.0f, 12.0f);
    addLocalCollider(cam, 66.5f, 71.0f, 0.0f, 4.5f, -7.0f, 7.0f);

    // 5. محطة الغوص
    addLocalCollider(cam, -73.5f, -54.5f, 0.0f, 10.0f, -12.5f, 12.5f);

    // 6. أبراج الإنارة الأربعة
    for (int i = 0; i < 4; i++) {
        float lx = LP_LIGHT_TOWERS[i][0];
        float lz = LP_LIGHT_TOWERS[i][1];
        addLocalCollider(cam, lx - 3.5f, lx + 3.5f, 0.0f, 48.0f, lz - 3.5f, lz + 3.5f);
    }

    // 7. حواجز تصادم على حواف المنصة (الدرابزين) لمنع السقوط من فوقها
    // الحافة الخلفية (-Z) والجانبيتان (-X و +X)
    addLocalCollider(cam, -53.2f, 53.2f, 17.0f, 23.0f, -53.2f, -51.2f);
    addLocalCollider(cam, -53.2f, -51.2f, 17.0f, 23.0f, -53.2f, 53.2f);
    addLocalCollider(cam, 51.2f, 53.2f, 17.0f, 23.0f, -53.2f, 53.2f);
    // الحافة الأمامية (+Z) مقسومة حول فتحة المنحدر (من X=-6 إلى +6 مفتوحة)
    addLocalCollider(cam, -53.2f, -6.2f, 17.0f, 23.0f, 51.2f, 53.2f);
    addLocalCollider(cam, 6.2f, 53.2f, 17.0f, 23.0f, 51.2f, 53.2f);

    // 8. حواجز تصادم على جانبي المنحدر لمنع الوقوع أثناء الصعود والنزول
    addLocalCollider(cam, -7.2f, -5.6f, 0.0f, 22.0f, 52.5f, 73.5f);
    addLocalCollider(cam, 5.6f, 7.2f, 0.0f, 22.0f, 52.5f, 73.5f);
}

// حساب ارتفاع السطح حتى يصعد اللاعب على المنحدر (Z من 73 إلى 53) وفوق المنصة (Y = 17)
float LaunchPlatform::getSurfaceHeight(float worldX, float worldZ, float fallbackGround) const {
    float lx = worldX - LP_WORLD_X;
    float lz = worldZ - LP_WORLD_Z;

    // 1. إذا كان اللاعب فوق المنحدر الأمامي
    if (lx >= -6.0f && lx <= 6.0f && lz >= 53.0f && lz <= 73.0f) {
        float t = (73.0f - lz) / 20.0f; // من 0 عند الأرض (Z=73) إلى 1 عند السطح (Z=53)
        float rampY = 17.0f * t;
        return (rampY > fallbackGround) ? rampY : fallbackGround;
    }

    // 2. إذا كان اللاعب فوق سطح المنصة العلوي
    if (lx >= -53.0f && lx <= 53.0f && lz >= -53.0f && lz <= 53.0f) {
        float camY = (cameraRef != NULL) ? cameraRef->getY() : 0.0f;
        // إذا كان فوق مستوى 13 يمشي على السطح العلوي (17)، وإلا يمشي تحت المنصة بحرية
        if (camY >= 13.0f) {
            return (17.0f > fallbackGround) ? 17.0f : fallbackGround;
        }
    }

    return fallbackGround;
}

void LaunchPlatform::handleKey(bool keys[256]) {
    bool keyL = keys['L'];
    if (keyL && !prevKeyL && !rocketLaunched) {
        rocketLaunched = true;
        rocketFinished = false;
        rocketSpeed = 0.16f;
        if (cameraRef != NULL && rocketColliderId != -1) {
            cameraRef->setColliderActive(rocketColliderId, false);
        }
    }
    prevKeyL = keyL;

    bool keyP = keys['P'];
    if (keyP && !prevKeyP) {
        rocketLaunched = false;
        rocketFinished = false;
        rocketH = 0.0f;
        rocketX = 0.0f;
        rocketY = ROCKET_BASE_Y;
        rocketSpeed = 0.0f;
        rocketTiltZ = 0.0f;

        for (int i = 0; i < MAX_PARTICLES; i++) particles[i].active = false;
        if (cameraRef != NULL && rocketColliderId != -1) {
            cameraRef->setColliderActive(rocketColliderId, true);
        }
    }
    prevKeyP = keyP;
}

void LaunchPlatform::update() {
    radarAngle += 1.4f;
    if (radarAngle >= 360.0f) radarAngle -= 360.0f;

    beaconAngle += (rocketLaunched && !rocketFinished) ? 7.5f : 2.5f;
    if (beaconAngle >= 360.0f) beaconAngle -= 360.0f;

    flamePulse += 0.35f;
    if (flamePulse > 6.28318f) flamePulse -= 6.28318f;

    if (rocketLaunched) { if (clampArmAngle < 65.0f) clampArmAngle += 2.4f; }
    else { if (clampArmAngle > 0.0f)  clampArmAngle -= 2.2f; }

    if (rocketLaunched && !rocketFinished) {
        if (rocketSpeed < 0.95f) rocketSpeed += 0.02f;
        rocketH += rocketSpeed;
        rocketY = ROCKET_BASE_Y + rocketH;

        // المرحلة 1: صعود مستقيم حتى STRAIGHT_HEIGHT
        if (rocketH <= STRAIGHT_HEIGHT) {
            rocketX = 0.0f;
            rocketTiltZ = 0.0f;
        }
        // المرحلة 2: انتقال ناعم ثم مسار Sine Wave
        else {
            float waveH = rocketH - STRAIGHT_HEIGHT;
            float blend = (waveH < 25.0f) ? (waveH / 25.0f) : 1.0f;
            rocketX = blend * SINE_AMP * sinf(waveH * SINE_FREQ);

            float dx_dy = blend * SINE_AMP * SINE_FREQ * cosf(waveH * SINE_FREQ);
            rocketTiltZ = -atanf(dx_dy) * (180.0f / LP_PI);
        }

        if (rocketY < 195.0f) {
            spawnCounter++;
            if (spawnCounter >= 1) { spawnParticle(); spawnCounter = 0; }
        }
        if (rocketY >= ROCKET_MAX_Y) rocketFinished = true;
    }

    updateParticles();
}

void LaunchPlatform::spawnParticle() {
    for (int i = 0; i < MAX_PARTICLES; i++) {
        if (!particles[i].active) {
            particles[i].active = true;
            particles[i].x = rocketX + ((rand() % 100) / 100.0f - 0.5f) * 5.2f;
            particles[i].y = rocketY - 1.5f;
            particles[i].z = ((rand() % 100) / 100.0f - 0.5f) * 5.2f;
            particles[i].vx = ((rand() % 100) / 100.0f - 0.5f) * 0.25f;
            particles[i].vy = -0.18f + ((rand() % 100) / 100.0f) * 0.25f;
            particles[i].vz = ((rand() % 100) / 100.0f - 0.5f) * 0.25f;
            particles[i].size = 1.25f + ((rand() % 100) / 100.0f) * 1.25f;
            particles[i].life = 1.0f;
            break;
        }
    }
}

void LaunchPlatform::updateParticles() {
    for (int i = 0; i < MAX_PARTICLES; i++) {
        if (particles[i].active) {
            particles[i].x += particles[i].vx;
            particles[i].y += particles[i].vy;
            particles[i].z += particles[i].vz;
            particles[i].vy += 0.018f;
            particles[i].size += 0.045f;
            particles[i].life -= 0.018f;
            if (particles[i].life <= 0.0f || particles[i].y > 170.0f) {
                particles[i].active = false;
            }
        }
    }
}

void LaunchPlatform::updateSpotlight4() {
    GLfloat spotPos[] = { 66.0f, 46.0f, 66.0f, 1.0f };
    float targetY = (rocketY < 90.0f) ? (rocketY + 14.0f) : 104.0f;
    float dx = rocketX - 66.0f;
    float dy = targetY - 46.0f;
    float dz = -66.0f;
    float len = sqrtf(dx * dx + dy * dy + dz * dz);
    if (len < 0.001f) len = 1.0f;

    GLfloat spotDir[] = { dx / len, dy / len, dz / len };
    glLightfv(GL_LIGHT4, GL_POSITION, spotPos);
    glLightfv(GL_LIGHT4, GL_SPOT_DIRECTION, spotDir);
}

void LaunchPlatform::draw() {
    glPushAttrib(GL_ENABLE_BIT | GL_LIGHTING_BIT | GL_CURRENT_BIT | GL_DEPTH_BUFFER_BIT);
    glPushMatrix(); // <-- إضافة حماية للمصفوفة
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);

    updateSpotlight4();

    if (staticPartsList != 0) glCallList(staticPartsList);

    LPRocket::drawAnimatedTowerParts(quadric, radarAngle, beaconAngle, clampArmAngle,
        rocketLaunched, rocketFinished);
    LPRocket::drawRocket(quadric, texRocket, rocketX, rocketY, rocketTiltZ, rocketFinished);
    LPRocket::drawTransparentParts(quadric, rocketX, rocketY, rocketTiltZ, flamePulse,
        rocketLaunched, rocketFinished, particles, MAX_PARTICLES);

    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);

    glPopMatrix(); // <-- استعادة المصفوفة
    glPopAttrib();
}
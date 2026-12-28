#include "LaunchPlatform.h"
#include "TextureManager.h"
#include <cmath>
#include <cstdlib>

// ثابت باي لتحويل الزوايا من الراديان إلى الدرجات
static const float LP_PI = 3.14159265f;

// مواقع أبراج الإنارة الأربعة المستقلة خارج المنصة (في الزوايا الأربع للمنطقة)
static const float LIGHT_TOWERS[4][2] = {
    { -66.0f, -66.0f },
    {  66.0f, -66.0f },
    { -66.0f,  66.0f },
    {  66.0f,  66.0f }
};

// تعريف الثوابت الساكنة لمنطقة بشير
const float LaunchPlatform::WORLD_X = -130.0f;
const float LaunchPlatform::WORLD_Y = 0.0f;
const float LaunchPlatform::WORLD_Z = 120.0f;

// ثوابت مسار الموجة الجيبية (Sine Wave) للصاروخ العملاق
const float LaunchPlatform::ROCKET_BASE_Y = 18.0f;  // فوق السطح العلوي للمنصة (Y = 17)
const float LaunchPlatform::ROCKET_MAX_Y = 265.0f; // أعلى بكثير من سطح البحر (Y = 170)
const float LaunchPlatform::SINE_AMP = 26.0f;  // سعة متناسبة مع المساحة 150×150
const float LaunchPlatform::SINE_FREQ = 0.045f; // التردد الزاوي للموجة

// ============================================================================
// الباني والهادم (Constructor & Destructor)
// ============================================================================
LaunchPlatform::LaunchPlatform() {
    quadric = NULL;
    staticPartsList = 0;

    texMetal = -1;
    texHazard = -1;
    texRocket = -1;
    texCrate = -1;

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
    if (quadric != NULL) {
        gluDeleteQuadric(quadric);
        quadric = NULL;
    }
    if (staticPartsList != 0) {
        glDeleteLists(staticPartsList, 1);
        staticPartsList = 0;
    }
}

// ============================================================================
// التهيئة (تُستدعى مرة واحدة داخل InitGL في main.cpp)
// ============================================================================
void LaunchPlatform::init() {
    // 1. إنشاء كائن GLU لرسم الأسطوانات والكرات مع تفعيل النواظم والإكساء
    quadric = gluNewQuadric();
    gluQuadricNormals(quadric, GLU_SMOOTH);
    gluQuadricTexture(quadric, GL_TRUE);

    // 2. تحميل خامات BMP الخاصة بمنصة الإطلاق عبر TextureManager
    TextureManager texLoader;
    texMetal = texLoader.loadBMP("assets/launch_metal.bmp");
    texHazard = texLoader.loadBMP("assets/launch_hazard.bmp");
    texRocket = texLoader.loadBMP("assets/launch_rocket.bmp");
    texCrate = texLoader.loadBMP("assets/launch_crate.bmp");

    // تفعيل تكرار الخامات (GL_REPEAT) على الأسطح الكبيرة في حال نجاح التحميل
    int loadedTextures[4] = { texMetal, texHazard, texRocket, texCrate };
    for (int i = 0; i < 4; i++) {
        if (loadedTextures[i] != -1) {
            glBindTexture(GL_TEXTURE_2D, (GLuint)loadedTextures[i]);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        }
    }
    glBindTexture(GL_TEXTURE_2D, 0);

    // 3. إعداد خصائص الإضاءة الكاشفة المخصصة لهذه المنطقة فقط: GL_LIGHT4
    GLfloat spotAmbient[] = { 0.10f, 0.14f, 0.18f, 1.0f };
    GLfloat spotDiffuse[] = { 1.00f, 0.98f, 0.85f, 1.0f }; // ضوء كاشف أبيض دافئ قوي
    GLfloat spotSpecular[] = { 1.00f, 1.00f, 0.92f, 1.0f };

    glLightfv(GL_LIGHT4, GL_AMBIENT, spotAmbient);
    glLightfv(GL_LIGHT4, GL_DIFFUSE, spotDiffuse);
    glLightfv(GL_LIGHT4, GL_SPECULAR, spotSpecular);

    // ضبط خصائص الكاشف (Spotlight) لتغطية المنصة الكبيرة بوضوح
    glLightf(GL_LIGHT4, GL_SPOT_CUTOFF, 52.0f);
    glLightf(GL_LIGHT4, GL_SPOT_EXPONENT, 6.0f);
    glLightf(GL_LIGHT4, GL_CONSTANT_ATTENUATION, 1.0f);
    glLightf(GL_LIGHT4, GL_LINEAR_ATTENUATION, 0.0025f);
    glLightf(GL_LIGHT4, GL_QUADRATIC_ATTENUATION, 0.00003f);
    glEnable(GL_LIGHT4);

    // 4. بناء Display List للمجسمات الثابتة (متطلب إضافي لتحسين الأداء)
    buildStaticDisplayList();
}

// ============================================================================
// تسجيل صناديق التصادم ثلاثية الأبعاد (تحويل المحلي -> العالمي)
// ============================================================================
int LaunchPlatform::addLocalCollider(Camera& cam, float minX, float maxX,
    float minY, float maxY,
    float minZ, float maxZ, bool active) {
    // تحويل الإحداثيات المحلية إلى عالمية بجمع مركز المنطقة (-130, 0, 120)
    return cam.addCollider(
        minX + WORLD_X, maxX + WORLD_X,
        minY + WORLD_Y, maxY + WORLD_Y,
        minZ + WORLD_Z, maxZ + WORLD_Z,
        active
    );
}

void LaunchPlatform::registerColliders(Camera& cam) {
    cameraRef = &cam;

    // 1. الأعمدة الأربعة الضخمة الداعمة للمنصة (من Y = 0 إلى Y = 14)
    // المساحة بين الأعمدة (79 × 79) فارغة تماماً ليتمكن اللاعب من المشي تحت المنصة بحرية
    addLocalCollider(cam, -48.5f, -39.5f, 0.0f, 14.0f, 39.5f, 48.5f); // عمود أمامي يسار
    addLocalCollider(cam, 39.5f, 48.5f, 0.0f, 14.0f, 39.5f, 48.5f); // عمود أمامي يمين
    addLocalCollider(cam, -48.5f, -39.5f, 0.0f, 14.0f, -48.5f, -39.5f); // عمود خلفي يسار
    addLocalCollider(cam, 39.5f, 48.5f, 0.0f, 14.0f, -48.5f, -39.5f); // عمود خلفي يمين

    // 2. سطح المنصة المرفوعة: يبدأ من minY = 14.0 حتى لا يمنع المشي تحتها
    addLocalCollider(cam, -53.5f, 53.5f, 14.0f, 17.2f, -53.5f, 53.5f);

    // 3. برج الإطلاق والقياس الكبير فوق المنصة
    addLocalCollider(cam, -33.5f, -22.5f, 17.0f, 73.0f, -5.5f, 5.5f);

    // 4. الصاروخ العملاق (تصادم ديناميكي يُعطّل عند الإطلاق ويُفعّل عند الإعادة)
    rocketColliderId = addLocalCollider(cam, -8.5f, 8.5f, 17.0f, 60.0f, -8.5f, 8.5f, true);

    // 5. كابينة التحكم الزجاجية على القاع خارج المنصة يميناً (X: 55..73, Z: -12..+12)
    // فتحة الباب واسعة في الجدار الغربي (-X) بين Z=-4 و Z=+4 لدخول اللاعب
    addLocalCollider(cam, 72.0f, 73.5f, 0.0f, 12.0f, -12.0f, 12.0f); // الجدار الخلفي (+X)
    addLocalCollider(cam, 55.0f, 73.0f, 0.0f, 12.0f, -12.5f, -11.0f); // الجدار الشمالي (-Z)
    addLocalCollider(cam, 55.0f, 73.0f, 0.0f, 12.0f, 11.0f, 12.5f); // الجدار الجنوبي (+Z)
    addLocalCollider(cam, 54.5f, 56.0f, 0.0f, 12.0f, -12.0f, -4.0f); // يسار الباب (-X)
    addLocalCollider(cam, 54.5f, 56.0f, 0.0f, 12.0f, 4.0f, 12.0f); // يمين الباب (-X)
    addLocalCollider(cam, 66.5f, 71.0f, 0.0f, 4.5f, -7.0f, 7.0f); // طاولة أجهزة التحكم الداخلية

    // 6. محطة معدات الغوص على القاع خارج المنصة يساراً (X: -73..-55, Z: -12..+12)
    addLocalCollider(cam, -73.5f, -54.5f, 0.0f, 10.0f, -12.5f, 12.5f);

    // 7. أبراج الإنارة الأربعة المستقلة على الزوايا الأربع للمنطقة (±66, ±66)
    for (int i = 0; i < 4; i++) {
        float lx = LIGHT_TOWERS[i][0];
        float lz = LIGHT_TOWERS[i][1];
        addLocalCollider(cam, lx - 3.5f, lx + 3.5f, 0.0f, 48.0f, lz - 3.5f, lz + 3.5f);
    }
}

// ============================================================================
// معالجة أزرار لوحة المفاتيح المحجوزة لبشير فقط ('L' و 'P')
// ============================================================================
void LaunchPlatform::handleKey(bool keys[256]) {
    // زر 'L': إطلاق الصاروخ نحو الأعلى وفق مسار Sine Wave
    bool keyL = keys['L'];
    if (keyL && !prevKeyL) {
        if (!rocketLaunched) {
            rocketLaunched = true;
            rocketFinished = false;
            rocketSpeed = 0.16f; // سرعة ابتدائية ناعمة عند الإقلاع

            // تعطيل صندوق تصادم الصاروخ لأنه غادر المنصة
            if (cameraRef != NULL && rocketColliderId != -1) {
                cameraRef->setColliderActive(rocketColliderId, false);
            }
        }
    }
    prevKeyL = keyL;

    // زر 'P': إعادة الصاروخ إلى منصته للاستعداد لإطلاق جديد
    bool keyP = keys['P'];
    if (keyP && !prevKeyP) {
        rocketLaunched = false;
        rocketFinished = false;
        rocketH = 0.0f;
        rocketX = 0.0f;
        rocketY = ROCKET_BASE_Y;
        rocketSpeed = 0.0f;
        rocketTiltZ = 0.0f;

        // تصفير جميع الفقاعات السابقة
        for (int i = 0; i < MAX_PARTICLES; i++) {
            particles[i].active = false;
        }

        // إعادة تفعيل صندوق تصادم الصاروخ على المنصة
        if (cameraRef != NULL && rocketColliderId != -1) {
            cameraRef->setColliderActive(rocketColliderId, true);
        }
    }
    prevKeyP = keyP;
}

// ============================================================================
// تحديث الحركة في كل إطار (Animation & Sine Wave Physics)
// ============================================================================
void LaunchPlatform::update() {
    // 1. دوران هوائي الرادار ومصابيح التحذير باستمرار
    radarAngle += 1.4f;
    if (radarAngle >= 360.0f) radarAngle -= 360.0f;

    // تسريع دوران مصابيح التحذير أثناء إطلاق الصاروخ
    beaconAngle += (rocketLaunched && !rocketFinished) ? 7.5f : 2.5f;
    if (beaconAngle >= 360.0f) beaconAngle -= 360.0f;

    flamePulse += 0.35f;
    if (flamePulse > 6.28318f) flamePulse -= 6.28318f;

    // 2. تحريك ذراع التثبيت: تفتح للخلف بزاوية 65 درجة عند الإطلاق وتغلق عند الإعادة
    if (rocketLaunched) {
        if (clampArmAngle < 65.0f) clampArmAngle += 2.4f;
    }
    else {
        if (clampArmAngle > 0.0f) clampArmAngle -= 2.2f;
    }

    // 3. تحديث حركة الصاروخ وفق معادلة الموجة الجيبية (Sine Wave)
    if (rocketLaunched && !rocketFinished) {
        // تسارع تدريجي حتى الوصول لسرعة الانطلاق القصوى
        if (rocketSpeed < 0.95f) {
            rocketSpeed += 0.02f;
        }

        // زيادة الارتفاع
        rocketH += rocketSpeed;
        rocketY = ROCKET_BASE_Y + rocketH;

        // حساب الإزاحة الأفقية: x(h) = A * sin(omega * h)
        rocketX = SINE_AMP * sinf(rocketH * SINE_FREQ);

        // حساب زاوية الميلان من المشتقة: dx/dy = A * omega * cos(omega * h)
        float dx_dy = SINE_AMP * SINE_FREQ * cosf(rocketH * SINE_FREQ);
        rocketTiltZ = -atanf(dx_dy) * (180.0f / LP_PI);

        // توليد فقاعات ودخان كثيف أسفل فوهة الصاروخ العملاق
        if (rocketY < 195.0f) {
            spawnCounter++;
            if (spawnCounter >= 1) {
                spawnParticle();
                spawnCounter = 0;
            }
        }

        // إيقاف التحديث بعد تجاوز أقصى ارتفاع (فوق سطح البحر Y=170)
        if (rocketY >= ROCKET_MAX_Y) {
            rocketFinished = true;
        }
    }

    // 4. تحديث حركة الفقاعات وتلاشيها
    updateParticles();
}

// ============================================================================
// إدارة الفقاعات والدخان (Particle System بسيط متناسب مع الصاروخ الكبير)
// ============================================================================
void LaunchPlatform::spawnParticle() {
    for (int i = 0; i < MAX_PARTICLES; i++) {
        if (!particles[i].active) {
            particles[i].active = true;
            float randX = ((rand() % 100) / 100.0f - 0.5f) * 5.2f;
            float randZ = ((rand() % 100) / 100.0f - 0.5f) * 5.2f;

            particles[i].x = rocketX + randX;
            particles[i].y = rocketY - 1.5f;
            particles[i].z = randZ;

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

            // بعد الاندفاع للأسفل تبدأ الفقاعات بالصعود للأعلى والتمدد
            particles[i].vy += 0.018f;
            particles[i].size += 0.045f;
            particles[i].life -= 0.018f;

            if (particles[i].life <= 0.0f || particles[i].y > 170.0f) {
                particles[i].active = false;
            }
        }
    }
}

// ============================================================================
// دوال الرسم المساعدة (أسلوب المحاضرات: Quads + Normals + TexCoords)
// ============================================================================
void LaunchPlatform::bindTex(int texID) {
    if (texID != -1) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, (GLuint)texID);
    }
    else {
        glDisable(GL_TEXTURE_2D);
    }
}

void LaunchPlatform::setEmissive(float r, float g, float b) {
    GLfloat em[] = { r, g, b, 1.0f };
    glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, em);
}

void LaunchPlatform::resetEmissive() {
    GLfloat noEm[] = { 0.0f, 0.0f, 0.0f, 1.0f };
    glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, noEm);
}

// رسم متوازي مستطيلات متمركز حول (0,0,0) مع نواظم دقيقة وإحداثيات إكساء
void LaunchPlatform::drawBox(float w, float h, float d, float repX, float repY) {
    float hx = w * 0.5f;
    float hy = h * 0.5f;
    float hz = d * 0.5f;

    glBegin(GL_QUADS);
    // الوجه الأمامي (+Z)
    glNormal3f(0.0f, 0.0f, 1.0f);
    glTexCoord2f(0.0f, 0.0f); glVertex3f(-hx, -hy, hz);
    glTexCoord2f(repX, 0.0f); glVertex3f(hx, -hy, hz);
    glTexCoord2f(repX, repY); glVertex3f(hx, hy, hz);
    glTexCoord2f(0.0f, repY); glVertex3f(-hx, hy, hz);

    // الوجه الخلفي (-Z)
    glNormal3f(0.0f, 0.0f, -1.0f);
    glTexCoord2f(0.0f, 0.0f); glVertex3f(hx, -hy, -hz);
    glTexCoord2f(repX, 0.0f); glVertex3f(-hx, -hy, -hz);
    glTexCoord2f(repX, repY); glVertex3f(-hx, hy, -hz);
    glTexCoord2f(0.0f, repY); glVertex3f(hx, hy, -hz);

    // الوجه الأيسر (-X)
    glNormal3f(-1.0f, 0.0f, 0.0f);
    glTexCoord2f(0.0f, 0.0f); glVertex3f(-hx, -hy, -hz);
    glTexCoord2f(repX, 0.0f); glVertex3f(-hx, -hy, hz);
    glTexCoord2f(repX, repY); glVertex3f(-hx, hy, hz);
    glTexCoord2f(0.0f, repY); glVertex3f(-hx, hy, -hz);

    // الوجه الأيمن (+X)
    glNormal3f(1.0f, 0.0f, 0.0f);
    glTexCoord2f(0.0f, 0.0f); glVertex3f(hx, -hy, hz);
    glTexCoord2f(repX, 0.0f); glVertex3f(hx, -hy, -hz);
    glTexCoord2f(repX, repY); glVertex3f(hx, hy, -hz);
    glTexCoord2f(0.0f, repY); glVertex3f(hx, hy, hz);

    // الوجه العلوي (+Y)
    glNormal3f(0.0f, 1.0f, 0.0f);
    glTexCoord2f(0.0f, 0.0f); glVertex3f(-hx, hy, hz);
    glTexCoord2f(repX, 0.0f); glVertex3f(hx, hy, hz);
    glTexCoord2f(repX, repY); glVertex3f(hx, hy, -hz);
    glTexCoord2f(0.0f, repY); glVertex3f(-hx, hy, -hz);

    // الوجه السفلي (-Y)
    glNormal3f(0.0f, -1.0f, 0.0f);
    glTexCoord2f(0.0f, 0.0f); glVertex3f(-hx, -hy, -hz);
    glTexCoord2f(repX, 0.0f); glVertex3f(hx, -hy, -hz);
    glTexCoord2f(repX, repY); glVertex3f(hx, -hy, hz);
    glTexCoord2f(0.0f, repY); glVertex3f(-hx, -hy, hz);
    glEnd();
}

// رسم أسطوانة عمودية على محور +Y
void LaunchPlatform::drawCylinderY(float baseR, float topR, float height, int slices) {
    glPushMatrix();
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
    gluCylinder(quadric, baseR, topR, height, slices, 4);

    if (baseR > 0.0f) {
        glPushMatrix();
        glRotatef(180.0f, 1.0f, 0.0f, 0.0f);
        gluDisk(quadric, 0.0f, baseR, slices, 1);
        glPopMatrix();
    }
    if (topR > 0.0f) {
        glPushMatrix();
        glTranslatef(0.0f, 0.0f, height);
        gluDisk(quadric, 0.0f, topR, slices, 1);
        glPopMatrix();
    }
    glPopMatrix();
}

// ============================================================================
// بناء Display List لجميع الأجزاء الهندسية الثابتة
// ============================================================================
void LaunchPlatform::buildStaticDisplayList() {
    staticPartsList = glGenLists(1);
    glNewList(staticPartsList, GL_COMPILE);
    drawPlatformStructure();
    drawLaunchTowerBase();
    drawControlCabinSolid();
    drawDivingStation();
    drawSpotlightTowers();
    glEndList();
}

// --- 1. هيكل المنصة المعدنية الكبيرة (106 × 106) والأعمدة والمنحدر ---
void LaunchPlatform::drawPlatformStructure() {
    // السطح الرئيسي المرفوع (Y = 14 إلى Y = 17، أبعاد 106 × 106)
    bindTex(texMetal);
    glColor3f(0.55f, 0.60f, 0.65f);
    glPushMatrix();
    glTranslatef(0.0f, 15.5f, 0.0f);
    drawBox(106.0f, 3.0f, 106.0f, 12.0f, 12.0f);
    glPopMatrix();

    // إطار تحذيري حول حواف المنصة
    bindTex(texHazard);
    glColor3f(0.90f, 0.72f, 0.12f);
    float edgeOffsets[4][3] = {
        {   0.0f, 15.5f,  53.35f }, // أمامي
        {   0.0f, 15.5f, -53.35f }, // خلفي
        { -53.35f, 15.5f,  0.0f  }, // أيسر
        {  53.35f, 15.5f,  0.0f  }  // أيمن
    };
    for (int i = 0; i < 4; i++) {
        glPushMatrix();
        glTranslatef(edgeOffsets[i][0], edgeOffsets[i][1], edgeOffsets[i][2]);
        if (i < 2) drawBox(106.8f, 2.2f, 0.7f, 20.0f, 1.0f);
        else       drawBox(0.7f, 2.2f, 106.8f, 20.0f, 1.0f);
        glPopMatrix();
    }

    // الأعمدة الأربعة الضخمة الداعمة عند الزوايا (±44, ±44) من Y=0 إلى Y=14
    float pillarPos[4][2] = {
        { -44.0f,  44.0f }, {  44.0f,  44.0f },
        { -44.0f, -44.0f }, {  44.0f, -44.0f }
    };
    for (int i = 0; i < 4; i++) {
        glPushMatrix();
        glTranslatef(pillarPos[i][0], 0.0f, pillarPos[i][1]);

        // قاعدة ثقيلة على القاع (9 × 9)
        bindTex(texCrate);
        glColor3f(0.32f, 0.35f, 0.38f);
        glPushMatrix();
        glTranslatef(0.0f, 1.25f, 0.0f);
        drawBox(9.0f, 2.5f, 9.0f, 2.0f, 1.0f);
        glPopMatrix();

        // العمود الأسطواني المعدني الضخم
        bindTex(texMetal);
        glColor3f(0.45f, 0.50f, 0.55f);
        drawCylinderY(3.4f, 3.0f, 14.2f, 24);

        // تاج تثبيت علوي أسفل المنصة
        glColor3f(0.28f, 0.32f, 0.36f);
        glTranslatef(0.0f, 12.8f, 0.0f);
        drawBox(8.2f, 2.4f, 8.2f, 2.0f, 1.0f);
        glPopMatrix();
    }

    // قاعدة إطلاق الصاروخ العملاقة ومصدّ اللهب في مركز المنصة (0, 17, 0)
    glDisable(GL_TEXTURE_2D);
    glPushMatrix();
    glTranslatef(0.0f, 17.02f, 0.0f);
    glColor3f(0.22f, 0.24f, 0.27f);
    drawCylinderY(14.5f, 12.8f, 1.0f, 32);

    // حلقة تحذير صفراء حول فوهة الإطلاق
    glColor3f(0.88f, 0.68f, 0.10f);
    glPushMatrix();
    glTranslatef(0.0f, 1.02f, 0.0f);
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
    gluDisk(quadric, 9.0f, 11.8f, 32, 1);
    glPopMatrix();

    // حفرة مصدّ اللهب الداكنة في المركز
    glColor3f(0.08f, 0.09f, 0.11f);
    glTranslatef(0.0f, 1.04f, 0.0f);
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
    gluDisk(quadric, 0.0f, 9.0f, 28, 1);
    glPopMatrix();

    // الدرابزين المحيط بالمنصة (نترك فتحة في الوسط الأمامي +Z للمنحدر من X=-6.5 إلى +6.5)
    glColor3f(0.85f, 0.65f, 0.10f);
    // الضلع الخلفي (-Z) والجانبين (-X و +X)
    glPushMatrix(); glTranslatef(0.0f, 20.2f, -52.2f); drawBox(104.4f, 0.35f, 0.35f); glPopMatrix();
    glPushMatrix(); glTranslatef(0.0f, 18.6f, -52.2f); drawBox(104.4f, 0.25f, 0.25f); glPopMatrix();
    glPushMatrix(); glTranslatef(-52.2f, 20.2f, 0.0f); drawBox(0.35f, 0.35f, 104.4f); glPopMatrix();
    glPushMatrix(); glTranslatef(-52.2f, 18.6f, 0.0f); drawBox(0.25f, 0.25f, 104.4f); glPopMatrix();
    glPushMatrix(); glTranslatef(52.2f, 20.2f, 0.0f); drawBox(0.35f, 0.35f, 104.4f); glPopMatrix();
    glPushMatrix(); glTranslatef(52.2f, 18.6f, 0.0f); drawBox(0.25f, 0.25f, 104.4f); glPopMatrix();

    // الضلع الأمامي (+Z) مقسوم لجزأين حول فتحة المنحدر العريض
    glPushMatrix(); glTranslatef(-29.35f, 20.2f, 52.2f); drawBox(45.7f, 0.35f, 0.35f); glPopMatrix();
    glPushMatrix(); glTranslatef(-29.35f, 18.6f, 52.2f); drawBox(45.7f, 0.25f, 0.25f); glPopMatrix();
    glPushMatrix(); glTranslatef(29.35f, 20.2f, 52.2f); drawBox(45.7f, 0.35f, 0.35f); glPopMatrix();
    glPushMatrix(); glTranslatef(29.35f, 18.6f, 52.2f); drawBox(45.7f, 0.25f, 0.25f); glPopMatrix();

    // قوائم الدرابزين العمودية
    for (float p = -52.2f; p <= 52.3f; p += 10.44f) {
        glPushMatrix(); glTranslatef(p, 18.6f, -52.2f); drawBox(0.35f, 3.2f, 0.35f); glPopMatrix();
        glPushMatrix(); glTranslatef(-52.2f, 18.6f, p); drawBox(0.35f, 3.2f, 0.35f); glPopMatrix();
        glPushMatrix(); glTranslatef(52.2f, 18.6f, p); drawBox(0.35f, 3.2f, 0.35f); glPopMatrix();
        if (fabs(p) > 6.8f) {
            glPushMatrix(); glTranslatef(p, 18.6f, 52.2f); drawBox(0.35f, 3.2f, 0.35f); glPopMatrix();
        }
    }

    // المنحدر/السلم المعدني العريض النازل من (+Z = 53) إلى القاع (+Z = 73)
    bindTex(texMetal);
    glColor3f(0.48f, 0.54f, 0.60f);
    glPushMatrix();
    glTranslatef(0.0f, 8.4f, 63.0f);
    glRotatef(39.0f, 1.0f, 0.0f, 0.0f); // زاوية الميلان نحو القاع
    drawBox(12.0f, 0.8f, 25.8f, 3.0f, 8.0f);

    // حواف أمان جانبية على طول المنحدر
    glDisable(GL_TEXTURE_2D);
    glColor3f(0.85f, 0.65f, 0.10f);
    glPushMatrix(); glTranslatef(-5.8f, 1.4f, 0.0f); drawBox(0.35f, 2.2f, 25.8f); glPopMatrix();
    glPushMatrix(); glTranslatef(5.8f, 1.4f, 0.0f); drawBox(0.35f, 2.2f, 25.8f); glPopMatrix();
    glPopMatrix();
}

// --- 2. الهيكل الثابت لبرج الإطلاق الكبير عند (-28, 17..73, 0) ---
void LaunchPlatform::drawLaunchTowerBase() {
    glPushMatrix();
    glTranslatef(-28.0f, 17.0f, 0.0f);

    // 4 أعمدة هيكلية رئيسية بارتفاع 56 وحدة
    bindTex(texMetal);
    glColor3f(0.75f, 0.25f, 0.18f);
    float cx[4] = { -4.5f,  4.5f, -4.5f,  4.5f };
    float cz[4] = { -4.5f, -4.5f,  4.5f,  4.5f };
    for (int i = 0; i < 4; i++) {
        glPushMatrix();
        glTranslatef(cx[i], 28.0f, cz[i]);
        drawBox(1.1f, 56.0f, 1.1f, 1.0f, 12.0f);
        glPopMatrix();
    }

    // طوابق أفقية كل 8 وحدات ارتفاع
    glColor3f(0.60f, 0.62f, 0.65f);
    for (float h = 8.0f; h <= 56.0f; h += 8.0f) {
        glPushMatrix();
        glTranslatef(0.0f, h, 0.0f);
        drawBox(10.2f, 0.7f, 10.2f, 3.0f, 3.0f);
        glPopMatrix();
    }

    // دعامات قطرية متقاطعة (X-Bracing) على الواجهات الأمامية والخلفية
    glDisable(GL_TEXTURE_2D);
    glColor3f(0.78f, 0.30f, 0.22f);
    for (float h = 4.0f; h < 54.0f; h += 8.0f) {
        for (int side = -1; side <= 1; side += 2) {
            glPushMatrix();
            glTranslatef(0.0f, h, side * 4.5f);
            glRotatef(42.0f, 0.0f, 0.0f, 1.0f);
            drawBox(11.8f, 0.45f, 0.45f);
            glPopMatrix();
            glPushMatrix();
            glTranslatef(0.0f, h, side * 4.5f);
            glRotatef(-42.0f, 0.0f, 0.0f, 1.0f);
            drawBox(11.8f, 0.45f, 0.45f);
            glPopMatrix();
        }
    }
    glPopMatrix();
}

// --- 3. كابينة التحكم البحرية خارج المنصة يميناً (X: 55..73, Z: -12..+12) ---
void LaunchPlatform::drawControlCabinSolid() {
    glPushMatrix();
    glTranslatef(64.0f, 0.0f, 0.0f);

    // الأرضية والسقف (18 × 24، ارتفاع 12)
    bindTex(texMetal);
    glColor3f(0.36f, 0.40f, 0.45f);
    glPushMatrix(); glTranslatef(0.0f, 0.35f, 0.0f); drawBox(18.0f, 0.7f, 24.0f, 4.0f, 4.0f); glPopMatrix();
    glPushMatrix(); glTranslatef(0.0f, 11.65f, 0.0f); drawBox(18.8f, 0.8f, 24.8f, 4.0f, 4.0f); glPopMatrix();

    // الجدار الخلفي (+X) كامل
    bindTex(texCrate);
    glColor3f(0.52f, 0.58f, 0.62f);
    glPushMatrix(); glTranslatef(8.6f, 6.0f, 0.0f); drawBox(0.8f, 11.2f, 24.0f, 4.0f, 2.0f); glPopMatrix();

    // الجداران الشمالي (-Z) والجنوبي (+Z) مع فتحات للنوافذ الزجاجية
    for (int s = -1; s <= 1; s += 2) {
        glPushMatrix(); glTranslatef(0.0f, 2.0f, s * 11.6f); drawBox(18.0f, 4.0f, 0.8f, 3.0f, 1.0f); glPopMatrix();
        glPushMatrix(); glTranslatef(0.0f, 10.5f, s * 11.6f); drawBox(18.0f, 2.2f, 0.8f, 3.0f, 1.0f); glPopMatrix();
        glPushMatrix(); glTranslatef(-7.8f, 6.7f, s * 11.6f); drawBox(2.4f, 5.5f, 0.8f); glPopMatrix();
        glPushMatrix(); glTranslatef(7.8f, 6.7f, s * 11.6f); drawBox(2.4f, 5.5f, 0.8f); glPopMatrix();
    }

    // الجدار الأمامي (-X المواجه للمنصة): فتحة باب واسعة في المنتصف (Z من -4 إلى +4)
    glPushMatrix(); glTranslatef(-8.6f, 6.0f, -8.0f); drawBox(0.8f, 11.2f, 8.0f, 2.0f, 2.0f); glPopMatrix();
    glPushMatrix(); glTranslatef(-8.6f, 6.0f, 8.0f); drawBox(0.8f, 11.2f, 8.0f, 2.0f, 2.0f); glPopMatrix();
    glPushMatrix(); glTranslatef(-8.6f, 10.3f, 0.0f); drawBox(0.8f, 2.6f, 8.0f, 2.0f, 1.0f); glPopMatrix();

    // --- التفاصيل الداخلية لغرفة التحكم ---
    glDisable(GL_TEXTURE_2D);

    // طاولة أجهزة التحكم الرئيسية
    glColor3f(0.25f, 0.28f, 0.32f);
    glPushMatrix(); glTranslatef(4.8f, 1.9f, 0.0f); drawBox(3.8f, 3.2f, 13.0f); glPopMatrix();

    // لوحة المفاتيح المائلة
    glColor3f(0.18f, 0.20f, 0.24f);
    glPushMatrix();
    glTranslatef(3.2f, 3.7f, 0.0f);
    glRotatef(20.0f, 0.0f, 0.0f, 1.0f);
    drawBox(2.0f, 0.35f, 12.0f);
    glPopMatrix();

    // زرا الإطلاق والإعادة المضيئان داخل الغرفة
    setEmissive(0.85f, 0.1f, 0.1f);
    glColor3f(1.0f, 0.15f, 0.15f);
    glPushMatrix(); glTranslatef(3.1f, 4.0f, -2.0f); drawCylinderY(0.38f, 0.38f, 0.25f, 12); glPopMatrix();

    setEmissive(0.1f, 0.85f, 0.2f);
    glColor3f(0.15f, 1.0f, 0.25f);
    glPushMatrix(); glTranslatef(3.1f, 4.0f, 2.0f); drawCylinderY(0.38f, 0.38f, 0.25f, 12); glPopMatrix();

    // ثلاث شاشات مراقبة عريضة ومضيئة
    setEmissive(0.05f, 0.45f, 0.55f);
    glColor3f(0.10f, 0.85f, 0.95f);
    for (int m = -1; m <= 1; m++) {
        glPushMatrix();
        glTranslatef(5.8f, 5.8f, m * 4.2f);
        drawBox(0.35f, 2.8f, 3.4f);
        glPopMatrix();
    }
    resetEmissive();

    // إضاءة سقف داخلية
    setEmissive(0.65f, 0.75f, 0.85f);
    glColor3f(0.9f, 0.95f, 1.0f);
    glPushMatrix(); glTranslatef(0.0f, 11.1f, 0.0f); drawBox(5.0f, 0.3f, 8.0f); glPopMatrix();
    resetEmissive();
    glPopMatrix();
}

// --- 4. محطة معدات الغوص خارج المنصة يساراً (X: -73..-55, Z: -12..+12) ---
void LaunchPlatform::drawDivingStation() {
    glPushMatrix();
    glTranslatef(-64.0f, 0.0f, 0.0f);

    // قاعدة معدنية لمعدات الغوص (18 × 24)
    bindTex(texMetal);
    glColor3f(0.38f, 0.42f, 0.46f);
    glPushMatrix(); glTranslatef(0.0f, 0.45f, 0.0f); drawBox(18.0f, 0.9f, 24.0f, 3.0f, 4.0f); glPopMatrix();

    // حامل أسطوانات الأوكسجين (8 أسطوانات صفراء كبيرة مع صمامات)
    glDisable(GL_TEXTURE_2D);
    glColor3f(0.30f, 0.33f, 0.36f);
    glPushMatrix(); glTranslatef(-3.5f, 3.2f, -6.5f); drawBox(7.8f, 0.4f, 3.6f); glPopMatrix();

    for (int i = 0; i < 8; i++) {
        float tx = -6.2f + (i % 4) * 1.85f;
        float tz = -7.5f + (i / 4) * 2.0f;
        glPushMatrix();
        glTranslatef(tx, 0.9f, tz);
        glColor3f(0.95f, 0.78f, 0.08f);
        drawCylinderY(0.72f, 0.72f, 4.4f, 16);
        glTranslatef(0.0f, 4.4f, 0.0f);
        gluSphere(quadric, 0.72f, 14, 12);
        glColor3f(0.75f, 0.78f, 0.82f);
        glTranslatef(0.0f, 0.72f, 0.0f);
        drawCylinderY(0.22f, 0.22f, 0.55f, 10);
        glPopMatrix();
    }

    // صناديق معدات بحرية مكسوة بخامة
    bindTex(texCrate);
    glColor3f(0.70f, 0.55f, 0.35f);
    glPushMatrix(); glTranslatef(4.2f, 2.7f, -5.5f); drawBox(4.5f, 3.6f, 4.5f, 1.0f, 1.0f); glPopMatrix();
    glPushMatrix(); glTranslatef(4.6f, 2.3f, 2.5f); drawBox(3.8f, 2.8f, 3.8f, 1.0f, 1.0f); glPopMatrix();
    glPushMatrix(); glTranslatef(4.2f, 5.8f, -5.5f); drawBox(3.0f, 2.4f, 3.0f, 1.0f, 1.0f); glPopMatrix();

    // قفص غوص معدني كبير
    glDisable(GL_TEXTURE_2D);
    glColor3f(0.85f, 0.45f, 0.10f);
    glPushMatrix();
    glTranslatef(-2.8f, 0.9f, 5.2f);
    glPushMatrix(); glTranslatef(0.0f, 0.2f, 0.0f); drawBox(6.4f, 0.4f, 6.4f); glPopMatrix();
    glPushMatrix(); glTranslatef(0.0f, 7.6f, 0.0f); drawBox(6.4f, 0.4f, 6.4f); glPopMatrix();
    for (int sx = -1; sx <= 1; sx += 2) {
        for (int sz = -1; sz <= 1; sz += 2) {
            glPushMatrix();
            glTranslatef(sx * 3.0f, 3.9f, sz * 3.0f);
            drawBox(0.35f, 7.2f, 0.35f);
            glPopMatrix();
        }
    }
    glPopMatrix();
    glPopMatrix();
}

// --- 5. أربعة أبراج إنارة مستقلة وضخمة خارج المنصة على الزوايا الأربع (±66, ±66) ---
void LaunchPlatform::drawSpotlightTowers() {
    for (int i = 0; i < 4; i++) {
        float lx = LIGHT_TOWERS[i][0];
        float lz = LIGHT_TOWERS[i][1];

        // حساب زاوية التوجيه الأفقية (Yaw) بدقة نحو مركز المنصة (0, 0)
        float yaw = atan2f(-lx, -lz) * (180.0f / LP_PI);

        glPushMatrix();
        glTranslatef(lx, 0.0f, lz);

        // قاعدة البرج الخرسانية/المعدنية الثقيلة على القاع (6.5 × 6.5)
        bindTex(texCrate);
        glColor3f(0.30f, 0.34f, 0.38f);
        glPushMatrix(); glTranslatef(0.0f, 1.4f, 0.0f); drawBox(6.5f, 2.8f, 6.5f, 2.0f, 1.0f); glPopMatrix();

        // العمود المعدني الشاهق بارتفاع 46 وحدة
        bindTex(texMetal);
        glColor3f(0.48f, 0.53f, 0.58f);
        drawCylinderY(1.65f, 0.95f, 46.0f, 18);

        // حلقات تقوية معدنية على طول العمود لإعطائه شكلاً هندسياً جميلاً
        glDisable(GL_TEXTURE_2D);
        glColor3f(0.85f, 0.65f, 0.12f);
        for (float h = 12.0f; h <= 36.0f; h += 12.0f) {
            glPushMatrix();
            glTranslatef(0.0f, h, 0.0f);
            drawCylinderY(1.60f, 1.60f, 0.9f, 16);
            glPopMatrix();
        }

        // منصة علوية صغيرة لحامل الكاشفات عند ارتفاع 46
        glTranslatef(0.0f, 46.0f, 0.0f);
        glRotatef(yaw, 0.0f, 1.0f, 0.0f);   // التوجيه نحو مركز المنصة (+Z محلياً)
        glRotatef(15.0f, 1.0f, 0.0f, 0.0f); // إمالة نحو الأسفل باتجاه الصاروخ

        // هيكل الكاشف المزدوج العريض (Stadium Floodlight)
        glColor3f(0.18f, 0.20f, 0.24f);
        drawBox(5.6f, 3.4f, 3.6f);

        // عدستان مضيئتان متجاورتان على الواجهة الأمامية (+Z)
        setEmissive(1.0f, 0.96f, 0.78f);
        glColor3f(1.0f, 0.98f, 0.85f);
        glPushMatrix();
        glTranslatef(-1.35f, 0.0f, 1.85f);
        gluDisk(quadric, 0.0f, 1.15f, 18, 1);
        glPopMatrix();
        glPushMatrix();
        glTranslatef(1.35f, 0.0f, 1.85f);
        gluDisk(quadric, 0.0f, 1.15f, 18, 1);
        glPopMatrix();
        resetEmissive();
        glPopMatrix();
    }
}

// ============================================================================
// تحديث موقع واتجاه الكاشف الحقيقي GL_LIGHT4 (من البرج الأمامي الأيمن)
// ============================================================================
void LaunchPlatform::updateSpotlight4() {
    // وضع مصدر الإضاءة الحقيقي GL_LIGHT4 أعلى البرج الأمامي الأيمن (+66, 46, +66)
    GLfloat spotPos[] = { 66.0f, 46.0f, 66.0f, 1.0f };

    // توجيه الكاشف ديناميكياً ليتتبع الصاروخ أثناء صعوده
    float targetX = rocketX;
    float targetY = (rocketY < 90.0f) ? (rocketY + 14.0f) : 104.0f;
    float targetZ = 0.0f;

    float dx = targetX - 66.0f;
    float dy = targetY - 46.0f;
    float dz = targetZ - 66.0f;
    float len = sqrtf(dx * dx + dy * dy + dz * dz);
    if (len < 0.001f) len = 1.0f;

    GLfloat spotDir[] = { dx / len, dy / len, dz / len };

    glLightfv(GL_LIGHT4, GL_POSITION, spotPos);
    glLightfv(GL_LIGHT4, GL_SPOT_DIRECTION, spotDir);
}

// ============================================================================
// رسم الأجزاء المتحركة (الرادار، ذراع التثبيت، مصابيح التحذير)
// ============================================================================
void LaunchPlatform::drawAnimatedTowerParts() {
    glDisable(GL_TEXTURE_2D);

    // 1. الرادار الدوّار الضخم أعلى برج الإطلاق (-28, 73.5, 0)
    glPushMatrix();
    glTranslatef(-28.0f, 73.5f, 0.0f);
    glRotatef(radarAngle, 0.0f, 1.0f, 0.0f);

    glColor3f(0.75f, 0.78f, 0.82f);
    drawCylinderY(0.55f, 0.55f, 4.5f, 14);

    glTranslatef(0.0f, 3.8f, 0.0f);
    glRotatef(25.0f, 0.0f, 0.0f, 1.0f);
    drawBox(0.5f, 4.8f, 8.2f);
    glPopMatrix();

    // 2. ذراع التثبيت الطويلة التي تمسك بالصاروخ وتفتح للخلف عند الإطلاق
    glPushMatrix();
    glTranslatef(-23.5f, 40.0f, 0.0f);
    glRotatef(clampArmAngle, 0.0f, 0.0f, 1.0f);

    // جسم الذراع
    glColor3f(0.90f, 0.68f, 0.12f);
    glPushMatrix();
    glTranslatef(9.5f, 0.0f, 0.0f);
    drawBox(19.0f, 1.4f, 2.0f);
    glPopMatrix();

    // ملقط النهاية المحيط بجسم الصاروخ
    glColor3f(0.30f, 0.32f, 0.35f);
    glPushMatrix();
    glTranslatef(19.0f, 0.0f, 0.0f);
    drawBox(2.0f, 2.8f, 7.6f);
    glPopMatrix();
    glPopMatrix();

    // 3. مصابيح تحذير دوّارة على زوايا المنصة الأربعة (±51.5, ±51.5)
    float corners[4][2] = {
        { -51.5f,  51.5f }, {  51.5f,  51.5f },
        { -51.5f, -51.5f }, {  51.5f, -51.5f }
    };
    bool flashOn = (sinf(beaconAngle * LP_PI / 180.0f) > 0.0f);

    for (int i = 0; i < 4; i++) {
        glPushMatrix();
        glTranslatef(corners[i][0], 20.3f, corners[i][1]);
        glRotatef(beaconAngle, 0.0f, 1.0f, 0.0f);

        glColor3f(0.22f, 0.24f, 0.26f);
        drawCylinderY(0.85f, 0.70f, 0.9f, 12);

        glTranslatef(0.0f, 1.35f, 0.0f);
        if (rocketLaunched && !rocketFinished) {
            if (flashOn) setEmissive(1.0f, 0.1f, 0.05f);
            glColor3f(1.0f, 0.15f, 0.10f);
        }
        else {
            if (flashOn) setEmissive(0.9f, 0.55f, 0.05f);
            glColor3f(1.0f, 0.65f, 0.10f);
        }
        gluSphere(quadric, 0.80f, 12, 10);
        resetEmissive();
        glPopMatrix();
    }
}

// ============================================================================
// رسم الصاروخ العملاق (الطول الكلي = 42 وحدة)
// ============================================================================
void LaunchPlatform::drawRocket() {
    if (rocketFinished) return;

    glPushMatrix();
    // ترتيب التحويلات الصحيح: الإزاحة أولاً ثم الدوران حول مركز الصاروخ
    glTranslatef(rocketX, rocketY, 0.0f);
    glRotatef(rocketTiltZ, 0.0f, 0.0f, 1.0f);

    // 1. فوهة المحرك السفلية الضخمة (ارتفاع 3.5)
    glDisable(GL_TEXTURE_2D);
    glColor3f(0.22f, 0.24f, 0.28f);
    drawCylinderY(3.4f, 2.2f, 3.5f, 24);

    // 2. الجسم الأسطواني الرئيسي للصاروخ (نصف قطر 4.2، ارتفاع 27.0)
    bindTex(texRocket);
    glColor3f(0.92f, 0.94f, 0.96f);
    glPushMatrix();
    glTranslatef(0.0f, 3.5f, 0.0f);
    drawCylinderY(4.2f, 4.2f, 27.0f, 28);
    glPopMatrix();

    // شريط زخرفي أحمر عريض أعلى جسم الصاروخ وشريط سفلي داكن
    glDisable(GL_TEXTURE_2D);
    glColor3f(0.85f, 0.15f, 0.12f);
    glPushMatrix();
    glTranslatef(0.0f, 23.0f, 0.0f);
    drawCylinderY(4.32f, 4.32f, 3.2f, 28);
    glPopMatrix();

    glColor3f(0.24f, 0.28f, 0.34f);
    glPushMatrix();
    glTranslatef(0.0f, 5.5f, 0.0f);
    drawCylinderY(4.30f, 4.30f, 1.8f, 28);
    glPopMatrix();

    // نافذة دائرية مضيئة في واجهة الصاروخ
    setEmissive(0.1f, 0.45f, 0.55f);
    glColor3f(0.2f, 0.85f, 0.98f);
    glPushMatrix();
    glTranslatef(0.0f, 18.5f, 4.05f);
    gluSphere(quadric, 1.25f, 16, 14);
    glPopMatrix();
    resetEmissive();

    // 3. رأس الصاروخ المخروطي (ارتفاع 11.5 -> القمة عند 42.0)
    glColor3f(0.88f, 0.16f, 0.12f);
    glPushMatrix();
    glTranslatef(0.0f, 30.5f, 0.0f);
    drawCylinderY(4.2f, 0.0f, 11.5f, 28);
    glPopMatrix();

    // 4. الزعانف الأربعة الضخمة المتناظرة بزاوية 90 درجة
    glColor3f(0.82f, 0.18f, 0.14f);
    for (int i = 0; i < 4; i++) {
        glPushMatrix();
        glRotatef(i * 90.0f, 0.0f, 1.0f, 0.0f);
        glBegin(GL_TRIANGLES);
        // الوجه الأمامي للزعنفة
        glNormal3f(0.0f, 0.0f, 1.0f);
        glVertex3f(4.10f, 4.0f, 0.30f);
        glVertex3f(9.20f, 1.2f, 0.30f);
        glVertex3f(4.10f, 14.5f, 0.30f);

        // الوجه الخلفي للزعنفة
        glNormal3f(0.0f, 0.0f, -1.0f);
        glVertex3f(4.10f, 4.0f, -0.30f);
        glVertex3f(4.10f, 14.5f, -0.30f);
        glVertex3f(9.20f, 1.2f, -0.30f);
        glEnd();
        glPopMatrix();
    }
    glPopMatrix();
}

// ============================================================================
// رسم الأجسام الشفافة (اللهب + الفقاعات + زجاج الكابينة + مخاريط الضوء الـ 4)
// ============================================================================
void LaunchPlatform::drawRocketFlame() {
    if (!rocketLaunched || rocketFinished) return;

    float pulse = 0.85f + 0.25f * sinf(flamePulse * 3.0f);

    glPushMatrix();
    glTranslatef(rocketX, rocketY, 0.0f);
    glRotatef(rocketTiltZ, 0.0f, 0.0f, 1.0f);

    // الهالة الخارجية البرتقالية للهب
    setEmissive(1.0f, 0.45f, 0.05f);
    glColor4f(1.0f, 0.45f, 0.05f, 0.65f);
    glPushMatrix();
    glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
    gluCylinder(quadric, 3.1f, 0.0f, 15.0f * pulse, 18, 2);
    glPopMatrix();

    // القلب الداخلي الأصفر الساطع
    setEmissive(1.0f, 0.95f, 0.35f);
    glColor4f(1.0f, 0.95f, 0.40f, 0.85f);
    glPushMatrix();
    glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
    gluCylinder(quadric, 1.75f, 0.0f, 9.0f * pulse, 16, 2);
    glPopMatrix();

    resetEmissive();
    glPopMatrix();
}

void LaunchPlatform::drawParticles() {
    for (int i = 0; i < MAX_PARTICLES; i++) {
        if (particles[i].active) {
            glPushMatrix();
            glTranslatef(particles[i].x, particles[i].y, particles[i].z);
            glColor4f(0.85f, 0.95f, 1.0f, particles[i].life * 0.55f);
            gluSphere(quadric, particles[i].size, 10, 8);
            glPopMatrix();
        }
    }
}

void LaunchPlatform::drawTransparentParts() {
    glDisable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);

    // 1. نوافذ كابينة التحكم الزجاجية الشفافة (الشمالية والجنوبية)
    glColor4f(0.45f, 0.85f, 0.95f, 0.32f);
    glPushMatrix();
    glTranslatef(64.0f, 6.7f, 0.0f);
    glPushMatrix(); glTranslatef(0.0f, 0.0f, -11.6f); drawBox(13.2f, 5.4f, 0.2f); glPopMatrix();
    glPushMatrix(); glTranslatef(0.0f, 0.0f, 11.6f); drawBox(13.2f, 5.4f, 0.2f); glPopMatrix();
    glPopMatrix();

    // 2. أربعة مخاريط ضوئية شبه شفافة تنطلق من أبراج الزوايا نحو الصاروخ في المركز
    glDisable(GL_LIGHTING);
    for (int i = 0; i < 4; i++) {
        float lx = LIGHT_TOWERS[i][0];
        float lz = LIGHT_TOWERS[i][1];
        float yaw = atan2f(-lx, -lz) * (180.0f / LP_PI);

        glPushMatrix();
        glTranslatef(lx, 46.0f, lz);
        glRotatef(yaw, 0.0f, 1.0f, 0.0f);
        glRotatef(15.0f, 1.0f, 0.0f, 0.0f);
        glTranslatef(0.0f, 0.0f, 1.85f);
        glColor4f(1.0f, 0.98f, 0.80f, 0.11f);
        gluCylinder(quadric, 2.2f, 18.0f, 68.0f, 20, 2);
        glPopMatrix();
    }
    glEnable(GL_LIGHTING);

    // 3. لهب الصاروخ والفقاعات المتصاعدة
    drawRocketFlame();
    drawParticles();

    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}

// ============================================================================
// دالة الرسم الرئيسية (تُستدعى داخل DrawGLScene بعد الإزاحة العالمية في main.cpp)
// ============================================================================
void LaunchPlatform::draw() {
    glPushAttrib(GL_ENABLE_BIT | GL_LIGHTING_BIT | GL_CURRENT_BIT | GL_DEPTH_BUFFER_BIT);

    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);

    // 1. تحديث موقع واتجاه الإضاءة الموجهة GL_LIGHT4
    updateSpotlight4();

    // 2. رسم الأجزاء الثابتة دفعة واحدة عبر Display List
    if (staticPartsList != 0) {
        glCallList(staticPartsList);
    }

    // 3. رسم الأجزاء المتحركة المصمتة (الرادار، ذراع التثبيت، المصابيح، الصاروخ)
    drawAnimatedTowerParts();
    drawRocket();

    // 4. رسم الأجزاء الشفافة في النهاية (الزجاج، مخاريط الضوء الأربعة، اللهب، الفقاعات)
    drawTransparentParts();

    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
    glPopAttrib();
}

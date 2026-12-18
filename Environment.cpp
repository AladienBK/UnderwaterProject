#include "Environment.h"
#include <math.h>

Environment::Environment() {
    texMgr = NULL;
    terrainList = 0;
    fogEnabled = true;
}

// حساب ارتفاع الأرض (منسوب Y) عند أي إحداثية (x, z)
float Environment::getGroundHeight(float x, float z) const {
    // 1. الجرف السحيق (الخندق العمودي) على الجهة اليمنى: من X = 220 إلى X = 310
    if (x > 220.0f && x < 310.0f) {
        return -120.0f;
    }

    // 2. منخفض منطقة جواد (حطام السفينة) أسفل اليمين:
    // قاع مستطيل مسطح تماماً للبناء عليه: X:[50, 220] و Z:[45, 195] بعمق -28
    // مفتوح من جهة اليمين مباشرة على الجرف السحيق، ومعه منحدرات من باقي الجهات
    float innerMinX = 50.0f, innerMaxX = 220.0f;
    float innerMinZ = 45.0f, innerMaxZ = 195.0f;
    float slope = 40.0f; // عرض الميلان الجانبي المريح للمشي والنزول بالكاميرا

    if (x >= innerMinX && x <= innerMaxX && z >= innerMinZ && z <= innerMaxZ) {
        return -28.0f; // قاع مسطح 100% ليتمكن جواد من البناء عليه بثبات
    }

    // حساب الميلان الجانبي من اليسار والأعلى والأسفل (اليمين مفتوح على الجرف)
    if (x > innerMinX - slope && x <= innerMaxX &&
        z > innerMinZ - slope && z < innerMaxZ + slope) {

        float dx = 0.0f;
        if (x < innerMinX) dx = innerMinX - x;

        float dz = 0.0f;
        if (z < innerMinZ) dz = innerMinZ - z;
        else if (z > innerMaxZ) dz = z - innerMaxZ;

        float d = (dx > dz) ? dx : dz;
        float ratio = 1.0f - (d / slope);
        if (ratio < 0.0f) ratio = 0.0f;
        return -28.0f * ratio;
    }

    // 3. باقي العالم مستوٍ تماماً عند Y = 0
    return 0.0f;
}

void Environment::init(TextureManager* manager, Camera& cam) {
    texMgr = manager;

    // ضباب خطي يذيب الأرض بالكامل بلون الخلفية قبل الوصول لنهايتها
    GLfloat fogColor[] = { 0.0f, 0.08f, 0.16f, 1.0f };
    glFogi(GL_FOG_MODE, GL_LINEAR);
    glFogfv(GL_FOG_COLOR, fogColor);
    glFogf(GL_FOG_START, 100.0f);
    glFogf(GL_FOG_END, 480.0f);
    glHint(GL_FOG_HINT, GL_NICEST);
    glEnable(GL_FOG);

    // تسجيل صناديق تصادم الصخور الثمانية في الكاميرا (بعيداً عن الجرف السحيق)
    float rockPos[][2] = {
        { -250.0f, -250.0f },{ -250.0f,  250.0f },
        { 0.0f, -250.0f },{ 0.0f,  260.0f },
        { -260.0f,    0.0f },{ 190.0f, -240.0f },
        { 190.0f,  240.0f },{ -130.0f,  260.0f }
    };
    float r = 16.0f;
    for (int i = 0; i < 8; i++) {
        cam.addCollider(rockPos[i][0] - r, rockPos[i][0] + r,
            -5.0f, 35.0f,
            rockPos[i][1] - r, rockPos[i][1] + r, true);
    }

    // بناء Display List لكل التضاريس الثابتة لتحسين الأداء
    terrainList = glGenLists(1);
    glNewList(terrainList, GL_COMPILE);
    drawInfiniteOuterFloor();
    drawSeaFloorGrid();
    drawAbyssCanyon();
    drawRocks();
    glEndList();
}

// رسم امتداد أرضي ضخم جداً (-1200 إلى +1200) لإلغاء أي قص للأرضية في الأفق
void Environment::drawInfiniteOuterFloor() {
    glColor3f(0.16f, 0.28f, 0.34f);
    glNormal3f(0.0f, 1.0f, 0.0f);

    glBegin(GL_QUADS);
    // 1. الامتداد الخلفي بعد الجرف السحيق (من X = 310 إلى 1200)
    glVertex3f(310.0f, 0.0f, -1200.0f);
    glVertex3f(310.0f, 0.0f, 1200.0f);
    glVertex3f(1200.0f, 0.0f, 1200.0f);
    glVertex3f(1200.0f, 0.0f, -1200.0f);

    // 2. الامتداد الأيسر (من X = -1200 إلى -300)
    glVertex3f(-1200.0f, 0.0f, -1200.0f);
    glVertex3f(-1200.0f, 0.0f, 1200.0f);
    glVertex3f(-300.0f, 0.0f, 1200.0f);
    glVertex3f(-300.0f, 0.0f, -1200.0f);

    // 3. الامتداد العلوي (من Z = -1200 إلى -300)
    glVertex3f(-300.0f, 0.0f, -1200.0f);
    glVertex3f(220.0f, 0.0f, -1200.0f);
    glVertex3f(220.0f, 0.0f, -300.0f);
    glVertex3f(-300.0f, 0.0f, -300.0f);

    // 4. الامتداد السفلي (من Z = 300 إلى 1200)
    glVertex3f(-300.0f, 0.0f, 300.0f);
    glVertex3f(220.0f, 0.0f, 300.0f);
    glVertex3f(220.0f, 0.0f, 1200.0f);
    glVertex3f(-300.0f, 0.0f, 1200.0f);
    glEnd();
}

// رسم أرضية اللعب الأساسية (X من -300 إلى 220، Z من -300 إلى 300)
void Environment::drawSeaFloorGrid() {
    if (texMgr != NULL && texMgr->sandTex != -1) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texMgr->sandTex);
    }

    float step = 10.0f;
    for (float x = -300.0f; x < 220.0f; x += step) {
        glBegin(GL_QUAD_STRIP);
        for (float z = -300.0f; z <= 300.0f; z += step) {
            float y1 = getGroundHeight(x, z);
            float y2 = getGroundHeight(x + step, z);

            // تغميق خفيف ومريح في المنخفض بدون إزعاج
            float shade1 = 1.0f + (y1 / 90.0f);
            if (shade1 < 0.65f) shade1 = 0.65f;
            float shade2 = 1.0f + (y2 / 90.0f);
            if (shade2 < 0.65f) shade2 = 0.65f;

            glNormal3f(0.0f, 1.0f, 0.0f);
            glColor3f(0.16f * shade1, 0.28f * shade1, 0.34f * shade1);
            glTexCoord2f(x / 30.0f, z / 30.0f);
            glVertex3f(x, y1, z);

            glColor3f(0.16f * shade2, 0.28f * shade2, 0.34f * shade2);
            glTexCoord2f((x + step) / 30.0f, z / 30.0f);
            glVertex3f(x + step, y2, z);
        }
        glEnd();
    }

    glDisable(GL_TEXTURE_2D);
}

// رسم الجرف السحيق / الخندق العمودي على اليمين (بطول الخريطة)
void Environment::drawAbyssCanyon() {
    glBegin(GL_QUADS);
    // 1. الجدار العمودي القريب عند X = 220 (يتبع ارتفاع المنخفض عند منطقة جواد)
    float step = 10.0f;
    for (float z = -1200.0f; z < 1200.0f; z += step) {
        float topY = getGroundHeight(219.0f, z);
        glColor3f(0.12f, 0.16f, 0.20f); glVertex3f(220.0f, topY, z);
        glColor3f(0.12f, 0.16f, 0.20f); glVertex3f(220.0f, topY, z + step);
        glColor3f(0.02f, 0.03f, 0.05f); glVertex3f(220.0f, -120.0f, z + step);
        glColor3f(0.02f, 0.03f, 0.05f); glVertex3f(220.0f, -120.0f, z);
    }

    // 2. الجدار العمودي المقابل عند X = 310
    glColor3f(0.10f, 0.14f, 0.18f); glVertex3f(310.0f, 0.0f, 1200.0f);
    glColor3f(0.10f, 0.14f, 0.18f); glVertex3f(310.0f, 0.0f, -1200.0f);
    glColor3f(0.01f, 0.02f, 0.04f); glVertex3f(310.0f, -120.0f, -1200.0f);
    glColor3f(0.01f, 0.02f, 0.04f); glVertex3f(310.0f, -120.0f, 1200.0f);

    // 3. قاع الخندق السحيق المظلم
    glColor3f(0.01f, 0.02f, 0.03f);
    glVertex3f(220.0f, -120.0f, -1200.0f);
    glVertex3f(310.0f, -120.0f, -1200.0f);
    glVertex3f(310.0f, -120.0f, 1200.0f);
    glVertex3f(220.0f, -120.0f, 1200.0f);
    glEnd();
}

// رسم الصخور الثمانية المحيطية
void Environment::drawRocks() {
    if (texMgr != NULL && texMgr->rockTex != -1) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texMgr->rockTex);
        glColor3f(1.0f, 1.0f, 1.0f);
    }
    else {
        glColor3f(0.18f, 0.23f, 0.27f);
    }

    GLUquadric* quad = gluNewQuadric();
    gluQuadricTexture(quad, GL_TRUE);

    float rockPos[][3] = {
        { -250.0f, 0.0f, -250.0f },{ -250.0f, 0.0f,  250.0f },
        { 0.0f, 0.0f, -250.0f },{ 0.0f, 0.0f,  260.0f },
        { -260.0f, 0.0f,    0.0f },{ 190.0f, 0.0f, -240.0f },
        { 190.0f, 0.0f,  240.0f },{ -130.0f, 0.0f,  260.0f }
    };

    for (int i = 0; i < 8; i++) {
        glPushMatrix();
        glTranslatef(rockPos[i][0], rockPos[i][1], rockPos[i][2]);
        glScalef(16.0f, 12.0f + (i % 3) * 3.0f, 16.0f);
        gluSphere(quad, 1.0, 14, 12);
        glPopMatrix();
    }

    gluDeleteQuadric(quad);
    glDisable(GL_TEXTURE_2D);
}

// رسم القمر الخافت مرتفعاً فوق سطح البحر
void Environment::drawMoon() {
    glPushMatrix();
    glDisable(GL_LIGHTING);
    glDisable(GL_FOG);
    glTranslatef(60.0f, 235.0f, -320.0f);

    GLUquadric* quad = gluNewQuadric();
    glColor3f(0.95f, 0.97f, 1.0f);
    gluSphere(quad, 24.0, 20, 16);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(0.75f, 0.85f, 1.0f, 0.22f);
    gluSphere(quad, 44.0, 20, 16);
    glDisable(GL_BLEND);

    gluDeleteQuadric(quad);
    if (fogEnabled) glEnable(GL_FOG);
    glEnable(GL_LIGHTING);
    glPopMatrix();
}

// رسم سطح البحر العلوي الشفاف
void Environment::drawWaterSurface() {
    glDisable(GL_LIGHTING);
    float s = 1200.0f;
    float waterSurfaceY = 170.0f;

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glBegin(GL_QUADS);
    glColor4f(0.05f, 0.30f, 0.48f, 0.30f);
    glVertex3f(-s, waterSurfaceY, -s);
    glVertex3f(s, waterSurfaceY, -s);
    glVertex3f(s, waterSurfaceY, s);
    glVertex3f(-s, waterSurfaceY, s);
    glEnd();
    glDisable(GL_BLEND);

    glEnable(GL_LIGHTING);
}

// رسم المربعات الصفراء الأربعة فقط (بدون المربع الأبيض الخارجي، مطابقة للصورة)
void Environment::drawZoneBorders() {
    glDisable(GL_LIGHTING);
    glLineWidth(3.0f);
    glColor3f(1.0f, 0.85f, 0.15f); // أصفر موحد كما في الصورة

    // 1. عمر - ControlRoom (أعلى اليسار): المركز (-130, 0, -110)
    glBegin(GL_LINE_LOOP);
    glVertex3f(-205.0f, 0.2f, -185.0f);
    glVertex3f(-55.0f, 0.2f, -185.0f);
    glVertex3f(-55.0f, 0.2f, -35.0f);
    glVertex3f(-205.0f, 0.2f, -35.0f);
    glEnd();

    // 2. أحمد - BioDome (أعلى اليمين): المركز (120, 0, -110)
    glBegin(GL_LINE_LOOP);
    glVertex3f(45.0f, 0.2f, -185.0f);
    glVertex3f(195.0f, 0.2f, -185.0f);
    glVertex3f(195.0f, 0.2f, -35.0f);
    glVertex3f(45.0f, 0.2f, -35.0f);
    glEnd();

    // 3. بشير - LaunchPlatform (أسفل اليسار): المركز (-130, 0, 120)
    glBegin(GL_LINE_LOOP);
    glVertex3f(-205.0f, 0.2f, 45.0f);
    glVertex3f(-55.0f, 0.2f, 45.0f);
    glVertex3f(-55.0f, 0.2f, 195.0f);
    glVertex3f(-205.0f, 0.2f, 195.0f);
    glEnd();

    // 4. جواد - Shipwreck (أسفل اليمين — داخل المنخفض المسطح عند Y = -28):
    glBegin(GL_LINE_LOOP);
    glVertex3f(60.0f, -27.7f, 55.0f);
    glVertex3f(205.0f, -27.7f, 55.0f);
    glVertex3f(205.0f, -27.7f, 185.0f);
    glVertex3f(60.0f, -27.7f, 185.0f);
    glEnd();

    glEnable(GL_LIGHTING);
}

// إضاءة متوازنة ومريحة (بدون ظلمة مزعجة داخل منخفض جواد)
void Environment::updateLightingByDepth(float camX, float camY, float camZ) {
    GLfloat lightAmb[] = { 0.18f, 0.24f, 0.32f, 1.0f };
    GLfloat lightDiff[] = { 0.35f, 0.42f, 0.52f, 1.0f };
    glLightfv(GL_LIGHT0, GL_AMBIENT, lightAmb);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, lightDiff);
    glFogf(GL_FOG_END, 480.0f);
}

void Environment::update() {}

void Environment::handleKey(bool keys[256]) {
    if (keys['F']) {
        fogEnabled = !fogEnabled;
        if (fogEnabled) glEnable(GL_FOG);
        else            glDisable(GL_FOG);
        keys['F'] = false;
    }
}

void Environment::draw() {
    glPushMatrix();
    drawWaterSurface();
    drawMoon();
    glCallList(terrainList);
    drawZoneBorders(); // مؤقتاً للتنظيم — تُحذف عند التسليم النهائي
    glPopMatrix();
}
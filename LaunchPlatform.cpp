#pragma once
#include <windows.h>
#include <gl/gl.h>
#include <gl/glu.h>
#include "Camera.h"

// بنية تمثل فقاعة أو جزيء دخان يخرج أسفل الصاروخ أثناء الإطلاق
struct RocketParticle {
    float x, y, z;      // موقع الجزيء المحلي
    float vx, vy, vz;   // سرعة الجزيء في المحاور الثلاثة
    float size;         // نصف قطر الجزيء
    float life;         // العمر المتبقي من 1.0 إلى 0.0 (يُستخدم للشفافية Alpha)
    bool active;        // هل الجزيء ظاهر حالياً؟
};

class LaunchPlatform {
private:
    // --- إحداثيات مركز منطقة بشير في العالم (للتحويل في نظام التصادم فقط) ---
    static const float WORLD_X;
    static const float WORLD_Y;
    static const float WORLD_Z;

    // --- ثوابت مسار الصاروخ العملاق (موجة جيبية Sine Wave) ---
    static const float ROCKET_BASE_Y;   // ارتفاع قاعدة الصاروخ فوق المنصة
    static const float ROCKET_MAX_Y;    // أقصى ارتفاع يصل إليه الصاروخ بعد سطح البحر (170)
    static const float SINE_AMP;        // سعة الموجة الجيبية (A)
    static const float SINE_FREQ;       // تردد الموجة الجيبية (omega)

    // --- كائن رسم الأسطوانات والكرات والأقراص (GLU) ---
    GLUquadric* quadric;

    // --- قائمة العرض (Display List) للأجزاء الهندسية الثابتة لتحسين الأداء ---
    GLuint staticPartsList;

    // --- معرّفات الخامات (Textures) المحمّلة من مجلد assets ---
    int texMetal;       // خامة المعدن للمنصة والأعمدة والأبراج
    int texHazard;      // خامة الخطوط التحذيرية لحواف المنصة
    int texRocket;      // خامة جسم الصاروخ
    int texCrate;       // خامة الصناديق وكابينة التحكم

    // --- متغيرات حالة الصاروخ وحركته ---
    bool rocketLaunched;    // هل تم إطلاق الصاروخ؟
    bool rocketFinished;    // هل تجاوز الصاروخ أقصى ارتفاع؟
    float rocketH;          // الإزاحة الرأسية منذ الانطلاق (h = y - baseY)
    float rocketX;          // الموقع الأفقي المحسوب من دالة sin
    float rocketY;          // الارتفاع الحالي للصاروخ
    float rocketSpeed;      // السرعة الرأسية الحالية (تتسارع تدريجياً)
    float rocketTiltZ;      // زاوية ميلان الصاروخ حول محور Z (محسوبة من المشتقة)

    // --- متغيرات التحريك (Animation) لبقية العناصر ---
    float radarAngle;       // زاوية دوران هوائي الرادار أعلى البرج
    float beaconAngle;      // زاوية دوران أضواء التحذير
    float clampArmAngle;    // زاوية فتح ذراع تثبيت الصاروخ عند الإطلاق
    float flamePulse;       // متغير لتذبذب حجم لهب المحرك

    // --- متغيرات لمنع تكرار الضغط المستمر على الأزرار ---
    bool prevKeyL;
    bool prevKeyP;

    // --- نظام التصادم الديناميكي للصاروخ ---
    Camera* cameraRef;      // مؤشر للكاميرا لتعطيل/تفعيل تصادم الصاروخ
    int rocketColliderId;   // رقم صندوق التصادم الخاص بالصاروخ

    // --- مصفوفة الفقاعات والدخان أثناء الإطلاق ---
    static const int MAX_PARTICLES = 60;
    RocketParticle particles[MAX_PARTICLES];
    int spawnCounter;       // عداد لتنظيم توليد الفقاعات

    // --- دوال مساعدة للرسم (أسلوب OpenGL Legacy) ---
    void bindTex(int texID);
    void setEmissive(float r, float g, float b);
    void resetEmissive();
    void drawBox(float w, float h, float d, float repX = 1.0f, float repY = 1.0f);
    void drawCylinderY(float baseR, float topR, float height, int slices = 20);

    // --- دوال بناء وتقسيم أجزاء المنصة ---
    void buildStaticDisplayList();  // تجميع الأجزاء الثابتة في Display List
    void drawPlatformStructure();   // السطح المعدني الكبير + 4 أعمدة + المنحدر + الدرابزين
    void drawLaunchTowerBase();     // الهيكل الثابت لبرج الإطلاق الكبير
    void drawControlCabinSolid();   // جدران كابينة التحكم وتفاصيلها الداخلية
    void drawDivingStation();       // معدات الغوص (أسطوانات أوكسجين + صناديق + قفص)
    void drawSpotlightTowers();     // 4 أبراج إنارة مستقلة وضخمة على الزوايا الأربع

    // --- دوال رسم الأجزاء المتحركة والشفافة ---
    void updateSpotlight4();        // تحديث موقع واتجاه الإضاءة المخصصة GL_LIGHT4
    void drawAnimatedTowerParts();  // الرادار الدوّار + ذراع التثبيت + مصابيح التحذير
    void drawRocket();              // جسم الصاروخ العملاق والزعانف والفوهة
    void drawRocketFlame();         // اللهب المزدوج الشفاف أسفل الصاروخ
    void updateParticles();         // تحديث حركة الفقاعات وتلاشيها
    void spawnParticle();           // توليد فقاعة جديدة أسفل الفوهة
    void drawParticles();           // رسم الفقاعات الشفافة بـ GL_BLEND
    void drawTransparentParts();    // زجاج الكابينة + مخاريط الضوء الأربعة + اللهب والفقاعات

    // --- دالة مساعدة لتحويل المحلي إلى عالمي وتسجيله في الكاميرا ---
    int addLocalCollider(Camera& cam, float minX, float maxX,
        float minY, float maxY,
        float minZ, float maxZ, bool active = true);

public:
    LaunchPlatform();
    ~LaunchPlatform();

    // --- التوابع المشتركة الإلزامية ---
    void init();
    void update();
    void draw();
    void handleKey(bool keys[256]);
    void registerColliders(Camera& cam);
};

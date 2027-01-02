#ifndef BIODOME_H
#define BIODOME_H

#include <windows.h>
#include <gl/gl.h>
#include <gl/glu.h>
#include "Camera.h"

// =========================================================
// هياكل البيانات للعناصر المتحركة والطبيعية داخل القبة
// =========================================================

// هيكل يمثل سمكة تسبح داخل القبة أو داخل الحوض المركزي
struct BioFish {
    float radiusX;       // نصف قطر المسار على المحور X
    float radiusZ;       // نصف قطر المسار على المحور Z
    float heightY;       // ارتفاع السباحة
    float angle;         // الزاوية الحالية على المسار (راديان)
    float speed;         // سرعة السباحة
    float scale;         // حجم السمكة
    float tailPhase;     // طور حركة الذيل
    float r, g, b;       // لون السمكة
    bool isFigureEight;  // true = مسار رقم 8 (∞)، false = مسار دائري
};

// هيكل يمثل فقاعة هواء صاعدة
struct BioBubble {
    float baseX, baseZ;  // مركز الانطلاق الأفقي
    float y;             // الارتفاع الحالي
    float minY, maxY;    // ارتفاع البداية والنهاية
    float speed;         // سرعة الصعود
    float radius;        // نصف قطر الفقاعة
    float wobblePhase;   // طور التمايل الأفقي أثناء الصعود
};

// هيكل يمثل عشباً بحرياً متمايلاً
struct BioSeaweed {
    float x, z;          // الموقع المحلي على الأرضية
    float height;        // طول العشب
    float width;         // عرض الورقة
    float phase;         // فرق الطور حتى لا تتمايل الأعشاب كلها بنفس اللحظة
    float r, g, b;       // درجة اللون الأخضر/البحري
};

// هيكل يمثل شعباً مرجانياً
struct BioCoral {
    float x, z;          // الموقع المحلي
    float scale;         // الحجم
    float rotY;          // زاوية الدوران حول Y
    float r, g, b;       // لون المرجان
};

// =========================================================
// كلاس معمل الأحياء المائية الزجاجي (BioDome)
// =========================================================
class BioDome {
private:
    // الموقع العالمي للمنطقة (يُستخدم فقط لتحويل صناديق التصادم إلى إحداثيات عالمية)
    static const float WORLD_OFFSET_X;
    static const float WORLD_OFFSET_Y;
    static const float WORLD_OFFSET_Z;

    // أبعاد القبة المحلية
    static const float DOME_RADIUS;       // نصف قطر القبة الزجاجية (32)
    static const float BASE_HEIGHT;       // ارتفاع الجدار السفلي (4)

    // مصفوفات العناصر الداخلية
    static const int NUM_FISH = 12;
    static const int NUM_BUBBLES = 2000;
    static const int NUM_SEAWEED = 36;
    static const int NUM_CORALS = 16;

    BioFish fishes[NUM_FISH];
    BioBubble bubbles[NUM_BUBBLES];
    BioSeaweed seaweeds[NUM_SEAWEED];
    BioCoral corals[NUM_CORALS];

    // معرّفات الخامات (Textures) المحمّلة من مجلد assets/
    GLuint texFloor;
    GLuint texMetal;
    GLuint texScreen;

    // معرّفات قوائم العرض (Display Lists) لتحسين الأداء
    GLuint staticDomeList;   // الأجزاء الصلبة الثابتة
    GLuint glassDomeList;    // القبة الزجاجية الشفافة

    // كائن GLU لرسم الأسطوانات والكرات والأقراص
    GLUquadric* quadric;

    // متغيرات التحريك والتفاعل
    float animTime;          // عدّاد الزمن العام للحركة (الأسماك، الأعشاب، الفقاعات)
    bool doorOpen;           // هل الباب مطلوب فتحه؟ (زر B)
    float doorProgress;      // نسبة فتح الباب من 0.0 (مغلق) إلى 1.0 (مفتوح)
    bool internalLightOn;    // حالة الإضاءة الداخلية GL_LIGHT2 وتنشيط الفقاعات (زر N)

    // متغيرات منع التكرار السريع للضغط على الأزرار (Debounce)
    bool prevKeyB;
    bool prevKeyN;

    // ربط نظام التصادم للتحكم بتصادم الباب المتحرك
    Camera* camPtr;
    int doorColliderID;
    bool doorColliderActive;

    // ================= دوال مساعدة داخلية =================

    // إضافة صندوق تصادم بتحويل الإحداثيات المحلية إلى عالمية تلقائياً
    int addLocalCollider(Camera& cam, float minX, float maxX,
        float minY, float maxY,
        float minZ, float maxZ, bool active = true);

    // تهيئة بيانات الأسماك والفقاعات والأعشاب والمرجان
    void initMarineLife();

    // بناء قوائم العرض (Display Lists)
    void buildDisplayLists();

    // ضبط إضاءة القبة المخصصة GL_LIGHT2 فقط
    void applyInternalLight();

    // دالة مساعدة لرسم متوازي مستطيلات بأبعاد (عرض، ارتفاع، عمق) مع النواظم والإكساء
    void drawBox(float w, float h, float d, bool useTex = false, float repX = 1.0f, float repY = 1.0f);

    // --- دوال رسم الأجزاء الصلبة (تُستدعى أولاً) ---
    void drawFloorAndBase();         // الأرضية الدائرية وجدار القاعدة السفلي مع فتحة الباب
    void drawMetalFrame();           // الأقواس والحلقات المعدنية الداعمة للقبة
    void drawAirlockFrame();         // إطار ممر الدخول الأمامي
    void drawCentralTankOpaque();    // قاعدة وسقف وأعمدة الحوض المركزي
    void drawLabTable(float x, float z, float rotY); // طاولة مختبر واحدة مع مجهر وشاشة
    void drawLabTables();            // رسم الطاولات الأربع
    void drawCeilingLamp();          // مصباح السقف الداخلي (يتوهج مع GL_LIGHT2)
    void drawCorals();               // رسم الشعب المرجانية
    void drawSeaweeds();             // رسم الأعشاب البحرية المتمايلة
    void drawSingleFish(const BioFish& f);
    void drawAllFish();              // رسم الأسماك المتحركة
    void drawSlidingDoorOpaque();    // الإطار المعدني للبابين المنزلقين
    void drawRocksAndAlgae();

    // --- دوال رسم الأجزاء الشفافة (تُستدعى في النهاية بعد الأجسام الصلبة) ---
    void drawBubbles();              // فقاعات الهواء الصاعدة
    void drawSpecimenJarsGlass();    // قوارير العينات الزجاجية على الطاولات
    void drawCentralTankGlass();     // الأسطوانة الزجاجية للحوض المركزي
    void drawSlidingDoorGlass();     // ألواح الزجاج للبابين المنزلقين
    void drawGlassDome();            // القبة الزجاجية الكروية الشفافة

public:
    BioDome();
    ~BioDome();

    // التوابع المشتركة الإلزامية في المشروع
    void init();
    void update();
    void draw();
    void handleKey(bool keys[256]);
    void registerColliders(Camera& cam);
};

#endif // BIODOME_H

#pragma once

class Camera;

// غرفة التحكم وحجرة معادلة الضغط الخاصة بعمر.
class ControlRoom {
public:
    void init();                    // تحميل الخامات وتجهيز الهيكل والحواجز.
    void update();                  // تحديث دورة العبور حسب الزمن ومكان الكاميرا.
    void draw();                    // رسم المنطقة حول مركزها المحلي.
    void handleKey(bool keys[256]); // ضغطة O للعبور وضغطة C لتبديل الطوارئ.
    void registerColliders(Camera& cam); // إضافة حواجز المنطقة بإحداثيات العالم.

private:
    // نحجز ثلاث قوائم متتالية للهيكل وللمقصورة في الوضعين. الصفر للرسم المباشر.
    unsigned int structureList = 0;

    // معرّفات صور المحطة. تبقى القيمة سالبة إذا غابت الصورة فنستعمل اللون الأصلي.
    int hullTexture = -1;     // ألواح الجدران والأسقف.
    int deckTexture = -1;     // الصاج المانع للانزلاق.
    int brushedTexture = -1;  // معدن الأجهزة والأثاث.
    int serviceTexture = -1;  // الدعامات والخزانات والأنابيب.
    void loadTextures();      // تحميل الصور قبل تسجيل قوائم العرض.

    Camera* player = nullptr; // نستخدم كاميرا المشروع نفسها للرصد والتصادم.

    // الضلفتان تتحركان بالمقدار نفسه في اتجاهين متعاكسين.
    struct Door {
        float z;                // وجه الجدار الأمامي بالإحداثيات المحلية.
        int colliderID = -1;    // رقم الحاجز الذي يعيده addCollider.
        float opening = 0.0f;   // صفر عند الإغلاق وواحد عند الفتح الكامل.
    };
    Door outerDoor{ 40.0f }; // A نحو البحر.
    Door innerDoor{ 24.0f }; // B نحو غرفة القيادة.

    // عند الخروج يتبادل البابان دوري البداية والوجهة.
    enum class Phase {
        Idle, OpeningEntry, WaitingEntry, ClosingEntry, Equalizing,
        OpeningExit, WaitingExit, ClosingExit, Cancelling
    };
    Phase phase = Phase::Idle;
    double phaseStart = 0; // لحظة بدء خطوة العبور بالثواني على ساعة Win32.
    bool entering = true;              // الدخول من البحر أو الخروج إليه.
    bool wasOPressed = false;          // لمنع تكرار الطلب عند استمرار الضغط.
    bool emergency = false;    // تبدأ المحطة في الوضع الطبيعي.
    bool wasCPressed = false;  // نبدّل الوضع مرة واحدة حتى لو بقي C مضغوطا.
    bool reachedEntry = false;         // لكشف التراجع بعد الاقتراب من العتبة.
    float pressureProgress = 0.0f;     // نسبة اكتمال المعادلة على لوحة الحجرة.

    // يبقى المنسوب عند آخر قيمة بعد انتهاء الدورة. الواحد يعني حجرة مغمورة.
    float waterLevel = 1.0f;

    void drawGlass(const float view[]) const; // زجاج المبنى والحجرة والأبواب والرادار.
    void drawWater(const float view[]) const; // الماء والفقاعات أثناء المعادلة.
    void drawValve() const;                   // صمام مثبت على الجدار الأيسر.
    void startPhase(Phase next, double startSeconds); // بدء خطوة العبور عند زمن محدد.
    void drawDoor(const Door& door) const; // رسم الضلفتين وإشارات العبور.
    // المرحلة السابعة: نحسب الزمن والزوايا قبل الرسم، حتى لو كان البابان في الانتظار.
    double animationStart = 0; // وقت انتهاء تهيئة المحطة بالثواني.
    float roomTime = 0;        // زمن نسبي ضمن دورة مشتركة طولها 12 ثانية.
    float radarAngle = 0;      // دوران الشعاع.
    float fanAngle = 0;        // زاوية المروحتين باتجاهين متعاكسين.
    float dishAngle = 0;       // مسح الطبق يمينا ويسارا.
    void updateAnimations(double elapsedSeconds);
    void applyStationLight() const; // موضع ولون مصدر المحطة في الإطار الحالي.
    void drawLamps() const; // عدسات السقف والواجهة والمنارة بمادة مضيئة.
    void drawInterior(bool alarm) const; // الأثاث والشاشات الثابتة بلوني الوضع المختار.
    void drawInteriorMotion() const; // قراءات الشاشات ولمبات الخوادم والإبر والأهداف.
    void drawExterior() const;   // الدعامات والأنابيب والخزانات وقواعد المعدات.
    void drawRoofMotion() const; // المراوح والطبق ومنارة التحذير.
    void drawStructure() const; // تجميع الغرفة والحجرة في مجسم واحد.
    void drawRoom() const;      // الغرفة ذات الزوايا المشطوفة.
    void drawAirlock() const;   // حجرة الضغط وبسطة الدخول.
};

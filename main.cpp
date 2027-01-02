#include <windows.h>   // مكتبة نظام ويندوز لإنشاء النافذة ومعالجة الرسائل
#include <gl/gl.h>     // مكتبة OpenGL الأساسية للرسم
#include <gl/glu.h>    // مكتبة GLU المساعدة (gluPerspective, gluLookAt, gluSphere)

// ربط مكتبات OpenGL تلقائياً مع المشروع دون الحاجة لتعديل إعدادات Linker يدوياً
#pragma comment(lib, "opengl32.lib")
#pragma comment(lib, "glu32.lib")

// تضمين ملفات المشروع الخاصة بالقائد وأعضاء الفريق
#include "Core/TextureManager.h" // إدارة وتحميل الخامات (Textures)
#include "Core/Camera.h"         // التحكم بالكاميرا ونظام التصادم ثلاثي الأبعاد (AABB)
#include "Environment/Environment.h"    // البيئة العامة (قاع البحر، الصخور، الجرف، الشمس، السماء)
#include "ControlRoom/ControlRoom.h"    // منطقة عمر: غرفة التحكم المركزية
#include "BioDome/BioDome.h"        // منطقة أحمد: معمل الأحياء المائية الزجاجي
#include "Shipwreck/Shipwreck.h"      // منطقة جواد: حطام السفينة الغارقة (في العمق)
#include "LaunchPlatform/LaunchPlatform.h" // منطقة بشير: منصة الإطلاق والصاروخ

// ==================== متغيرات نافذة Win32 والإدخال ====================
HDC hDC = NULL;         // مقبض سياق الرسم للنافذة (Device Context)
HGLRC hRC = NULL;       // مقبض سياق OpenGL للرسم (Rendering Context)
HWND hWnd = NULL;       // مقبض النافذة الرئيسية
HINSTANCE hInstance;    // نسخة التطبيق الحالية في النظام

bool keys[256];         // مصفوفة لحفظ حالة جميع أزرار لوحة المفاتيح (مضغوط = true)
bool active = TRUE;     // لتحديد ما إذا كانت النافذة نشطة حالياً أم مصغّرة
int mouseX = 0, mouseY = 0; // إحداثيات مؤشر الفأرة الحالية داخل النافذة
bool isClicked = false;     // حالة الضغط على زر الفأرة الأيسر (لتحريك الكاميرا)

// ==================== كائنات المشروع الرئيسية ====================
TextureManager texManager;
Camera         camera;
Environment    env;
ControlRoom    controlRoom;
BioDome        bioDome;
Shipwreck      shipwreck;
LaunchPlatform launchPlatform;

// تابع إعادة ضبط أبعاد المشهد والمنظور عند إنشاء النافذة أو تغيير حجمها
GLvoid ReSizeGLScene(GLsizei width, GLsizei height) {
    if (height == 0) height = 1;           // منع القسمة على صفر عند تصغير النافذة تماماً
    glViewport(0, 0, width, height);       // تحديد مساحة الرسم لتغطي كامل النافذة

    glMatrixMode(GL_PROJECTION);           // الانتقال إلى مصفوفة الإسقاط (العدسة)
    glLoadIdentity();                      // تصفير مصفوفة الإسقاط
    // تحديد منظور ثلاثي الأبعاد: زاوية رؤية 45، نسبة أبعاد الشاشة، أقرب نقطة 1.0، أبعد نقطة 1500
    gluPerspective(45.0f, (GLfloat)width / (GLfloat)height, 1.0f, 1500.0f);

    glMatrixMode(GL_MODELVIEW);            // العودة إلى مصفوفة النماذج والمشهد
    glLoadIdentity();                      // تصفير مصفوفة المشهد
}

// تابع تهيئة إعدادات OpenGL، الإضاءة، الخامات، والمناطق (يُستدعى مرة واحدة عند التشغيل)
int InitGL(GLvoid) {
    glShadeModel(GL_SMOOTH);               // تفعيل التظليل الناعم بين الرؤوس
    glClearColor(0.0f, 0.08f, 0.16f, 1.0f);// لون الخلفية (مطابق للون الضباب لإخفاء حدود الصندوق)
    glClearDepth(1.0f);                    // إعداد مخزن العمق (Depth Buffer)
    glEnable(GL_DEPTH_TEST);               // تفعيل اختبار العمق حتى لا ترسم الأجسام البعيدة فوق القريبة
    glDepthFunc(GL_LEQUAL);                // نوع مقارنة العمق
    glHint(GL_PERSPECTIVE_CORRECTION_HINT, GL_NICEST); // تحسين دقة عرض الخامات والمنظور

    // إعداد الإضاءة العامة GL_LIGHT0 (محجوزة للقائد فقط)
    GLfloat lightPos[] = { 0.0f, 45.0f, 0.0f, 1.0f }; // موقع الضوء في الأعلى
    GLfloat lightAmb[] = { 0.25f, 0.35f, 0.45f, 1.0f }; // الإضاءة المحيطية العامة
    GLfloat lightDiff[] = { 0.55f, 0.70f, 0.85f, 1.0f }; // الإضاءة المنتشرة المائلة للأزرق
    glLightfv(GL_LIGHT0, GL_POSITION, lightPos);
    glLightfv(GL_LIGHT0, GL_AMBIENT, lightAmb);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, lightDiff);
    glEnable(GL_LIGHTING);                 // تفعيل نظام الإضاءة في OpenGL
    glEnable(GL_LIGHT0);                   // تشغيل الضوء رقم 0
    glEnable(GL_COLOR_MATERIAL);           // السماح لـ glColor بتلوين الأجسام مع الإضاءة

    // تحميل جميع صور الخامات (.bmp) وتهيئة البيئة والمناطق الأربعة
    texManager.loadAll();                  // تحميل خامات البيئة من مجلد assets/
    env.init(&texManager, camera);         // تهيئة الأرضية والضباب وتسجيل تصادم الصخور

    // منطقة عمر: غرفة التحكم (تهيئة + تسجيل التصادم بشكل صريح وموحد)
    controlRoom.init(&texManager);
    controlRoom.registerColliders(camera);

    // باقي المناطق (ستلتزم بنفس النمط عند تسليم الشباب)
    bioDome.init();                        // تهيئة منطقة أحمد
    shipwreck.init();                      // تهيئة منطقة جواد
    launchPlatform.init();                 // تهيئة منطقة بشير
    launchPlatform.registerColliders(camera);
    return TRUE;
}

// تابع رسم المشهد الكامل (يُستدعى بشكل متكرر في كل إطار/Frame)
int DrawGLScene(GLvoid) {
    // مسح الشاشة ومخزن العمق قبل رسم الإطار الجديد
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glLoadIdentity();                      // تصفير مصفوفة المشهد

    // 1. حساب ارتفاع الأرض تحت الكاميرا وتحديث حركة اللاعب
    float groundH = env.getGroundHeight(camera.getX(), camera.getZ());
    groundH = launchPlatform.getSurfaceHeight(camera.getX(), camera.getZ(), groundH);
    camera.handleKeyboard(keys, groundH); // معالجة المشي (WASD/الأسهم/E/Q) مع التصادم
    camera.handleMouse(mouseX, mouseY, isClicked); // دوران الكاميرا عند الضغط المستمر بالماوس
    camera.apply();                        // تطبيق الكاميرا عبر gluLookAt

    // 2. تمرير أزرار الكيبورد وتحديث الأنيميشن لكل منطقة
    env.handleKey(keys);            env.update();
    controlRoom.handleKey(keys);    controlRoom.update();
    bioDome.handleKey(keys);        bioDome.update();
    shipwreck.handleKey(keys);      shipwreck.update();
    launchPlatform.handleKey(keys); launchPlatform.update();

    // 3. تحديث شدة الإضاءة والضباب تلقائياً عند النزول إلى عمق منطقة جواد
    env.updateLightingByDepth(camera.getX(), camera.getY(), camera.getZ());

    // 4. رسم البيئة العامة (السماء المتدرجة، الشمس، قاع البحر، الصخور، والحدود المؤقتة)
    env.draw();

    // 5. رسم المناطق الأربعة كل واحدة في إحداثياتها المخصصة بالعالم
    // 1. عمر - غرفة التحكم (أعلى اليسار)
    glPushMatrix(); glTranslatef(-130.0f, 0.0f, -110.0f); controlRoom.draw();    glPopMatrix();
    // 2. أحمد - معمل الأحياء (أعلى اليمين)
    glPushMatrix(); glTranslatef(120.0f, 0.0f, -110.0f); bioDome.draw();        glPopMatrix();
    // 3. بشير - منصة الإطلاق والصاروخ (أسفل اليسار)
    glPushMatrix(); glTranslatef(-130.0f, 0.0f, 120.0f); launchPlatform.draw(); glPopMatrix();
    // 4. جواد - حطام السفينة (أسفل اليمين — في المنخفض المسطح عند Y = -28)
    glPushMatrix(); glTranslatef(132.0f, -28.0f, 120.0f); shipwreck.draw();     glPopMatrix();

    return TRUE;
}

// تابع إغلاق نافذة OpenGL وتحرير جميع الموارد من الذاكرة
GLvoid KillGLWindow(GLvoid) {
    if (hRC) { wglMakeCurrent(NULL, NULL); wglDeleteContext(hRC); hRC = NULL; }
    if (hDC) { ReleaseDC(hWnd, hDC); hDC = NULL; }
    if (hWnd) { DestroyWindow(hWnd); hWnd = NULL; }
    UnregisterClass("OpenGL", hInstance);
}

// تابع استقبال ومعالجة رسائل نظام ويندوز (الكيبورد، الفأرة، تغيير حجم النافذة، الإغلاق)
LRESULT CALLBACK WndProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    switch (uMsg) {
    case WM_ACTIVATE:    active = !HIWORD(wParam); return 0; // تحديث حالة نشاط النافذة
    case WM_CLOSE:       PostQuitMessage(0); return 0;       // طلب إغلاق البرنامج
    case WM_KEYDOWN:     keys[wParam] = TRUE; return 0;      // تسجيل ضغط زر بالكيبورد
    case WM_KEYUP:       keys[wParam] = FALSE; return 0;     // تسجيل رفع اليد عن زر بالكيبورد
    case WM_MOUSEMOVE:                                       // تحديث إحداثيات الماوس أثناء حركته
        mouseX = (int)LOWORD(lParam);
        mouseY = (int)HIWORD(lParam);
        isClicked = (LOWORD(wParam) & MK_LBUTTON) ? true : false;
        return 0;
    case WM_LBUTTONDOWN: isClicked = true; return 0;         // بدء الضغط بالزر الأيسر
    case WM_LBUTTONUP:   isClicked = false; return 0;        // إفلات الزر الأيسر
    case WM_SIZE:        ReSizeGLScene(LOWORD(lParam), HIWORD(lParam)); return 0; // تغيير حجم النافذة
    }
    return DefWindowProc(hWnd, uMsg, wParam, lParam);
}

// تابع إنشاء نافذة Win32 وربطها بسياق OpenGL
BOOL CreateGLWindow(const char* title, int width, int height, int bits) {
    GLuint PixelFormat;
    WNDCLASS wc;
    DWORD dwExStyle = WS_EX_APPWINDOW | WS_EX_WINDOWEDGE;
    DWORD dwStyle = WS_OVERLAPPEDWINDOW;
    RECT WindowRect = { 0, 0, (long)width, (long)height };

    hInstance = GetModuleHandle(NULL);
    wc.style = CS_HREDRAW | CS_VREDRAW | CS_OWNDC;
    wc.lpfnWndProc = (WNDPROC)WndProc;
    wc.cbClsExtra = 0; wc.cbWndExtra = 0;
    wc.hInstance = hInstance;
    wc.hIcon = LoadIcon(NULL, IDI_WINLOGO);
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = NULL; wc.lpszMenuName = NULL;
    wc.lpszClassName = "OpenGL";

    if (!RegisterClass(&wc)) return FALSE;
    AdjustWindowRectEx(&WindowRect, dwStyle, FALSE, dwExStyle);

    // إنشاء النافذة الفعلية
    hWnd = CreateWindowEx(dwExStyle, "OpenGL", title, dwStyle | WS_CLIPSIBLINGS | WS_CLIPCHILDREN,
        0, 0, WindowRect.right - WindowRect.left, WindowRect.bottom - WindowRect.top,
        NULL, NULL, hInstance, NULL);
    if (!hWnd) { KillGLWindow(); return FALSE; }

    // إعداد صيغة البكسلات (Double Buffering + RGBA + Depth Buffer)
    static PIXELFORMATDESCRIPTOR pfd = { sizeof(PIXELFORMATDESCRIPTOR), 1,
        PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER,
        PFD_TYPE_RGBA, (BYTE)bits, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        24, 0, 0, PFD_MAIN_PLANE, 0, 0, 0, 0 };

    hDC = GetDC(hWnd);
    PixelFormat = ChoosePixelFormat(hDC, &pfd);
    SetPixelFormat(hDC, PixelFormat, &pfd);
    hRC = wglCreateContext(hDC);
    wglMakeCurrent(hDC, hRC);

    // إظهار النافذة وتهيئة OpenGL
    ShowWindow(hWnd, SW_SHOW);
    SetForegroundWindow(hWnd);
    SetFocus(hWnd);
    ReSizeGLScene(width, height);
    if (!InitGL()) { KillGLWindow(); return FALSE; }

    return TRUE;
}

// نقطة البداية الرئيسية للبرنامج في تطبيقات Windows (Win32)
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    MSG msg;
    BOOL done = FALSE;

    // إنشاء نافذة المشروع بحجم 1024x768 وعمق ألوان 32 بت
    if (!CreateGLWindow("Underwater Environment - OpenGL", 1024, 768, 32)) return 0;

    // حلقة التشغيل الرئيسية (Game Loop)
    while (!done) {
        if (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) done = TRUE;
            else { TranslateMessage(&msg); DispatchMessage(&msg); }
        }
        else if (active) {
            if (keys[VK_ESCAPE]) done = TRUE; // إغلاق البرنامج بالضغط على زر Escape
            else {
                DrawGLScene();   // رسم الإطار الحالي
                SwapBuffers(hDC);// تبديل المخازن لعرض الإطار بسلاسة (Double Buffering)
            }
        }
    }

    KillGLWindow(); // تنظيف وتحرير الموارد عند الخروج
    return (int)msg.wParam;
}
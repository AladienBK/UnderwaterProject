#include "ControlRoom.h"
#include "Camera.h"
#include "TextureManager.h"
#include <windows.h>
#include <gl/gl.h>
#include <gl/glu.h>
#include <algorithm>
#include <iterator>
#include <cmath>
#include <string>
#include <vector>

// الكاميرا معرفة في main.cpp ونستخدمها هنا دون إنشاء كاميرا ثانية.
extern Camera camera;
extern TextureManager texManager; // نفس المحمّل الذي تستخدمه البيئة في main.cpp.

// أدوات رسم خاصة بهذا الملف كي لا تتعارض أسماؤها مع ملفات الفريق.
namespace {
    // نحسب عدد نبضات العداد في الثانية مرة واحدة عند بدء الاستخدام.
    // إذا لم تتوفر الساعة الدقيقة نستعمل عداد ويندوز بالميلي ثانية.
    double timerFrequency() {
        LARGE_INTEGER frequency = {};
        return QueryPerformanceFrequency(&frequency) ? double(frequency.QuadPart) : 0.0;
    }

    double clockSeconds() {
        static const double frequency = timerFrequency();
        if (frequency == 0)
            return double(GetTickCount64()) / 1000.0;
        LARGE_INTEGER counter = {};
        QueryPerformanceCounter(&counter);
        return double(counter.QuadPart) / frequency;
    }

    // مدد الحركات بالثواني. خلال دورة الطبق ينجز الرادار ثلاث دورات والمراوح ستا.
    constexpr float airlockDuration = 2.0f;
    constexpr float radarPeriod = 4.0f;
    constexpr float fanPeriod = 2.0f;
    constexpr float dishPeriod = 12.0f;
    constexpr float panelPeriod = 12.0f; // المدة المشتركة لموجات الشاشات والعدادات والوميض.
    constexpr float pi = 3.14159265f;

    // الإحداثيات محلية. اتجاه البحر أمام المدخل هو +Z والارتفاع على محور Y.
    // مركز المربع الأصفر في العالم. main.cpp يتولى النقل إلى هذا المركز مرة واحدة.
    constexpr float originX = -130.0f, originZ = -110.0f;

    // حدود النموذج الأصلي تشمل قاعدة الخزان يسارا والدعامة يمينا وبسطة الدخول أماما.
    // البعد الأطول هو العمق. نترك نصف وحدة داخل الخط ونكبّر المحاور بنفس النسبة.
    constexpr float leftX = -38.1f, rightX = 35.8f;
    constexpr float backZ = -27.8f, frontZ = 48.0f;
    constexpr float zoneSize = 150.0f, edgeGap = 0.5f;
    constexpr float modelWidth = rightX - leftX, modelDepth = frontZ - backZ;
    constexpr float longestSide = modelWidth > modelDepth ? modelWidth : modelDepth;
    constexpr float stationScale = (zoneSize - 2 * edgeGap) / longestSide;
    constexpr float centerX = (leftX + rightX) * 0.5f;
    constexpr float centerZ = (backZ + frontZ) * 0.5f;

    // نستخدم مركز النموذج في العالم لتحويل الحواجز وقراءة موضع الكاميرا فقط.
    constexpr float modelX = originX - stationScale * centerX;
    constexpr float modelZ = originZ - stationScale * centerZ;
    // هامش الكاميرا وارتفاعها الأدنى ثابتان في العالم، فنحوّلهما إلى وحدات النموذج.
    constexpr float margin = 1.5f / stationScale;
    constexpr float minEyeY = 2.0f / stationScale;

    struct ModelPosition { float x, y, z; };

    // نعكس تحويل الرسم كي تعمل حساسات الأبواب والماء بإحداثيات التصميم الأصلية.
    ModelPosition cameraInModel(const Camera& cam) {
        return { (cam.getX() - modelX) / stationScale, cam.getY() / stationScale,
                 (cam.getZ() - modelZ) / stationScale };
    }
    // نرفع سطح الأرضية قليلا حتى لا يتداخل مع سطح الرمل عند الصفر.
    const float floorY = 0.10f;
    const float doorHalfWidth = 5.0f;
    const float doorHeight = 9.0f;

    // نقطة على المسقط الأفقي. نحدد الارتفاع عند الرسم.
    struct PointXZ {
        float x, z;
    };

    // ترتيب الرؤوس يجعل الوجه العلوي متجها نحو الأعلى.
    const PointXZ roomPlan[] = {
        { -26, 24 }, { 26, 24 }, { 32, 18 }, { 32, -18 },
        { 26, -24 }, { -26, -24 }, { -32, -18 }, { -32, 18 }
    };

    // المرحلة الثامنة: يستخدم المحمّل المشترك صفوف RGB متتالية من دون حشو.
    // نفحص ترويسة BMP قبل تمرير الملف إليه حتى لا يقرأ صورة ناقصة أو بعمق مختلف.
    bool validBitmap(const char* path) {
        FILE* file = nullptr;
        if (fopen_s(&file, path, "rb") != 0)
            return false;
        BITMAPFILEHEADER header = {};
        BITMAPINFOHEADER info = {};
        bool complete = fread(&header, sizeof(header), 1, file) == 1 &&
                        fread(&info, sizeof(info), 1, file) == 1;
        fseek(file, 0, SEEK_END);
        long bytes = ftell(file);
        fclose(file);
        if (!complete || bytes < 0 || header.bfType != 0x4D42 || header.bfOffBits < 54 ||
            info.biSize < sizeof(info) || info.biPlanes != 1 || info.biBitCount != 24 ||
            info.biCompression != BI_RGB || info.biWidth <= 0 || info.biWidth % 4 != 0 ||
            info.biHeight <= 0)
            return false;

        GLint limit = 0;
        glGetIntegerv(GL_MAX_TEXTURE_SIZE, &limit);
        if (info.biWidth > limit || info.biHeight > limit)
            return false;
        // كل بكسل ثلاثة بايتات. العرض من مضاعفات أربعة في خامات المحطة.
        long long dataBytes = 3LL * info.biWidth * info.biHeight;
        return header.bfOffBits + dataBytes <= bytes &&
               (info.biSizeImage == 0 || info.biSizeImage == dataBytes);
    }

    // نحمل الملف مرة واحدة. المسار الأساسي مطابق لباقي خامات الفريق.
    void loadBitmap(int& id, const char* name) {
        if (id > 0 && glIsTexture(GLuint(id)))
            return;
        id = -1;
        std::string path = std::string("assets/") + name;
        if (!validBitmap(path.c_str())) {
            // عند تشغيل نسخة من مجلد آخر نستفيد من مسار الملف المصدري إن كان متاحا.
            std::string source = __FILE__;
            size_t slash = source.find_last_of("/\\");
            if (slash == std::string::npos)
                return;
            path = source.substr(0, slash + 1) + path;
            if (!validBitmap(path.c_str()))
                return;
        }
        id = texManager.loadBMP(path.c_str());
        if (id <= 0)
            return;

        glBindTexture(GL_TEXTURE_2D, GLuint(id));
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        // ننشئ نسخا مصغرة باستخدام GLU كي لا تومض تفاصيل الأرضية عند الابتعاد.
        GLint w = 0, h = 0;
        glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_WIDTH, &w);
        glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_HEIGHT, &h);
        if (w <= 0 || h <= 0) {
            GLuint invalid = GLuint(id);
            glDeleteTextures(1, &invalid);
            id = -1;
            return;
        }
        std::vector<GLubyte> pixels(size_t(w) * h * 3);
        glGetTexImage(GL_TEXTURE_2D, 0, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
        if (gluBuild2DMipmaps(GL_TEXTURE_2D, GL_RGB, w, h, GL_RGB,
                              GL_UNSIGNED_BYTE, pixels.data()) == 0)
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    }

    // إذا فشل تحميل خامة نوقف الإكساء لهذا الجزء حتى لا يرث صورة الجزء السابق.
    void useTexture(int id) {
        if (id <= 0) {
            glDisable(GL_TEXTURE_2D);
            return;
        }
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, GLuint(id));
    }

    // تكرار واحد لكل ثماني وحدات من النموذج. يتحرك الإكساء مع المجسّم نفسه.
    constexpr float tileSize = 8.0f;

    // نضرب لون الخامة بلون المادة والإضاءة، ونبقي اللون نفسه عند غياب الصورة.
    void metal() { glColor3f(0.66f, 0.76f, 0.80f); }
    void steel() { glColor3f(0.24f, 0.36f, 0.43f); }
    void trim()  { glColor3f(0.90f, 0.55f, 0.16f); }

    // نحول مسقطا محدبا إلى مجسم له سطح علوي وسفلي وأوجه جانبية.
    void drawPrism(const PointXZ points[], int count, float bottom, float top) {
        // السطح العلوي، ثم السفلي بترتيب معكوس للرؤوس.
        glBegin(GL_POLYGON);
        glNormal3f(0, 1, 0);
        for (int i = 0; i < count; ++i) {
            // السطح الأفقي يستعمل X و Z، وبذلك تستمر النقشة عبر الزوايا المشطوفة.
            glTexCoord2f(points[i].x / tileSize, -points[i].z / tileSize);
            glVertex3f(points[i].x, top, points[i].z);
        }
        glEnd();

        glBegin(GL_POLYGON);
        glNormal3f(0, -1, 0);
        for (int i = count - 1; i >= 0; --i) {
            glTexCoord2f(points[i].x / tileSize, points[i].z / tileSize);
            glVertex3f(points[i].x, bottom, points[i].z);
        }
        glEnd();

        // نصل كل نقطتين متتاليتين برباعي، بما فيه آخر ضلع مع أول نقطة.
        glBegin(GL_QUADS);
        for (int i = 0; i < count; ++i) {
            PointXZ a = points[i];
            PointXZ b = points[(i + 1) % count];

            // العمودي على الضلع بطول واحد يعطي إضاءة صحيحة حتى عند الشطف.
            float dx = b.x - a.x;
            float dz = b.z - a.z;
            float length = std::sqrt(dx * dx + dz * dz);
            glNormal3f(-dz / length, 0, dx / length);
            // نسقط نقطة البداية على اتجاه الضلع ثم نضيف طوله للحصول على نهاية الخامة.
            // بهذه الطريقة لا تتمدد الصورة على الأوجه المائلة ويتطابق ارتفاع الفواصل.
            float u1 = (a.x * dx + a.z * dz) / (length * tileSize);
            float u2 = u1 + length / tileSize;
            float v1 = bottom / tileSize, v2 = top / tileSize;
            glTexCoord2f(u1, v1); glVertex3f(a.x, bottom, a.z);
            glTexCoord2f(u2, v1); glVertex3f(b.x, bottom, b.z);
            glTexCoord2f(u2, v2); glVertex3f(b.x, top, b.z);
            glTexCoord2f(u1, v2); glVertex3f(a.x, top, a.z);
        }
        glEnd();
    }

    // صندوق بحدود مرتبة مثل إحداثيات التصادم في الكاميرا.
    void drawBox(float x1, float x2, float y1, float y2, float z1, float z2) {
        const PointXZ base[] = { {x1, z2}, {x2, z2}, {x2, z1}, {x1, z1} };
        drawPrism(base, 4, y1, y2);
    }

    // نكرر دعامة زاوية واحدة بالدوران حول المحور الرأسي.
    // الجزء المائل يمتد ست وحدات على كل من X و Z.
    void drawCorner(float x, float z, float angle) {
        const PointXZ corner[] = {
            { -1, 0 }, { 0, 0 }, { 6, -6 }, { 6, -7 }, { 5, -7 }, { -1, -1 }
        };
        glPushMatrix();
        glTranslatef(x, 0, z);
        glRotatef(angle, 0, 1, 0);
        steel();
        drawPrism(corner, 6, floorY, 15);
        glPopMatrix();
    }

    // نبني الجدار أسفل النافذة وفوقها ونرسم الزجاج في مرحلة الشفافية.
    // الوجه الخارجي للجدار عند z، والسماكة وحدة واحدة نحو الداخل.
    void drawWindowBay(float left, float right, float sill, float z) {
        metal();
        drawBox(left, right, floorY, sill - 0.35f, z - 1, z);
        drawBox(left, right, 11.35f, 15, z - 1, z);

        // عتبتان بارزتان قليلا من الداخل والخارج لتحديد حافتي الفتحة.
        steel();
        drawBox(left, right, sill - 0.35f, sill, z - 1.15f, z + 0.15f);
        drawBox(left, right, 11, 11.35f, z - 1.15f, z + 0.15f);
    }

    // فتحة بعرض عشر وحدات وارتفاع تسع. نرسم الضلف المتحركة بشكل مستقل.
    void drawPortal(float z, float wallTop) {
        metal();
        drawBox(-12, -6, floorY, wallTop, z - 1, z);
        drawBox(6, 12, floorY, wallTop, z - 1, z);
        drawBox(-6, 6, 10, wallTop, z - 1, z);

        // قائمان وجسر يحيطون بالممر دون إنقاص عرضه.
        steel();
        drawBox(-6, -doorHalfWidth, floorY, 10, z - 1.25f, z + 0.25f);
        drawBox(doorHalfWidth, 6, floorY, 10, z - 1.25f, z + 0.25f);
        drawBox(-doorHalfWidth, doorHalfWidth, doorHeight, 9.6f, z - 1.25f, z + 0.25f);
        drawBox(-doorHalfWidth, doorHalfWidth, 9.85f, 10, z - 1.25f, z + 0.25f);
        trim();
        drawBox(-doorHalfWidth, doorHalfWidth, 9.6f, 9.85f, z - 1.30f, z + 0.30f);
    }

    // نبني كل طبقة من الضلفة حول فتحة واحدة نافذة من الوجهين.
    void drawLeafFrame(float halfWidth, float bottom, float top, float back, float front) {
        drawBox(-halfWidth, halfWidth, bottom, 4.35f, back, front);
        drawBox(-halfWidth, halfWidth, 6.35f, top, back, front);
        drawBox(-halfWidth, -1.4f, 4.35f, 6.35f, back, front);
        drawBox(1.4f, halfWidth, 4.35f, 6.35f, back, front);
    }

    // مركز الضلفة نفسه للمعدن والزجاج حتى لا تنفصل النافذة عند الحركة.
    float leafOffset(float opening) {
        return 2.5f + 5.2f * opening;
    }

    // ضلفة معدنية حول مركزها المحلي. لا يبرز أي جزء خارج سماكة جيب الجدار.
    void drawLeaf() {
        steel();
        drawLeafFrame(2.5f, floorY, doorHeight, -0.24f, 0.24f);

        // نكرر اللوح والفتحات الزخرفية على وجهي الضلفة كي تظهر من الجهتين.
        for (int face = 0; face < 2; ++face) {
            glPushMatrix();
            glRotatef(180.0f * face, 0, 1, 0);
            metal();
            drawLeafFrame(2.32f, 0.45f, 8.65f, 0.24f, 0.29f);
            steel();
            drawLeafFrame(1.65f, 4.1f, 6.6f, 0.29f, 0.34f);
            for (int i = 0; i < 3; ++i) {
                float y = 1.1f + i * 0.45f;
                drawBox(-1.4f, 1.4f, y, y + 0.18f, 0.29f, 0.36f);
            }
            trim();
            drawBox(-2.32f, 2.32f, 7.6f, 7.95f, 0.29f, 0.35f);
            glPopMatrix();
        }
    }

    // شريط من عشر خانات داخل الحجرة يوضح تقدم معادلة الضغط.
    void drawPressureBar(float progress) {
        steel();
        drawBox(-1.85f, 1.85f, 4.2f, 5.2f, 0, 0.12f);
        for (int i = 0; i < 10; ++i) {
            if (progress * 10 >= i + 1)
                glColor3f(0.15f, 0.95f, 0.84f);
            else
                glColor3f(0.06f, 0.13f, 0.16f);
            float x = -1.65f + i * 0.34f;
            drawBox(x, x + 0.24f, 4.4f, 5, 0.12f, 0.17f);
        }
    }

    // نبني الجانبين في مستوى واحد ثم ندير كل جدار في اتجاهه الصحيح.
    // بعد الدوران يصبح المحور الأفقي للجدار موازيا للمحور Z في الغرفة.
    void drawSideWall(bool rightSide) {
        glPushMatrix();
        glRotatef(rightSide ? 90.0f : -90.0f, 0, 1, 0);
        steel();
        drawBox(-17, -16, floorY, 15, 31, 32);
        drawBox(16, 17, floorY, 15, 31, 32);

        if (rightSide) {
            // ثلاث نوافذ. نرفع الوسطى لتتسع لوحة القياس تحتها.
            drawBox(-8, -4, floorY, 15, 31, 32);
            drawBox(4, 8, floorY, 15, 31, 32);
            drawWindowBay(-16, -8, 3, 32);
            drawWindowBay(-4, 4, 4, 32);
            drawWindowBay(8, 16, 3, 32);
        } else {
            // نترك مساحة مصمتة بين النافذتين لخزائن الخوادم.
            metal();
            drawBox(-9, 9, floorY, 15, 31, 32);
            drawWindowBay(-16, -9, 3, 32);
            drawWindowBay(9, 16, 3, 32);
        }
        glPopMatrix();
    }

    // فتحة مراقبة دائرية حقيقية ضمن مربع ضلعه خمس وحدات.
    // نصل محيط الدائرة بحواف المربع من الوجهين، ثم نرسم باطن الفتحة.
    void drawPorthole() {
        const int steps = 32;
        const float radius = 1.85f;
        const float turn = 6.2831853f;
        steel();

        // لكل اتجاه نحسب المسافة من المركز إلى حافة المربع.
        for (int side = -1; side <= 1; side += 2) {
            glNormal3f(0, 0, float(side));
            glBegin(GL_QUAD_STRIP);
            for (int i = 0; i <= steps; ++i) {
                float angle = side * turn * i / steps;
                float x = std::cos(angle), y = std::sin(angle);
                float edge = 2.5f / std::fmax(std::fabs(x), std::fabs(y));
                // مركز النافذة على ارتفاع 5.5 من أرض الحجرة.
                glTexCoord2f(side * radius * x / tileSize, (5.5f + radius * y) / tileSize);
                glVertex3f(radius * x, radius * y, side * 0.5f);
                glTexCoord2f(side * edge * x / tileSize, (5.5f + edge * y) / tileSize);
                glVertex3f(edge * x, edge * y, side * 0.5f);
            }
            glEnd();
        }

        // نوجه العموديات نحو مركز الفتحة حتى يضاء باطنها.
        trim();
        glBegin(GL_QUAD_STRIP);
        for (int i = 0; i <= steps; ++i) {
            float angle = turn * i / steps;
            float x = std::cos(angle), y = std::sin(angle);
            glNormal3f(-x, -y, 0);
            float u = radius * angle / tileSize;
            glTexCoord2f(u, 0); glVertex3f(radius * x, radius * y, -0.5f);
            glTexCoord2f(u, 1 / tileSize); glVertex3f(radius * x, radius * y, 0.5f);
        }
        glEnd();
    }

    // نرتب العناصر الشفافة حسب عمق مركزها في اتجاه النظر من الأبعد إلى الأقرب.
    // الصف الثالث من مصفوفة الرؤية يعطينا الإحداثي Z بعد تحويل النقطة.
    float depthAt(const float view[], float x, float y, float z) {
        return -(view[2] * x + view[6] * y + view[10] * z + view[14]);
    }

    // نرسم لوحا واحدا في منتصف سماكة الجدار. يظهر من الداخل والخارج.
    void drawPane(float width, float height, bool round) {
        float w = width * 0.5f, h = height * 0.5f;
        if (round) {
            // نفس نصف القطر وعدد القطاعات المستعملين في فتحة المراقبة.
            glBegin(GL_TRIANGLE_FAN);
            glColor4f(0.13f, 0.63f, 0.80f, 0.18f);
            glVertex2f(0, 0);
            glColor4f(0.38f, 0.87f, 0.96f, 0.46f);
            for (int i = 0; i <= 32; ++i) {
                float a = i * 6.2831853f / 32;
                glVertex2f(w * std::cos(a), h * std::sin(a));
            }
            glEnd();
        } else {
            // تدرج أزرق خفيف يترك المشهد خلف الزجاج مرئيا.
            glBegin(GL_QUADS);
            glColor4f(0.06f, 0.51f, 0.72f, 0.38f);
            glVertex2f(-w, -h); glVertex2f(w, -h);
            glColor4f(0.32f, 0.85f, 0.95f, 0.21f);
            glVertex2f(w, h); glVertex2f(-w, h);
            glEnd();
        }

        // لمعتان مائلتان ضمن حدود الزجاج، حتى في النافذة الدائرية.
        float span = round ? 0.65f : 0.94f;
        glBegin(GL_QUADS);
        for (int i = 0; i < 2; ++i) {
            float x = (-0.68f + 0.22f * i) * w;
            float size = (i == 0 ? 0.15f : 0.045f) * w;
            glColor4f(0.75f, 0.97f, 1, 0.035f);
            glVertex2f(x, -h * span); glVertex2f(x + size, -h * span);
            glColor4f(0.75f, 0.97f, 1, 0.23f);
            glVertex2f(x + size + 0.65f * w, h * span);
            glVertex2f(x + 0.65f * w, h * span);
        }
        glEnd();
    }

    // حدود واحدة لسطح الماء وللجزء المغمور من الجدران، مع إزاحة صغيرة عن المعدن.
    const float waterX = 10.97f, waterBack = 24.04f, waterFront = 38.96f;

    // سطح الماء شبكة من الشرائط الرباعية. يتغير ارتفاع كل نقطة بموجتين صغيرتين.
    void drawSurface(float level, float time, float fade) {
        for (int row = 0; row < 30; ++row) {
            glBegin(GL_QUAD_STRIP);
            for (int col = 0; col <= 44; ++col) {
                for (int edge = 0; edge <= 1; ++edge) {
                    float x = waterX * (col - 22) / 22;
                    float z = waterBack + (waterFront - waterBack) * (row + edge) / 30;
                    float wave = 0.5f * (std::sin(2 * x + z + time * 7) +
                                         std::cos(x - 3 * z + time * 5));
                    // نثبت رؤوس المحيط عند خط الماء كي لا تظهر شقوق بجوار الجدران.
                    if (col == 0 || col == 44 || row + edge == 0 || row + edge == 30)
                        wave = 0;
                    float crest = 0.5f + 0.5f * wave;
                    glColor4f(0.06f + 0.32f * crest, 0.53f + 0.34f * crest, 0.92f,
                              fade * (0.25f + 0.26f * crest));
                    glVertex3f(x, level + 0.09f * fade * wave, z);
                }
            }
            glEnd();
        }
    }

    // تلوين الجزء المغمور من الجدران يوضح المنسوب عند النظر بشكل أفقي.
    void drawWaterline(float level, float fade) {
        const PointXZ edges[] = {
            { -waterX, waterBack }, { waterX, waterBack },
            { waterX, waterFront }, { -waterX, waterFront }
        };
        glBegin(GL_QUAD_STRIP);
        for (int i = 0; i <= 4; ++i) {
            PointXZ p = edges[i % 4];
            glColor4f(0.02f, 0.29f, 0.53f, 0.44f * fade);
            glVertex3f(p.x, floorY, p.z);
            glColor4f(0.07f, 0.78f, 0.92f, 0.30f * fade);
            glVertex3f(p.x, level, p.z);
        }
        glEnd();
    }

    // فقاعات كروية بسرعات مختلفة. نحسب موضع كل فقاعة من الزمن لا من عدد الإطارات.
    void drawBubbles(const float view[], float level, float time, float fade) {
        struct Bubble { float x, y, z, radius, depth; };
        Bubble bubbles[72];
        int count = 0;
        for (int i = 0; i < 72; ++i) {
            // بداية مختلفة لكل فقاعة ثم صعود مع انحراف جانبي بسيط.
            float y = floorY + std::fmod(i * 3.73f + time * (2.1f + (i % 5) * 0.45f), 11.0f);
            float r = 0.055f + (i % 6) * 0.021f;
            if (y - r <= floorY || y + r + 0.10f >= level)
                continue;
            float x = (i % 9 - 4) * 2.26f + 0.46f * std::sin(i + time * 3);
            float z = 25.2f + ((i * 13) % 17) * 0.78f + 0.25f * std::cos(i + time * 2);
            float depth = depthAt(view, x, y, z);
            if (depth > 0.4f)
                bubbles[count++] = { x, y, z, r, depth };
        }
        std::sort(bubbles, bubbles + count,
            [](const Bubble& a, const Bubble& b) { return a.depth > b.depth; });

        // نستخدم كائنا واحدا لكل الكرات ثم نحرره. نرسم الوجه الأمامي مرة واحدة.
        GLUquadric* sphere = gluNewQuadric();
        if (!sphere)
            return;
        glEnable(GL_CULL_FACE);
        for (int i = 0; i < count; ++i) {
            const Bubble& b = bubbles[i];
            glPushMatrix();
            glTranslatef(b.x, b.y, b.z);
            glColor4f(0.55f, 0.92f, 1, 0.40f * fade);
            gluSphere(sphere, b.radius, 10, 7);
            // لمعة صغيرة قرب أعلى الفقاعة.
            glTranslatef(-b.radius * 0.33f, b.radius * 0.54f, 0);
            glColor4f(0.93f, 1, 1, 0.88f * fade);
            gluSphere(sphere, b.radius * 0.28f, 6, 4);
            glPopMatrix();
        }
        glDisable(GL_CULL_FACE);
        gluDeleteQuadric(sphere);
    }

    // نرسم جانبا واحدا للحجرة حول مركز نافذته ثم نكرره في الجهة المقابلة.
    void drawAirlockSide(float x, float angle) {
        glPushMatrix();
        glTranslatef(x, 0, 31.5f);
        glRotatef(angle, 0, 1, 0);
        metal();
        drawBox(-7.5f, -2.5f, floorY, 11, -0.5f, 0.5f);
        drawBox(2.5f, 7.5f, floorY, 11, -0.5f, 0.5f);
        drawBox(-2.5f, 2.5f, floorY, 3, -0.5f, 0.5f);
        drawBox(-2.5f, 2.5f, 8, 11, -0.5f, 0.5f);
        glTranslatef(0, 5.5f, 0);
        drawPorthole();
        glPopMatrix();
    }

    // ===== تجهيزات المحطة الخارجية =====
    // نستخدم أسطوانة GLU واحدة الاتجاه ثم نديرها لمحاذاة المحور المطلوب.
    // نقطة البداية في (x,y,z) والطول باتجاه المحور الموجب. نغلق الطرفين بقرصين.
    void tube(GLUquadric* q, char axis, float x, float y, float z, float radius, float length) {
        glPushMatrix();
        glTranslatef(x, y, z);
        if (axis == 'X') glRotatef(90, 0, 1, 0);
        if (axis == 'Y') glRotatef(-90, 1, 0, 0);
        // تمتد إحداثيات GLU من صفر إلى واحد. نكرّر الصورة طوليا للأنابيب الطويلة
        // ونسترجع مصفوفة الإكساء قبل رسم قرصي الطرفين وبقية المجسّمات.
        if (length > tileSize) {
            glMatrixMode(GL_TEXTURE);
            glPushMatrix();
            glScalef(1, length / tileSize, 1);
            glMatrixMode(GL_MODELVIEW);
        }
        gluCylinder(q, radius, radius, length, 20, 1);
        if (length > tileSize) {
            glMatrixMode(GL_TEXTURE);
            glPopMatrix();
            glMatrixMode(GL_MODELVIEW);
        }
        glPushMatrix();
        glRotatef(180, 1, 0, 0);
        gluDisk(q, 0, radius, 20, 1);
        glPopMatrix();
        glTranslatef(0, 0, length);
        gluDisk(q, 0, radius, 20, 1);
        glPopMatrix();
    }

    // نهاية كروية للخزان أو كوع مستدير عند التقاء أنبوبين.
    void joint(GLUquadric* q, float x, float y, float z, float radius) {
        glPushMatrix();
        glTranslatef(x, y, z);
        gluSphere(q, radius, 20, 12);
        glPopMatrix();
    }

    // نربط اللون بخاصية الانبعاث مؤقتا. تبقى الإضاءة مفعلة حتى يطبق OpenGL المادة.
    // نصفر الانعكاس حتى تظهر ألوان الشاشة بوضوح مهما كان اتجاه العدسة أو شدة الضوء.
    void beginEmission() {
        glPushAttrib(GL_CURRENT_BIT | GL_LIGHTING_BIT | GL_ENABLE_BIT);
        // نفصل النقشة عن العدسات والشاشات، ويعيد endEmission تفعيلها للمعدن.
        glDisable(GL_TEXTURE_2D);
        glEnable(GL_LIGHTING);
        glDisable(GL_COLOR_MATERIAL);
        const GLfloat black[] = { 0, 0, 0, 1 };
        glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE, black);
        glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, black);
        glColorMaterial(GL_FRONT_AND_BACK, GL_EMISSION);
        glEnable(GL_COLOR_MATERIAL);
    }

    // نعيد اللون والمادة السابقين حتى لا يضيء المعدن المرسوم بعد العدسة.
    void endEmission() {
        glPopAttrib();
    }

    // نستعمل المواضع نفسها للغلاف الثابت وللعدسة التي يتبدل لونها كل إطار.
    struct Lamp { float x, y, z; };
    const Lamp frontLamps[] = {
        { -17.5f, 13, 24 }, { 17.5f, 13, 24 },
        { -8.5f, 9.5f, 40 }, { 8.5f, 9.5f, 40 }
    };
    const float ceilingRows[] = { -9.0f, 9.0f };

    // دعامة عند نهاية كل جدار مستقيم. المحور Z المحلي يتجه إلى خارج الجدار.
    void drawSupport(GLUquadric* q, float x, float z, float angle) {
        glPushMatrix();
        glTranslatef(x, 0, z);
        glRotatef(angle, 0, 1, 0);
        steel();
        drawBox(-1.6f, 1.6f, 0, 1, 0, 3.8f);
        drawBox(-1.05f, 1.05f, 1, 15, 0, 1);
        drawBox(-1.3f, 1.3f, 15, 16, 0, 1.55f);
        // الذراع المائلة تربط القدم بالعمود وتترك النافذة مكشوفة.
        metal();
        glPushMatrix();
        glTranslatef(0, 1, 3);
        glRotatef(-20, 1, 0, 0);
        drawBox(-0.74f, 0.74f, -0.2f, 6.3f, -0.5f, 0.5f);
        glPopMatrix();
        drawBox(-0.36f, 0.36f, 7, 14.6f, 1, 1.12f);
        trim();
        drawBox(-1.12f, 1.12f, 12.6f, 13.35f, 0, 1.22f);
        for (int side : { -1, 1 })
            tube(q, 'Y', side * 1.15f, 1, 2.85f, 0.20f, 0.18f);
        glPopMatrix();
    }

    // خزان أكسجين رأسي بنهايتين مستديرتين وحزامين مثبتين إلى الجدار الأيسر.
    void drawTank(GLUquadric* q, float z) {
        glPushMatrix();
        glTranslatef(-35.3f, 0, z);
        steel();
        drawBox(-2.8f, 3.3f, 0, 0.7f, -2.8f, 2.8f);
        tube(q, 'Y', 0, 0.7f, 0, 2.04f, 1.6f);
        glColor3f(0.86f, 0.93f, 0.92f);
        tube(q, 'Y', 0, 3, 0, 2.35f, 7.5f);
        joint(q, 0, 3, 0, 2.35f);
        joint(q, 0, 10.5f, 0, 2.35f);
        for (float y : { 3.2f, 9.5f }) {
            steel();
            tube(q, 'Y', 0, y, 0, 2.47f, 0.62f);
            drawBox(2, 3.3f, y - 0.2f, y + 0.82f, -0.9f, 0.9f);
            trim();
            tube(q, 'Y', 0, y + 0.64f, 0, 2.38f, 0.24f);
        }
        // شريط تعريف بلون فيروزي وصمام تغذية علوي متصل بالمحطة.
        glColor3f(0.04f, 0.56f, 0.64f);
        tube(q, 'Y', 0, 6, 0, 2.38f, 1.24f);
        steel();
        tube(q, 'Y', 0, 12.6f, 0, 0.65f, 0.8f);
        trim();
        tube(q, 'Y', 0, 13.4f, 0, 0.28f, 0.75f);
        joint(q, 0, 14.15f, 0, 0.28f);
        tube(q, 'X', 0, 14.15f, 0, 0.28f, 3.3f);
        steel();
        tube(q, 'X', 2.9f, 14.15f, 0, 0.52f, 0.4f);
        glPopMatrix();
    }

    // خطا التبريد يمران أسفل الزجاج ثم يصعد فرع بين كل نافذتين.
    void drawCoolingPipes(GLUquadric* q) {
        for (float y : { 0.88f, 2.1f }) {
            if (y < 1) metal(); else trim();
            tube(q, 'Z', 33.25f, y, -13, 0.41f, 26);
            for (float z : { -13.0f, 13.0f }) {
                joint(q, 33.25f, y, z, 0.41f);
                tube(q, 'X', 32, y, z, 0.41f, 1.25f);
            }
            steel();
            for (int z = -10; z <= 10; z += 5) {
                tube(q, 'Z', 33.25f, y, z - 0.18f, 0.52f, 0.36f);
                drawBox(32, 33.2f, y - 0.24f, y + 0.24f, z - 0.16f, z + 0.16f);
            }
        }
        for (float z : { -6.0f, 6.0f }) {
            metal();
            tube(q, 'Y', 33.25f, 2.1f, z, 0.36f, 10.4f);
            joint(q, 33.25f, 12.5f, z, 0.36f);
            tube(q, 'X', 32, 12.5f, z, 0.36f, 1.25f);
            steel();
            for (float y : { 3.0f, 6.6f, 10.5f }) {
                tube(q, 'Y', 33.25f, y, z, 0.5f, 0.4f);
                tube(q, 'X', 32, y + 0.2f, z, 0.19f, 1.25f);
            }
            // مقبض قطع على محور يواجه الخارج.
            tube(q, 'X', 33.4f, 5, z, 0.24f, 0.6f);
            glColor3f(0.95f, 0.18f, 0.08f);
            tube(q, 'X', 34, 5, z, 0.65f, 0.18f);
            trim();
            drawBox(34.18f, 34.3f, 4.92f, 5.08f, z - 0.52f, z + 0.52f);
        }
    }

    // شبكتا تبريد خلفيتان مع زعانف أفقية وأنبوب مشترك بينهما.
    void drawRearCoolers(GLUquadric* q) {
        steel();
        tube(q, 'X', -12, 4, -25.1f, 0.48f, 24);
        for (float x : { -16.0f, 16.0f }) {
            glPushMatrix();
            glTranslatef(x, 0, -24);
            steel();
            drawBox(-4.3f, 4.3f, 1, 11, -2, 0);
            glColor3f(0.06f, 0.13f, 0.17f);
            drawBox(-3.85f, 3.85f, 1.6f, 10.4f, -2.15f, -2);
            metal();
            for (int row = 0; row < 10; ++row) {
                float y = 2.0f + row * 0.85f;
                drawBox(-3.65f, 3.65f, y, y + 0.30f, -2.48f, -2.15f);
            }
            trim();
            drawBox(-4.3f, 4.3f, 11, 11.4f, -2.1f, 0);
            glPopMatrix();
        }
    }

    // قاعدة المروحة وشبكة الحماية ثابتتان فوق مستوى دوران الريش.
    void drawVent(GLUquadric* q, float x) {
        glPushMatrix();
        glTranslatef(x, 16, -6);
        steel();
        drawBox(-4, 4, 0, 0.62f, -4, 4);
        metal();
        tube(q, 'Y', 0, 0.62f, 0, 3.75f, 0.36f);
        glColor3f(0.04f, 0.10f, 0.14f);
        tube(q, 'Y', 0, 0.98f, 0, 3.35f, 0.1f);
        steel();
        tube(q, 'Y', 0, 1.08f, 0, 0.39f, 0.22f);
        // تثبيت القضبان من طرفيها فوق الفتحة الدائرية.
        steel();
        for (float z : { -3.64f, 3.64f })
            drawBox(-3.3f, 3.3f, 0.62f, 1.65f, z - 0.15f, z + 0.15f);
        for (int i = -2; i <= 2; ++i)
            tube(q, 'Z', i * 1.3f, 1.56f, -3.7f, 0.075f, 7.4f);
        glPopMatrix();
    }

    // معدات السقف الرئيسي. أعلى هوائي يصل إلى Y = 23.
    void drawRoofBase(GLUquadric* q) {
        drawVent(q, -19);
        drawVent(q, 19);
        steel();
        tube(q, 'Y', -8, 16, 2, 2.45f, 0.55f);
        metal();
        tube(q, 'Y', -8, 16.55f, 2, 0.68f, 2.2f);
        trim();
        tube(q, 'Y', -8, 17.2f, 2, 0.76f, 0.3f);

        // قاعدة مشتركة لهوائيين مختلفي الارتفاع مع حلقات عازلة.
        steel();
        drawBox(7, 14, 16, 16.8f, -3.5f, -0.5f);
        for (float x : { 9.0f, 12.0f }) {
            float height = x == 9 ? 23.0f : 21.0f;
            metal();
            tube(q, 'Y', x, 16.8f, -2, 0.45f, 1.6f);
            tube(q, 'Y', x, 18.4f, -2, 0.15f, height - 18.7f);
            trim();
            tube(q, 'Y', x, 17.75f, -2, 0.49f, 0.32f);
            joint(q, x, height - 0.3f, -2, 0.30f);
        }
        // قاعدة منارة التحذير، أما العدسة فتتغير إضاءتها أثناء الرسم.
        steel();
        tube(q, 'Y', 0, 16, 18, 0.95f, 0.45f);
        tube(q, 'Y', 0, 16.45f, 18, 0.52f, 0.7f);
    }

    // أنابيب معادلة الضغط فوق الحجرة، تصل بين السقف والواجهة الرئيسية.
    void drawPressureLines(GLUquadric* q) {
        for (float x : { -8.0f, 8.0f }) {
            trim();
            tube(q, 'Z', x, 13.5f, 24, 0.43f, 12);
            joint(q, x, 13.5f, 36, 0.43f);
            tube(q, 'Y', x, 12, 36, 0.43f, 1.5f);
            steel();
            for (float z : { 25.0f, 30.0f, 34.0f }) {
                drawBox(x - 0.32f, x + 0.32f, 12, 13.5f, z - 0.25f, z + 0.25f);
                tube(q, 'Z', x, 13.5f, z - 0.28f, 0.56f, 0.56f);
            }
            // صمام أحمر ذو مقبض عرضي.
            tube(q, 'Y', x, 13.5f, 27, 0.18f, 0.9f);
            glColor3f(1, 0.13f, 0.06f);
            drawBox(x - 0.85f, x + 0.85f, 14.4f, 14.65f, 26.82f, 27.18f);
        }
        steel();
        drawBox(-3.8f, 3.8f, 12, 12.35f, 28, 35);
        metal();
        for (int i = -4; i <= 4; ++i)
            drawBox(i * 0.8f - 0.16f, i * 0.8f + 0.16f, 12.35f, 12.58f, 28.2f, 34.8f);
    }

    // وصلات خدمة على السقف تمر خلف المروحتين وتنتهي عند صندوق التوزيع.
    void drawRoofConduits(GLUquadric* q) {
        steel();
        drawBox(-3, 3, 16, 17.45f, -16.8f, -12);
        metal();
        drawBox(-3.15f, 3.15f, 17.45f, 17.72f, -16.95f, -11.85f);
        for (float x : { -1.9f, 1.9f }) {
            trim();
            drawBox(x - 0.18f, x + 0.18f, 17.72f, 17.84f, -16.9f, -11.9f);
        }
        for (int lane = 0; lane < 2; ++lane) {
            float z = -14.9f + lane * 1.25f;
            if (lane == 0) metal(); else trim();
            for (float side : { -1.0f, 1.0f }) {
                float x = side * (19.8f - lane * 1.6f);
                float start = side < 0 ? x : 3.0f;
                tube(q, 'X', start, 16.4f, z, 0.28f, std::fabs(x) - 3);
                joint(q, x, 16.4f, z, 0.28f);
                tube(q, 'Z', x, 16.4f, z, 0.28f, -10 - z);
            }
        }
        steel();
        for (float x : { -15.0f, -7.0f, 7.0f, 15.0f })
            drawBox(x - 0.22f, x + 0.22f, 16, 16.8f, -15.55f, -13.1f);
    }

    // لوحة تعريف المحطة فوق المدخل. كل رقم في الصف يمثل خمس نقاط من الحرف.
    // نرسم كل نقطة برباعي صغير، دون ملفات خطوط أو صور خارجية.
    void drawNameplate() {
        const int rows[8][7] = {
            { 14, 17, 17, 31, 17, 17, 17 }, // A
            { 30, 17, 17, 30, 17, 17, 30 }, // B
            { 17, 17, 10, 4, 4, 4, 4 },     // Y
            { 15, 16, 16, 14, 1, 1, 30 },   // S
            { 15, 16, 16, 14, 1, 1, 30 },   // S
            { 0, 0, 0, 31, 0, 0, 0 },       // -
            { 14, 17, 17, 17, 17, 17, 14 }, // 0
            { 4, 12, 4, 4, 4, 4, 14 }       // 1
        };
        steel();
        drawBox(-6.1f, 6.1f, 10.02f, 11.98f, 40, 40.38f);
        beginEmission();
        glBegin(GL_QUADS);
        for (int letter = 0; letter < 8; ++letter) {
            if (letter < 5) glColor3f(0.75f, 0.96f, 1);
            else glColor3f(1, 0.66f, 0.18f);
            for (int row = 0; row < 7; ++row) {
                for (int col = 0; col < 5; ++col) {
                    if ((rows[letter][row] & (16 >> col)) == 0)
                        continue;
                    float x = -4.7f + letter * 1.2f + col * 0.2f;
                    float y = 11.7f - row * 0.2f;
                    glVertex3f(x, y - 0.2f, 40.52f);
                    glVertex3f(x + 0.2f, y - 0.2f, 40.52f);
                    glVertex3f(x + 0.2f, y, 40.52f);
                    glVertex3f(x, y, 40.52f);
                }
            }
        }
        glEnd();
        endEmission();
    }

    // حواف معدنية حول الواجهة وأضواء فوق النوافذ وعلى جانبي مدخل الحجرة.
    void drawFacade() {
        drawNameplate();
        steel();
        for (const Lamp& p : frontLamps)
            drawBox(p.x - 1.65f, p.x + 1.65f, p.y - 0.48f, p.y + 0.48f, p.z, p.z + 0.48f);
        for (float sign : { -1.0f, 1.0f }) {
            // العمودان الأماميان وفتحات التهوية أسفل المصباحين.
            float x = sign * 11.2f;
            steel();
            drawBox(x - 0.6f, x + 0.6f, 0, 12, 40, 40.55f);
            trim();
            drawBox(x - 0.7f, x + 0.7f, 7.2f, 8, 40, 40.64f);
            x = sign * 8.5f;
            steel();
            drawBox(x - 1.5f, x + 1.5f, 1.65f, 4.65f, 40, 40.24f);
            metal();
            for (int i = 0; i < 5; ++i) {
                float y = 2.0f + i * 0.51f;
                drawBox(x - 1.26f, x + 1.26f, y, y + 0.22f, 40.24f, 40.4f);
            }
            // نكرر الضلع نفسه على جانبي حجرة الضغط دون حجب نافذتها.
            glPushMatrix();
            glTranslatef(sign * 12, 0, 31.5f);
            glRotatef(sign * 90, 0, 1, 0);
            steel();
            drawBox(-7.5f, 7.5f, 0.2f, 1.3f, 0, 0.54f);
            drawBox(-7.5f, 7.5f, 10.6f, 12, 0, 0.54f);
            for (float u : { -6.5f, 6.5f }) {
                steel();
                drawBox(u - 0.54f, u + 0.54f, 1.3f, 10.6f, 0, 0.5f);
                trim();
                drawBox(u - 0.59f, u + 0.59f, 7.2f, 8, 0, 0.62f);
            }
            glPopMatrix();
        }
    }

    // مروحة بست ريش، نميل كل ريشة قليلا ثم نكررها حول محور الدوران.
    void drawRotor(float x, float angle) {
        glPushMatrix();
        glTranslatef(x, 17.28f, -6);
        glRotatef(angle, 0, 1, 0);
        metal();
        for (int blade = 0; blade < 6; ++blade) {
            glPushMatrix();
            glRotatef(blade * 60.0f, 0, 1, 0);
            glRotatef(12, 0, 0, 1);
            drawBox(-0.49f, 0.49f, -0.06f, 0.06f, 0.38f, 3.05f);
            glPopMatrix();
        }
        trim();
        drawBox(-0.52f, 0.52f, -0.17f, 0.17f, -0.52f, 0.52f);
        glPopMatrix();
    }

    // طبق مقعر بتدوير منحنى حول Z. تزداد المسافة عن القاع مع مربع نصف القطر.
    void drawDish() {
        // نعكس ترتيب الرؤوس والعموديات للوجه الخلفي كي يرى الطبق من الجهتين.
        for (int face : { 1, -1 }) {
            if (face == 1) glColor3f(0.83f, 0.92f, 0.98f); else steel();
            for (int ring = 0; ring < 6; ++ring) {
                glBegin(GL_QUAD_STRIP);
                for (int i = 0; i <= 36; ++i) {
                    float angle = face * i * 6.2831853f / 36;
                    for (int edge = 0; edge <= 1; ++edge) {
                        float r = (ring + edge) * 0.65f;
                        float x = r * std::cos(angle), y = r * std::sin(angle);
                        float scale = face / std::sqrt(1 + 0.04f * r * r);
                        glNormal3f(-0.2f * x * scale, -0.2f * y * scale, scale);
                        glVertex3f(x, y, 0.1f * r * r);
                    }
                }
                glEnd();
            }
        }
        steel();
        // ثلاثة قضبان تلتقي عند رأس الاستقبال فوق مركز الطبق.
        for (int arm = 0; arm < 3; ++arm) {
            glPushMatrix();
            glRotatef(arm * 120.0f, 0, 0, 1);
            glTranslatef(0, 0, 2.6f);
            glRotatef(-25, 1, 0, 0);
            drawBox(-0.07f, 0.07f, -0.1f, 3.75f, -0.07f, 0.07f);
            glPopMatrix();
        }
        trim();
        drawBox(-0.32f, 0.32f, -0.32f, 0.32f, 2.3f, 2.95f);
    }
}

// نضيف التجهيزات الثابتة إلى قائمة الهيكل. نحرر أداة GLU بعد تسجيل الرسم.
void ControlRoom::drawExterior() const {
    GLUquadric* q = gluNewQuadric();
    if (!q)
        return;

    // تولّد GLU إحداثيات الإكساء للأسطوانات والأقراص والكرات في الخزانات والوصلات.
    gluQuadricTexture(q, GL_TRUE);
    useTexture(serviceTexture);

    for (float sign : { -1.0f, 1.0f }) {
        drawSupport(q, sign * 24.6f, 24, 0);
        drawSupport(q, sign * 24.6f, -24, 180);
        drawSupport(q, 32, sign * 17.2f, 90);
        drawSupport(q, -32, sign * 17.2f, -90);
        drawTank(q, sign * 4.25f);
    }
    drawCoolingPipes(q);
    drawRearCoolers(q);
    drawFacade();
    drawPressureLines(q);
    drawRoofBase(q);
    drawRoofConduits(q);
    glDisable(GL_TEXTURE_2D);
    gluDeleteQuadric(q);
}

// نرسم الأجزاء المتحركة قبل الزجاج. ساعة السقف مستقلة عن فتح الأبواب.
void ControlRoom::drawRoofMotion() const {
    useTexture(serviceTexture);
    drawRotor(-19, fanAngle);
    drawRotor(19, -fanAngle);
    glDisable(GL_TEXTURE_2D);

    // يمسح الطبق قوسا نحو البحر وهو مائل إلى الأعلى على قاعدته.
    glPushMatrix();
    glTranslatef(-8, 18.75f, 2);
    glRotatef(dishAngle, 0, 1, 0);
    glRotatef(-45, 1, 0, 0);
    drawDish();
    glPopMatrix();
}

// المرحلة السادسة: نحدد موضع المصدر بعد تحويل الغرفة كي يبقى فوق الرادار عند دوران الكاميرا.
// يوضع الضوء مرة في كل إطار خارج قوائم العرض حتى يتغير نبضه أثناء أي حالة للبابين.
void ControlRoom::applyStationLight() const {
    const GLfloat position[] = { 0, 13.6f, 0, 1 };
    const GLfloat normalAmbient[] = { 0.025f, 0.09f, 0.12f, 1 };
    const GLfloat normalDiffuse[] = { 0.18f, 0.63f, 0.78f, 1 };
    // ترتفع شدة الأحمر وتنخفض خلال ثانية دون إطفاء الإنارة كليا.
    const float pulse = 0.5f + 0.5f * std::cos(2 * pi * roomTime);
    const GLfloat alarmAmbient[] = { 0.16f + 0.34f * pulse, 0.012f, 0.008f, 1 };
    const GLfloat alarmDiffuse[] = { 0.80f + 1.15f * pulse, 0.055f, 0.025f, 1 };
    const GLfloat black[] = { 0, 0, 0, 1 };

    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT1);
    glLightfv(GL_LIGHT1, GL_POSITION, position);
    glLightfv(GL_LIGHT1, GL_AMBIENT, emergency ? alarmAmbient : normalAmbient);
    glLightfv(GL_LIGHT1, GL_DIFFUSE, emergency ? alarmDiffuse : normalDiffuse);
    glLightfv(GL_LIGHT1, GL_SPECULAR, black);
    glLightf(GL_LIGHT1, GL_SPOT_CUTOFF, 180);
    // التوهين يعتمد على المسافة بعد التكبير. نحافظ على سطوع مناسب حتى الجدران.
    glLightf(GL_LIGHT1, GL_CONSTANT_ATTENUATION, 1);
    glLightf(GL_LIGHT1, GL_LINEAR_ATTENUATION, 0.006f);
    glLightf(GL_LIGHT1, GL_QUADRATIC_ATTENUATION, 0.00016f);
}

// السقف يومض مرة في الثانية والواجهة والمنارة مرتين. تبقى الأغلفة ضمن قائمة الهيكل.
void ControlRoom::drawLamps() const {
    beginEmission();
    if (!emergency)
        glColor3f(0.73f, 0.92f, 1);
    else if (std::fmod(roomTime, 1.0f) < 0.55f)
        glColor3f(1, 0.10f, 0.045f);
    else
        glColor3f(0.24f, 0.018f, 0.013f);

    for (float x : ceilingRows) {
        for (int j = 0; j < 5; ++j) {
            float z = -19.3f + j * 8;
            drawBox(x - 0.39f, x + 0.39f, 14.56f, 14.67f, z, z + 6.6f);
        }
    }

    if (!emergency)
        glColor3f(0.47f, 0.89f, 0.96f);
    else if (std::fmod(roomTime, 0.5f) < 0.22f)
        glColor3f(1, 0.12f, 0.025f);
    else
        glColor3f(0.23f, 0.012f, 0.005f);

    for (const Lamp& p : frontLamps)
        drawBox(p.x - 1.34f, p.x + 1.34f, p.y - 0.19f, p.y + 0.19f, p.z + 0.48f, p.z + 0.56f);

    // الواجهة ثابتة في الوضع العادي. للمنارة وحدها ومضة سماوية ناعمة كل ثانيتين.
    // في الطوارئ تحتفظ بلون الواجهة الأحمر ووميضها السريع أعلاه.
    if (!emergency) {
        float pulse = 0.5f + 0.5f * std::cos(pi * roomTime);
        float brightness = 0.22f + 0.78f * pulse * pulse * pulse;
        glColor3f(0.52f * brightness, 0.94f * brightness, brightness);
    }
    drawBox(-0.4f, 0.4f, 17.15f, 18, 17.6f, 18.4f);
    endEmission();
}

// غرفة بقياس 64 × 48 وارتفاع 16، مع شطف الزوايا الأربع.
void ControlRoom::drawRoom() const {
    // الأرضية والسقف يشتركان في المسقط الثماني نفسه.
    useTexture(deckTexture);
    glColor3f(0.42f, 0.54f, 0.60f);
    drawPrism(roomPlan, 8, 0, floorY);

    // الجدار الخلفي مخصص للشاشات. الباب الداخلي في منتصف الجدار الأمامي.
    useTexture(hullTexture);
    metal();
    drawBox(-25, 25, floorY, 15, -24, -23);
    drawPortal(innerDoor.z, 15);
    drawWindowBay(-23, -12, 3, 24);
    drawWindowBay(12, 23, 3, 24);
    steel();
    drawBox(-25, -23, floorY, 15, 23, 24);
    drawBox(23, 25, floorY, 15, 23, 24);

    // الجداران الجانبيان والدعامات التي تصل بين الجدران.
    drawSideWall(false);
    drawSideWall(true);
    drawCorner(26, 24, 0);
    drawCorner(32, -18, 90);
    drawCorner(-26, -24, 180);
    drawCorner(-32, 18, 270);

    // نرسم السقف بعد الجدران ليغطي حوافها عند تقارب قيم العمق من مسافة بعيدة.
    steel();
    drawPrism(roomPlan, 8, 15, 16);
    glDisable(GL_TEXTURE_2D);
}

// الحجرة بقياس 24 × 16 وارتفاع 12. جدارها الخلفي هو واجهة الغرفة نفسها.
void ControlRoom::drawAirlock() const {
    useTexture(deckTexture);
    glColor3f(0.42f, 0.54f, 0.60f);
    drawBox(-12, 12, 0, floorY, 24, 40);
    useTexture(hullTexture);
    drawAirlockSide(-11.5f, -90);
    drawAirlockSide(11.5f, 90);
    drawPortal(outerDoor.z, 11);
    steel();
    drawBox(-12, 12, 11, 12, 24, 40);

    // بسطة مستوية أمام الباب الخارجي وخطان يحددان عرض الممر.
    steel();
    useTexture(deckTexture);
    drawBox(-8, 8, 0, floorY, 40, 48);
    glDisable(GL_TEXTURE_2D);
    trim();
    drawBox(-5.3f, -5, floorY, floorY + 0.03f, 40, 48);
    drawBox(5, 5.3f, floorY, floorY + 0.03f, 40, 48);
}

// ===== المرحلة الخامسة: داخل المحطة =====
namespace {
    const float radarRadius = 5.0f;
    const float radarTop = 3.04f;
    const float panelZ = -22.24f;
    const float chairZ = -10.65f;
    const float stationX = 18.0f, stationZ = 15.6f;
    const float rackSpacing = 5.0f;
    const float pilotX[] = { -8.4f, 0, 8.4f };

    void graphite() { glColor3f(0.10f, 0.18f, 0.23f); }

    // نفس لوحة الألوان للعناصر الثابتة والقراءات المتحركة. لكل وظيفة لون في كل وضع.
    struct PanelColors {
        bool alarm;

        void background() const {
            if (alarm) glColor3f(0.105f, 0.012f, 0.009f);
            else glColor3f(0.012f, 0.055f, 0.088f);
        }
        void primary() const {
            if (alarm) glColor3f(1, 0.37f, 0.07f);
            else glColor3f(0.24f, 0.87f, 1);
        }
        void signal() const {
            if (alarm) glColor3f(1, 0.105f, 0.045f);
            else glColor3f(0.24f, 1, 0.64f);
        }
        void accent() const {
            if (alarm) glColor3f(1, 0.59f, 0.14f);
            else glColor3f(1, 0.68f, 0.18f);
        }
        void dim() const {
            if (alarm) glColor3f(0.29f, 0.045f, 0.013f);
            else glColor3f(0.045f, 0.20f, 0.25f);
        }

        // وميض تحذيري موحّد على الطاولات والخزائن بدل النمط المتناوب العادي.
        void warning(float time) const {
            if (std::fmod(time, 0.5f) < 0.22f) signal();
            else background();
        }
    };

    // أدوات ثنائية الأبعاد في المستوى XY. ننقل المستوى ونديره مع الجهاز.
    // ترتيب الرؤوس يجعل الوجه المرئي باتجاه +Z.
    void rect(float x1, float y1, float x2, float y2, float z) {
        glBegin(GL_QUADS);
        glVertex3f(x1, y1, z); glVertex3f(x2, y1, z);
        glVertex3f(x2, y2, z); glVertex3f(x1, y2, z);
        glEnd();
    }

    // حلقة من شريط رباعيات. نضع نصف القطر الداخلي صفرا لملء القرص.
    void ring(float x, float y, float inner, float outer, float z) {
        glBegin(GL_QUAD_STRIP);
        for (int i = 0; i <= 80; ++i) {
            float angle = 2 * pi * i / 80;
            float c = std::cos(angle), s = std::sin(angle);
            glVertex3f(x + inner * c, y + inner * s, z);
            glVertex3f(x + outer * c, y + outer * s, z);
        }
        glEnd();
    }

    // خط نقطي صغير صنعناه يدويا. لكل حرف خمسة أعمدة وسبعة أسطر.
    // نرسم نقاط الحرف كرباعيات في نفس نداء الرسم، دون مكتبة خطوط أو صور.
    void label(const char* text, float x, float y, float size, float z) {
        static const unsigned char glyphs[][5] = {
            {62,9,9,9,62}, {127,73,73,73,54}, {62,65,65,65,34}, // A B C
            {127,65,65,34,28}, {127,73,73,73,65}, {127,9,9,9,1}, // D E F
            {62,65,73,73,122}, {127,8,8,8,127}, {65,65,127,65,65},
            {32,64,65,63,1}, {127,8,20,34,65}, {127,64,64,64,64},
            {127,2,12,2,127}, {127,4,8,16,127}, {62,65,65,65,62},
            {127,9,9,9,6}, {62,65,81,33,94}, {127,9,25,41,70},
            {70,73,73,73,49}, {1,1,127,1,1}, {63,64,64,64,63},
            {31,32,64,32,31}, {63,64,56,64,63}, {99,20,8,20,99},
            {3,4,120,4,3}, {97,81,73,69,67}, // Y Z
            {62,81,73,69,62}, {0,66,127,64,0}, {66,97,81,73,70}, // 0 1 2
            {33,65,69,75,49}, {24,20,18,127,16}, {39,69,69,69,57},
            {60,74,73,73,48}, {1,113,9,5,3}, {54,73,73,73,54},
            {6,73,73,41,30}, {0,0,96,0,0}, {99,19,8,100,99} // 9 . %
        };
        glBegin(GL_QUADS);
        for (; *text; ++text, x += 6 * size) {
            int id = -1;
            if (*text >= 'A' && *text <= 'Z') id = *text - 'A';
            if (*text >= '0' && *text <= '9') id = 26 + *text - '0';
            if (*text == '.') id = 36;
            if (*text == '%') id = 37;
            if (id < 0) continue; // الفراغ يحرّك موضع الكتابة فقط.
            for (int col = 0; col < 5; ++col) {
                for (int row = 0; row < 7; ++row) {
                    if (!(glyphs[id][col] & (1 << row))) continue;
                    float a = x + size * col, b = y + size * (6 - row);
                    glVertex3f(a, b, z); glVertex3f(a + size, b, z);
                    glVertex3f(a + size, b + size, z); glVertex3f(a, b + size, z);
                }
            }
        }
        glEnd();
    }

    // شبكة مرجعية بلون خافت تحت الموجة والخريطة.
    void plotGrid(const PanelColors& colors) {
        colors.dim();
        glBegin(GL_LINES);
        for (int i = -5; i <= 5; ++i) {
            glVertex3f(i * 0.68f, -2.35f, 0.012f);
            glVertex3f(i * 0.68f,  1.65f, 0.012f);
        }
        for (int i = 0; i <= 6; ++i) {
            glVertex3f(-3.4f, -2.35f + i * 0.666f, 0.012f);
            glVertex3f( 3.4f, -2.35f + i * 0.666f, 0.012f);
        }
        glEnd();
    }

    // الشاشة الوسطى: نحول مراكز مناطق الفريق من XZ العالمي إلى خريطة صغيرة.
    void siteMap(const PanelColors& colors) {
        const PointXZ sites[] = { {-130,-110}, {120,-110}, {-130,120}, {132,120} };
        const char* names[] = { "LAB", "BIO", "PAD", "WRECK" };
        plotGrid(colors);
        if (colors.alarm) glColor3f(0.73f, 0.16f, 0.05f);
        else glColor3f(0.12f, 0.51f, 0.59f);
        glBegin(GL_LINE_STRIP);
        for (int i : { 2, 0, 1, 3 })
            glVertex3f(sites[i].x * 0.016f, -0.22f - sites[i].z * 0.009f, 0.03f);
        glEnd();
        for (int i = 0; i < 4; ++i) {
            float x = sites[i].x * 0.016f, y = -0.22f - sites[i].z * 0.009f;
            if (i == 0) colors.signal(); else if (i == 3) colors.accent(); else colors.primary();
            ring(x, y, 0, 0.13f, 0.045f);
            ring(x, y, 0.24f, 0.28f, 0.045f);
            label(names[i], x - 0.62f, y - 0.91f, 0.064f, 0.05f);
        }
    }

    // نستخدم موضع الشاشة نفسه لمحتواها الثابت والمتحرك.
    void screenPosition(int i) {
        glTranslatef((i - 2) * 9.0f, 9.35f, panelZ);
    }

    // لكل شاشة إطار بارز وعنوان. نترك فوق الخلفية مسافة صغيرة للمحتوى المتحرك.
    void wallScreen(int i, const PanelColors& colors) {
        const char* titles[] = { "01  SIGNAL", "02  DEPTH", "03  SITE MAP",
                                 "04  SUPPLY", colors.alarm ? "05  ALERT" : "05  SYSTEM" };
        graphite();
        drawBox(-4.32f, 4.32f, -3.49f, 3.49f, -0.72f, -0.1f);
        steel();
        drawBox(-4.1f, 4.1f, -3.23f, 3.23f, -0.14f, -0.035f);
        beginEmission();
        colors.background();
        rect(-3.86f, -2.93f, 3.86f, 2.93f, 0);
        colors.primary();
        label(titles[i], -3.48f, 2.04f, 0.085f, 0.02f);
        rect(-3.48f, 1.82f, 3.48f, 1.86f, 0.02f);
        colors.signal();
        rect(3.12f, 2.16f, 3.42f, 2.46f, 0.02f);
        if (i == 0) plotGrid(colors);
        if (i == 1) {
            // قراءات توضيحية لعمق المحطة والضغط، وليست قياسا فيزيائيا للمشهد.
            colors.primary(); label("120 M", -3.25f, 0.30f, 0.16f, 0.03f);
            colors.signal(); label("13.0 BAR", -3.25f, -1.65f, 0.117f, 0.03f);
            for (int j = 0; j < 17; ++j)
                rect(3.08f, -2.2f + j * 0.22f, 3.42f, -2.10f + j * 0.22f, 0.03f);
        }
        if (i == 2) siteMap(colors);
        if (i == 3) {
            colors.primary(); label("POWER", -3.28f, 0.92f, 0.087f, 0.03f);
            colors.signal(); label("O2", -3.28f, -1.05f, 0.087f, 0.03f);
        }
        if (i == 4) {
            const char* systems[] = { "DOOR A", "DOOR B", "PUMP", "RADAR" };
            for (int j = 0; j < 4; ++j) {
                colors.primary();
                label(systems[j], -3.25f, 0.91f - j * 0.98f, 0.079f, 0.03f);
            }
        }
        endEmission();
    }

    // إشارة مستمرة. نرسم حافتي الموجة كشريط كي تبقى واضحة من باب الغرفة.
    void wave(float phase) {
        glBegin(GL_QUAD_STRIP);
        for (int j = 0; j <= 120; ++j) {
            float x = j * 6.8f / 120 - 3.4f;
            float y = -0.36f + 0.84f * std::sin(3 * x + phase)
                              + 0.32f * std::cos(7 * x - 2 * phase);
            glVertex3f(x, y + 0.046f, 0.05f);
            glVertex3f(x, y - 0.046f, 0.05f);
        }
        glEnd();
    }

    // نجزّئ مؤشر التغذية إلى عشرين خانة. تتبدل الخانات بحسب النسبة.
    void supplyBar(float y, float value, const PanelColors& colors) {
        int lit = int(value * 20);
        for (int i = 0; i < 20; ++i) {
            if (i == lit) colors.dim();
            float x = -3.26f + 0.33f * i;
            rect(x, y, x + 0.255f, y + 0.51f, 0.04f);
        }
    }

    // نستعمل التحويل نفسه للجسم في قائمة العرض وللقراءات المتحركة كل إطار.
    void terminalPosition() {
        glTranslatef(0, 0.21f, -0.94f);
        glRotatef(-16, 1, 0, 0);
    }

    void smallDialPosition() {
        glTranslatef(-2.58f, 0.46f, -0.86f);
        glRotatef(-46, 1, 0, 0);
        glScalef(0.42f, 0.42f, 0.42f);
    }

    // تبقى خلفية الشاشة المائلة واسمها في قائمة العرض.
    void terminal(int id, const PanelColors& colors) {
        graphite();
        drawBox(-1.83f, 1.83f, 0, 1.78f, -0.22f, 0);
        beginEmission();
        colors.background(); rect(-1.68f, 0.14f, 1.68f, 1.64f, 0.018f);
        const char* names[] = { "NAV", "SONAR", "COMMS", "STATION A", "STATION B" };
        if (id % 2) colors.signal(); else colors.primary();
        label(names[id], -1.48f, 1.13f, 0.051f, 0.034f);
        endEmission();
    }

    // موجة من 12 عمودا على كل شاشة صغيرة، نغيّر طورها بحسب رقم المحطة والعمود.
    void terminalSignal(int id, float cycle, const PanelColors& colors) {
        for (int i = 0; i < 12; ++i) {
            float x = -1.47f + i * 0.25f;
            float h = 0.45f + 0.21f * std::sin(4 * cycle - i * 0.68f + id)
                            + 0.10f * std::cos(7 * cycle + i * 1.15f - id);
            if (h > 0.64f) colors.signal(); else colors.primary();
            rect(x, 0.29f, x + 0.16f, 0.29f + h, 0.035f);
        }
    }

    // قرص قياس واحد. نعيد استخدامه بحجم أصغر في طاولات القيادة.
    void dialFace(const PanelColors& colors) {
        colors.background(); ring(0, 0, 0, 1.34f, 0);
        glColor3f(0.55f, 0.72f, 0.76f);
        ring(0, 0, 1.25f, 1.32f, 0.016f);
        for (int i = 0; i <= 24; ++i) {
            glPushMatrix();
            glRotatef(120.0f - i * 10, 0, 0, 1);
            if (i >= 21) colors.accent(); else colors.primary();
            rect(-0.027f, i % 4 == 0 ? 0.87f : 1.01f, 0.027f, 1.15f, 0.035f);
            glPopMatrix();
        }
    }

    // ندير الإبرة وحدها حول مركز القرص ونترك التدريجات ثابتة.
    void needle(float angle, const PanelColors& colors) {
        glPushMatrix();
        glRotatef(angle, 0, 0, 1);
        colors.accent();
        glBegin(GL_TRIANGLES);
        glVertex3f(-0.067f, -0.19f, 0.07f);
        glVertex3f(0.067f, -0.19f, 0.07f);
        glVertex3f(0, 1.04f, 0.07f);
        glEnd();
        colors.primary(); ring(0, 0, 0, 0.106f, 0.09f);
        glPopMatrix();
    }

    // عتاد مشترك بين الطاولة الرئيسية والمحطتين الجانبيتين.
    // الأصل المحلي في مركز السطح عند ارتفاع 2.75، والمستخدم باتجاه +Z.
    void deskKit(GLUquadric* q, int id, const PanelColors& colors) {
        steel();
        drawBox(-0.56f, 0.56f, 0, 0.32f, -1.32f, -0.86f);
        glPushMatrix();
        terminalPosition();
        terminal(id, colors);
        glPopMatrix();

        // لوحة مفاتيح من أربعة صفوف مع مفتاح مسافة عريض.
        graphite();
        drawBox(-1.68f, 1.68f, 0, 0.09f, 0.18f, 1.56f);
        metal();
        for (int row = 0; row < 4; ++row) {
            for (int col = 0; col < 12; ++col) {
                if (row == 3 && col >= 3 && col < 9) continue;
                float x = -1.54f + col * 0.26f, z = 0.28f + row * 0.31f;
                drawBox(x, x + 0.218f, 0.09f, 0.15f, z, z + 0.238f);
            }
        }
        drawBox(-0.75f, 0.75f, 0.09f, 0.15f, 1.21f, 1.45f);

        // عصا قيادة أسطوانية برأس كروي، وإلى اليسار مقياس مائل.
        graphite(); tube(q, 'Y', 2.55f, 0, 0.82f, 0.45f, 0.16f);
        metal(); tube(q, 'Y', 2.55f, 0.15f, 0.82f, 0.105f, 0.68f);
        trim(); joint(q, 2.55f, 0.90f, 0.82f, 0.257f);
        beginEmission();
        glPushMatrix();
        smallDialPosition();
        graphite(); tube(q, 'Z', 0, 0, -0.80f, 1.36f, 0.78f);
        dialFace(colors);
        glPopMatrix();
        endEmission();
        graphite(); drawBox(2.06f, 3.17f, 0, 0.10f, -1.39f, -0.35f);
    }

    // نرسم الإبرة والأعمدة والأزرار ضمن محاور الطاولة نفسها خارج قائمة العرض.
    void deskMotion(int id, float time, float cycle, const PanelColors& colors) {
        glPushMatrix();
        terminalPosition();
        terminalSignal(id, cycle, colors);
        glPopMatrix();

        glPushMatrix();
        smallDialPosition();
        needle(30.0f - 19 * id + 8.0f * std::sin(2 * cycle + id), colors);
        glPopMatrix();

        // ينتقل الوميض بين الأزرار كل ثلث ثانية. في الطوارئ تتزامن مع التحذير.
        for (int i = 0; i < 6; ++i) {
            float x = -3.12f + (i % 3) * 0.39f, z = 0.47f + (i / 3) * 0.51f;
            if (colors.alarm) colors.warning(time);
            else if ((int(time * 3) + id) % 6 == i) colors.accent();
            else if (i % 2) colors.primary();
            else colors.signal();
            drawBox(x, x + 0.29f, 0, 0.12f, z, z + 0.36f);
        }

        // مؤشرات التشغيل على يمين الشاشة.
        for (int i = 0; i < 6; ++i) {
            float x = 2.19f + (i % 2) * 0.47f, z = -1.29f + (i / 2) * 0.31f;
            if (colors.alarm) colors.warning(time);
            else if ((int(time * 4) + i + id) % 4 == 0) graphite();
            else if (i == 2) colors.accent(); else colors.signal();
            drawBox(x, x + 0.34f, 0.11f, 0.15f, z, z + 0.20f);
        }
    }

    // مقعد قيادة يتجه نحو الجدار الخلفي، مثبت بعمود في الأرض.
    void chair(GLUquadric* q) {
        glPushMatrix();
        glTranslatef(0, 0, chairZ);
        graphite(); tube(q, 'Y', 0, floorY, 0, 1.15f, 0.23f);
        metal(); tube(q, 'Y', 0, 0.32f, 0, 0.28f, 1.14f);
        steel(); drawBox(-1.21f, 1.21f, 1.42f, 1.70f, -1.14f, 1.04f);
        graphite(); drawBox(-1.14f, 1.14f, 1.69f, 2, -1.07f, 0.81f);
        glPushMatrix();
        glTranslatef(0, 1.64f, 0.85f);
        glRotatef(9, 1, 0, 0);
        steel(); drawBox(-1.14f, 1.14f, 0, 2.34f, -0.04f, 0.26f);
        graphite(); drawBox(-1.02f, 1.02f, 0.34f, 2.18f, -0.25f, 0);
        trim(); drawBox(-0.86f, 0.86f, 1.72f, 1.88f, 0.26f, 0.29f);
        graphite(); drawBox(-0.72f, 0.72f, 2.31f, 2.83f, -0.18f, 0.18f);
        glPopMatrix();
        for (float side : { -1.0f, 1.0f }) {
            float x = side * 1.26f;
            metal(); drawBox(x - 0.095f, x + 0.095f, 1.55f, 2.45f, -0.3f, 0.22f);
            graphite(); drawBox(x - 0.16f, x + 0.16f, 2.42f, 2.64f, -0.97f, 0.51f);
        }
        glPopMatrix();
    }

    // نستعمل التحويل نفسه للأجهزة الثابتة ولمباتها في كل إطار.
    void deskPosition(int i) {
        if (i < 3) {
            glTranslatef(pilotX[i], 2.75f, -15.6f);
        } else {
            glTranslatef(i == 3 ? -stationX : stationX, 2.75f, stationZ);
            glRotatef(180, 0, 1, 0);
        }
    }

    // سطح طويل مع جناحين يتقدمان نحو المستخدم لتشكيل حرف U خفيف.
    void commandDesk(GLUquadric* q, const PanelColors& colors) {
        graphite(); drawBox(-14.65f, 14.65f, floorY, 2.39f, -17.32f, -15.08f);
        steel(); drawBox(-15, 15, 2.34f, 2.75f, -17.65f, -13.55f);
        trim(); drawBox(-11.82f, 11.82f, 2.46f, 2.55f, -13.55f, -13.51f);
        for (float side : { -1.0f, 1.0f }) {
            float x = side * 13.42f;
            graphite();
            drawBox(x - 1.29f, x + 1.29f, floorY, 2.34f, -15.08f, -10.86f);
            steel();
            drawBox(x - 1.58f, x + 1.58f, 2.34f, 2.75f, -13.55f, -10.55f);
            for (int i = 0; i < 5; ++i) {
                float z = -13.22f + i * 0.49f;
                graphite(); drawBox(x - 1.19f, x + 1.19f, 2.75f, 2.80f, z, z + 0.24f);
                float knob = x + 0.39f * (i % 3 - 1);
                trim(); drawBox(knob - 0.17f, knob + 0.17f, 2.8f, 2.99f, z, z + 0.24f);
            }
        }
        for (int i = 0; i < 3; ++i) {
            glPushMatrix();
            glTranslatef(pilotX[i], 0, 0);
            chair(q);
            glPopMatrix();
            glPushMatrix();
            deskPosition(i);
            deskKit(q, i, colors);
            glPopMatrix();
        }
    }

    // المحطتان A و B على جانبي المدخل، تواجهان وسط الغرفة.
    void sideStation(GLUquadric* q, int id, const PanelColors& colors) {
        glPushMatrix();
        deskPosition(id);
        graphite(); drawBox(-4.03f, 4.03f, floorY - 2.75f, -0.34f, -1.73f, 1.53f);
        steel(); drawBox(-4.34f, 4.34f, -0.39f, 0, -2.05f, 2.05f);
        for (int j = 0; j < 5; ++j) {
            float y = -2.25f + 0.34f * j;
            steel(); drawBox(-3.62f, -1.5f, y, y + 0.12f, 1.53f, 1.61f);
        }
        beginEmission();
        if (id == 3) colors.primary(); else colors.accent();
        label(id == 3 ? "A" : "B", 2.03f, -2.19f, 0.18f, 1.56f);
        rect(-4.14f, -0.23f, 4.14f, -0.16f, 2.065f);
        endEmission();
        deskKit(q, id, colors);
        glPopMatrix();
    }

    // ندير الواجهة حول Y لتصبح بعرض الجدار الأيسر ووجهها نحو +X.
    // يحفظ Display List الخزائن والأدراج والتهوية، أما اللمبات فنحدّثها وحدها.
    void rackPosition(int index) {
        glTranslatef(-26.65f, 0, (index - 1) * rackSpacing);
        glRotatef(90, 0, 1, 0);
    }

    void serverRack(GLUquadric* q, int index, const PanelColors& colors) {
        glPushMatrix();
        rackPosition(index);
        graphite(); drawBox(-2.31f, 2.31f, floorY, 11.76f, -4.26f, -0.15f);
        for (float side : { -1.0f, 1.0f }) {
            float x = side * 2.12f;
            metal(); drawBox(x - 0.13f, x + 0.13f, 0.32f, 11.47f, -0.19f, 0.12f);
        }
        for (int j = 0; j < 9; ++j) {
            float y = 0.65f + j * 1.08f;
            steel(); drawBox(-1.91f, 1.91f, y, y + 0.96f, -0.19f, 0);
            graphite();
            for (int row = 0; row < 3; ++row) {
                float v = y + 0.21f + 0.21f * row;
                drawBox(-0.88f, 1.02f, v, v + 0.09f, 0, 0.045f);
            }
            // مقبض معدني له نقطتا تثبيت.
            metal();
            for (float h : { 0.19f, 0.77f })
                tube(q, 'Z', -1.48f, y + h, 0, 0.063f, 0.23f);
            tube(q, 'Y', -1.48f, y + 0.16f, 0.22f, 0.069f, 0.65f);
        }
        beginEmission();
        colors.primary();
        const char* names[] = { "NET 01", "CPU 02", "LOG 03" };
        label(names[index], -1.53f, 10.77f, 0.085f, -0.12f);
        endEmission();

        // كابلان يصعدان ثم ينعطفان نحو أنبوب التجميع المشترك خلف الخزائن.
        for (int k = 0; k < 2; ++k) {
            float x = k ? 0.63f : -0.63f;
            if (k) trim(); else steel();
            tube(q, 'Y', x, 11.75f, -1.15f, 0.12f, 1.07f);
            joint(q, x, 12.82f, -1.15f, 0.12f);
            tube(q, 'Z', x, 12.82f, -3.72f, 0.12f, 2.57f);
        }
        glPopMatrix();
    }

    void rackLights(int index, float time, const PanelColors& colors) {
        glPushMatrix();
        rackPosition(index);
        for (int row = 0; row < 9; ++row) {
            float y = 1.03f + row * 1.08f;
            for (int col = 0; col < 2; ++col) {
                int tick = int(time * (col ? 3 : 5)) + 7 * row + 5 * index;
                if (colors.alarm) colors.warning(time);
                else if (tick % 6 < (col ? 4 : 2)) graphite();
                else if (col) colors.accent(); else colors.signal();
                float x = 1.23f + col * 0.31f;
                rect(x, y, x + 0.18f, y + 0.19f, 0.034f);
            }
        }
        glPopMatrix();
    }

    // عمودان بعرض أقل من أربعة، فوق الجزأين المصمتين بين نوافذ اليمين.
    void meterPosition(int i) {
        glTranslatef(28.48f, i % 2 == 0 ? 9.43f : 5.94f, i < 2 ? -6.0f : 6.0f);
        glRotatef(-90, 0, 1, 0);
    }

    void instrumentPanel(GLUquadric* q, const PanelColors& colors) {
        for (float z : { -6.0f, 6.0f }) {
            steel(); drawBox(28.91f, 30.98f, floorY, 11.72f, z - 1.87f, z + 1.87f);
            graphite(); drawBox(28.77f, 28.91f, 4.12f, 11.22f, z - 1.59f, z + 1.59f);
        }
        const char* names[] = { "BAR", "O2", "TEMP", "PWR" };
        for (int i = 0; i < 4; ++i) {
            glPushMatrix();
            meterPosition(i);
            metal(); tube(q, 'Z', 0, 0, -0.34f, 1.41f, 0.31f);
            beginEmission();
            dialFace(colors);
            colors.primary(); label(names[i], -0.48f, -0.91f, 0.045f, 0.05f);
            endEmission();
            glPopMatrix();
        }

        // لوحة قواطع تحت النافذة الوسطى. نميل المفاتيح لتظهر وضعيّتا التشغيل والفصل.
        graphite(); drawBox(28.78f, 30.9f, 1.07f, 3.78f, -4.13f, 4.13f);
        glPushMatrix();
        glTranslatef(28.76f, 2.2f, 0);
        glRotatef(-90, 0, 1, 0);
        for (int k = 0; k < 8; ++k) {
            float x = k - 3.5f;
            steel(); drawBox(x - 0.37f, x + 0.37f, -0.63f, 0.73f, 0, 0.12f);
            bool on = k != 3 && k != 6;
            glPushMatrix();
            glTranslatef(x, 0, 0.18f);
            glRotatef(on ? -32.0f : 32.0f, 1, 0, 0);
            metal(); tube(q, 'Z', 0, 0, -0.1f, 0.084f, 0.57f);
            graphite(); joint(q, 0, 0, 0.47f, 0.15f);
            glPopMatrix();
            beginEmission();
            if (on) colors.signal(); else colors.accent();
            rect(x - 0.18f, 0.94f, x + 0.18f, 1.13f, 0.03f);
            endEmission();
        }
        glPopMatrix();
    }

    // مستوى الرادار أفقي. الدوران يجعل +Z المحلي يتجه نحو سقف الغرفة.
    void radarPlane() {
        glTranslatef(0, radarTop, 0);
        glRotatef(-90, 1, 0, 0);
    }

    // قاعدة الرادار، حواف معدنية متدرجة، واثنتا عشرة مجموعة تحكم.
    void radarTable(GLUquadric* q, const PanelColors& colors) {
        graphite(); tube(q, 'Y', 0, floorY, 0, 4.15f, 0.38f);
        steel(); tube(q, 'Y', 0, 0.48f, 0, 3.33f, 1.79f);
        metal(); tube(q, 'Y', 0, 2.27f, 0, 4.60f, 0.18f);
        graphite(); tube(q, 'Y', 0, 2.45f, 0, radarRadius, 0.54f);
        for (int i = 0; i < 12; ++i) {
            glPushMatrix();
            glRotatef(30.0f * i, 0, 1, 0);
            graphite(); drawBox(-0.31f, 0.31f, 0.44f, 2.27f, 3.28f, 3.61f);
            steel(); drawBox(-0.72f, 0.72f, 2.98f, 3.075f, 4.14f, 4.79f);
            beginEmission();
            colors.primary(); drawBox(-0.12f, 0.12f, 0.75f, 1.94f, 3.61f, 3.625f);
            for (int j = -1; j <= 1; ++j) {
                if (j == 0) colors.signal(); else if (j == 1 && i % 3 == 0) colors.accent(); else colors.primary();
                tube(q, 'Y', 0.44f * j, 3.075f, 4.47f, 0.149f, 0.093f);
            }
            endEmission();
            glPopMatrix();
        }
        beginEmission();
        glPushMatrix();
        radarPlane();
        if (colors.alarm) colors.background();
        else glColor3f(0.004f, 0.065f, 0.065f);
        ring(0, 0, 0, 4.07f, 0);
        if (colors.alarm) glColor3f(0.82f, 0.065f, 0.035f);
        else glColor3f(0.12f, 0.54f, 0.36f);
        for (int i = 1; i < 5; ++i)
            ring(0, 0, i * 0.94f - 0.023f, i * 0.94f, 0.016f);
        rect(-3.77f, -0.014f, 3.77f, 0.014f, 0.025f);
        rect(-0.014f, -3.77f, 0.014f, 3.77f, 0.025f);
        colors.signal(); ring(0, 0, 3.97f, 4.025f, 0.03f);
        for (int k = 0; k < 72; ++k) {
            glPushMatrix();
            glRotatef(5.0f * k, 0, 0, 1);
            rect(-0.017f, k % 6 ? 3.80f : 3.65f, 0.017f, 3.91f, 0.04f);
            glPopMatrix();
        }
        glPopMatrix();
        endEmission();
    }

    // أهداف ثابتة تزداد سطوعا عندما يمر الشعاع فوقها ثم تخفت تدريجيا.
    void radarEchoes(float angle, const PanelColors& colors) {
        const PointXZ targets[] = { {1.3f,-1.7f}, {2.86f,0.69f}, {-2.36f,-1.96f},
                                    {-0.68f,0.57f}, {-1.32f,2.52f}, {0.52f,-1.14f} };
        glPushMatrix();
        radarPlane();
        for (PointXZ p : targets) {
            // على هذا المستوى يمثل المحور العمودي سالب Z في الغرفة.
            float bearing = std::atan2(-p.z, p.x) * 180 / pi;
            float age = std::fmod(angle - bearing + 360, 360.0f);
            float glow = std::exp(-age / 48);
            if (colors.alarm) glColor3f(1, 0.22f + 0.49f * glow, 0.065f + 0.14f * glow);
            else glColor3f(0.36f + 0.62f * glow, 0.81f + 0.18f * glow, 0.42f);
            ring(p.x, -p.z, 0, 0.082f + 0.055f * glow, 0.082f);
            if (glow > 0.12f) {
                float r = 0.32f - 0.16f * glow;
                ring(p.x, -p.z, r - 0.028f, r, 0.083f);
            }
        }
        glPopMatrix();
    }

    // ذيل متدرج للشعاع تحت غطاء شفاف. نرسمه ضمن مرحلة المزج بعد الأجسام الصلبة.
    void radarCover(float angle, bool alarm) {
        glPushMatrix();
        glRotatef(-90, 1, 0, 0);
        glPushMatrix();
        glRotatef(angle, 0, 0, 1);
        glBegin(GL_TRIANGLE_FAN);
        if (alarm) glColor4f(1, 0.045f, 0.015f, 0.33f);
        else glColor4f(0.04f, 1, 0.46f, 0.27f);
        glVertex3f(0, 0, 0.055f);
        for (int i = 0; i <= 30; ++i) {
            float a = (i - 30) * pi / 108;
            if (alarm) glColor4f(1, 0.04f, 0.01f, 0.58f * i / 30);
            else glColor4f(0.02f, 1, 0.41f, 0.49f * i / 30);
            glVertex3f(3.76f * std::cos(a), 3.76f * std::sin(a), 0.055f);
        }
        glEnd();
        if (alarm) glColor4f(1, 0.27f, 0.11f, 0.98f);
        else glColor4f(0.40f, 1, 0.66f, 0.97f);
        rect(0, -0.034f, 3.77f, 0.034f, 0.068f);
        glPopMatrix();
        if (alarm) glColor4f(1, 0.11f, 0.045f, 0.09f);
        else glColor4f(0.23f, 0.85f, 0.93f, 0.095f);
        ring(0, 0, 0, 4.03f, 0.11f);
        if (alarm) glColor4f(1, 0.39f, 0.24f, 0.41f);
        else glColor4f(0.72f, 1, 1, 0.41f);
        ring(0, 0, 4.005f, 4.055f, 0.12f);
        // لمعة ثابتة على الزجاج منفصلة عن دوران الشعاع.
        glRotatef(-32, 0, 0, 1);
        glColor4f(0.80f, 1, 1, 0.14f);
        rect(2.48f, -1.79f, 2.66f, 1.79f, 0.125f);
        rect(2.78f, -1.45f, 2.84f, 1.45f, 0.125f);
        glPopMatrix();
    }

    // علامات أرضية تقود من الباب إلى الرادار، وشريطان في السقف فوق الممرين.
    void cabinTrim(const PanelColors& colors) {
        graphite();
        for (float x : ceilingRows)
            drawBox(x - 0.94f, x + 0.94f, 14.66f, 15, -20, 20);
        glPushMatrix();
        glTranslatef(0, floorY + 0.022f, 0);
        glRotatef(-90, 1, 0, 0);
        beginEmission();
        if (colors.alarm) colors.background();
        else glColor3f(0.067f, 0.137f, 0.18f);
        ring(0, 0, 0, 6.16f, 0);
        if (colors.alarm) colors.signal();
        else glColor3f(0.19f, 0.52f, 0.56f);
        ring(0, 0, 5.84f, 5.91f, 0.014f);
        for (float side : { -1.0f, 1.0f }) {
            float x = side * 4.86f;
            trim(); rect(x - 0.06f, -22.91f, x + 0.06f, -6.5f, 0);
            for (int j = 0; j < 6; ++j) {
                float z = -22.4f + 2.67f * j;
                if (colors.alarm) colors.primary();
                else glColor3f(0.21f, 0.64f, 0.69f);
                rect(x - 0.34f, z, x + 0.34f, z + 0.14f, 0.023f);
            }
        }
        endEmission();
        glPopMatrix();
    }
}

// نسجل نسخة عادية ونسخة طوارئ للمقصورة عند التهيئة، بما فيها صفوف الخوادم.
void ControlRoom::drawInterior(bool alarm) const {
    const PanelColors colors{ alarm };
    useTexture(brushedTexture);
    cabinTrim(colors);
    for (int i = 0; i < 5; ++i) {
        glPushMatrix();
        screenPosition(i);
        wallScreen(i, colors);
        glPopMatrix();
    }
    GLUquadric* q = gluNewQuadric();
    if (!q) {
        glDisable(GL_TEXTURE_2D);
        return;
    }
    gluQuadricTexture(q, GL_TRUE);
    commandDesk(q, colors);
    sideStation(q, 3, colors);
    sideStation(q, 4, colors);
    radarTable(q, colors);
    for (int i = 0; i < 3; ++i)
        serverRack(q, i, colors);
    metal(); tube(q, 'Z', -30.37f, 12.82f, -7.65f, 0.21f, 15.3f);
    instrumentPanel(q, colors);
    glDisable(GL_TEXTURE_2D);
    gluDeleteQuadric(q);
}

// لكل إطار نرسم فقط القراءات واللمبات والأهداف المتغيرة خارج قائمة العرض.
void ControlRoom::drawInteriorMotion() const {
    const PanelColors colors{ emergency };
    beginEmission();
    // كل حركة تقطع عددا صحيحا من الدورات خلال 12 ثانية كي تتكرر بسلاسة.
    const float cycle = roomTime * 2 * pi / panelPeriod;
    glPushMatrix();
    screenPosition(0);
    colors.signal(); wave(4 * cycle);
    glPopMatrix();
    glPushMatrix();
    screenPosition(3);
    colors.primary(); supplyBar(0.05f, 0.82f + 0.09f * std::sin(2 * cycle), colors);
    colors.signal(); supplyBar(-1.90f, 0.95f + 0.044f * std::cos(cycle), colors);
    glPopMatrix();
    glPushMatrix();
    screenPosition(4);

    // تربط الشاشة الخامسة حالة البابين والمضخة بدورة العبور الحقيقية.
    for (int i = 0; i < 2; ++i) {
        float open = i == 0 ? outerDoor.opening : innerDoor.opening;
        if (open == 1) colors.signal(); else if (open > 0) colors.accent(); else colors.primary();
        label(open == 1 ? "OPEN" : (open > 0 ? "MOVE" : "SHUT"),
              1.03f, 0.91f - i * 0.98f, 0.079f, 0.035f);
    }
    if (phase == Phase::Equalizing) {
        colors.accent(); label(entering ? "DRAIN" : "FILL", 1.03f, -1.05f, 0.07f, 0.035f);
    } else {
        colors.primary(); label("IDLE", 1.03f, -1.05f, 0.079f, 0.035f);
    }
    colors.signal(); label("SCAN", 1.03f, -2.03f, 0.079f, 0.035f);
    glPopMatrix();

    // نغيّر سرعة كل إبرة وإزاحتها قليلا كي لا تتحرك المؤشرات معا.
    const float resting[] = { -19, -67, 32, -48 };
    for (int i = 0; i < 4; ++i) {
        glPushMatrix();
        meterPosition(i);
        needle(resting[i] + 11 * std::sin(cycle * (1 + i % 2) + i), colors);
        glPopMatrix();
    }
    for (int i = 0; i < 5; ++i) {
        glPushMatrix();
        deskPosition(i);
        deskMotion(i, roomTime, cycle, colors);
        glPopMatrix();
    }
    for (int i = 0; i < 3; ++i)
        rackLights(i, roomTime, colors);
    radarEchoes(radarAngle, colors);
    endEmission();
}

// نجمع الأجزاء الثابتة وحدها حتى تبقى الأجزاء المتحركة مستقلة.
void ControlRoom::drawStructure() const {
    drawRoom();
    drawAirlock();
    drawExterior();
}

// نحفظ حالة تحميل البكسلات وربط الصورة كي لا تتأثر خامات البيئة أو بقية المناطق.
void ControlRoom::loadTextures() {
    glPushAttrib(GL_TEXTURE_BIT | GL_ENABLE_BIT);
    glPushClientAttrib(GL_CLIENT_PIXEL_STORE_BIT);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
    glPixelStorei(GL_PACK_ROW_LENGTH, 0);
    glPixelStorei(GL_UNPACK_SKIP_ROWS, 0);
    glPixelStorei(GL_PACK_SKIP_ROWS, 0);
    glPixelStorei(GL_UNPACK_SKIP_PIXELS, 0);
    glPixelStorei(GL_PACK_SKIP_PIXELS, 0);
    loadBitmap(hullTexture,    "cr_hull.bmp");
    loadBitmap(deckTexture,    "cr_deck.bmp");
    loadBitmap(brushedTexture, "cr_brushed.bmp");
    loadBitmap(serviceTexture, "cr_service.bmp");
    glPopClientAttrib();
    glPopAttrib();
}

// نسجل أوامر الرسم مرة واحدة بعد إنشاء سياق OpenGL كما في كلاس البيئة.
void ControlRoom::init() {
    registerColliders(camera);
    // يجب معرفة أرقام الصور قبل تسجيل glBindTexture داخل القوائم الثلاث.
    loadTextures();
    if (structureList == 0)
        structureList = glGenLists(3);

    if (structureList != 0) {
        glNewList(structureList, GL_COMPILE);
        drawStructure();
        glEndList();

        // تسجّل القائمة ألوانا ثابتة. نختار بين النسختين عند الضغط على C
        // دون إعادة بناء المجسمات أو تسجيل صناديق التصادم من جديد.
        for (int mode = 0; mode < 2; ++mode) {
            glNewList(structureList + 1 + mode, GL_COMPILE);
            drawInterior(mode == 1);
            glEndList();
        }
    }
    // يبدأ زمن الحركة بعد تجهيز القوائم كي لا تدخل مدة التحميل في الحركة.
    animationStart = clockSeconds();
}

// نسجل الصناديق مرة واحدة فقط، ونترك حواجز البيئة وبقية الفريق كما هي.
void ControlRoom::registerColliders(Camera& cam) {
    if (player != nullptr)
        return;
    player = &cam;

    // نطبّق التكبير والتمركز على طرفي كل صندوق، بما فيه الأثاث وحاجزا البابين.
    // نكبّر الارتفاع انطلاقا من قاع البحر عند الصفر. الكاميرا تضيف هامشها بنفسها.
    auto add = [&cam](float x1, float x2, float y1, float y2, float z1, float z2) {
        return cam.addCollider(modelX + x1 * stationScale, modelX + x2 * stationScale,
                               y1 * stationScale, y2 * stationScale,
                               modelZ + z1 * stationScale, modelZ + z2 * stationScale);
    };

    // جدارا الحجرة وسقفها. لا نضع حاجزا للأرض لأن الكاميرا تتبع قاع البحر.
    add(-12, -11, 0, 11, 24, 39);
    add(11, 12, 0, 11, 24, 39);
    add(-12, 12, 11, 12, 24, 40);

    // نفصل جانبي كل مدخل عن الجسر العلوي. نحتفظ برقم صندوق الفتحة وحده.
    auto addPortal = [&add](Door& door, float halfWidth, float top) {
        float z = door.z;
        add(-halfWidth, -doorHalfWidth, 0, top, z - 1, z);
        add(doorHalfWidth, halfWidth, 0, top, z - 1, z);
        add(-doorHalfWidth, doorHalfWidth, doorHeight, top, z - 1, z);
        door.colliderID = add(-doorHalfWidth, doorHalfWidth, 0, doorHeight, z - 1, z);
    };
    addPortal(outerDoor, 12, 11);
    addPortal(innerDoor, 26, 15);

    // النوافذ مزودة بالزجاج، فلا يستطيع اللاعب تجاوز الباب من خلالها.
    add(-26, 26, 0, 15, -24, -23);
    add(-32, -31, 0, 15, -18, 18);
    add(31, 32, 0, 15, -18, 18);
    add(-26, 26, 15, 16, -24, 24);

    // لكل دعامة صندوق قصير للقدم وآخر أنحف للجزء العلوي.
    for (float sign : { -1.0f, 1.0f }) {
        float x = sign * 24.6f;
        float z = sign * 17.2f;
        add(x - 1.6f, x + 1.6f, 0, 7, 24, 27.8f);
        add(x - 1.3f, x + 1.3f, 7, 16, 24, 25.55f);
        add(x - 1.6f, x + 1.6f, 0, 7, -27.8f, -24);
        add(x - 1.3f, x + 1.3f, 7, 16, -25.55f, -24);
        add(32, 35.8f, 0, 7, z - 1.6f, z + 1.6f);
        add(32, 33.55f, 7, 16, z - 1.3f, z + 1.3f);
        add(-35.8f, -32, 0, 7, z - 1.6f, z + 1.6f);
        add(-33.55f, -32, 7, 16, z - 1.3f, z + 1.3f);

        // الخزان، الأنبوب الرأسي، شبكة التبريد الخلفية، مروحة السقف وخط الضغط.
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
    // نترك فراغا فوق الأنابيب المنخفضة، ونحجز مجال حركة الطبق فوق السقف.
    add(32, 33.8f, 0.35f, 2.62f, -13.5f, 13.5f);
    add(-12, 12, 3.52f, 4.48f, -25.6f, -24.6f);
    add(-12.2f, -3.8f, 16, 22.7f, -2.2f, 6.2f);
    add(7, 14, 16, 16.8f, -3.5f, -0.5f);
    add(8.5f, 9.5f, 16.8f, 23, -2.5f, -1.5f);
    add(11.5f, 12.5f, 16.8f, 21, -2.5f, -1.5f);
    add(-1, 1, 16, 18, 17, 19);
    add(-3.8f, 3.8f, 12, 12.58f, 28, 35);
    // صندوق التوزيع وخطا الخدمة خلف المروحتين.
    add(-3.15f, 3.15f, 16, 17.84f, -17, -11.85f);
    add(-20.1f, 20.1f, 16, 16.8f, -15.55f, -13.1f);
    for (float x : { -19.0f, 19.0f })
        add(x - 1.1f, x + 1.1f, 16, 16.7f, -13.1f, -10);

    // الصندوق لا يدور، لذا نقرب كل زاوية مائلة بست شرائح عرض كل منها وحدة.
    // مع تقدم X نحو الطرف ينقص امتداد السقف على Z بالمقدار نفسه.
    for (int i = 0; i < 6; ++i) {
        float x = 26.0f + i;
        float z = 24.0f - i;
        add(x, x + 1, 0, 15, z - 3, z);
        add(x, x + 1, 0, 15, -z, -z + 3);
        add(-x - 1, -x, 0, 15, z - 3, z);
        add(-x - 1, -x, 0, 15, -z, -z + 3);
        add(x, x + 1, 15, 16, -z, z);
        add(-x - 1, -x, 15, 16, -z, z);
    }

    // المرحلة الخامسة: نترك ممرا من الباب إلى جانبي الرادار، دون حجز وسط الغرفة.
    // خمسة إطارات معلقة على الجدار الخلفي، وصندوقان لشريطي السقف.
    for (int i = -2; i <= 2; ++i)
        add(i * 9 - 4.32f, i * 9 + 4.32f, 5.86f, 12.84f, -23, panelZ + 0.06f);
    for (float x : ceilingRows)
        add(x - 0.94f, x + 0.94f, 14.56f, 15, -20, 20);

    // سطح القيادة وجناحاه. لكل كرسي وشاشة صندوق مستقل.
    add(-15, 15, floorY, 3.12f, -17.65f, -13.55f);
    for (float x : pilotX) {
        add(x - 1.44f, x + 1.44f, floorY, 4.5f, chairZ - 1.15f, chairZ + 1.51f);
        add(x - 3.18f, x + 3.18f, 3.12f, 4.75f, -17.3f, -14.45f);
    }
    for (float side : { -1.0f, 1.0f }) {
        float x = side * 13.42f;
        add(x - 1.58f, x + 1.58f, floorY, 3.05f, -13.55f, -10.55f);
        x = side * stationX;
        add(x - 4.34f, x + 4.34f, floorY, 3.12f, stationZ - 2.07f, stationZ + 2.05f);
        add(x - 3.18f, x + 3.18f, 3.12f, 4.75f, stationZ - 1.15f, stationZ + 1.7f);
        float z = side * 6;
        add(28.38f, 31, floorY, 11.72f, z - 1.87f, z + 1.87f);
    }
    // القواطع، الخزائن والأنبوب الواصل بينها.
    add(28, 31, 1.07f, 3.78f, -4.13f, 4.13f);
    for (int i = -1; i <= 1; ++i) {
        float z = i * rackSpacing;
        add(-31, -26.32f, floorY, 11.76f, z - 2.31f, z + 2.31f);
    }
    add(-30.6f, -27.62f, 11.76f, 13.04f, -7.65f, 7.65f);

    // عشر شرائح بعرض وحدة. نأخذ أكبر امتداد للدائرة داخل كل شريحة.
    // لا نضيف هامش اللاعب هنا لأن Camera تضيفه عند فحص الحركة.
    for (int i = -int(radarRadius); i < int(radarRadius); ++i) {
        float x = float(i);
        float nearest = i < 0 ? x + 1 : x;
        float z = std::sqrt(radarRadius * radarRadius - nearest * nearest);
        add(x, x + 1, floorY, 3.17f, -z, z);
    }
}

// نحفظ بداية الخطوة على الساعة نفسها التي تقيس كل حركات المحطة.
void ControlRoom::startPhase(Phase next, double startSeconds) {
    phase = next;
    phaseStart = startSeconds;
}

// نحسب الزاوية من الزمن المنقضي دون إضافة مقدار ثابت لكل إطار.
// نأخذ باقي القسمة قبل التحويل إلى float للحفاظ على الدقة حتى بعد تشغيل طويل.
void ControlRoom::updateAnimations(double elapsedSeconds) {
    // لكل جهاز دورته المستقلة، فتغيير سرعة الطبق لا يغير دوران الرادار أو المراوح.
    auto cycleTime = [elapsedSeconds](float period) {
        return float(std::fmod(elapsedSeconds, double(period)));
    };
    roomTime = cycleTime(panelPeriod);
    radarAngle = 360.0f * cycleTime(radarPeriod) / radarPeriod;
    fanAngle = 360.0f * cycleTime(fanPeriod) / fanPeriod;
    dishAngle = 50.0f * std::sin(2 * pi * cycleTime(dishPeriod) / dishPeriod);
}

// زر الطوارئ متاح دائما، وطلب العبور وحده يخضع لشروط الموقع والانتظار.
void ControlRoom::handleKey(bool keys[256]) {
    // التبديل مستقل عن موقع الكاميرا وعن مرحلة العبور، ولا نستهلك زر الفريق.
    if (keys['C'] && !wasCPressed)
        emergency = !emergency;
    wasCPressed = keys['C'];

    bool pressed = keys['O'] && !wasOPressed;
    wasOPressed = keys['O'];
    if (!pressed || !player || phase != Phase::Idle)
        return;

    const ModelPosition eye = cameraInModel(*player);
    const float z = eye.z;
    if (std::fabs(eye.x) > doorHalfWidth - margin ||
        eye.y < minEyeY || eye.y > doorHeight - margin)
        return;

    // يبدأ مجال الطلب بعد حافة كل باب بمقدار هامش الكاميرا المحوّل.
    if (z >= outerDoor.z + margin && z <= 49)
        entering = true;
    else if (z >= 14 && z <= innerDoor.z - 1 - margin)
        entering = false;
    else
        return;

    reachedEntry = false;
    pressureProgress = 0;
    startPhase(Phase::OpeningEntry, clockSeconds());
}

// نفس التسلسل للاتجاهين. لا يعتمد إغلاق أي باب على مهلة انتظار اللاعب.
void ControlRoom::update() {
    // نأخذ قراءة زمنية واحدة للإطار ونستعملها للغرفة والبابين معا.
    const double now = clockSeconds();
    updateAnimations(now - animationStart);
    if (!player || phase == Phase::Idle)
        return;

    Door& entry = entering ? outerDoor : innerDoor;
    Door& exitDoor = entering ? innerDoor : outerDoor;
    const ModelPosition eye = cameraInModel(*player);
    const float x = std::fabs(eye.x), y = eye.y, z = eye.z;
    // العتبتان هما نفس حدّي الطلب في handleKey، مع احتساب سماكة الجدار الداخلي.
    const bool seaSide = z >= outerDoor.z + margin;
    const bool roomSide = z <= innerDoor.z - 1 - margin;

    // تبقى فترتا انتظار اللاعب مفتوحتين، أما كل حركة آلية فمدتها ثانيتان.
    const double phaseEnd = phaseStart + airlockDuration;
    const float t = now >= phaseEnd ? 1.0f : float((now - phaseStart) / airlockDuration);
    // تسارع وتباطؤ تدريجيان للضلفتين عند طرفي المسار.
    float travel = t * t * (3.0f - 2.0f * t);

    switch (phase) {
    case Phase::OpeningEntry:
    case Phase::OpeningExit: {
        // يظل الممر محجوبا طوال الحركة حتى تختفي الضلفتان في الجدار.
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
        // لا نغلق خلف اللاعب حتى يصل إلى وسط الحجرة ويبتعد عن العتبة.
        if (x <= 9.5f && y >= minEyeY && y <= 9.5f && z >= 28 && z <= 35) {
            player->setColliderActive(entry.colliderID, true);
            startPhase(Phase::ClosingEntry, now);
            break;
        }

        // إذا عبر العتبة ثم عاد، أو ابتعد قبل الدخول، نغلق باب البداية فقط.
        bool onStartSide = entering ? seaSide : roomSide;
        if (!onStartSide)
            reachedEntry = true;
        bool backedAway = reachedEntry && (entering ? z >= 43 : z <= 20);
        bool leftArea = x > doorHalfWidth + margin || y > doorHeight + margin ||
                        (entering ? z > 49 : z < 14);
        // قد يسبح اللاعب بعيدا حول الحجرة أو فوقها أثناء فتح الباب الخارجي.
        bool outsideChamber = entering && (x > 12 + margin || y > 12 + margin);
        if (outsideChamber || (onStartSide && (backedAway || leftArea))) {
            player->setColliderActive(entry.colliderID, true);
            startPhase(Phase::Cancelling, now);
        }
        break;
    }

    case Phase::ClosingEntry:
    case Phase::Cancelling:
        // يبدأ ضبط الضغط فقط بعد الإغلاق الكامل لباب البداية.
        entry.opening = 1 - travel;
        // ننقل زمن نهاية الحركة إلى الخطوة التالية كي لا يتراكم تأخير الإطارات.
        if (now >= phaseEnd)
            startPhase(phase == Phase::Cancelling ? Phase::Idle : Phase::Equalizing, phaseEnd);
        break;

    case Phase::Equalizing:
        // محاكاة بصرية للمعادلة والبابان مغلقان طوال هذه المرحلة.
        pressureProgress = t;
        // نصرف الماء عند الدخول ونملأ الحجرة عند العودة إلى البحر.
        waterLevel = entering ? 1 - t : t;
        if (now >= phaseEnd)
            startPhase(Phase::OpeningExit, phaseEnd);
        break;

    case Phase::WaitingExit: {
        // ننتظر خروجه فعليا. قد ينعطف جانبيا أو يرتفع بعد تجاوز الفتحة.
        bool onExitSide = entering ? roomSide : seaSide;
        bool clear = entering ? z <= 20 : z >= 43;
        if (onExitSide && (clear || x > doorHalfWidth + margin || y > doorHeight + margin)) {
            player->setColliderActive(exitDoor.colliderID, true);
            startPhase(Phase::ClosingExit, now);
        }
        break;
    }

    case Phase::ClosingExit:
        // تصبح الحجرة جاهزة لطلب جديد من أي جهة.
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

// نرسم الباب خارج قائمة الهيكل الثابت لأن موضعه يتغير مع الزمن.
void ControlRoom::drawDoor(const Door& door) const {
    // نعطي الضلفتين إحداثيات محلية فيتحرك المعدن مع فتح الباب وإغلاقه.
    useTexture(serviceTexture);
    // عند الفتح الكامل تتحرك كل ضلفة 5.2 وحدات داخل جيبها.
    for (int side = -1; side <= 1; side += 2) {
        glPushMatrix();
        glTranslatef(side * leafOffset(door.opening), 0, door.z - 0.5f);
        drawLeaf();
        glPopMatrix();
    }
    glDisable(GL_TEXTURE_2D);

    // تبقى إشارة العبور مرتبطة بفتح الباب حتى أثناء الإنذار.
    beginEmission();
    for (int face = 0; face < 2; ++face) {
        glPushMatrix();
        glTranslatef(0, 0, face == 0 ? door.z : door.z - 1);
        glRotatef(180.0f * face, 0, 1, 0);

        // أخضر للعبور، برتقالي للحركة، أحمر للإغلاق.
        if (door.opening >= 1)
            glColor3f(0.13f, 1.0f, 0.45f);
        else if (door.opening > 0)
            glColor3f(1.0f, 0.56f, 0.06f);
        else
            glColor3f(1.0f, 0.12f, 0.08f);
        drawBox(-5.85f, -5.15f, 5.5f, 6.2f, 0.25f, 0.34f);
        drawBox(5.15f, 5.85f, 5.5f, 6.2f, 0.25f, 0.34f);

        // نضع المؤشر على الوجه المطل على الحجرة فقط.
        bool facesChamber = (&door == &outerDoor) ? face == 1 : face == 0;
        if (facesChamber) {
            glTranslatef(8.25f, 0, 0);
            drawPressureBar(pressureProgress);
        }
        glPopMatrix();
    }
    endEmission();
}

// قياسات الألواح تطابق الفتحات. الدوران حول Y يضع الزجاج على الجدار الجانبي.
void ControlRoom::drawGlass(const float view[]) const {
    struct Pane {
        float x, y, z, width, height, angle;
        bool round = false;
        bool radar = false; // نرتب الغطاء الأفقي مع النوافذ حسب عمق مركزه.
        float depth = 0;
    };
    float a = leafOffset(outerDoor.opening), b = leafOffset(innerDoor.opening);
    Pane panes[] = {
        // واجهة الغرفة وجانباها.
        { -17.5f, 7, 23.5f, 11, 8, 0 }, { 17.5f, 7, 23.5f, 11, 8, 0 },
        { -31.5f, 7, -12.5f, 7, 8, -90 }, { -31.5f, 7, 12.5f, 7, 8, -90 },
        { 31.5f, 7, -12, 8, 8, 90 }, { 31.5f, 7.5f, 0, 8, 7, 90 },
        { 31.5f, 7, 12, 8, 8, 90 },
        // نافذتا الحجرة الدائريتان.
        { -11.5f, 5.5f, 31.5f, 3.7f, 3.7f, -90, true },
        { 11.5f, 5.5f, 31.5f, 3.7f, 3.7f, 90, true },
        // أربع نوافذ تتبع حركة الضلف.
        { -a, 5.35f, outerDoor.z - 0.5f, 2.8f, 2, 0 },
        {  a, 5.35f, outerDoor.z - 0.5f, 2.8f, 2, 0 },
        { -b, 5.35f, innerDoor.z - 0.5f, 2.8f, 2, 0 },
        {  b, 5.35f, innerDoor.z - 0.5f, 2.8f, 2, 0 },
        { 0, radarTop, 0, 0, 0, 0, false, true }
    };
    for (Pane& p : panes)
        p.depth = depthAt(view, p.x, p.y, p.z);
    std::sort(std::begin(panes), std::end(panes),
        [](const Pane& p, const Pane& q) { return p.depth > q.depth; });

    for (const Pane& p : panes) {
        glPushMatrix();
        glTranslatef(p.x, p.y, p.z);
        if (p.radar) {
            radarCover(radarAngle, emergency);
        } else {
            glRotatef(p.angle, 0, 1, 0);
            drawPane(p.width, p.height, p.round);
        }
        glPopMatrix();
    }
}

// محور الصمام على الجدار الأيسر بجوار النافذة، بعيدا عن مسار الأبواب.
void ControlRoom::drawValve() const {
    glPushMatrix();
    glTranslatef(-11, 4.7f, 27.1f);
    glRotatef(90, 0, 1, 0);
    steel();
    drawBox(-0.75f, 0.75f, -0.75f, 0.75f, 0, 0.16f);
    drawBox(-0.23f, 0.23f, -0.23f, 0.23f, 0.16f, 0.55f);

    // ربط الزاوية بالمنسوب يعكس اتجاه الدوران عند التعبئة ويحفظ وضع التوقف.
    glTranslatef(0, 0, 0.55f);
    glRotatef(450.0f * (1 - waterLevel), 0, 0, 1);
    glColor3f(1, 0.13f, 0.06f);
    // نكرر مقطعا صغيرا لتشكيل الحلقة، ونضيف ذراعا كل ستين درجة.
    for (int i = 0; i < 36; ++i) {
        glPushMatrix();
        glRotatef(i * 10.0f, 0, 0, 1);
        drawBox(-0.115f, 0.115f, 1.05f, 1.27f, -0.1f, 0.1f);
        if (i % 6 == 0)
            drawBox(-0.075f, 0.075f, 0.1f, 1.06f, -0.06f, 0.06f);
        glPopMatrix();
    }
    // مقبض بلون مميز يسهل تتبع دورانه.
    trim();
    drawBox(-0.14f, 0.14f, 1, 1.30f, 0.1f, 0.43f);
    metal();
    drawBox(-0.2f, 0.2f, -0.2f, 0.2f, -0.1f, 0.15f);
    glPopMatrix();
}

// خلال المعادلة يكون اللاعب داخل الحجرة والبابان مغلقين، والزجاج خلف الماء.
void ControlRoom::drawWater(const float view[]) const {
    if (phase != Phase::Equalizing || waterLevel <= 0 || waterLevel >= 1)
        return;

    float level = floorY + (11 - floorY) * waterLevel;
    float time = airlockDuration * pressureProgress;
    // نتدرج عند طرفي الحركة لتجنب ظهور الماء فجأة أو اختراق السقف والأرض.
    float fade = std::fmin(1.0f, 10.0f * std::fmin(waterLevel, 1 - waterLevel));
    drawWaterline(level, fade);

    // من تحت الماء نرى السطح وراء الفقاعات، ومن فوقه نراه أمامها.
    bool submerged = cameraInModel(*player).y < level;
    if (submerged)
        drawSurface(level, time, fade);
    drawBubbles(view, level, time, fade);
    if (!submerged)
        drawSurface(level, time, fade);
}

// ينقل البرنامج الرئيسي الغرفة إلى موقعها العالمي قبل استدعاء هذا التابع.
void ControlRoom::draw() {
    // GL_LIGHTING_BIT يحفظ أيضا إعدادات GL_LIGHT1 والمواد وطريقة تتبّع اللون.
    // نستعيدها مع التفعيل واللون والعمق والمزج قبل رسم المناطق الأخرى.
    glPushAttrib(GL_CURRENT_BIT | GL_ENABLE_BIT | GL_LIGHTING_BIT |
                 GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_TEXTURE_BIT);
    glDisable(GL_TEXTURE_2D);
    // GL_MODULATE يحافظ على تأثير إضاءة الطوارئ فوق الخامة.
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);

    // نطرح مركز المسقط أولا ثم نكبّر كل أجزاء المحطة بما فيها الأبواب والزجاج والماء.
    // GL_NORMALIZE يعيد طول العموديات إلى الواحد كي لا يخف الضوء بعد التكبير.
    glPushMatrix();
    glScalef(stationScale, stationScale, stationScale);
    glTranslatef(-centerX, 0, -centerZ);
    glEnable(GL_NORMALIZE);
    applyStationLight();

    // نهمل الأوجه الخلفية حتى لا يظهر أسفل الأرضية عبر سطحها من بعيد.
    // لكل جدار وجه داخلي مستقل، فيبقى مرئيا من داخل الغرفة أيضا.
    glEnable(GL_CULL_FACE);

    // يمكن الرسم مباشرة إذا تعذر حجز قائمة العرض.
    if (structureList != 0) {
        glCallList(structureList);
        glCallList(structureList + (emergency ? 2 : 1));
    } else {
        drawStructure();
        drawInterior(emergency);
    }

    drawLamps();
    drawRoofMotion();
    drawInteriorMotion();
    drawDoor(outerDoor);
    drawDoor(innerDoor);
    drawValve();

    // نرسم الشفاف أخيرا دون إكساء، ونفحص العمق دون كتابة عمق الزجاج والماء.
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

    // نلغي التكبير المحلي ونعيد قناع العمق والمزج وبقية الحالات لمناطق الفريق.
    glPopMatrix();
    glPopAttrib();
}

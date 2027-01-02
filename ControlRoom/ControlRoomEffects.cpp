#include "ControlRoomEffects.h"
#include "ControlRoomCommon.h"
#include "ControlRoomDoors.h"
#include "ControlRoomInterior.h"
#include <algorithm>
#include <cmath>

namespace CREffects {
    using namespace CR;

    // نخزّن عمق الأسطح والفقاعات حتى يُرسم البعيد قبل القريب.
    struct Pane {
        float x, y, z, width, height, angle;
        bool round = false;
        bool radar = false;
        float depth = 0;
    };
    struct Bubble { float x, y, z, radius, depth; };
    static bool fartherPane(const Pane& first, const Pane& second) {
        return first.depth > second.depth;
    }
    static bool fartherBubble(const Bubble& first, const Bubble& second) {
        return first.depth > second.depth;
    }

    // حساب عمق النقطة بالنسبة للكاميرا لترتيب الشفافيات
    static float depthAt(const float view[], float x, float y, float z) {
        return -(view[2] * x + view[6] * y + view[10] * z + view[14]);
    }

    void applyStationLight(bool emergency, float roomTime) {
        const GLfloat position[] = { 0, 13.6f, 0, 1 };
        const GLfloat normalAmbient[] = { 0.025f, 0.09f, 0.12f, 1 };
        const GLfloat normalDiffuse[] = { 0.18f, 0.63f, 0.78f, 1 };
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
        glLightf(GL_LIGHT1, GL_CONSTANT_ATTENUATION, 1);
        glLightf(GL_LIGHT1, GL_LINEAR_ATTENUATION, 0.006f);
        glLightf(GL_LIGHT1, GL_QUADRATIC_ATTENUATION, 0.00016f);
    }

    void drawLamps(bool emergency, float roomTime) {
        beginEmission();
        if (!emergency) glColor3f(0.73f, 0.92f, 1);
        else if (std::fmod(roomTime, 1.0f) < 0.55f) glColor3f(1, 0.10f, 0.045f);
        else glColor3f(0.24f, 0.018f, 0.013f);

        for (int xIndex = 0; xIndex < 2; ++xIndex) {
            float x = ceilingRows[xIndex];
            for (int j = 0; j < 5; ++j) {
                float z = -19.3f + j * 8;
                drawBox(x - 0.39f, x + 0.39f, 14.56f, 14.67f, z, z + 6.6f);
            }
        }

        if (!emergency) glColor3f(0.47f, 0.89f, 0.96f);
        else if (std::fmod(roomTime, 0.5f) < 0.22f) glColor3f(1, 0.12f, 0.025f);
        else glColor3f(0.23f, 0.012f, 0.005f);

        for (int pIndex = 0; pIndex < 4; ++pIndex) {
            const Lamp& p = frontLamps[pIndex];
            drawBox(p.x - 1.34f, p.x + 1.34f, p.y - 0.19f, p.y + 0.19f, p.z + 0.48f, p.z + 0.56f);
        }

        if (!emergency) {
            float pulse = 0.5f + 0.5f * std::cos(pi * roomTime);
            float brightness = 0.22f + 0.78f * pulse * pulse * pulse;
            glColor3f(0.52f * brightness, 0.94f * brightness, brightness);
        }
        drawBox(-0.4f, 0.4f, 17.15f, 18, 17.6f, 18.4f);
        endEmission();
    }

    static void drawPane(float width, float height, bool round) {
        float w = width * 0.5f, h = height * 0.5f;
        if (round) {
            glBegin(GL_TRIANGLE_FAN);
            glColor4f(0.13f, 0.63f, 0.80f, 0.18f);
            glVertex2f(0, 0);
            glColor4f(0.38f, 0.87f, 0.96f, 0.46f);
            for (int i = 0; i <= 32; ++i) {
                float a = i * 6.2831853f / 32;
                glVertex2f(w * std::cos(a), h * std::sin(a));
            }
            glEnd();
        }
        else {
            glBegin(GL_QUADS);
            glColor4f(0.06f, 0.51f, 0.72f, 0.38f);
            glVertex2f(-w, -h);
            glVertex2f(w, -h);
            glColor4f(0.32f, 0.85f, 0.95f, 0.21f);
            glVertex2f(w, h);
            glVertex2f(-w, h);
            glEnd();
        }

        float span = round ? 0.65f : 0.94f;
        glBegin(GL_QUADS);
        for (int i = 0; i < 2; ++i) {
            float x = (-0.68f + 0.22f * i) * w;
            float size = (i == 0 ? 0.15f : 0.045f) * w;
            glColor4f(0.75f, 0.97f, 1, 0.035f);
            glVertex2f(x, -h * span);
            glVertex2f(x + size, -h * span);
            glColor4f(0.75f, 0.97f, 1, 0.23f);
            glVertex2f(x + size + 0.65f * w, h * span);
            glVertex2f(x + 0.65f * w, h * span);
        }
        glEnd();
    }

    void drawGlass(const float view[], float outerDoorZ, float innerDoorZ,
        float outerOpen, float innerOpen, float radarAngle, bool emergency) {
        float a = CRDoors::leafOffset(outerOpen);
        float b = CRDoors::leafOffset(innerOpen);
        Pane panes[] = {
            { -17.5f, 7, 23.5f, 11, 8, 0 },{ 17.5f, 7, 23.5f, 11, 8, 0 },
            { -31.5f, 7, -12.5f, 7, 8, -90 },{ -31.5f, 7, 12.5f, 7, 8, -90 },
            { 31.5f, 7, -12, 8, 8, 90 },{ 31.5f, 7.5f, 0, 8, 7, 90 },
            { 31.5f, 7, 12, 8, 8, 90 },
            { -11.5f, 5.5f, 31.5f, 3.7f, 3.7f, -90, true },
            { 11.5f, 5.5f, 31.5f, 3.7f, 3.7f, 90, true },
            { -a, 5.35f, outerDoorZ - 0.5f, 2.8f, 2, 0 },
            { a, 5.35f, outerDoorZ - 0.5f, 2.8f, 2, 0 },
            { -b, 5.35f, innerDoorZ - 0.5f, 2.8f, 2, 0 },
            { b, 5.35f, innerDoorZ - 0.5f, 2.8f, 2, 0 },
            { 0, CRInterior::radarTop, 0, 0, 0, 0, false, true }
        };
        for (int pIndex = 0; pIndex < 14; ++pIndex) {
            Pane& p = panes[pIndex];
            p.depth = depthAt(view, p.x, p.y, p.z);
        }
        // نُبقي خوارزمية الفرز نفسها حتى لا يتغيّر ترتيب الطبقات المتساوية في العمق.
        std::sort(panes, panes + 14, fartherPane);

        for (int pIndex = 0; pIndex < 14; ++pIndex) {
            const Pane& p = panes[pIndex];
            glPushMatrix();
            glTranslatef(p.x, p.y, p.z);
            if (p.radar) {
                CRInterior::drawRadarCover(radarAngle, emergency);
            }
            else {
                glRotatef(p.angle, 0, 1, 0);
                drawPane(p.width, p.height, p.round);
            }
            glPopMatrix();
        }
    }

    static const float waterX = 10.97f, waterBack = 24.04f, waterFront = 38.96f;

    static void drawSurface(float level, float time, float fade) {
        for (int row = 0; row < 30; ++row) {
            glBegin(GL_QUAD_STRIP);
            for (int col = 0; col <= 44; ++col) {
                for (int edge = 0; edge <= 1; ++edge) {
                    float x = waterX * (col - 22) / 22;
                    float z = waterBack + (waterFront - waterBack) * (row + edge) / 30;
                    float wave = 0.5f * (std::sin(2 * x + z + time * 7) +
                        std::cos(x - 3 * z + time * 5));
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

    static void drawWaterline(float level, float fade) {
        const PointXZ edges[] = {
            { -waterX, waterBack },{ waterX, waterBack },
            { waterX, waterFront },{ -waterX, waterFront }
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

    static void drawBubbles(const float view[], float level, float time, float fade) {
        Bubble bubbles[72];
        int count = 0;
        for (int i = 0; i < 72; ++i) {
            float y = floorY + std::fmod(i * 3.73f + time * (2.1f + (i % 5) * 0.45f), 11.0f);
            float r = 0.055f + (i % 6) * 0.021f;
            if (y - r <= floorY || y + r + 0.10f >= level) continue;
            float x = (i % 9 - 4) * 2.26f + 0.46f * std::sin(i + time * 3);
            float z = 25.2f + ((i * 13) % 17) * 0.78f + 0.25f * std::cos(i + time * 2);
            float depth = depthAt(view, x, y, z);
            if (depth > 0.4f) bubbles[count++] = { x, y, z, r, depth };
        }
        std::sort(bubbles, bubbles + count, fartherBubble);

        GLUquadric* sphere = gluNewQuadric();
        if (!sphere) return;
        glEnable(GL_CULL_FACE);
        for (int i = 0; i < count; ++i) {
            const Bubble& b = bubbles[i];
            glPushMatrix();
            glTranslatef(b.x, b.y, b.z);
            glColor4f(0.55f, 0.92f, 1, 0.40f * fade);
            gluSphere(sphere, b.radius, 10, 7);
            glTranslatef(-b.radius * 0.33f, b.radius * 0.54f, 0);
            glColor4f(0.93f, 1, 1, 0.88f * fade);
            gluSphere(sphere, b.radius * 0.28f, 6, 4);
            glPopMatrix();
        }
        glDisable(GL_CULL_FACE);
        gluDeleteQuadric(sphere);
    }

    void drawWater(const float view[], const Camera* player, bool equalizing,
        float waterLevel, float pressureProgress) {
        if (!equalizing || waterLevel <= 0 || waterLevel >= 1)
            return;

        float level = floorY + (11 - floorY) * waterLevel;
        float time = airlockDuration * pressureProgress;
        float fade = std::fmin(1.0f, 10.0f * std::fmin(waterLevel, 1 - waterLevel));
        drawWaterline(level, fade);

        bool submerged = cameraInModel(*player).y < level;
        if (submerged) drawSurface(level, time, fade);
        drawBubbles(view, level, time, fade);
        if (!submerged) drawSurface(level, time, fade);
    }
}

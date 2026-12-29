#include "ControlRoomInterior.h"
#include "ControlRoomCommon.h"
#include "ControlRoomTextures.h"
#include <cmath>

namespace CRInterior {
    using namespace CR;
    using namespace CRTextures;

    const float pilotX[3] = { -8.4f, 0, 8.4f };
    static void graphite() { glColor3f(0.10f, 0.18f, 0.23f); }

    // لوحة ألوان الشاشات (تتبدل تلقائياً للأحمر عند الطوارئ)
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
        void warning(float time) const {
            if (std::fmod(time, 0.5f) < 0.22f) signal();
            else background();
        }
    };

    static void rect(float x1, float y1, float x2, float y2, float z) {
        glBegin(GL_QUADS);
        glVertex3f(x1, y1, z); glVertex3f(x2, y1, z);
        glVertex3f(x2, y2, z); glVertex3f(x1, y2, z);
        glEnd();
    }

    static void ring(float x, float y, float inner, float outer, float z) {
        glBegin(GL_QUAD_STRIP);
        for (int i = 0; i <= 80; ++i) {
            float angle = 2 * pi * i / 80;
            float c = std::cos(angle), s = std::sin(angle);
            glVertex3f(x + inner * c, y + inner * s, z);
            glVertex3f(x + outer * c, y + outer * s, z);
        }
        glEnd();
    }

    // رسم النصوص الرقمية الصغيرة على الشاشات
    static void label(const char* text, float x, float y, float size, float z) {
        static const unsigned char glyphs[][5] = {
            { 62,9,9,9,62 },{ 127,73,73,73,54 },{ 62,65,65,65,34 },
            { 127,65,65,34,28 },{ 127,73,73,73,65 },{ 127,9,9,9,1 },
            { 62,65,73,73,122 },{ 127,8,8,8,127 },{ 65,65,127,65,65 },
            { 32,64,65,63,1 },{ 127,8,20,34,65 },{ 127,64,64,64,64 },
            { 127,2,12,2,127 },{ 127,4,8,16,127 },{ 62,65,65,65,62 },
            { 127,9,9,9,6 },{ 62,65,81,33,94 },{ 127,9,25,41,70 },
            { 70,73,73,73,49 },{ 1,1,127,1,1 },{ 63,64,64,64,63 },
            { 31,32,64,32,31 },{ 63,64,56,64,63 },{ 99,20,8,20,99 },
            { 3,4,120,4,3 },{ 97,81,73,69,67 },
            { 62,81,73,69,62 },{ 0,66,127,64,0 },{ 66,97,81,73,70 },
            { 33,65,69,75,49 },{ 24,20,18,127,16 },{ 39,69,69,69,57 },
            { 60,74,73,73,48 },{ 1,113,9,5,3 },{ 54,73,73,73,54 },
            { 6,73,73,41,30 },{ 0,0,96,0,0 },{ 99,19,8,100,99 }
        };
        glBegin(GL_QUADS);
        for (; *text; ++text, x += 6 * size) {
            int id = -1;
            if (*text >= 'A' && *text <= 'Z') id = *text - 'A';
            if (*text >= '0' && *text <= '9') id = 26 + *text - '0';
            if (*text == '.') id = 36;
            if (*text == '%') id = 37;
            if (id < 0) continue;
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

    static void plotGrid(const PanelColors& colors) {
        colors.dim();
        glBegin(GL_LINES);
        for (int i = -5; i <= 5; ++i) {
            glVertex3f(i * 0.68f, -2.35f, 0.012f);
            glVertex3f(i * 0.68f, 1.65f, 0.012f);
        }
        for (int i = 0; i <= 6; ++i) {
            glVertex3f(-3.4f, -2.35f + i * 0.666f, 0.012f);
            glVertex3f(3.4f, -2.35f + i * 0.666f, 0.012f);
        }
        glEnd();
    }

    static void siteMap(const PanelColors& colors) {
        const PointXZ sites[] = { { -130,-110 },{ 120,-110 },{ -130,120 },{ 132,120 } };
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

    static void screenPosition(int i) {
        glTranslatef((i - 2) * 9.0f, 9.35f, panelZ);
    }

    static void wallScreen(int i, const PanelColors& colors) {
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

    static void wave(float phase) {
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

    static void supplyBar(float y, float value, const PanelColors& colors) {
        int lit = int(value * 20);
        for (int i = 0; i < 20; ++i) {
            if (i == lit) colors.dim();
            float x = -3.26f + 0.33f * i;
            rect(x, y, x + 0.255f, y + 0.51f, 0.04f);
        }
    }

    static void terminalPosition() {
        glTranslatef(0, 0.21f, -0.94f);
        glRotatef(-16, 1, 0, 0);
    }

    static void smallDialPosition() {
        glTranslatef(-2.58f, 0.46f, -0.86f);
        glRotatef(-46, 1, 0, 0);
        glScalef(0.42f, 0.42f, 0.42f);
    }

    static void terminal(int id, const PanelColors& colors) {
        graphite();
        drawBox(-1.83f, 1.83f, 0, 1.78f, -0.22f, 0);
        beginEmission();
        colors.background(); rect(-1.68f, 0.14f, 1.68f, 1.64f, 0.018f);
        const char* names[] = { "NAV", "SONAR", "COMMS", "STATION A", "STATION B" };
        if (id % 2) colors.signal(); else colors.primary();
        label(names[id], -1.48f, 1.13f, 0.051f, 0.034f);
        endEmission();
    }

    static void terminalSignal(int id, float cycle, const PanelColors& colors) {
        for (int i = 0; i < 12; ++i) {
            float x = -1.47f + i * 0.25f;
            float h = 0.45f + 0.21f * std::sin(4 * cycle - i * 0.68f + id)
                + 0.10f * std::cos(7 * cycle + i * 1.15f - id);
            if (h > 0.64f) colors.signal(); else colors.primary();
            rect(x, 0.29f, x + 0.16f, 0.29f + h, 0.035f);
        }
    }

    static void dialFace(const PanelColors& colors) {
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

    static void needle(float angle, const PanelColors& colors) {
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

    static void deskKit(GLUquadric* q, int id, const PanelColors& colors) {
        steel();
        drawBox(-0.56f, 0.56f, 0, 0.32f, -1.32f, -0.86f);
        glPushMatrix();
        terminalPosition();
        terminal(id, colors);
        glPopMatrix();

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

    static void deskMotion(int id, float time, float cycle, const PanelColors& colors) {
        glPushMatrix();
        terminalPosition();
        terminalSignal(id, cycle, colors);
        glPopMatrix();

        glPushMatrix();
        smallDialPosition();
        needle(30.0f - 19 * id + 8.0f * std::sin(2 * cycle + id), colors);
        glPopMatrix();

        for (int i = 0; i < 6; ++i) {
            float x = -3.12f + (i % 3) * 0.39f, z = 0.47f + (i / 3) * 0.51f;
            if (colors.alarm) colors.warning(time);
            else if ((int(time * 3) + id) % 6 == i) colors.accent();
            else if (i % 2) colors.primary();
            else colors.signal();
            drawBox(x, x + 0.29f, 0, 0.12f, z, z + 0.36f);
        }

        for (int i = 0; i < 6; ++i) {
            float x = 2.19f + (i % 2) * 0.47f, z = -1.29f + (i / 2) * 0.31f;
            if (colors.alarm) colors.warning(time);
            else if ((int(time * 4) + i + id) % 4 == 0) graphite();
            else if (i == 2) colors.accent(); else colors.signal();
            drawBox(x, x + 0.34f, 0.11f, 0.15f, z, z + 0.20f);
        }
    }

    static void chair(GLUquadric* q) {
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

    static void deskPosition(int i) {
        if (i < 3) {
            glTranslatef(pilotX[i], 2.75f, -15.6f);
        }
        else {
            glTranslatef(i == 3 ? -stationX : stationX, 2.75f, stationZ);
            glRotatef(180, 0, 1, 0);
        }
    }

    static void commandDesk(GLUquadric* q, const PanelColors& colors) {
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

    static void sideStation(GLUquadric* q, int id, const PanelColors& colors) {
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

    static void rackPosition(int index) {
        glTranslatef(-26.65f, 0, (index - 1) * rackSpacing);
        glRotatef(90, 0, 1, 0);
    }

    static void serverRack(GLUquadric* q, int index, const PanelColors& colors) {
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

        for (int k = 0; k < 2; ++k) {
            float x = k ? 0.63f : -0.63f;
            if (k) trim(); else steel();
            tube(q, 'Y', x, 11.75f, -1.15f, 0.12f, 1.07f);
            joint(q, x, 12.82f, -1.15f, 0.12f);
            tube(q, 'Z', x, 12.82f, -3.72f, 0.12f, 2.57f);
        }
        glPopMatrix();
    }

    static void rackLights(int index, float time, const PanelColors& colors) {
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

    static void meterPosition(int i) {
        glTranslatef(28.48f, i % 2 == 0 ? 9.43f : 5.94f, i < 2 ? -6.0f : 6.0f);
        glRotatef(-90, 0, 1, 0);
    }

    static void instrumentPanel(GLUquadric* q, const PanelColors& colors) {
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

    static void radarPlane() {
        glTranslatef(0, radarTop, 0);
        glRotatef(-90, 1, 0, 0);
    }

    static void radarTable(GLUquadric* q, const PanelColors& colors) {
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

    static void radarEchoes(float angle, const PanelColors& colors) {
        const PointXZ targets[] = { { 1.3f,-1.7f },{ 2.86f,0.69f },{ -2.36f,-1.96f },
                                    { -0.68f,0.57f },{ -1.32f,2.52f },{ 0.52f,-1.14f } };
        glPushMatrix();
        radarPlane();
        for (PointXZ p : targets) {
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

    void drawRadarCover(float angle, bool alarm) {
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
        glRotatef(-32, 0, 0, 1);
        glColor4f(0.80f, 1, 1, 0.14f);
        rect(2.48f, -1.79f, 2.66f, 1.79f, 0.125f);
        rect(2.78f, -1.45f, 2.84f, 1.45f, 0.125f);
        glPopMatrix();
    }

    static void cabinTrim(const PanelColors& colors) {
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

    void drawInterior(int brushedTex, bool alarm) {
        const PanelColors colors{ alarm };
        useTexture(brushedTex);
        cabinTrim(colors);
        for (int i = 0; i < 5; ++i) {
            glPushMatrix();
            screenPosition(i);
            wallScreen(i, colors);
            glPopMatrix();
        }
        GLUquadric* q = gluNewQuadric();
        if (!q) { glDisable(GL_TEXTURE_2D); return; }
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

    void drawInteriorMotion(bool emergency, float roomTime, float radarAngle,
        float outerOpen, float innerOpen, bool equalizing, bool entering) {
        const PanelColors colors{ emergency };
        beginEmission();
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

        for (int i = 0; i < 2; ++i) {
            float open = i == 0 ? outerOpen : innerOpen;
            if (open == 1) colors.signal(); else if (open > 0) colors.accent(); else colors.primary();
            label(open == 1 ? "OPEN" : (open > 0 ? "MOVE" : "SHUT"),
                1.03f, 0.91f - i * 0.98f, 0.079f, 0.035f);
        }
        if (equalizing) {
            colors.accent(); label(entering ? "DRAIN" : "FILL", 1.03f, -1.05f, 0.07f, 0.035f);
        }
        else {
            colors.primary(); label("IDLE", 1.03f, -1.05f, 0.079f, 0.035f);
        }
        colors.signal(); label("SCAN", 1.03f, -2.03f, 0.079f, 0.035f);
        glPopMatrix();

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
}
#include "AbyssCanyon.h"
#include "Terrain.h"

namespace EnvAbyssCanyon {

    void draw() {
        glBegin(GL_QUADS);
        // 1. الجدار العمودي القريب عند X = 220 (يتبع ارتفاع المنخفض عند منطقة جواد)
        float step = 10.0f;
        for (float z = -1200.0f; z < 1200.0f; z += step) {
            float topY = EnvTerrain::getGroundHeight(219.0f, z);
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

}
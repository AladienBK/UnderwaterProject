#include "ZoneBorders.h"

namespace EnvZoneBorders {

    void draw() {
        glDisable(GL_LIGHTING);
        glLineWidth(3.0f);
        glColor3f(1.0f, 0.85f, 0.15f); // أصفر موحد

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

}
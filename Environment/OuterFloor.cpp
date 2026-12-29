#include "OuterFloor.h"

namespace EnvOuterFloor {

    void draw() {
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

}
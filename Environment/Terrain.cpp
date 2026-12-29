#include "Terrain.h"

namespace EnvTerrain {

    // حساب ارتفاع الأرض مع منخفض جواد المستطيل والجرف السحيق
    float getGroundHeight(float x, float z) {
        // 1. الجرف السحيق (الخندق العمودي) على الجهة اليمنى: من X = 220 إلى X = 310
        if (x > 220.0f && x < 310.0f) {
            return -120.0f;
        }

        // 2. منخفض منطقة جواد (حطام السفينة) أسفل اليمين:
        float innerMinX = 50.0f, innerMaxX = 220.0f;
        float innerMinZ = 45.0f, innerMaxZ = 195.0f;
        float slope = 40.0f; // عرض الميلان الجانبي المريح للمشي

        if (x >= innerMinX && x <= innerMaxX && z >= innerMinZ && z <= innerMaxZ) {
            return -28.0f; // قاع مسطح 100% ليتمكن جواد من البناء عليه بثبات
        }

        // حساب الميلان الجانبي من اليسار والأعلى والأسفل (اليمين مفتوح على الجرف)
        if (x > innerMinX - slope && x <= innerMaxX &&
            z > innerMinZ - slope && z < innerMaxZ + slope) {

            float dx = 0.0f;
            if (x < innerMinX) dx = innerMinX - x;

            float dz = 0.0f;
            if (z < innerMinZ) dz = innerMinZ - z;
            else if (z > innerMaxZ) dz = z - innerMaxZ;

            float d = (dx > dz) ? dx : dz;
            float ratio = 1.0f - (d / slope);
            if (ratio < 0.0f) ratio = 0.0f;
            return -28.0f * ratio;
        }

        // 3. باقي العالم مستوٍ تماماً عند Y = 0
        return 0.0f;
    }

    // رسم أرضية اللعب الأساسية مع تطبيق خامة الرمل وتغميق المنخفض
    void drawSeaFloorGrid(TextureManager* texMgr) {
        if (texMgr != NULL && texMgr->sandTex != -1) {
            glEnable(GL_TEXTURE_2D);
            glBindTexture(GL_TEXTURE_2D, texMgr->sandTex);
        }

        float step = 10.0f;
        for (float x = -300.0f; x < 220.0f; x += step) {
            glBegin(GL_QUAD_STRIP);
            for (float z = -300.0f; z <= 300.0f; z += step) {
                float y1 = getGroundHeight(x, z);
                float y2 = getGroundHeight(x + step, z);

                // تغميق خفيف ومريح في المنخفض بدون إزعاج
                float shade1 = 1.0f + (y1 / 90.0f);
                if (shade1 < 0.65f) shade1 = 0.65f;
                float shade2 = 1.0f + (y2 / 90.0f);
                if (shade2 < 0.65f) shade2 = 0.65f;

                glNormal3f(0.0f, 1.0f, 0.0f);
                glColor3f(0.16f * shade1, 0.28f * shade1, 0.34f * shade1);
                glTexCoord2f(x / 30.0f, z / 30.0f);
                glVertex3f(x, y1, z);

                glColor3f(0.16f * shade2, 0.28f * shade2, 0.34f * shade2);
                glTexCoord2f((x + step) / 30.0f, z / 30.0f);
                glVertex3f(x + step, y2, z);
            }
            glEnd();
        }

        glDisable(GL_TEXTURE_2D);
    }

}
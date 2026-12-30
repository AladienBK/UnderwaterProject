#pragma once
#include <windows.h>
#include <gl/gl.h>
#include <gl/glu.h>
#include "LaunchPlatformCommon.h"

// دوال رسم الصاروخ، الأجزاء المتحركة، اللهب، الفقاعات، والأجزاء الشفافة
namespace LPRocket {
    void drawAnimatedTowerParts(GLUquadric* quadric, float radarAngle, float beaconAngle,
        float clampArmAngle, bool rocketLaunched, bool rocketFinished);

    void drawRocket(GLUquadric* quadric, int texRocket, float rocketX, float rocketY,
        float rocketTiltZ, bool rocketFinished);

    void drawTransparentParts(GLUquadric* quadric, float rocketX, float rocketY, float rocketTiltZ,
        float flamePulse, bool rocketLaunched, bool rocketFinished,
        const RocketParticle particles[], int maxParticles);
}
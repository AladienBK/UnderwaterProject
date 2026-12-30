#pragma once
#include <windows.h>
#include <gl/gl.h>
#include <gl/glu.h>
#include "../Core/Camera.h"
#include "LaunchPlatformCommon.h"

class LaunchPlatform {
private:
    static const float ROCKET_BASE_Y;
    static const float ROCKET_MAX_Y;
    static const float STRAIGHT_HEIGHT; // الارتفاع المستقيم قبل بدء مسار Sine Wave
    static const float SINE_AMP;
    static const float SINE_FREQ;

    GLUquadric* quadric;
    GLuint staticPartsList;

    int texMetal;
    int texHazard;
    int texRocket;
    int texCrate;

    bool rocketLaunched;
    bool rocketFinished;
    float rocketH;
    float rocketX;
    float rocketY;
    float rocketSpeed;
    float rocketTiltZ;

    float radarAngle;
    float beaconAngle;
    float clampArmAngle;
    float flamePulse;

    bool prevKeyL;
    bool prevKeyP;

    Camera* cameraRef;
    int rocketColliderId;

    static const int MAX_PARTICLES = 60;
    RocketParticle particles[MAX_PARTICLES];
    int spawnCounter;

    void buildStaticDisplayList();
    void updateSpotlight4();
    void spawnParticle();
    void updateParticles();
    int addLocalCollider(Camera& cam, float minX, float maxX,
        float minY, float maxY,
        float minZ, float maxZ, bool active = true);

public:
    LaunchPlatform();
    ~LaunchPlatform();

    void init();
    void update();
    void draw();
    void handleKey(bool keys[256]);
    void registerColliders(Camera& cam);

    // دالة لحساب ارتفاع سطح المنصة والمنحدر حتى يتمكن اللاعب من الصعود فوقها دون اختراق
    float getSurfaceHeight(float worldX, float worldZ, float fallbackGround) const;
};
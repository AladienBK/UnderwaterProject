#pragma once
#include <windows.h>
#include <gl/gl.h>
#include <gl/glu.h>

struct BioFish {
    float radiusX, radiusZ, heightY;
    float angle, speed, scale, tailPhase;
    float r, g, b;
    bool isFigureEight;
};

struct BioBubble {
    float baseX, baseZ, y, minY, maxY;
    float speed, radius, wobblePhase;
};

struct BioSeaweed {
    float x, z, height, width, phase;
    float r, g, b;
};

struct BioCoral {
    float x, z, scale, rotY;
    float r, g, b;
};

namespace BDCommon {
    extern const float PI;
    extern const float WORLD_OFFSET_X, WORLD_OFFSET_Y, WORLD_OFFSET_Z;
    extern const float DOME_RADIUS, BASE_HEIGHT;

    const int NUM_FISH = 12;
    const int NUM_BUBBLES = 120; // مخففة من 2000 إلى 120 لتحسين الأداء بشكل ضخم
    const int NUM_SEAWEED = 36;
    const int NUM_CORALS = 16;

    void drawBox(float w, float h, float d, bool useTex = false, float repX = 1.0f, float repY = 1.0f);
}
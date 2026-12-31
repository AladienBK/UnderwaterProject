#pragma once
#include <windows.h>
#include <gl/gl.h>
#include <gl/glu.h>
#include "Camera.h"
#include "TextureManager.h"

// حطام غواصة غارقة (منطقة جواد) - اسم الكلاس بقي Shipwreck حسب اتفاق الفريق
// إحداثيات محلية: القاع y=0 ، المقدمة باتجاه -X ، المؤخرة المكسورة +X ، الباب على جهة +Z
class Shipwreck {
public:
    Shipwreck();
    void init();
    void update();
    void draw();
    void handleKey(bool keys[256]);    // J الباب ، K ضوء الطوارئ
    void registerColliders(Camera& cam);

private:
    TextureManager textures;
    GLUquadric* quad;
    int rustTex, metalTex, deckTex, woodTex;
    GLuint staticList;

    bool doorOpen, lightOn, prevJ, prevK, registered;
    float doorSlide, gearAngle, time;
    int frameCounter, doorCollider;

    // أدوات رسم
    void useTexture(int tex, float r, float g, float b);
    void box(float x0, float x1, float y0, float y1, float z0, float z1);
    void beam(float x0, float y0, float z0, float x1, float y1, float z1, float r0, float r1);
    void rope(float x0, float y0, float z0, float x1, float y1, float z1, float sag);
    void torus(float R, float r);

    // الغواصة
    void hullPoint(float x, float a, float off, float* p);
    bool isHole(float x, float a);
    void drawHull();
    void drawTower();
    void drawStern();
    void drawInterior();
    void drawSeabed();

    // المتحرك
    void drawDoor();
    void drawMachines();
    void drawLife();        // أسماك وفقاعات وأعشاب
    void drawLamp();
    void drawGlass();
    void drawSunRays();

    void add(Camera& cam, float x0, float x1, float y0, float y1, float z0, float z1);
};
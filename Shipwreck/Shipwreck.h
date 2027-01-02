#pragma once
#include <windows.h>
#include <gl/gl.h>
#include <gl/glu.h>
#include "../Core/Camera.h"
#include "../Core/TextureManager.h"

class Shipwreck {
public:
    Shipwreck();
    ~Shipwreck();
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

    void add(Camera& cam, float x0, float x1, float y0, float y1, float z0, float z1);
};
#include "Shipwreck.h"
#include "ShipwreckCommon.h"
#include "ShipwreckHull.h"
#include "ShipwreckScene.h"

using namespace SWCommon;

extern Camera camera;

#ifndef GL_REPEAT
#define GL_REPEAT 0x2901
#endif

static float worldX(float x) { return ORIGIN_X + (x - CENTER_X) * SCALE; }
static float worldY(float y) { return ORIGIN_Y + y * SCALE; }
static float worldZ(float z) { return ORIGIN_Z + (z - CENTER_Z) * SCALE; }

Shipwreck::Shipwreck() {
    quad = NULL;
    rustTex = metalTex = deckTex = woodTex = -1;
    staticList = 0;
    doorOpen = false;
    lightOn = true;
    prevJ = prevK = registered = false;
    doorSlide = gearAngle = time = 0.0f;
    frameCounter = 0;
    doorCollider = -1;
}

Shipwreck::~Shipwreck() {
    if (quad != NULL) { gluDeleteQuadric(quad); quad = NULL; }
    if (staticList != 0) { glDeleteLists(staticList, 1); staticList = 0; }
}

void Shipwreck::init() {
    quad = gluNewQuadric();
    gluQuadricNormals(quad, GLU_SMOOTH);
    gluQuadricTexture(quad, GL_TRUE);

    int* ids[] = { &rustTex, &metalTex, &deckTex, &woodTex };
    const char* files[] = {
        "assets/Shipwreck/ship_rust.bmp",
        "assets/Shipwreck/ship_metal.bmp",
        "assets/Shipwreck/ship_deck.bmp",
        "assets/Shipwreck/ship_wood.bmp"
    };
    for (int i = 0; i < 4; i++) {
        *ids[i] = textures.loadBMP(files[i]);
        if (*ids[i] != -1) {
            glBindTexture(GL_TEXTURE_2D, *ids[i]);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

            GLint w = 0, h = 0;
            glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_WIDTH, &w);
            glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_HEIGHT, &h);
            if (w > 0 && h > 0) {
                unsigned char* pixels = new unsigned char[w * h * 4];
                glGetTexImage(GL_TEXTURE_2D, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
                gluBuild2DMipmaps(GL_TEXTURE_2D, GL_RGB, w, h, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
                delete[] pixels;
            }
        }
    }

    staticList = glGenLists(1);
    glNewList(staticList, GL_COMPILE);
    SWHull::drawHull(quad, rustTex, metalTex);
    SWHull::drawTower(quad, rustTex, metalTex);
    SWHull::drawStern(quad, rustTex);
    SWHull::drawInterior(quad, rustTex, metalTex, deckTex, woodTex);
    glEndList();

    registerColliders(camera);
}

void Shipwreck::update() {
    time += 0.016f;
    frameCounter = (frameCounter + 1) % 60;

    if (doorOpen && doorSlide < 12.0f) doorSlide += 0.12f;
    if (!doorOpen && doorSlide > 0.0f) doorSlide -= 0.12f;

    if (doorCollider != -1) {
        float lx = (camera.getX() - ORIGIN_X) / SCALE + CENTER_X;
        float lz = (camera.getZ() - ORIGIN_Z) / SCALE + CENTER_Z;
        bool inDoorway = lx > -7.5f && lx < 7.5f && lz > 7.8f && lz < 13.8f;
        if (doorSlide > 9.0f)  camera.setColliderActive(doorCollider, false);
        else if (!inDoorway)   camera.setColliderActive(doorCollider, true);
    }
}

void Shipwreck::handleKey(bool keys[256]) {
    if (keys['J'] && !prevJ) doorOpen = !doorOpen;
    if (keys['K'] && !prevK) lightOn = !lightOn;
    prevJ = keys['J'];
    prevK = keys['K'];
}

void Shipwreck::draw() {
    glPushAttrib(GL_ENABLE_BIT | GL_LIGHTING_BIT | GL_CURRENT_BIT | GL_DEPTH_BUFFER_BIT | GL_TEXTURE_BIT);
    glPushMatrix();

    if (!glIsEnabled(GL_LIGHTING)) {
        GLfloat ambient[] = { 0.55f, 0.65f, 0.75f, 1.0f };
        glLightModelfv(GL_LIGHT_MODEL_AMBIENT, ambient);
        glEnable(GL_LIGHTING);
    }
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
    glEnable(GL_NORMALIZE);
    glDisable(GL_CULL_FACE);

    if (!glIsEnabled(GL_FOG)) {
        GLfloat water[4];
        glGetFloatv(GL_COLOR_CLEAR_VALUE, water);
        glFogi(GL_FOG_MODE, GL_LINEAR);
        glFogfv(GL_FOG_COLOR, water);
        glFogf(GL_FOG_START, 50.0f);
        glFogf(GL_FOG_END, 330.0f);
        glEnable(GL_FOG);
    }

    glScalef(SCALE, SCALE, SCALE);
    glTranslatef(-CENTER_X, 0, -CENTER_Z);

    SWScene::drawSeabed(quad, rustTex, metalTex, woodTex);
    SWScene::drawLife(quad, time);

    glTranslatef(0, LIFT, 0);
    glRotatef(TILT, 1, 0, 0);

    SWScene::drawLamp(quad, lightOn, frameCounter, time);
    glCallList(staticList);
    SWScene::drawDoor(quad, rustTex, metalTex, doorSlide);
    SWScene::drawMachines(quad, rustTex, metalTex, gearAngle, time);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    SWScene::drawGlass(quad);

    glPopMatrix();
    glPopAttrib();
}

void Shipwreck::add(Camera& cam, float x0, float x1, float y0, float y1, float z0, float z1) {
    cam.addCollider(worldX(x0), worldX(x1), worldY(y0), worldY(y1), worldZ(z0), worldZ(z1));
}

void Shipwreck::registerColliders(Camera& cam) {
    if (registered) return;
    registered = true;

    add(cam, -46, -42, 0, 19, -7, 7);
    add(cam, -42, -37, 0, 19, -9.5f, 9.5f);
    add(cam, -37, -32, 0, 19, -11, 11);

    add(cam, -32, 27, 0, 19, -11.5f, -9.6f);
    add(cam, -32, -6, 0, 19, 9.6f, 11.5f);
    add(cam, 6, 27, 0, 19, 9.6f, 11.5f);
    add(cam, -6, 6, 9.5f, 19, 9.6f, 11.5f);

    add(cam, -32, -3.5f, 14.5f, 19, -11.5f, 11.5f);
    add(cam, 3.5f, 27, 14.5f, 19, -11.5f, 11.5f);
    add(cam, -3.5f, 3.5f, 14.5f, 19, -11.5f, -3.5f);
    add(cam, -3.5f, 3.5f, 14.5f, 19, 3.5f, 11.5f);
    add(cam, -3.5f, 3.5f, 14.5f, 19, -3.5f, 3.5f);

    add(cam, 23, 30, 0, 19, -11.5f, 11.5f);

    float walls[] = { -16, 10 };
    for (int k = 0; k < 2; k++) {
        add(cam, walls[k] - 0.4f, walls[k] + 0.4f, 0, 19, -10, -5);
        add(cam, walls[k] - 0.4f, walls[k] + 0.4f, 0, 19, 5, 10);
    }
    add(cam, -32, -20, 0, 7, -9.6f, -7);
    add(cam, -27, -23, 0, 6, 6, 9.6f);
    add(cam, -9, 7, 0, 8, -9.6f, -8);
    add(cam, -7.2f, -6.8f, 0, 19, -2.7f, -2.3f);
    add(cam, 13, 21, 0, 8, -9.6f, -6);

    add(cam, 37, 43, 0, 19, -14, 2);
    add(cam, 43, 49, 0, 16, -15, 0);
    add(cam, 49, 58, 0, 14, -16, -2);

    doorCollider = cam.addCollider(worldX(-6), worldX(6), worldY(0), worldY(9.5f),
        worldZ(9.6f), worldZ(12.0f), true);
}
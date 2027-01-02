#pragma once
#include <windows.h>
#include <gl/gl.h>
#include <gl/glu.h>
#include "../Core/Camera.h"
#include "BioDomeCommon.h"

class BioDome {
private:
    BioFish fishes[BDCommon::NUM_FISH];
    BioBubble bubbles[BDCommon::NUM_BUBBLES];
    BioSeaweed seaweeds[BDCommon::NUM_SEAWEED];
    BioCoral corals[BDCommon::NUM_CORALS];

    GLuint texFloor, texMetal, texScreen;
    GLuint staticDomeList, glassDomeList;
    GLUquadric* quadric;

    float animTime;
    bool doorOpen;
    float doorProgress;
    bool internalLightOn;

    bool prevKeyB, prevKeyN;

    Camera* camPtr;
    int doorColliderID;
    bool doorColliderActive;

    int addLocalCollider(Camera& cam, float minX, float maxX,
        float minY, float maxY, float minZ, float maxZ, bool active = true);
    void initMarineLife();
    void buildDisplayLists();
    void applyInternalLight();

public:
    BioDome();
    ~BioDome();

    void init();
    void update();
    void draw();
    void handleKey(bool keys[256]);
    void registerColliders(Camera& cam);
};
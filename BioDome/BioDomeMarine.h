#pragma once
#include "BioDomeCommon.h"

namespace BDMarine {
    void drawCeilingLamp(GLUquadric* quadric, bool internalLightOn);
    void drawCorals(GLUquadric* quadric, const BioCoral corals[], int count, float animTime);
    void drawSeaweeds(const BioSeaweed seaweeds[], int count, float animTime);
    void drawSingleFish(GLUquadric* quadric, const BioFish& f, float animTime);
    void drawAllFish(GLUquadric* quadric, const BioFish fishes[], int count, float animTime);
    void drawBubbles(GLUquadric* quadric, const BioBubble bubbles[], int count, float animTime);
    void drawSpecimenJarsGlass(GLUquadric* quadric);
    void drawCentralTankGlass(GLUquadric* quadric);
    void drawSlidingDoorGlass(float doorProgress);
    void drawGlassDome();
}
#include <GL/gl.h>
#include <GL/glut.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <iostream>
using namespace std;

// Animation speed multiplier
float animationSpeed = 1.0f;
const float minAnimationSpeed = 0.25f;
const float maxAnimationSpeed = 4.0f;
const float animationSpeedStep = 0.25f;

const float PI = 3.14159265f;
const float degreesToRadians = PI / 180.0f;

// SCENE MANAGER
// 0=Mansion  1=Drive(toRest/Office)  2=Restaurant  3=Drive(fromRest)
// 4=Office   5=Drive(fromOffice)

int currentScene = 0;

// Shared environment
bool isNight = false;
float dayNightBlend = 0.0f;
int seasonState = 0; // 0=Clear 1=Summer 2=Rainy 3=Spring
float lightningBrightness = 0.0f;
float birdFlapTimer = 0.0f;

float cloud1X = -100.0f, cloud2X = 300.0f, cloud3X = 800.0f;

// SCENE 0 — MANSION
float sedanX = -150.0f, busX = 1100.0f;
bool gateIsOpen = false;
float gateSlideOffset = 0.0f;
bool mansionDoorIsOpen = false;
float mansionDoorOffset = 0.0f;
int vipArrivalStep = 0;
float vipCarX = -150.0f, vipCarY = 30.0f;
int vipCarDirection = 0;
float figureX = 500.0f, figureY = 220.0f;
bool isVipVisible = false;

#define maxBirds 7
struct Bird
{
    float x, y, speed, scale, flapOffset;
} birds[maxBirds];

#define maxRainDrops 300
struct RainDrop
{
    float x, y, speed, length;
} rain[maxRainDrops];

// SCENE 1 & 3 — DRIVING TRANSITION
float driveCarX = 420.0f, driveCarY = 65.0f;
float scrollX = 0.0f, scrollSpeed = 4.0f;
int destinationChoice = 0; // 0=choosing 1=btn1 2=btn2
float screenFade = 0.0f;
bool isHoveringButton1 = false, isHoveringButton2 = false;

// 0 = mansion→restaurant/office  1 = restaurant→home/office  2 = office→home/restaurant
int tripOrigin = 0;

#define mountainCount 5
#define backgroundTreeCount 8
#define foregroundTreeCount 6
#define laneMarkCount 15
#define lampPoleCount 6
float mountainX[mountainCount];
float backgroundTreeX[backgroundTreeCount], backgroundTreeHeight[backgroundTreeCount];
float foregroundTreeX[foregroundTreeCount];
int foregroundTreeType[foregroundTreeCount];
float laneMarkX[laneMarkCount], lampPoleX[lampPoleCount];

#define buttonWidth 180.0f
#define buttonHeight 60.0f
#define button1X 170.0f
#define button2X 650.0f
#define buttonY 290.0f

void setupDriveScene(int context)
{
    tripOrigin = context;
    scrollX = 0.0f;
    destinationChoice = 0;
    screenFade = 0.0f;
    isHoveringButton1 = isHoveringButton2 = false;
    for (int i = 0; i < mountainCount; i++)
        mountainX[i] = 50.0f + i * 420.0f;
    for (int i = 0; i < backgroundTreeCount; i++)
    {
        backgroundTreeX[i] = 80.0f + i * 270.0f;
        backgroundTreeHeight[i] = 80.0f + (rand() % 60);
    }
    for (int i = 0; i < foregroundTreeCount; i++)
    {
        foregroundTreeX[i] = 30.0f + i * 200.0f;
        foregroundTreeType[i] = rand() % 2;
    }
    for (int i = 0; i < laneMarkCount; i++)
        laneMarkX[i] = (float)(i * 70);
    for (int i = 0; i < lampPoleCount; i++)
        lampPoleX[i] = 60.0f + i * 200.0f;
}

// SCENE 2 — RESTAURANT VARIABLES
#define parkingSlotCount 6
const float slotCentreX[parkingSlotCount] = {108.5f, 265.5f, 422.5f, 579.5f, 736.5f, 892.5f};
const float slotBaseY = 130.0f;
const int vipParkingSlot = 2;

const bool slotIsOccupied[parkingSlotCount] = {true, true, false, true, true, false};
const float civilianCarColor[parkingSlotCount][3] = {
    {0.7f, 0.1f, 0.1f}, {0.1f, 0.3f, 0.7f}, {0, 0, 0}, {0.1f, 0.5f, 0.1f}, {0.6f, 0.4f, 0.0f}, {0, 0, 0}};

int restaurantArrivalStep = 0;
float restaurantCarX = -150.0f;
float restaurantCarY = 30.0f;
int restaurantCarDirection = 0; // 0=right 1=up 2=left 3=down

float restaurantFigureX = 0.0f, restaurantFigureY = 0.0f;
bool restaurantFigureVisible = false;

// Restaurant sliding doors
bool restaurantDoorOpen = false;
float restaurantDoorOffset = 0.0f; // max ~35

float restaurantSedanX = -150.0f;
float restaurantBusX = 1100.0f;

// SCENE 4 — OFFICE VARIABLES
int officeArrivalStep = 0;
float officeCarX = -150.0f;
float officeCarY = 30.0f;
int officeCarDirection = 0; // 0=right 1=up 2=left 3=down

const float officeVipSlotX = 50.0f;
const float officeVipSlotY = 110.0f;
const float officeCarStopX = 50.0f;
const float officeLobbyX = 500.0f;
const float officeLobbyY = 180.0f;

// Office lobby sliding doors
bool officeDoorOpen = false;
float officeDoorOffset = 0.0f;

// Office figure
float officeFigureX = officeVipSlotX, officeFigureY = officeVipSlotY;
bool officeFigureVisible = false;

// Road traffic for office scene
float officeSedanX = -150.0f;
float officeBusX = 1100.0f;
void drawRect(float x, float y, float w, float h)
{
    glBegin(GL_QUADS);
    glVertex2f(x, y);
    glVertex2f(x + w, y);
    glVertex2f(x + w, y + h);
    glVertex2f(x, y + h);
    glEnd();
}
void drawTriangle(float x1, float y1, float x2, float y2, float x3, float y3)
{
    glBegin(GL_TRIANGLES);
    glVertex2f(x1, y1);
    glVertex2f(x2, y2);
    glVertex2f(x3, y3);
    glEnd();
}
void drawEllipse(float cx, float cy, float xr, float yr)
{
    glBegin(GL_POLYGON);
    for (int i = 0; i < 360; i++)
    {
        float r = i * degreesToRadians;
        glVertex2f(cx + cosf(r) * xr, cy + sinf(r) * yr);
    }
    glEnd();
}
void drawHalfEllipse(float cx, float cy, float xr, float yr)
{
    glBegin(GL_POLYGON);
    for (int i = 0; i <= 180; i++)
    {
        float r = i * degreesToRadians;
        glVertex2f(cx + cosf(r) * xr, cy + sinf(r) * yr);
    }
    glEnd();
}
void drawQuarterEllipse(float cx, float cy, float xr, float yr, bool isLeft)
{
    glBegin(GL_POLYGON);
    glVertex2f(cx, cy);
    int s = isLeft ? 90 : 0, e = isLeft ? 180 : 90;
    for (int i = s; i <= e; i++)
    {
        float r = i * degreesToRadians;
        glVertex2f(cx + cosf(r) * xr, cy + sinf(r) * yr);
    }
    glEnd();
}
void setBlendedColor(float dR, float dG, float dB, float nR, float nG, float nB)
{
    float r = dR + (nR - dR) * dayNightBlend, g = dG + (nG - dG) * dayNightBlend, b = dB + (nB - dB) * dayNightBlend;
    if (seasonState == 1)
    {
        r *= 1.25f;
        g *= 1.2f;
        b *= 0.85f;
    }
    else if (seasonState == 2)
    {
        r *= 0.60f;
        g *= 0.65f;
        b *= 0.75f;
    }
    else if (seasonState == 3)
    {
        r *= 0.95f;
        g *= 1.25f;
        b *= 0.95f;
    }
    if (r > 1)
        r = 1;
    if (g > 1)
        g = 1;
    if (b > 1)
        b = 1;
    glColor3f(r, g, b);
}
void drawText(const char *t, float cx, float y, void *font)
{
    int len = (int)strlen(t), w = 0;
    for (int i = 0; i < len; i++)
        w += glutBitmapWidth(font, t[i]);
    glRasterPos2f(cx - w * 0.5f, y);
    for (int i = 0; i < len; i++)
        glutBitmapCharacter(font, t[i]);
}

// SEASONAL EFFECTS
float seasonEffectTimer = 0.0f;

void drawFlower(float cx, float cy, float size, float pr, float pg, float pb)
{
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(pr, pg, pb, 0.90f);
    for (int p = 0; p < 5; p++)
    {
        float a = (p * 72.0f) * degreesToRadians;
        drawEllipse(cx + cosf(a) * size * 1.5f, cy + sinf(a) * size * 1.5f, size, size * 0.7f);
    }
    glColor4f(1.0f, 0.92f, 0.15f, 1.0f);
    drawEllipse(cx, cy, size * 0.7f, size * 0.7f);
    glDisable(GL_BLEND);
}
void drawFlowerPatch(float bx, float by)
{
    float off[5][2] = {{0, 0}, {12, 5}, {-10, 4}, {6, -6}, {-5, 8}};
    float pc[3][3] = {{1.0f, 0.60f, 0.75f}, {1.0f, 0.95f, 0.97f}, {0.80f, 0.65f, 1.0f}};
    for (int i = 0; i < 5; i++)
        drawFlower(bx + off[i][0], by + off[i][1], 4.5f, pc[i % 3][0], pc[i % 3][1], pc[i % 3][2]);
}

void drawHeatShimmer()
{
    if (isNight)
        return;
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    for (int i = 0; i < 5; i++)
    {
        float baseY = 96.0f + i * 3.0f, alpha = 0.055f - i * 0.009f;
        glColor4f(1.0f, 0.94f, 0.78f, alpha);
        glBegin(GL_QUAD_STRIP);
        for (int x = 0; x <= 1000; x += 15)
        {
            float wave = sinf(x * 0.022f + seasonEffectTimer * 1.8f + i * 1.4f) * 3.5f;
            glVertex2f((float)x, baseY + wave);
            glVertex2f((float)x, baseY + wave + 5.0f);
        }
        glEnd();
    }
    glDisable(GL_BLEND);
}

void drawSunflower(float cx, float cy, float size)
{
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    setBlendedColor(0.25f, 0.55f, 0.15f, 0.10f, 0.22f, 0.06f);
    drawRect(cx - 2, cy - 30, 4, 30);
    glColor4f(0.25f, 0.60f, 0.15f, 0.85f);
    glBegin(GL_POLYGON);
    glVertex2f(cx, cy - 15);
    glVertex2f(cx - 12, cy - 10);
    glVertex2f(cx - 8, cy - 22);
    glEnd();
    glBegin(GL_POLYGON);
    glVertex2f(cx, cy - 20);
    glVertex2f(cx + 12, cy - 15);
    glVertex2f(cx + 8, cy - 28);
    glEnd();
    for (int p = 0; p < 8; p++)
    {
        float a = (p * 45.0f) * degreesToRadians, len = (p % 2 == 0) ? size * 1.8f : size * 1.4f;
        glColor4f(1.0f, 0.80f + (p % 2) * 0.08f, 0.05f, 0.92f);
        glBegin(GL_POLYGON);
        glVertex2f(cx + cosf(a - 0.22f) * size * 0.5f, cy + sinf(a - 0.22f) * size * 0.5f);
        glVertex2f(cx + cosf(a) * len, cy + sinf(a) * len);
        glVertex2f(cx + cosf(a + 0.22f) * size * 0.5f, cy + sinf(a + 0.22f) * size * 0.5f);
        glEnd();
    }
    glColor4f(0.28f, 0.14f, 0.04f, 1.0f);
    drawEllipse(cx, cy, size * 0.6f, size * 0.6f);
    glColor4f(0.18f, 0.08f, 0.02f, 1.0f);
    glPointSize(2.0f);
    glBegin(GL_POINTS);
    for (int s = 0; s < 6; s++)
    {
        float sa = s * 60.0f * degreesToRadians;
        glVertex2f(cx + cosf(sa) * size * 0.3f, cy + sinf(sa) * size * 0.3f);
    }
    glEnd();
    glDisable(GL_BLEND);
}

// sceneID: 0=mansion 1=restaurant 2=office 3=drive
void drawWeatherEffects(int sceneID)
{
    if (seasonState == 3)
    {
        if (sceneID == 0)
        {
            // Left bush cluster
            drawFlowerPatch(200, 203);
            drawFlowerPatch(228, 205);
            drawFlowerPatch(258, 202);
            // Right bush cluster
            drawFlowerPatch(732, 203);
            drawFlowerPatch(760, 205);
            drawFlowerPatch(790, 202);
        }
        else if (sceneID == 1)
        {
            drawFlowerPatch(30, 210);
            drawFlowerPatch(115, 212);
            drawFlowerPatch(870, 210);
            drawFlowerPatch(955, 212);
            drawFlowerPatch(200, 205);
            drawFlowerPatch(780, 205);
        }
        else if (sceneID == 2)
        {
            // Left garden bed
            drawFlowerPatch(310, 192);
            drawFlowerPatch(350, 190);
            drawFlowerPatch(392, 192);
            drawFlowerPatch(425, 190);
            // Right garden bed
            drawFlowerPatch(570, 190);
            drawFlowerPatch(603, 192);
            drawFlowerPatch(643, 190);
            drawFlowerPatch(683, 192);
        }
        else if (sceneID == 3)
        {
            float worldW = foregroundTreeCount * 200.0f;
            float bp[6] = {50, 250, 450, 650, 850, 1050};
            for (int i = 0; i < 6; i++)
            {
                float wx = fmodf(bp[i] - scrollX, worldW);
                if (wx < -60)
                    wx += worldW;
                if (wx > 1060)
                    wx -= worldW;
                drawFlowerPatch(wx, 152);
            }
        }
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glColor4f(1.0f, 0.88f, 0.92f, 0.05f);
        drawRect(0, 0, 1000, 700);
        glDisable(GL_BLEND);
    }
    else if (seasonState == 1)
    {
        drawHeatShimmer();
        if (sceneID == 0)
        {
            // Left bush cluster (bushes at x=210,260 y≈200) — sunflowers beside/between them
            drawSunflower(198, 208, 8);
            drawSunflower(228, 206, 9);
            drawSunflower(258, 208, 8);
            drawSunflower(735, 208, 8);
            drawSunflower(765, 206, 9);
            drawSunflower(795, 208, 8);
        }
        else if (sceneID == 1)
        {
            drawSunflower(28, 222, 9);
            drawSunflower(58, 220, 8);
            drawSunflower(942, 222, 9);
            drawSunflower(968, 220, 8);
        }
        else if (sceneID == 2)
        {
            // Left garden bed — sunflowers between/beside bushes
            drawSunflower(315, 194, 8);
            drawSunflower(358, 192, 9);
            drawSunflower(400, 194, 8);
            drawSunflower(430, 192, 7);
            // Right garden bed
            drawSunflower(572, 192, 7);
            drawSunflower(605, 194, 8);
            drawSunflower(648, 192, 9);
            drawSunflower(685, 194, 8);
        }
        else if (sceneID == 3)
        {
            float worldW = foregroundTreeCount * 200.0f;
            float bp[4] = {80, 380, 680, 980};
            for (int i = 0; i < 4; i++)
            {
                float wx = fmodf(bp[i] - scrollX, worldW);
                if (wx < -40)
                    wx += worldW;
                if (wx > 1040)
                    wx -= worldW;
                drawSunflower(wx, 162, 8 + (i % 2));
            }
        }
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glColor4f(1.0f, 0.80f, 0.20f, 0.04f);
        drawRect(0, 0, 1000, 700);
        glDisable(GL_BLEND);
    }
}

// RAIN
void initRain()
{
    for (int i = 0; i < maxRainDrops; i++)
    {
        rain[i].x = (rand() % 1200) - 100;
        rain[i].y = rand() % 700;
        rain[i].speed = 15.0f + (rand() % 15);
        rain[i].length = 10.0f + (rand() % 15);
    }
}
void drawRain()
{
    if (seasonState != 2)
        return;
    if (isNight)
        glColor4f(0.4f, 0.5f, 0.6f, 0.3f);
    else
        glColor4f(0.7f, 0.8f, 1.0f, 0.5f);
    glLineWidth(1.5f);
    glBegin(GL_LINES);
    for (int i = 0; i < maxRainDrops; i++)
    {
        glVertex2f(rain[i].x, rain[i].y);
        glVertex2f(rain[i].x - rain[i].length * 0.15f, rain[i].y + rain[i].length);
    }
    glEnd();
}
void updateRain()
{
    if (seasonState != 2)
        return;
    for (int i = 0; i < maxRainDrops; i++)
    {
        rain[i].y -= rain[i].speed;
        rain[i].x -= rain[i].speed * 0.15f;
        if (rain[i].y < 0)
        {
            rain[i].y = 700 + rand() % 100;
            rain[i].x = (rand() % 1200) - 100;
        }
    }
}

// BIRDS
void initBirds()
{
    for (int i = 0; i < maxBirds; i++)
    {
        birds[i].x = (rand() % 1200) - 100;
        birds[i].y = 450 + (rand() % 200);
        birds[i].speed = 1.0f + (rand() % 15) / 10.0f;
        birds[i].scale = 0.6f + (rand() % 10) / 20.0f;
        birds[i].flapOffset = (rand() % 100) / 10.0f;
    }
}
void drawBirds()
{
    if (isNight || seasonState == 2)
        return;
    setBlendedColor(0.1f, 0.1f, 0.1f, 0.05f, 0.05f, 0.05f);
    glLineWidth(2.0f);
    for (int i = 0; i < maxBirds; i++)
    {
        float bx = birds[i].x, by = birds[i].y;
        float flap = sinf((birdFlapTimer + birds[i].flapOffset) * birds[i].speed * 5.0f) * 6.0f * birds[i].scale;
        glBegin(GL_LINE_STRIP);
        glVertex2f(bx - 12 * birds[i].scale, by + 6 * birds[i].scale + flap);
        glVertex2f(bx, by);
        glVertex2f(bx + 12 * birds[i].scale, by + 6 * birds[i].scale + flap);
        glEnd();
    }
}

// VEHICLES (shared)
void drawVipFigureAt(float cx, float cy, bool visible)
{
    if (!visible)
        return;
    setBlendedColor(0.2f, 0.2f, 0.2f, 0.05f, 0.05f, 0.05f);
    drawEllipse(cx, cy + 18, 5, 5);
    drawRect(cx - 4, cy + 5, 8, 13);
    drawRect(cx - 4, cy, 3, 5);
    drawRect(cx + 1, cy, 3, 5);
}
// Mansion figure wrapper
void drawVipFigure(float cx, float cy) { drawVipFigureAt(cx, cy, isVipVisible); }

void drawSedan(float x, float y)
{
    setBlendedColor(0.8f, 0.2f, 0.2f, 0.4f, 0.1f, 0.1f);
    drawRect(x, y + 10, 90, 22);
    drawHalfEllipse(x + 45, y + 32, 28, 16);
    if (isNight)
        glColor3f(0.95f, 0.95f, 0.7f);
    else
        glColor3f(0.6f, 0.8f, 0.9f);
    drawHalfEllipse(x + 45, y + 32, 24, 13);
    setBlendedColor(0.8f, 0.2f, 0.2f, 0.4f, 0.1f, 0.1f);
    drawRect(x + 43, y + 32, 5, 14);
    setBlendedColor(0.1f, 0.1f, 0.1f, 0.05f, 0.05f, 0.05f);
    drawEllipse(x + 20, y + 10, 12, 12);
    drawEllipse(x + 70, y + 10, 12, 12);
    setBlendedColor(0.7f, 0.7f, 0.7f, 0.3f, 0.3f, 0.3f);
    drawEllipse(x + 20, y + 10, 5, 5);
    drawEllipse(x + 70, y + 10, 5, 5);
    if (isNight)
    {
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        glColor4f(1, 1, 0.5f, 0.4f);
        glBegin(GL_POLYGON);
        glVertex2f(x + 90, y + 15);
        glVertex2f(x + 90, y + 20);
        glVertex2f(x + 250, y - 10);
        glVertex2f(x + 250, y + 40);
        glEnd();
        glColor3f(1, 0.2f, 0.2f);
        drawRect(x, y + 16, 4, 8);
        glColor4f(1, 0, 0, 0.5f);
        drawEllipse(x + 2, y + 20, 8, 8);
        glDisable(GL_BLEND);
    }
}
void drawBus(float x, float y)
{
    setBlendedColor(0.2f, 0.4f, 0.8f, 0.1f, 0.2f, 0.4f);
    drawRect(x, y + 12, 160, 48);
    drawHalfEllipse(x + 80, y + 60, 75, 12);
    if (isNight)
        glColor3f(0.95f, 0.95f, 0.7f);
    else
        glColor3f(0.6f, 0.8f, 0.9f);
    for (int i = 0; i < 5; i++)
        drawRect(x + 10 + i * 30, y + 35, 22, 20);
    setBlendedColor(0.1f, 0.1f, 0.1f, 0.05f, 0.05f, 0.05f);
    drawEllipse(x + 35, y + 12, 14, 14);
    drawEllipse(x + 125, y + 12, 14, 14);
    setBlendedColor(0.7f, 0.7f, 0.7f, 0.3f, 0.3f, 0.3f);
    drawEllipse(x + 35, y + 12, 6, 6);
    drawEllipse(x + 125, y + 12, 6, 6);
    if (isNight)
    {
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        glColor4f(1, 1, 0.5f, 0.4f);
        glBegin(GL_POLYGON);
        glVertex2f(x, y + 15);
        glVertex2f(x, y + 20);
        glVertex2f(x - 180, y - 10);
        glVertex2f(x - 180, y + 40);
        glEnd();
        glColor3f(1, 0.2f, 0.2f);
        drawRect(x + 156, y + 20, 4, 12);
        glColor4f(1, 0, 0, 0.5f);
        drawEllipse(x + 158, y + 26, 10, 10);
        glDisable(GL_BLEND);
    }
}

void drawVipCarSideways(bool facingRight)
{
    glPushMatrix();
    if (!facingRight)
        glScalef(-1, 1, 1);
    float x = -55, y = -16;
    setBlendedColor(0.1f, 0.1f, 0.1f, 0.05f, 0.05f, 0.05f);
    drawRect(x, y + 12, 110, 20);
    drawRect(x + 20, y + 32, 60, 16);
    setBlendedColor(0.85f, 0.75f, 0.2f, 0.6f, 0.5f, 0.1f);
    drawRect(x, y + 20, 110, 2);
    drawRect(x + 105, y + 12, 5, 12);
    drawRect(x + 100, y + 30, 10, 2);
    setBlendedColor(0.05f, 0.05f, 0.05f, 0.02f, 0.02f, 0.02f);
    drawRect(x + 23, y + 32, 25, 12);
    drawRect(x + 52, y + 32, 23, 12);
    setBlendedColor(0.1f, 0.1f, 0.1f, 0.05f, 0.05f, 0.05f);
    drawEllipse(x + 25, y + 12, 12, 12);
    drawEllipse(x + 85, y + 12, 12, 12);
    setBlendedColor(0.85f, 0.75f, 0.2f, 0.4f, 0.3f, 0.1f);
    drawEllipse(x + 25, y + 12, 6, 6);
    drawEllipse(x + 85, y + 12, 6, 6);
    if (isNight)
    {
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        glColor4f(1, 1, 0.8f, 0.45f);
        glBegin(GL_POLYGON);
        glVertex2f(x + 110, y + 18);
        glVertex2f(x + 110, y + 22);
        glVertex2f(x + 280, y - 10);
        glVertex2f(x + 280, y + 40);
        glEnd();
        glColor3f(1, 0.2f, 0.2f);
        drawRect(x, y + 18, 4, 8);
        glColor4f(1, 0, 0, 0.5f);
        drawEllipse(x + 2, y + 22, 8, 8);
        glDisable(GL_BLEND);
    }
    glPopMatrix();
}
void drawVipCarUpDown(bool facingUp)
{
    glPushMatrix();
    if (!facingUp)
        glScalef(1, -1, 1);
    float x = -16, y = -55;
    setBlendedColor(0.1f, 0.1f, 0.1f, 0.05f, 0.05f, 0.05f);
    drawRect(x, y, 32, 110);
    setBlendedColor(0.12f, 0.12f, 0.12f, 0.06f, 0.06f, 0.06f);
    drawRect(x + 4, y + 25, 24, 60);
    setBlendedColor(0.85f, 0.75f, 0.2f, 0.6f, 0.5f, 0.1f);
    drawRect(x + 14, y, 4, 110);
    drawRect(x, y + 105, 32, 5);
    setBlendedColor(0.05f, 0.05f, 0.05f, 0.02f, 0.02f, 0.02f);
    drawRect(x + 5, y + 35, 22, 20);
    drawRect(x + 5, y + 60, 22, 20);
    setBlendedColor(0.1f, 0.1f, 0.1f, 0.05f, 0.05f, 0.05f);
    drawEllipse(x, y + 25, 12, 12);
    drawEllipse(x + 32, y + 25, 12, 12);
    drawEllipse(x, y + 85, 12, 12);
    drawEllipse(x + 32, y + 85, 12, 12);
    setBlendedColor(0.85f, 0.75f, 0.2f, 0.4f, 0.3f, 0.1f);
    drawEllipse(x, y + 25, 6, 6);
    drawEllipse(x + 32, y + 25, 6, 6);
    drawEllipse(x, y + 85, 6, 6);
    drawEllipse(x + 32, y + 85, 6, 6);
    if (isNight)
    {
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        glColor4f(1, 1, 0.8f, 0.45f);
        glBegin(GL_POLYGON);
        glVertex2f(x + 8, y + 110);
        glVertex2f(x + 24, y + 110);
        glVertex2f(x + 60, y + 280);
        glVertex2f(x - 28, y + 280);
        glEnd();
        glColor3f(1, 0.2f, 0.2f);
        drawRect(x + 4, y, 10, 4);
        drawRect(x + 18, y, 10, 4);
        glDisable(GL_BLEND);
    }
    glPopMatrix();
}
void drawVipCarFacing(int dir)
{
    switch (dir)
    {
    case 0:
        drawVipCarSideways(true);
        break;
    case 1:
        drawVipCarUpDown(true);
        break;
    case 2:
        drawVipCarSideways(false);
        break;
    case 3:
        drawVipCarUpDown(false);
        break;
    }
}
void drawVipCar() { drawVipCarFacing(vipCarDirection); }

// ENVIRONMENT HELPERS
void drawSun(float cx, float cy, float radius)
{
    glBegin(GL_TRIANGLE_FAN);
    setBlendedColor(1, 1, 0.9f, 0.8f, 0.8f, 0.7f);
    glVertex2f(cx, cy);
    setBlendedColor(0.45f, 0.7f, 1, 0.05f, 0.05f, 0.15f);
    for (int i = 0; i <= 360; i += 5)
    {
        float r = i * degreesToRadians;
        glVertex2f(cx + cosf(r) * radius, cy + sinf(r) * radius);
    }
    glEnd();
    setBlendedColor(1, 1, 0.8f, 0.9f, 0.9f, 0.8f);
    drawEllipse(cx, cy, radius * 0.35f, radius * 0.35f);
}
void drawMoon(float cx, float cy, float radius)
{
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glBegin(GL_TRIANGLE_FAN);
    glColor4f(0.85f, 0.9f, 1, 0.25f);
    glVertex2f(cx, cy);
    glColor4f(0.85f, 0.9f, 1, 0);
    for (int i = 0; i <= 360; i += 5)
    {
        float r = i * degreesToRadians;
        glVertex2f(cx + cosf(r) * radius * 2.5f, cy + sinf(r) * radius * 2.5f);
    }
    glEnd();
    glColor3f(0.95f, 0.95f, 0.9f);
    drawEllipse(cx, cy, radius, radius);
    glDisable(GL_BLEND);
}
void drawStars()
{
    glColor3f(1, 1, 0.9f);
    glPointSize(2);
    glBegin(GL_POINTS);
    float sp[][2] = {{100, 600}, {200, 650}, {300, 580}, {150, 630}, {250, 610}, {400, 640}, {500, 670}, {600, 590}, {700, 630}, {800, 660}, {50, 620}, {350, 660}, {450, 600}, {550, 640}, {650, 610}, {750, 580}, {850, 620}, {900, 650}, {950, 590}, {180, 670}, {280, 630}, {380, 610}, {480, 650}, {580, 600}, {680, 640}};
    for (int i = 0; i < 25; i++)
        glVertex2f(sp[i][0], sp[i][1]);
    glEnd();
}
void drawCloud()
{
    if (seasonState == 2)
    {
        setBlendedColor(0.4f, 0.4f, 0.45f, 0.2f, 0.2f, 0.25f);
        drawEllipse(0, 0, 45, 15);
        drawEllipse(30, 5, 40, 18);
        drawEllipse(-35, 3, 35, 15);
        setBlendedColor(0.5f, 0.5f, 0.55f, 0.25f, 0.25f, 0.3f);
        drawEllipse(-15, 15, 35, 25);
        drawEllipse(20, 18, 40, 30);
        drawEllipse(0, 25, 30, 25);
    }
    else
    {
        setBlendedColor(0.9f, 0.9f, 0.9f, 0.3f, 0.3f, 0.35f);
        drawEllipse(0, 0, 45, 15);
        drawEllipse(30, 5, 40, 18);
        drawEllipse(-35, 3, 35, 15);
        setBlendedColor(1, 1, 1, 0.4f, 0.4f, 0.45f);
        drawEllipse(-15, 15, 35, 25);
        drawEllipse(20, 18, 40, 30);
        drawEllipse(0, 25, 30, 25);
    }
}
void drawSkyBackground()
{
    setBlendedColor(0.45f, 0.7f, 1.0f, 0.05f, 0.05f, 0.15f);
    drawRect(0, 0, 1000, 700);
    if (lightningBrightness > 0)
    {
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glColor4f(1, 1, 1, lightningBrightness * 0.8f);
        drawRect(0, 0, 1000, 700);
        glDisable(GL_BLEND);
    }
    if (seasonState != 2)
    {
        if (isNight)
        {
            drawStars();
            drawMoon(820, 560, 30);
        }
        else
        {
            float sr = (seasonState == 1) ? 150.f : 120.f;
            drawSun(820, 560, sr);
        }
    }
    glPushMatrix();
    glTranslatef(cloud1X, 580, 0);
    drawCloud();
    glPopMatrix();
    glPushMatrix();
    glTranslatef(cloud2X, 500, 0);
    glScalef(0.8f, 0.8f, 1);
    drawCloud();
    glPopMatrix();
    glPushMatrix();
    glTranslatef(cloud3X, 620, 0);
    glScalef(1.2f, 1.2f, 1);
    drawCloud();
    glPopMatrix();
}

// SCENE 0 — MANSION HELPERS
void drawWindow(float x, float y, float w, float h)
{
    setBlendedColor(0.1f, 0.15f, 0.2f, 0.95f, 0.9f, 0.5f);
    drawRect(x, y, w, h * 0.7f);
    drawHalfEllipse(x + w / 2, y + h * 0.7f, w / 2, h * 0.3f);
    setBlendedColor(0.05f, 0.05f, 0.05f, 0.02f, 0.02f, 0.02f);
    glLineWidth(2.5f);
    glBegin(GL_LINE_LOOP);
    glVertex2f(x, y);
    glVertex2f(x + w, y);
    glVertex2f(x + w, y + h * 0.7f);
    glVertex2f(x, y + h * 0.7f);
    glEnd();
    glBegin(GL_LINE_STRIP);
    for (int i = 0; i <= 180; i++)
        glVertex2f(x + w / 2 + cosf(i * degreesToRadians) * w / 2, y + h * 0.7f + sinf(i * degreesToRadians) * h * 0.3f);
    glEnd();
    glLineWidth(1.5f);
    glBegin(GL_LINES);
    glVertex2f(x, y + h * 0.23f);
    glVertex2f(x + w, y + h * 0.23f);
    glVertex2f(x, y + h * 0.46f);
    glVertex2f(x + w, y + h * 0.46f);
    glVertex2f(x + w / 2, y);
    glVertex2f(x + w / 2, y + h * 0.7f);
    glEnd();
}
void drawDormer(float x, float y, float w, float h)
{
    setBlendedColor(0.95f, 0.95f, 0.95f, 0.6f, 0.6f, 0.65f);
    drawRect(x, y, w, h * 0.6f);
    setBlendedColor(0.2f, 0.2f, 0.2f, 0.08f, 0.08f, 0.1f);
    drawTriangle(x - 5, y + h * 0.6f, x + w + 5, y + h * 0.6f, x + w / 2, y + h);
    drawWindow(x + w * 0.2f, y + h * 0.08f, w * 0.6f, h * 0.45f);
}
void drawBush(float cx, float cy, float r)
{
    setBlendedColor(0.1f, 0.35f, 0.15f, 0.05f, 0.15f, 0.05f);
    drawEllipse(cx, cy, r, r * 0.7f);
    setBlendedColor(0.15f, 0.45f, 0.2f, 0.08f, 0.2f, 0.08f);
    drawEllipse(cx + r * 0.2f, cy + r * 0.15f, r * 0.6f, r * 0.4f);
}
void drawPineTreeLayer(float cx, float bY, float pY, float hW, float dip)
{
    setBlendedColor(0.2f, 0.55f, 0.3f, 0.08f, 0.2f, 0.1f);
    glBegin(GL_POLYGON);
    glVertex2f(cx, pY);
    glVertex2f(cx + hW, bY);
    glVertex2f(cx + hW * 0.6f, bY - dip);
    glVertex2f(cx + hW * 0.2f, bY - dip * 1.3f);
    glVertex2f(cx - hW * 0.2f, bY - dip * 1.3f);
    glVertex2f(cx - hW * 0.6f, bY - dip);
    glVertex2f(cx - hW, bY);
    glEnd();
    setBlendedColor(0.05f, 0.15f, 0.05f, 0.02f, 0.05f, 0.02f);
    glLineWidth(1.5f);
    glBegin(GL_LINE_LOOP);
    glVertex2f(cx, pY);
    glVertex2f(cx + hW, bY);
    glVertex2f(cx + hW * 0.6f, bY - dip);
    glVertex2f(cx + hW * 0.2f, bY - dip * 1.3f);
    glVertex2f(cx - hW * 0.2f, bY - dip * 1.3f);
    glVertex2f(cx - hW * 0.6f, bY - dip);
    glVertex2f(cx - hW, bY);
    glEnd();
}
void drawPineTree(float x, float y)
{
    setBlendedColor(0.45f, 0.25f, 0.1f, 0.2f, 0.1f, 0.05f);
    glBegin(GL_POLYGON);
    glVertex2f(x - 7, y);
    glVertex2f(x + 7, y);
    glVertex2f(x + 4, y + 40);
    glVertex2f(x - 4, y + 40);
    glEnd();
    float s = y + 30;
    drawPineTreeLayer(x, s, s + 80, 65, 18);
    drawPineTreeLayer(x, s + 48, s + 112, 50, 16);
    drawPineTreeLayer(x, s + 85, s + 142, 36, 13);
    drawPineTreeLayer(x, s + 115, s + 170, 22, 9);
}
void drawWallAndGate()
{
    setBlendedColor(0.15f, 0.15f, 0.15f, 0.05f, 0.05f, 0.05f);
    glPushMatrix();
    glTranslatef(-gateSlideOffset, 0, 0);
    drawRect(315, 115, 185, 6);
    drawRect(315, 145, 185, 6);
    for (int i = 0; i < 12; i++)
    {
        float bx = 318 + (i * 14.5f);
        drawRect(bx, 100, 4, 60);
        drawTriangle(bx - 2, 160, bx + 6, 160, bx + 2, 168);
    }
    drawRect(490, 100, 4, 60);
    glPopMatrix();
    glPushMatrix();
    glTranslatef(gateSlideOffset, 0, 0);
    drawRect(500, 115, 185, 6);
    drawRect(500, 145, 185, 6);
    for (int i = 12; i < 25; i++)
    {
        float bx = 318 + (i * 14.5f);
        drawRect(bx, 100, 4, 60);
        drawTriangle(bx - 2, 160, bx + 6, 160, bx + 2, 168);
    }
    drawRect(506, 100, 4, 60);
    glPopMatrix();
    setBlendedColor(0.6f, 0.6f, 0.6f, 0.2f, 0.2f, 0.25f);
    drawRect(0, 100, 300, 40);
    drawRect(700, 100, 300, 40);
    setBlendedColor(0.5f, 0.5f, 0.5f, 0.15f, 0.15f, 0.2f);
    drawRect(0, 140, 300, 8);
    drawRect(700, 140, 300, 8);
    setBlendedColor(0.65f, 0.65f, 0.65f, 0.25f, 0.25f, 0.3f);
    drawRect(280, 100, 35, 65);
    drawRect(685, 100, 35, 65);
    setBlendedColor(0.45f, 0.45f, 0.45f, 0.1f, 0.1f, 0.15f);
    drawRect(275, 165, 45, 10);
    drawRect(680, 165, 45, 10);
}

// SCENE 2 — RESTAURANT DRAW HELPERS

void drawParkedCar(float cx, float baseY, float r, float g, float b)
{
    // Body
    glColor3f(r, g, b);
    drawRect(cx - 18, baseY, 36, 65);
    // Roof
    glColor3f(r * 0.8f, g * 0.8f, b * 0.8f);
    drawRect(cx - 13, baseY + 15, 26, 35);
    // Windshields
    if (isNight)
        glColor3f(0.8f, 0.85f, 0.6f);
    else
        glColor3f(0.5f, 0.75f, 0.85f);
    drawRect(cx - 11, baseY + 42, 22, 6); // front
    drawRect(cx - 11, baseY + 10, 22, 6); // rear
    // Wheels
    setBlendedColor(0.12f, 0.12f, 0.12f, 0.06f, 0.06f, 0.06f);
    drawEllipse(cx - 18, baseY + 12, 7, 7);
    drawEllipse(cx + 18, baseY + 12, 7, 7);
    drawEllipse(cx - 18, baseY + 53, 7, 7);
    drawEllipse(cx + 18, baseY + 53, 7, 7);
    // Wheel caps
    glColor3f(0.6f, 0.6f, 0.6f);
    drawEllipse(cx - 18, baseY + 12, 3, 3);
    drawEllipse(cx + 18, baseY + 12, 3, 3);
    drawEllipse(cx - 18, baseY + 53, 3, 3);
    drawEllipse(cx + 18, baseY + 53, 3, 3);
}

void drawParkedVipCar(float cx, float baseY)
{
    // Body — black
    setBlendedColor(0.1f, 0.1f, 0.1f, 0.05f, 0.05f, 0.05f);
    drawRect(cx - 18, baseY, 36, 65);
    // Roof
    setBlendedColor(0.12f, 0.12f, 0.12f, 0.06f, 0.06f, 0.06f);
    drawRect(cx - 13, baseY + 15, 26, 35);
    // Gold trim lines
    setBlendedColor(0.85f, 0.75f, 0.2f, 0.5f, 0.4f, 0.1f);
    drawRect(cx - 18, baseY + 32, 36, 2);
    drawRect(cx - 2, baseY, 4, 65);
    // Tinted windows
    setBlendedColor(0.04f, 0.04f, 0.04f, 0.02f, 0.02f, 0.02f);
    drawRect(cx - 11, baseY + 42, 22, 6);
    drawRect(cx - 11, baseY + 10, 22, 6);
    // Wheels
    setBlendedColor(0.1f, 0.1f, 0.1f, 0.05f, 0.05f, 0.05f);
    drawEllipse(cx - 18, baseY + 12, 7, 7);
    drawEllipse(cx + 18, baseY + 12, 7, 7);
    drawEllipse(cx - 18, baseY + 53, 7, 7);
    drawEllipse(cx + 18, baseY + 53, 7, 7);
    setBlendedColor(0.85f, 0.75f, 0.2f, 0.4f, 0.3f, 0.1f);
    drawEllipse(cx - 18, baseY + 12, 3, 3);
    drawEllipse(cx + 18, baseY + 12, 3, 3);
    drawEllipse(cx - 18, baseY + 53, 3, 3);
    drawEllipse(cx + 18, baseY + 53, 3, 3);
}

void drawParkingLot()
{
    // Lot surface
    setBlendedColor(0.52f, 0.52f, 0.50f, 0.28f, 0.28f, 0.26f);
    drawRect(30, 100, 940, 115);

    // Bay dividers
    setBlendedColor(0.85f, 0.85f, 0.85f, 0.4f, 0.4f, 0.4f);
    glLineWidth(2.0f);
    // 7 lines for 6 equal-width bays (940px / 6 ≈ 156.7px each)
    float bays[7] = {30, 187, 344, 501, 658, 815, 970};
    for (int i = 0; i < 7; i++)
    {
        glBegin(GL_LINES);
        glVertex2f(bays[i], 100);
        glVertex2f(bays[i], 215);
        glEnd();
    }
    // Front stop line
    glBegin(GL_LINES);
    glVertex2f(30, 210);
    glVertex2f(970, 210);
    glEnd();
    // Rear curb line
    glBegin(GL_LINES);
    glVertex2f(30, 100);
    glVertex2f(970, 100);
    glEnd();

    // "VIP" label on the reserved slot
    setBlendedColor(0.9f, 0.8f, 0.1f, 0.5f, 0.45f, 0.05f);
    drawText("VIP", slotCentreX[vipParkingSlot], 112, GLUT_BITMAP_HELVETICA_12);

    for (int i = 0; i < parkingSlotCount; i++)
    {
        if (!slotIsOccupied[i] && i != vipParkingSlot)
        {
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            glColor4f(0.9f, 0.9f, 0.2f, 0.2f);
            float lx = slotCentreX[i];
            glBegin(GL_LINES);
            glVertex2f(lx - 18, 105);
            glVertex2f(lx + 18, 205);
            glVertex2f(lx - 18, 140);
            glVertex2f(lx + 18, 210);
            glEnd();
            glDisable(GL_BLEND);
        }
    }

    // Draw occupied civilian cars
    if (seasonState != 2)
    {
        for (int i = 0; i < parkingSlotCount; i++)
        {
            if (slotIsOccupied[i])
            {
                drawParkedCar(slotCentreX[i], slotBaseY,
                              civilianCarColor[i][0], civilianCarColor[i][1], civilianCarColor[i][2]);
            }
        }
    }
    else
    {
        // Rainy: all civilian slots empty
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glColor4f(0.7f, 0.8f, 1.0f, 0.15f);
        for (int i = 0; i < parkingSlotCount; i++)
        {
            if (i == vipParkingSlot)
                continue;
            float lx = slotCentreX[i];
            glBegin(GL_LINES);
            glVertex2f(lx - 18, 105);
            glVertex2f(lx + 18, 205);
            glVertex2f(lx - 18, 140);
            glVertex2f(lx + 18, 210);
            glVertex2f(lx - 18, 170);
            glVertex2f(lx + 5, 210);
            glEnd();
        }
        glDisable(GL_BLEND);
    }
}

// Restaurant trees
void drawPalmTree(float x, float baseY)
{
    // Trunk
    setBlendedColor(0.55f, 0.38f, 0.15f, 0.22f, 0.14f, 0.06f);
    glBegin(GL_POLYGON);
    glVertex2f(x - 5, baseY);
    glVertex2f(x + 5, baseY);
    glVertex2f(x + 3, baseY + 90);
    glVertex2f(x - 3, baseY + 90);
    glEnd();
    setBlendedColor(0.25f, 0.65f, 0.18f, 0.08f, 0.22f, 0.06f);
    float angles[] = {-80, -50, -20, 10, 40, 70, 100};
    for (int i = 0; i < 7; i++)
    {
        float a = angles[i] * degreesToRadians;
        float lx = x + cosf(a) * 55, ly = baseY + 90 + sinf(a) * 30;
        glBegin(GL_TRIANGLES);
        glVertex2f(x, baseY + 90);
        glVertex2f(lx - cosf(a + PI / 2) * 5, ly - sinf(a + PI / 2) * 5);
        glVertex2f(lx + cosf(a + PI / 2) * 5, ly + sinf(a + PI / 2) * 5);
        glEnd();
    }
    // Coconut
    setBlendedColor(0.45f, 0.28f, 0.08f, 0.18f, 0.10f, 0.03f);
    drawEllipse(x - 5, baseY + 88, 5, 5);
    drawEllipse(x + 4, baseY + 85, 4, 4);
    drawEllipse(x, baseY + 92, 4, 4);
}

void drawTopiaryTree(float x, float baseY)
{
    // Thin straight trunk
    setBlendedColor(0.40f, 0.25f, 0.08f, 0.15f, 0.09f, 0.03f);
    drawRect(x - 3, baseY, 6, 55);
    // Three stacked green balls
    float ballY[3] = {baseY + 50, baseY + 72, baseY + 90};
    float ballR[3] = {18, 15, 12};
    for (int i = 0; i < 3; i++)
    {
        setBlendedColor(0.15f, 0.50f + i * 0.05f, 0.15f, 0.05f, 0.18f, 0.05f);
        drawEllipse(x, ballY[i], ballR[i], ballR[i] * 0.9f);
        // Darker shadow on left
        setBlendedColor(0.10f, 0.35f, 0.10f, 0.04f, 0.12f, 0.04f);
        drawEllipse(x - ballR[i] * 0.3f, ballY[i] - ballR[i] * 0.1f, ballR[i] * 0.5f, ballR[i] * 0.45f);
    }
}

void drawBillboard()
{
    setBlendedColor(0.38f, 0.25f, 0.12f, 0.15f, 0.10f, 0.05f);
    drawRect(28, 215, 8, 220);
    drawRect(68, 215, 8, 220);
    setBlendedColor(0.20f, 0.14f, 0.08f, 0.08f, 0.05f, 0.03f);
    drawRect(8, 358, 96, 84);
    // Face colour
    if (seasonState == 2)
        glColor3f(0.22f, 0.28f, 0.20f);
    else if (isNight)
        glColor3f(0.08f, 0.08f, 0.22f);
    else
        glColor3f(1.00f, 0.95f, 0.75f);
    drawRect(10, 360, 92, 80);
    // Border
    if (seasonState == 2)
        glColor3f(0.45f, 0.65f, 0.40f);
    else if (isNight)
        glColor3f(0.65f, 0.65f, 1.00f);
    else
        glColor3f(0.85f, 0.55f, 0.10f);
    glLineWidth(3.0f);
    glBegin(GL_LINE_LOOP);
    glVertex2f(10, 360);
    glVertex2f(102, 360);
    glVertex2f(102, 440);
    glVertex2f(10, 440);
    glEnd();
    glLineWidth(1.2f);
    glBegin(GL_LINE_LOOP);
    glVertex2f(14, 364);
    glVertex2f(98, 364);
    glVertex2f(98, 436);
    glVertex2f(14, 436);
    glEnd();
    // Icon
    if (seasonState == 2)
    {
        glColor3f(0.55f, 0.80f, 1.00f);
        glBegin(GL_POLYGON);
        for (int i = 0; i < 360; i++)
        {
            float r = i * degreesToRadians;
            glVertex2f(56 + cosf(r) * 6, 425 + sinf(r) * 5);
        }
        glEnd();
        glBegin(GL_TRIANGLES);
        glVertex2f(50, 430);
        glVertex2f(62, 430);
        glVertex2f(56, 440);
        glEnd();
    }
    else if (isNight)
    {
        glColor3f(0.95f, 0.95f, 0.70f);
        drawEllipse(56, 425, 7, 7);
        glColor3f(0.08f, 0.08f, 0.22f);
        drawEllipse(59, 426, 5.5f, 5.5f);
        glColor3f(1.0f, 1.0f, 0.80f);
        glPointSize(3.0f);
        glBegin(GL_POINTS);
        glVertex2f(68, 430);
        glVertex2f(71, 423);
        glVertex2f(65, 418);
        glEnd();
    }
    else
    {
        glColor3f(1.0f, 0.80f, 0.10f);
        drawEllipse(56, 425, 7, 7);
        glLineWidth(1.5f);
        glBegin(GL_LINES);
        for (int i = 0; i < 8; i++)
        {
            float a = i * 45.0f * degreesToRadians;
            glVertex2f(56 + cosf(a) * 9, 425 + sinf(a) * 9);
            glVertex2f(56 + cosf(a) * 13, 425 + sinf(a) * 13);
        }
        glEnd();
    }
    // Text
    if (seasonState == 2)
    {
        glColor3f(0.75f, 0.95f, 0.65f);
        drawText("KHICHURI", 56, 410, GLUT_BITMAP_HELVETICA_12);
        drawText("TIME!", 56, 396, GLUT_BITMAP_HELVETICA_12);
        glColor3f(0.55f, 0.80f, 0.50f);
        drawText("Stay warm :)", 56, 381, GLUT_BITMAP_HELVETICA_12);
    }
    else if (isNight)
    {
        glColor3f(1.00f, 0.92f, 0.60f);
        drawText("DINNER", 56, 410, GLUT_BITMAP_HELVETICA_12);
        drawText("TIME!", 56, 396, GLUT_BITMAP_HELVETICA_12);
        glColor3f(0.70f, 0.75f, 1.00f);
        drawText("6pm - 10pm", 56, 381, GLUT_BITMAP_HELVETICA_12);
    }
    else
    {
        glColor3f(0.55f, 0.25f, 0.02f);
        drawText("BREAKFAST", 56, 410, GLUT_BITMAP_HELVETICA_12);
        drawText("TIME!", 56, 396, GLUT_BITMAP_HELVETICA_12);
        glColor3f(0.72f, 0.40f, 0.05f);
        drawText("7am - 11am", 56, 381, GLUT_BITMAP_HELVETICA_12);
    }
    if (isNight || seasonState == 2)
    {
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        glColor4f(isNight ? 0.35f : 0.30f, isNight ? 0.35f : 0.70f, isNight ? 1.0f : 0.30f, 0.09f);
        drawRect(4, 356, 104, 88);
        glDisable(GL_BLEND);
    }
}

void drawRestaurantDoor()
{
    // Door frame / archway background
    setBlendedColor(0.05f, 0.05f, 0.05f, 0.02f, 0.02f, 0.02f);
    drawRect(450, 215, 100, 100);
    // Transom window above (fixed glass)
    if (isNight)
        glColor3f(0.95f, 0.90f, 0.55f);
    else
        glColor3f(0.55f, 0.80f, 0.90f);
    drawRect(452, 295, 96, 18);

    // Left sliding panel (slides LEFT by restaurantDoorOffset)
    glPushMatrix();
    glTranslatef(-restaurantDoorOffset, 0, 0);
    setBlendedColor(0.62f, 0.78f, 0.85f, 0.30f, 0.35f, 0.42f); // glass
    drawRect(450, 215, 48, 80);
    // Frame
    setBlendedColor(0.55f, 0.55f, 0.52f, 0.20f, 0.20f, 0.18f);
    drawRect(450, 215, 3, 80);
    drawRect(450, 215, 48, 3);
    drawRect(450, 292, 48, 3);
    drawRect(495, 215, 3, 80);
    // Handle
    setBlendedColor(0.75f, 0.65f, 0.15f, 0.35f, 0.28f, 0.06f);
    drawRect(488, 248, 3, 12);
    glPopMatrix();

    // Right sliding panel 
    glPushMatrix();
    glTranslatef(restaurantDoorOffset, 0, 0);
    setBlendedColor(0.62f, 0.78f, 0.85f, 0.30f, 0.35f, 0.42f);
    drawRect(502, 215, 48, 80);
    setBlendedColor(0.55f, 0.55f, 0.52f, 0.20f, 0.20f, 0.18f);
    drawRect(502, 215, 3, 80);
    drawRect(502, 215, 48, 3);
    drawRect(502, 292, 48, 3);
    drawRect(547, 215, 3, 80);
    setBlendedColor(0.75f, 0.65f, 0.15f, 0.35f, 0.28f, 0.06f);
    drawRect(509, 248, 3, 12);
    glPopMatrix();
}

// A large rectangular restaurant window with awning
void drawRestaurantWindow(float x, float y, float w, float h)
{
    // Glass pane
    if (isNight)
        glColor3f(0.9f, 0.85f, 0.5f);
    else
        glColor3f(0.55f, 0.80f, 0.88f);
    drawRect(x, y, w, h);
    // Frame
    setBlendedColor(0.30f, 0.20f, 0.10f, 0.12f, 0.08f, 0.04f);
    glLineWidth(3.0f);
    glBegin(GL_LINE_LOOP);
    glVertex2f(x, y);
    glVertex2f(x + w, y);
    glVertex2f(x + w, y + h);
    glVertex2f(x, y + h);
    glEnd();
    // Mullion (cross-bar)
    glLineWidth(2.0f);
    glBegin(GL_LINES);
    glVertex2f(x + w / 2, y);
    glVertex2f(x + w / 2, y + h);
    glEnd();
    // Awning above window
    setBlendedColor(0.75f, 0.10f, 0.10f, 0.35f, 0.04f, 0.04f);
    glBegin(GL_POLYGON);
    glVertex2f(x - 5, y + h);
    glVertex2f(x + w + 5, y + h);
    glVertex2f(x + w + 5, y + h + 8);
    glVertex2f(x - 5, y + h + 8);
    glEnd();
    // Awning scallop edge
    setBlendedColor(0.60f, 0.08f, 0.08f, 0.28f, 0.03f, 0.03f);
    int scallops = (int)(w / 18) + 1;
    for (int i = 0; i < scallops; i++)
    {
        float sx = x - 5 + i * 18;
        drawHalfEllipse(sx + 9, y + h, 9, 6);
    }
}

void drawRestaurantBuilding()
{
    // Main body 
    setBlendedColor(0.88f, 0.82f, 0.72f, 0.44f, 0.40f, 0.34f); // warm sandstone
    drawRect(120, 215, 760, 290);

    // Second storey setback 
    setBlendedColor(0.82f, 0.76f, 0.66f, 0.40f, 0.36f, 0.30f);
    drawRect(180, 415, 640, 90);

    // Flat roof parapet 
    setBlendedColor(0.35f, 0.25f, 0.18f, 0.12f, 0.08f, 0.06f);
    drawRect(175, 500, 650, 18);
    setBlendedColor(0.32f, 0.22f, 0.16f, 0.10f, 0.07f, 0.05f);
    for (int i = 0; i < 14; i++)
        drawRect(180 + i * 46, 518, 28, 14);

    setBlendedColor(0.90f, 0.75f, 0.10f, 0.60f, 0.50f, 0.05f);
    drawRect(330, 504, 340, 22);
    setBlendedColor(0.15f, 0.08f, 0.04f, 0.06f, 0.03f, 0.02f);
    drawText("PIZZABURG", 500, 510, GLUT_BITMAP_HELVETICA_12);


    setBlendedColor(0.65f, 0.55f, 0.42f, 0.25f, 0.20f, 0.15f);
    drawRect(120, 410, 760, 8);

    // Ground floor windows 
    drawRestaurantWindow(140, 250, 110, 120);
    drawRestaurantWindow(270, 250, 110, 120);
    drawRestaurantWindow(620, 250, 110, 120);
    drawRestaurantWindow(750, 250, 110, 120);

    // Second storey 
    drawRestaurantWindow(195, 430, 100, 55);
    drawRestaurantWindow(310, 430, 100, 55);
    drawRestaurantWindow(590, 430, 100, 55);
    drawRestaurantWindow(705, 430, 100, 55);

    // Entrance portico surround
    setBlendedColor(0.42f, 0.32f, 0.20f, 0.16f, 0.12f, 0.08f);
    drawRect(440, 215, 120, 110); 
    setBlendedColor(0.88f, 0.82f, 0.72f, 0.44f, 0.40f, 0.34f);
    drawRect(450, 215, 100, 100); 

    //  Sliding door 
    drawRestaurantDoor();  

    // Entrance step
    setBlendedColor(0.60f, 0.55f, 0.48f, 0.22f, 0.20f, 0.17f);
    drawRect(438, 207, 124, 10);
    drawRect(444, 200, 112, 9);

    //  Two decorative columns flanking entrance
    setBlendedColor(0.80f, 0.78f, 0.72f, 0.38f, 0.36f, 0.32f);
    drawRect(430, 215, 14, 150); // left column
    drawRect(556, 215, 14, 150); // right column
    // Column capitals
    setBlendedColor(0.70f, 0.68f, 0.62f, 0.30f, 0.28f, 0.24f);
    drawRect(426, 355, 22, 8);
    drawRect(552, 355, 22, 8);
    drawRect(426, 215, 22, 8);
    drawRect(552, 215, 22, 8);

    // ── Small decorative lanterns beside entrance ──
    if (isNight)
    {
        glColor3f(1.0f, 0.95f, 0.6f);
        drawEllipse(440, 340, 6, 9);
        drawEllipse(560, 340, 6, 9);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        glColor4f(1.0f, 0.9f, 0.4f, 0.3f);
        drawEllipse(440, 340, 22, 22);
        drawEllipse(560, 340, 22, 22);
        glDisable(GL_BLEND);
    }
    else
    {
        setBlendedColor(0.30f, 0.25f, 0.15f, 0.10f, 0.08f, 0.04f);
        drawRect(437, 315, 6, 30);
        drawRect(557, 315, 6, 30);
        setBlendedColor(0.55f, 0.50f, 0.35f, 0.22f, 0.20f, 0.14f);
        drawEllipse(440, 345, 8, 10);
        drawEllipse(560, 345, 8, 10);
    }
    drawBillboard();
}

// Leave Button Hint
void drawLeaveHint()
{
    if (restaurantArrivalStep != 7)
        return;
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(0, 0, 0, 0.55f);
    drawRect(330, 50, 340, 38);
    glDisable(GL_BLEND);
    glColor3f(1.0f, 1.0f, 0.7f);
    drawText("Press L to leave the restaurant", 500, 63, GLUT_BITMAP_HELVETICA_12);
}

// SCENE 4 — OFFICE DRAW HELPERS

// Curtain-wall office window with proper grid
void drawOfficeWindow(float x, float y, float w, float h, int cols = 3, int rows = 2)
{
    if (isNight)
        glColor3f(0.88f, 0.90f, 0.55f);
    else
        glColor3f(0.52f, 0.70f, 0.88f);
    drawRect(x, y, w, h);
    setBlendedColor(0.32f, 0.34f, 0.40f, 0.14f, 0.14f, 0.16f);
    glLineWidth(1.2f);
    for (int c = 1; c < cols; c++)
    {
        float lx = x + c * (w / cols);
        glBegin(GL_LINES);
        glVertex2f(lx, y);
        glVertex2f(lx, y + h);
        glEnd();
    }
    for (int r = 1; r < rows; r++)
    {
        float ly = y + r * (h / rows);
        glBegin(GL_LINES);
        glVertex2f(x, ly);
        glVertex2f(x + w, ly);
        glEnd();
    }
    setBlendedColor(0.28f, 0.30f, 0.36f, 0.10f, 0.10f, 0.12f);
    glLineWidth(2.0f);
    glBegin(GL_LINE_LOOP);
    glVertex2f(x, y);
    glVertex2f(x + w, y);
    glVertex2f(x + w, y + h);
    glVertex2f(x, y + h);
    glEnd();
}

// Left surface parking lot (x 5..275, y 100..180) with 3 bays + VIP slot
void drawOfficeLeftParking()
{
    // Lot surface
    setBlendedColor(0.48f, 0.48f, 0.46f, 0.22f, 0.22f, 0.20f);
    drawRect(5, 100, 270, 78);

    // Driveway entrance from road: gap at bottom-left, marked with yellow lines
    setBlendedColor(0.80f, 0.72f, 0.10f, 0.45f, 0.40f, 0.05f);
    glLineWidth(2.0f);
    glBegin(GL_LINES);
    glVertex2f(5, 100);
    glVertex2f(5, 78);
    glEnd();
    glBegin(GL_LINES);
    glVertex2f(95, 100);
    glVertex2f(95, 78);
    glEnd();

    // Bay dividers
    setBlendedColor(0.82f, 0.82f, 0.80f, 0.38f, 0.38f, 0.36f);
    glLineWidth(1.8f);
    float bx[4] = {5, 95, 185, 275};
    for (int i = 0; i < 4; i++)
    {
        glBegin(GL_LINES);
        glVertex2f(bx[i], 100);
        glVertex2f(bx[i], 178);
        glEnd();
    }
    // Front stop line
    glBegin(GL_LINES);
    glVertex2f(5, 178);
    glVertex2f(275, 178);
    glEnd();
    glBegin(GL_LINES);
    glVertex2f(5, 100);
    glVertex2f(275, 100);
    glEnd();

    // VIP label on slot 0 (leftmost, x=5..95, centre=50)
    setBlendedColor(0.9f, 0.8f, 0.1f, 0.5f, 0.45f, 0.05f);
    drawText("VIP", 50, 107, GLUT_BITMAP_HELVETICA_12);

    if (seasonState != 2)
    {
        drawParkedCar(140, 110, 0.15f, 0.35f, 0.70f);
        drawParkedCar(230, 110, 0.10f, 0.48f, 0.12f);
    }
}

// Right surface parking lot (x 725..995, y 100..180) with 3 bays
void drawOfficeRightParking()
{
    // Lot surface
    setBlendedColor(0.48f, 0.48f, 0.46f, 0.22f, 0.22f, 0.20f);
    drawRect(725, 100, 270, 78);

    // Driveway gap at right side
    setBlendedColor(0.80f, 0.72f, 0.10f, 0.45f, 0.40f, 0.05f);
    glLineWidth(2.0f);
    glBegin(GL_LINES);
    glVertex2f(905, 100);
    glVertex2f(905, 78);
    glEnd();
    glBegin(GL_LINES);
    glVertex2f(995, 100);
    glVertex2f(995, 78);
    glEnd();

    // 3 bay dividers
    setBlendedColor(0.82f, 0.82f, 0.80f, 0.38f, 0.38f, 0.36f);
    glLineWidth(1.8f);
    float bx[4] = {725, 815, 905, 995};
    for (int i = 0; i < 4; i++)
    {
        glBegin(GL_LINES);
        glVertex2f(bx[i], 100);
        glVertex2f(bx[i], 178);
        glEnd();
    }
    glBegin(GL_LINES);
    glVertex2f(725, 178);
    glVertex2f(995, 178);
    glEnd();
    glBegin(GL_LINES);
    glVertex2f(725, 100);
    glVertex2f(995, 100);
    glEnd();

    // Parked civilian cars in slot 0 (cx=770) and slot 2 (cx=950)
    if (seasonState != 2)
    {
        drawParkedCar(770, 110, 0.62f, 0.15f, 0.12f);
        drawParkedCar(950, 110, 0.55f, 0.38f, 0.05f);
    }
}

// Office lobby sliding doors (x 462..538, bottom y=210)
void drawOfficeDoor()
{
    // Door surround / frame background
    setBlendedColor(0.20f, 0.22f, 0.28f, 0.08f, 0.09f, 0.12f);
    drawRect(455, 210, 90, 70);

    // Transom glass above door panels
    if (isNight)
        glColor3f(0.92f, 0.90f, 0.55f);
    else
        glColor3f(0.52f, 0.72f, 0.88f);
    drawRect(457, 262, 86, 16);

    // Left sliding panel
    glPushMatrix();
    glTranslatef(-officeDoorOffset, 0, 0);
    setBlendedColor(0.58f, 0.74f, 0.86f, 0.28f, 0.32f, 0.40f);
    drawRect(455, 210, 43, 52);
    setBlendedColor(0.38f, 0.40f, 0.46f, 0.14f, 0.14f, 0.16f);
    drawRect(455, 210, 2, 52);
    drawRect(455, 210, 43, 2);
    drawRect(455, 260, 43, 2);
    drawRect(496, 210, 2, 52);
    // Handle
    setBlendedColor(0.72f, 0.62f, 0.18f, 0.32f, 0.26f, 0.07f);
    drawRect(490, 233, 2, 12);
    glPopMatrix();

    // Right sliding panel
    glPushMatrix();
    glTranslatef(officeDoorOffset, 0, 0);
    setBlendedColor(0.58f, 0.74f, 0.86f, 0.28f, 0.32f, 0.40f);
    drawRect(502, 210, 43, 52);
    setBlendedColor(0.38f, 0.40f, 0.46f, 0.14f, 0.14f, 0.16f);
    drawRect(502, 210, 2, 52);
    drawRect(502, 210, 43, 2);
    drawRect(502, 260, 43, 2);
    drawRect(543, 210, 2, 52);
    setBlendedColor(0.72f, 0.62f, 0.18f, 0.32f, 0.26f, 0.07f);
    drawRect(506, 233, 2, 12);
    glPopMatrix();
}

void drawOfficeBuilding()
{
    // GROUND FLOOR 
    setBlendedColor(0.60f, 0.63f, 0.68f, 0.26f, 0.27f, 0.30f);
    drawRect(280, 180, 440, 125);

    // Podium 
    setBlendedColor(0.38f, 0.40f, 0.46f, 0.14f, 0.15f, 0.18f);
    drawRect(280, 300, 440, 8);

    // Left wing windows 
    drawOfficeWindow(292, 195, 68, 90, 2, 3);
    drawOfficeWindow(368, 195, 68, 90, 2, 3);
    // Right wing windows 
    drawOfficeWindow(565, 195, 68, 90, 2, 3);
    drawOfficeWindow(641, 195, 68, 90, 2, 3);

    // Entrance portico surround
    setBlendedColor(0.28f, 0.30f, 0.36f, 0.10f, 0.11f, 0.14f);
    drawRect(445, 180, 110, 130); 
    setBlendedColor(0.60f, 0.63f, 0.68f, 0.26f, 0.27f, 0.30f);
    drawRect(452, 180, 96, 120); 

    // Sliding lobby door (over cut-out)
    drawOfficeDoor();

    // Entrance steps
    setBlendedColor(0.52f, 0.54f, 0.58f, 0.20f, 0.20f, 0.22f);
    drawRect(444, 202, 112, 10);
    drawRect(450, 194, 100, 10);

    // Two slim columns flanking entrance
    setBlendedColor(0.70f, 0.72f, 0.76f, 0.28f, 0.29f, 0.32f);
    drawRect(440, 180, 12, 140);
    drawRect(548, 180, 12, 140);
    // Column caps
    setBlendedColor(0.55f, 0.58f, 0.64f, 0.22f, 0.23f, 0.26f);
    drawRect(437, 315, 18, 7);
    drawRect(545, 315, 18, 7);
    drawRect(437, 180, 18, 7);
    drawRect(545, 180, 18, 7);

    // MAIN TOWER  
    setBlendedColor(0.50f, 0.54f, 0.62f, 0.20f, 0.22f, 0.28f);
    drawRect(310, 308, 380, 232);

    for (int row = 0; row < 5; row++)
    {
        float wy = 316 + row * 46;
        for (int col = 0; col < 4; col++)
        {
            float wx = 318 + col * 90;
            drawOfficeWindow(wx, wy, 80, 36, 3, 2);
        }
    }

    // Horizontal spandrel bands between window rows
    setBlendedColor(0.40f, 0.43f, 0.50f, 0.16f, 0.17f, 0.20f);
    for (int row = 0; row < 4; row++)
    {
        float sy = 352 + row * 46;
        drawRect(310, sy, 380, 10);
    }

    // UPPER SETBACK 
    setBlendedColor(0.46f, 0.50f, 0.58f, 0.18f, 0.20f, 0.26f);
    drawRect(340, 540, 320, 80);

    // Setback spandrel band at base
    setBlendedColor(0.36f, 0.39f, 0.46f, 0.13f, 0.14f, 0.18f);
    drawRect(340, 538, 320, 8);

    // Windows: 3 columns x 2 rows
    for (int row = 0; row < 2; row++)
    {
        float wy = 550 + row * 35;
        for (int col = 0; col < 3; col++)
        {
            float wx = 352 + col * 100;
            drawOfficeWindow(wx, wy, 86, 28, 3, 1);
        }
    }

    // CROWN 
    setBlendedColor(0.34f, 0.36f, 0.44f, 0.12f, 0.13f, 0.18f);
    drawRect(370, 620, 260, 28);

    setBlendedColor(0.55f, 0.65f, 0.90f, 0.30f, 0.38f, 0.60f);
    drawRect(370, 644, 260, 4);

    // Antenna 
    setBlendedColor(0.26f, 0.28f, 0.36f, 0.09f, 0.10f, 0.14f);
    drawRect(498, 648, 4, 50);

    // Aircraft warning light 
    if (isNight)
    {
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        glColor4f(1.0f, 0.25f, 0.25f, 0.85f);
        drawEllipse(500, 698, 4, 4);
        glColor4f(1.0f, 0.25f, 0.25f, 0.22f);
        drawEllipse(500, 698, 12, 12);
        glDisable(GL_BLEND);
    }

    // Building name sign 
    setBlendedColor(0.88f, 0.92f, 1.00f, 0.70f, 0.75f, 0.88f);
    drawText("NEXUS TOWER", 500, 628, GLUT_BITMAP_HELVETICA_12);

    // Night glow 
    if (isNight)
    {
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        glColor4f(0.4f, 0.5f, 1.0f, 0.05f);
        drawRect(280, 180, 440, 460);
        glDisable(GL_BLEND);
    }

    // Entrance lanterns 
    setBlendedColor(0.42f, 0.44f, 0.50f, 0.16f, 0.17f, 0.20f);
    drawRect(424, 180, 7, 20);
    drawEllipse(427, 201, 5, 5);
    drawRect(569, 180, 7, 20);
    drawEllipse(573, 201, 5, 5);
    if (isNight)
    {
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        glColor4f(0.7f, 0.82f, 1.0f, 0.35f);
        drawEllipse(427, 201, 15, 15);
        drawEllipse(573, 201, 15, 15);
        glDisable(GL_BLEND);
    }

    // Canopy 
    setBlendedColor(0.28f, 0.30f, 0.36f, 0.10f, 0.11f, 0.14f);
    drawRect(432, 298, 136, 7);
    glLineWidth(1.5f);
    glBegin(GL_LINES);
    glVertex2f(440, 298);
    glVertex2f(452, 210);
    glVertex2f(560, 298);
    glVertex2f(548, 210);
    glEnd();
}

//  Office leave hint 
// Forward declarations 
void drawSpeedOverlay();
void arrowKeyHandler(int key, int x, int y);

void drawOfficeExitHint()
{
    if (officeArrivalStep != 5)
        return;
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(0, 0, 0, 0.55f);
    drawRect(310, 50, 380, 38);
    glDisable(GL_BLEND);
    glColor3f(0.8f, 0.9f, 1.0f);
    drawText("Press E to leave the office", 500, 63, GLUT_BITMAP_HELVETICA_12);
}

// OFFICE Background

void drawOfficeFountain(float cx, float cy)
{
    setBlendedColor(0.62f, 0.60f, 0.56f, 0.28f, 0.26f, 0.24f);
    drawEllipse(cx, cy, 28, 10);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(0.30f, 0.62f, 0.85f, 0.70f);
    drawEllipse(cx, cy, 23, 8);
    setBlendedColor(0.70f, 0.68f, 0.64f, 0.32f, 0.30f, 0.28f);
    drawEllipse(cx, cy, 14, 5);
    setBlendedColor(0.68f, 0.66f, 0.62f, 0.30f, 0.28f, 0.26f);
    drawRect(cx - 4, cy - 2, 8, 18);
    setBlendedColor(0.72f, 0.70f, 0.66f, 0.34f, 0.32f, 0.30f);
    drawEllipse(cx, cy + 18, 10, 4);
    glColor4f(0.55f, 0.82f, 1.0f, 0.55f);
    drawEllipse(cx, cy + 18, 6, 2.5f);
    glColor4f(0.60f, 0.88f, 1.0f, 0.35f);
    glLineWidth(1.0f);
    glBegin(GL_LINES);
    glVertex2f(cx - 14, cy - 1);
    glVertex2f(cx - 6, cy + 1);
    glVertex2f(cx + 5, cy - 2);
    glVertex2f(cx + 16, cy);
    glVertex2f(cx - 8, cy + 3);
    glVertex2f(cx + 8, cy + 2);
    glEnd();
    glDisable(GL_BLEND);
    setBlendedColor(0.48f, 0.46f, 0.42f, 0.20f, 0.18f, 0.16f);
    glLineWidth(1.8f);
    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < 360; i += 10)
    {
        float r = i * degreesToRadians;
        glVertex2f(cx + cosf(r) * 28, cy + sinf(r) * 10);
    }
    glEnd();
}

void drawOfficeBench(float cx, float by)
{
    setBlendedColor(0.35f, 0.22f, 0.10f, 0.14f, 0.08f, 0.03f);
    drawRect(cx - 22, by, 6, 14);
    drawRect(cx + 16, by, 6, 14);
    setBlendedColor(0.52f, 0.33f, 0.14f, 0.22f, 0.13f, 0.05f);
    drawRect(cx - 26, by + 13, 52, 5);
    setBlendedColor(0.58f, 0.38f, 0.16f, 0.25f, 0.15f, 0.06f);
    drawRect(cx - 26, by + 10, 52, 4);
    drawRect(cx - 26, by + 7, 52, 4);
    setBlendedColor(0.35f, 0.22f, 0.10f, 0.14f, 0.08f, 0.03f);
    drawRect(cx - 20, by + 17, 4, 16);
    drawRect(cx + 16, by + 17, 4, 16);
    setBlendedColor(0.52f, 0.33f, 0.14f, 0.22f, 0.13f, 0.05f);
    drawRect(cx - 24, by + 29, 48, 5);
    setBlendedColor(0.58f, 0.38f, 0.16f, 0.25f, 0.15f, 0.06f);
    drawRect(cx - 24, by + 24, 48, 4);
    // Armrests
    setBlendedColor(0.45f, 0.28f, 0.11f, 0.18f, 0.10f, 0.04f);
    drawRect(cx - 28, by + 16, 8, 3);
    drawRect(cx + 20, by + 16, 8, 3);
}

//  Office tree 
void drawOfficeRoundTree(float cx, float by)
{
    // Trunk
    setBlendedColor(0.38f, 0.23f, 0.09f, 0.15f, 0.09f, 0.03f);
    drawRect(cx - 5, by, 10, 38);
    // Dark shadow under canopy
    setBlendedColor(0.12f, 0.32f, 0.10f, 0.04f, 0.12f, 0.03f);
    drawEllipse(cx, by + 48, 34, 14);
    // Main canopy mass
    setBlendedColor(0.22f, 0.56f, 0.18f, 0.08f, 0.20f, 0.06f);
    drawEllipse(cx, by + 55, 30, 22);
    // Secondary lighter lobe (gives depth)
    setBlendedColor(0.30f, 0.68f, 0.24f, 0.10f, 0.26f, 0.08f);
    drawEllipse(cx - 10, by + 62, 22, 16);
    // Top highlight lobe
    setBlendedColor(0.36f, 0.76f, 0.28f, 0.14f, 0.30f, 0.10f);
    drawEllipse(cx + 6, by + 68, 16, 12);
}

void drawOfficePlaza()
{
    setBlendedColor(0.30f, 0.62f, 0.22f, 0.10f, 0.24f, 0.07f);
    drawRect(0, 176, 1000, 24);
    setBlendedColor(0.22f, 0.50f, 0.16f, 0.08f, 0.20f, 0.05f);
    drawRect(0, 176, 1000, 10);

    // LEFT side ground area 
    setBlendedColor(0.30f, 0.62f, 0.22f, 0.10f, 0.24f, 0.07f);
    drawRect(0, 186, 310, 164);
    // Stone path connecting to pavement
    setBlendedColor(0.62f, 0.60f, 0.56f, 0.26f, 0.24f, 0.22f);
    drawRect(210, 176, 70, 14);

    // RIGHT side ground area  
    setBlendedColor(0.30f, 0.62f, 0.22f, 0.10f, 0.24f, 0.07f);
    drawRect(690, 186, 310, 164);
    setBlendedColor(0.62f, 0.60f, 0.56f, 0.26f, 0.24f, 0.22f);
    drawRect(720, 176, 70, 14);

    // Trees on left side 
    drawOfficeRoundTree(60, 245);  
    drawOfficeRoundTree(160, 255); 
    drawOfficeRoundTree(235, 248); 

    // Trees on right side 
    drawOfficeRoundTree(765, 248); 
    drawOfficeRoundTree(840, 255); 
    drawOfficeRoundTree(940, 245); 

    // Fountains 
    drawOfficeFountain(130, 215); // left fountain
    drawOfficeFountain(870, 215); // right fountain

    // Benches 
    drawOfficeBench(65, 195);  // left bench, left side
    drawOfficeBench(185, 195); // right bench, left side
    drawOfficeBench(815, 195); // left bench, right side
    drawOfficeBench(935, 195); // right bench, right side
}

void drawOfficeGarden()
{
    // Left garden bed 
    setBlendedColor(0.32f, 0.22f, 0.10f, 0.14f, 0.09f, 0.04f);
    drawRect(282, 178, 155, 22);
    setBlendedColor(0.20f, 0.52f, 0.18f, 0.08f, 0.22f, 0.06f);
    drawRect(282, 178, 155, 10);
    setBlendedColor(0.42f, 0.38f, 0.32f, 0.18f, 0.15f, 0.12f);
    drawRect(282, 178, 155, 4);
    drawBush(315, 192, 13);
    drawBush(355, 190, 11);
    drawBush(395, 192, 12);
    drawBush(428, 190, 10);

    // Right garden bed 
    setBlendedColor(0.32f, 0.22f, 0.10f, 0.14f, 0.09f, 0.04f);
    drawRect(563, 178, 155, 22);
    setBlendedColor(0.20f, 0.52f, 0.18f, 0.08f, 0.22f, 0.06f);
    drawRect(563, 178, 155, 10);
    setBlendedColor(0.42f, 0.38f, 0.32f, 0.18f, 0.15f, 0.12f);
    drawRect(563, 178, 155, 4);
    // Bushes inside right bed
    drawBush(572, 190, 10);
    drawBush(605, 192, 12);
    drawBush(645, 190, 11);
    drawBush(685, 192, 13);
}

void drawOfficeScene()
{
    glClear(GL_COLOR_BUFFER_BIT);
    glLoadIdentity();
    drawSkyBackground();
    drawBirds();

    // Wide pavement
    setBlendedColor(0.60f, 0.60f, 0.58f, 0.24f, 0.24f, 0.22f);
    drawRect(0, 100, 1000, 80);

    // Plaza tile grid 
    setBlendedColor(0.53f, 0.53f, 0.51f, 0.20f, 0.20f, 0.18f);
    glLineWidth(0.8f);
    for (int gx = 0; gx < 1000; gx += 50)
    {
        glBegin(GL_LINES);
        glVertex2f((float)gx, 100);
        glVertex2f((float)gx, 180);
        glEnd();
    }
    for (int gy = 100; gy <= 180; gy += 40)
    {
        glBegin(GL_LINES);
        glVertex2f(0, (float)gy);
        glVertex2f(1000, (float)gy);
        glEnd();
    }

    // Side ground areas with trees, fountains, benches 
    drawOfficePlaza();

    // Parking lots 
    drawOfficeLeftParking();
    drawOfficeRightParking();

    // Road 
    setBlendedColor(0.15f, 0.15f, 0.15f, 0.08f, 0.08f, 0.08f);
    drawRect(0, 0, 1000, 100);
    setBlendedColor(0.80f, 0.80f, 0.80f, 0.30f, 0.30f, 0.30f);
    for (int i = 0; i < 1000; i += 70)
        drawRect((float)i, 48, 40, 4);

    // Office building 
    drawOfficeBuilding();

    // Garden beds 
    drawOfficeGarden();

    if (officeArrivalStep == 1 || officeArrivalStep == 2)
    {
        glPushMatrix();
        glTranslatef(officeCarX, officeCarY, 0);
        drawVipCarFacing(0);
        glPopMatrix();
    }
    else if (officeArrivalStep == 3)
    {
        glPushMatrix();
        glTranslatef(officeCarX, officeCarY, 0);
        drawVipCarFacing(1);
        glPopMatrix();
    }
    else if (officeArrivalStep == 4 || officeArrivalStep == 41 || officeArrivalStep == 42 ||
             officeArrivalStep == 5 || officeArrivalStep == 6 || officeArrivalStep == 61 || officeArrivalStep == 7)
    {
        drawParkedVipCar(officeVipSlotX, officeVipSlotY);
    }
    else if (officeArrivalStep == 71)
    {
        glPushMatrix();
        glTranslatef(officeCarX, officeCarY, 0);
        drawVipCarFacing(3);
        glPopMatrix();
    }
    else if (officeArrivalStep == 8)
    {
        glPushMatrix();
        glTranslatef(officeCarX, officeCarY, 0);
        drawVipCarFacing(0);
        glPopMatrix();
    }

    // Figure 
    drawVipFigureAt(officeFigureX, officeFigureY, officeFigureVisible);

    drawBus(officeBusX, 50);
    drawSedan(officeSedanX, 10);
    drawWeatherEffects(2);
    drawRain();
    drawOfficeExitHint();

    if (screenFade > 0.0f)
    {
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glColor4f(0, 0, 0, screenFade);
        drawRect(0, 0, 1000, 700);
        glDisable(GL_BLEND);
    }
    drawSpeedOverlay();
    glutSwapBuffers();
}

// SCENE 1/3 — DRIVING TRANSITION HELPERS
void drawMountain(float cx, float baseY, float w, float h)
{
    setBlendedColor(0.45f, 0.48f, 0.55f, 0.18f, 0.18f, 0.25f);
    glBegin(GL_POLYGON);
    glVertex2f(cx - w * 0.5f, baseY);
    glVertex2f(cx - w * 0.2f, baseY + h * 0.6f);
    glVertex2f(cx, baseY + h);
    glVertex2f(cx + w * 0.2f, baseY + h * 0.6f);
    glVertex2f(cx + w * 0.5f, baseY);
    glEnd();
    if (!isNight)
        glColor3f(0.92f, 0.95f, 1.0f);
    else
        glColor3f(0.55f, 0.58f, 0.65f);
    glBegin(GL_POLYGON);
    glVertex2f(cx - w * 0.07f, baseY + h * 0.75f);
    glVertex2f(cx, baseY + h);
    glVertex2f(cx + w * 0.07f, baseY + h * 0.75f);
    glEnd();
}
void drawRoundTree(float x, float baseY, float trunkH, float canopyR)
{
    setBlendedColor(0.40f, 0.25f, 0.08f, 0.18f, 0.10f, 0.04f);
    drawRect(x - 4, baseY, 8, trunkH);
    setBlendedColor(0.25f, 0.60f, 0.20f, 0.08f, 0.22f, 0.06f);
    drawEllipse(x, baseY + trunkH, canopyR, canopyR * 0.8f);
    setBlendedColor(0.30f, 0.70f, 0.25f, 0.10f, 0.28f, 0.08f);
    drawEllipse(x - canopyR * 0.3f, baseY + trunkH + canopyR * 0.2f, canopyR * 0.65f, canopyR * 0.55f);
}
void drawRoadPineTree(float x, float baseY, float h)
{
    setBlendedColor(0.38f, 0.22f, 0.08f, 0.15f, 0.08f, 0.03f);
    drawRect(x - 3, baseY, 6, h * 0.25f);
    setBlendedColor(0.18f, 0.50f, 0.22f, 0.06f, 0.18f, 0.07f);
    drawTriangle(x, baseY + h, x - h * 0.35f, baseY + h * 0.3f, x + h * 0.35f, baseY + h * 0.3f);
    setBlendedColor(0.22f, 0.58f, 0.26f, 0.08f, 0.22f, 0.09f);
    drawTriangle(x, baseY + h * 0.85f, x - h * 0.30f, baseY + h * 0.2f, x + h * 0.30f, baseY + h * 0.2f);
}
void drawPole(float x, float baseY)
{
    setBlendedColor(0.35f, 0.28f, 0.18f, 0.12f, 0.10f, 0.06f);
    drawRect(x - 2.5f, baseY, 5, 90);
    drawRect(x - 18, baseY + 72, 36, 4);
}
void drawDestinationButtons()
{
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(0, 0, 0, 0.45f);
    drawRect(120, 260, 760, 140);
    glDisable(GL_BLEND);
    glColor3f(1, 1, 0.85f);
    if (tripOrigin == 0)
        drawText("WHERE IS THE VIP HEADING?", 500, 375, GLUT_BITMAP_HELVETICA_18);
    else
        drawText("WHERE TO NEXT?", 500, 375, GLUT_BITMAP_HELVETICA_18);

    bool h1 = isHoveringButton1, h2 = isHoveringButton2;

    // Button 1
    if (tripOrigin == 0)
    {
        // Mansion -> Restaurant
        glColor3f(h1 ? 0.70f : 0.50f, h1 ? 0.45f : 0.28f, h1 ? 0.10f : 0.05f);
        drawRect(button1X, buttonY, buttonWidth, buttonHeight);
        glLineWidth(2.5f);
        glColor3f(1.0f, 0.7f, 0.3f);
        glBegin(GL_LINE_LOOP);
        glVertex2f(button1X, buttonY);
        glVertex2f(button1X + buttonWidth, buttonY);
        glVertex2f(button1X + buttonWidth, buttonY + buttonHeight);
        glVertex2f(button1X, buttonY + buttonHeight);
        glEnd();
        glColor3f(1, 1, 1);
        drawText("RESTAURANT", button1X + buttonWidth * 0.5f, buttonY + buttonHeight * 0.55f, GLUT_BITMAP_HELVETICA_18);
        glColor3f(1.0f, 0.85f, 0.6f);
        drawText("PIZZABURG", button1X + buttonWidth * 0.5f, buttonY + buttonHeight * 0.25f, GLUT_BITMAP_HELVETICA_12);
    }
    else if (tripOrigin == 2)
    {
        // Office -> Restaurant
        glColor3f(h1 ? 0.70f : 0.50f, h1 ? 0.45f : 0.28f, h1 ? 0.10f : 0.05f);
        drawRect(button1X, buttonY, buttonWidth, buttonHeight);
        glLineWidth(2.5f);
        glColor3f(1.0f, 0.7f, 0.3f);
        glBegin(GL_LINE_LOOP);
        glVertex2f(button1X, buttonY);
        glVertex2f(button1X + buttonWidth, buttonY);
        glVertex2f(button1X + buttonWidth, buttonY + buttonHeight);
        glVertex2f(button1X, buttonY + buttonHeight);
        glEnd();
        glColor3f(1, 1, 1);
        drawText("RESTAURANT", button1X + buttonWidth * 0.5f, buttonY + buttonHeight * 0.55f, GLUT_BITMAP_HELVETICA_18);
        glColor3f(1.0f, 0.85f, 0.6f);
        drawText("PIZZABURG", button1X + buttonWidth * 0.5f, buttonY + buttonHeight * 0.25f, GLUT_BITMAP_HELVETICA_12);
    }
    else
    {
        // Restaurant -> Home
        glColor3f(h1 ? 0.25f : 0.12f, h1 ? 0.60f : 0.42f, h1 ? 0.25f : 0.12f);
        drawRect(button1X, buttonY, buttonWidth, buttonHeight);
        glLineWidth(2.5f);
        glColor3f(0.4f, 1.0f, 0.4f);
        glBegin(GL_LINE_LOOP);
        glVertex2f(button1X, buttonY);
        glVertex2f(button1X + buttonWidth, buttonY);
        glVertex2f(button1X + buttonWidth, buttonY + buttonHeight);
        glVertex2f(button1X, buttonY + buttonHeight);
        glEnd();
        glColor3f(1, 1, 1);
        drawText("GO HOME", button1X + buttonWidth * 0.5f, buttonY + buttonHeight * 0.55f, GLUT_BITMAP_HELVETICA_18);
        glColor3f(0.7f, 1.0f, 0.7f);
        drawText("Back to Mansion", button1X + buttonWidth * 0.5f, buttonY + buttonHeight * 0.25f, GLUT_BITMAP_HELVETICA_12);
    }

    // Button 2 
    if (tripOrigin == 2)
    {
        // Office -> Home
        glColor3f(h2 ? 0.25f : 0.12f, h2 ? 0.60f : 0.42f, h2 ? 0.25f : 0.12f);
        drawRect(button2X, buttonY, buttonWidth, buttonHeight);
        glLineWidth(2.5f);
        glColor3f(0.4f, 1.0f, 0.4f);
        glBegin(GL_LINE_LOOP);
        glVertex2f(button2X, buttonY);
        glVertex2f(button2X + buttonWidth, buttonY);
        glVertex2f(button2X + buttonWidth, buttonY + buttonHeight);
        glVertex2f(button2X, buttonY + buttonHeight);
        glEnd();
        glColor3f(1, 1, 1);
        drawText("GO HOME", button2X + buttonWidth * 0.5f, buttonY + buttonHeight * 0.55f, GLUT_BITMAP_HELVETICA_18);
        glColor3f(0.7f, 1.0f, 0.7f);
        drawText("Back to Mansion", button2X + buttonWidth * 0.5f, buttonY + buttonHeight * 0.25f, GLUT_BITMAP_HELVETICA_12);
    }
    else
    {
        // Mansion or Restaurant -> Office
        glColor3f(h2 ? 0.35f : 0.20f, h2 ? 0.38f : 0.22f, h2 ? 0.75f : 0.55f);
        drawRect(button2X, buttonY, buttonWidth, buttonHeight);
        glLineWidth(2.5f);
        glColor3f(0.6f, 0.6f, 1.0f);
        glBegin(GL_LINE_LOOP);
        glVertex2f(button2X, buttonY);
        glVertex2f(button2X + buttonWidth, buttonY);
        glVertex2f(button2X + buttonWidth, buttonY + buttonHeight);
        glVertex2f(button2X, buttonY + buttonHeight);
        glEnd();
        glColor3f(1, 1, 1);
        drawText("OFFICE", button2X + buttonWidth * 0.5f, buttonY + buttonHeight * 0.55f, GLUT_BITMAP_HELVETICA_18);
        glColor3f(0.8f, 0.8f, 1.0f);
        drawText("Nexus Tower", button2X + buttonWidth * 0.5f, buttonY + buttonHeight * 0.25f, GLUT_BITMAP_HELVETICA_12);
    }
}

// SCENE DRAW FUNCTIONS
void drawDriveScene()
{
    glClear(GL_COLOR_BUFFER_BIT);
    glLoadIdentity();
    drawSkyBackground();

    float mPar = 0.15f;
    for (int i = 0; i < mountainCount; i++)
    {
        float worldW = mountainCount * 420.0f;
        float wx = fmodf(mountainX[i] - scrollX * mPar, worldW);
        if (wx < -300)
            wx += worldW;
        if (wx > 1300)
            wx -= worldW;
        drawMountain(wx, 220, 300, 200);
    }
    setBlendedColor(0.38f, 0.68f, 0.22f, 0.12f, 0.26f, 0.08f);
    drawRect(0, 100, 1000, 150);
    float ftPar = 0.40f;
    for (int i = 0; i < backgroundTreeCount; i++)
    {
        float worldW = backgroundTreeCount * 270.0f;
        float wx = fmodf(backgroundTreeX[i] - scrollX * ftPar, worldW);
        if (wx < -150)
            wx += worldW;
        if (wx > 1150)
            wx -= worldW;
        if (foregroundTreeType[i % foregroundTreeCount] == 0)
            drawRoadPineTree(wx, 200, backgroundTreeHeight[i] * 0.7f);
        else
            drawRoundTree(wx, 200, backgroundTreeHeight[i] * 0.3f, backgroundTreeHeight[i] * 0.25f);
    }
    setBlendedColor(0.18f, 0.18f, 0.18f, 0.09f, 0.09f, 0.09f);
    drawRect(0, 0, 1000, 150);
    setBlendedColor(0.88f, 0.88f, 0.88f, 0.45f, 0.45f, 0.45f);
    drawRect(0, 145, 1000, 5);
    drawRect(0, 2, 1000, 5);
    setBlendedColor(0.9f, 0.85f, 0.3f, 0.4f, 0.38f, 0.12f);
    for (int i = 0; i < laneMarkCount; i++)
    {
        float wx = laneMarkX[i] - fmodf(scrollX, 70.0f);
        if (wx < -50)
            wx += laneMarkCount * 70.0f;
        drawRect(wx, 70, 40, 5);
    }
    float ntPar = 1.0f;
    for (int i = 0; i < foregroundTreeCount; i++)
    {
        float worldW = foregroundTreeCount * 200.0f;
        float wx = fmodf(foregroundTreeX[i] - scrollX * ntPar, worldW);
        if (wx < -120)
            wx += worldW;
        if (wx > 1120)
            wx -= worldW;
        if (foregroundTreeType[i] == 0)
            drawRoadPineTree(wx, 148, 120);
        else
            drawRoundTree(wx, 148, 40, 35);
    }
    for (int i = 0; i < lampPoleCount; i++)
    {
        float worldW = lampPoleCount * 200.0f;
        float wx = fmodf(lampPoleX[i] - scrollX, worldW);
        if (wx < -50)
            wx += worldW;
        if (wx > 1050)
            wx -= worldW;
        drawPole(wx, 150);
    }
    glPushMatrix();
    glTranslatef(driveCarX, driveCarY, 0);
    drawVipCarSideways(true);
    glPopMatrix();
    drawWeatherEffects(3);
    drawRain();
    if (destinationChoice == 0)
        drawDestinationButtons();
    if (screenFade > 0.0f)
    {
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glColor4f(0, 0, 0, screenFade);
        drawRect(0, 0, 1000, 700);
        glDisable(GL_BLEND);
    }
    drawSpeedOverlay();
    glutSwapBuffers();
}

void drawRestaurantScene()
{
    glClear(GL_COLOR_BUFFER_BIT);
    glLoadIdentity();
    drawSkyBackground();
    drawBirds();

    // Grass
    setBlendedColor(0.38f, 0.72f, 0.22f, 0.12f, 0.26f, 0.08f);
    drawRect(0, 100, 1000, 140);

    // Trees 
    drawPalmTree(60, 155);
    drawTopiaryTree(100, 155);
    drawPalmTree(900, 155);
    drawTopiaryTree(940, 155);
    // Flanking restaurant
    drawPalmTree(105, 215);
    drawTopiaryTree(148, 215);
    drawPalmTree(852, 215);
    drawTopiaryTree(895, 215);

    // Road drawn 
    setBlendedColor(0.15f, 0.15f, 0.15f, 0.08f, 0.08f, 0.08f);
    drawRect(0, 0, 1000, 100);
    setBlendedColor(0.80f, 0.80f, 0.80f, 0.30f, 0.30f, 0.30f);
    for (int i = 0; i < 1000; i += 70)
        drawRect((float)i, 48, 40, 4);

    // Parking lot surface drawn after road (sits on top cleanly)
    drawParkingLot();

    // Restaurant building
    drawRestaurantBuilding();

    if (restaurantArrivalStep == 1 || restaurantArrivalStep == 13)
    {
        glPushMatrix();
        glTranslatef(restaurantCarX, restaurantCarY, 0);
        drawVipCarFacing(restaurantCarDirection);
        glPopMatrix();
    }
    else if (restaurantArrivalStep == 2 || restaurantArrivalStep == 3 ||
             restaurantArrivalStep == 11 || restaurantArrivalStep == 12)
    {
        glPushMatrix();
        glTranslatef(restaurantCarX, restaurantCarY, 0);
        drawVipCarFacing(restaurantCarDirection);
        glPopMatrix();
    }
    else if (restaurantArrivalStep >= 4 && restaurantArrivalStep <= 10)
    {
        drawParkedVipCar(slotCentreX[vipParkingSlot], slotBaseY);
    }

    // Figure
    drawVipFigureAt(restaurantFigureX, restaurantFigureY, restaurantFigureVisible);

    drawBus(restaurantBusX, 50);
    drawSedan(restaurantSedanX, 10);
    drawWeatherEffects(1);
    drawRain();
    drawLeaveHint();

    if (screenFade > 0.0f)
    {
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glColor4f(0, 0, 0, screenFade);
        drawRect(0, 0, 1000, 700);
        glDisable(GL_BLEND);
    }
    drawSpeedOverlay();
    glutSwapBuffers();
}

void drawMansionScene()
{
    glClear(GL_COLOR_BUFFER_BIT);
    glLoadIdentity();
    drawSkyBackground();
    drawBirds();
    setBlendedColor(0.35f, 0.7f, 0.2f, 0.1f, 0.25f, 0.08f);
    drawRect(0, 100, 1000, 110);
    setBlendedColor(0.65f, 0.6f, 0.55f, 0.35f, 0.3f, 0.28f);
    drawRect(180, 195, 640, 10);
    setBlendedColor(0.8f, 0.8f, 0.78f, 0.4f, 0.4f, 0.38f);
    glBegin(GL_POLYGON);
    glVertex2f(150, 100);
    glVertex2f(850, 100);
    glVertex2f(800, 180);
    glVertex2f(200, 180);
    glEnd();
    setBlendedColor(0.95f, 0.95f, 0.95f, 0.5f, 0.5f, 0.55f);
    drawRect(200, 205, 144, 145);
    drawRect(656, 205, 144, 145);
    drawRect(328, 205, 96, 176);
    drawRect(576, 205, 96, 176);
    drawRect(408, 205, 184, 208);
    setBlendedColor(0.2f, 0.2f, 0.2f, 0.08f, 0.08f, 0.1f);
    drawTriangle(190, 350, 354, 350, 272, 418);
    drawTriangle(646, 350, 810, 350, 728, 418);
    drawTriangle(320, 381, 432, 381, 376, 441);
    drawTriangle(568, 381, 680, 381, 624, 441);
    glBegin(GL_POLYGON);
    glVertex2f(395, 413);
    glVertex2f(605, 413);
    glVertex2f(560, 480);
    glVertex2f(440, 480);
    glEnd();
    setBlendedColor(0.92f, 0.92f, 0.92f, 0.48f, 0.48f, 0.5f);
    drawRect(440, 205, 120, 156);
    setBlendedColor(0.05f, 0.05f, 0.05f, 0.02f, 0.02f, 0.02f);
    drawRect(475, 218, 50, 85);
    drawHalfEllipse(500, 303, 25, 15);
    glPushMatrix();
    glTranslatef(-mansionDoorOffset, 0, 0);
    setBlendedColor(0.3f, 0.15f, 0.05f, 0.15f, 0.08f, 0.03f);
    drawRect(475, 218, 25, 85);
    drawQuarterEllipse(500, 303, 25, 15, true);
    setBlendedColor(0.1f, 0.15f, 0.2f, 0.05f, 0.08f, 0.1f);
    drawRect(479, 242, 18, 53);
    drawHalfEllipse(488, 295, 9, 6);
    glPopMatrix();
    glPushMatrix();
    glTranslatef(mansionDoorOffset, 0, 0);
    setBlendedColor(0.3f, 0.15f, 0.05f, 0.15f, 0.08f, 0.03f);
    drawRect(500, 218, 25, 85);
    drawQuarterEllipse(500, 303, 25, 15, false);
    setBlendedColor(0.1f, 0.15f, 0.2f, 0.05f, 0.08f, 0.1f);
    drawRect(503, 242, 18, 53);
    drawHalfEllipse(512, 295, 9, 6);
    glPopMatrix();
    drawVipFigure(figureX, figureY);
    setBlendedColor(0.9f, 0.9f, 0.85f, 0.45f, 0.45f, 0.48f);
    drawHalfEllipse(500, 361, 52, 30);
    drawRect(444, 205, 15, 156);
    drawRect(541, 205, 15, 156);
    setBlendedColor(0.15f, 0.15f, 0.15f, 0.06f, 0.06f, 0.08f);
    drawRect(432, 361, 136, 12);
    drawTriangle(430, 373, 570, 373, 500, 405);
    drawWindow(250, 250, 55, 85);
    drawWindow(352, 250, 50, 120);
    drawWindow(598, 250, 50, 120);
    drawWindow(700, 250, 55, 85);
    drawDormer(430, 422, 33, 48);
    drawDormer(483, 428, 36, 55);
    drawDormer(538, 422, 33, 48);
    drawBush(210, 200, 14);
    drawBush(260, 201, 15);
    drawBush(740, 200, 14);
    drawBush(790, 201, 15);
    // Back pine trees 
    drawPineTree(160, 110);
    drawPineTree(840, 110);
    // Front pine trees 
    glPushMatrix();
    glTranslatef(110, 140, 0);
    glScalef(0.55f, 0.55f, 1.0f);
    glTranslatef(-110, -140, 0);
    drawPineTree(110, 140);
    glPopMatrix();
    glPushMatrix();
    glTranslatef(890, 140, 0);
    glScalef(0.55f, 0.55f, 1.0f);
    glTranslatef(-890, -140, 0);
    drawPineTree(890, 140);
    glPopMatrix();
    setBlendedColor(0.15f, 0.15f, 0.15f, 0.08f, 0.08f, 0.08f);
    drawRect(0, 0, 1000, 100);
    setBlendedColor(0.8f, 0.8f, 0.8f, 0.3f, 0.3f, 0.3f);
    for (int i = 0; i < 1000; i += 70)
        drawRect((float)i, 48, 40, 4);
    if (vipArrivalStep > 0 && vipCarY > 90.0f)
    {
        glPushMatrix();
        glTranslatef(vipCarX, vipCarY, 0);
        drawVipCar();
        glPopMatrix();
    }
    drawWallAndGate();
    drawBus(busX, 50);
    if (vipArrivalStep > 0 && vipCarY <= 90.0f)
    {
        glPushMatrix();
        glTranslatef(vipCarX, vipCarY, 0);
        drawVipCar();
        glPopMatrix();
    }
    drawSedan(sedanX, 10);
    drawWeatherEffects(0);
    drawRain();
    drawSpeedOverlay();
    glutSwapBuffers();
}

// MAIN DISPLAY DISPATCHER
void drawScene()
{
    if (currentScene == 0)
        drawMansionScene();
    else if (currentScene == 1)
        drawDriveScene();
    else if (currentScene == 2)
        drawRestaurantScene();
    else if (currentScene == 3)
        drawDriveScene();
    else if (currentScene == 4)
        drawOfficeScene();
    else if (currentScene == 5)
        drawDriveScene(); // reused
}

// INPUT
void arrowKeyHandler(int key, int x, int y)
{
    if (key == GLUT_KEY_RIGHT)
    {
        animationSpeed += animationSpeedStep;
        if (animationSpeed > maxAnimationSpeed)
            animationSpeed = maxAnimationSpeed;
    }
    else if (key == GLUT_KEY_LEFT)
    {
        animationSpeed -= animationSpeedStep;
        if (animationSpeed < minAnimationSpeed)
            animationSpeed = minAnimationSpeed;
    }
}

// Speed indicator drawn top-right corner of every scene
void drawSpeedOverlay()
{
    // Background pill
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(0, 0, 0, 0.55f);
    drawRect(870, 668, 125, 26);
    glDisable(GL_BLEND);

    // Bar track
    glColor3f(0.3f, 0.3f, 0.3f);
    drawRect(876, 674, 80, 8);

    // Filled portion 
    float frac = (animationSpeed - minAnimationSpeed) / (maxAnimationSpeed - minAnimationSpeed);
    float barW = frac * 80.0f;
    if (animationSpeed <= 1.0f)
        glColor3f(0.3f, 0.85f, 0.3f);
    else if (animationSpeed <= 2.5f)
        glColor3f(0.95f, 0.85f, 0.1f);
    else
        glColor3f(0.95f, 0.25f, 0.15f);
    drawRect(876, 674, barW, 8);

    // Label
    char buf[32];
    snprintf(buf, sizeof(buf), "%.2fx", animationSpeed);
    glColor3f(1, 1, 1);
    drawText(buf, 958, 674, GLUT_BITMAP_HELVETICA_12);

    // Arrow-key hint (tiny)
    glColor3f(0.7f, 0.7f, 0.7f);
    drawText("<  speed  >", 916, 669, GLUT_BITMAP_HELVETICA_10);
}

void keyboardHandler(unsigned char key, int x, int y)
{
    if (key == 'D' || key == 'd')
    {
        isNight = false;
        dayNightBlend = 0;
        cout << "Day mode\n";
    }
    else if (key == 'N' || key == 'n')
    {
        isNight = true;
        dayNightBlend = 1;
        cout << "Night mode\n";
    }
    else if (key == 'C' || key == 'c')
    {
        seasonState = 0;
        cout << "Season: Clear\n";
    }
    else if (key == 'S' || key == 's')
    {
        seasonState = 1;
        cout << "Season: Summer\n";
    }
    else if (key == 'R' || key == 'r')
    {
        seasonState = 2;
        cout << "Season: Rainy\n";
    }
    else if (key == 'P' || key == 'p')
    {
        seasonState = 3;
        cout << "Season: Spring\n";
    }
    else if ((key == 'O' || key == 'o') && currentScene == 0 && vipArrivalStep == 0)
    {
        vipArrivalStep = 1;
        vipCarX = -150;
        vipCarY = 30;
        vipCarDirection = 0;
        gateIsOpen = false;
        mansionDoorIsOpen = false;
        isVipVisible = false;
        gateSlideOffset = 0;
        mansionDoorOffset = 0;
        cout << "VIP arriving at mansion\n";
    }
    // L = Leave restaurant 
    else if ((key == 'L' || key == 'l') && currentScene == 2 && restaurantArrivalStep == 7)
    {
        restaurantArrivalStep = 8;
        cout << "VIP leaving restaurant\n";
    }
    // E = Leave office 
    else if ((key == 'E' || key == 'e') && currentScene == 4 && officeArrivalStep == 5)
    {
        officeArrivalStep = 6;
        cout << "VIP leaving office\n";
    }
}

void mouseHandler(int button, int state, int mx, int my)
{
    if (currentScene != 1 && currentScene != 3 && currentScene != 5)
        return;
    if (button != GLUT_LEFT_BUTTON || state != GLUT_UP)
        return;
    if (destinationChoice != 0)
        return;
    float gx = (float)mx, gy = 700.0f - (float)my;
    if (gx >= button1X && gx <= button1X + buttonWidth && gy >= buttonY && gy <= buttonY + buttonHeight)
        destinationChoice = 1;
    if (gx >= button2X && gx <= button2X + buttonWidth && gy >= buttonY && gy <= buttonY + buttonHeight)
        destinationChoice = 2;
}
void mouseHoverHandler(int mx, int my)
{
    if (currentScene != 1 && currentScene != 3 && currentScene != 5)
        return;
    float gx = (float)mx, gy = 700.0f - (float)my;
    isHoveringButton1 = (gx >= button1X && gx <= button1X + buttonWidth && gy >= buttonY && gy <= buttonY + buttonHeight);
    isHoveringButton2 = (gx >= button2X && gx <= button2X + buttonWidth && gy >= buttonY && gy <= buttonY + buttonHeight);
}

// UPDATE
void update(int value)
{
    float sp = animationSpeed; 
    // Shared
    float sm = (seasonState == 1) ? 0.5f : ((seasonState == 2) ? 2.5f : 1.0f);
    cloud1X += 0.25f * sm * sp;
    if (cloud1X > 1100)
        cloud1X = -150;
    cloud2X += 0.15f * sm * sp;
    if (cloud2X > 1100)
        cloud2X = -150;
    cloud3X += 0.35f * sm * sp;
    if (cloud3X > 1100)
        cloud3X = -150;
    birdFlapTimer += 0.016f * sp;
    seasonEffectTimer += 0.016f * sp;
    if (seasonState == 2)
    {
        if (rand() % 120 < 2)
            lightningBrightness = 1.0f;
        if (lightningBrightness > 0)
            lightningBrightness -= 0.05f * sp;
        if (lightningBrightness < 0)
            lightningBrightness = 0;
    }
    else
        lightningBrightness = 0;

    // Scene 0 
    if (currentScene == 0)
    {
        sedanX += 3.5f * sp;
        if (sedanX > 1100)
            sedanX = -150;
        busX -= 2.0f * sp;
        if (busX < -200)
            busX = 1100;
        for (int i = 0; i < maxBirds; i++)
        {
            birds[i].x += birds[i].speed * sp;
            if (birds[i].x > 1100)
            {
                birds[i].x = -50;
                birds[i].y = 450 + (rand() % 200);
            }
        }
        if (gateIsOpen && gateSlideOffset < 165)
            gateSlideOffset += 2.5f * sp;
        if (!gateIsOpen && gateSlideOffset > 0)
            gateSlideOffset -= 2.5f * sp;
        if (mansionDoorIsOpen && mansionDoorOffset < 22)
            mansionDoorOffset += 1.5f * sp;
        if (!mansionDoorIsOpen && mansionDoorOffset > 0)
            mansionDoorOffset -= 1.5f * sp;
        if (vipArrivalStep == 1)
        {
            vipCarDirection = 0;
            vipCarX += 4 * sp;
            if (vipCarX >= 500)
            {
                vipCarX = 500;
                gateIsOpen = true;
                vipArrivalStep = 2;
            }
        }
        else if (vipArrivalStep == 2)
        {
            if (gateSlideOffset >= 165)
            {
                vipCarDirection = 1;
                vipArrivalStep = 3;
            }
        }
        else if (vipArrivalStep == 3)
        {
            vipCarDirection = 1;
            vipCarY += 3 * sp;
            if (vipCarY >= 160)
            {
                vipCarY = 160;
                vipCarDirection = 0;
                mansionDoorIsOpen = true;
                vipArrivalStep = 4;
            }
        }
        else if (vipArrivalStep == 4)
        {
            if (mansionDoorOffset >= 22)
            {
                isVipVisible = true;
                figureX = 500;
                figureY = 250;
                vipArrivalStep = 5;
            }
        }
        else if (vipArrivalStep == 5)
        {
            figureY -= 1.5f * sp;
            if (figureY <= 175)
            {
                isVipVisible = false;
                mansionDoorIsOpen = false;
                vipArrivalStep = 6;
            }
        }
        else if (vipArrivalStep == 6)
        {
            if (mansionDoorOffset <= 0)
            {
                vipCarDirection = 3;
                vipArrivalStep = 7;
            }
        }
        else if (vipArrivalStep == 7)
        {
            vipCarDirection = 3;
            vipCarY -= 3 * sp;
            if (vipCarY <= 30)
            {
                vipCarY = 30;
                vipCarDirection = 0;
                gateIsOpen = false;
                vipArrivalStep = 8;
            }
        }
        else if (vipArrivalStep == 8)
        {
            if (gateSlideOffset <= 0)
                vipArrivalStep = 9;
        }
        else if (vipArrivalStep == 9)
        {
            vipCarDirection = 0;
            vipCarX += 4 * sp;
            if (vipCarX > 1100.0f)
            {
                vipArrivalStep = 0;
                setupDriveScene(0);
                currentScene = 1;
            }
        }
    }

    // Scene 1, 3, 5 — Driving transition 
    if (currentScene == 1 || currentScene == 3 || currentScene == 5)
    {
        if (destinationChoice == 0)
            scrollX += scrollSpeed * sp;
        if (destinationChoice > 0)
        {
            screenFade += 0.012f;
            if (screenFade >= 1.0f)
            {
                screenFade = 1.0f;
                if (currentScene == 1)
                {
                    if (destinationChoice == 1)
                    {
                        restaurantArrivalStep = 1;
                        restaurantCarX = -150;
                        restaurantCarY = 30;
                        restaurantCarDirection = 0;
                        restaurantFigureVisible = false;
                        restaurantDoorOpen = false;
                        restaurantDoorOffset = 0;
                        screenFade = 0;
                        restaurantSedanX = -150;
                        restaurantBusX = 1100;
                        currentScene = 2;
                    }
                    if (destinationChoice == 2)
                    {
                        // Go to office
                        officeArrivalStep = 1;
                        officeCarX = -150;
                        officeCarY = 30;
                        officeCarDirection = 0;
                        officeDoorOpen = false;
                        officeDoorOffset = 0;
                        officeFigureVisible = false;
                        screenFade = 0;
                        officeSedanX = -150;
                        officeBusX = 1100;
                        currentScene = 4;
                    }
                }
                else if (currentScene == 3)
                {
                    // From restaurant: btn1=Home, btn2=Office
                    if (destinationChoice == 1)
                    {
                        vipArrivalStep = 0;
                        vipCarX = -150;
                        vipCarY = 30;
                        vipCarDirection = 0;
                        gateIsOpen = false;
                        mansionDoorIsOpen = false;
                        isVipVisible = false;
                        gateSlideOffset = 0;
                        mansionDoorOffset = 0;
                        screenFade = 0;
                        currentScene = 0;
                    }
                    if (destinationChoice == 2)
                    {
                        // Go to office
                        officeArrivalStep = 1;
                        officeCarX = -150;
                        officeCarY = 30;
                        officeCarDirection = 0;
                        officeDoorOpen = false;
                        officeDoorOffset = 0;
                        officeFigureVisible = false;
                        screenFade = 0;
                        officeSedanX = -150;
                        officeBusX = 1100;
                        currentScene = 4;
                    }
                }
                else
                {
                    // currentScene==5, from office: btn1=Restaurant, btn2=Home
                    if (destinationChoice == 1)
                    {
                        // Go to restaurant
                        restaurantArrivalStep = 1;
                        restaurantCarX = -150;
                        restaurantCarY = 30;
                        restaurantCarDirection = 0;
                        restaurantFigureVisible = false;
                        restaurantDoorOpen = false;
                        restaurantDoorOffset = 0;
                        screenFade = 0;
                        restaurantSedanX = -150;
                        restaurantBusX = 1100;
                        currentScene = 2;
                    }
                    if (destinationChoice == 2)
                    {
                        // Go home to mansion
                        vipArrivalStep = 0;
                        vipCarX = -150;
                        vipCarY = 30;
                        vipCarDirection = 0;
                        gateIsOpen = false;
                        mansionDoorIsOpen = false;
                        isVipVisible = false;
                        gateSlideOffset = 0;
                        mansionDoorOffset = 0;
                        screenFade = 0;
                        currentScene = 0;
                    }
                }
            }
        }
    }

    // Scene 2 Restaurant sequence
    if (currentScene == 2)
    {
        restaurantSedanX += 3.5f * sp;
        if (restaurantSedanX > 1100)
            restaurantSedanX = -150;
        restaurantBusX -= 2.0f * sp;
        if (restaurantBusX < -200)
            restaurantBusX = 1100;
        for (int i = 0; i < maxBirds; i++)
        {
            birds[i].x += birds[i].speed * sp;
            if (birds[i].x > 1100)
            {
                birds[i].x = -50;
                birds[i].y = 450 + (rand() % 200);
            }
        }
        if (restaurantDoorOpen && restaurantDoorOffset < 35)
            restaurantDoorOffset += 1.8f * sp;
        if (!restaurantDoorOpen && restaurantDoorOffset > 0)
            restaurantDoorOffset -= 1.8f * sp;
        const float LOT_ENTRY_X = slotCentreX[vipParkingSlot];
        const float PARKED_Y = slotBaseY + 5;
        if (restaurantArrivalStep == 1)
        {
            restaurantCarDirection = 0;
            restaurantCarX += 4.0f * sp;
            if (restaurantCarX >= LOT_ENTRY_X)
            {
                restaurantCarX = LOT_ENTRY_X;
                restaurantCarDirection = 1;
                restaurantArrivalStep = 2;
            }
        }
        else if (restaurantArrivalStep == 2)
        {
            restaurantCarDirection = 1;
            restaurantCarY += 3.0f * sp;
            if (restaurantCarY >= PARKED_Y)
            {
                restaurantCarY = PARKED_Y;
                restaurantArrivalStep = 3;
            }
        }
        else if (restaurantArrivalStep == 3)
        {
            restaurantDoorOpen = true;
            restaurantArrivalStep = 4;
        }
        else if (restaurantArrivalStep == 4)
        {
            if (restaurantDoorOffset >= 35)
            {
                restaurantFigureX = slotCentreX[vipParkingSlot];
                restaurantFigureY = PARKED_Y + 65;
                restaurantFigureVisible = true;
                restaurantArrivalStep = 5;
            }
        }
        else if (restaurantArrivalStep == 5)
        {
            float tx = 500.0f, ty = 215.0f;
            float dx = tx - restaurantFigureX, dy = ty - restaurantFigureY;
            float dist = sqrtf(dx * dx + dy * dy);
            if (dist > 2.0f)
            {
                restaurantFigureX += dx / dist * 2.0f * sp;
                restaurantFigureY += dy / dist * 2.0f * sp;
            }
            else
            {
                restaurantFigureVisible = false;
                restaurantDoorOpen = false;
                restaurantArrivalStep = 6;
            }
        }
        else if (restaurantArrivalStep == 6)
        {
            if (restaurantDoorOffset <= 0)
                restaurantArrivalStep = 7;
        }
        else if (restaurantArrivalStep == 8)
        {
            restaurantDoorOpen = true;
            restaurantArrivalStep = 9;
        }
        else if (restaurantArrivalStep == 9)
        {
            if (restaurantDoorOffset >= 35)
            {
                restaurantFigureX = 500.0f;
                restaurantFigureY = 215.0f;
                restaurantFigureVisible = true;
                restaurantArrivalStep = 10;
            }
        }
        else if (restaurantArrivalStep == 10)
        {
            float tx = slotCentreX[vipParkingSlot], ty = PARKED_Y + 65;
            float dx = tx - restaurantFigureX, dy = ty - restaurantFigureY;
            float dist = sqrtf(dx * dx + dy * dy);
            if (dist > 2.0f)
            {
                restaurantFigureX += dx / dist * 1.8f * sp;
                restaurantFigureY += dy / dist * 1.8f * sp;
            }
            else
            {
                restaurantFigureVisible = false;
                restaurantDoorOpen = false;
                restaurantArrivalStep = 11;
            }
        }
        else if (restaurantArrivalStep == 11)
        {
            if (restaurantDoorOffset <= 0)
            {
                restaurantCarDirection = 3;
                restaurantArrivalStep = 12;
            }
        }
        else if (restaurantArrivalStep == 12)
        {
            restaurantCarDirection = 3;
            restaurantCarY -= 3.0f * sp;
            if (restaurantCarY <= 30.0f)
            {
                restaurantCarY = 30.0f;
                restaurantCarDirection = 0;
                restaurantArrivalStep = 13;
            }
        }
        else if (restaurantArrivalStep == 13)
        {
            restaurantCarDirection = 0;
            restaurantCarX += 4.0f * sp;
            if (restaurantCarX > 1150.0f)
            {
                restaurantArrivalStep = 0;
                screenFade = 0;
                setupDriveScene(1);
                currentScene = 3;
            }
        }
    }

    // Scene 4 Office sequence 
    if (currentScene == 4)
    {
        officeSedanX += 3.5f * sp;
        if (officeSedanX > 1100)
            officeSedanX = -150;
        officeBusX -= 2.0f * sp;
        if (officeBusX < -200)
            officeBusX = 1100;
        for (int i = 0; i < maxBirds; i++)
        {
            birds[i].x += birds[i].speed * sp;
            if (birds[i].x > 1100)
            {
                birds[i].x = -50;
                birds[i].y = 450 + (rand() % 200);
            }
        }
        if (officeDoorOpen && officeDoorOffset < 38)
            officeDoorOffset += 1.8f * sp;
        if (!officeDoorOpen && officeDoorOffset > 0)
            officeDoorOffset -= 1.8f * sp;
        if (officeArrivalStep == 1)
        {
            officeCarDirection = 0;
            officeCarX += 4.0f * sp;
            if (officeCarX >= officeCarStopX)
            {
                officeCarX = officeCarStopX;
                officeArrivalStep = 2;
            }
        }
        else if (officeArrivalStep == 2)
        {
            officeCarDirection = 1;
            officeArrivalStep = 3;
        }
        else if (officeArrivalStep == 3)
        {
            officeCarDirection = 1;
            officeCarY += 3.0f * sp;
            if (officeCarY >= officeVipSlotY + 5)
            {
                officeCarY = officeVipSlotY + 5;
                officeFigureX = officeVipSlotX + 25;
                officeFigureY = officeVipSlotY + 30;
                officeFigureVisible = true;
                officeArrivalStep = 4;
            }
        }
        else if (officeArrivalStep == 4)
        {
            officeDoorOpen = true;
            float tx = officeLobbyX, ty = officeLobbyY + 30;
            float dx = tx - officeFigureX, dy = ty - officeFigureY;
            float dist = sqrtf(dx * dx + dy * dy);
            if (dist > 2.0f)
            {
                officeFigureX += dx / dist * 1.5f * sp;
                officeFigureY += dy / dist * 1.5f * sp;
            }
            else
            {
                officeArrivalStep = 41;
            }
        }
        else if (officeArrivalStep == 41)
        {
            if (officeDoorOffset >= 38)
            {
                officeFigureVisible = false;
                officeArrivalStep = 42;
            }
        }
        else if (officeArrivalStep == 42)
        {
            officeDoorOpen = false;
            if (officeDoorOffset <= 0)
                officeArrivalStep = 5;
        }
        else if (officeArrivalStep == 6)
        {
            officeDoorOpen = true;
            if (officeDoorOffset >= 38)
            {
                officeFigureX = officeLobbyX;
                officeFigureY = officeLobbyY + 30;
                officeFigureVisible = true;
                officeArrivalStep = 61;
            }
        }
        else if (officeArrivalStep == 61)
        {
            officeDoorOpen = false;
            float tx = officeVipSlotX + 25, ty = officeVipSlotY + 30;
            float dx = tx - officeFigureX, dy = ty - officeFigureY;
            float dist = sqrtf(dx * dx + dy * dy);
            if (dist > 2.0f)
            {
                officeFigureX += dx / dist * 1.5f * sp;
                officeFigureY += dy / dist * 1.5f * sp;
            }
            else
            {
                officeFigureVisible = false;
                officeArrivalStep = 7;
            }
        }
        else if (officeArrivalStep == 7)
        {
            if (officeDoorOffset <= 0)
            {
                officeCarX = officeVipSlotX;
                officeCarY = officeVipSlotY + 5;
                officeCarDirection = 3;
                officeArrivalStep = 71;
            }
        }
        else if (officeArrivalStep == 71)
        {
            officeCarDirection = 3;
            officeCarY -= 3.0f * sp;
            if (officeCarY <= 30.0f)
            {
                officeCarY = 30.0f;
                officeCarDirection = 0;
                officeArrivalStep = 8;
            }
        }
        else if (officeArrivalStep == 8)
        {
            officeCarDirection = 0;
            officeCarX += 4.0f * sp;
            if (officeCarX > 1150.0f)
            {
                officeArrivalStep = 0;
                screenFade = 0;
                setupDriveScene(2);
                currentScene = 5;
            }
        }
    }

    updateRain();
    glutPostRedisplay();
    glutTimerFunc(16, update, 0);
}

// INIT & MAIN
void handleResize(int w, int h)
{
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0, 1000, 0, 700);
    glMatrixMode(GL_MODELVIEW);
}
int main(int argc, char **argv)
{
    cout << "VIP Journey - Controls\n\n";
    cout << "D - Day\n";
    cout << "N - Night\n";
    cout << "C - Season: Clear\n";
    cout << "S - Season: Summer\n";
    cout << "R - Season: Rainy\n";
    cout << "P - Season: Spring\n";
    cout << "O - VIP arrives at mansion\n";
    cout << "L - VIP leaves restaurant (only when inside)\n";
    cout << "E - VIP leaves office (only when inside)\n";
    cout << "Left/Right arrow - animation speed\n";
    cout << "Mouse click - pick destination while driving\n\n";
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_MULTISAMPLE);
    glutInitWindowSize(1000, 700);
    glutCreateWindow("VIP Journey");
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    initRain();
    initBirds();
    glutDisplayFunc(drawScene);
    glutReshapeFunc(handleResize);
    glutKeyboardFunc(keyboardHandler);
    glutSpecialFunc(arrowKeyHandler);
    glutMouseFunc(mouseHandler);
    glutPassiveMotionFunc(mouseHoverHandler);
    glutTimerFunc(16, update, 0);
    glutMainLoop();
    return 0;
}
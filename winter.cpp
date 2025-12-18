
#include <GL/glut.h>
#include <GL/gl.h>
#include <cmath>
#include <vector>
#include <algorithm>
#include <iostream>
#include <tuple>
#include <cstdlib> // Required for rand()
#include <ctime> // Required for time() to seed rand()

// --- Configuration ---
#define WINDOW_WIDTH 800
#define WINDOW_HEIGHT 600
#define PI 3.14159265359f
#define ANIMATION_UPDATE_RATE 16 // Target 60 FPS (1000/60 ~ 16ms)

// --- Scene Constants ---
const float RIVER_TOP = WINDOW_HEIGHT * 0.40;    // Y-coordinate of the distant green land
const float RIVER_BOTTOM = WINDOW_HEIGHT * 0.25; // Y-coordinate of the foreground brown land top edge
const float PERSON_GROUND_Y = WINDOW_HEIGHT * 0.13; // Ground level for the person (~80px)
const float ANIMAL_GROUND_Y = RIVER_BOTTOM - 5.0f; // Ground level for the animals
// NEW CONSTANT for Straw Stack position reference
const float STRAW_STACK_GROUND_Y = RIVER_BOTTOM; 

// Tree Climber Variable: Fixed at a lower height
const float POT_TARGET_T = 0.65f;
float climberT = POT_TARGET_T;
// Speed/direction of climbing (no longer used for movement)
float climbingSpeed = 0.0f;

// Bird positions (x, y, animation_offset)
// std::tuple<float x, float y, float animation_offset>
std::vector<std::tuple<float, float, float>> birds;

// --- Global State for Animation ---
float globalTime = 0.0f;
float boatX = WINDOW_WIDTH * 0.2;
float boatYBase = RIVER_TOP - 40;
float personX = WINDOW_WIDTH * 0.35;

// --- GLOBAL STATE FOR DAY-NIGHT CYCLE ---
// dayPhase ranges from 0.0 to 1.0 over a full cycle (day to night and back)
float dayPhase = 0.0f; 
const float DAY_CYCLE_SPEED = 0.0005f; // Controls how fast the day/night cycle progresses
// --- END NEW GLOBAL STATE ---

// --- Global State for Static Grass ---
struct GrassBlade {
    float x_base;
    float y_base;
    float height;
    float width;
    float lean_angle;
    float color[3];
};

std::vector<GrassBlade> staticGrassBlades;

// --- NEW Global State for Static Fallen Leaves ---
struct FallenLeaf {
    float x;
    float y;
    float size;
    float rotation;
    float color[3]; // Base color
};

std::vector<FallenLeaf> staticFallenLeaves;
// --- END NEW Global State ---


// --- Utility: Draws a basic rectangle ---
void drawRect(float x1, float y1, float x2, float y2) {
    glBegin(GL_QUADS);
    glVertex2f(x1, y1);
    glVertex2f(x2, y1);
    glVertex2f(x2, y2);
    glVertex2f(x1, y2);
    glEnd();
}

// --- Utility: Draws a filled circle ---
void drawCircle(float cx, float cy, float r, const float color[3], bool isOutline = false) {
    glColor3f(color[0], color[1], color[2]);
    if (!isOutline) {
        glBegin(GL_TRIANGLE_FAN);
        glVertex2f(cx, cy);
    } else {
        glBegin(GL_LINE_LOOP);
    }
    
    for (int i = 0; i <= 30; i++) {
        float angle = 2.0f * PI * (float)i / 30.0f;
        glVertex2f(cx + cos(angle) * r, cy + sin(angle) * r);
    }
    glEnd();
}

// Helper function to scale a color by the shadow factor
void scaleColor(const float baseColor[3], float shadowFactor, float outColor[3]) {
    outColor[0] = baseColor[0] * shadowFactor;
    outColor[1] = baseColor[1] * shadowFactor;
    outColor[2] = baseColor[2] * shadowFactor;
}

// --- Drawing Function: Draws a simple "M" shape bird (Now Flapping) ---
void drawBird(float x, float y, float wingSpan, float wingHeightOffset) {
    // Bird color changes slightly at night
    float nightFactor = std::max(0.0f, std::sin(dayPhase * PI * 2.0f - PI/2.0f)); // 0 at full night
    float r = 0.1f * nightFactor;
    float g = 0.1f * nightFactor;
    float b = 0.1f * nightFactor;

    glColor3f(r + 0.05f, g + 0.05f, b + 0.05f); // Black/Dark Grey for birds
    glLineWidth(2.0f);
    
    // The peak of the 'M' moves up and down based on the wingHeightOffset
    float wingPeakY = y + wingSpan / 4 + wingHeightOffset;
    
    glBegin(GL_LINE_STRIP);
    // Left side: down
    glVertex2f(x - wingSpan / 2, y);
    // Center peak: flaps up/down
    glVertex2f(x, wingPeakY); 
    // Right side: down
    glVertex2f(x + wingSpan / 2, y);
    glEnd();
    glLineWidth(1.0f);
}

// --- Drawing Function: Draws Distant Mountains ---
void drawMountains(float shadowFactor) {
    // Darker, desaturated color for distance, affected by shadow
    float r1 = 0.4f * shadowFactor; float g1 = 0.45f * shadowFactor; float b1 = 0.5f * shadowFactor;
    glColor3f(r1, g1, b1); 
    
    // Define the mountain range above the river top (RIVER_TOP is 40% height)
    // The mountain base is hidden behind the distant green land.
    float mountainBaseY = RIVER_TOP + 10;
    
    glBegin(GL_TRIANGLE_FAN);
    // Start drawing from the left corner
    glVertex2f(0, mountainBaseY);
    
    // Peak 1 (Left)
    glVertex2f(WINDOW_WIDTH * 0.15, mountainBaseY + 60);
    
    // Peak 2 (Center-Left)
    glVertex2f(WINDOW_WIDTH * 0.35, mountainBaseY + 90);
    
    // Valley
    glVertex2f(WINDOW_WIDTH * 0.50, mountainBaseY + 40);
    
    // Peak 3 (Center-Right)
    glVertex2f(WINDOW_WIDTH * 0.70, mountainBaseY + 110);
    
    // Peak 4 (Right)
    glVertex2f(WINDOW_WIDTH * 0.90, mountainBaseY + 70);
    
    // Right Corner
    glVertex2f(WINDOW_WIDTH, mountainBaseY);
    
    glEnd();
    
    // Add a second, slightly darker layer behind
    float r2 = 0.35f * shadowFactor; float g2 = 0.4f * shadowFactor; float b2 = 0.45f * shadowFactor;
    glColor3f(r2, g2, b2);
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(0, mountainBaseY);
    glVertex2f(WINDOW_WIDTH * 0.25, mountainBaseY + 75);
    glVertex2f(WINDOW_WIDTH * 0.55, mountainBaseY + 50);
    glVertex2f(WINDOW_WIDTH * 0.80, mountainBaseY + 95);
    glVertex2f(WINDOW_WIDTH, mountainBaseY);
    glEnd();
}

// --- Drawing Function: Draws a single layer of the Distant Forest ---
void drawDistantForestLayer(float startY, float height, const float baseColor[3], float shadowFactor) {
    
    // 1. Draw the base land strip (Slightly lighter color)
    float stripR = baseColor[0] * 1.2f * shadowFactor;
    float stripG = baseColor[1] * 1.2f * shadowFactor;
    float stripB = baseColor[2] * 1.2f * shadowFactor;
    glColor3f(stripR, stripG, stripB);
    drawRect(0, startY, WINDOW_WIDTH, startY + 5); 

    // 2. Draw the tree crowns (Base Color)
    float crownR = baseColor[0] * shadowFactor;
    float crownG = baseColor[1] * shadowFactor;
    float crownB = baseColor[2] * shadowFactor;
    glColor3f(crownR, crownG, crownB);
    float startX = 0;
    float treeSpacing = 15; // Closer spacing for density
    
    // Use an offset to make the pattern non-repeating and varied
    float offset = 0.0f;

    while (startX < WINDOW_WIDTH) {
        // Vary height a little (e.g., between 20 and 35) based on sine wave
        float currentHeight = 20.0f + 15.0f * (std::sin((startX / 50.0f) + offset) * 0.5f + 0.5f);
        
        // Define a simple, dense tree shape (a mix of triangles and blobs)
        glBegin(GL_POLYGON);
        
        // Base (on the ground strip)
        glVertex2f(startX, startY + 5); 
        
        // Tree crown
        glVertex2f(startX - 5, startY + 5 + currentHeight);
        glVertex2f(startX + 0, startY + 5 + currentHeight + 5); // Peak 1
        glVertex2f(startX + 10, startY + 5 + currentHeight);
        
        // End of tree/start of next segment base
        glVertex2f(startX + 15, startY + 5); 
        glEnd();
        
        startX += treeSpacing;
    }
}


// --- Drawing Function: Draws the Environment (Sky, River, Land, and Sun/Moon) ---
void drawEnvironment() {
    // Calculate color based on dayPhase (0.0 to 1.0)
    // sin(dayPhase * 2PI) ranges from 0 (morning) to 1 (midday) to 0 (evening) to -1 (midnight) and back
    float phaseSin = std::sin(dayPhase * PI * 2.0f);
    
    // Shadow factor: 1.0 (midday) -> 0.4 (midnight)
    float shadowFactor = 0.7f + 0.3f * phaseSin; 
    
    // Sky Colors for Gradient (Interpolate between Day and Night)
    
    // Day Top (Bright Blue)
    const float dayTop[3] = {0.7f, 0.9f, 1.0f};
    // Night Top (Deep Purple)
    const float nightTop[3] = {0.05f, 0.05f, 0.2f};
    
    // Day Horizon (Light Blue/White)
    const float dayHorizon[3] = {0.8f, 0.95f, 1.0f}; 
    // Night Horizon (Darker Purple)
    const float nightHorizon[3] = {0.1f, 0.1f, 0.3f}; 

    // Calculate Interpolated Colors (Linear interpolation: Color = Day*dayAmount + Night*(1-dayAmount))
    float dayAmount = std::max(0.0f, phaseSin); // 0.0 at night, 1.0 at midday
    
    float topR = dayTop[0] * dayAmount + nightTop[0] * (1.0f - dayAmount);
    float topG = dayTop[1] * dayAmount + nightTop[1] * (1.0f - dayAmount);
    float topB = dayTop[2] * dayAmount + nightTop[2] * (1.0f - dayAmount);
    
    float horizonR = dayHorizon[0] * dayAmount + nightHorizon[0] * (1.0f - dayAmount);
    float horizonG = dayHorizon[1] * dayAmount + nightHorizon[1] * (1.0f - dayAmount);
    float horizonB = dayHorizon[2] * dayAmount + nightHorizon[2] * (1.0f - dayAmount);

    // 1. Sky (Vertical Gradient)
    glShadeModel(GL_SMOOTH);
    glBegin(GL_QUADS);
    
    // Top
    glColor3f(topR, topG, topB);
    glVertex2f(0, WINDOW_HEIGHT);
    glVertex2f(WINDOW_WIDTH, WINDOW_HEIGHT);
    
    // Near Horizon
    glColor3f(horizonR, horizonG, horizonB); 
    glVertex2f(WINDOW_WIDTH, RIVER_TOP);
    glVertex2f(0, RIVER_TOP);
    
    glEnd();
    glShadeModel(GL_FLAT);
    
    // 1b. Sun/Moon Position and Drawing
    float sunMoonRadius = 30.0f;
    // Sun position: Starts at bottom-left (phase=0.0), moves to top (phase=0.25), to bottom-right (phase=0.5)
    // Moon position: Follows the sun's path on the night side (phase=0.5 to 1.0)
    
    // Map dayPhase (0 to 1) to angle (0 to 180 degrees)
    float sunMoonAngle = dayPhase * PI; // 0 (left horizon) to PI (right horizon)
    
    float celestialX = WINDOW_WIDTH * 0.15 + (WINDOW_WIDTH * 0.7) * (dayPhase * 2.0f); // X across the top
    float celestialY = RIVER_TOP + 50 + sin(sunMoonAngle) * (WINDOW_HEIGHT * 0.6f); 
    
    // Sun (Drawn during day)
    if (dayPhase < 0.5f) {
        // Sun is visible (Day time)
        const float sunColor[3] = {1.0f, 0.9f, 0.0f}; 
        drawCircle(celestialX, celestialY, sunMoonRadius, sunColor);

        // Draw Sunrays 
        glColor3f(1.0f, 0.95f, 0.5f);
        glLineWidth(2.0f);
        glBegin(GL_LINES);
        for (int i = 0; i < 16; i++) {
            float angle = i * (360.0f / 16.0f) * PI / 180.0f;
            
            glVertex2f(celestialX, celestialY);
            glVertex2f(celestialX + cos(angle) * (sunMoonRadius + 25), celestialY + sin(angle) * (sunMoonRadius + 25));
        }
        glEnd();
        glLineWidth(1.0f);
    } 
    // Moon (Drawn during night)
    else {
        // Moon is visible (Night time)
        const float moonColor[3] = {0.9f, 0.9f, 0.8f}; // Pale Yellow/White
        drawCircle(celestialX, celestialY, sunMoonRadius, moonColor);
    }
    
    // --- 2a. FARTHEST Forest Layer (behind mountains, light/desaturated) ---
    const float farForestColor[3] = {0.35f, 0.55f, 0.45f}; 
    drawDistantForestLayer(RIVER_TOP + 10, 40, farForestColor, shadowFactor);

    // 2b. Draw Mountains (Behind the immediate tree line)
    drawMountains(shadowFactor);

    // --- 2c. CLOSEST Forest Layer (in front of mountains, dark/saturated) ---
    const float closeForestColor[3] = {0.1f, 0.35f, 0.05f}; 
    drawDistantForestLayer(RIVER_TOP - 10, 30, closeForestColor, shadowFactor);

    
    // 3. River (Deep Blue, area between foreground path and distant land)
    float riverR = 0.1f * shadowFactor; float riverG = 0.3f * shadowFactor; float riverB = 0.5f * shadowFactor;
    glColor3f(riverR, riverG, riverB);
    drawRect(0, RIVER_BOTTOM, WINDOW_WIDTH, RIVER_TOP);
    
    // 4. Foreground Path / Land (Brown/Mud color)
    float landR = 0.5f * shadowFactor; float landG = 0.4f * shadowFactor; float landB = 0.25f * shadowFactor;
    glColor3f(landR, landG, landB);
    drawRect(0, 0, WINDOW_WIDTH, RIVER_BOTTOM);
}


// --- Drawing Function: Draws a simple House ---
void drawHouse(float x, float y_base, float width, float height, const float wallColor[3], const float roofColor[3], float shadowFactor) {
    float roofHeight = height * 0.4f;
    float wallHeight = height - roofHeight;

    float scaledWallColor[3], scaledRoofColor[3], scaledDoorColor[3], scaledWindowColor[3];
    scaleColor(wallColor, shadowFactor, scaledWallColor);
    scaleColor(roofColor, shadowFactor, scaledRoofColor);
    
    const float doorColor[3] = {0.2f, 0.15f, 0.1f};
    scaleColor(doorColor, shadowFactor, scaledDoorColor);
    
    // Window color remains bright at night to simulate light inside
    const float windowColorDay[3] = {0.8f, 0.8f, 0.9f}; 
    const float windowColorNight[3] = {1.0f, 0.8f, 0.2f}; // Warm Yellow Light
    
    // Use an interpolation factor for the window light
    float nightLightFactor = 1.0f - std::max(0.0f, std::sin(dayPhase * PI * 2.0f)); // 1.0 at full night, 0.0 at midday
    
    scaledWindowColor[0] = windowColorDay[0] * (1.0f - nightLightFactor) + windowColorNight[0] * nightLightFactor;
    scaledWindowColor[1] = windowColorDay[1] * (1.0f - nightLightFactor) + windowColorNight[1] * nightLightFactor;
    scaledWindowColor[2] = windowColorDay[2] * (1.0f - nightLightFactor) + windowColorNight[2] * nightLightFactor;


    // --- 1. House Walls (Rectangle) ---
    glColor3f(scaledWallColor[0], scaledWallColor[1], scaledWallColor[2]);
    drawRect(x, y_base, x + width, y_base + wallHeight);

    // --- 2. Roof (Triangle) ---
    glColor3f(scaledRoofColor[0], scaledRoofColor[1], scaledRoofColor[2]);
    glBegin(GL_TRIANGLES);
    // Base corners
    glVertex2f(x, y_base + wallHeight);
    glVertex2f(x + width, y_base + wallHeight);
    // Peak
    glVertex2f(x + width / 2.0f, y_base + wallHeight + roofHeight);
    glEnd();
    
    // --- 3. Door (Simple rectangle) ---
    float doorWidth = width * 0.2f;
    float doorHeight = wallHeight * 0.6f;
    glColor3f(scaledDoorColor[0], scaledDoorColor[1], scaledDoorColor[2]);
    drawRect(x + width * 0.4f, y_base, x + width * 0.4f + doorWidth, y_base + doorHeight);
    
    // --- 4. Window (Small square) ---
    float windowSize = width * 0.15f;
    glColor3f(scaledWindowColor[0], scaledWindowColor[1], scaledWindowColor[2]); // Dynamic Window Color
    drawRect(x + width * 0.7f, y_base + wallHeight * 0.4f, 
             x + width * 0.7f + windowSize, y_base + wallHeight * 0.4f + windowSize);
}

// --- NEW Drawing Function: Draws a Straw Stack (Haystack) ---
void drawStrawStack(float x_base, float y_base, float width, float height, float shadowFactor) {
    // Colors: Straw Yellow/Gold
    const float strawBaseColor[3] = {0.8f, 0.65f, 0.2f};
    const float strawHighlightColor[3] = {0.9f, 0.8f, 0.3f}; 

    float scaledStrawColor[3];
    scaleColor(strawBaseColor, shadowFactor, scaledStrawColor);
    
    // 1. Main Stack Body (Rounded top shape)
    glColor3f(scaledStrawColor[0], scaledStrawColor[1], scaledStrawColor[2]);
    glBegin(GL_POLYGON);
    
    // Base
    glVertex2f(x_base - width / 2.0f, y_base);
    glVertex2f(x_base + width / 2.0f, y_base);
    
    // Side curves up
    glVertex2f(x_base + width * 0.6f, y_base + height * 0.4f);
    // Rounded top peak
    glVertex2f(x_base + width * 0.4f, y_base + height);
    glVertex2f(x_base - width * 0.4f, y_base + height);
    // Side curves down
    glVertex2f(x_base - width * 0.6f, y_base + height * 0.4f);
    
    glEnd();

    // 2. Straw Texture/Highlights (Lighter color patches)
    float scaledHighlightColor[3];
    scaleColor(strawHighlightColor, shadowFactor, scaledHighlightColor);
    
    // Add horizontal bands to suggest texture/layering
    glColor3f(scaledHighlightColor[0], scaledHighlightColor[1], scaledHighlightColor[2]);
    glLineWidth(1.0f);
    glBegin(GL_LINES);
    
    // First line
    glVertex2f(x_base - width * 0.4f, y_base + height * 0.3f);
    glVertex2f(x_base + width * 0.4f, y_base + height * 0.3f);
    
    // Second line
    glVertex2f(x_base - width * 0.3f, y_base + height * 0.55f);
    glVertex2f(x_base + width * 0.3f, y_base + height * 0.55f);

    // Third line (near the top)
    glVertex2f(x_base - width * 0.2f, y_base + height * 0.75f);
    glVertex2f(x_base + width * 0.2f, y_base + height * 0.75f);

    glEnd();
}
// --- END NEW DRAWING FUNCTION ---


// --- Drawing Function: Draws the Boat (Hull and Sail) ---
void drawBoat(float x, float y, float shadowFactor) {
    float hullLength = 120;
    float hullTopY = y;
    float mastHeight = 45; 

    const float hullBaseColor[3] = {0.55f, 0.3f, 0.1f};
    const float mastBaseColor[3] = {0.3f, 0.3f, 0.3f};
    const float sailBaseColor[3] = {0.95f, 0.9f, 0.8f};

    float scaledHull[3], scaledMast[3], scaledSail[3];
    scaleColor(hullBaseColor, shadowFactor, scaledHull);
    scaleColor(mastBaseColor, shadowFactor, scaledMast);
    scaleColor(sailBaseColor, shadowFactor, scaledSail);

    // --- Hull Body ---
    glColor3f(scaledHull[0], scaledHull[1], scaledHull[2]);
    
    glBegin(GL_POLYGON);
    // Top Deck (Nouka shape)
    glVertex2f(x - hullLength / 2 - 5, hullTopY + 3); 
    glVertex2f(x - hullLength / 2 + 10, hullTopY);
    glVertex2f(x + hullLength / 2 - 10, hullTopY);
    glVertex2f(x + hullLength / 2 + 5, hullTopY + 3); 
    
    // Bottom Curve
    glVertex2f(x + hullLength / 2 - 10, hullTopY - 7);
    glVertex2f(x - hullLength / 2 + 10, hullTopY - 7);
    glEnd();

    // --- Mast and Sail ---
    float mastX = x + 10; 
    
    // Mast
    glColor3f(scaledMast[0], scaledMast[1], scaledMast[2]); 
    glLineWidth(1.0f);
    glBegin(GL_LINES);
    glVertex2f(mastX, hullTopY);
    glVertex2f(mastX, hullTopY + mastHeight);
    glEnd();

    // Sail (Triangular)
    glColor3f(scaledSail[0], scaledSail[1], scaledSail[2]); 
    
    glBegin(GL_TRIANGLES);
    glVertex2f(mastX, hullTopY + mastHeight);
    glVertex2f(mastX - 30, hullTopY + 2);
    glVertex2f(mastX + 20, hullTopY + 2);
    glEnd();
}

// --- Drawing Function: Draws Water Effects (Ripples) ---
void drawWaterEffects(float x, float y) {
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    
    float rippleTime = fmod(globalTime, 10.0f);
    float rippleRadiusBase = 60.0f;
    
    // Ripple 1 (Color is adjusted by shadow factor)
    float phaseSin = std::sin(dayPhase * PI * 2.0f);
    float shadowFactor = 0.7f + 0.3f * phaseSin; 

    // Alpha fades as ripple grows
    glColor4f(0.9f * shadowFactor, 0.9f * shadowFactor, 1.0f * shadowFactor, 0.1f * (1.0f - rippleTime/10.0f)); 
    glBegin(GL_LINE_LOOP);
    float radius1 = rippleRadiusBase + rippleTime * 5.0f; 
    for (int i = 0; i <= 60; i++) {
        float angle = 2.0f * PI * (float)i / 60.0f;
        // The y-scale (radius1/15.0f) makes it an ellipse, horizontally stretched
        glVertex2f(x + cos(angle) * radius1, y - 2 + sin(angle) * (radius1 / 15.0f)); 
    }
    glEnd();
    
    glDisable(GL_BLEND);
}

// --- Drawing Function: Draws the Walking Person ---
void drawPerson(float x, float y, float time, float shadowFactor) {
    float scale = 1.0f;
    // Walk cycle uses sine to smoothly move between -1 and 1
    float walkCycle = sin(time * 3.0f); 
    
    float legLength = 35 * scale;
    float torsoHeight = 35 * scale;
    float shoulderWidth = 15 * scale;
    float headRadius = 7 * scale;
    float hipY = y + 5;
    float shoulderY = hipY + torsoHeight;

    const float skinBaseColor[3] = {0.9f, 0.75f, 0.6f};
    const float shirtBaseColor[3] = {0.5f, 0.2f, 0.0f};
    const float pantsBaseColor[3] = {0.2f, 0.2f, 0.4f};
    const float woodBaseColor[3] = {0.4f, 0.2f, 0.0f};
    const float potBaseColor[3] = {0.7f, 0.5f, 0.3f};

    float skinColor[3], shirtColor[3], pantsColor[3], woodColor[3], potColor[3];
    scaleColor(skinBaseColor, shadowFactor, skinColor);
    scaleColor(shirtBaseColor, shadowFactor, shirtColor);
    scaleColor(pantsBaseColor, shadowFactor, pantsColor);
    scaleColor(woodBaseColor, shadowFactor, woodColor);
    scaleColor(potBaseColor, shadowFactor, potColor);

    // --- 1. Torso ---
    glColor3f(shirtColor[0], shirtColor[1], shirtColor[2]);
    glBegin(GL_POLYGON);
    glVertex2f(x - shoulderWidth, shoulderY);
    glVertex2f(x + shoulderWidth, shoulderY);
    glVertex2f(x + shoulderWidth * 0.7f, hipY + 5);
    glVertex2f(x - shoulderWidth * 0.7f, hipY + 5);
    glEnd();

    // --- 2. Head ---
    drawCircle(x, shoulderY + headRadius + 3, headRadius, skinColor);

    // --- 3. Yoke / Carrying Pole ---
    glColor3f(woodColor[0], woodColor[1], woodColor[2]);
    float yokeLength = 70 * scale;
    float yokeY = shoulderY + 5;
    glLineWidth(4.0f);
    glBegin(GL_LINES);
    glVertex2f(x - yokeLength / 2, yokeY);
    glVertex2f(x + yokeLength / 2, yokeY);
    glEnd();

    // --- 4. Arms ---
    float armSwing = walkCycle * 15.0f;
    glLineWidth(4.0f);

    // Left Arm (Swinging backward)
    glPushMatrix();
    glTranslatef(x - shoulderWidth, shoulderY, 0);
    glRotatef(-armSwing, 0, 0, 1);
    glColor3f(shirtColor[0], shirtColor[1], shirtColor[2]);
    glBegin(GL_LINES);
    glVertex2f(0, 0);
    glVertex2f(0, -15 * scale); // Upper Arm
    glVertex2f(0, -15 * scale);
    glVertex2f(5 * scale, -30 * scale); // Lower Arm (Slight bend)
    glEnd();
    glPopMatrix();
    
    // Right Arm (Swinging forward)
    glPushMatrix();
    glTranslatef(x + shoulderWidth, shoulderY, 0);
    glRotatef(armSwing, 0, 0, 1);
    glColor3f(shirtColor[0], shirtColor[1], shirtColor[2]);
    glBegin(GL_LINES);
    glVertex2f(0, 0);
    glVertex2f(0, -15 * scale); // Upper Arm
    glVertex2f(0, -15 * scale);
    glVertex2f(-5 * scale, -30 * scale); // Lower Arm (Slight bend)
    glEnd();
    glPopMatrix();
    
    // --- 5. Legs ---
    float legSwing = -walkCycle * 20.0f;
    
    // Left Leg (Moving Forward)
    glPushMatrix();
    glTranslatef(x - shoulderWidth * 0.5f, hipY + 5, 0);
    glRotatef(-legSwing, 0, 0, 1);
    glColor3f(pantsColor[0], pantsColor[1], pantsColor[2]);
    glBegin(GL_LINES);
    glVertex2f(0, 0);
    glVertex2f(0, -legLength * 0.5f); // Upper Leg
    glVertex2f(0, -legLength * 0.5f);
    glVertex2f(0, -legLength); // Lower Leg
    glEnd();
    glPopMatrix();
    
    // Right Leg (Moving Backward)
    glPushMatrix();
    glTranslatef(x + shoulderWidth * 0.5f, hipY + 5, 0);
    glRotatef(legSwing, 0, 0, 1);
    glColor3f(pantsColor[0], pantsColor[1], pantsColor[2]);
    glBegin(GL_LINES);
    glVertex2f(0, 0);
    glVertex2f(0, -legLength * 0.5f); // Upper Leg
    glVertex2f(0, -legLength * 0.5f);
    glVertex2f(0, -legLength); // Lower Leg
    glEnd();
    glPopMatrix();

    glLineWidth(1.0f);

    // --- 6. Pots (Hanging from the yoke) ---
    float potRadius = 8 * scale;
    float potSwing = sin(time * 3.0f) * 5.0f;
    
    // Left Pot
    float pot1X = x - yokeLength / 2 + 5;
    float pot1Y = yokeY - potRadius * 2 - 20 + potSwing;
    
    // Draw string
    glColor3f(woodColor[0], woodColor[1], woodColor[2]);
    glBegin(GL_LINES);
    glVertex2f(x - yokeLength / 2 + 5, yokeY);
    glVertex2f(pot1X, pot1Y + potRadius);
    glEnd();
    
    // Draw pot body
    drawCircle(pot1X, pot1Y, potRadius, potColor);

    // Right Pot
    float pot2X = x + yokeLength / 2 - 5;
    float pot2Y = yokeY - potRadius * 2 - 20 - potSwing;
    
    // Draw string
    glColor3f(woodColor[0], woodColor[1], woodColor[2]);
    glBegin(GL_LINES);
    glVertex2f(x + yokeLength / 2 - 5, yokeY);
    glVertex2f(pot2X, pot2Y + potRadius);
    glEnd();
    
    // Draw pot body
    drawCircle(pot2X, pot2Y, potRadius, potColor);
}

/**
 * Calculates the X and Y coordinates on the curved palm tree trunk
 * at a given proportional height 't' (0.0=base, 1.0=top).
 */
void getPalmTrunkPosition(float x_base, float y_base, float height, float t, float& outX, float& outY) {
    const float curve_strength = 20.0f;
    outY = y_base + t * height;
    float curve = curve_strength * sin(t * PI);
    outX = x_base + curve;
}

// --- Drawing Function: Draws the Climbing Person (FIXED POSE) ---
void drawTreeClimber(float x_base, float y_base, float height, float t, float shadowFactor) {
    // Calculate the climber's position on the trunk
    float climberX, climberY;
    getPalmTrunkPosition(x_base, y_base, height, t, climberX, climberY);

    float scale = 0.8f;
    
    // Proportional dimensions
    float legLength = 25 * scale;
    float torsoHeight = 25 * scale;
    float headRadius = 6 * scale;
    
    // Base Colors
    const float skinBaseColor[3] = {0.9f, 0.75f, 0.6f}; 
    const float clothBaseColor[3] = {0.1f, 0.1f, 0.4f}; 
    
    float skinColor[3], clothColor[3];
    scaleColor(skinBaseColor, shadowFactor, skinColor);
    scaleColor(clothBaseColor, shadowFactor, clothColor);
    
    // --- 1. Rotation for leaning into the tree ---
    glPushMatrix();
    glTranslatef(climberX, climberY, 0); // Move to climber position
    glRotatef(20.0f, 0, 0, 1); // Lean 20 degrees right (into the curve)
    
    // --- 2. Head ---
    drawCircle(0, torsoHeight + headRadius + 5, headRadius, skinColor); 

    // --- 3. Torso ---
    glColor3f(clothColor[0], clothColor[1], clothColor[2]);
    float shoulderWidth = 10 * scale;
    drawRect(-shoulderWidth * 0.7f, 5, shoulderWidth * 0.7f, torsoHeight);

    // --- 4. Arms (Static Reaching Pose) ---
    glLineWidth(4.0f * scale);
    glColor3f(skinColor[0], skinColor[1], skinColor[2]);

    // Left Arm (Reaching/Holding the pot)
    glBegin(GL_LINES);
    glVertex2f(-shoulderWidth, torsoHeight); 
    glVertex2f(-shoulderWidth + 10, torsoHeight + 10); 
    glEnd();

    // Right Arm (Supporting/Holding the trunk)
    glBegin(GL_LINES);
    glVertex2f(shoulderWidth, torsoHeight);
    glVertex2f(shoulderWidth + 5, torsoHeight - 10); 
    glEnd();

    // --- 5. Legs (Static Brace Pose) ---
    glLineWidth(4.0f * scale);
    glColor3f(clothColor[0], clothColor[1], clothColor[2]);

    // Left Leg (Braced down)
    glPushMatrix();
    glTranslatef(-shoulderWidth * 0.4f, 5, 0); 
    glRotatef(-15.0f, 0, 0, 1); 
    glBegin(GL_LINES);
    glVertex2f(0, 0);
    glVertex2f(0, -legLength);
    glEnd();
    glPopMatrix();
    
    // Right Leg (Braced down)
    glPushMatrix();
    glTranslatef(shoulderWidth * 0.4f, 5, 0); 
    glRotatef(15.0f, 0, 0, 1); 
    glBegin(GL_LINES);
    glVertex2f(0, 0);
    glVertex2f(0, -legLength);
    glEnd();
    glPopMatrix();

    glPopMatrix(); // Restore matrix
    glLineWidth(1.0f);
}

// --- Drawing Function: Draws the Palm Tree ---
void drawPalmTree(float x, float y_base, float height, float shadowFactor) {
    const float trunkBaseColor[3] = {0.4f, 0.3f, 0.2f};
    const float bandBaseColor[3] = {0.5f, 0.4f, 0.3f};
    const float leafBaseColor[3] = {0.1f, 0.5f, 0.2f};
    const float potBaseColor[3] = {0.6f, 0.4f, 0.2f};
    const float coconutBaseColor[3] = {0.5f, 0.35f, 0.15f};
    
    float trunkColor[3], bandColor[3], leafColor[3], potColor[3], coconutColor[3];
    scaleColor(trunkBaseColor, shadowFactor, trunkColor);
    scaleColor(bandBaseColor, shadowFactor, bandColor);
    scaleColor(leafBaseColor, shadowFactor, leafColor);
    scaleColor(potBaseColor, shadowFactor, potColor);
    scaleColor(coconutBaseColor, shadowFactor, coconutColor);
    
    const int segments = 15;
    const float curve_strength = 20.0f;
    
    float topX = x;

    // --- 1. Trunk (Curved, Tapered, and Banded) ---
    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i <= segments; ++i) {
        float t = (float)i / segments;
        float currentY = y_base + t * height;
        
        float curve = curve_strength * sin(t * PI);
        
        float base_width = 15.0f;
        float top_width = 8.0f;
        float width = base_width - (base_width - top_width) * t;

        float currentX = x + curve;

        if (i % 3 == 0) {
              glColor3f(bandColor[0], bandColor[1], bandColor[2]);
        } else {
              glColor3f(trunkColor[0], trunkColor[1], trunkColor[2]);
        }
        
        glVertex2f(currentX - width / 2, currentY);
        glVertex2f(currentX + width / 2, currentY);
        
        if (i == segments) {
            topX = currentX;
        }
    }
    glEnd();
    
    // Draw the Climber AFTER the trunk is drawn 
    drawTreeClimber(x, y_base, height, climberT, shadowFactor);


    // --- 2. Leaves/Fronds ---
    float leafBaseX = topX;
    float leafBaseY = y_base + height;
    float numFronds = 6;
    float frondLength = 40.0f;
    
    glColor3f(leafColor[0], leafColor[1], leafColor[2]);
    for (int i = 0; i < numFronds; ++i) {
        float angle = i * (360.0f / numFronds);
        glPushMatrix();
        glTranslatef(leafBaseX, leafBaseY, 0);
        glRotatef(angle, 0, 0, 1);
        
        glBegin(GL_TRIANGLES);
        glVertex2f(0, 0);
        glVertex2f(frondLength * 0.5f, frondLength);
        glVertex2f(-frondLength * 0.5f, frondLength);
        glEnd();
        
        glPopMatrix();
    }

    // --- 3. Coconuts ---
    glColor3f(coconutColor[0], coconutColor[1], coconutColor[2]);
    drawCircle(leafBaseX + 5, leafBaseY - 5, 4.0f, coconutColor);
    drawCircle(leafBaseX - 3, leafBaseY - 7, 4.0f, coconutColor);
    drawCircle(leafBaseX + 2, leafBaseY - 10, 4.0f, coconutColor);
    
    // --- 4. Pot (Fixed at POT_TARGET_T) ---
    float potRadius = 8.0f;
    
    // Find the position at POT_TARGET_T (65% height)
    float potCenterY, trunkX_pot;
    getPalmTrunkPosition(x, y_base, height, POT_TARGET_T, trunkX_pot, potCenterY);

    // Calculate trunk width at pot height (t_pot = POT_TARGET_T)
    float base_width = 15.0f;
    float top_width = 8.0f;
    float trunk_width_pot = base_width - (base_width - top_width) * POT_TARGET_T;

    // Center the pot on the curved trunk's surface
    float potPlacementX = trunkX_pot + trunk_width_pot / 2.0f + potRadius * 0.3f;
    
    // Draw pot body
    drawCircle(potPlacementX, potCenterY, potRadius, potColor);
}

// --- UPDATED Drawing Function: Draws a generic, bushy tree with irregular crown ---
void drawTree(float x, float y_base, float height, float crownRadius, const float trunkBaseColor[3], const float crownBaseColor[3], float shadowFactor) {
    float trunkWidth = crownRadius * 0.25f;
    float trunkHeight = height * 0.4f;
    float crownTopY = y_base + height;
    float crownBaseY = y_base + trunkHeight;
    float crownHeight = crownTopY - crownBaseY; 

    float trunkColor[3], crownColor[3];
    scaleColor(trunkBaseColor, shadowFactor, trunkColor);
    scaleColor(crownBaseColor, shadowFactor, crownColor);
    
    // 1. Trunk
    glColor3f(trunkColor[0], trunkColor[1], trunkColor[2]);
    drawRect(x - trunkWidth / 2, y_base, x + trunkWidth / 2, crownBaseY);

    // 2. Crown (Irregular Polygon / Cloud shape)
    // Use GL_POLYGON to draw the main, darker shape
    float darkR = crownColor[0] * 0.85f; float darkG = crownColor[1] * 0.85f; float darkB = crownColor[2] * 0.85f;
    glColor3f(darkR, darkG, darkB);
    glBegin(GL_POLYGON);
    
    // Base points connected to the trunk
    glVertex2f(x - crownRadius * 0.8f, crownBaseY);
    
    // Irregular points around the top
    glVertex2f(x - crownRadius, crownBaseY + 0.3f * crownHeight); 
    glVertex2f(x - crownRadius * 0.6f, crownTopY - 0.2f * crownHeight); 
    glVertex2f(x - crownRadius * 0.2f, crownTopY);
    glVertex2f(x + crownRadius * 0.3f, crownTopY - 0.1f * crownHeight); 
    glVertex2f(x + crownRadius * 0.8f, crownBaseY + 0.4f * crownHeight); 
    
    // Back to the base
    glVertex2f(x + crownRadius * 0.7f, crownBaseY); 
    
    glEnd();

    // 3. Add Highlights/Texture (Lighter color patches)
    // This gives it a more layered, 3D foliage look.
    float highlightR = crownColor[0] * 1.1f; float highlightG = crownColor[1] * 1.1f; float highlightB = crownColor[2] * 1.1f;
    glColor3f(highlightR, highlightG, highlightB);
    
    // Patches are drawn as small, slightly irregular circles or blobs
    float leafRadius = crownRadius * 0.2f;
    
    // Top Right Highlight
    drawCircle(x + leafRadius * 0.5f, crownTopY - leafRadius, leafRadius, crownColor);
    
    // Middle Left Highlight
    drawCircle(x - leafRadius * 1.5f, crownBaseY + crownHeight * 0.6f, leafRadius * 1.2f, crownColor);
    
    // Bottom Center Highlight
    drawCircle(x, crownBaseY + leafRadius * 0.5f, leafRadius * 0.8f, crownColor);
}

// --- NEW Drawing Function: Draws a single grass blade (simple triangle) ---
void drawGrassBlade(float x_base, float y_base, float height, float width, float lean_angle, const float color[3], float shadowFactor) {
    float scaledColor[3];
    scaleColor(color, shadowFactor, scaledColor);
    glColor3f(scaledColor[0], scaledColor[1], scaledColor[2]);
    
    glPushMatrix();
    glTranslatef(x_base, y_base, 0);
    glRotatef(lean_angle, 0, 0, 1);
    
    glBegin(GL_TRIANGLES);
    glVertex2f(-width / 2.0f, 0.0f);
    glVertex2f(width / 2.0f, 0.0f);
    glVertex2f(0.0f, height);
    glEnd();
    
    glPopMatrix();
}

/**
 * NEW FUNCTION: Generates and stores all grass blades once.
 * (Note: Colors in the struct are now BASE colors, to be scaled during draw)
 */
void generateStaticGrass(float y_ground) {
    // Clear any existing data
    staticGrassBlades.clear();

    // Two shades of green for variety (BASE COLORS)
    const float darkGrass[3] = {0.1f, 0.4f, 0.15f};
    const float lightGrass[3] = {0.2f, 0.5f, 0.25f};
    
    float max_x = WINDOW_WIDTH;
    float spacing = 2.0f; // Check every 2 pixels
    
    for (float x = 0; x < max_x; x += spacing) {
        // Randomly skip placement for clumped appearance
        if (rand() % 5 != 0) continue; 
        
        int numBlades = 3 + (rand() % 4); 
        float clump_x_offset = (float)(rand() % 5) - 2.5f; // Random offset for the clump center
        
        for (int i = 0; i < numBlades; ++i) {
            float blade_height = 8.0f + (rand() % 7);
            float blade_width = 2.0f + (rand() % 2); 
            float lean = (float)(rand() % 30) - 15.0f;
            float blade_x_offset = (float)(rand() % 6) - 3.0f;
            
            GrassBlade blade;
            blade.x_base = x + clump_x_offset + blade_x_offset;
            blade.y_base = y_ground;
            blade.height = blade_height;
            blade.width = blade_width;
            blade.lean_angle = lean;

            // Store Base Color
            if (rand() % 2 == 0) {
                blade.color[0] = darkGrass[0]; blade.color[1] = darkGrass[1]; blade.color[2] = darkGrass[2];
            } else {
                blade.color[0] = lightGrass[0]; blade.color[1] = lightGrass[1]; blade.color[2] = lightGrass[2];
            }
            
            staticGrassBlades.push_back(blade);
        }
        
        // Increase spacing for the next clump check
        x += (rand() % 10) + 5; 
    }
}

/**
 * NEW FUNCTION: Draws the pre-calculated grass blades.
 */
void drawStaticGrass(float shadowFactor) {
    for (const auto& blade : staticGrassBlades) {
        drawGrassBlade(blade.x_base, blade.y_base, blade.height, blade.width, blade.lean_angle, blade.color, shadowFactor);
    }
}

// ===============================================
// === NEW FALLEN LEAVES FUNCTIONS ===
// ===============================================

// --- NEW Drawing Function: Draws a single fallen leaf (small, rotated ellipse) ---
void drawFallenLeaf(float x, float y, float size, float rotation, const float color[3], float shadowFactor) {
    float scaledColor[3];
    scaleColor(color, shadowFactor, scaledColor);
    glColor3f(scaledColor[0], scaledColor[1], scaledColor[2]);
    
    glPushMatrix();
    glTranslatef(x, y, 0);
    glRotatef(rotation, 0, 0, 1);
    glScalef(size, size * 0.7f, 1.0f); // Make it an ellipse (leaf shape)
    
    // Draw a small ellipse/circle as the leaf
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(0, 0); // Center
    for (int i = 0; i <= 20; i++) {
        float angle = 2.0f * PI * (float)i / 20.0f;
        glVertex2f(cos(angle) * 3.0f, sin(angle) * 3.0f); // Radius 3.0f
    }
    glEnd();
    
    glPopMatrix();
}

/**
 * NEW FUNCTION: Generates and stores all fallen leaves once.
 */
void generateStaticFallenLeaves(float y_ground) {
    staticFallenLeaves.clear();

    // Autumn-like colors (Base Colors)
    const float redLeaf[3] = {0.8f, 0.2f, 0.1f};
    const float orangeLeaf[3] = {0.9f, 0.5f, 0.1f};
    const float brownLeaf[3] = {0.5f, 0.3f, 0.15f};
    const float yellowLeaf[3] = {0.9f, 0.8f, 0.2f};
    
    // Number of leaves to generate
    const int numLeaves = 40; 

    for (int i = 0; i < numLeaves; ++i) {
        FallenLeaf leaf;
        
        // Random position across the foreground land (0 to WINDOW_WIDTH and 0 to RIVER_BOTTOM)
        leaf.x = (float)(rand() % WINDOW_WIDTH);
        leaf.y = (float)(rand() % (int)y_ground) + 2.0f; // Slightly above ground base

        // Random size and rotation
        leaf.size = 0.8f + (float)(rand() % 50) / 100.0f; // 0.8 to 1.3
        leaf.rotation = (float)(rand() % 360);
        
        // Randomly select a color
        int colorChoice = rand() % 4;
        if (colorChoice == 0) {
            leaf.color[0] = redLeaf[0]; leaf.color[1] = redLeaf[1]; leaf.color[2] = redLeaf[2];
        } else if (colorChoice == 1) {
            leaf.color[0] = orangeLeaf[0]; leaf.color[1] = orangeLeaf[1]; leaf.color[2] = orangeLeaf[2];
        } else if (colorChoice == 2) {
            leaf.color[0] = brownLeaf[0]; leaf.color[1] = brownLeaf[1]; leaf.color[2] = brownLeaf[2];
        } else {
            leaf.color[0] = yellowLeaf[0]; leaf.color[1] = yellowLeaf[1]; leaf.color[2] = yellowLeaf[2];
        }
        
        staticFallenLeaves.push_back(leaf);
    }
}

/**
 * NEW FUNCTION: Draws the pre-calculated fallen leaves.
 */
void drawStaticFallenLeaves(float shadowFactor) {
    for (const auto& leaf : staticFallenLeaves) {
        drawFallenLeaf(leaf.x, leaf.y, leaf.size, leaf.rotation, leaf.color, shadowFactor);
    }
}

// ===============================================
// === ANIMAL DRAWING FUNCTIONS (ADAPTED FOR SHADOW) ===
// ===============================================

// --- REALISTIC Drawing Function: Draws a Cat (Sitting pose) ---
void drawCat(float x, float y, float shadowFactor) {
    float scale = 0.5f;
    float headRadius = 8.0f * scale;
    float bodyLength = 30.0f * scale;
    float bodyHeight = 15.0f * scale;
    
    const float catBaseColor[3] = {0.4f, 0.3f, 0.2f}; // Brown/Tabby color
    const float earBaseColor[3] = {0.2f, 0.1f, 0.05f};
    const float eyeColor[3] = {0.0f, 0.0f, 0.0f};

    float catColor[3], earColor[3];
    scaleColor(catBaseColor, shadowFactor, catColor);
    scaleColor(earBaseColor, shadowFactor, earColor);
    
    glPushMatrix();
    glTranslatef(x, y, 0);
    glScalef(1.0f, 1.0f, 1.0f);
    
    // 1. Body (Curved, sitting shape)
    glColor3f(catColor[0], catColor[1], catColor[2]);
    glBegin(GL_POLYGON);
    // Base
    glVertex2f(-bodyLength / 2, 0); 
    glVertex2f(bodyLength / 2 - 5, 0);
    // Front chest/paws
    glVertex2f(bodyLength / 2 - 5, bodyHeight / 2 - 5);
    // Back curve
    glVertex2f(bodyLength / 2 - 2, bodyHeight);
    glVertex2f(0, bodyHeight + 2);
    // Backside curve
    glVertex2f(-bodyLength / 2 + 5, bodyHeight * 0.7f);
    glEnd();
    
    // 2. Head (Circle)
    float headX = bodyLength / 2 - 8;
    float headY = bodyHeight + headRadius - 5;
    drawCircle(headX, headY, headRadius, catColor);

    // Eyes (Unchanged by shadowFactor)
    drawCircle(headX - 2, headY, headRadius * 0.15f, eyeColor);
    drawCircle(headX + 2, headY, headRadius * 0.15f, eyeColor);

    // 3. Ears (Pointed)
    glColor3f(earColor[0], earColor[1], earColor[2]);
    glBegin(GL_TRIANGLES);
    // Right Ear
    glVertex2f(headX + headRadius * 0.7f, headY + headRadius * 0.5f);
    glVertex2f(headX + headRadius * 0.3f, headY + headRadius * 0.5f);
    glVertex2f(headX + headRadius * 0.5f, headY + headRadius * 1.2f);
    
    // Left Ear
    glVertex2f(headX - headRadius * 0.7f, headY + headRadius * 0.5f);
    glVertex2f(headX - headRadius * 0.3f, headY + headRadius * 0.5f);
    glVertex2f(headX - headRadius * 0.5f, headY + headRadius * 1.2f);
    glEnd();
    
    // 4. Tail (S-curve)
    glLineWidth(2.0f);
    glColor3f(catColor[0], catColor[1], catColor[2]);
    glBegin(GL_LINE_STRIP);
    glVertex2f(-bodyLength / 2 + 10, 5.0f);
    glVertex2f(-bodyLength / 2, 15.0f);
    glVertex2f(-bodyLength / 2 - 5, 5.0f);
    glVertex2f(-bodyLength / 2 + 10, 0.0f);
    glEnd();
    glLineWidth(1.0f);
    
    glPopMatrix();
}

// --- REALISTIC Drawing Function: Draws a Dog (Standing pose) ---
void drawDog(float x, float y, float shadowFactor) {
    float scale = 0.8f;
    float headRadius = 10.0f * scale;
    float bodyLength = 40.0f * scale;
    float bodyHeight = 20.0f * scale;
    float legThickness = 4.0f * scale;
    float legHeight = 15.0f * scale;
    
    const float dogBaseColor[3] = {0.6f, 0.4f, 0.2f}; // Golden/Brown color
    const float innerEarBaseColor[3] = {0.8f, 0.7f, 0.6f};
    
    float dogColor[3], innerEarColor[3];
    scaleColor(dogBaseColor, shadowFactor, dogColor);
    scaleColor(innerEarBaseColor, shadowFactor, innerEarColor);
    
    glPushMatrix();
    glTranslatef(x, y, 0);
    
    // 1. Body (Sloping back)
    glColor3f(dogColor[0], dogColor[1], dogColor[2]);
    glBegin(GL_POLYGON);
    // Base
    glVertex2f(-bodyLength / 2, 0); 
    glVertex2f(bodyLength / 2, 0);
    // Front shoulder
    glVertex2f(bodyLength / 2, bodyHeight);
    // Back slopes down slightly
    glVertex2f(-bodyLength / 2, bodyHeight * 0.8f);
    glEnd();

    // 2. Head and Neck (Circle and polygon)
    float headX = bodyLength / 2 + 2.0f;
    float headY = bodyHeight - 5.0f;
    drawCircle(headX, headY, headRadius, dogColor);
    
    // Muzzle (extended)
    glColor3f(innerEarColor[0], innerEarColor[1], innerEarColor[2]);
    glBegin(GL_POLYGON);
    glVertex2f(headX + headRadius, headY);
    glVertex2f(headX + headRadius * 1.5f, headY - headRadius * 0.5f);
    glVertex2f(headX + headRadius * 0.8f, headY - headRadius);
    glVertex2f(headX, headY - headRadius * 0.5f);
    glEnd();
    
    // Nose (black dot)
    const float noseColor[3] = {0.1f, 0.1f, 0.1f};
    drawCircle(headX + headRadius * 1.3f, headY - headRadius * 0.5f, headRadius * 0.15f, noseColor);
    
    // 3. Floppy Ears (Triangles)
    glColor3f(dogColor[0], dogColor[1], dogColor[2]);
    glBegin(GL_TRIANGLES);
    // Right Ear
    glVertex2f(headX + headRadius * 0.5f, headY + headRadius * 0.3f);
    glVertex2f(headX + headRadius * 1.2f, headY - headRadius * 0.5f);
    glVertex2f(headX + headRadius * 0.5f, headY - headRadius * 0.5f);
    glEnd();
    
    // 4. Legs (Tapered, stronger look)
    glColor3f(dogColor[0], dogColor[1], dogColor[2]);
    
    // Front Legs
    drawRect(bodyLength / 2 - legThickness * 3.5f, -legHeight, bodyLength / 2 - legThickness * 2.5f, 0);
    drawRect(bodyLength / 2 - legThickness * 6.0f, -legHeight, bodyLength / 2 - legThickness * 5.0f, 0);
    
    // Back Legs (Slight bend)
    glBegin(GL_POLYGON);
    glVertex2f(-bodyLength / 2 + legThickness * 5.5f, 0);
    glVertex2f(-bodyLength / 2 + legThickness * 4.5f, 0);
    glVertex2f(-bodyLength / 2 + legThickness * 4.5f, -legHeight * 0.7f);
    glVertex2f(-bodyLength / 2 + legThickness * 5.5f, -legHeight);
    glEnd();
    
    glBegin(GL_POLYGON);
    glVertex2f(-bodyLength / 2 + legThickness * 3.5f, 0);
    glVertex2f(-bodyLength / 2 + legThickness * 2.5f, 0);
    glVertex2f(-bodyLength / 2 + legThickness * 2.5f, -legHeight * 0.7f);
    glVertex2f(-bodyLength / 2 + legThickness * 3.5f, -legHeight);
    glEnd();
    
    // 5. Tail (Curved and lifted)
    glLineWidth(3.0f * scale);
    glBegin(GL_LINE_STRIP);
    glVertex2f(-bodyLength / 2, bodyHeight * 0.7f);
    glVertex2f(-bodyLength / 2 - 5, bodyHeight * 0.7f + 5);
    glVertex2f(-bodyLength / 2, bodyHeight * 0.7f + 10);
    glEnd();
    glLineWidth(1.0f);
    
    glPopMatrix();
}

// --- REALISTIC Drawing Function: Draws a Cow (Grazing pose) ---
void drawCow(float x, float y, float shadowFactor) {
    float scale = 1.3f;
    float headRadius = 12.0f * scale;
    float bodyLength = 60.0f * scale;
    float bodyHeight = 35.0f * scale;
    float legThickness = 8.0f * scale;
    float legHeight = 25.0f * scale;
    
    // Base Colors
    const float cowBaseColor[3] = {0.9f, 0.9f, 0.9f}; 
    const float spotBaseColor[3] = {0.15f, 0.1f, 0.05f}; // Dark Brown/Black spots
    const float muzzleBaseColor[3] = {0.9f, 0.65f, 0.65f};
    const float udderBaseColor[3] = {0.9f, 0.5f, 0.5f};
    const float hornColor[3] = {0.8f, 0.8f, 0.7f}; // Horns are mostly unaffected
    
    float cowColor[3], spotColor[3], muzzleColor[3], udderColor[3];
    scaleColor(cowBaseColor, shadowFactor, cowColor);
    scaleColor(spotBaseColor, shadowFactor, spotColor);
    scaleColor(muzzleBaseColor, shadowFactor, muzzleColor);
    scaleColor(udderBaseColor, shadowFactor, udderColor);
    
    glPushMatrix();
    glTranslatef(x, y, 0);
    
    // 1. Body (Rounded, bulky shape)
    glColor3f(cowColor[0], cowColor[1], cowColor[2]);
    glBegin(GL_POLYGON);
    // Base
    glVertex2f(-bodyLength / 2, 0);
    glVertex2f(bodyLength / 2, 0);
    // Rounded back
    glVertex2f(bodyLength / 2 + 5, bodyHeight * 0.7f);
    glVertex2f(bodyLength / 2, bodyHeight * 1.1f);
    glVertex2f(0, bodyHeight * 1.2f);
    glVertex2f(-bodyLength / 2 - 5, bodyHeight * 0.8f);
    glEnd();
    
    // 2. Body Spots (Irregular shapes)
    glColor3f(spotColor[0], spotColor[1], spotColor[2]);
    
    // Spot 1 (Large, rear)
    glBegin(GL_POLYGON);
    glVertex2f(-bodyLength * 0.2f, bodyHeight * 0.7f);
    glVertex2f(-bodyLength * 0.3f, bodyHeight * 0.4f);
    glVertex2f(-bodyLength * 0.1f, bodyHeight * 0.1f);
    glVertex2f(0.0f, bodyHeight * 0.3f);
    glEnd();

    // Spot 2 (Shoulder)
    glBegin(GL_POLYGON);
    glVertex2f(bodyLength * 0.3f, bodyHeight * 0.5f);
    glVertex2f(bodyLength * 0.2f, bodyHeight * 0.8f);
    glVertex2f(bodyLength * 0.4f, bodyHeight * 0.9f);
    glVertex2f(bodyLength * 0.5f, bodyHeight * 0.6f);
    glEnd();

    // 3. Head (Grazing position, oval shape)
    glColor3f(cowColor[0], cowColor[1], cowColor[2]);
    float headX = bodyLength / 2 + 10.0f;
    float headY = bodyHeight * 0.3f; 
    
    // Head shape
    glPushMatrix();
    glTranslatef(headX, headY, 0);
    glScalef(1.2f, 1.0f, 1.0f); // Stretch horizontally
    drawCircle(0, 0, headRadius, cowColor);
    glPopMatrix();
    
    // Muzzle (Pinkish)
    drawCircle(headX + headRadius * 1.2f, headY, headRadius * 0.5f, muzzleColor);
    
    // 4. Horns (Small, pointed)
    glColor3f(hornColor[0], hornColor[1], hornColor[2]); 
    glBegin(GL_TRIANGLES);
    glVertex2f(headX - headRadius * 0.5f, headY + headRadius * 0.8f);
    glVertex2f(headX - headRadius * 0.8f, headY + headRadius * 1.5f);
    glVertex2f(headX - headRadius * 0.3f, headY + headRadius * 1.5f);
    glEnd();

    // 5. Legs (Stocky, Tapered)
    glColor3f(cowColor[0], cowColor[1], cowColor[2]);
    
    // Front Legs
    drawRect(bodyLength / 2 - legThickness * 1.5f, -legHeight, bodyLength / 2 - legThickness * 0.5f, 0);
    drawRect(bodyLength / 2 - legThickness * 3.5f, -legHeight, bodyLength / 2 - legThickness * 2.5f, 0);
    
    // Back Legs
    drawRect(-bodyLength / 2 + legThickness * 4.5f, -legHeight, -bodyLength / 2 + legThickness * 3.5f, 0);
    drawRect(-bodyLength / 2 + legThickness * 2.5f, -legHeight, -bodyLength / 2 + legThickness * 1.5f, 0);

    // 6. Udder (Pinkish)
    drawCircle(-bodyLength * 0.1f, -5.0f, 7.0f * scale, udderColor);
    
    glPopMatrix();
}

// =============================================
// === END ANIMAL DRAWING FUNCTIONS ===
// =============================================


// --- Animation and Display Functions ---

void update(int value) {
    globalTime += 0.05f;
    
    // --- DAY-NIGHT UPDATE ---
    dayPhase += DAY_CYCLE_SPEED;
    if (dayPhase > 1.0f) {
        dayPhase -= 1.0f; // Reset phase for continuous cycle
    }
    // --- END DAY-NIGHT UPDATE ---

    // Boat movement is slow (Unchanged)
    boatX += 0.4f;
    if (boatX > WINDOW_WIDTH + 100) {
        boatX = -100;
    }
    
    // Person movement is slow (Unchanged)
    personX += 0.8f;
    if (personX > WINDOW_WIDTH + 100) {
        personX = -100;
    }

    // Bird movement (Unchanged)
    for (auto& bird : birds) {
        // tuple elements accessed by index: 0=x, 1=y, 2=animOffset
        std::get<0>(bird) += 0.5f;
        if (std::get<0>(bird) > WINDOW_WIDTH + 20) {
            std::get<0>(bird) = -20;
            std::get<1>(bird) = WINDOW_HEIGHT * 0.7f + (rand() % (int)(WINDOW_HEIGHT * 0.2f));
        }
    }


    glutPostRedisplay();

    glutTimerFunc(ANIMATION_UPDATE_RATE, update, 0);
}

void display() {
    glClear(GL_COLOR_BUFFER_BIT);

    float floatingOffset = 1.0f * sin(globalTime * 1.0f);
    float currentBoatY = boatYBase + floatingOffset;
    
    // Calculate the flapping offset once per frame
    // This value oscillates between -1 and 1
    float wingFlapCycle = sin(globalTime * 8.0f); 
    // Scale it to a pixel movement (e.g., 5 pixels)
    float wingHeightOffset = wingFlapCycle * 5.0f;
    
    // --- Calculate Shadow Factor based on dayPhase ---
    float phaseSin = std::sin(dayPhase * PI * 2.0f);
    float shadowFactor = 0.7f + 0.3f * phaseSin; // 0.7 (min brightness) to 1.0 (max brightness)
    // --- END NEW ---


    // --- 1. Draw Environment (Background: Sky, Mountains, River, and Layered Forest) ---
    drawEnvironment();
    
    // --- FIX: Draw STATIC Fallen Leaves BEFORE Grass (so leaves look like they're under the grass) ---
    drawStaticFallenLeaves(shadowFactor); 

    // --- FIX: Draw STATIC Grass on the Foreground Land ---
    drawStaticGrass(shadowFactor); 
    
    // --- 2. Draw Actual Boat (Must be drawn before foreground objects) ---
    drawBoat(boatX, currentBoatY, shadowFactor); 
    
    // --- 3. Draw Water Effects (Ripples) ---
    drawWaterEffects(boatX, currentBoatY);

    // --- 4. Draw Birds (Drawn over the mountains/distant forest but under the main foreground) ---
    for (const auto& bird : birds) {
        // The bird's up/down flight path is based on the second sine wave:
        float flightYOffset = sin(globalTime * 2.0f + std::get<2>(bird)) * 5.0f;
        // The wings' flapping motion is based on the fast sine wave:
        drawBird(std::get<0>(bird), std::get<1>(bird) + flightYOffset, 15.0f, wingHeightOffset);
    }
    

    
    // --- 6. Draw Static Houses (Drawn on top of the boat and river) ---
    
    // House 1 (Front, slightly larger, closer to the right edge)
    const float wallColor1[3] = {0.8f, 0.7f, 0.5f}; // Light yellow/tan walls
    const float roofColor1[3] = {0.6f, 0.2f, 0.1f}; // Red/Brown roof
    float house1X = WINDOW_WIDTH * 0.85;
    float house1Width = 80.0f;
    drawHouse(house1X, RIVER_BOTTOM, house1Width, 100.0f, wallColor1, roofColor1, shadowFactor); 

    // House 2 (Back, slightly smaller, placed to the left of House 1)
    const float wallColor2[3] = {0.7f, 0.6f, 0.4f}; // Darker walls
    const float roofColor2[3] = {0.4f, 0.15f, 0.1f}; // Darker roof
    float house2X = WINDOW_WIDTH * 0.73;
    drawHouse(house2X, RIVER_BOTTOM, 60.0f, 80.0f, wallColor2, roofColor2, shadowFactor); 
    
    // --- 6b. Draw Animals and New Straw Stack ---
    
    // Cow's original position (Reference for placement)
    float cowX = house2X - 150;
    float cowY = ANIMAL_GROUND_Y; 

    // NEW: Draw Straw Stack to the left of the cow
    // Cow is centered at cowX. Let's place the straw stack slightly left and centered at river bottom.
    float stackWidth = 60.0f;
    float stackHeight = 85.0f;
    float stackX = cowX - stackWidth/2 - 50.0f; // Positioned 50px left of cow's center
    
    // Draw the straw stack (Must be drawn before the cow)
    drawStrawStack(stackX, STRAW_STACK_GROUND_Y, stackWidth, stackHeight, shadowFactor);

    // Draw Cow (Largest animal, placed near the left house)
    drawCow(cowX, cowY, shadowFactor); 

    // Dog (Mid-sized, placed between the two houses)
    drawDog(house2X + 50, ANIMAL_GROUND_Y, shadowFactor); 
    
    // Cat (Smallest, placed in front of the right house)
    drawCat(house1X + 50, ANIMAL_GROUND_Y + 2.0f, shadowFactor); 

    
    // --- 7. Draw New Trees (Near Houses, also covering the boat if it passes) ---
    
    const float treeTrunkColor[3] = {0.3f, 0.2f, 0.1f};
    const float treeCrownColor[3] = {0.2f, 0.45f, 0.15f};
    
    // Tree 1 (To the left of House 2, slightly taller and larger)
    drawTree(WINDOW_WIDTH * 0.65, RIVER_BOTTOM - 50, 150.0f, 45.0f, treeTrunkColor, treeCrownColor, shadowFactor); 

    // Tree 2 (To the right of House 1, slightly shorter and bushier)
    drawTree(WINDOW_WIDTH * 0.95, RIVER_BOTTOM - 40, 120.0f, 55.0f, treeTrunkColor, treeCrownColor, shadowFactor); 

    // --- 8. Draw Walking Person (Drawn last, as the closest foreground element) ---
    drawPerson(personX, PERSON_GROUND_Y, globalTime, shadowFactor); 

    // --- 5. Draw Palm Tree (Furthest left foreground object) ---
    drawPalmTree(WINDOW_WIDTH * 0.10, 0.0, WINDOW_HEIGHT * 0.45, shadowFactor); 


    glutSwapBuffers();
}

// --- Main Graphics Functions ---

void init() {
    // Use time to seed the random number generator for varied grass and bird starting positions
    srand(time(0)); 
    
    glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
    
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    // Use the WINDOW_WIDTH and WINDOW_HEIGHT for 2D coordinate system
    gluOrtho2D(0, WINDOW_WIDTH, 0, WINDOW_HEIGHT);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    // Enable anti-aliasing for smoother lines and polygons
    glEnable(GL_LINE_SMOOTH);
    glEnable(GL_POLYGON_SMOOTH);
    glHint(GL_LINE_SMOOTH_HINT, GL_NICEST);
    glHint(GL_POLYGON_SMOOTH_HINT, GL_NICEST);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // FIX: Generate static grass data once upon initialization
    generateStaticGrass(RIVER_BOTTOM);
    
    // NEW: Generate static fallen leaves data once upon initialization
    generateStaticFallenLeaves(RIVER_BOTTOM);

    // Initialize birds
    for (int i = 0; i < 5; ++i) {
        float birdX = (rand() % WINDOW_WIDTH);
        float birdY = WINDOW_HEIGHT * 0.7f + (rand() % (int)(WINDOW_HEIGHT * 0.2f)); // Upper part of sky
        float animOffset = (float)(rand() % 100) / 100.0f * PI * 2.0f; // Random phase for flight path animation
        birds.emplace_back(birdX, birdY, animOffset);
    }
    
    // Start the animation timer
    glutTimerFunc(ANIMATION_UPDATE_RATE, update, 0);
}

void reshape(int w, int h) {
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    // Maintain the 2D aspect ratio based on defined constants
    gluOrtho2D(0, WINDOW_WIDTH, 0, WINDOW_HEIGHT);
    glMatrixMode(GL_MODELVIEW);
}

// --- Main function entry point ---

int main(int argc, char** argv) {
    // 1. Initialize GLUT
    glutInit(&argc, argv);
    
    // 2. Set up display mode (double buffer for smooth animation, RGB color)
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    
    // 3. Set window size and initial position
    glutInitWindowSize(WINDOW_WIDTH, WINDOW_HEIGHT);
    glutInitWindowPosition(100, 100);
    
    // 4. Create the window
    glutCreateWindow("Animated Village Scene (Day/Night Cycle)");

    // 5. Initialize OpenGL settings and scene data
    init();
    
    // 6. Register callbacks
    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    
    // 7. Enter the main event loop
    glutMainLoop();

    return 0;
}
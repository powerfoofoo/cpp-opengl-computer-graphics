#include <cmath>
#include <cstdlib> // for rand
#include <vector>

#ifdef __APPLE__
    #include <GLUT/glut.h>
#else
    #include <GL/glut.h>
#endif

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// ==========================================
//               GLOBAL STATE
// ==========================================

float g_Time = 0.0f;       // Animation timer
float g_bgScaleX = 1.0f;   // Aspect ratio correction X
float g_bgScaleY = 1.0f;   // Aspect ratio correction Y

struct Hex {
    float x;
    float y;      // Center position
    float radius;    // Size
    float r;
    float g;
    float b;   // Color
};

std::vector<Hex> bgHexagons;

// ==========================================
//           GEOMETRY HELPERS
// ==========================================

// Draws a filled circle (used for eyes and particles)
void drawCircle(float x, float y, float r, int segments) {
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(x, y);
    for (int i = 0; i <= segments; ++i) {
        float theta = 2.0f * M_PI * float(i) / float(segments);
        glVertex2f(x + r * cos(theta), y + r * sin(theta));
    }
    glEnd();
}

// Draws a single hexagon at (0,0) - intended to be translated
void drawHexagon(float radius) {
    // 1. Draw Filled Shape
    glBegin(GL_POLYGON);
    for (int i = 0; i < 6; ++i) {
        float angle = i * (2.0f * M_PI / 6.0f) + (M_PI / 6.0f); // +30 deg for pointy top
        glVertex2f(radius * cos(angle), radius * sin(angle));
    }
    glEnd();

    // 2. Draw White Outline (Mosaic look)
    glColor3f(1.0f, 1.0f, 1.0f);
    glLineWidth(1.0f);
    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < 6; ++i) {
        float angle = i * (2.0f * M_PI / 6.0f) + (M_PI / 6.0f);
        glVertex2f(radius * cos(angle), radius * sin(angle));
    }
    glEnd();
}

// ==========================================
//           BACKGROUND LOGIC
// ==========================================

// Generates static hexagon data (positions & colors) once at startup
void initBackground() {
    bgHexagons.clear();

    float radius = 0.10f;
    float width = sqrt(3.0f) * radius;
    float height = 2.0f * radius;
    float horizSpacing = width;
    float vertSpacing = 0.75f * height; // Overlap for tight fit

    // Coverage buffer (+6) to handle wide/tall screens
    int cols = (int)(2.4f / horizSpacing) + 6;
    int rows = (int)(2.4f / vertSpacing) + 6;

    for (int y = 0; y < rows; ++y) {
        for (int x = 0; x < cols; ++x) {

            // Grid Position
            float px = -1.4f + x * horizSpacing;
            float py = -1.4f + y * vertSpacing;

            // Offset odd rows for honeycomb pattern
            if (y % 2 != 0) {
                px += horizSpacing / 2.0f;
            }

            // Color Logic: Ocean Gradient (Dark Blue -> Bright Cyan)
            float hFactor = (float)y / (float)rows;
            float baseR = 0.20f + (hFactor * 0.30f);
            float baseG = 0.50f + (hFactor * 0.40f);
            float baseB = 0.80f + (hFactor * 0.20f);

            // Add random flicker for crystal effect
            float flicker = (rand() % 100 / 300.0f) - 0.08f;

            Hex newHex;
            newHex.x = px;
            newHex.y = py;
            newHex.radius = radius;
            newHex.r = fmin(1.0f, fmax(0.0f, baseR + flicker));
            newHex.g = fmin(1.0f, fmax(0.0f, baseG + flicker));
            newHex.b = fmin(1.0f, fmax(0.0f, baseB + flicker));

            bgHexagons.push_back(newHex);
        }
    }
}

// Renders the background with Sine Wave Animation
void drawAnimatedHexagons() {
    for (const auto& hex : bgHexagons) {

        // Animation Math: y = sin(x + time)
        float waveOffset = 0.05f * sin(3.0f * hex.x + g_Time);
        float currentY = hex.y + waveOffset;

        glColor3f(hex.r, hex.g, hex.b);

        glPushMatrix();
        glTranslatef(hex.x, currentY, 0.0f);
        drawHexagon(hex.radius);
        glPopMatrix();
    }
}

// ==========================================
//           WHALE COMPONENTS
// ==========================================

void drawBelly() {
    float bLight[]  = {0.92f, 0.96f, 0.99f}; // Top belly color
    float bShadow[] = {0.80f, 0.90f, 0.95f}; // Bottom belly color

    // --- Upper Belly (Lighter) ---
    glColor3f(bLight[0], bLight[1], bLight[2]);

    glBegin(GL_TRIANGLES); // Nose Tip
        glVertex2f(-0.60f,  0.00f);
        glVertex2f(-0.25f, -0.14f);
        glVertex2f(-0.25f, -0.22f);
    glEnd();

    glBegin(GL_QUADS); // Main Body
        glVertex2f(-0.25f, -0.14f);
        glVertex2f( 0.50f, -0.10f);
        glVertex2f( 0.50f, -0.18f);
        glVertex2f(-0.25f, -0.22f);
    glEnd();

    glBegin(GL_TRIANGLES); // Tail Connector
        glVertex2f( 0.50f, -0.10f);
        glVertex2f( 0.67f, -0.10f);
        glVertex2f( 0.50f, -0.35f);
    glEnd();

    // --- Lower Belly (Shadow) ---
    glColor3f(bShadow[0], bShadow[1], bShadow[2]);

    glBegin(GL_TRIANGLES); // Nose Underside
        glVertex2f(-0.60f,  0.00f);
        glVertex2f(-0.25f, -0.22f);
        glVertex2f(-0.25f, -0.40f);
    glEnd();

    glBegin(GL_QUADS); // Main Underside
        glVertex2f(-0.25f, -0.22f);
        glVertex2f( 0.50f, -0.18f);
        glVertex2f( 0.50f, -0.35f);
        glVertex2f(-0.25f, -0.40f);
    glEnd();

    glBegin(GL_TRIANGLES); // Tail Underside
        glVertex2f( 0.50f, -0.18f);
        glVertex2f( 0.67f, -0.10f);
        glVertex2f( 0.50f, -0.35f);
    glEnd();

    // --- Striations (Texture Lines) ---
    glLineWidth(5.0f);

    // Stripe 1 (Deep Blue)
    glBegin(GL_LINE_STRIP);
        glColor3f(0.18f, 0.35f, 0.60f);
        glVertex2f(-0.56f, -0.02f);
        glColor3f(0.22f, 0.45f, 0.70f);
        glVertex2f(-0.38f, -0.22f);
        glColor3f(0.26f, 0.55f, 0.80f);
        glVertex2f(-0.30f, -0.32f);
        glColor3f(0.30f, 0.65f, 0.90f);
        glVertex2f(-0.24f, -0.38f);
        glColor3f(0.34f, 0.75f, 1.00f);
        glVertex2f( 0.50f, -0.33f);
    glEnd();

    // Stripe 2 (Mid Blue)
    glBegin(GL_LINE_STRIP);
        glColor3f(0.20f, 0.40f, 0.60f);
        glVertex2f(-0.45f, -0.06f);
        glColor3f(0.26f, 0.50f, 0.75f);
        glVertex2f(-0.34f, -0.20f);
        glColor3f(0.30f, 0.60f, 0.85f);
        glVertex2f(-0.26f, -0.28f);
        glColor3f(0.34f, 0.70f, 0.95f);
        glVertex2f(-0.20f, -0.32f);
        glColor3f(0.40f, 0.80f, 1.00f);
        glVertex2f( 0.55f, -0.27f);
    glEnd();

    // Stripe 3 (Light Blue)
    glBegin(GL_LINE_STRIP);
        glColor3f(0.24f, 0.50f, 0.70f);
        glVertex2f(-0.34f, -0.08f);
        glColor3f(0.30f, 0.60f, 0.80f);
        glVertex2f(-0.27f, -0.18f);
        glColor3f(0.36f, 0.70f, 0.90f);
        glVertex2f(-0.21f, -0.24f);
        glColor3f(0.42f, 0.80f, 1.00f);
        glVertex2f(-0.15f, -0.26f);
        glColor3f(0.50f, 0.90f, 1.00f);
        glVertex2f( 0.60f, -0.20f);
    glEnd();
}

void drawShadowLayer() {
    // Dark layer separating belly from main body
    glColor3f(0.10f, 0.15f, 0.12f);
    glBegin(GL_POLYGON);
        glVertex2f(-0.60f,  0.00f); // Nose
        glVertex2f(-0.30f, -0.12f); // Jaw
        glVertex2f( 0.00f, -0.02f); // Mid
        glVertex2f( 0.20f, -0.08f); // Rear
        glVertex2f( 0.42f,  0.00f); // Tail Connect
        glVertex2f( 0.15f, -0.10f);
        glVertex2f(-0.25f, -0.14f); // Loop back
    glEnd();
}

void drawFacetedBody() {
    // Defines the mosaic structure of the whale head and body

    // --- Head (Green/Teal Mosaic) ---

    // Snout & Bridge
    glColor3f(0.75f, 0.95f, 0.55f); // Tip
    glBegin(GL_TRIANGLES);
        glVertex2f(-0.60f, 0.05f);
        glVertex2f(-0.54f, 0.10f);
        glVertex2f(-0.48f, 0.16f);
    glEnd();

    glColor3f(0.70f, 0.90f, 0.50f); // Bridge Front
    glBegin(GL_TRIANGLES);
        glVertex2f(-0.54f, 0.10f);
        glVertex2f(-0.40f, 0.02f);
        glVertex2f(-0.48f, 0.16f);
    glEnd();

    glColor3f(0.65f, 0.85f, 0.45f); // Bridge Rear
    glBegin(GL_TRIANGLES);
        glVertex2f(-0.48f, 0.16f);
        glVertex2f(-0.30f, 0.06f);
        glVertex2f(-0.35f, 0.25f);
    glEnd();

    // Forehead & Temple
    glColor3f(0.60f, 0.82f, 0.40f);
    glBegin(GL_TRIANGLES);
        glVertex2f(-0.35f, 0.25f);
        glVertex2f(-0.10f, 0.28f);
        glVertex2f(-0.22f, 0.22f);
    glEnd();

    glColor3f(0.55f, 0.78f, 0.38f);
    glBegin(GL_TRIANGLES);
        glVertex2f(-0.35f, 0.25f);
        glVertex2f(-0.22f, 0.22f);
        glVertex2f(-0.30f, 0.06f);
    glEnd();

    // Rear Head / Ears
    glColor3f(0.50f, 0.75f, 0.35f);
    glBegin(GL_TRIANGLES);
        glVertex2f(-0.22f, 0.22f);
        glVertex2f(-0.10f, 0.28f);
        glVertex2f(-0.18f, 0.14f);
    glEnd();

    glColor3f(0.48f, 0.72f, 0.32f);
    glBegin(GL_TRIANGLES);
        glVertex2f(-0.18f, 0.14f);
        glVertex2f(-0.10f, 0.28f);
        glVertex2f(-0.15f, 0.05f);
    glEnd();

    // Cheeks & Jaw
    glColor3f(0.45f, 0.70f, 0.30f); // Rear Cheek
    glBegin(GL_TRIANGLES);
        glVertex2f(-0.30f, 0.06f);
        glVertex2f(-0.18f, 0.14f);
        glVertex2f(-0.15f, 0.05f);
    glEnd();

    glColor3f(0.42f, 0.68f, 0.28f); // Central Cheek
    glBegin(GL_TRIANGLES);
        glVertex2f(-0.40f, 0.02f);
        glVertex2f(-0.30f, 0.06f);
        glVertex2f(-0.25f,-0.14f);
    glEnd();

    glColor3f(0.38f, 0.62f, 0.24f); // Lower Cheek
    glBegin(GL_TRIANGLES);
        glVertex2f(-0.30f, 0.06f);
        glVertex2f(-0.15f, 0.05f);
        glVertex2f(-0.25f,-0.14f);
    glEnd();

    // Nose sides
    glColor3f(0.62f, 0.84f, 0.42f);
    glBegin(GL_TRIANGLES);
        glVertex2f(-0.60f, 0.05f);
        glVertex2f(-0.60f, 0.00f);
        glVertex2f(-0.54f, 0.10f);
    glEnd();

    glColor3f(0.55f, 0.78f, 0.36f); // Side Quad
    glBegin(GL_QUADS);
        glVertex2f(-0.54f, 0.10f);
        glVertex2f(-0.60f, 0.00f);
        glVertex2f(-0.45f,-0.05f);
        glVertex2f(-0.40f, 0.02f);
    glEnd();

    glColor3f(0.45f, 0.68f, 0.28f); // Lower Snout
    glBegin(GL_TRIANGLES);
        glVertex2f(-0.60f, 0.00f);
        glVertex2f(-0.25f,-0.14f);
        glVertex2f(-0.45f,-0.05f);
    glEnd();

    glColor3f(0.35f, 0.55f, 0.20f); // Jaw Connector
    glBegin(GL_TRIANGLES);
        glVertex2f(-0.45f,-0.05f);
        glVertex2f(-0.25f,-0.14f);
        glVertex2f(-0.40f, 0.02f);
    glEnd();

    // Fillers
    glColor3f(0.60f, 0.80f, 0.40f); // Cheek Filler
    glBegin(GL_TRIANGLES);
        glVertex2f(-0.48f, 0.16f);
        glVertex2f(-0.40f, 0.02f);
        glVertex2f(-0.30f, 0.06f);
    glEnd();

    glColor3f(0.50f, 0.75f, 0.35f); // Upper Filler
    glBegin(GL_TRIANGLES);
        glVertex2f(-0.48f, 0.16f);
        glVertex2f(-0.30f, 0.06f);
        glVertex2f(-0.40f, 0.02f);
    glEnd();

    glColor3f(0.55f, 0.78f, 0.38f); // Rear Filler
    glBegin(GL_TRIANGLES);
        glVertex2f(-0.22f, 0.22f);
        glVertex2f(-0.30f, 0.06f);
        glVertex2f(-0.18f, 0.14f);
    glEnd();


    // --- Mid Body (Orange Gradient) ---

    glColor3f(0.99f, 0.70f, 0.30f); // Top Left
    glBegin(GL_TRIANGLES);
        glVertex2f(-0.10f, 0.28f);
        glVertex2f( 0.25f, 0.20f);
        glVertex2f( 0.20f, 0.05f);
    glEnd();

    glColor3f(0.96f, 0.62f, 0.24f); // Top Right
    glBegin(GL_TRIANGLES);
        glVertex2f(-0.10f, 0.28f);
        glVertex2f( 0.20f, 0.05f);
        glVertex2f(-0.15f, 0.05f);
    glEnd();

    glColor3f(0.93f, 0.52f, 0.17f); // Bottom Right
    glBegin(GL_TRIANGLES);
        glVertex2f(-0.15f, 0.05f);
        glVertex2f( 0.20f, 0.05f);
        glVertex2f( 0.18f,-0.15f);
    glEnd();

    glColor3f(0.88f, 0.45f, 0.13f); // Bottom Left
    glBegin(GL_TRIANGLES);
        glVertex2f(-0.15f, 0.05f);
        glVertex2f( 0.18f,-0.15f);
        glVertex2f(-0.25f,-0.14f);
    glEnd();


    // --- Rear Body (Blue Gradient) ---
    // Transitioning from body to tail

    // Front Wedge
    glColor3f(0.25f, 0.70f, 0.95f);
    glBegin(GL_TRIANGLES);
        glVertex2f(0.25f, 0.20f);
        glVertex2f(0.20f, 0.05f);
        glVertex2f(0.40f, 0.18f);
    glEnd();

    // Underside
    glColor3f(0.18f, 0.60f, 0.88f);
    glBegin(GL_TRIANGLES);
        glVertex2f(0.20f, 0.05f);
        glVertex2f(0.35f, 0.02f);
        glVertex2f(0.40f, 0.18f);
    glEnd();

    // Mid Section
    glColor3f(0.20f, 0.58f, 0.85f);
    glBegin(GL_TRIANGLES);
        glVertex2f(0.40f, 0.18f);
        glVertex2f(0.35f, 0.02f);
        glVertex2f(0.55f, 0.14f);
    glEnd();

    glColor3f(0.14f, 0.50f, 0.80f);
    glBegin(GL_TRIANGLES);
        glVertex2f(0.35f, 0.02f);
        glVertex2f(0.42f, 0.00f);
        glVertex2f(0.55f, 0.14f);
    glEnd();

    // Bridges/Fillers (Filling gaps between Orange and Blue)
    glColor3f(0.22f, 0.62f, 0.90f);
    glBegin(GL_TRIANGLES);
        glVertex2f(0.18f,-0.15f);
        glVertex2f(0.20f, 0.05f);
        glVertex2f(0.35f, 0.02f);
    glEnd();

    // Tail Base Connectors
    glColor3f(0.18f, 0.55f, 0.88f); // Top
    glBegin(GL_TRIANGLES);
        glVertex2f(0.55f, 0.14f);
        glVertex2f(0.42f, 0.00f);
        glVertex2f(0.70f, 0.10f);
    glEnd();

    glColor3f(0.10f, 0.45f, 0.78f); // Bottom
    glBegin(GL_TRIANGLES);
        glVertex2f(0.42f, 0.00f);
        glVertex2f(0.67f,-0.10f);
        glVertex2f(0.70f, 0.10f);
    glEnd();

    // Final underside connector
    glColor3f(0.16f, 0.55f, 0.85f);
    glBegin(GL_QUADS);
        glVertex2f(0.18f, -0.15f); // Orange corner
        glVertex2f(0.35f,  0.02f); // Blue mid
        glVertex2f(0.67f, -0.02f);
        glVertex2f(0.67f, -0.10f); // Tail join
    glEnd();
}

void drawFacetedTail() {
    // Draws the animated tail part.
    // Coords are relative to the glRotate pivot point.

    // --- Peduncle (Tail Stem) ---
    // Purple Hues
    glColor3f(0.30f, 0.20f, 0.60f); // Dark side
    glBegin(GL_TRIANGLES);
        glVertex2f(0.08f,-0.38f);
        glVertex2f(0.00f, 0.00f);
        glVertex2f(0.21f, 0.24f);
    glEnd();

    glColor3f(0.42f, 0.30f, 0.75f); // Light side
    glBegin(GL_TRIANGLES);
        glVertex2f(0.08f,-0.38f);
        glVertex2f(0.21f, 0.24f);
        glVertex2f(0.19f,-0.06f);
    glEnd();

    glColor3f(0.16f, 0.55f, 0.85f); // Underside
    glBegin(GL_TRIANGLES);
        glVertex2f(0.08f,-0.38f);
        glVertex2f(0.19f,-0.06f);
        glVertex2f(0.00f, 0.00f);
    glEnd();

    // --- Neck (Stem to Fluke) ---
    float Jx = 0.20f;
    float Jy = 0.30f; // Joint point

    glColor3f(0.60f, 0.25f, 0.70f);
    glBegin(GL_TRIANGLES);
        glVertex2f(0.00f, 0.00f);
        glVertex2f(0.21f, 0.24f);
        glVertex2f(Jx, Jy);
    glEnd();

    glColor3f(0.52f, 0.20f, 0.60f);
    glBegin(GL_TRIANGLES);
        glVertex2f(0.00f, 0.00f);
        glVertex2f(Jx, Jy);
        glVertex2f(0.10f, 0.26f);
    glEnd();

    // Gap filler
    glColor3f(0.42f, 0.30f, 0.75f);
    glBegin(GL_TRIANGLES);
        glVertex2f(Jx, Jy);
        glVertex2f(0.10f, 0.26f);
        glVertex2f(0.20f, 0.50f);
    glEnd();

    // --- Flukes (The fins) ---
    float Mx = 0.2f;
    float My = 0.60f; // Center of 'W' shape

    // Center Patch (Pink/Purple)
    glColor3f(0.72f, 0.20f, 0.46f);
    glBegin(GL_TRIANGLES);
        glVertex2f(Jx, Jy+0.2f);
        glVertex2f(0.18f, 0.58f);
        glVertex2f(Mx, My);
    glEnd();

    glBegin(GL_TRIANGLES);
        glVertex2f(Jx, Jy+0.2f);
        glVertex2f(Mx, My);
        glVertex2f(0.22f, 0.58f);
    glEnd();

    // Left Fluke (Red/Pink Gradient)
    glColor3f(0.90f, 0.30f, 0.45f);
    glBegin(GL_TRIANGLES);
        glVertex2f(Mx, My);
        glVertex2f(0.18f, 0.58f);
        glVertex2f(0.16f, 0.66f);
    glEnd();

    glColor3f(0.88f, 0.28f, 0.43f);
    glBegin(GL_TRIANGLES);
        glVertex2f(Mx, My);
        glVertex2f(0.16f, 0.66f);
        glVertex2f(0.11f, 0.70f);
    glEnd();

    glColor3f(0.85f, 0.26f, 0.41f);
    glBegin(GL_TRIANGLES);
        glVertex2f(Mx, My);
        glVertex2f(0.11f, 0.70f);
        glVertex2f(0.05f, 0.74f);
    glEnd();

    glColor3f(0.80f, 0.22f, 0.38f);
    glBegin(GL_TRIANGLES);
        glVertex2f(Mx, My);
        glVertex2f(0.05f, 0.74f);
        glVertex2f(0.05f, 0.60f);
    glEnd();

    glColor3f(0.78f, 0.20f, 0.36f);
    glBegin(GL_TRIANGLES);
        glVertex2f(Mx, My);
        glVertex2f(0.05f, 0.60f);
        glVertex2f(0.18f, 0.58f);
    glEnd();

    // Left Gap Filler
    glColor3f(0.82f, 0.24f, 0.40f);
    glBegin(GL_TRIANGLES);
        glVertex2f(0.05f, 0.60f);
        glVertex2f(0.18f, 0.58f);
        glVertex2f(Jx, Jy+0.2f);
    glEnd();

    // Right Fluke (Mirrored)
    glColor3f(0.90f, 0.30f, 0.45f);
    glBegin(GL_TRIANGLES);
        glVertex2f(Mx, My);
        glVertex2f(0.22f, 0.58f);
        glVertex2f(0.24f, 0.66f);
    glEnd();

    glColor3f(0.88f, 0.28f, 0.43f);
    glBegin(GL_TRIANGLES);
        glVertex2f(Mx, My);
        glVertex2f(0.24f, 0.66f);
        glVertex2f(0.29f, 0.70f);
    glEnd();

    glColor3f(0.85f, 0.26f, 0.41f);
    glBegin(GL_TRIANGLES);
        glVertex2f(Mx, My);
        glVertex2f(0.29f, 0.70f);
        glVertex2f(0.35f, 0.74f);
    glEnd();

    glColor3f(0.80f, 0.22f, 0.38f);
    glBegin(GL_TRIANGLES);
        glVertex2f(Mx, My);
        glVertex2f(0.35f, 0.74f);
        glVertex2f(0.35f, 0.60f);
    glEnd();

    glColor3f(0.78f, 0.20f, 0.36f);
    glBegin(GL_TRIANGLES);
        glVertex2f(Mx, My);
        glVertex2f(0.35f, 0.60f);
        glVertex2f(0.22f, 0.58f);
    glEnd();

    // Right Gap Filler
    glColor3f(0.82f, 0.24f, 0.40f);
    glBegin(GL_TRIANGLES);
        glVertex2f(0.35f, 0.60f);
        glVertex2f(0.22f, 0.58f);
        glVertex2f(Jx, Jy+0.2f);
    glEnd();
}

void drawFin() {
    // 8-point outline for a bent pectoral fin
    float p[] = {
        -0.10f, -0.02f,  // A: Left
         0.03f,  0.00f,  // B: Top Ridge
         0.12f, -0.02f,  // C: Front Top
        -0.12f, -0.16f,  // D: Back Upper
         0.05f, -0.34f,  // E: Back Lower
         0.14f, -0.20f,  // F: Front Mid
         0.24f, -0.32f,  // G: Front Lower
         0.30f, -0.40f   // H: Bottom Tip
    };

    // Facet 1 (Lightest)
    glColor3f(0.98f, 0.60f, 0.60f);
    glBegin(GL_TRIANGLES);
    glVertex2f(p[0], p[1]);
    glVertex2f(p[2], p[3]);
    glVertex2f(p[6], p[7]);
    glEnd();

    // Facet 2
    glColor3f(0.95f, 0.50f, 0.50f);
    glBegin(GL_TRIANGLES);
    glVertex2f(p[2], p[3]);
    glVertex2f(p[4], p[5]);
    glVertex2f(p[10], p[11]);
    glEnd();

    // Facet 3
    glColor3f(0.92f, 0.38f, 0.38f);
    glBegin(GL_TRIANGLES);
    glVertex2f(p[2], p[3]);
    glVertex2f(p[6], p[7]);
    glVertex2f(p[10], p[11]);
    glEnd();

    // Facet 4
    glColor3f(0.88f, 0.30f, 0.30f);
    glBegin(GL_TRIANGLES);
    glVertex2f(p[6], p[7]);
    glVertex2f(p[8], p[9]);
    glVertex2f(p[10], p[11]);
    glEnd();

    // Facet 5
    glColor3f(0.83f, 0.25f, 0.25f);
    glBegin(GL_TRIANGLES);
    glVertex2f(p[8], p[9]);
    glVertex2f(p[10], p[11]);
    glVertex2f(p[12], p[13]);
    glEnd();

    // Facet 6 (Darkest)
    glColor3f(0.78f, 0.20f, 0.20f);
    glBegin(GL_TRIANGLES);
    glVertex2f(p[8], p[9]);
    glVertex2f(p[12], p[13]);
    glVertex2f(p[14], p[15]);
    glEnd();
}

void drawBlowhole() {
    float cx = -0.25f;
    float cy =  0.23f;
    float rx =  0.025f;
    float ry =  0.01f;

    // Outer Rim (White)
    glColor3f(1.0f, 1.0f, 1.0f);
    glBegin(GL_POLYGON);
    for (int i = 0; i < 360; i += 10) {
        float rad = i * (M_PI / 180.0f);
        glVertex2f(cx + (rx + 0.005f) * cos(rad), cy + (ry + 0.005f) * sin(rad));
    }
    glEnd();

    // Inner Hole (Grey)
    glColor3f(0.5f, 0.5f, 0.5f);
    glBegin(GL_POLYGON);
    for (int i = 0; i < 360; i += 10) {
        float rad = i * (M_PI / 180.0f);
        glVertex2f(cx + rx * cos(rad), cy + ry * sin(rad));
    }
    glEnd();
}

void drawSpout() {
    // Renders multiple water droplets rising from the blowhole
    const int numDrops = 4;
    float cycleDuration = 3.0f;

    for(int k=0; k<numDrops; k++) {
        glPushMatrix();

        // 1. Calculate time progression (0.0 to 1.0)
        float localTime = g_Time + (k * cycleDuration / numDrops);
        float t = fmod(localTime, cycleDuration) / cycleDuration;

        // 2. Position Calculation (Rising upward + swaying)
        float startX = -0.26f;
        float startY = 0.28f;
        float endY = 0.65f;

        float curX = startX + (sin(t * 10.0f) * 0.03f) + (t * 0.1f);
        float curY = startY + (t * (endY - startY));

        // 3. Size Calculation (Shrinks as it rises)
        float baseSize = 0.045f;
        float scale = 1.0f - (t * 0.6f);
        float w = baseSize * scale * 0.6f;
        float h = baseSize * scale;

        glTranslatef(curX, curY, 0.0f);
        float tilt = sin(g_Time * 5.0f + k) * 0.01f;

        // 4. Draw Pyramid Droplet
        // Left Facet
        glColor3f(0.2f, 0.75f, 0.95f);
        glBegin(GL_TRIANGLES);
        glVertex2f(tilt, h);
        glVertex2f(-w, 0.0f);
        glVertex2f(-w/3.0f, 0.0f);
        glEnd();

        // Center Facet
        glColor3f(0.4f, 0.90f, 1.0f);
        glBegin(GL_TRIANGLES);
        glVertex2f(tilt, h);
        glVertex2f(-w/3.0f, 0.0f);
        glVertex2f(w/3.0f, 0.0f);
        glEnd();

        // Right Facet
        glColor3f(0.3f, 0.85f, 0.98f);
        glBegin(GL_TRIANGLES);
        glVertex2f(tilt, h);
        glVertex2f(w/3.0f, 0.0f);
        glVertex2f(w, 0.0f);
        glEnd();

        // Bottom Shadow
        glColor3f(0.15f, 0.55f, 0.85f);
        glBegin(GL_TRIANGLES);
        glVertex2f(-w, 0.0f);
        glVertex2f(0.0f, -h);
        glVertex2f(w, 0.0f);
        glEnd();

        glPopMatrix();
    }
}

// ==========================================
//          MAIN RENDERING PIPELINE
// ==========================================

void display() {
    glClear(GL_COLOR_BUFFER_BIT);
    glLoadIdentity();

    // 1. Draw Background (Animated Hexagons)
    glPushMatrix();
        glScalef(g_bgScaleX, g_bgScaleY, 1.0f); // Maintain aspect ratio
        drawAnimatedHexagons();
    glPopMatrix();

    // 2. Draw Whale (Centered & Floating)
    glPushMatrix();
        // Floating Sine Wave Animation
        float bobY = sin(g_Time * 1.5f) * 0.03f;
        glTranslatef(0.0f, bobY, 0.0f);
        glScalef(1.2f, 1.2f, 1.0f);

        drawBelly();
        drawShadowLayer();
        drawFacetedBody();

        // Animated Tail (Pivot & Wag)
        glPushMatrix();
            glTranslatef(0.70f, 0.10f, 0.0f); // Pivot Point
            float tailWag = -72.0f + sin(g_Time * 2.8f) * 4.0f;
            glRotatef(tailWag, 0.0f, 0.0f, 1.0f);
            drawFacetedTail();
        glPopMatrix();

        // Animated Fin (Pivot & Flap)
        glPushMatrix();
            float finWag = cos(g_Time * 3.0f) * 8.0f;
            glRotatef(finWag, 0.0f, 0.0f, 1.0f);
            drawFin();
        glPopMatrix();

        // Eye
        glColor3f(1.0f, 1.0f, 1.0f);
        drawCircle(-0.25f, -0.05f, 0.035f, 32);       // Sclera
        glColor3f(0.1f, 0.1f, 0.1f);
        drawCircle(-0.24f, -0.048f, 0.012f, 16);      // Pupil

        drawBlowhole();
        drawSpout();

    glPopMatrix();

    glutSwapBuffers();
}

void update(int value) {
    g_Time += 0.025f; // Controls animation speed
    glutPostRedisplay();
    glutTimerFunc(16, update, 0); // 60 FPS target
}

void reshape(int w, int h) {
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();

    float aspect = (float)w / (float)h;

    // Aspect Ratio Correction to keep the hexagon grid uniform
    if (w >= h) {
        gluOrtho2D(-aspect, aspect, -1.0f, 1.0f);
        g_bgScaleX = aspect;
        g_bgScaleY = 1.0f;
    } else {
        gluOrtho2D(-1.0f, 1.0f, -1.0f / aspect, 1.0f / aspect);
        g_bgScaleX = 1.0f;
        g_bgScaleY = 1.0f / aspect;
    }
    glMatrixMode(GL_MODELVIEW);
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowSize(900, 400);
    glutCreateWindow("Geometric Whale");

    initBackground();

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutTimerFunc(0, update, 0);

    glutMainLoop();
    return 0;
}

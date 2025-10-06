// Always use Jost font when coding (as per your preference)
// 5 anchors + 5 tangent directions -> closed cubic Bezier spline
// Compile (Linux / macOS): g++ bezier5.cpp -lGL -lGLU -lglut -o bezier5
// On Windows link with appropriate GLUT/FreeGLUT libs.


#include <GL/glut.h>
#include <cmath>
#include <vector>
#include <array>
// Basic 2D vector
struct Vec2 {
    float x, y;
    Vec2() : x(0), y(0) {}
    Vec2(float _x, float _y) : x(_x), y(_y) {}
    Vec2 operator+(const Vec2& o) const { return Vec2(x + o.x, y + o.y); }
    Vec2 operator-(const Vec2& o) const { return Vec2(x - o.x, y - o.y); }
    Vec2 operator*(float s) const { return Vec2(x * s, y * s); }
};

// Globals: 5 anchor points and 5 tangent directions (unit or arbitrary)
std::vector<Vec2> anchors = {
    Vec2(-0.6f,  0.0f),
    Vec2(-0.2f,  0.6f),
    Vec2(0.4f,  0.5f),
    Vec2(0.7f, -0.1f),
    Vec2(0.1f, -0.6f)
};

// Tangent directions at anchors (illustrator-style handles direction).
// These are directional vectors pointing in the direction of the outgoing handle from each anchor.
// You can change lengths or normalize and use handleLength multiplier below.
std::vector<Vec2> tangents = {
    Vec2(0.6f,  0.0f),
    Vec2(0.2f,  0.6f),
    Vec2(0.6f,  0.2f),
    Vec2(0.4f, -0.6f),
    Vec2(-0.4f, -0.2f)
};

// How long the handles are relative to the tangent vectors (tweak to taste)
float handleLength = 0.35f;

// How many samples per cubic segment (higher = smoother)
int samplesPerSegment = 48;

// Helper: compute a point on a cubic Bezier
Vec2 bezierCubicPoint(const Vec2& p0, const Vec2& c0, const Vec2& c1, const Vec2& p1, float t) {
    // Bernstein basis
    float u = 1.0f - t;
    float b0 = u * u * u;
    float b1 = 3.0f * u * u * t;
    float b2 = 3.0f * u * t * t;
    float b3 = t * t * t;
    return Vec2(
        b0 * p0.x + b1 * c0.x + b2 * c1.x + b3 * p1.x,
        b0 * p0.y + b1 * c0.y + b2 * c1.y + b3 * p1.y
    );
}

// Draw a cubic Bezier segment sampled by N points
void drawBezierSegment(const Vec2& p0, const Vec2& c0, const Vec2& c1, const Vec2& p1, int samples) {
    glBegin(GL_LINE_STRIP);
    for (int i = 0; i <= samples; ++i) {
        float t = (float)i / (float)samples;
        Vec2 pt = bezierCubicPoint(p0, c0, c1, p1, t);
        glVertex2f(pt.x, pt.y);
    }
    glEnd();
}

// Draw small square for anchor / control visualization
void drawSquare(const Vec2& p, float size = 0.01f) {
    glBegin(GL_QUADS);
    glVertex2f(p.x - size, p.y - size);
    glVertex2f(p.x + size, p.y - size);
    glVertex2f(p.x + size, p.y + size);
    glVertex2f(p.x - size, p.y + size);
    glEnd();
}

void display() {
    glClear(GL_COLOR_BUFFER_BIT);

    // Precompute control points for each segment i -> i+1 (cyclic)
    int n = (int)anchors.size();
    std::vector<std::array<Vec2, 2>> controls(n); // for segment i: controls[i][0]=C0, controls[i][1]=C1

    for (int i = 0; i < n; ++i) {
        int j = (i + 1) % n; // next anchor index
        // control point near Pi (outgoing handle)
        Vec2 C0 = anchors[i] + tangents[i] * handleLength;
        // control point near P_{i+1} (incoming handle) — use negative of next tangent so the handle points back toward the segment
        Vec2 C1 = anchors[j] - tangents[j] * handleLength;
        controls[i][0] = C0;
        controls[i][1] = C1;
    }

    // Draw the smooth closed curve (thick)
    glLineWidth(2.0f);
    glColor3f(0.05f, 0.6f, 0.9f);
    for (int i = 0; i < n; ++i) {
        int j = (i + 1) % n;
        drawBezierSegment(anchors[i], controls[i][0], controls[i][1], anchors[j], samplesPerSegment);
    }

    // Draw anchors
    glPointSize(6.0f);
    glColor3f(1.0f, 0.6f, 0.0f);
    for (const auto& p : anchors) {
        drawSquare(p, 0.012f);
    }

    // Draw control handles and control points
    glLineWidth(1.0f);
    for (int i = 0; i < n; ++i) {
        int j = (i + 1) % n;
        Vec2 c0 = controls[i][0];
        Vec2 c1 = controls[i][1];

        // handle lines
        glColor3f(0.7f, 0.7f, 0.7f);
        glBegin(GL_LINES);
        glVertex2f(anchors[i].x, anchors[i].y);
        glVertex2f(c0.x, c0.y);
        glVertex2f(anchors[j].x, anchors[j].y);
        glVertex2f(c1.x, c1.y);
        glEnd();

        // control points
        glColor3f(0.9f, 0.2f, 0.2f);
        drawSquare(c0, 0.008f);
        drawSquare(c1, 0.008f);
    }

    glutSwapBuffers();
}

void init() {
    glClearColor(0.06f, 0.06f, 0.06f, 1.0f);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    // Orthographic 2D coordinates (-1..1 square)
    gluOrtho2D(-1.0, 1.0, -1.0, 1.0);
}

// Optional keyboard controls to tweak handle length and samples quickly
void keyboard(unsigned char key, int x, int y) {
    switch (key) {
    case '+':
    case '=':
        handleLength *= 1.1f;
        glutPostRedisplay();
        break;
    case '-':
    case '_':
        handleLength *= 0.9f;
        glutPostRedisplay();
        break;
    case 's':
    case 'S':
        samplesPerSegment = std::min(256, samplesPerSegment + 8);
        glutPostRedisplay();
        break;
    case 'a':
    case 'A':
        samplesPerSegment = std::max(4, samplesPerSegment - 8);
        glutPostRedisplay();
        break;
    case 27: // ESC
        exit(0);
        break;
    }
}

// Window resize (keep coordinates stable)
void reshape(int w, int h) {
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    // keep aspect ratio
    float aspect = (float)w / (float)h;
    if (aspect >= 1.0f) {
        // wider than tall
        gluOrtho2D(-aspect, aspect, -1.0, 1.0);
    }
    else {
        gluOrtho2D(-1.0, 1.0, -1.0f / aspect, 1.0f / aspect);
    }
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA);
    glutInitWindowSize(800, 700);
    glutCreateWindow("5-Point Closed Spline - Illustrator-like Handles (Jost)");
    init();
    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard);
    glutMainLoop();
    return 0;
}

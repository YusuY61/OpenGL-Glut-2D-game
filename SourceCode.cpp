/*
 CTIS164 - Homework 2

 NAME SURNAME: Yusuf Yarimbas
 STUDENT ID: 22302016
 SECTION: 01
 HOMEWORK: 2

 ADDITIONAL FEATURES:
 * Balloon explosion effect 
 * Streak counter with double points bonus (>= 3 streak)
 * Score-based fire rate increase (doubles every 10 points)
 
 */

#define _CRT_SECURE_NO_WARNINGS
#define _USE_MATH_DEFINES

#include <math.h>
#include <GL/glut.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>
#include <stdarg.h>


#define WINDOW_WIDTH    1000
#define WINDOW_HEIGHT   700
#define GAME_TIMER_PERIOD 20
#define COUNTDOWN_TIMER_PERIOD 1000
#define BALLOON_COUNT  5
#define MAX_ARROWS     20

#define HEADER_HEIGHT     60
#define FOOTER_HEIGHT     60
#define BALLOON_RADIUS 40.0f
#define ARROW_SPEED    8.0f
#define BOW_BASE_X (-WINDOW_WIDTH / 2.0f + 80)
#define BOW_MOVE_SPEED 15.0f
#define EXPLOSION_FRAMES 25

static const float D2R = (float)M_PI / 180.0f;

typedef struct {
    bool active;
    float x, y;
} Arrow;

int winWidth = WINDOW_WIDTH, winHeight = WINDOW_HEIGHT;
int timeRemaining = 30;
int score = 0;
int shots = 0;
bool animating = false;
int currentStreak = 0;
int fireRateMultiplier = 1;
int fireCooldownCounter = 0;

float bowY = 0;
Arrow arrows[MAX_ARROWS];
#define CLOUD_COUNT 4 
float cloudX[CLOUD_COUNT];
float cloudY[CLOUD_COUNT];
float balloonX[BALLOON_COUNT];
float balloonY[BALLOON_COUNT];
float balloonSpeed[BALLOON_COUNT];
int   explosionFrame[BALLOON_COUNT] = { 0 };
float explosionX[BALLOON_COUNT];
float explosionY[BALLOON_COUNT];

void InitGlobals();
void countdownTimer(int value);
void gameTimer(int value);
void onSpecial(int key, int x, int y);
void onKey(unsigned char key, int x, int y);
void onResize(int w, int h);
void display();
void circle(int x, int y, int r);
void vprint(int x, int y, void* font, const char* string, ...);
int calculateFireRateMultiplier(int currentScore);
int findInactiveArrow();
void respawnBalloon(int index);
void drawHeader();
void drawFooter();
void drawBackgroundElements();
void drawClouds();
void drawBowAndStaticArrow();
void drawBalloons();
void drawExplosions();
void drawFlyingArrows();
void updateClouds();
void updateBalloons();
void updateArrows();
void updateExplosions();
void Init();

void circle(int x, int y, int r) {
    if (r <= 0) return;
    glBegin(GL_POLYGON);
    for (int i = 0; i < 360; i += 15)
        glVertex2f(x + r * cosf(i * D2R), y + r * sinf(i * D2R));
    glEnd();
}

void vprint(int x, int y, void* font, const char* string, ...) {
    va_list ap;
    char str[1024];
    va_start(ap, string);
#ifdef _WIN32
    vsprintf_s(str, 1024, string, ap);
#else
    vsnprintf(str, 1024, string, ap);
#endif
    va_end(ap);
    glRasterPos2f(x, y);
    for (int i = 0; i < (int)strlen(str); i++) {
        glutBitmapCharacter(font, str[i]);
    }
}

void drawHeader() {
    glColor3f(0.5f, 0.5f, 0.5f);
    glRectf(-winWidth / 2.0f, winHeight / 2.0f, winWidth / 2.0f, winHeight / 2.0f - HEADER_HEIGHT);
    glColor3f(1, 1, 1);
    int yPos = winHeight / 2 - HEADER_HEIGHT / 2 - 6; 
    vprint(-winWidth / 2 + 20, yPos, GLUT_BITMAP_HELVETICA_18, "Time: %d", timeRemaining);
    vprint(-winWidth / 2 + 160, yPos, GLUT_BITMAP_HELVETICA_18, "Score: %d", score);
    vprint(winWidth / 2 - 310, yPos, GLUT_BITMAP_HELVETICA_18, "Streak: %d", currentStreak);
    vprint(winWidth / 2 - 215, yPos, GLUT_BITMAP_HELVETICA_18, "Rate of Fire: %dx", fireRateMultiplier);
    vprint(winWidth / 2 - 80, yPos, GLUT_BITMAP_HELVETICA_18, "Shots: %d", shots);

    int statusMsgX = 0; 
    if (!animating && timeRemaining > 0) {
        glColor3f(1, 1, 0);
        vprint(statusMsgX - 80, yPos, GLUT_BITMAP_HELVETICA_18, "PAUSED (F1 to Resume)");
    }
    else if (timeRemaining <= 0) {
        glColor3f(1, 0, 0);
        vprint(statusMsgX - 90, yPos, GLUT_BITMAP_HELVETICA_18, "GAME OVER! (F1 to Restart)");
    }
    else if (!animating && timeRemaining == 30) {
        glColor3f(0, 1, 0);
        vprint(statusMsgX - 60, yPos, GLUT_BITMAP_HELVETICA_18, "Press F1 to Start");
    }
}

void drawFooter() {
    glColor3f(1.0f, 0.647f, 0.0f);
    glRectf(-winWidth / 2.0f, -winHeight / 2.0f, winWidth / 2.0f, -winHeight / 2.0f + FOOTER_HEIGHT);
    glColor3f(1, 1, 1);
    int yPos = -winHeight / 2 + FOOTER_HEIGHT - 25; 
    vprint(-winWidth / 2 + 20, yPos, GLUT_BITMAP_HELVETICA_18, "F1: Start/Pause/Resume/Restart | Arrow Keys: Move Bow | Space: Fire | ESC: Exit");
}

void drawBackgroundElements() {
    glColor3f(0.196f, 0.804f, 0.196f);
    glRectf(-winWidth * 1.5f, -winHeight / 2.0f + FOOTER_HEIGHT, winWidth * 1.5f, HEADER_HEIGHT);
    glColor3f(0.0f, 0.408f, 0.741f);
    glBegin(GL_POLYGON);
    glVertex2f(-20, HEADER_HEIGHT); glVertex2f(20, HEADER_HEIGHT);
    glVertex2f(winWidth / 12.0f, -winHeight / 2.0f + FOOTER_HEIGHT);
    glVertex2f(-winWidth / 12.0f, -winHeight / 2.0f + FOOTER_HEIGHT);
    glEnd();
    glColor3f(0.6f, 0.6f, 0.6f);
    glBegin(GL_TRIANGLES);
    glVertex2f(-winWidth, HEADER_HEIGHT); glVertex2f(-winWidth / 2.0f, 200); glVertex2f(0, HEADER_HEIGHT);
    glVertex2f(0, HEADER_HEIGHT); glVertex2f(winWidth / 4.0f, 180); glVertex2f(winWidth, HEADER_HEIGHT);
    glEnd();

    float treeTrunkWidth = 10.0f;
    float treeTrunkHeight = 60.0f;
    int   treeLeafMainRadius = 40;
    int   treeLeafSideRadius = 30;
    int   treeLeafOffsetX = 25;
    int   treeLeafOffsetY = 60;
    int   treeSpacing = 250;
    for (int tx = -winWidth; tx <= winWidth; tx += treeSpacing) {
        glColor3f(0.545f, 0.271f, 0.075f);
        glRectf(tx - treeTrunkWidth / 2.0f, HEADER_HEIGHT, tx + treeTrunkWidth / 2.0f, HEADER_HEIGHT + treeTrunkHeight);
        glColor3f(0.133f, 0.545f, 0.133f);
        circle(tx, HEADER_HEIGHT + treeLeafOffsetY + 30, treeLeafMainRadius);
        circle(tx - treeLeafOffsetX, HEADER_HEIGHT + treeLeafOffsetY, treeLeafSideRadius);
        circle(tx + treeLeafOffsetX, HEADER_HEIGHT + treeLeafOffsetY, treeLeafSideRadius);
    }
}

void drawClouds() {
    glColor3f(1, 1, 1);
    int cloudMainRadius = 30;
    int cloudSideRadius = 20;
    int cloudSideOffsetX = 30;
    int cloudSideOffsetY = 10;
    for (int i = 0; i < CLOUD_COUNT; i++) {
        circle((int)cloudX[i], (int)cloudY[i], cloudMainRadius);
        circle((int)cloudX[i] - cloudSideOffsetX, (int)cloudY[i] + cloudSideOffsetY, cloudSideRadius);
        circle((int)cloudX[i] + cloudSideOffsetX, (int)cloudY[i] + cloudSideOffsetY, cloudSideRadius);
    }
}

void drawBowAndStaticArrow() {
    float bx = BOW_BASE_X;
    float by = bowY;
    float bh = 60.0f; 
    float bw = 45.0f; 
    glColor3f(0.824f, 0.412f, 0.118f);
    glLineWidth(4);
    glBegin(GL_LINE_STRIP);
    for (float t = 0; t <= 1; t += 0.02f) {
        float ox = (1 - t) * (-bw) + t * bw;
        float oy = 4 * (t - t * t) * bh;
        glVertex2f(bx + oy, by - ox);
    }
    glEnd();
    glColor3f(0, 0, 0);
    glLineWidth(2);
    glBegin(GL_LINES);
    glVertex2f(bx, by + bw);
    glVertex2f(bx, by - bw);
    glEnd();
    glLineWidth(1);
    float nt = 0.5f;
    float nox = (1 - nt) * (-bw) + nt * bw;
    float noy = 4 * (nt - nt * nt) * bh;
    float nx = bx + noy;
    float ny = by - nox;
    glColor3f(0, 0, 0);
    circle((int)nx, (int)ny, 5);

    if (animating && timeRemaining > 0 && fireCooldownCounter == 0) {
        float arrowLength = 36.0f;
        float arrowHeadBaseOffset = 5.0f;
        float arrowHeadHalfWidth = 3.0f;

        glColor3f(0.545f, 0.271f, 0.075f);
        glLineWidth(3);
        glBegin(GL_LINES);
        glVertex2f(bx, ny);
        glVertex2f(nx + arrowLength, ny);
        glEnd();
        glBegin(GL_TRIANGLES);
        glVertex2f(nx + arrowLength, ny);
        glVertex2f(nx + arrowLength - arrowHeadBaseOffset, ny + arrowHeadHalfWidth);
        glVertex2f(nx + arrowLength - arrowHeadBaseOffset, ny - arrowHeadHalfWidth);
        glEnd();
        glLineWidth(1);
    }
}

void drawFlyingArrows() {
    float arrowLength = 36.0f;
    float arrowHeadBaseOffset = 5.0f;
    float arrowHeadHalfWidth = 3.0f;

    glColor3f(0.545f, 0.271f, 0.075f);
    glLineWidth(3);
    for (int i = 0; i < MAX_ARROWS; i++) {
        if (arrows[i].active) {
            glBegin(GL_LINES);
            glVertex2f(arrows[i].x - arrowLength, arrows[i].y);
            glVertex2f(arrows[i].x, arrows[i].y);
            glEnd();
            glBegin(GL_TRIANGLES);
            glVertex2f(arrows[i].x, arrows[i].y);
            glVertex2f(arrows[i].x - arrowHeadBaseOffset, arrows[i].y + arrowHeadHalfWidth);
            glVertex2f(arrows[i].x - arrowHeadBaseOffset, arrows[i].y - arrowHeadHalfWidth);
            glEnd();
        }
    }
    glLineWidth(1);
}

void drawBalloons() {
    float balloonStringLength = 30.0f;
    for (int i = 0; i < BALLOON_COUNT; ++i) {
        if (explosionFrame[i] == 0) {
            glColor3f(1, 0, 0);
            circle((int)balloonX[i], (int)balloonY[i], (int)BALLOON_RADIUS);
            glColor3f(0, 0, 0);
            glLineWidth(1);
            glBegin(GL_LINES);
            glVertex2f(balloonX[i], balloonY[i] - BALLOON_RADIUS);
            glVertex2f(balloonX[i], balloonY[i] - BALLOON_RADIUS - balloonStringLength);
            glEnd();
        }
    }
}

void drawExplosions() {
    for (int i = 0; i < BALLOON_COUNT; ++i) {
        if (explosionFrame[i] > 0) {
            float progress = 1.0f - (explosionFrame[i] / (float)EXPLOSION_FRAMES);
            float r = BALLOON_RADIUS * (1.0f + progress * 0.5f);
            glColor3f(1.0f, 0.5f + 0.5f * progress, 0.0f);
            glLineWidth(2);
            glBegin(GL_LINE_LOOP);
            for (int ang = 0; ang < 360; ang += 45) {
                float randomFactor = (rand() / (float)RAND_MAX) * 0.4f * r;
                glVertex2f(explosionX[i] + (r + randomFactor) * cosf(ang * D2R),
                    explosionY[i] + (r + randomFactor) * sinf(ang * D2R));
            }
            glEnd();
            glLineWidth(1);
        }
    }
}

void display() {
    glClearColor(0.529f, 0.808f, 0.922f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    drawHeader();
    drawFooter();
    glEnable(GL_SCISSOR_TEST);
    glScissor(0, FOOTER_HEIGHT, winWidth, (winHeight - HEADER_HEIGHT - FOOTER_HEIGHT));
    glPushMatrix();
    drawBackgroundElements();
    drawClouds();
    drawBowAndStaticArrow();
    drawBalloons();
    drawExplosions();
    drawFlyingArrows();
    glPopMatrix();
    glDisable(GL_SCISSOR_TEST);
    glutSwapBuffers();
}

int calculateFireRateMultiplier(int currentScore) {
    int multiplier;
    int maxFireRateMultiplier = 16; 
    if (currentScore < 10) { multiplier = 1; }
    else if (currentScore < 20) { multiplier = 2; }
    else if (currentScore < 30) { multiplier = 4; }
    else if (currentScore < 40) { multiplier = 8; }
    else { multiplier = maxFireRateMultiplier; }
    return multiplier;
}

int findInactiveArrow() {
    for (int i = 0; i < MAX_ARROWS; i++) {
        if (!arrows[i].active) {
            return i;
        }
    }
    return -1;
}

void respawnBalloon(int index) {
    float gameAreaStartX = -winWidth / 2.0f;
    float gameAreaWidth = winWidth;
    float spawnAreaStartX = gameAreaStartX + gameAreaWidth / 3.0f;
    float minX = spawnAreaStartX + BALLOON_RADIUS;
    float maxX = winWidth / 2.0f - BALLOON_RADIUS;
    if (minX > maxX) minX = maxX - 1;
    balloonX[index] = minX + (rand() / (float)RAND_MAX) * (maxX - minX);
    balloonY[index] = -winHeight / 2.0f - BALLOON_RADIUS - (rand() % (int)(winHeight * 0.2f));
    explosionFrame[index] = 0;
    float balloonMinSpeed = 1.0f;
    float balloonMaxSpeed = 2.0f;
    balloonSpeed[index] = balloonMinSpeed + (rand() / (float)RAND_MAX) * (balloonMaxSpeed - balloonMinSpeed);
}

void updateClouds() {
    float cloudSpeed = 0.3f; 
    int cloudMainRadius = 30; 
    int cloudSideOffsetX = 30; 
    for (int i = 0; i < CLOUD_COUNT; ++i) {
        cloudX[i] += cloudSpeed;
        if (cloudX[i] - (cloudMainRadius + cloudSideOffsetX) > winWidth / 2.0f)
            cloudX[i] = -winWidth / 2.0f - (cloudMainRadius + cloudSideOffsetX);
    }
}

void updateBalloons() {
    float balloonStringLength = 30.0f;
    for (int i = 0; i < BALLOON_COUNT; ++i) {
        if (explosionFrame[i] == 0) {
            balloonY[i] += balloonSpeed[i];
            if (balloonY[i] - BALLOON_RADIUS - balloonStringLength > winHeight / 2.0f - HEADER_HEIGHT) {
                respawnBalloon(i);
            }
        }
    }
}

void updateArrows() {
    for (int arrowIdx = 0; arrowIdx < MAX_ARROWS; arrowIdx++) {
        if (arrows[arrowIdx].active) {
            arrows[arrowIdx].x += ARROW_SPEED;
            bool hitOccurred = false;
            for (int balloonIdx = 0; balloonIdx < BALLOON_COUNT; ++balloonIdx) {
                if (explosionFrame[balloonIdx] == 0) {
                    float dx = arrows[arrowIdx].x - balloonX[balloonIdx];
                    float dy = arrows[arrowIdx].y - balloonY[balloonIdx];
                    float distSq = dx * dx + dy * dy;
                    if (distSq < BALLOON_RADIUS * BALLOON_RADIUS) {
                        explosionX[balloonIdx] = balloonX[balloonIdx];
                        explosionY[balloonIdx] = balloonY[balloonIdx];
                        explosionFrame[balloonIdx] = EXPLOSION_FRAMES;
                        currentStreak++;
                        score += (currentStreak >= 3) ? 2 : 1;
                        arrows[arrowIdx].active = false;
                        hitOccurred = true;
                        fireRateMultiplier = calculateFireRateMultiplier(score);
                        break;
                    }
                }
            }
            if (!hitOccurred && arrows[arrowIdx].x > winWidth / 2.0f) {
                arrows[arrowIdx].active = false;
                currentStreak = 0;
            }
        }
    }
}

void updateExplosions() {
    for (int i = 0; i < BALLOON_COUNT; ++i) {
        if (explosionFrame[i] > 0) {
            explosionFrame[i]--;
            if (explosionFrame[i] == 0) {
                respawnBalloon(i);
            }
        }
    }
}

void InitGlobals() {
    timeRemaining = 30;
    score = 0;
    shots = 0;
    bowY = 0;
    currentStreak = 0;
    fireCooldownCounter = 0;
    fireRateMultiplier = calculateFireRateMultiplier(score);
    for (int i = 0; i < MAX_ARROWS; i++) {
        arrows[i].active = false;
    }
    cloudX[0] = -winWidth / 2.0f + 100; cloudY[0] = winHeight / 2.0f - HEADER_HEIGHT - 70;
    cloudX[1] = -winWidth / 2.0f + 300; cloudY[1] = winHeight / 2.0f - HEADER_HEIGHT - 85;
    cloudX[2] = winWidth / 2.0f - 200;  cloudY[2] = winHeight / 2.0f - HEADER_HEIGHT - 80;
    cloudX[3] = -winWidth / 2.0f + 450;  cloudY[3] = winHeight / 2.0f - HEADER_HEIGHT - 60;
    for (int i = 0; i < BALLOON_COUNT; ++i) {
        respawnBalloon(i);
    }
    animating = false;
}

void gameTimer(int value) {
    if (!animating) return;
    if (fireCooldownCounter > 0) {
        fireCooldownCounter--;
    }
    updateClouds();
    updateBalloons();
    updateArrows();
    updateExplosions();
    glutPostRedisplay();
    if (animating) {
        glutTimerFunc(GAME_TIMER_PERIOD, gameTimer, 0);
    }
}

void countdownTimer(int value) {
    if (!animating || timeRemaining <= 0) return;
    timeRemaining--;
    if (timeRemaining == 0) {
        animating = false;
    }
    glutPostRedisplay();
    if (animating && timeRemaining > 0) {
        glutTimerFunc(COUNTDOWN_TIMER_PERIOD, countdownTimer, 0);
    }
}

void onSpecial(int key, int x, int y) {
    if (key == GLUT_KEY_F1) {
        if (timeRemaining <= 0) {
            InitGlobals();
            animating = true;
            glutTimerFunc(COUNTDOWN_TIMER_PERIOD, countdownTimer, 0);
            glutTimerFunc(GAME_TIMER_PERIOD, gameTimer, 0);
        }
        else {
            animating = !animating;
            if (animating) {
                glutTimerFunc(COUNTDOWN_TIMER_PERIOD, countdownTimer, 0);
                glutTimerFunc(GAME_TIMER_PERIOD, gameTimer, 0);
            }
        }
    }
    else if (animating) {
        float bowWidth = 45.0f; 
        if (key == GLUT_KEY_UP) {
            if (bowY + bowWidth < winHeight / 2.0f - HEADER_HEIGHT) {
                bowY += BOW_MOVE_SPEED;
            }
        }
        else if (key == GLUT_KEY_DOWN) {
            if (bowY - bowWidth > -winHeight / 2.0f + FOOTER_HEIGHT) {
                bowY -= BOW_MOVE_SPEED;
            }
        }
    }
    glutPostRedisplay();
}

void onKey(unsigned char key, int x, int y) {
    if (key == ' ' && animating && timeRemaining > 0) {
        int currentRateMultiplier = calculateFireRateMultiplier(score);
        int shotsPerSecond = currentRateMultiplier;
        int requiredDelayMillis = (shotsPerSecond > 0) ? (1000 / shotsPerSecond) : 10000;
        if (fireCooldownCounter == 0) {
            int arrowIndex = findInactiveArrow();
            if (arrowIndex != -1) {
                arrows[arrowIndex].active = true;
                shots++;
                fireCooldownCounter = (int)ceilf((float)requiredDelayMillis / GAME_TIMER_PERIOD);
                if (fireCooldownCounter <= 0) fireCooldownCounter = 1;
                float bx = BOW_BASE_X; float by = bowY; float bh = 60.0f; float bw = 45.0f;
                float arrowLength = 36.0f;
                float t = 0.5f;
                float nox = (1 - t) * (-bw) + t * bw;
                float noy = 4 * (t - t * t) * bh;
                arrows[arrowIndex].x = bx + noy + arrowLength;
                arrows[arrowIndex].y = by - nox;
            }
        }
    }
    else if (key == 27) {
        exit(0);
    }
}

void onResize(int w, int h) {
    winWidth = w; winHeight = h;
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(-w / 2.0, w / 2.0, -h / 2.0, h / 2.0, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

void Init() {
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    InitGlobals();
}

int main(int argc, char** argv) {
    srand((unsigned)time(NULL));
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_RGB | GLUT_DOUBLE);
    glutInitWindowSize(WINDOW_WIDTH, WINDOW_HEIGHT);
    glutInitWindowPosition(100, 100);
    glutCreateWindow("Yusuf Yarimbas - CTIS164 Homework 2 - Hit the Baloon With Arrow"); 
    glutDisplayFunc(display);
    glutReshapeFunc(onResize);
    glutSpecialFunc(onSpecial);
    glutKeyboardFunc(onKey);
    Init();
    printf("Press F1 to Start the Game!\n\n");
    printf("Booster 1- Every 10 points the shooting speed is doubled.\n");
    printf("Booster 2- After 3 consecutive successful shots, the score per successful shot is doubled.\n");
    glutMainLoop();
    return 0;
}
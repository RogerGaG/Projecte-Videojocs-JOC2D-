#include "MainMenu.h"
#include "Game.h"
#include <glm/gtc/matrix_transform.hpp>
#include <cmath>
#include <cstdlib>
#include <algorithm>

// ═══════════════════════════════════════════════════════════════════
//  Espai lògic fix — igual que el HUD i la resta del joc.
//  La projecció sempre és 0..LW x 0..LH independentment de la
//  mida real de la finestra; OpenGL s'encarrega d'escalar.
// ═══════════════════════════════════════════════════════════════════
static constexpr float LW = 512.f;   // amplada lògica
static constexpr float LH = 288.f;   // alçada lògica

// ───────────────────────────────────────────────────────────────────
//  Opcions
// ───────────────────────────────────────────────────────────────────
const char* MainMenu::OPTION_LABELS[MainMenu::NUM_OPTIONS] = {
    "JUGAR",
    "INSTRUCCIONS",
    "CREDITS"
};

// ───────────────────────────────────────────────────────────────────
//  Paleta  (deep space + or calent + accent verd/teal)
// ───────────────────────────────────────────────────────────────────
#define MM_BG_TOP_R    0.04f
#define MM_BG_TOP_G    0.04f
#define MM_BG_TOP_B    0.10f

#define MM_BG_BOT_R    0.07f
#define MM_BG_BOT_G    0.05f
#define MM_BG_BOT_B    0.14f

#define MM_GOLD_R      0.98f
#define MM_GOLD_G      0.82f
#define MM_GOLD_B      0.22f

#define MM_GOLD2_R     0.85f
#define MM_GOLD2_G     0.65f
#define MM_GOLD2_B     0.10f

#define MM_ACCENT_R    0.20f
#define MM_ACCENT_G    0.90f
#define MM_ACCENT_B    0.65f

#define MM_DIM_R       0.40f
#define MM_DIM_G       0.38f
#define MM_DIM_B       0.50f

#define MM_BTN_BG_R    0.08f
#define MM_BTN_BG_G    0.07f
#define MM_BTN_BG_B    0.16f

#define MM_BTN_SEL_R   0.12f
#define MM_BTN_SEL_G   0.11f
#define MM_BTN_SEL_B   0.22f

#define MM_STAR_R      0.95f
#define MM_STAR_G      0.90f
#define MM_STAR_B      0.70f

// ───────────────────────────────────────────────────────────────────
//  Font 5×7  (digits + A-Z)
// ───────────────────────────────────────────────────────────────────
static const unsigned char MM_FONT_DIGIT[10][7] = {
    { 0b01110, 0b10001, 0b10011, 0b10101, 0b11001, 0b10001, 0b01110 },
    { 0b00100, 0b01100, 0b00100, 0b00100, 0b00100, 0b00100, 0b01110 },
    { 0b01110, 0b10001, 0b00001, 0b00110, 0b01000, 0b10000, 0b11111 },
    { 0b11110, 0b00001, 0b00001, 0b01110, 0b00001, 0b00001, 0b11110 },
    { 0b00010, 0b00110, 0b01010, 0b10010, 0b11111, 0b00010, 0b00010 },
    { 0b11111, 0b10000, 0b10000, 0b11110, 0b00001, 0b00001, 0b11110 },
    { 0b01110, 0b10000, 0b10000, 0b11110, 0b10001, 0b10001, 0b01110 },
    { 0b11111, 0b00001, 0b00010, 0b00100, 0b01000, 0b01000, 0b01000 },
    { 0b01110, 0b10001, 0b10001, 0b01110, 0b10001, 0b10001, 0b01110 },
    { 0b01110, 0b10001, 0b10001, 0b01111, 0b00001, 0b00001, 0b01110 },
};

static const unsigned char MM_FONT_ALPHA[26][7] = {
    { 0b01110, 0b10001, 0b10001, 0b11111, 0b10001, 0b10001, 0b10001 }, // A
    { 0b11110, 0b10001, 0b10001, 0b11110, 0b10001, 0b10001, 0b11110 }, // B
    { 0b01110, 0b10001, 0b10000, 0b10000, 0b10000, 0b10001, 0b01110 }, // C
    { 0b11100, 0b10010, 0b10001, 0b10001, 0b10001, 0b10010, 0b11100 }, // D
    { 0b11111, 0b10000, 0b10000, 0b11110, 0b10000, 0b10000, 0b11111 }, // E
    { 0b11111, 0b10000, 0b10000, 0b11110, 0b10000, 0b10000, 0b10000 }, // F
    { 0b01110, 0b10001, 0b10000, 0b10111, 0b10001, 0b10001, 0b01110 }, // G
    { 0b10001, 0b10001, 0b10001, 0b11111, 0b10001, 0b10001, 0b10001 }, // H
    { 0b01110, 0b00100, 0b00100, 0b00100, 0b00100, 0b00100, 0b01110 }, // I
    { 0b00111, 0b00010, 0b00010, 0b00010, 0b00010, 0b10010, 0b01100 }, // J
    { 0b10001, 0b10010, 0b10100, 0b11000, 0b10100, 0b10010, 0b10001 }, // K
    { 0b10000, 0b10000, 0b10000, 0b10000, 0b10000, 0b10000, 0b11111 }, // L
    { 0b10001, 0b11011, 0b10101, 0b10001, 0b10001, 0b10001, 0b10001 }, // M
    { 0b10001, 0b11001, 0b10101, 0b10011, 0b10001, 0b10001, 0b10001 }, // N
    { 0b01110, 0b10001, 0b10001, 0b10001, 0b10001, 0b10001, 0b01110 }, // O
    { 0b11110, 0b10001, 0b10001, 0b11110, 0b10000, 0b10000, 0b10000 }, // P
    { 0b01110, 0b10001, 0b10001, 0b10001, 0b10101, 0b10010, 0b01101 }, // Q
    { 0b11110, 0b10001, 0b10001, 0b11110, 0b10100, 0b10010, 0b10001 }, // R
    { 0b01111, 0b10000, 0b10000, 0b01110, 0b00001, 0b00001, 0b11110 }, // S
    { 0b11111, 0b00100, 0b00100, 0b00100, 0b00100, 0b00100, 0b00100 }, // T
    { 0b10001, 0b10001, 0b10001, 0b10001, 0b10001, 0b10001, 0b01110 }, // U
    { 0b10001, 0b10001, 0b10001, 0b10001, 0b10001, 0b01010, 0b00100 }, // V
    { 0b10001, 0b10001, 0b10001, 0b10101, 0b10101, 0b11011, 0b10001 }, // W
    { 0b10001, 0b10001, 0b01010, 0b00100, 0b01010, 0b10001, 0b10001 }, // X
    { 0b10001, 0b10001, 0b01010, 0b00100, 0b00100, 0b00100, 0b00100 }, // Y
    { 0b11111, 0b00001, 0b00010, 0b00100, 0b01000, 0b10000, 0b11111 }, // Z
};

// ═══════════════════════════════════════════════════════════════════
//  Constructor / Destructor
// ═══════════════════════════════════════════════════════════════════

MainMenu::MainMenu()
    : vao(0), vbo(0), whiteTexture(0), prog(nullptr),
    projection(1.f), screenW(512), screenH(288),
    spritesLoaded(false), active(false),
    selectedOption(0), chosenOption(Option::None),
    upWasPressed(false), downWasPressed(false), confirmWasPressed(false),
    timeMs(0.f), buttonPulseMs(0.f), fadeInMs(0.f)
{
}

MainMenu::~MainMenu()
{
    if (vao)          glDeleteVertexArrays(1, &vao);
    if (vbo)          glDeleteBuffers(1, &vbo);
    if (whiteTexture) glDeleteTextures(1, &whiteTexture);
}

// ═══════════════════════════════════════════════════════════════════
//  init
// ═══════════════════════════════════════════════════════════════════

void MainMenu::updateProjection()
{
    // Sempre espai lògic fix  0..LW , 0..LH  (Y cap avall)
    // Independentment de screenW/screenH reals.
    projection = glm::ortho(0.f, LW, LH, 0.f);
}

void MainMenu::init(ShaderProgram& shaderProgram, int screenWidth, int screenHeight)
{
    prog = &shaderProgram;
    screenW = screenWidth;
    screenH = screenHeight;
    updateProjection();   // projecció lògica fixa — no depèn de screenW/H

    // VAO / VBO
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);

    GLuint progId = prog->getProgramId();
    GLint  locPos = glGetAttribLocation(progId, "position");
    GLint  locTex = glGetAttribLocation(progId, "texCoord");

    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, 24 * sizeof(float), nullptr, GL_DYNAMIC_DRAW);
    if (locPos >= 0)
    {
        glEnableVertexAttribArray(locPos);
        glVertexAttribPointer(locPos, 2, GL_FLOAT, GL_FALSE,
            4 * sizeof(float), (void*)0);
    }
    if (locTex >= 0)
    {
        glEnableVertexAttribArray(locTex);
        glVertexAttribPointer(locTex, 2, GL_FLOAT, GL_FALSE,
            4 * sizeof(float), (void*)(2 * sizeof(float)));
    }
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    // Textura blanca 1×1
    glGenTextures(1, &whiteTexture);
    glBindTexture(GL_TEXTURE_2D, whiteTexture);
    unsigned char white[4] = { 255, 255, 255, 255 };
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0,
        GL_RGBA, GL_UNSIGNED_BYTE, white);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glBindTexture(GL_TEXTURE_2D, 0);

    // Spritesheet del personatge
    spritesLoaded = spritesheet.loadFromFile(
        "images/BugsBunnySpritesheetComplete.png", TEXTURE_PIXEL_FORMAT_RGBA);
    if (spritesLoaded)
    {
        spritesheet.setMinFilter(GL_NEAREST);
        spritesheet.setMagFilter(GL_NEAREST);
        spritesheet.setWrapS(GL_CLAMP_TO_EDGE);
        spritesheet.setWrapT(GL_CLAMP_TO_EDGE);
    }

    initParticles();
}

void MainMenu::setScreenSize(int w, int h)
{
    screenW = w; screenH = h;
    // La projecció NO canvia: sempre és l'espai lògic fix.
}

// ═══════════════════════════════════════════════════════════════════
//  Estat
// ═══════════════════════════════════════════════════════════════════

void MainMenu::show()
{
    active = true;
    fadeInMs = 0.f;
    chosenOption = Option::None;
}

void MainMenu::hide() { active = false; }
bool MainMenu::isActive() const { return active; }

void MainMenu::reset()
{
    selectedOption = 0;
    chosenOption = Option::None;
    fadeInMs = 0.f;
    timeMs = 0.f;
}

// ═══════════════════════════════════════════════════════════════════
//  Partícules de fons  (en coordenades lògiques 0..LW, 0..LH)
// ═══════════════════════════════════════════════════════════════════

static float randF(float lo, float hi)
{
    return lo + (hi - lo) * (float(std::rand()) / float(RAND_MAX));
}

void MainMenu::initParticles()
{
    for (int i = 0; i < NUM_PARTICLES; ++i)
    {
        particles[i].x = randF(0.f, LW);
        particles[i].y = randF(0.f, LH);
        particles[i].speed = randF(2.f, 8.f);
        particles[i].size = randF(0.5f, 1.8f);
        particles[i].phase = randF(0.f, 6.28f);
    }
}

void MainMenu::updateParticles(float dtSec)
{
    for (int i = 0; i < NUM_PARTICLES; ++i)
    {
        particles[i].y -= particles[i].speed * dtSec;
        if (particles[i].y < -2.f)
        {
            particles[i].y = LH + 2.f;
            particles[i].x = randF(0.f, LW);
            particles[i].phase = randF(0.f, 6.28f);
        }
    }
}

void MainMenu::renderParticles()
{
    float t = timeMs / 1000.f;
    for (int i = 0; i < NUM_PARTICLES; ++i)
    {
        float twinkle = 0.4f + 0.6f * (0.5f + 0.5f * sinf(t * 1.8f + particles[i].phase));
        float s = particles[i].size;
        drawQuad(particles[i].x - s * 0.5f, particles[i].y - s * 0.5f,
            s, s,
            MM_STAR_R, MM_STAR_G, MM_STAR_B, twinkle * 0.85f);
    }
}

// ═══════════════════════════════════════════════════════════════════
//  update
// ═══════════════════════════════════════════════════════════════════

MainMenu::Option MainMenu::update(int deltaTime)
{
    if (!active) return Option::None;

    timeMs += float(deltaTime);
    buttonPulseMs += float(deltaTime);
    if (fadeInMs < FADE_IN_TOTAL_MS)
        fadeInMs += float(deltaTime);

    updateParticles(float(deltaTime) / 1000.f);

    // ── Teclat ───────────────────────────────────────────────────
    bool upNow = Game::instance().getKey(GLFW_KEY_UP);
    bool downNow = Game::instance().getKey(GLFW_KEY_DOWN);
    bool enterNow = Game::instance().getKey(GLFW_KEY_ENTER)
        || Game::instance().getKey(GLFW_KEY_SPACE);

    if (upNow && !upWasPressed)
    {
        selectedOption = (selectedOption - 1 + NUM_OPTIONS) % NUM_OPTIONS;
        buttonPulseMs = 0.f;
    }
    if (downNow && !downWasPressed)
    {
        selectedOption = (selectedOption + 1) % NUM_OPTIONS;
        buttonPulseMs = 0.f;
    }
    if (enterNow && !confirmWasPressed && fadeInMs >= FADE_IN_TOTAL_MS)
    {
        chosenOption = static_cast<Option>(selectedOption);
        active = false;
    }

    upWasPressed = upNow;
    downWasPressed = downNow;
    confirmWasPressed = enterNow;

    return chosenOption;
}

// ═══════════════════════════════════════════════════════════════════
//  drawQuad / drawTexturedQuad  (coordenades en espai lògic)
// ═══════════════════════════════════════════════════════════════════

void MainMenu::drawQuad(float x, float y, float w, float h,
    float r, float g, float b, float a)
{
    if (!prog) return;
    float x2 = x + w, y2 = y + h;
    float verts[24] = {
        x,  y,  0.f, 0.f,
        x2, y,  0.f, 0.f,
        x2, y2, 0.f, 0.f,
        x,  y,  0.f, 0.f,
        x2, y2, 0.f, 0.f,
        x,  y2, 0.f, 0.f
    };
    prog->setUniformMatrix4f("projection", projection);
    prog->setUniformMatrix4f("modelview", glm::mat4(1.f));
    prog->setUniform2f("texCoordDispl", 0.f, 0.f);
    prog->setUniform4f("color", r, g, b, a);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, whiteTexture);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(verts), verts);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}

void MainMenu::drawTexturedQuad(Texture& tex,
    float x, float y, float w, float h,
    float u0, float v0, float u1, float v1,
    float r, float g, float b, float a)
{
    if (!prog) return;
    float x2 = x + w, y2 = y + h;
    float verts[24] = {
        x,  y,  u0, v0,
        x2, y,  u1, v0,
        x2, y2, u1, v1,
        x,  y,  u0, v0,
        x2, y2, u1, v1,
        x,  y2, u0, v1
    };
    prog->setUniformMatrix4f("projection", projection);
    prog->setUniformMatrix4f("modelview", glm::mat4(1.f));
    prog->setUniform2f("texCoordDispl", 0.f, 0.f);
    prog->setUniform4f("color", r, g, b, a);

    glActiveTexture(GL_TEXTURE0);
    tex.use();
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(verts), verts);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}

// ═══════════════════════════════════════════════════════════════════
//  Font 5×7
// ═══════════════════════════════════════════════════════════════════

void MainMenu::drawDigit(int d, float x, float y, float sc,
    float r, float g, float b)
{
    if (d < 0 || d > 9) return;
    for (int row = 0; row < 7; ++row)
    {
        unsigned char bits = MM_FONT_DIGIT[d][row];
        for (int col = 0; col < 5; ++col)
            if (bits & (0b10000 >> col))
                drawQuad(x + col * sc, y + row * sc, sc, sc, r, g, b, 1.f);
    }
}

void MainMenu::drawChar(char c, float x, float y, float sc,
    float r, float g, float b)
{
    if (c == ' ') return;
    if (c >= '0' && c <= '9') { drawDigit(c - '0', x, y, sc, r, g, b); return; }
    if (c >= 'a' && c <= 'z') c = char(c - 32);
    if (c >= 'A' && c <= 'Z')
    {
        int idx = c - 'A';
        for (int row = 0; row < 7; ++row)
        {
            unsigned char bits = MM_FONT_ALPHA[idx][row];
            for (int col = 0; col < 5; ++col)
                if (bits & (0b10000 >> col))
                    drawQuad(x + col * sc, y + row * sc, sc, sc, r, g, b, 1.f);
        }
    }
}

void MainMenu::drawText(const char* text, float x, float y, float sc,
    float r, float g, float b)
{
    float adv = (5.f + 1.f) * sc;
    for (int i = 0; text[i]; ++i)
        drawChar(text[i], x + i * adv, y, sc, r, g, b);
}

float MainMenu::textWidth(const char* text, float sc) const
{
    int len = 0;
    while (text[len]) ++len;
    if (!len) return 0.f;
    return (len * 5.f + (len - 1) * 1.f) * sc;
}

// ═══════════════════════════════════════════════════════════════════
//  Decoració: estrella
// ═══════════════════════════════════════════════════════════════════

void MainMenu::drawStar(float cx, float cy, float sz,
    float r, float g, float b, float a)
{
    float p = sz / 8.f;
    drawQuad(cx - p, cy - 4 * p, 2 * p, 8 * p, r, g, b, a);
    drawQuad(cx - 4 * p, cy - p, 8 * p, 2 * p, r, g, b, a);
    drawQuad(cx + 2 * p, cy - 3 * p, p, p, r, g, b, a);
    drawQuad(cx - 3 * p, cy - 3 * p, p, p, r, g, b, a);
    drawQuad(cx + 2 * p, cy + 2 * p, p, p, r, g, b, a);
    drawQuad(cx - 3 * p, cy + 2 * p, p, p, r, g, b, a);
    drawQuad(cx - p, cy - p, 2 * p, 2 * p, 1.f, 1.f, 0.95f, a);
}

// ═══════════════════════════════════════════════════════════════════
//  Panel RPG (borde dorat)
// ═══════════════════════════════════════════════════════════════════

void MainMenu::drawPanel(float x, float y, float w, float h)
{
    const float B = 1.f;
    const float B2 = 0.5f;
    drawQuad(x + B, y + B, w - 2 * B, h - 2 * B, MM_BTN_BG_R, MM_BTN_BG_G, MM_BTN_BG_B, 0.92f);
    drawQuad(x, y, w, B, MM_GOLD2_R, MM_GOLD2_G, MM_GOLD2_B, 1.f);
    drawQuad(x, y + h - B, w, B, MM_GOLD2_R, MM_GOLD2_G, MM_GOLD2_B, 1.f);
    drawQuad(x, y, B, h, MM_GOLD2_R, MM_GOLD2_G, MM_GOLD2_B, 1.f);
    drawQuad(x + w - B, y, B, h, MM_GOLD2_R, MM_GOLD2_G, MM_GOLD2_B, 1.f);
    drawQuad(x + B, y + B, w - 2 * B, B2, 0.1f, 0.08f, 0.05f, 0.7f);
    drawQuad(x + B, y + h - B - B2, w - 2 * B, B2, 0.1f, 0.08f, 0.05f, 0.7f);
}

// ═══════════════════════════════════════════════════════════════════
//  Botó de menú  (tot en coordenades lògiques)
// ═══════════════════════════════════════════════════════════════════

void MainMenu::drawButton(int /*index*/,
    float x, float y, float w, float h,
    const char* label, bool selected, float pulse)
{
    // Escala de text: 2px per píxel de font (cada caràcter = 10 px ample)
    const float sc = 2.f;

    if (selected)
    {
        float glow = 0.45f + 0.15f * sinf(pulse / 200.f);
        drawQuad(x - 1.f, y - 1.f, w + 2.f, h + 2.f,
            MM_ACCENT_R, MM_ACCENT_G, MM_ACCENT_B, glow * 0.35f);
        drawQuad(x, y, w, h, MM_BTN_SEL_R, MM_BTN_SEL_G, MM_BTN_SEL_B, 0.95f);

        float bri = 0.85f + 0.15f * sinf(pulse / 180.f);
        drawQuad(x, y, w, 1.f, MM_GOLD_R * bri, MM_GOLD_G * bri, MM_GOLD_B * bri, 1.f);
        drawQuad(x, y + h - 1, w, 1.f, MM_GOLD_R * bri, MM_GOLD_G * bri, MM_GOLD_B * bri, 1.f);
        drawQuad(x, y, 1.f, h, MM_GOLD_R * bri, MM_GOLD_G * bri, MM_GOLD_B * bri, 1.f);
        drawQuad(x + w - 1, y, 1.f, h, MM_GOLD_R * bri, MM_GOLD_G * bri, MM_GOLD_B * bri, 1.f);

        // Línia accent esquerra
        drawQuad(x + 2.f, y + 3.f, 1.5f, h - 6.f,
            MM_ACCENT_R, MM_ACCENT_G, MM_ACCENT_B, 0.9f);

        // Text centrat
        float tw = textWidth(label, sc);
        float tx = x + (w - tw) * 0.5f;
        float ty = y + (h - 7.f * sc) * 0.5f;
        drawText(label, tx + 0.5f, ty + 0.5f, sc, 0.f, 0.f, 0.f);
        drawText(label, tx, ty, sc, MM_GOLD_R, MM_GOLD_G, MM_GOLD_B);

        // Fletxa animada a l'esquerra del botó
        float arrowX = x + 5.f;
        float arrowCY = y + h * 0.5f;
        float ap = 2.f + 1.f * sinf(pulse / 160.f);
        // Triangle simple: 3 línies horitzontals decreixents
        drawQuad(arrowX, arrowCY - 2.f, ap + 2.f, 1.f, MM_ACCENT_R, MM_ACCENT_G, MM_ACCENT_B, 1.f);
        drawQuad(arrowX, arrowCY, ap + 2.f, 1.f, MM_ACCENT_R, MM_ACCENT_G, MM_ACCENT_B, 1.f);
        drawQuad(arrowX + 1.f, arrowCY - 4.f, ap, 1.f, MM_ACCENT_R, MM_ACCENT_G, MM_ACCENT_B, 1.f);
        drawQuad(arrowX + 1.f, arrowCY + 2.f, ap, 1.f, MM_ACCENT_R, MM_ACCENT_G, MM_ACCENT_B, 1.f);
        drawQuad(arrowX + 2.f, arrowCY - 5.f, ap - 1.f, 1.f, MM_ACCENT_R, MM_ACCENT_G, MM_ACCENT_B, 0.6f);
        drawQuad(arrowX + 2.f, arrowCY + 3.f, ap - 1.f, 1.f, MM_ACCENT_R, MM_ACCENT_G, MM_ACCENT_B, 0.6f);
    }
    else
    {
        drawQuad(x, y, w, h, MM_BTN_BG_R, MM_BTN_BG_G, MM_BTN_BG_B, 0.80f);
        drawQuad(x, y, w, 0.5f, MM_GOLD2_R, MM_GOLD2_G, MM_GOLD2_B, 0.4f);
        drawQuad(x, y + h, w, 0.5f, MM_GOLD2_R, MM_GOLD2_G, MM_GOLD2_B, 0.4f);
        drawQuad(x, y, 0.5f, h, MM_GOLD2_R, MM_GOLD2_G, MM_GOLD2_B, 0.4f);
        drawQuad(x + w, y, 0.5f, h, MM_GOLD2_R, MM_GOLD2_G, MM_GOLD2_B, 0.4f);

        float tw = textWidth(label, sc);
        float tx = x + (w - tw) * 0.5f;
        float ty = y + (h - 7.f * sc) * 0.5f;
        drawText(label, tx, ty, sc, MM_DIM_R, MM_DIM_G, MM_DIM_B);
    }
}

// ═══════════════════════════════════════════════════════════════════
//  Sprite del personatge
// ═══════════════════════════════════════════════════════════════════

void MainMenu::renderCharacterSprite()
{
    if (!spritesLoaded) return;

    // STAND_RIGHT: (0,0)-(16,32) en la spritesheet 256×256
    const float u0 = 0.f / 256.f, v0 = 0.f / 256.f;
    const float u1 = 16.f / 256.f, v1 = 32.f / 256.f;

    // Mida en espai lògic: ~32×64 px (igual que en joc, escala x1)
    const float charW = 32.f;
    const float charH = 64.f;
    const float charX = LW * 0.72f;
    const float charY = LH * 0.10f + 3.f * sinf(timeMs / 500.f);  // bob suau

    drawTexturedQuad(spritesheet,
        charX, charY, charW, charH,
        u0, v0, u1, v1,
        1.f, 1.f, 1.f, 1.f);
}

// ═══════════════════════════════════════════════════════════════════
//  render   —  tot en coordenades lògiques 0..512 x 0..288
// ═══════════════════════════════════════════════════════════════════

void MainMenu::render()
{
    if (!prog || !active) return;

    prog->use();
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    float alpha = std::min(1.f, fadeInMs / FADE_IN_TOTAL_MS);

    // ── Fons (dues bandes) ────────────────────────────────────────
    drawQuad(0, 0, LW, LH * 0.5f, MM_BG_TOP_R, MM_BG_TOP_G, MM_BG_TOP_B, alpha);
    drawQuad(0, LH * 0.5f, LW, LH * 0.5f, MM_BG_BOT_R, MM_BG_BOT_G, MM_BG_BOT_B, alpha);

    // ── Partícules ────────────────────────────────────────────────
    renderParticles();

    // ── Línia horitzontal decorativa ─────────────────────────────
    drawQuad(LW * 0.05f, LH * 0.285f,
        LW * 0.90f, 0.5f,
        MM_GOLD2_R, MM_GOLD2_G, MM_GOLD2_B, 0.5f * alpha);

    // ── Estrelles decoratives ─────────────────────────────────────
    float t = timeMs / 1000.f;
    drawStar(LW * 0.06f, LH * 0.14f,
        LH * 0.07f * (1.f + 0.08f * sinf(t * 1.3f)),
        MM_GOLD_R, MM_GOLD_G, MM_GOLD_B, alpha);
    drawStar(LW * 0.90f, LH * 0.07f,
        LH * 0.035f * (1.f + 0.12f * sinf(t * 2.1f + 1.f)),
        MM_ACCENT_R, MM_ACCENT_G, MM_ACCENT_B, 0.75f * alpha);
    drawStar(LW * 0.94f, LH * 0.20f,
        LH * 0.022f * (1.f + 0.15f * sinf(t * 1.7f + 2.f)),
        MM_GOLD_R, MM_GOLD_G, MM_GOLD_B, 0.55f * alpha);

    // ── Sprite personatge ─────────────────────────────────────────
    renderCharacterSprite();

    // ── Títol ─────────────────────────────────────────────────────
    {
        // Escala 4px/píxel → cada caràcter = 20px d'ample
        const float sc = 4.f;
        const char* title = "BUGS BUNNY";
        float tw = textWidth(title, sc);
        float tx = LW * 0.10f;
        float ty = LH * 0.06f;
        drawText(title, tx + 1.f, ty + 1.f, sc, 0.f, 0.f, 0.f);
        drawText(title, tx, ty, sc, MM_GOLD_R, MM_GOLD_G, MM_GOLD_B);

        // Subtítol  (escala 1.5px)
        const float ssc = 1.5f;
        const char* sub = "VIDEOJOCS";
        float sw = textWidth(sub, ssc);
        float sx = tx + (tw - sw) * 0.5f;
        float sy = ty + 7.f * sc + 3.f;
        drawText(sub, sx, sy, ssc, MM_ACCENT_R, MM_ACCENT_G, MM_ACCENT_B);
    }

    // ── Panel central amb botons ──────────────────────────────────
    //  Ocupa ~55% de l'amplada i ~55% de l'alçada, centrat a l'esquerra
    const float panelW = LW * 0.55f;
    const float panelH = LH * 0.56f;
    const float panelX = LW * 0.06f;
    const float panelY = LH * 0.32f;
    drawPanel(panelX, panelY, panelW, panelH);

    const float btnW = panelW - 12.f;
    const float btnH = LH * 0.12f;
    const float btnGap = (panelH - NUM_OPTIONS * btnH - 8.f) / float(NUM_OPTIONS + 1);
    const float btnX = panelX + 6.f;

    for (int i = 0; i < NUM_OPTIONS; ++i)
    {
        float btnY = panelY + 4.f + btnGap + i * (btnH + btnGap);
        drawButton(i, btnX, btnY, btnW, btnH,
            OPTION_LABELS[i],
            (i == selectedOption), buttonPulseMs);
    }

    // ── Prompt inferior ───────────────────────────────────────────
    {
        const float psc = 1.f;
        const char* prompt = "FLETXES I ENTER PER NAVEGAR";
        float pw = textWidth(prompt, psc);
        float px = (LW - pw) * 0.3f;
        float py = LH * 0.92f;
        float blink = 0.55f + 0.45f * sinf(timeMs / 400.f);
        drawText(prompt, px, py, psc,
            MM_DIM_R, MM_DIM_G, MM_DIM_B * 1.2f * blink);
    }

    // ── Fade-in sobre tot ─────────────────────────────────────────
    if (alpha < 1.f)
        drawQuad(0, 0, LW, LH, 0.f, 0.f, 0.f, 1.f - alpha);

    glDisable(GL_BLEND);
    glBindTexture(GL_TEXTURE_2D, 0);
}
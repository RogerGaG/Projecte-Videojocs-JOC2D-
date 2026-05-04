#include "HUD.h"
#include <glm/gtc/matrix_transform.hpp>
#include <cmath>
#include <algorithm>

// ═══════════════════════════════════════════════════════════════════
//  DESIGN: RPG retro — dark navy panel, gold border, 5x7 pixel font
//  Screen 512x288, tiles 64px (NES x2 scale), HUD 48px at bottom
// ═══════════════════════════════════════════════════════════════════

// ─── Palette macros ────────────────────────────────────────────────
#define C_PANEL_BG    0.05f, 0.06f, 0.14f
#define C_BORDER_OUT  0.85f, 0.72f, 0.25f
#define C_BORDER_IN   0.25f, 0.20f, 0.08f
#define C_DIVIDER     0.30f, 0.28f, 0.45f
#define C_HEART_ON    0.95f, 0.18f, 0.18f
#define C_HEART_OFF   0.28f, 0.10f, 0.10f
#define C_KEY         0.98f, 0.88f, 0.22f
#define C_NUM_KEY     0.98f, 0.88f, 0.22f
#define C_NUM_TOTAL   0.50f, 0.48f, 0.35f
#define C_BOMB_BODY   0.22f, 0.22f, 0.28f
#define C_BOMB_SHINE  0.55f, 0.55f, 0.65f
#define C_GUN         0.45f, 0.52f, 0.68f
#define C_NUM_BOMB    0.75f, 0.75f, 0.85f
#define C_NUM_GUN     0.60f, 0.72f, 0.95f
#define C_SPEED       0.25f, 0.72f, 1.00f
#define C_IMMORTAL    1.00f, 0.88f, 0.12f

// ─── Constructor / Destructor ──────────────────────────────────────

HUD::HUD()
    : vao(0), vbo(0), whiteTexture(0), prog(nullptr), screenW(512), screenH(288)
{
}

HUD::~HUD()
{
    if (vao)          glDeleteVertexArrays(1, &vao);
    if (vbo)          glDeleteBuffers(1, &vbo);
    if (whiteTexture) glDeleteTextures(1, &whiteTexture);
}

// ─── init ──────────────────────────────────────────────────────────

void HUD::updateProjection()
{
    hudProjection = glm::ortho(
        0.f, float(screenW),
        float(screenH), 0.f
    );
}

float HUD::getUIScale() const
{
    const float scaleW = float(screenW) / 512.f;
    const float scaleH = float(screenH) / 288.f;
    float scale = std::min(scaleW, scaleH);
    if (scale < 0.75f) scale = 0.75f;
    return scale;
}

float HUD::getHUDHeightPx() const
{
    return HUD_HEIGHT * getUIScale() * 0.58f;
}

void HUD::setScreenSize(int screenWidth, int screenHeight)
{
    screenW = screenWidth;
    screenH = screenHeight;
    updateProjection();
}

void HUD::init(ShaderProgram& shaderProgram, int screenWidth, int screenHeight)
{
    prog = &shaderProgram;
    screenW = screenWidth;
    screenH = screenHeight;

    updateProjection();

    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);

    GLuint progId = prog->getProgramId();
    GLint locPosition = glGetAttribLocation(progId, "position");
    GLint locTexCoord = glGetAttribLocation(progId, "texCoord");

    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, 24 * sizeof(float), nullptr, GL_DYNAMIC_DRAW);

    if (locPosition >= 0)
    {
        glEnableVertexAttribArray(locPosition);
        glVertexAttribPointer(locPosition, 2, GL_FLOAT, GL_FALSE,
            4 * sizeof(float), (void*)0);
    }
    if (locTexCoord >= 0)
    {
        glEnableVertexAttribArray(locTexCoord);
        glVertexAttribPointer(locTexCoord, 2, GL_FLOAT, GL_FALSE,
            4 * sizeof(float), (void*)(2 * sizeof(float)));
    }

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    // 1x1 white texture — makes shader pass color uniform through intact
    glGenTextures(1, &whiteTexture);
    glBindTexture(GL_TEXTURE_2D, whiteTexture);
    unsigned char white[4] = { 255, 255, 255, 255 };
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0,
        GL_RGBA, GL_UNSIGNED_BYTE, white);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glBindTexture(GL_TEXTURE_2D, 0);
}

// ─── drawQuad ──────────────────────────────────────────────────────

void HUD::drawQuad(float x, float y, float w, float h,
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

    prog->setUniformMatrix4f("projection", hudProjection);
    prog->setUniformMatrix4f("modelview", glm::mat4(1.f));
    prog->setUniform2f("texCoordDispl", 0.f, 0.f);
    prog->setUniform4f("color", r, g, b, a);

    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(verts), verts);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}

// ─── Panel (RPG 9-patch border) ────────────────────────────────────

void HUD::drawPanel(float x, float y, float w, float h)
{
    const float ui = getUIScale();
    const float B = std::max(1.f, std::round(2.f * ui));
    const float B2 = std::max(1.f, std::round(1.f * ui));

    // Fill
    drawQuad(x + B, y + B, w - 2 * B, h - 2 * B, C_PANEL_BG, 1.f);

    // Outer gold border
    drawQuad(x, y, w, B, C_BORDER_OUT, 1.f);
    drawQuad(x, y + h - B, w, B, C_BORDER_OUT, 1.f);
    drawQuad(x, y, B, h, C_BORDER_OUT, 1.f);
    drawQuad(x + w - B, y, B, h, C_BORDER_OUT, 1.f);

    // Inner dark shadow line
    drawQuad(x + B, y + B, w - 2 * B, B2, C_BORDER_IN, 1.f);
    drawQuad(x + B, y + h - B - B2, w - 2 * B, B2, C_BORDER_IN, 1.f);
    drawQuad(x + B, y + B, B2, h - 2 * B, C_BORDER_IN, 1.f);
    drawQuad(x + w - B - B2, y + B, B2, h - 2 * B, C_BORDER_IN, 1.f);

    // Corner jewel dots
    const float J = std::max(1.f, std::round(2.f * ui));
    drawQuad(x, y, J, J, C_BORDER_OUT, 1.f);
    drawQuad(x + w - J, y, J, J, C_BORDER_OUT, 1.f);
    drawQuad(x, y + h - J, J, J, C_BORDER_OUT, 1.f);
    drawQuad(x + w - J, y + h - J, J, J, C_BORDER_OUT, 1.f);
}

// ─── Divider ───────────────────────────────────────────────────────

void HUD::drawDivider(float x, float y, float h)
{
    drawQuad(x, y, 1.f, h, C_BORDER_IN, 1.f);
    drawQuad(x + 1.f, y, 1.f, h, C_DIVIDER, 0.7f);
    drawQuad(x + 2.f, y, 1.f, h, C_BORDER_OUT, 0.3f);
}

// ═══════════════════════════════════════════════════════════════════
//  5×7 PIXEL FONT — each row is 5 bits, MSB = leftmost pixel
// ═══════════════════════════════════════════════════════════════════

static const unsigned char FONT5x7[10][7] = {
    { 0b01110, 0b10001, 0b10011, 0b10101, 0b11001, 0b10001, 0b01110 }, // 0
    { 0b00100, 0b01100, 0b00100, 0b00100, 0b00100, 0b00100, 0b01110 }, // 1
    { 0b01110, 0b10001, 0b00001, 0b00110, 0b01000, 0b10000, 0b11111 }, // 2
    { 0b11110, 0b00001, 0b00001, 0b01110, 0b00001, 0b00001, 0b11110 }, // 3
    { 0b00010, 0b00110, 0b01010, 0b10010, 0b11111, 0b00010, 0b00010 }, // 4
    { 0b11111, 0b10000, 0b10000, 0b11110, 0b00001, 0b00001, 0b11110 }, // 5
    { 0b01110, 0b10000, 0b10000, 0b11110, 0b10001, 0b10001, 0b01110 }, // 6
    { 0b11111, 0b00001, 0b00010, 0b00100, 0b01000, 0b01000, 0b01000 }, // 7
    { 0b01110, 0b10001, 0b10001, 0b01110, 0b10001, 0b10001, 0b01110 }, // 8
    { 0b01110, 0b10001, 0b10001, 0b01111, 0b00001, 0b00001, 0b01110 }, // 9
};

void HUD::drawDigit(int digit, float x, float y, float scale,
    float r, float g, float b)
{
    if (digit < 0 || digit > 9) return;

    for (int row = 0; row < 7; ++row)
    {
        unsigned char bits = FONT5x7[digit][row];
        for (int col = 0; col < 5; ++col)
        {
            if (bits & (0b10000 >> col))
                drawQuad(x + col * scale, y + row * scale,
                    scale, scale, r, g, b, 1.f);
        }
    }
}

void HUD::drawNumber(int number, float x, float y, float scale,
    float r, float g, float b)
{
    if (number < 0) number = 0;

    int digits[3];
    int count = 0;

    if (number == 0) { digits[0] = 0; count = 1; }
    else
    {
        int n = number;
        while (n > 0 && count < 3) { digits[count++] = n % 10; n /= 10; }
        for (int i = 0; i < count / 2; ++i)
            std::swap(digits[i], digits[count - 1 - i]);
    }

    // Each glyph = 5px wide + 1px kerning gap
    float advance = (5.f + 1.f) * scale;
    for (int i = 0; i < count; ++i)
        drawDigit(digits[i], x + i * advance, y, scale, r, g, b);
}

// Helper: pixel width of a rendered number
static float numberWidth(int number, float scale)
{
    int d = (number == 0) ? 1 : 0;
    int n = number;
    while (n > 0) { ++d; n /= 10; }
    // d digits, each 5px wide + 1px gap, last digit no trailing gap
    return (d * 5.f + (d - 1) * 1.f) * scale;
}

// ═══════════════════════════════════════════════════════════════════
//  ICONS  (chunky pixel-art on ~20px grid)
// ═══════════════════════════════════════════════════════════════════

void HUD::drawHeart(float cx, float cy, float size,
    float r, float g, float b)
{
    float p = size / 7.f;       // píxel más grande → icono más grande
    float lx = cx - 2.5f * p;   // bloque 5p centrado en cx
    float ty = cy - 2.5f * p;   // bloque 5p centrado en cy (5 filas × p)

    // Fila 0: dos bumps simétricos
    drawQuad(lx, ty, 2 * p, p, r, g, b); // bump izq
    drawQuad(lx + 3 * p, ty, 2 * p, p, r, g, b); // bump der
    // Fila 1-2: cuerpo ancho
    drawQuad(lx, ty + p, 5 * p, p, r, g, b);
    drawQuad(lx, ty + 2 * p, 5 * p, p, r, g, b);
    // Fila 3: estrecha
    drawQuad(lx + p, ty + 3 * p, 3 * p, p, r, g, b);
    // Fila 4: punta
    drawQuad(lx + 2 * p, ty + 4 * p, p, p, r, g, b);
}

void HUD::drawKey(float cx, float cy, float size,
    float r, float g, float b)
{
    float p = size / 10.f;
    float lx = cx - size * 0.48f;
    float ty = cy - 2 * p;

    // Anillo 5×5p con hueco interior 3×3p
    // Lados horizontales — mismo grosor p
    drawQuad(lx, ty, 5 * p, p, r, g, b); // top
    drawQuad(lx, ty + 4 * p, 5 * p, p, r, g, b); // bottom
    // Lados verticales — sólo las filas interiores (evita esquinas dobles)
    drawQuad(lx, ty + p, p, 3 * p, r, g, b); // left
    drawQuad(lx + 4 * p, ty + p, p, 3 * p, r, g, b); // right

    // Caña horizontal
    float sx = lx + 5 * p;
    float sy = cy - p * 0.5f;
    drawQuad(sx, sy, 6 * p, p, r, g, b);
    // Dientes
    drawQuad(sx + 2 * p, sy + p, p, 2 * p, r, g, b);
    drawQuad(sx + 4 * p, sy + p, p, p, r, g, b);
}

void HUD::drawBomb(float cx, float cy, float size,
    float r, float g, float b)
{
    float p = size / 10.f;
    float bx = cx - 3 * p;
    float by = cy - 2 * p;

    // Round body
    drawQuad(bx + p, by, 4 * p, 6 * p, r, g, b);
    drawQuad(bx, by + p, 6 * p, 4 * p, r, g, b);
    // Shine
    drawQuad(bx + p, by + p, p, p, C_BOMB_SHINE, 1.f);
    // Fuse
    drawQuad(cx + 2 * p, cy - 3 * p, p, 2 * p, 0.55f, 0.35f, 0.10f, 1.f);
    drawQuad(cx + 3 * p, cy - 5 * p, p, 2 * p, 0.55f, 0.35f, 0.10f, 1.f);
    // Spark
    drawQuad(cx + 3 * p, cy - 6 * p, 2 * p, 2 * p, 1.f, 0.9f, 0.1f, 1.f);
}

void HUD::drawGun(float cx, float cy, float size,
    float r, float g, float b)
{
    float p = size / 10.f;
    float lx = cx - size * 0.45f;
    float ty = cy - size * 0.25f;

    drawQuad(lx, ty, 6 * p, 2 * p, r, g, b); // barrel
    drawQuad(lx + 4 * p, ty - p, 4 * p, 4 * p, r, g, b); // body
    drawQuad(lx + 5 * p, ty + 3 * p, 3 * p, 4 * p, r, g, b); // handle
    drawQuad(lx + 6 * p, ty + 4 * p, p, 2 * p, r, g, b); // trigger
}

void HUD::drawLightning(float cx, float cy, float size,
    float r, float g, float b)
{
    float p = size / 8.f;
    float lx = cx - 2 * p;
    float ty = cy - size * 0.45f;

    drawQuad(lx + 2 * p, ty, 3 * p, p, r, g, b); // top bar
    drawQuad(lx + p, ty + p, p, 3 * p, r, g, b); // upper stem
    drawQuad(lx, ty + 3 * p, 4 * p, p, r, g, b); // middle bar
    drawQuad(lx + 2 * p, ty + 4 * p, p, 3 * p, r, g, b); // lower stem
    drawQuad(lx, ty + 7 * p, 3 * p, p, r, g, b); // bottom bar
}

void HUD::drawStar(float cx, float cy, float size,
    float r, float g, float b)
{
    float p = size / 8.f;
    // Cross
    drawQuad(cx - p, cy - 4 * p, 2 * p, 8 * p, r, g, b);
    drawQuad(cx - 4 * p, cy - p, 8 * p, 2 * p, r, g, b);
    // Diagonal corner pixels
    drawQuad(cx + 2 * p, cy - 3 * p, p, p, r, g, b);
    drawQuad(cx - 3 * p, cy - 3 * p, p, p, r, g, b);
    drawQuad(cx + 2 * p, cy + 2 * p, p, p, r, g, b);
    drawQuad(cx - 3 * p, cy + 2 * p, p, p, r, g, b);
    // Bright center
    drawQuad(cx - p, cy - p, 2 * p, 2 * p, 1.f, 1.f, 0.9f, 1.f);
}

// ─── Segmented timer bar ───────────────────────────────────────────

void HUD::drawTimerBar(float x, float y, float w, float h,
    float ratio,
    float r, float g, float b)
{
    // Dark background
    drawQuad(x, y, w, h, 0.08f, 0.08f, 0.14f, 1.f);

    const int   pips = 8;
    const float gap = 1.f;
    float pipW = (w - gap * (pips + 1)) / float(pips);
    int filledPips = int(ratio * pips + 0.5f);
    if (filledPips > pips) filledPips = pips;

    for (int i = 0; i < pips; ++i)
    {
        float px = x + gap + i * (pipW + gap);
        bool  filled = (i < filledPips);
        float bright = filled ? (1.f - float(i) * 0.05f) : 0.12f;
        drawQuad(px, y + gap, pipW, h - 2 * gap,
            r * bright, g * bright, b * bright, 1.f);
    }

    // Gold border
    drawQuad(x, y, w, 1.f, C_BORDER_OUT, 0.8f);
    drawQuad(x, y + h - 1.f, w, 1.f, C_BORDER_OUT, 0.8f);
    drawQuad(x, y, 1.f, h, C_BORDER_OUT, 0.8f);
    drawQuad(x + w - 1.f, y, 1.f, h, C_BORDER_OUT, 0.8f);
}

// ═══════════════════════════════════════════════════════════════════
//  render
// ═══════════════════════════════════════════════════════════════════

void HUD::render(int lives, int keysCollected, int totalKeys,
    int bombs, int guns,
    int speedBoostTimerMs, int immortalTimerMs,
    bool immortalToggle)
{
    if (!prog) return;

    prog->use();
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, whiteTexture);

    // ── Panel ──────────────────────────────────────────────────────
    const float ui = getUIScale();
    const float hudH = getHUDHeightPx();
    const float barY = float(screenH) - hudH;
    drawPanel(0.f, barY, float(screenW), hudH);

    // ── Layout ─────────────────────────────────────────────────────
    const float cy = barY + hudH * 0.5f;
    const float iconSz = 20.f * ui;
    const float numSc = std::max(1.f, std::round(2.f * ui));
    const float numH = 7.f * numSc;
    const float numY = cy - numH * 0.5f;
    const float pad = 6.f * ui;
    const float iconGap = 5.f * ui;
    const float divH = std::max(8.f * ui, hudH - 6.f * ui);
    const float divY = barY + (hudH - divH) * 0.5f;

    float cursor = pad;

    // ── LIVES ──────────────────────────────────────────────────────
    for (int i = 0; i < 3; ++i)
    {
        float hcx = cursor + iconSz * 0.5f;
        if (i < lives)
            drawHeart(hcx, cy, iconSz, C_HEART_ON);
        else
            drawHeart(hcx, cy, iconSz, C_HEART_OFF);
        cursor += iconSz + 2.f * ui;
    }
    cursor += std::max(1.f, pad - 2.f * ui);
    drawDivider(cursor, divY, divH);
    cursor += std::max(2.f * ui, pad);

    // ── KEYS ───────────────────────────────────────────────────────
    drawKey(cursor + iconSz * 0.5f, cy, iconSz, C_KEY);
    cursor += iconSz + iconGap;

    drawNumber(keysCollected, cursor, numY, numSc, C_NUM_KEY);
    cursor += numberWidth(keysCollected, numSc) + 2.f * ui;

    // Pixel slash  /
    drawQuad(cursor + numSc, numY + 4 * numSc, numSc, numSc, C_DIVIDER, 1.f);
    drawQuad(cursor + numSc, numY + 3 * numSc, numSc, numSc, C_DIVIDER, 1.f);
    drawQuad(cursor, numY + 2 * numSc, numSc, numSc, C_DIVIDER, 1.f);
    drawQuad(cursor, numY + numSc, numSc, numSc, C_DIVIDER, 1.f);
    cursor += 3 * numSc + 2.f * ui;

    drawNumber(totalKeys, cursor, numY, numSc, C_NUM_TOTAL);
    cursor += numberWidth(totalKeys, numSc) + pad;

    drawDivider(cursor, divY, divH);
    cursor += std::max(2.f * ui, pad);

    // ── BOMBS ──────────────────────────────────────────────────────
    drawBomb(cursor + iconSz * 0.5f, cy, iconSz, C_BOMB_BODY);
    cursor += iconSz + iconGap;

    drawNumber(bombs, cursor, numY, numSc, C_NUM_BOMB);
    cursor += numberWidth(bombs, numSc) + pad;

    drawDivider(cursor, divY, divH);
    cursor += std::max(2.f * ui, pad);

    // ── GUNS ───────────────────────────────────────────────────────
    drawGun(cursor + iconSz * 0.5f, cy, iconSz, C_GUN);
    cursor += iconSz + iconGap;

    drawNumber(guns, cursor, numY, numSc, C_NUM_GUN);

    // ── POWERUP TIMERS (right-aligned) ─────────────────────────────
    const float barW = 44.f * ui;
    const float barH = 8.f * ui;
    const float timerSz = 16.f * ui;
    float rcursor = float(screenW) - pad;

    bool immortalActive = (immortalTimerMs > 0) || immortalToggle;
    if (immortalActive)
    {
        rcursor -= barW;
        float ratio = immortalToggle
            ? 1.f
            : float(immortalTimerMs) / float(HUD_IMMORTAL_DURATION_MS);
        drawTimerBar(rcursor, cy - barH * 0.5f, barW, barH, ratio, C_IMMORTAL);
        rcursor -= timerSz + 2.f * ui;
        drawStar(rcursor + timerSz * 0.5f, cy, timerSz, C_IMMORTAL);
        rcursor -= pad;
    }

    if (speedBoostTimerMs > 0)
    {
        rcursor -= barW;
        float ratio = float(speedBoostTimerMs) / float(HUD_SPEED_BOOST_DURATION_MS);
        drawTimerBar(rcursor, cy - barH * 0.5f, barW, barH, ratio, C_SPEED);
        rcursor -= timerSz + 2.f * ui;
        drawLightning(rcursor + timerSz * 0.5f, cy, timerSz, C_SPEED);
        rcursor -= pad;
    }

    glDisable(GL_BLEND);
    glBindTexture(GL_TEXTURE_2D, 0);
}

// ═══════════════════════════════════════════════════════════════════
//  5×7 FONT — letras A-Z (solo las que necesitamos)
// ═══════════════════════════════════════════════════════════════════

static const unsigned char FONT5x7_ALPHA[26][7] = {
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

void HUD::drawChar(char c, float x, float y, float scale,
    float r, float g, float b)
{
    // Espacio
    if (c == ' ') return;

    // Dígitos 0-9
    if (c >= '0' && c <= '9')
    {
        drawDigit(c - '0', x, y, scale, r, g, b);
        return;
    }

    // Letras A-Z (mayúsculas)
    if (c >= 'A' && c <= 'Z')
    {
        int idx = c - 'A';
        for (int row = 0; row < 7; ++row)
        {
            unsigned char bits = FONT5x7_ALPHA[idx][row];
            for (int col = 0; col < 5; ++col)
            {
                if (bits & (0b10000 >> col))
                    drawQuad(x + col * scale, y + row * scale,
                        scale, scale, r, g, b, 1.f);
            }
        }
    }
}

void HUD::drawText(const char* text, float x, float y, float scale,
    float r, float g, float b)
{
    float advance = (5.f + 1.f) * scale;  // 5px glyph + 1px kerning
    for (int i = 0; text[i] != '\0'; ++i)
        drawChar(text[i], x + i * advance, y, scale, r, g, b);
}

// ─── Helpers de layout ────────────────────────────────────────────

// Ancho en píxeles de una cadena con esta escala
static float textWidth(const char* text, float scale)
{
    int len = 0;
    while (text[len]) ++len;
    if (len == 0) return 0.f;
    return (len * 5.f + (len - 1) * 1.f) * scale;
}

// ═══════════════════════════════════════════════════════════════════
//  renderLevelTransition — overlay negro con "LEVEL X"
// ═══════════════════════════════════════════════════════════════════

void HUD::renderLevelTransition(int level, float alpha)
{
    if (!prog) return;

    prog->use();
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, whiteTexture);

    // Fondo negro semitransparente sobre toda la pantalla
    drawQuad(0.f, 0.f, float(screenW), float(screenH),
        0.f, 0.f, 0.f, alpha);

    if (alpha < 0.35f)
    {
        glDisable(GL_BLEND);
        glBindTexture(GL_TEXTURE_2D, 0);
        return;  // texto solo visible cuando el fade ya es oscuro
    }

    // Texto "LEVEL" centrado horizontalmente, ligeramente arriba del centro
    const float scale = std::max(2.f, std::round(4.f * getUIScale()));
    const char* labelText = "LEVEL";
    float labelW = textWidth(labelText, scale);
    float labelX = (screenW - labelW) * 0.5f;
    float labelY = screenH * 0.5f - 7.f * scale - 6.f;

    // Sombra (1px offset, negro)
    drawText(labelText, labelX + 1.f, labelY + 1.f, scale, 0.f, 0.f, 0.f);
    // Texto dorado
    drawText(labelText, labelX, labelY, scale, C_BORDER_OUT);

    // Número de nivel centrado debajo
    char numStr[4];
    numStr[0] = '0' + (level % 10);
    numStr[1] = '\0';
    if (level >= 10) { numStr[0] = '0' + (level / 10); numStr[1] = '0' + (level % 10); numStr[2] = '\0'; }

    float numW = textWidth(numStr, scale);
    float numX = (screenW - numW) * 0.5f;
    float numY = labelY + 7.f * scale + 8.f;

    drawText(numStr, numX + 1.f, numY + 1.f, scale, 0.f, 0.f, 0.f);
    drawText(numStr, numX, numY, scale, C_BORDER_OUT);

    glDisable(GL_BLEND);
    glBindTexture(GL_TEXTURE_2D, 0);
}

// ═══════════════════════════════════════════════════════════════════
//  renderGameOver — overlay con "GAME OVER" y prompt parpadeante
// ═══════════════════════════════════════════════════════════════════

void HUD::renderGameOver(bool showPrompt, int selectedOption)
{
    if (!prog) return;

    prog->use();
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, whiteTexture);

    // Fons negre opac
    drawQuad(0.f, 0.f, float(screenW), float(screenH),
        0.f, 0.f, 0.02f, 0.92f);

    // ── "GAME OVER" ────────────────────────────────────────────────
    const float bigScale = std::max(2.f, std::round(4.f * getUIScale()));
    const char* goText = "GAME OVER";
    float goW = textWidth(goText, bigScale);
    float goX = (screenW - goW) * 0.5f;
    float goY = screenH * 0.28f;

    drawText(goText, goX + 2.f, goY + 2.f, bigScale, 0.4f, 0.f, 0.f);
    drawText(goText, goX, goY, bigScale, 0.95f, 0.18f, 0.18f);

    if (!showPrompt)
    {
        glDisable(GL_BLEND);
        glBindTexture(GL_TEXTURE_2D, 0);
        return;
    }

    // ── Dues opcions ───────────────────────────────────────────────
    const float smScale = std::max(1.f, std::round(2.f * getUIScale()));
    const char* labels[2] = { "REINICIAR NIVELL 1", "MENU PRINCIPAL" };

    float optY = screenH * 0.50f;
    const float lineH = 7.f * smScale + 14.f;

    for (int i = 0; i < 2; ++i)
    {
        float lw = textWidth(labels[i], smScale);
        float lx = (screenW - lw) * 0.5f;
        float ly = optY + i * lineH;

        if (i == selectedOption)
        {
            // Fons destacat
            float padX = 8.f, padY = 4.f;
            drawQuad(lx - padX, ly - padY,
                lw + 2.f * padX, 7.f * smScale + 2.f * padY,
                0.12f, 0.10f, 0.22f, 0.85f);
            // Borde dorat
            drawQuad(lx - padX, ly - padY, lw + 2 * padX, 1.f, 0.85f, 0.72f, 0.25f, 1.f);
            drawQuad(lx - padX, ly + 7 * smScale + padY, lw + 2 * padX, 1.f, 0.85f, 0.72f, 0.25f, 1.f);
            drawQuad(lx - padX, ly - padY, 1.f, 7 * smScale + 2 * padY, 0.85f, 0.72f, 0.25f, 1.f);
            drawQuad(lx + lw + padX, ly - padY, 1.f, 7 * smScale + 2 * padY, 0.85f, 0.72f, 0.25f, 1.f);
            // Fletxa esquerra
            float arrowX = lx - padX - smScale * 5.f;
            float arrowY = ly + 7.f * smScale * 0.5f - smScale;
            drawText(">", arrowX, arrowY, smScale, 0.20f, 0.90f, 0.65f);
            // Text or
            drawText(labels[i], lx, ly, smScale, 0.98f, 0.82f, 0.22f);
        }
        else
        {
            // Text apagat
            drawText(labels[i], lx, ly, smScale, 0.45f, 0.43f, 0.55f);
        }
    }

    // Indicació controls (petita, discreta)
    const float tinyScale = std::max(1.f, std::round(1.f * getUIScale()));
    const char* hint = "FLETXES + ENTER";
    float hw = textWidth(hint, tinyScale);
    drawText(hint, (screenW - hw) * 0.5f, screenH * 0.72f,
        tinyScale, 0.30f, 0.28f, 0.40f);

    glDisable(GL_BLEND);
    glBindTexture(GL_TEXTURE_2D, 0);
}

void HUD::renderVictory()
{
    if (!prog) return;

    prog->use();
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, whiteTexture);

    // Fons negre semi-transparent
    drawQuad(0.f, 0.f, float(screenW), float(screenH),
        0.f, 0.02f, 0.f, 0.93f);

    // Franja horitzontal decorativa central (verd fosc)
    float stripeH = float(screenH) * 0.28f;
    float stripeY = (float(screenH) - stripeH) * 0.5f;
    drawQuad(0.f, stripeY, float(screenW), stripeH,
        0.04f, 0.18f, 0.06f, 0.60f);

    // Línies de borde de la franja (dorades)
    drawQuad(0.f, stripeY, float(screenW), 2.f, 0.85f, 0.72f, 0.25f, 1.f);
    drawQuad(0.f, stripeY + stripeH, float(screenW), 2.f, 0.85f, 0.72f, 0.25f, 1.f);

    // ── "YOU WIN" ──────────────────────────────────────────────────
    const float bigScale = std::max(2.f, std::round(4.f * getUIScale()));
    const char* winText = "YOU WIN";
    float winW = textWidth(winText, bigScale);
    float winX = (screenW - winW) * 0.5f;
    float winY = screenH * 0.5f - 7.f * bigScale - 6.f;

    // Ombra verda fosca
    drawText(winText, winX + 2.f, winY + 2.f, bigScale, 0.f, 0.25f, 0.f);
    // Text verd brillant
    drawText(winText, winX, winY, bigScale, 0.22f, 0.95f, 0.40f);

    // ── Subtítol ───────────────────────────────────────────────────
    const float subScale = std::max(1.f, std::round(2.f * getUIScale()));
    const char* subText = "CONGRATULATIONS";
    float subW = textWidth(subText, subScale);
    float subX = (screenW - subW) * 0.5f;
    float subY = winY + 7.f * bigScale + 10.f;
    drawText(subText, subX, subY, subScale, 0.85f, 0.72f, 0.25f);

    // ── Prompt (text fix, sense parpalleig) ────────────────────────
    const char* prompt = "PREM QUALSEVOL TECLA";
    const float smScale = std::max(1.f, std::round(1.f * getUIScale()));
    float pW = textWidth(prompt, smScale);
    float pX = (screenW - pW) * 0.5f;
    float pY = screenH * 0.72f;
    drawText(prompt, pX, pY, smScale, 0.40f, 0.38f, 0.50f);

    glDisable(GL_BLEND);
    glBindTexture(GL_TEXTURE_2D, 0);
}
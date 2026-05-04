#include "Instructions.h"
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cctype>

// ----------------------------------------------------------------------------
// Rutes de textures. Si el nom del tilesheet del teu projecte es diferent,
// canvia nomes aquest define.
// ----------------------------------------------------------------------------
#define INSTRUCTIONS_SPRITESHEET_PATH "images/BugsBunnySpritesheetComplete.png"
#define INSTRUCTIONS_TILESHEET_PATH   "images/BugsBunnyTileMap5.png"

// Resolucio fixa de treball
#define INS_SCREEN_W 1536
#define INS_SCREEN_H 896

// Colors
#define INS_BG_R 0.97f
#define INS_BG_G 0.87f
#define INS_BG_B 0.24f
#define INS_TEXT_R 0.16f
#define INS_TEXT_G 0.12f
#define INS_TEXT_B 0.02f
#define INS_LINE_R 0.24f
#define INS_LINE_G 0.16f
#define INS_LINE_B 0.03f
#define INS_KEY_BG_R 0.98f
#define INS_KEY_BG_G 0.96f
#define INS_KEY_BG_B 0.88f
#define INS_KEY_BORDER_R 0.34f
#define INS_KEY_BORDER_G 0.24f
#define INS_KEY_BORDER_B 0.05f

// Escales de text
#define INS_SECTION_SCALE 5.0f
#define INS_LABEL_SCALE   2.4f
#define INS_PROMPT_SCALE  2.2f
#define INS_KEY_TEXT_SCALE 2.0f

// Mides comuns
#define INS_KEY_W 60
#define INS_KEY_H 42
#define INS_ARROW_KEY_W 58
#define INS_ARROW_KEY_H 42
#define INS_ARROW_GAP 6
#define INS_SMALL_SPRITE 68
#define INS_TALL_SPRITE_W 48
#define INS_TALL_SPRITE_H 96
#define INS_DOOR_W 48
#define INS_DOOR_H 96
#define INS_TRANSPORT_SMALL 56
#define INS_TRANSPORT_BIG_W 144
#define INS_TRANSPORT_BIG_H 96
#define INS_STACK_W 56
#define INS_STACK_H 56
#define INS_LINE_H 3
#define INS_ICON_GAP 42
#define INS_KEY_GAP 26

// Coordenades absolutes (enteres, cantonada superior esquerra)
#define INS_TITLE_MOV_Y 10
#define INS_PHASE1_X 200
#define INS_PHASE1_Y 60
#define INS_PHASE2_X 200
#define INS_PHASE2_Y 135
#define INS_PHASE3_X 860
#define INS_PHASE3_Y 100
#define INS_LINE1_X 90
#define INS_LINE1_Y 200
#define INS_LINE1_W 1356

#define INS_TITLE_INT_Y 215
#define INS_PHASE5_X 50
#define INS_PHASE5_Y 300
#define INS_PHASE4_X 860
#define INS_PHASE4_Y 280
#define INS_PHASE6_X 120
#define INS_PHASE6_Y 370
#define INS_PHASE7_X 860
#define INS_PHASE7_Y 370
#define INS_LINE2_X 90
#define INS_LINE2_Y 420
#define INS_LINE2_W 1356

#define INS_TITLE_OPC_Y 435
#define INS_PHASE9_X 200
#define INS_PHASE9_Y 510
#define INS_PHASE8_X 860
#define INS_PHASE8_Y 510
#define INS_LINE3_X 90
#define INS_LINE3_Y 580
#define INS_LINE3_W 1356

#define INS_VLINE_X 768
#define INS_VLINE_W 3
#define INS_VLINE1_Y 60
#define INS_VLINE1_H 120
#define INS_VLINE2_Y 270
#define INS_VLINE2_H 120
#define INS_VLINE3_Y 500
#define INS_VLINE3_H 60
#define INS_VLINE4_Y 655
#define INS_VLINE4_H 80

#define INS_TITLE_TRU_Y 600
#define INS_PHASE10_X 200
#define INS_PHASE10_Y 655
#define INS_PHASE11_X 860
#define INS_PHASE11_Y 655
#define INS_PHASE12_Y 760

#define INS_PROMPT_Y 835

static const unsigned char FONT5x7_INS[10][7] = {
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

static const unsigned char FONT5x7_ALPHA_INS[26][7] = {
    { 0b01110, 0b10001, 0b10001, 0b11111, 0b10001, 0b10001, 0b10001 },
    { 0b11110, 0b10001, 0b10001, 0b11110, 0b10001, 0b10001, 0b11110 },
    { 0b01110, 0b10001, 0b10000, 0b10000, 0b10000, 0b10001, 0b01110 },
    { 0b11100, 0b10010, 0b10001, 0b10001, 0b10001, 0b10010, 0b11100 },
    { 0b11111, 0b10000, 0b10000, 0b11110, 0b10000, 0b10000, 0b11111 },
    { 0b11111, 0b10000, 0b10000, 0b11110, 0b10000, 0b10000, 0b10000 },
    { 0b01110, 0b10001, 0b10000, 0b10111, 0b10001, 0b10001, 0b01110 },
    { 0b10001, 0b10001, 0b10001, 0b11111, 0b10001, 0b10001, 0b10001 },
    { 0b01110, 0b00100, 0b00100, 0b00100, 0b00100, 0b00100, 0b01110 },
    { 0b00111, 0b00010, 0b00010, 0b00010, 0b00010, 0b10010, 0b01100 },
    { 0b10001, 0b10010, 0b10100, 0b11000, 0b10100, 0b10010, 0b10001 },
    { 0b10000, 0b10000, 0b10000, 0b10000, 0b10000, 0b10000, 0b11111 },
    { 0b10001, 0b11011, 0b10101, 0b10001, 0b10001, 0b10001, 0b10001 },
    { 0b10001, 0b11001, 0b10101, 0b10011, 0b10001, 0b10001, 0b10001 },
    { 0b01110, 0b10001, 0b10001, 0b10001, 0b10001, 0b10001, 0b01110 },
    { 0b11110, 0b10001, 0b10001, 0b11110, 0b10000, 0b10000, 0b10000 },
    { 0b01110, 0b10001, 0b10001, 0b10001, 0b10101, 0b10010, 0b01101 },
    { 0b11110, 0b10001, 0b10001, 0b11110, 0b10100, 0b10010, 0b10001 },
    { 0b01111, 0b10000, 0b10000, 0b01110, 0b00001, 0b00001, 0b11110 },
    { 0b11111, 0b00100, 0b00100, 0b00100, 0b00100, 0b00100, 0b00100 },
    { 0b10001, 0b10001, 0b10001, 0b10001, 0b10001, 0b10001, 0b01110 },
    { 0b10001, 0b10001, 0b10001, 0b10001, 0b10001, 0b01010, 0b00100 },
    { 0b10001, 0b10001, 0b10001, 0b10101, 0b10101, 0b11011, 0b10001 },
    { 0b10001, 0b10001, 0b01010, 0b00100, 0b01010, 0b10001, 0b10001 },
    { 0b10001, 0b10001, 0b01010, 0b00100, 0b00100, 0b00100, 0b00100 },
    { 0b11111, 0b00001, 0b00010, 0b00100, 0b01000, 0b10000, 0b11111 },
};

Instructions::Instructions()
    : vao(0), vbo(0), whiteTexture(0), prog(NULL), projection(1.f),
    screenW(INS_SCREEN_W), screenH(INS_SCREEN_H), spritesLoaded(false), tilesLoaded(false), active(false)
{
}

Instructions::~Instructions()
{
    if (vao) glDeleteVertexArrays(1, &vao);
    if (vbo) glDeleteBuffers(1, &vbo);
    if (whiteTexture) glDeleteTextures(1, &whiteTexture);
}

void Instructions::init(ShaderProgram& shaderProgram, int screenWidth, int screenHeight)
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
    glBufferData(GL_ARRAY_BUFFER, 24 * sizeof(float), NULL, GL_DYNAMIC_DRAW);

    if (locPosition >= 0)
    {
        glEnableVertexAttribArray(locPosition);
        glVertexAttribPointer(locPosition, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
    }
    if (locTexCoord >= 0)
    {
        glEnableVertexAttribArray(locTexCoord);
        glVertexAttribPointer(locTexCoord, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));
    }

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    glGenTextures(1, &whiteTexture);
    glBindTexture(GL_TEXTURE_2D, whiteTexture);
    unsigned char white[4] = { 255, 255, 255, 255 };
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, white);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glBindTexture(GL_TEXTURE_2D, 0);

    spritesLoaded = spritesheet.loadFromFile(INSTRUCTIONS_SPRITESHEET_PATH, TEXTURE_PIXEL_FORMAT_RGBA);
    if (spritesLoaded)
    {
        spritesheet.setMinFilter(GL_NEAREST);
        spritesheet.setMagFilter(GL_NEAREST);
        spritesheet.setWrapS(GL_CLAMP_TO_EDGE);
        spritesheet.setWrapT(GL_CLAMP_TO_EDGE);
    }

    tilesLoaded = tilesheet.loadFromFile(INSTRUCTIONS_TILESHEET_PATH, TEXTURE_PIXEL_FORMAT_RGBA);
    if (tilesLoaded)
    {
        tilesheet.setMinFilter(GL_NEAREST);
        tilesheet.setMagFilter(GL_NEAREST);
        tilesheet.setWrapS(GL_CLAMP_TO_EDGE);
        tilesheet.setWrapT(GL_CLAMP_TO_EDGE);
    }
}

void Instructions::setScreenSize(int screenWidth, int screenHeight)
{
    screenW = screenWidth;
    screenH = screenHeight;
    updateProjection();
}

void Instructions::show() { active = true; }
void Instructions::hide() { active = false; }
bool Instructions::isActive() const { return active; }

void Instructions::updateProjection()
{
    projection = glm::ortho(0.f, float(screenW), float(screenH), 0.f);
}

void Instructions::drawQuad(float x, float y, float w, float h, float r, float g, float b, float a)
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

void Instructions::drawTexturedQuad(Texture& texture,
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
    texture.use();

    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(verts), verts);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}

void Instructions::drawDigit(int digit, float x, float y, float scale, float r, float g, float b)
{
    if (digit < 0 || digit > 9) return;
    for (int row = 0; row < 7; ++row)
    {
        unsigned char bits = FONT5x7_INS[digit][row];
        for (int col = 0; col < 5; ++col)
            if (bits & (0b10000 >> col))
                drawQuad(x + col * scale, y + row * scale, scale, scale, r, g, b, 1.f);
    }
}

void Instructions::drawChar(char c, float x, float y, float scale, float r, float g, float b)
{
    if (c == ' ') return;

    if (c >= '0' && c <= '9')
    {
        drawDigit(c - '0', x, y, scale, r, g, b);
        return;
    }

    if (c >= 'a' && c <= 'z')
        c = char(std::toupper(static_cast<unsigned char>(c)));

    if (c >= 'A' && c <= 'Z')
    {
        int idx = c - 'A';
        for (int row = 0; row < 7; ++row)
        {
            unsigned char bits = FONT5x7_ALPHA_INS[idx][row];
            for (int col = 0; col < 5; ++col)
                if (bits & (0b10000 >> col))
                    drawQuad(x + col * scale, y + row * scale, scale, scale, r, g, b, 1.f);
        }
        return;
    }

    if (c == ':')
    {
        drawQuad(x + 2.f * scale, y + 2.f * scale, scale, scale, r, g, b, 1.f);
        drawQuad(x + 2.f * scale, y + 5.f * scale, scale, scale, r, g, b, 1.f);
        return;
    }

    if (c == '-')
    {
        drawQuad(x + scale, y + 3.f * scale, 3.f * scale, scale, r, g, b, 1.f);
        return;
    }

    if (c == '!')
    {
        drawQuad(x + 2.f * scale, y, scale, 5.f * scale, r, g, b, 1.f);
        drawQuad(x + 2.f * scale, y + 6.f * scale, scale, scale, r, g, b, 1.f);
        return;
    }
}

void Instructions::drawText(const char* text, float x, float y, float scale, float r, float g, float b)
{
    float advance = (5.f + 1.f) * scale;
    for (int i = 0; text[i] != '\0'; ++i)
        drawChar(text[i], x + i * advance, y, scale, r, g, b);
}

float Instructions::textWidth(const char* text, float scale) const
{
    int len = 0;
    while (text[len]) ++len;
    if (len == 0) return 0.f;
    return (len * 5.f + (len - 1) * 1.f) * scale;
}

void Instructions::drawKeycap(float x, float y, float w, float h, const char* label)
{
    drawQuad(x, y, w, h, INS_KEY_BORDER_R, INS_KEY_BORDER_G, INS_KEY_BORDER_B, 1.f);
    drawQuad(x + 2.f, y + 2.f, w - 4.f, h - 4.f, INS_KEY_BG_R, INS_KEY_BG_G, INS_KEY_BG_B, 1.f);
    drawQuad(x + 4.f, y + 4.f, w - 8.f, 5.f, 1.f, 1.f, 1.f, 0.30f);
    drawText(label,
        x + (w - textWidth(label, INS_KEY_TEXT_SCALE)) * 0.5f,
        y + (h - 7.f * INS_KEY_TEXT_SCALE) * 0.5f,
        INS_KEY_TEXT_SCALE,
        INS_TEXT_R, INS_TEXT_G, INS_TEXT_B);
}


void Instructions::drawArrowKey(float x, float y, float w, float h, char dir)
{
    drawKeycap(x, y, w, h, "");

    const float px = 4.f;
    const float cx = x + w * 0.5f;
    const float cy = y + h * 0.5f;
    const float c = INS_TEXT_R, d = INS_TEXT_G, e = INS_TEXT_B;

    if (dir == 'U')
    {
        drawQuad(cx - 3.f * px, cy - 2.f * px, 6.f * px, px, c, d, e);
        drawQuad(cx - 2.f * px, cy - 3.f * px, 4.f * px, px, c, d, e);
        drawQuad(cx - px, cy - 4.f * px, 2.f * px, px, c, d, e);
        drawQuad(cx - px, cy - 2.f * px, 2.f * px, 6.f * px, c, d, e);
    }
    else if (dir == 'D')
    {
        drawQuad(cx - px, cy - 4.f * px, 2.f * px, 5.f * px, c, d, e);
        drawQuad(cx - 3.f * px, cy + 1.f * px, 6.f * px, px, c, d, e);
        drawQuad(cx - 2.f * px, cy + 2.f * px, 4.f * px, px, c, d, e);
        drawQuad(cx - px, cy + 3.f * px, 2.f * px, px, c, d, e);
    }
    else if (dir == 'L')
    {
        drawQuad(cx - 2.f * px, cy - 3.f * px, px, 6.f * px, c, d, e);
        drawQuad(cx - 3.f * px, cy - 2.f * px, px, 4.f * px, c, d, e);
        drawQuad(cx - 4.f * px, cy - px, px, 2.f * px, c, d, e);
        drawQuad(cx - 2.f * px, cy - px, 6.f * px, 2.f * px, c, d, e);
    }
    else if (dir == 'R')
    {
        drawQuad(cx - 4.f * px, cy - px, 6.f * px, 2.f * px, c, d, e);
        drawQuad(cx + 2.f * px, cy - 3.f * px, px, 6.f * px, c, d, e);
        drawQuad(cx + 3.f * px, cy - 2.f * px, px, 4.f * px, c, d, e);
        drawQuad(cx + 4.f * px, cy - px, px, 2.f * px, c, d, e);
    }
}

void Instructions::drawArrowKeyCluster(float x, float y, float keyW, float keyH, bool up, bool down, bool left, bool right)
{
    if (up)    drawArrowKey(x + keyW + INS_ARROW_GAP, y, keyW, keyH, 'U');
    if (left)  drawArrowKey(x, y + keyH + INS_ARROW_GAP, keyW, keyH, 'L');
    if (down)  drawArrowKey(x + keyW + INS_ARROW_GAP, y + keyH + INS_ARROW_GAP, keyW, keyH, 'D');
    if (right) drawArrowKey(x + 2.f * (keyW + INS_ARROW_GAP), y + keyH + INS_ARROW_GAP, keyW, keyH, 'R');
}

void Instructions::drawInstructionLabel(float x, float y, const char* text)
{
    drawText(text, x, y, INS_LABEL_SCALE, INS_TEXT_R, INS_TEXT_G, INS_TEXT_B);
}

void Instructions::drawSpriteSheetRect(float x, float y, float w, float h, float x0, float y0, float x1, float y1)
{
    if (!spritesLoaded) return;
    drawTexturedQuad(spritesheet, x, y, w, h, x0 / 256.f, y0 / 256.f, x1 / 256.f, y1 / 256.f);
}

void Instructions::drawTileSheetRect(float x, float y, float w, float h, float x0, float y0, float x1, float y1)
{
    if (!tilesLoaded) return;
    drawTexturedQuad(tilesheet, x, y, w, h, x0 / 256.f, y0 / 256.f, x1 / 256.f, y1 / 256.f);
}

void Instructions::render()
{
    if (!prog || !active) return;

    prog->use();
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    drawQuad(0.f, 0.f, float(screenW), float(screenH), INS_BG_R, INS_BG_G, INS_BG_B, 1.f);

    const float titleMovX = (screenW - textWidth("MOVIMENT", INS_SECTION_SCALE)) * 0.5f;
    const float titleIntX = (screenW - textWidth("INTERACCIONS", INS_SECTION_SCALE)) * 0.5f;
    const float titleOpcX = (screenW - textWidth("OPCIONS", INS_SECTION_SCALE)) * 0.5f;
    const float titleTruX = (screenW - textWidth("TRUCS", INS_SECTION_SCALE)) * 0.5f;
    const float labelH = 7.f * INS_LABEL_SCALE;
    const float keyOffsetY = (labelH - INS_KEY_H) * 0.5f;
    const float arrowKeyOffsetY = (labelH - INS_ARROW_KEY_H) * 0.5f;
    const float smallOffsetY = (labelH - INS_SMALL_SPRITE) * 0.5f;
    const float tallOffsetY = (labelH - INS_TALL_SPRITE_H) * 0.5f;
    const float doorOffsetY = (labelH - INS_DOOR_H) * 0.5f;
    const float transportBigOffsetY = (labelH - INS_TRANSPORT_BIG_H) * 0.5f;
    const float transportSmallOffsetY = (labelH - INS_TRANSPORT_SMALL) * 0.5f;
    const float stackOffsetY = (labelH - INS_STACK_H) * 0.5f;

    drawText("MOVIMENT", titleMovX, INS_TITLE_MOV_Y, INS_SECTION_SCALE, INS_TEXT_R, INS_TEXT_G, INS_TEXT_B);
    drawQuad(INS_LINE1_X, INS_LINE1_Y, INS_LINE1_W, INS_LINE_H, INS_LINE_R, INS_LINE_G, INS_LINE_B, 0.95f);
    drawText("INTERACCIONS", titleIntX, INS_TITLE_INT_Y, INS_SECTION_SCALE, INS_TEXT_R, INS_TEXT_G, INS_TEXT_B);
    drawQuad(INS_LINE2_X, INS_LINE2_Y, INS_LINE2_W, INS_LINE_H, INS_LINE_R, INS_LINE_G, INS_LINE_B, 0.95f);
    drawText("OPCIONS", titleOpcX, INS_TITLE_OPC_Y, INS_SECTION_SCALE, INS_TEXT_R, INS_TEXT_G, INS_TEXT_B);
    drawQuad(INS_LINE3_X, INS_LINE3_Y, INS_LINE3_W, INS_LINE_H, INS_LINE_R, INS_LINE_G, INS_LINE_B, 0.95f);
    drawText("TRUCS", titleTruX, INS_TITLE_TRU_Y, INS_SECTION_SCALE, INS_TEXT_R, INS_TEXT_G, INS_TEXT_B);

    drawQuad(INS_VLINE_X, INS_VLINE1_Y, INS_VLINE_W, INS_VLINE1_H, INS_LINE_R, INS_LINE_G, INS_LINE_B, 0.95f);
    drawQuad(INS_VLINE_X, INS_VLINE2_Y, INS_VLINE_W, INS_VLINE2_H, INS_LINE_R, INS_LINE_G, INS_LINE_B, 0.95f);
    drawQuad(INS_VLINE_X, INS_VLINE3_Y, INS_VLINE_W, INS_VLINE3_H, INS_LINE_R, INS_LINE_G, INS_LINE_B, 0.95f);
    drawQuad(INS_VLINE_X, INS_VLINE4_Y, INS_VLINE_W, INS_VLINE4_H, INS_LINE_R, INS_LINE_G, INS_LINE_B, 0.95f);

    // 1 Moviment dreta (spritesheet)
    drawInstructionLabel(INS_PHASE1_X, INS_PHASE1_Y, "Moviment dreta");
    drawSpriteSheetRect(INS_PHASE1_X + 225, INS_PHASE1_Y + tallOffsetY, INS_TALL_SPRITE_W, INS_TALL_SPRITE_H, 32.f, 0.f, 48.f, 32.f);
    drawArrowKey(INS_PHASE1_X + 225 + INS_TALL_SPRITE_W + INS_KEY_GAP, INS_PHASE1_Y + arrowKeyOffsetY, INS_ARROW_KEY_W, INS_ARROW_KEY_H, 'R');

    // 2 Moviment esquerra (spritesheet)
    drawInstructionLabel(INS_PHASE2_X, INS_PHASE2_Y, "Moviment esquerra");
    drawSpriteSheetRect(INS_PHASE2_X + 270, INS_PHASE2_Y + tallOffsetY, INS_TALL_SPRITE_W, INS_TALL_SPRITE_H, 32.f, 32.f, 48.f, 64.f);
    drawArrowKey(INS_PHASE2_X + 270 + INS_TALL_SPRITE_W + INS_KEY_GAP, INS_PHASE2_Y + arrowKeyOffsetY, INS_ARROW_KEY_W, INS_ARROW_KEY_H, 'L');

    // 3 Moviment enredaderes (tilesheet)
    drawInstructionLabel(INS_PHASE3_X, INS_PHASE3_Y, "Moviment enredaderes");
    drawTileSheetRect(INS_PHASE3_X + 290 + INS_ICON_GAP, INS_PHASE3_Y + smallOffsetY, INS_SMALL_SPRITE, INS_SMALL_SPRITE, 32.f, 112.f, 48.f, 128.f);
    drawArrowKeyCluster(INS_PHASE3_X + 290 + INS_ICON_GAP + INS_SMALL_SPRITE + INS_KEY_GAP, INS_PHASE3_Y - 26, INS_ARROW_KEY_W, INS_ARROW_KEY_H, true, true, true, true);

    // 5 Utilitzar transport (tilesheet)
    drawInstructionLabel(INS_PHASE5_X, INS_PHASE5_Y, "Utilitzar transport");
    drawTileSheetRect(INS_PHASE5_X + 330, INS_PHASE5_Y + transportSmallOffsetY, INS_TRANSPORT_SMALL, INS_TRANSPORT_SMALL, 112.f, 128.f, 128.f, 144.f);
    drawTileSheetRect(INS_PHASE5_X + 330 + INS_TRANSPORT_SMALL + 16.f, INS_PHASE5_Y + transportBigOffsetY, INS_TRANSPORT_BIG_W, INS_TRANSPORT_BIG_H, 144.f, 144.f, 192.f, 176.f);
    drawTileSheetRect(INS_PHASE5_X + 330 + INS_TRANSPORT_SMALL + 16.f + INS_TRANSPORT_BIG_W + 16.f, INS_PHASE5_Y + stackOffsetY - 12.f, INS_STACK_W, INS_STACK_H, 144.f, 80.f, 160.f, 96.f);
    drawTileSheetRect(INS_PHASE5_X + 330 + INS_TRANSPORT_SMALL + 16.f + INS_TRANSPORT_BIG_W + 16.f, INS_PHASE5_Y + stackOffsetY + 44.f, INS_STACK_W, INS_STACK_H, 160.f, 48.f, 176.f, 64.f);
    drawArrowKey(INS_PHASE5_X + 330 + INS_TRANSPORT_SMALL + 16.f + INS_TRANSPORT_BIG_W + 16.f + INS_STACK_W + INS_KEY_GAP, INS_PHASE5_Y + arrowKeyOffsetY, INS_ARROW_KEY_W, INS_ARROW_KEY_H, 'D');

    // 4 Entrar a porta (tilesheet)
    drawInstructionLabel(INS_PHASE4_X, INS_PHASE4_Y, "Entrar a porta");
    drawTileSheetRect(INS_PHASE4_X + 210 + INS_ICON_GAP, INS_PHASE4_Y + doorOffsetY, INS_DOOR_W, INS_DOOR_H, 64.f, 176.f, 80.f, 208.f);
    drawArrowKey(INS_PHASE4_X + 210 + INS_ICON_GAP + INS_DOOR_W + INS_KEY_GAP, INS_PHASE4_Y + arrowKeyOffsetY, INS_ARROW_KEY_W, INS_ARROW_KEY_H, 'U');

    // 6 Disparar (spritesheet)
    drawInstructionLabel(INS_PHASE6_X, INS_PHASE6_Y, "Disparar");
    drawSpriteSheetRect(INS_PHASE6_X + 130 + INS_ICON_GAP, INS_PHASE6_Y + smallOffsetY, INS_SMALL_SPRITE, INS_SMALL_SPRITE, 128.f, 80.f, 144.f, 96.f);
    drawKeycap(INS_PHASE6_X + 130 + INS_ICON_GAP + INS_SMALL_SPRITE + INS_KEY_GAP, INS_PHASE6_Y + keyOffsetY, INS_KEY_W, INS_KEY_H, "M");

    // 7 Tirar bomba (spritesheet)
    drawInstructionLabel(INS_PHASE7_X, INS_PHASE7_Y, "Tirar bomba");
    drawSpriteSheetRect(INS_PHASE7_X + 170 + INS_ICON_GAP, INS_PHASE7_Y + smallOffsetY, INS_SMALL_SPRITE, INS_SMALL_SPRITE, 176.f, 80.f, 192.f, 96.f);
    drawKeycap(INS_PHASE7_X + 170 + INS_ICON_GAP + INS_SMALL_SPRITE + INS_KEY_GAP, INS_PHASE7_Y + keyOffsetY, INS_KEY_W, INS_KEY_H, "N");

    // 9 Obrir instruccions (tecla V)
    drawInstructionLabel(INS_PHASE9_X, INS_PHASE9_Y, "Obrir instruccions");
    drawKeycap(INS_PHASE9_X + 250 + INS_ICON_GAP, INS_PHASE9_Y + keyOffsetY, INS_KEY_W, INS_KEY_H, "V");

    // 8 Obrir credits
    drawInstructionLabel(INS_PHASE8_X, INS_PHASE8_Y, "Obrir credits");
    drawKeycap(INS_PHASE8_X + 180 + INS_ICON_GAP, INS_PHASE8_Y + keyOffsetY, INS_KEY_W, INS_KEY_H, "C");

    // 10 God mode
    drawInstructionLabel(INS_PHASE10_X, INS_PHASE10_Y, "Entrar god mode");
    drawSpriteSheetRect(INS_PHASE10_X + 210 + INS_ICON_GAP, INS_PHASE10_Y + smallOffsetY, INS_SMALL_SPRITE, INS_SMALL_SPRITE, 192.f, 80.f, 208.f, 96.f);
    drawKeycap(INS_PHASE10_X + 210 + INS_ICON_GAP + INS_SMALL_SPRITE + INS_KEY_GAP, INS_PHASE10_Y + keyOffsetY, INS_KEY_W, INS_KEY_H, "G");

    // 11 Plenar claus
    drawInstructionLabel(INS_PHASE11_X, INS_PHASE11_Y, "Plenar claus");
    drawSpriteSheetRect(INS_PHASE11_X + 165 + INS_ICON_GAP, INS_PHASE11_Y + smallOffsetY, INS_SMALL_SPRITE, INS_SMALL_SPRITE, 64.f, 80.f, 80.f, 96.f);
    drawKeycap(INS_PHASE11_X + 165 + INS_ICON_GAP + INS_SMALL_SPRITE + INS_KEY_GAP, INS_PHASE11_Y + keyOffsetY, INS_KEY_W, INS_KEY_H, "K");

    // 12 Canviar nivell 1-5 centrat
    const char* phase12 = "Canviar nivell";
    const float keysTotalW = 5.f * INS_KEY_W + 4.f * 10.f;
    const float phase12LabelW = textWidth(phase12, INS_LABEL_SCALE);
    const float p12x = (screenW - (phase12LabelW + 22.f + keysTotalW)) * 0.5f;
    drawInstructionLabel(p12x, INS_PHASE12_Y, phase12);
    float keysX = p12x + phase12LabelW + 22.f;
    drawKeycap(keysX + 0.f * (INS_KEY_W + 10.f), INS_PHASE12_Y + keyOffsetY, INS_KEY_W, INS_KEY_H, "1");
    drawKeycap(keysX + 1.f * (INS_KEY_W + 10.f), INS_PHASE12_Y + keyOffsetY, INS_KEY_W, INS_KEY_H, "2");
    drawKeycap(keysX + 2.f * (INS_KEY_W + 10.f), INS_PHASE12_Y + keyOffsetY, INS_KEY_W, INS_KEY_H, "3");
    drawKeycap(keysX + 3.f * (INS_KEY_W + 10.f), INS_PHASE12_Y + keyOffsetY, INS_KEY_W, INS_KEY_H, "4");
    drawKeycap(keysX + 4.f * (INS_KEY_W + 10.f), INS_PHASE12_Y + keyOffsetY, INS_KEY_W, INS_KEY_H, "5");

    // Prompt
    const char* prompt = "Premi qualsevol tecla per sortir!";
    drawText(prompt, (screenW - textWidth(prompt, INS_PROMPT_SCALE)) * 0.5f, INS_PROMPT_Y,
        INS_PROMPT_SCALE, 0.22f, 0.10f, 0.02f);

    glDisable(GL_BLEND);
    glBindTexture(GL_TEXTURE_2D, 0);
}
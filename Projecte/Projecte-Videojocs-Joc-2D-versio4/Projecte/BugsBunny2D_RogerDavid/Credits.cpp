#include "Credits.h"
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cctype>

static const unsigned char FONT5x7_CREDITS[10][7] = {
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

static const unsigned char FONT5x7_ALPHA_CREDITS[26][7] = {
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

Credits::Credits()
    : vao(0), vbo(0), whiteTexture(0), prog(NULL), projection(1.f), screenW(1536), screenH(896), spritesLoaded(false), active(false)
{
}

Credits::~Credits()
{
    if (vao) glDeleteVertexArrays(1, &vao);
    if (vbo) glDeleteBuffers(1, &vbo);
    if (whiteTexture) glDeleteTextures(1, &whiteTexture);
}

void Credits::init(ShaderProgram& shaderProgram, int screenWidth, int screenHeight)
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

    spritesLoaded = spritesheet.loadFromFile("images/BugsBunnySpritesheetComplete.png", TEXTURE_PIXEL_FORMAT_RGBA);
    if (spritesLoaded)
    {
        spritesheet.setMinFilter(GL_NEAREST);
        spritesheet.setMagFilter(GL_NEAREST);
        spritesheet.setWrapS(GL_CLAMP_TO_EDGE);
        spritesheet.setWrapT(GL_CLAMP_TO_EDGE);
    }
}

void Credits::setScreenSize(int screenWidth, int screenHeight)
{
    screenW = screenWidth;
    screenH = screenHeight;
    updateProjection();
}

void Credits::show() { active = true; }
void Credits::hide() { active = false; }
bool Credits::isActive() const { return active; }

void Credits::updateProjection()
{
    projection = glm::ortho(0.f, float(screenW), float(screenH), 0.f);
}

void Credits::drawQuad(float x, float y, float w, float h, float r, float g, float b, float a)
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

void Credits::drawTexturedQuad(Texture& texture,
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

void Credits::drawDigit(int digit, float x, float y, float scale, float r, float g, float b)
{
    if (digit < 0 || digit > 9) return;
    for (int row = 0; row < 7; ++row)
    {
        unsigned char bits = FONT5x7_CREDITS[digit][row];
        for (int col = 0; col < 5; ++col)
            if (bits & (0b10000 >> col))
                drawQuad(x + col * scale, y + row * scale, scale, scale, r, g, b, 1.f);
    }
}

void Credits::drawChar(char c, float x, float y, float scale, float r, float g, float b)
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
            unsigned char bits = FONT5x7_ALPHA_CREDITS[idx][row];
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

    if (c == '!')
    {
        drawQuad(x + 2.f * scale, y, scale, 5.f * scale, r, g, b, 1.f);
        drawQuad(x + 2.f * scale, y + 6.f * scale, scale, scale, r, g, b, 1.f);
        return;
    }
}

void Credits::drawText(const char* text, float x, float y, float scale, float r, float g, float b)
{
    float advance = (5.f + 1.f) * scale;
    for (int i = 0; text[i] != '\0'; ++i)
        drawChar(text[i], x + i * advance, y, scale, r, g, b);
}

float Credits::textWidth(const char* text, float scale) const
{
    int len = 0;
    while (text[len]) ++len;
    if (len == 0) return 0.f;
    return (len * 5.f + (len - 1) * 1.f) * scale;
}

void Credits::render()
{
    if (!prog || !active) return;

    prog->use();
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, whiteTexture);

    drawQuad(0.f, 0.f, float(screenW), float(screenH), 0.66f, 0.86f, 1.0f, 1.f);

    const float titleScale = 7.f;
    const float promptScale = 4.f;
    const float darkR = 0.04f, darkG = 0.18f, darkB = 0.42f;

    const char* line1 = "Programadors:";
    const char* line2 = "Roger Gargallo";
    const char* line3 = "David Sanz";
    const char* prompt = "Premi qualsevol tecla per sortir dels credits!";

    const float textStartY = 92.f;
    const float lineStep = 72.f;

    drawText(line1, (screenW - textWidth(line1, titleScale)) * 0.5f, textStartY, titleScale, darkR, darkG, darkB);
    drawText(line2, (screenW - textWidth(line2, titleScale)) * 0.5f, textStartY + lineStep, titleScale, darkR, darkG, darkB);
    drawText(line3, (screenW - textWidth(line3, titleScale)) * 0.5f, textStartY + 2.f * lineStep, titleScale, darkR, darkG, darkB);

    const float spriteH = 256.f;
    const float spriteW = spriteH * (16.f / 32.f);
    const float centerGap = 200.f;
    const float centerY = 560.f;
    const float leftCenterX = screenW * 0.5f - centerGap * 0.5f;
    const float rightCenterX = screenW * 0.5f + centerGap * 0.5f;
    const float topY = centerY - spriteH * 0.5f;

    if (spritesLoaded)
    {
        drawTexturedQuad(spritesheet,
            leftCenterX - spriteW * 0.5f, topY, spriteW, spriteH,
            32.f / 256.f, 96.f / 256.f, 48.f / 256.f, 128.f / 256.f);

        drawTexturedQuad(spritesheet,
            rightCenterX - spriteW * 0.5f, topY, spriteW, spriteH,
            32.f / 256.f, 0.f / 256.f, 48.f / 256.f, 32.f / 256.f);
    }

    const float promptY = 780.f; // posicio fixa segura dins de 1536x896
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, whiteTexture);
    drawText(prompt,
        (screenW - textWidth(prompt, promptScale)) * 0.5f,
        promptY,
        promptScale,
        0.02f, 0.14f, 0.38f);

    glDisable(GL_BLEND);
    glBindTexture(GL_TEXTURE_2D, 0);
}

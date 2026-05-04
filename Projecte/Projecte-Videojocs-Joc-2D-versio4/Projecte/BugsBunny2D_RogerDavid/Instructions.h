#ifndef _INSTRUCTIONS_INCLUDE
#define _INSTRUCTIONS_INCLUDE

#include <GL/glew.h>
#include <glm/glm.hpp>
#include "ShaderProgram.h"
#include "Texture.h"

class Instructions
{
public:
    Instructions();
    ~Instructions();

    void init(ShaderProgram& shaderProgram, int screenWidth, int screenHeight);
    void setScreenSize(int screenWidth, int screenHeight);

    void show();
    void hide();
    bool isActive() const;

    void render();

private:
    void updateProjection();
    void drawQuad(float x, float y, float w, float h,
        float r, float g, float b, float a = 1.f);
    void drawTexturedQuad(Texture& texture,
        float x, float y, float w, float h,
        float u0, float v0, float u1, float v1,
        float r = 1.f, float g = 1.f, float b = 1.f, float a = 1.f);

    void drawDigit(int digit, float x, float y, float scale,
        float r, float g, float b);
    void drawChar(char c, float x, float y, float scale,
        float r, float g, float b);
    void drawText(const char* text, float x, float y, float scale,
        float r, float g, float b);
    float textWidth(const char* text, float scale) const;

    void drawKeycap(float x, float y, float w, float h, const char* label);
    void drawArrowKey(float x, float y, float w, float h, char dir);
    void drawArrowKeyCluster(float x, float y, float keyW, float keyH, bool up, bool down, bool left, bool right);
    void drawInstructionLabel(float x, float y, const char* text);

    void drawSpriteSheetRect(float x, float y, float w, float h, float x0, float y0, float x1, float y1);
    void drawTileSheetRect(float x, float y, float w, float h, float x0, float y0, float x1, float y1);

private:
    GLuint vao, vbo, whiteTexture;
    ShaderProgram* prog;
    glm::mat4 projection;
    int screenW, screenH;

    Texture spritesheet;
    Texture tilesheet;
    bool spritesLoaded;
    bool tilesLoaded;
    bool active;
};

#endif


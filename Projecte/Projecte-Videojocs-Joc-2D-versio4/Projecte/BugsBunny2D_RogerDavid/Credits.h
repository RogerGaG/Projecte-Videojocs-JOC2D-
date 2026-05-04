#ifndef _CREDITS_INCLUDE
#define _CREDITS_INCLUDE

#include <GL/glew.h>
#include <glm/glm.hpp>
#include "ShaderProgram.h"
#include "Texture.h"

class Credits
{
public:
    Credits();
    ~Credits();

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

private:
    GLuint vao, vbo, whiteTexture;
    ShaderProgram* prog;
    glm::mat4 projection;
    int screenW, screenH;

    Texture spritesheet;
    bool spritesLoaded;
    bool active;
};

#endif

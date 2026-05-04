#ifndef _HUD_INCLUDE
#define _HUD_INCLUDE

#include <GL/glew.h>
#include <glm/glm.hpp>
#include "ShaderProgram.h"

#define HUD_HEIGHT 48
#define HUD_SPEED_BOOST_DURATION_MS  10000
#define HUD_IMMORTAL_DURATION_MS      5000

class HUD
{
public:
    HUD();
    ~HUD();

    void init(ShaderProgram& shaderProgram, int screenWidth, int screenHeight);
    void setScreenSize(int screenWidth, int screenHeight);

    void render(int lives, int keysCollected, int totalKeys,
        int bombs, int guns,
        int speedBoostTimerMs, int immortalTimerMs,
        bool immortalToggle);

    void renderLevelTransition(int level, float alpha);   // alpha 0→1→1→0
    void renderGameOver(bool showPrompt, int selectedOption);

    void renderVictory();

private:
    void updateProjection();
    float getUIScale() const;
    float getHUDHeightPx() const;

    void drawQuad(float x, float y, float w, float h,
        float r, float g, float b, float a = 1.f);

    void drawPanel(float x, float y, float w, float h);
    void drawDivider(float x, float y, float h);

    // 5x7 pixel-font digits
    void drawDigit(int digit, float x, float y, float scale,
        float r, float g, float b);
    void drawNumber(int number, float x, float y, float scale,
        float r, float g, float b);

    // Icons
    void drawHeart(float cx, float cy, float size, float r, float g, float b);
    void drawKey(float cx, float cy, float size, float r, float g, float b);
    void drawBomb(float cx, float cy, float size, float r, float g, float b);
    void drawGun(float cx, float cy, float size, float r, float g, float b);
    void drawLightning(float cx, float cy, float size, float r, float g, float b);
    void drawStar(float cx, float cy, float size, float r, float g, float b);

    void drawTimerBar(float x, float y, float w, float h, float ratio,
        float r, float g, float b);

    // Después de drawNumber():
    void drawChar(char c, float x, float y, float scale, float r, float g, float b);
    void drawText(const char* text, float x, float y, float scale, float r, float g, float b);

    GLuint vao, vbo, whiteTexture;
    ShaderProgram* prog;
    glm::mat4 hudProjection;
    int screenW, screenH;
};

#endif // _HUD_INCLUDE
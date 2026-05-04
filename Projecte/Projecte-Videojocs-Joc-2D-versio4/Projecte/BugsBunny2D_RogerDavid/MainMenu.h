#ifndef _MAINMENU_INCLUDE
#define _MAINMENU_INCLUDE

#include <GL/glew.h>
#include <glm/glm.hpp>
#include "ShaderProgram.h"
#include "Texture.h"

// ═══════════════════════════════════════════════════════════════════
//  MainMenu
//  Pantalla de títol amb 3 opcions: Jugar, Instruccions, Crèdits
//  Navegació: fletxes amunt/avall + Enter/Espai  o  clic de ratolí
// ═══════════════════════════════════════════════════════════════════

class MainMenu
{
public:
    enum class Option { None = -1, Play = 0, Instructions = 1, Credits = 2 };

    MainMenu();
    ~MainMenu();

    void   init(ShaderProgram& shaderProgram, int screenWidth, int screenHeight);
    void   setScreenSize(int screenWidth, int screenHeight);

    // Retorna Option::None mentre no s'ha triat res.
    // Un cop retorna Play / Instructions / Credits, cal cridar reset()
    // si es vol tornar al menú (p. ex. en tornar dels crèdits).
    Option update(int deltaTime);
    void   render();

    void   show();
    void   hide();
    bool   isActive() const;
    void   reset();   // torna a l'opció 0 sense canviar l'estat actiu

private:
    // ── Dibuix primitiu ──────────────────────────────────────────
    void updateProjection();
    void drawQuad(float x, float y, float w, float h,
        float r, float g, float b, float a = 1.f);
    void drawTexturedQuad(Texture& tex,
        float x, float y, float w, float h,
        float u0, float v0, float u1, float v1,
        float r = 1.f, float g = 1.f,
        float b = 1.f, float a = 1.f);

    // ── Font 5×7 ─────────────────────────────────────────────────
    void  drawDigit(int digit, float x, float y, float scale,
        float r, float g, float b);
    void  drawChar(char c, float x, float y, float scale,
        float r, float g, float b);
    void  drawText(const char* text, float x, float y, float scale,
        float r, float g, float b);
    float textWidth(const char* text, float scale) const;

    // ── Decoració ────────────────────────────────────────────────
    void drawStar(float cx, float cy, float size,
        float r, float g, float b, float a = 1.f);
    void drawPanel(float x, float y, float w, float h);
    void drawButton(int index,
        float x, float y, float w, float h,
        const char* label, bool selected, float pulse);

    // ── Partícules de fons ───────────────────────────────────────
    struct Particle { float x, y, speed, size, phase; };
    static const int NUM_PARTICLES = 28;
    Particle particles[NUM_PARTICLES];
    void initParticles();
    void updateParticles(float dtSec);
    void renderParticles();

    // ── Sprite del personatge ────────────────────────────────────
    void renderCharacterSprite();

private:
    GLuint vao, vbo, whiteTexture;
    ShaderProgram* prog;
    glm::mat4      projection;
    int screenW, screenH;

    Texture spritesheet;
    bool    spritesLoaded;

    bool active;

    // ── Estat de navegació ───────────────────────────────────────
    int    selectedOption;   // 0=Jugar  1=Instruccions  2=Crèdits
    Option chosenOption;     // ::None fins que l'usuari confirma

    // Anti-rebote de teclat
    bool upWasPressed;
    bool downWasPressed;
    bool confirmWasPressed;

    // Temporitzadors
    float timeMs;        // temps total acumulat (per animacions)
    float buttonPulseMs; // pols de l'opció seleccionada

    // ── Fade d'entrada ───────────────────────────────────────────
    float fadeInMs;
    static constexpr float FADE_IN_TOTAL_MS = 700.f;

    // ── Constants de layout ──────────────────────────────────────
    static const int NUM_OPTIONS = 3;
    static const char* OPTION_LABELS[NUM_OPTIONS];
};

#endif // _MAINMENU_INCLUDE

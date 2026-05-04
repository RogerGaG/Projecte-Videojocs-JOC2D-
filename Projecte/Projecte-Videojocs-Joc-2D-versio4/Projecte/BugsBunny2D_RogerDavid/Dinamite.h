#ifndef _DINAMITE_INCLUDE
#define _DINAMITE_INCLUDE

#include <glm/glm.hpp>
#include "Sprite.h"
#include "TileMap.h"
#include "ShaderProgram.h"

class Dinamite
{
public:
	Dinamite();
	~Dinamite();

	void init(const glm::ivec2& tileMapPos, ShaderProgram& shaderProgram, const glm::vec2& spriteSheetPos);
	void update(int deltaTime);
	void render();

	void setPosition(const glm::vec2& pos);
	void setTileMap(TileMap* tileMap);

	glm::ivec2 getPosition() const;
	glm::ivec2 getSize() const;

	bool collisionWithPlayer(const glm::ivec2& playerPos, const glm::ivec2& playerSize) const;
	bool shouldBePushedByPlayer(const glm::ivec2& playerPos, const glm::ivec2& playerSize, int playerDx) const;
	bool collisionWithRect(const glm::ivec2& rectPos, const glm::ivec2& rectSize) const;

	void tryMove(int dx);
	void explodeNow();

	bool isActive() const;
	bool isExploding() const;

private:
	void startExplosion();

private:
	Sprite* sprite;
	TileMap* map;
	Texture spritesheet;
	ShaderProgram* shaderProgram;
	glm::ivec2 tileMapDispl;
	glm::ivec2 posDinamite;

	bool exploding;
	bool finished;
	bool falling;

	int explosionTimer;
	int explosionFrame;
	int fallDistance;
};

#endif // _DINAMITE_INCLUDE
#ifndef _PLAYER_BOMB_INCLUDE
#define _PLAYER_BOMB_INCLUDE

#include <glm/glm.hpp>
#include "Sprite.h"
#include "TileMap.h"
#include "ShaderProgram.h"

class PlayerBomb
{
public:
	PlayerBomb();
	~PlayerBomb();

	void init(const glm::ivec2& tileMapPos, ShaderProgram& shaderProgram);
	void update(int deltaTime);
	void render();

	void setTileMap(TileMap* tileMap);
	void setPosition(const glm::vec2& pos);

	glm::ivec2 getPosition() const;
	glm::ivec2 getSize() const;

	bool isAlive() const;
	void destroy();

	bool collisionWithRect(const glm::ivec2& rectPos, const glm::ivec2& rectSize) const;

private:
	void updateSpritePosition();

private:
	Sprite* sprite;
	TileMap* map;
	Texture spritesheet;
	glm::ivec2 tileMapDispl;
	glm::ivec2 posBomb;
	glm::ivec2 sizeBomb;
	bool alive;
};

#endif // _PLAYER_BOMB_INCLUDE
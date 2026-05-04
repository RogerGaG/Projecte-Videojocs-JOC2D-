#ifndef _BULLET_INCLUDE
#define _BULLET_INCLUDE

#include <glm/glm.hpp>
#include "Sprite.h"
#include "TileMap.h"
#include "ShaderProgram.h"

enum class BulletOwner
{
	Enemy,
	Player
};

class Bullet
{
public:
	Bullet();
	~Bullet();

	void init(const glm::ivec2& tileMapPos, ShaderProgram& shaderProgram, int dir, BulletOwner owner);
	void update(int deltaTime);
	void render();

	void setTileMap(TileMap* tileMap);
	void setPosition(const glm::vec2& pos);

	glm::ivec2 getPosition() const;
	glm::ivec2 getSize() const;

	bool isAlive() const;
	void destroy();

	BulletOwner getOwner() const;

	bool collisionWithRect(const glm::ivec2& rectPos, const glm::ivec2& rectSize) const;

private:
	void updateSpritePosition();

private:
	glm::ivec2 tileMapDispl;
	glm::ivec2 posBullet;
	glm::ivec2 sizeBullet;

	Texture spritesheet;
	Sprite* sprite;
	TileMap* map;
	ShaderProgram* shaderProgramRef;

	int direction;   // -1 izquierda, +1 derecha
	bool alive;
	BulletOwner bulletOwner;
};

#endif // _BULLET_INCLUDE
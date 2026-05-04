#ifndef _ITEM_INCLUDE
#define _ITEM_INCLUDE

#include <glm/glm.hpp>
#include "Sprite.h"
#include "TileMap.h"
#include "ShaderProgram.h"

class Item
{
public:
	Item();
	~Item();

	void init(const glm::ivec2& tileMapPos, ShaderProgram& shaderProgram, const glm::vec2& spriteSheetPos);
	void update(int deltaTime);
	void render();

	void setPosition(const glm::vec2& pos);
	void setTileMap(TileMap* tileMap);

	bool isCollected() const;
	void collect();
	bool collisionWithPlayer(const glm::ivec2& playerPos, const glm::ivec2& playerSize) const;

private:
	Sprite* sprite;
	TileMap* map;
	Texture spritesheet;
	glm::ivec2 tileMapDispl;
	glm::ivec2 posItem;
	bool collected;
};

#endif // _ITEM_INCLUDE
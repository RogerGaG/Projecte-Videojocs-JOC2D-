#include "Item.h"
#include "TileConfig.h"

#define ITEM_COLLISION_WIDTH TileConfig::Scale(16)
#define ITEM_COLLISION_HEIGHT TileConfig::Scale(16)
#define ITEM_COLLISION_X_OFFSET TileConfig::Scale(8)
#define ITEM_COLLISION_Y_OFFSET TileConfig::Scale(8)

Item::Item()
{
	sprite = NULL;
	map = NULL;
	collected = false;
	posItem = glm::ivec2(0, 0);
	tileMapDispl = glm::ivec2(0, 0);
}

Item::~Item()
{
	if (sprite != NULL)
		delete sprite;
}

void Item::init(const glm::ivec2& tileMapPos, ShaderProgram& shaderProgram, const glm::vec2& spriteSheetPos)
{
	collected = false;

	spritesheet.loadFromFile("images/BugsBunnySpritesheetComplete.png", TEXTURE_PIXEL_FORMAT_RGBA);

	sprite = Sprite::createSprite(
		glm::ivec2(TileConfig::TILE_SIZE, TileConfig::TILE_SIZE),
		glm::vec2(16.f / 256.f, 16.f / 256.f),
		&spritesheet,
		&shaderProgram
	);

	sprite->setNumberAnimations(1);
	sprite->setAnimationSpeed(0, 8);
	sprite->addKeyframe(0, spriteSheetPos);
	sprite->changeAnimation(0);

	tileMapDispl = tileMapPos;

	sprite->setPosition(glm::vec2(
		float(tileMapDispl.x + posItem.x),
		float(tileMapDispl.y + posItem.y)
	));
}

void Item::update(int deltaTime)
{
	if (!collected && sprite != NULL)
		sprite->update(deltaTime);
}

void Item::render()
{
	if (!collected && sprite != NULL)
		sprite->render();
}

void Item::setTileMap(TileMap* tileMap)
{
	map = tileMap;
}

void Item::setPosition(const glm::vec2& pos)
{
	posItem = glm::ivec2(pos);

	if (sprite != NULL)
	{
		sprite->setPosition(glm::vec2(
			float(tileMapDispl.x + posItem.x),
			float(tileMapDispl.y + posItem.y)
		));
	}
}

void Item::collect()
{
	collected = true;
}

bool Item::isCollected() const
{
	return collected;
}

bool Item::collisionWithPlayer(const glm::ivec2& playerPos, const glm::ivec2& playerSize) const
{
	if (collected) return false;

	const int itemLeft = posItem.x + ITEM_COLLISION_X_OFFSET;
	const int itemTop = posItem.y + ITEM_COLLISION_Y_OFFSET;
	const int itemRight = itemLeft + ITEM_COLLISION_WIDTH;
	const int itemBottom = itemTop + ITEM_COLLISION_HEIGHT;

	bool overlapX = (playerPos.x < itemRight) && (playerPos.x + playerSize.x > itemLeft);
	bool overlapY = (playerPos.y < itemBottom) && (playerPos.y + playerSize.y > itemTop);

	return overlapX && overlapY;
}
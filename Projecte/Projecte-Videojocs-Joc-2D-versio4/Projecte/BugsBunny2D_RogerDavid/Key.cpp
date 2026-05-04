#include "Key.h"
#include "TileConfig.h"

#define KEY_COLLISION_WIDTH TileConfig::Scale(16)
#define KEY_COLLISION_HEIGHT TileConfig::Scale(16)
#define KEY_COLLISION_X_OFFSET TileConfig::Scale(8)
#define KEY_COLLISION_Y_OFFSET TileConfig::Scale(8)

Key::Key()
{
	sprite = NULL;
	collected = false;
	posKey = glm::ivec2(0, 0);
	tileMapDispl = glm::ivec2(0, 0);
}

Key::~Key()
{
	if (sprite != NULL)
		delete sprite;
}

void Key::init(const glm::ivec2& tileMapPos, ShaderProgram& shaderProgram, const glm::vec2& spriteSheetPos)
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
		float(tileMapDispl.x + posKey.x),
		float(tileMapDispl.y + posKey.y)
	));
}

void Key::update(int deltaTime)
{
	if (!collected && sprite != NULL)
		sprite->update(deltaTime);
}

void Key::render()
{
	if (!collected && sprite != NULL)
		sprite->render();
}

void Key::setTileMap(TileMap* tileMap)
{
	map = tileMap;
}

void Key::setPosition(const glm::vec2& pos)
{
	posKey = glm::ivec2(pos);

	if (sprite != NULL)
	{
		sprite->setPosition(glm::vec2(
			float(tileMapDispl.x + posKey.x),
			float(tileMapDispl.y + posKey.y)
		));
	}
}

void Key::collect()
{
	collected = true;
}

bool Key::isCollected() const
{
	return collected;
}

bool Key::collisionWithPlayer(const glm::ivec2& playerPos, const glm::ivec2& playerSize) const
{
	if (collected) return false;

	const int keyLeft = posKey.x + KEY_COLLISION_X_OFFSET;
	const int keyTop = posKey.y + KEY_COLLISION_Y_OFFSET;
	const int keyRight = keyLeft + KEY_COLLISION_WIDTH;
	const int keyBottom = keyTop + KEY_COLLISION_HEIGHT;

	bool overlapX = (playerPos.x < keyRight) && (playerPos.x + playerSize.x > keyLeft);
	bool overlapY = (playerPos.y < keyBottom) && (playerPos.y + playerSize.y > keyTop);

	return overlapX && overlapY;
}
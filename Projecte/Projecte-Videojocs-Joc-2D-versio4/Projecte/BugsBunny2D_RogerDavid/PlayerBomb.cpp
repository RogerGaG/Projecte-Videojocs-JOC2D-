#include "PlayerBomb.h"
#include "TileConfig.h"

#define PLAYER_BOMB_FALL_STEP TileConfig::Scale(2)
#define PLAYER_BOMB_COLLISION_WIDTH TileConfig::Scale(16)
#define PLAYER_BOMB_COLLISION_HEIGHT TileConfig::Scale(16)
#define PLAYER_BOMB_COLLISION_X_OFFSET TileConfig::Scale(16)
#define PLAYER_BOMB_COLLISION_Y_OFFSET TileConfig::Scale(16)

enum PlayerBombAnims
{
	PLAYER_BOMB_IDLE
};

PlayerBomb::PlayerBomb()
{
	sprite = NULL;
	map = NULL;
	posBomb = glm::ivec2(0, 0);
	sizeBomb = glm::ivec2(TileConfig::TILE_SIZE, TileConfig::TILE_SIZE);
	tileMapDispl = glm::ivec2(0, 0);
	alive = true;
}

PlayerBomb::~PlayerBomb()
{
	if (sprite != NULL)
		delete sprite;
}

void PlayerBomb::init(const glm::ivec2& tileMapPos, ShaderProgram& shaderProgram)
{
	alive = true;
	tileMapDispl = tileMapPos;

	spritesheet.loadFromFile("images/BugsBunnySpritesheetComplete.png", TEXTURE_PIXEL_FORMAT_RGBA);

	sprite = Sprite::createSprite(
		sizeBomb,
		glm::vec2(16.f / 256.f, 16.f / 256.f),
		&spritesheet,
		&shaderProgram
	);

	sprite->setNumberAnimations(1);
	sprite->setAnimationSpeed(PLAYER_BOMB_IDLE, 8);
	sprite->addKeyframe(PLAYER_BOMB_IDLE, glm::vec2(176.f / 256.f, 80.f / 256.f));
	sprite->changeAnimation(PLAYER_BOMB_IDLE);

	updateSpritePosition();
}

void PlayerBomb::update(int deltaTime)
{
	if (!alive || sprite == NULL)
		return;

	sprite->update(deltaTime);

	if (map != NULL)
	{
		posBomb.y += PLAYER_BOMB_FALL_STEP;

		int hitboxY = posBomb.y + PLAYER_BOMB_COLLISION_Y_OFFSET;
		glm::ivec2 collisionPos = posBomb + glm::ivec2(
			PLAYER_BOMB_COLLISION_X_OFFSET,
			PLAYER_BOMB_COLLISION_Y_OFFSET
		);
		glm::ivec2 collisionSize(
			PLAYER_BOMB_COLLISION_WIDTH,
			PLAYER_BOMB_COLLISION_HEIGHT
		);

		if (map->collisionMoveDown(collisionPos, collisionSize, &hitboxY, false))
			posBomb.y = hitboxY - PLAYER_BOMB_COLLISION_Y_OFFSET;
	}

	updateSpritePosition();
}

void PlayerBomb::render()
{
	if (alive && sprite != NULL)
		sprite->render();
}

void PlayerBomb::setTileMap(TileMap* tileMap)
{
	map = tileMap;
}

void PlayerBomb::setPosition(const glm::vec2& pos)
{
	posBomb = glm::ivec2(int(pos.x), int(pos.y));
	updateSpritePosition();
}

glm::ivec2 PlayerBomb::getPosition() const
{
	return posBomb;
}

glm::ivec2 PlayerBomb::getSize() const
{
	return sizeBomb;
}

bool PlayerBomb::isAlive() const
{
	return alive;
}

void PlayerBomb::destroy()
{
	alive = false;
}

bool PlayerBomb::collisionWithRect(const glm::ivec2& rectPos, const glm::ivec2& rectSize) const
{
	if (!alive) return false;

	const int bombLeft = posBomb.x + PLAYER_BOMB_COLLISION_X_OFFSET;
	const int bombTop = posBomb.y + PLAYER_BOMB_COLLISION_Y_OFFSET;
	const int bombRight = bombLeft + PLAYER_BOMB_COLLISION_WIDTH;
	const int bombBottom = bombTop + PLAYER_BOMB_COLLISION_HEIGHT;

	const int rectLeft = rectPos.x;
	const int rectRight = rectPos.x + rectSize.x;
	const int rectTop = rectPos.y;
	const int rectBottom = rectPos.y + rectSize.y;

	return !(bombRight <= rectLeft ||
		rectRight <= bombLeft ||
		bombBottom <= rectTop ||
		rectBottom <= bombTop);
}

void PlayerBomb::updateSpritePosition()
{
	if (sprite != NULL)
	{
		sprite->setPosition(glm::vec2(
			float(tileMapDispl.x + posBomb.x),
			float(tileMapDispl.y + posBomb.y)
		));
	}
}
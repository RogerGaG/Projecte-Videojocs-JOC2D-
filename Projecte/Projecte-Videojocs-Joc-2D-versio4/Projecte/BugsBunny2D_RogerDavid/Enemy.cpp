#include <GL/glew.h>
#include "Enemy.h"
#include "TileConfig.h"

Enemy::Enemy()
{
	sprite = NULL;
	map = NULL;
	shaderProgramRef = NULL;

	tileMapDispl = glm::ivec2(0, 0);
	posEnemy = glm::ivec2(0, 0);
	sizeEnemy = glm::ivec2(TileConfig::TILE_SIZE, TileConfig::TILE_SIZE);

	direction = -1;
	moveSpeed = TileConfig::Scale(1);

	targetPlayer = NULL;
	transports = NULL;

	dying = false;
	deadFinished = false;
	deathExplosionTimer = 0;
	deathExplosionFrame = 0;
}

Enemy::~Enemy()
{
	if (sprite != NULL)
		delete sprite;
}

void Enemy::render()
{
	if (sprite != NULL && !deadFinished)
		sprite->render();
}

void Enemy::setTileMap(TileMap* tileMap)
{
	map = tileMap;
}

void Enemy::setPosition(const glm::vec2& pos)
{
	posEnemy = glm::ivec2(int(pos.x), int(pos.y));
	updateSpritePosition();
}

glm::ivec2 Enemy::getPosition() const
{
	return posEnemy;
}

glm::ivec2 Enemy::getSize() const
{
	if (dying && !deadFinished)
		return glm::ivec2(TileConfig::TILE_SIZE, 1 * TileConfig::TILE_SIZE);

	return sizeEnemy;
}

bool Enemy::collisionWithPlayer(const glm::ivec2& playerPos, const glm::ivec2& playerSize) const
{
	if (dying || deadFinished)
		return false;

	const int playerOffsetX = (playerSize.x - PLAYER_ENEMY_COLLISION_WIDTH) / 2;
	const int playerLeft = playerPos.x + playerOffsetX;
	const int playerRight = playerLeft + PLAYER_ENEMY_COLLISION_WIDTH;

	const int enemyLeft = posEnemy.x;
	const int enemyRight = posEnemy.x + sizeEnemy.x;

	const int playerTop = playerPos.y;
	const int playerBottom = playerPos.y + playerSize.y;

	const int enemyTop = posEnemy.y;
	const int enemyBottom = posEnemy.y + sizeEnemy.y;

	return !(enemyRight <= playerLeft ||
		playerRight <= enemyLeft ||
		enemyBottom <= playerTop ||
		playerBottom <= enemyTop);
}

bool Enemy::collisionWithRect(const glm::ivec2& rectPos, const glm::ivec2& rectSize) const
{
	if (dying || deadFinished)
		return false;

	const int enemyLeft = posEnemy.x;
	const int enemyRight = posEnemy.x + sizeEnemy.x;
	const int enemyTop = posEnemy.y;
	const int enemyBottom = posEnemy.y + sizeEnemy.y;

	const int rectLeft = rectPos.x;
	const int rectRight = rectPos.x + rectSize.x;
	const int rectTop = rectPos.y;
	const int rectBottom = rectPos.y + rectSize.y;

	return !(enemyRight <= rectLeft ||
		rectRight <= enemyLeft ||
		enemyBottom <= rectTop ||
		rectBottom <= enemyTop);
}

void Enemy::startDeathExplosion()
{
	if (dying || deadFinished || sprite == NULL || shaderProgramRef == NULL)
		return;

	dying = true;
	deathExplosionTimer = 0;
	deathExplosionFrame = 0;

	delete sprite;

	sprite = Sprite::createSprite(
		glm::ivec2(TileConfig::TILE_SIZE, TileConfig::TILE_SIZE * 2),
		glm::vec2(16.f / 256.f, 32.f / 256.f),
		&spritesheet,
		shaderProgramRef
	);

	sprite->setNumberAnimations(4);

	sprite->setAnimationSpeed(0, 1);
	sprite->addKeyframe(0, glm::vec2(0.f / 256.f, 64.f / 256.f));

	sprite->setAnimationSpeed(1, 1);
	sprite->addKeyframe(1, glm::vec2(16.f / 256.f, 64.f / 256.f));

	sprite->setAnimationSpeed(2, 1);
	sprite->addKeyframe(2, glm::vec2(32.f / 256.f, 64.f / 256.f));

	sprite->setAnimationSpeed(3, 1);
	sprite->addKeyframe(3, glm::vec2(48.f / 256.f, 64.f / 256.f));

	sprite->changeAnimation(0);

	sprite->setPosition(glm::vec2(
		float(tileMapDispl.x + posEnemy.x),
		float(tileMapDispl.y + posEnemy.y + sizeEnemy.y - TileConfig::Scale(64))
	));
}

bool Enemy::isDeadFinished() const
{
	return deadFinished;
}

bool Enemy::isDying() const
{
	return dying && !deadFinished;
}

bool Enemy::updateDeathExplosion(int deltaTime)
{
	if (!dying || deadFinished || sprite == NULL)
		return false;

	deathExplosionTimer += deltaTime;

	if (deathExplosionTimer >= ENEMY_EXPLOSION_FRAME_TIME)
	{
		deathExplosionTimer = 0;
		deathExplosionFrame++;

		if (deathExplosionFrame >= 4)
		{
			deadFinished = true;
			return true;
		}

		sprite->changeAnimation(deathExplosionFrame);
	}

	return true;
}

void Enemy::updateSpritePosition()
{
	if (sprite != NULL)
	{
		sprite->setPosition(glm::vec2(
			float(tileMapDispl.x + posEnemy.x),
			float(tileMapDispl.y + posEnemy.y)
		));
	}
}

bool Enemy::canMoveHorizontallyWithMargin(int dir, int maxPixelsOutsideSolid, glm::ivec2& nextPos, int& snappedY) const
{
	if (map == NULL)
		return false;

	nextPos = posEnemy;
	nextPos.x += dir * moveSpeed;

	const int tileSize = map->getTileSize();
	const int mapWidthPixels = map->getMapWidth() * tileSize;

	if (nextPos.x < 0 || nextPos.x > mapWidthPixels - sizeEnemy.x)
		return false;

	int sideYOffset = (sizeEnemy.y > TileConfig::TILE_SIZE) ? TileConfig::TILE_SIZE : 0;
	glm::ivec2 sidePos = nextPos + glm::ivec2(0, sideYOffset);
	glm::ivec2 sideSize(sizeEnemy.x, sizeEnemy.y - sideYOffset);

	bool blocked = false;
	if (dir < 0)
		blocked = map->collisionMoveLeft(sidePos, sideSize);
	else
		blocked = map->collisionMoveRight(sidePos, sideSize);

	if (blocked)
		return false;

	int supportWidth = sizeEnemy.x - maxPixelsOutsideSolid;
	if (supportWidth < 1) supportWidth = 1;

	int supportX = nextPos.x;
	if (dir > 0)
		supportX = nextPos.x + maxPixelsOutsideSolid;

	glm::ivec2 supportPos(supportX, nextPos.y);
	glm::ivec2 supportSize(supportWidth, sizeEnemy.y);

	snappedY = nextPos.y;
	bool hasGround = map->collisionMoveDown(supportPos, supportSize, &snappedY);

	if (!hasGround)
		return false;

	return true;
}

void Enemy::clampToMap()
{
	if (map == NULL) return;

	int mapWidthPixels = map->getMapWidth() * map->getTileSize();
	int mapHeightPixels = map->getMapHeight() * map->getTileSize();

	if (posEnemy.x < 0) posEnemy.x = 0;
	if (posEnemy.y < 0) posEnemy.y = 0;
	if (posEnemy.x > mapWidthPixels - sizeEnemy.x) posEnemy.x = mapWidthPixels - sizeEnemy.x;
	if (posEnemy.y > mapHeightPixels - sizeEnemy.y) posEnemy.y = mapHeightPixels - sizeEnemy.y;
}

void Enemy::setChaseContext(Player* playerRef, const std::vector<TransportData>* transportsRef)
{
	targetPlayer = playerRef;
	transports = transportsRef;
}
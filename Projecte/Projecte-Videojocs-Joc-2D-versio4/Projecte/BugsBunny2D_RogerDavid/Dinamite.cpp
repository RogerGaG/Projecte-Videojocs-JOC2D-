#include "Dinamite.h"
#include <GL/glew.h>
#include "TileConfig.h"

#define FALL_STEP TileConfig::Scale(4)
#define EXPLOSION_FRAME_TIME 125

Dinamite::Dinamite()
{
	sprite = NULL;
	map = NULL;
	shaderProgram = NULL;
	posDinamite = glm::ivec2(0, 0);
	tileMapDispl = glm::ivec2(0, 0);
	exploding = false;
	finished = false;
	falling = false;
	explosionTimer = 0;
	explosionFrame = 0;
	fallDistance = 0;
}

Dinamite::~Dinamite()
{
	if (sprite != NULL)
		delete sprite;
}

void Dinamite::init(const glm::ivec2& tileMapPos, ShaderProgram& program, const glm::vec2& spriteSheetPos)
{
	shaderProgram = &program;

	spritesheet.loadFromFile("images/BugsBunnySpritesheetComplete.png", TEXTURE_PIXEL_FORMAT_RGBA);
	spritesheet.setMinFilter(GL_NEAREST);
	spritesheet.setMagFilter(GL_NEAREST);
	spritesheet.setWrapS(GL_CLAMP_TO_EDGE);
	spritesheet.setWrapT(GL_CLAMP_TO_EDGE);

	sprite = Sprite::createSprite(
		glm::ivec2(TileConfig::TILE_SIZE, TileConfig::TILE_SIZE),
		glm::vec2(16.f / 256.f, 16.f / 256.f),
		&spritesheet,
		shaderProgram
	);

	sprite->setNumberAnimations(1);
	sprite->setAnimationSpeed(0, 8);
	sprite->addKeyframe(0, spriteSheetPos);
	sprite->changeAnimation(0);

	tileMapDispl = tileMapPos;

	sprite->setPosition(glm::vec2(
		float(tileMapDispl.x + posDinamite.x),
		float(tileMapDispl.y + posDinamite.y)
	));
}

void Dinamite::startExplosion()
{
	if (exploding || finished || sprite == NULL)
		return;

	exploding = true;
	explosionTimer = 0;
	explosionFrame = 0;
	falling = false;
	fallDistance = 0;

	delete sprite;

	sprite = Sprite::createSprite(
		glm::ivec2(TileConfig::TILE_SIZE, 2 * TileConfig::TILE_SIZE),
		glm::vec2(16.f / 256.f, 32.f / 256.f),
		&spritesheet,
		shaderProgram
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
		float(tileMapDispl.x + posDinamite.x),
		float(tileMapDispl.y + posDinamite.y - TileConfig::TILE_SIZE)
	));
}

void Dinamite::explodeNow()
{
	startExplosion();
}

void Dinamite::update(int deltaTime)
{
	if (finished || sprite == NULL || map == NULL)
		return;

	if (exploding)
	{
		explosionTimer += deltaTime;

		if (explosionTimer >= EXPLOSION_FRAME_TIME)
		{
			explosionTimer = 0;
			explosionFrame++;

			if (explosionFrame >= 4)
			{
				finished = true;
				return;
			}

			sprite->changeAnimation(explosionFrame);
		}

		return;
	}

	glm::ivec2 nextPos = posDinamite;
	nextPos.y += FALL_STEP;
	int correctedY = nextPos.y;

	if (map->collisionMoveDown(nextPos, getSize(), &correctedY))
	{
		if (falling && fallDistance > 0)
		{
			posDinamite.y = correctedY;
			startExplosion();
			return;
		}
		else
		{
			falling = false;
			fallDistance = 0;
		}
	}
	else
	{
		falling = true;
		posDinamite = nextPos;
		fallDistance += FALL_STEP;
	}

	sprite->setPosition(glm::vec2(
		float(tileMapDispl.x + posDinamite.x),
		float(tileMapDispl.y + posDinamite.y)
	));
	sprite->update(deltaTime);
}

void Dinamite::render()
{
	if (finished || sprite == NULL)
		return;

	sprite->render();
}

void Dinamite::setTileMap(TileMap* tileMap)
{
	map = tileMap;
}

void Dinamite::setPosition(const glm::vec2& pos)
{
	posDinamite = glm::ivec2(pos);

	if (sprite != NULL && !exploding)
	{
		sprite->setPosition(glm::vec2(
			float(tileMapDispl.x + posDinamite.x),
			float(tileMapDispl.y + posDinamite.y)
		));
	}
}

glm::ivec2 Dinamite::getPosition() const
{
	return posDinamite;
}

glm::ivec2 Dinamite::getSize() const
{
	return glm::ivec2(TileConfig::TILE_SIZE, TileConfig::TILE_SIZE);
}

bool Dinamite::collisionWithPlayer(const glm::ivec2& playerPos, const glm::ivec2& playerSize) const
{
	if (exploding || finished)
		return false;

	glm::ivec2 dinamiteSize = getSize();

	bool overlapX = (playerPos.x < posDinamite.x + dinamiteSize.x) && (playerPos.x + playerSize.x > posDinamite.x);
	bool overlapY = (playerPos.y < posDinamite.y + dinamiteSize.y) && (playerPos.y + playerSize.y > posDinamite.y);

	return overlapX && overlapY;
}

bool Dinamite::shouldBePushedByPlayer(const glm::ivec2& playerPos, const glm::ivec2& playerSize, int playerDx) const
{
	if (!collisionWithPlayer(playerPos, playerSize) || playerDx == 0)
		return false;

	glm::ivec2 dinamiteSize = getSize();
	int dinamiteMidX = posDinamite.x + dinamiteSize.x / 2;

	if (playerDx > 0)
	{
		return (playerPos.x < posDinamite.x) &&
			(playerPos.x + playerSize.x <= dinamiteMidX);
	}

	return (playerPos.x + playerSize.x > posDinamite.x + dinamiteSize.x) &&
		(playerPos.x >= dinamiteMidX);
}

bool Dinamite::collisionWithRect(const glm::ivec2& rectPos, const glm::ivec2& rectSize) const
{
	if (finished || exploding)
		return false;

	glm::ivec2 dinamiteSize = getSize();

	bool overlapX = (rectPos.x < posDinamite.x + dinamiteSize.x) && (rectPos.x + rectSize.x > posDinamite.x);
	bool overlapY = (rectPos.y < posDinamite.y + dinamiteSize.y) && (rectPos.y + rectSize.y > posDinamite.y);

	return overlapX && overlapY;
}

void Dinamite::tryMove(int dx)
{
	if (map == NULL || dx == 0 || exploding || finished)
		return;

	if (dx < 0)
	{
		posDinamite.x += dx;
		if (map->collisionMoveLeft(posDinamite, getSize()))
			posDinamite.x -= dx;
	}
	else if (dx > 0)
	{
		posDinamite.x += dx;
		if (map->collisionMoveRight(posDinamite, getSize()))
			posDinamite.x -= dx;
	}

	if (sprite != NULL)
	{
		sprite->setPosition(glm::vec2(
			float(tileMapDispl.x + posDinamite.x),
			float(tileMapDispl.y + posDinamite.y)
		));
	}
}

bool Dinamite::isActive() const
{
	return !finished;
}

bool Dinamite::isExploding() const
{
	return exploding && !finished;
}
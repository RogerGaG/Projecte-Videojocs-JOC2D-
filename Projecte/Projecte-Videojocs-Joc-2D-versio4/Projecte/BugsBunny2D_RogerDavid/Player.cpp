#include <iostream>
#include <algorithm>
#include <GL/glew.h>
#include "Player.h"
#include "Game.h"
#include "TileConfig.h"

#define FALL_STEP TileConfig::Scale(2)

#define JUMP_ANGLE_STEP 4

#define PLAYER_WIDTH TileConfig::Scale(32)
#define PLAYER_HEIGHT TileConfig::Scale(64)

#define PLAYER_BASE_SPEED TileConfig::Scale(2)
#define PLAYER_CLIMB_BASE_SPEED TileConfig::Scale(1)
#define PLAYER_SPEED_BOOST_MULTIPLIER 2

#define SLOPE_STEP_UP TileConfig::Scale(8)

#define PLAYER_COLLISION_WIDTH TileConfig::Scale(20)
#define PLAYER_COLLISION_X_OFFSET TileConfig::Scale(6)

#define PLAYER_MAP_COLLISION_HEIGHT TileConfig::Scale(48)
#define PLAYER_MAP_COLLISION_Y_OFFSET TileConfig::Scale(16)

#define CLIMB_ANIM_STEP_PIXELS TileConfig::Scale(8)
#define VINE_MIN_OVERLAP_WIDTH TileConfig::Scale(16)

#define PLAYER_SPEED_BOOST_DURATION_MS 10000
#define PLAYER_IMMORTAL_DURATION_MS 5000

#define PLAYER_IMMORTAL_YELLOW_BOOST 0.4f
#define PLAYER_SPEED_BLUE_BOOST 0.4f

#define PLAYER_SHOOT_ANIMATION_MS 180
#define PLAYER_SPECIAL_JUMP_APEX_PAUSE_MS 300
#define PLAYER_SPECIAL_JUMP_FALL_STEP TileConfig::Scale(3)

enum PlayerAnims
{
	STAND_LEFT, STAND_RIGHT,
	MOVE_LEFT, MOVE_RIGHT,
	STAIRS_ENTER_FROM_LEFT,
	STAIRS_EXIT_TO_RIGHT,
	STAIRS_ENTER_FROM_RIGHT,
	STAIRS_EXIT_TO_LEFT,
	TELEPORT_ENTER,
	TELEPORT_EXIT,
	TUBE_ENTER,
	TUBE_EXIT,
	VINE_CLIMB_0,
	VINE_CLIMB_1,
	PLAYER_SHOOT_LEFT,
	PLAYER_SHOOT_RIGHT,
	DOOR_ENTER, DOOR_EXIT,
	JUMP_LEFT, JUMP_RIGHT,
	JUMP_APEX_RIGHT, JUMP_APEX_LEFT
};

Player::Player()
{
	sprite = NULL;
	map = NULL;
	shaderProgramRef = NULL;
	renderAlpha = 1.f;
	renderColor = glm::vec3(1.f, 1.f, 1.f);

	climbingVine = false;
	climbedPixelsAccum = 0;
	climbFrame = 0;

	facingDirection = 1;
	speedBoostTimerMs = 0;
	immortalTimerMs = 0;
	bombCount = 0;
	gunCount = 0;
	immortalToggleActive = false;
	shooting = false;
	shootingTimerMs = 0;
	jumpApexPauseActive = false;
	jumpApexPauseTimerMs = 0;
	jumpPastApex = false;
}

Player::~Player()
{
	if (sprite != NULL)
		delete sprite;
}

void Player::init(const glm::ivec2& tileMapPos, ShaderProgram& shaderProgram)
{
	bSpecialJumping = false;
	jumpAngle = 0;
	jumpApexPauseActive = false;
	jumpApexPauseTimerMs = 0;
	jumpPastApex = false;
	startY = 0;
	jumpHeight = 0;
	wasOnTile136 = false;
	climbingVine = false;
	climbedPixelsAccum = 0;
	climbFrame = 0;

	shaderProgramRef = &shaderProgram;
	renderAlpha = 1.f;
	renderColor = glm::vec3(1.f, 1.f, 1.f);

	facingDirection = 1;
	speedBoostTimerMs = 0;
	immortalTimerMs = 0;
	bombCount = 0;
	gunCount = 0;
	immortalToggleActive = false;

	shooting = false;
	shootingTimerMs = 0;
	jumpApexPauseActive = false;
	jumpApexPauseTimerMs = 0;
	jumpPastApex = false;

	spritesheet.loadFromFile("images/BugsBunnySpritesheetComplete.png", TEXTURE_PIXEL_FORMAT_RGBA);

	sprite = Sprite::createSprite(
		glm::ivec2(TileConfig::Scale(32), TileConfig::Scale(64)),
		glm::vec2(16.f / 256.f, 32.f / 256.f),
		&spritesheet,
		&shaderProgram
	);

	sprite->setNumberAnimations(22);

	sprite->setAnimationSpeed(STAND_LEFT, 8);
	sprite->addKeyframe(STAND_LEFT, glm::vec2(0.f / 256.f, 32.f / 256.f));

	sprite->setAnimationSpeed(STAND_RIGHT, 8);
	sprite->addKeyframe(STAND_RIGHT, glm::vec2(0.f / 256.f, 0.f / 256.f));

	sprite->setAnimationSpeed(MOVE_LEFT, 8);
	sprite->addKeyframe(MOVE_LEFT, glm::vec2(16.f / 256.f, 32.f / 256.f));
	sprite->addKeyframe(MOVE_LEFT, glm::vec2(32.f / 256.f, 32.f / 256.f));
	sprite->addKeyframe(MOVE_LEFT, glm::vec2(48.f / 256.f, 32.f / 256.f));

	sprite->setAnimationSpeed(MOVE_RIGHT, 8);
	sprite->addKeyframe(MOVE_RIGHT, glm::vec2(16.f / 256.f, 0.f / 256.f));
	sprite->addKeyframe(MOVE_RIGHT, glm::vec2(32.f / 256.f, 0.f / 256.f));
	sprite->addKeyframe(MOVE_RIGHT, glm::vec2(64.f / 256.f, 0.f / 256.f));

	sprite->setAnimationSpeed(STAIRS_ENTER_FROM_LEFT, 8);
	sprite->addKeyframe(STAIRS_ENTER_FROM_LEFT, glm::vec2(96.f / 256.f, 0.f / 256.f));

	sprite->setAnimationSpeed(STAIRS_EXIT_TO_RIGHT, 8);
	sprite->addKeyframe(STAIRS_EXIT_TO_RIGHT, glm::vec2(112.f / 256.f, 0.f / 256.f));

	sprite->setAnimationSpeed(STAIRS_ENTER_FROM_RIGHT, 8);
	sprite->addKeyframe(STAIRS_ENTER_FROM_RIGHT, glm::vec2(96.f / 256.f, 32.f / 256.f));

	sprite->setAnimationSpeed(STAIRS_EXIT_TO_LEFT, 8);
	sprite->addKeyframe(STAIRS_EXIT_TO_LEFT, glm::vec2(112.f / 256.f, 32.f / 256.f));

	sprite->setAnimationSpeed(TELEPORT_ENTER, 8);
	sprite->addKeyframe(TELEPORT_ENTER, glm::vec2(208.f / 256.f, 0.f / 256.f));

	sprite->setAnimationSpeed(TELEPORT_EXIT, 8);
	sprite->addKeyframe(TELEPORT_EXIT, glm::vec2(208.f / 256.f, 32.f / 256.f));

	sprite->setAnimationSpeed(TUBE_ENTER, 8);
	sprite->addKeyframe(TUBE_ENTER, glm::vec2(80.f / 256.f, 0.f / 256.f));

	sprite->setAnimationSpeed(TUBE_EXIT, 8);
	sprite->addKeyframe(TUBE_EXIT, glm::vec2(80.f / 256.f, 32.f / 256.f));

	sprite->setAnimationSpeed(VINE_CLIMB_0, 1);
	sprite->addKeyframe(VINE_CLIMB_0, glm::vec2(224.f / 256.f, 0.f / 256.f));

	sprite->setAnimationSpeed(VINE_CLIMB_1, 1);
	sprite->addKeyframe(VINE_CLIMB_1, glm::vec2(224.f / 256.f, 32.f / 256.f));

	sprite->setAnimationSpeed(PLAYER_SHOOT_RIGHT, 16);
	sprite->addKeyframe(PLAYER_SHOOT_RIGHT, glm::vec2(224.f / 256.f, 160.f / 256.f));
	sprite->addKeyframe(PLAYER_SHOOT_RIGHT, glm::vec2(208.f / 256.f, 160.f / 256.f));
	sprite->addKeyframe(PLAYER_SHOOT_RIGHT, glm::vec2(192.f / 256.f, 160.f / 256.f));

	sprite->setAnimationSpeed(PLAYER_SHOOT_LEFT, 16);
	sprite->addKeyframe(PLAYER_SHOOT_LEFT, glm::vec2(192.f / 256.f, 192.f / 256.f));
	sprite->addKeyframe(PLAYER_SHOOT_LEFT, glm::vec2(208.f / 256.f, 192.f / 256.f));
	sprite->addKeyframe(PLAYER_SHOOT_LEFT, glm::vec2(224.f / 256.f, 192.f / 256.f));

	sprite->setAnimationSpeed(DOOR_ENTER, 8);
	sprite->addKeyframe(DOOR_ENTER, glm::vec2(240.f / 256.f, 0.f / 256.f));

	sprite->setAnimationSpeed(DOOR_EXIT, 8);
	sprite->addKeyframe(DOOR_EXIT, glm::vec2(240.f / 256.f, 32.f / 256.f));

	sprite->setAnimationSpeed(JUMP_LEFT, 8);
	sprite->addKeyframe(JUMP_LEFT, glm::vec2(80.f / 256.f, 32.f / 256.f));

	sprite->setAnimationSpeed(JUMP_RIGHT, 8);
	sprite->addKeyframe(JUMP_RIGHT, glm::vec2(80.f / 256.f, 0.f / 256.f));

	sprite->setAnimationSpeed(JUMP_APEX_RIGHT, 1);
	sprite->addKeyframe(JUMP_APEX_RIGHT, glm::vec2(192.f / 256.f, 0.f / 256.f));

	sprite->setAnimationSpeed(JUMP_APEX_LEFT, 1);
	sprite->addKeyframe(JUMP_APEX_LEFT, glm::vec2(192.f / 256.f, 32.f / 256.f));

	sprite->changeAnimation(STAND_RIGHT);

	tileMapDispl = tileMapPos;

	sprite->setPosition(glm::vec2(
		float(tileMapDispl.x + posPlayer.x),
		float(tileMapDispl.y + posPlayer.y)
	));
}

bool Player::isTouchingVine() const
{
	if (map == NULL)
		return false;

	const int left = posPlayer.x + PLAYER_COLLISION_X_OFFSET;
	const int right = left + PLAYER_COLLISION_WIDTH - 1;
	const int top = posPlayer.y + PLAYER_MAP_COLLISION_Y_OFFSET;
	const int bottom = top + PLAYER_MAP_COLLISION_HEIGHT - 1;

	const int tileSize = map->getTileSize();
	const int x0 = left / tileSize;
	const int x1 = right / tileSize;
	const int y0 = top / tileSize;
	const int y1 = bottom / tileSize;

	for (int y = y0; y <= y1; ++y)
	{
		for (int x = x0; x <= x1; ++x)
		{
			if (!map->isVineTile(x, y))
				continue;

			const int tileLeft = x * tileSize;
			const int tileRight = tileLeft + tileSize - 1;

			const int overlapLeft = std::max(left, tileLeft);
			const int overlapRight = std::min(right, tileRight);
			const int overlapWidth = overlapRight - overlapLeft + 1;

			if (overlapWidth >= VINE_MIN_OVERLAP_WIDTH)
				return true;
		}
	}

	return false;
}

bool Player::shouldStartClimbing() const
{
	if (map == NULL)
		return false;

	const bool upPressed = Game::instance().getKey(GLFW_KEY_UP);
	const bool downPressed = Game::instance().getKey(GLFW_KEY_DOWN);
	const bool touchingVine = isTouchingVine();
	const bool aboveTopOfVine = isAtTopOfVine();

	if (downPressed && canClimbDown())
		return true;

	if (!touchingVine)
		return false;

	if (upPressed)
		return !aboveTopOfVine;

	if (downPressed)
		return true;

	return false;
}

void Player::snapToVineCenter()
{
	if (map == NULL)
		return;

	const int hitboxCenterX = posPlayer.x + PLAYER_COLLISION_X_OFFSET + PLAYER_COLLISION_WIDTH / 2;
	const int hitboxCenterY = posPlayer.y + PLAYER_MAP_COLLISION_Y_OFFSET + PLAYER_MAP_COLLISION_HEIGHT / 2;

	const int tileSize = map->getTileSize();
	int tileX = hitboxCenterX / tileSize;
	int tileY = hitboxCenterY / tileSize;

	if (!map->isVineTile(tileX, tileY))
	{
		const int topTileY = (posPlayer.y + PLAYER_MAP_COLLISION_Y_OFFSET) / tileSize;
		const int bottomTileY = (posPlayer.y + PLAYER_MAP_COLLISION_Y_OFFSET + PLAYER_MAP_COLLISION_HEIGHT - 1) / tileSize;

		for (int y = topTileY; y <= bottomTileY; ++y)
		{
			if (map->isVineTile(tileX, y))
			{
				tileY = y;
				break;
			}
		}
	}

	const int vineCenterX = tileX * tileSize + tileSize / 2;
	posPlayer.x = vineCenterX - PLAYER_COLLISION_X_OFFSET - PLAYER_COLLISION_WIDTH / 2;
}

bool Player::canClimbDown() const
{
	if (map == NULL)
		return false;

	const int yBelow = posPlayer.y + PLAYER_HEIGHT;
	const int left = posPlayer.x + PLAYER_COLLISION_X_OFFSET;
	const int right = left + PLAYER_COLLISION_WIDTH - 1;
	const int xCenter = left + PLAYER_COLLISION_WIDTH / 2;
	const int xLeft = left + 2;
	const int xRight = right - 2;

	return map->isVineAtWorldPos(xCenter, yBelow) ||
		map->isVineAtWorldPos(xLeft, yBelow) ||
		map->isVineAtWorldPos(xRight, yBelow);
}

bool Player::getTopVineTopWorldY(int& outTopWorldY) const
{
	if (map == NULL || !isTouchingVine())
		return false;

	const int tileSize = map->getTileSize();
	const int left = posPlayer.x + PLAYER_COLLISION_X_OFFSET;
	const int right = left + PLAYER_COLLISION_WIDTH - 1;
	const int top = posPlayer.y + PLAYER_MAP_COLLISION_Y_OFFSET;
	const int bottom = top + PLAYER_MAP_COLLISION_HEIGHT - 1;

	const int x0 = left / tileSize;
	const int x1 = right / tileSize;
	const int y0 = top / tileSize;
	const int y1 = bottom / tileSize;

	bool found = false;
	int bestTopY = 0;

	for (int y = y0; y <= y1; ++y)
	{
		for (int x = x0; x <= x1; ++x)
		{
			if (!map->isVineTile(x, y))
				continue;

			if (map->isVineTile(x, y - 1))
				continue;

			const int tileLeft = x * tileSize;
			const int tileRight = tileLeft + tileSize - 1;
			const int overlapLeft = std::max(left, tileLeft);
			const int overlapRight = std::min(right, tileRight);
			const int overlapWidth = overlapRight - overlapLeft + 1;

			if (overlapWidth < VINE_MIN_OVERLAP_WIDTH)
				continue;

			const int vineTopWorldY = y * tileSize;
			if (!found || vineTopWorldY < bestTopY)
			{
				bestTopY = vineTopWorldY;
				found = true;
			}
		}
	}

	if (found)
		outTopWorldY = bestTopY;

	return found;
}

bool Player::getTopVineBelowFeetTopWorldY(int& outTopWorldY) const
{
	if (map == NULL)
		return false;

	const int tileSize = map->getTileSize();
	const int yBelow = posPlayer.y + PLAYER_HEIGHT;
	const int left = posPlayer.x + PLAYER_COLLISION_X_OFFSET;
	const int right = left + PLAYER_COLLISION_WIDTH - 1;
	const int sampleXs[3] = {
		left + 2,
		left + PLAYER_COLLISION_WIDTH / 2,
		right - 2
	};

	bool found = false;
	int bestTopY = 0;

	for (int i = 0; i < 3; ++i)
	{
		const int tileX = sampleXs[i] / tileSize;
		const int tileY = yBelow / tileSize;

		if (!map->isVineTile(tileX, tileY))
			continue;

		if (map->isVineTile(tileX, tileY - 1))
			continue;

		const int vineTopWorldY = tileY * tileSize;
		if (!found || vineTopWorldY < bestTopY)
		{
			bestTopY = vineTopWorldY;
			found = true;
		}
	}

	if (found)
		outTopWorldY = bestTopY;

	return found;
}

bool Player::isAtTopOfVine() const
{
	int vineTopWorldY;
	if (getTopVineBelowFeetTopWorldY(vineTopWorldY))
		return posPlayer.y + PLAYER_HEIGHT <= vineTopWorldY;

	if (getTopVineTopWorldY(vineTopWorldY))
		return posPlayer.y + PLAYER_HEIGHT <= vineTopWorldY;

	return false;
}

bool Player::isOnOrAboveTopOfVine(int tolerancePixels) const
{
	int vineTopWorldY;
	if (getTopVineBelowFeetTopWorldY(vineTopWorldY))
		return posPlayer.y + PLAYER_HEIGHT <= vineTopWorldY + tolerancePixels;

	if (getTopVineTopWorldY(vineTopWorldY))
		return posPlayer.y + PLAYER_HEIGHT <= vineTopWorldY + tolerancePixels;

	return false;
}

bool Player::isStandingOnNormalGround() const
{
	if (map == NULL)
		return false;

	int hitboxY = posPlayer.y + PLAYER_MAP_COLLISION_Y_OFFSET;
	glm::ivec2 verticalCollisionPos = posPlayer + glm::ivec2(
		PLAYER_COLLISION_X_OFFSET,
		PLAYER_MAP_COLLISION_Y_OFFSET
	);
	glm::ivec2 verticalCollisionSize(PLAYER_COLLISION_WIDTH, PLAYER_MAP_COLLISION_HEIGHT);

	int snappedY = hitboxY;
	if (!map->collisionMoveDown(verticalCollisionPos, verticalCollisionSize, &snappedY, false))
		return false;

	return snappedY == hitboxY;
}

void Player::setStandAnimationByFacing()
{
	if (facingDirection < 0)
	{
		if (sprite->animation() != STAND_LEFT)
			sprite->changeAnimation(STAND_LEFT);
	}
	else
	{
		if (sprite->animation() != STAND_RIGHT)
			sprite->changeAnimation(STAND_RIGHT);
	}
}

void Player::updateClimbAnimation(int movedPixels)
{
	if (movedPixels > 0)
	{
		climbedPixelsAccum += movedPixels;

		while (climbedPixelsAccum >= CLIMB_ANIM_STEP_PIXELS)
		{
			climbedPixelsAccum -= CLIMB_ANIM_STEP_PIXELS;
			climbFrame = 1 - climbFrame;
		}
	}

	if (climbFrame == 0)
	{
		if (sprite->animation() != VINE_CLIMB_0)
			sprite->changeAnimation(VINE_CLIMB_0);
	}
	else
	{
		if (sprite->animation() != VINE_CLIMB_1)
			sprite->changeAnimation(VINE_CLIMB_1);
	}
}

void Player::updateWithIntent(int deltaTime, const MovementIntent& intent)

{
	updateMovementInternal(deltaTime, intent);
}

void Player::update(int deltaTime)
{
	glm::ivec2 verticalCollisionSize(PLAYER_COLLISION_WIDTH, PLAYER_MAP_COLLISION_HEIGHT);

	if (bSpecialJumping)
	{
		sprite->update(deltaTime);

		// Movimiento horizontal durante el salto especial
		int currentMoveSpeed = PLAYER_BASE_SPEED;
		if (speedBoostTimerMs > 0)
			currentMoveSpeed *= PLAYER_SPEED_BOOST_MULTIPLIER;

		if (Game::instance().getKey(GLFW_KEY_LEFT))
		{
			facingDirection = -1;
			if (jumpApexPauseActive)
				sprite->changeAnimation(JUMP_APEX_LEFT);
			else if (jumpPastApex)
				sprite->changeAnimation(STAND_LEFT);
			else
				sprite->changeAnimation(JUMP_LEFT);

			posPlayer.x -= currentMoveSpeed;
			glm::ivec2 sideCollisionPos = posPlayer + glm::ivec2(PLAYER_COLLISION_X_OFFSET, PLAYER_MAP_COLLISION_Y_OFFSET);
			glm::ivec2 sideCollisionSize(PLAYER_COLLISION_WIDTH, PLAYER_MAP_COLLISION_HEIGHT);
			if (map->collisionMoveLeft(sideCollisionPos, sideCollisionSize))
				posPlayer.x += currentMoveSpeed;
		}
		else if (Game::instance().getKey(GLFW_KEY_RIGHT))
		{
			facingDirection = 1;
			if (jumpApexPauseActive)
				sprite->changeAnimation(JUMP_APEX_RIGHT);
			else if (jumpPastApex)
				sprite->changeAnimation(STAND_RIGHT);
			else
				sprite->changeAnimation(JUMP_RIGHT);

			posPlayer.x += currentMoveSpeed;
			glm::ivec2 sideCollisionPos = posPlayer + glm::ivec2(PLAYER_COLLISION_X_OFFSET, PLAYER_MAP_COLLISION_Y_OFFSET);
			glm::ivec2 sideCollisionSize(PLAYER_COLLISION_WIDTH, PLAYER_MAP_COLLISION_HEIGHT);
			if (map->collisionMoveRight(sideCollisionPos, sideCollisionSize))
				posPlayer.x -= currentMoveSpeed;
		}
		else
		{
			if (jumpApexPauseActive)
			{
				if (facingDirection < 0) sprite->changeAnimation(JUMP_APEX_LEFT);
				else                     sprite->changeAnimation(JUMP_APEX_RIGHT);
			}
			else if (jumpPastApex)
			{
				setStandAnimationByFacing();
			}
		}

		if (!jumpPastApex)
		{
		jumpAngle += JUMP_ANGLE_STEP;

		if (jumpAngle >= 90)
		{
			jumpAngle = 90;
			jumpPastApex = true;
			jumpApexPauseActive = true;
			jumpApexPauseTimerMs = PLAYER_SPECIAL_JUMP_APEX_PAUSE_MS;
			posPlayer.y = startY - jumpHeight;

			if (facingDirection < 0) sprite->changeAnimation(JUMP_APEX_LEFT);
			else                     sprite->changeAnimation(JUMP_APEX_RIGHT);
		}
		else
		{
			posPlayer.y = int(startY - jumpHeight * sin(3.14159f * jumpAngle / 180.f));

			if (posPlayer.y < 0)
				posPlayer.y = 0;
		}
		}
		else
		{
			if (jumpApexPauseActive)
			{
				jumpApexPauseTimerMs -= deltaTime;
				if (jumpApexPauseTimerMs <= 0)
				{
					jumpApexPauseActive = false;
					setStandAnimationByFacing();
				}
			}

			posPlayer.y += PLAYER_SPECIAL_JUMP_FALL_STEP;

				int hitboxY = posPlayer.y + PLAYER_MAP_COLLISION_Y_OFFSET;
				glm::ivec2 verticalCollisionPos = posPlayer + glm::ivec2(
					PLAYER_COLLISION_X_OFFSET,
					PLAYER_MAP_COLLISION_Y_OFFSET
				);

				if (map->collisionMoveDown(verticalCollisionPos, verticalCollisionSize,
					&hitboxY, isOnOrAboveTopOfVine(FALL_STEP)))
				{
					posPlayer.y = hitboxY - PLAYER_MAP_COLLISION_Y_OFFSET;
					bSpecialJumping = false;
					jumpApexPauseActive = false;
					jumpApexPauseTimerMs = 0;
					jumpPastApex = false;
					wasOnTile136 = false;
					setStandAnimationByFacing();
				}
			}

		int mapWidthPixels = map->getMapWidth() * map->getTileSize();
		int mapHeightPixels = map->getMapHeight() * map->getTileSize();

		if (posPlayer.x < 0) posPlayer.x = 0;
		if (posPlayer.y < 0) posPlayer.y = 0;
		if (posPlayer.x > mapWidthPixels - PLAYER_WIDTH)  posPlayer.x = mapWidthPixels - PLAYER_WIDTH;
		if (posPlayer.y > mapHeightPixels - PLAYER_HEIGHT) posPlayer.y = mapHeightPixels - PLAYER_HEIGHT;

		sprite->setPosition(glm::vec2(
			float(tileMapDispl.x + posPlayer.x),
			float(tileMapDispl.y + posPlayer.y)
		));
		return;
	}
	// Detección tile especial — solo cuando no estamos saltando
	int tileX = (posPlayer.x + PLAYER_WIDTH / 2) / map->getTileSize();
	int tileY = (posPlayer.y + PLAYER_HEIGHT) / map->getTileSize();
	int tileValue = map->getTileAt(tileX, tileY);

	bool onTile136Now = (tileValue == 136);

	if (onTile136Now && !wasOnTile136)
	{
		int jumpTiles = 6; // fallback por si acaso
		auto itX = upBlockMap.find(tileX);
		if (itX != upBlockMap.end())
		{
			auto itY = itX->second.find(tileY -1); // tileY es el tile bajo los pies, el bloque está en tileY-1
			if (itY != itX->second.end())
				jumpTiles = itY->second;
		}

		bSpecialJumping = true;
		jumpAngle = 0;
		jumpApexPauseActive = false;
		jumpApexPauseTimerMs = 0;
		jumpPastApex = false;
		startY = posPlayer.y;
		jumpHeight = PLAYER_WIDTH * jumpTiles;
		std::cout << "Salto: startY=" << startY
			<< " jumpHeight=" << jumpHeight
			<< " picoEsperado=" << startY - jumpHeight << std::endl;
		if (facingDirection > 0) sprite->changeAnimation(JUMP_RIGHT);
		else                     sprite->changeAnimation(JUMP_LEFT);
		wasOnTile136 = true;
		return;
	}

	// Resetear wasOnTile136 cuando el player sale del tile
	if (!onTile136Now)
		wasOnTile136 = false;

	MovementIntent intent;
	intent.left = Game::instance().getKey(GLFW_KEY_LEFT);
	intent.right = Game::instance().getKey(GLFW_KEY_RIGHT);
	intent.up = Game::instance().getKey(GLFW_KEY_UP);
	intent.down = Game::instance().getKey(GLFW_KEY_DOWN);

	updateMovementInternal(deltaTime, intent);
}


void Player::updateMovementInternal(int deltaTime, const MovementIntent& intent)
{
	sprite->update(deltaTime);

	if (shooting)
	{
		shootingTimerMs -= deltaTime;
		if (shootingTimerMs <= 0)
		{
			shooting = false;
			setStandAnimationByFacing();
		}
	}

	if (speedBoostTimerMs > 0)
	{
		speedBoostTimerMs -= deltaTime;
		if (speedBoostTimerMs < 0)
			speedBoostTimerMs = 0;
	}

	if (immortalTimerMs > 0)
	{
		immortalTimerMs -= deltaTime;
		if (immortalTimerMs < 0)
			immortalTimerMs = 0;
	}

	renderColor = glm::vec3(1.f, 1.f, 1.f);

	if (speedBoostTimerMs > 0)
		renderColor.b += PLAYER_SPEED_BLUE_BOOST;

	if ((immortalTimerMs > 0) || immortalToggleActive)
	{
		renderColor.r += PLAYER_IMMORTAL_YELLOW_BOOST;
		renderColor.g += PLAYER_IMMORTAL_YELLOW_BOOST;
	}

	int currentMoveSpeed = PLAYER_BASE_SPEED;
	int currentClimbSpeed = PLAYER_CLIMB_BASE_SPEED;

	if (speedBoostTimerMs > 0)
	{
		currentMoveSpeed *= PLAYER_SPEED_BOOST_MULTIPLIER;
		currentClimbSpeed *= PLAYER_SPEED_BOOST_MULTIPLIER;
	}

	int currentClimbHorizontalSpeed = std::max(1, currentMoveSpeed / 4);

	glm::ivec2 sideCollisionSize(PLAYER_COLLISION_WIDTH, PLAYER_MAP_COLLISION_HEIGHT);
	glm::ivec2 verticalCollisionSize(PLAYER_COLLISION_WIDTH, PLAYER_MAP_COLLISION_HEIGHT);

	bool leftPressed = intent.left;
	bool rightPressed = intent.right;
	bool upPressed = intent.up;
	bool downPressed = intent.down;

	auto shouldTreatVineTopAsFloor = [&]() -> bool
		{
			return !downPressed && isOnOrAboveTopOfVine(FALL_STEP);
		};

	auto snapPlayerToGroundIfNeeded = [&](bool vinesAreFloor)
		{
			int hitboxY = posPlayer.y + PLAYER_MAP_COLLISION_Y_OFFSET;
			glm::ivec2 verticalCollisionPos = posPlayer + glm::ivec2(
				PLAYER_COLLISION_X_OFFSET,
				PLAYER_MAP_COLLISION_Y_OFFSET
			);

			if (map->collisionMoveDown(verticalCollisionPos, verticalCollisionSize, &hitboxY, vinesAreFloor))
				posPlayer.y = hitboxY - PLAYER_MAP_COLLISION_Y_OFFSET;
		};

	if (shouldStartClimbing())
	{
		if (!climbingVine)
		{
			climbingVine = true;
					climbedPixelsAccum = 0;
		}
	}

	if (climbingVine)
	{
		int movedPixelsForAnim = 0;
		bool leftVineThisFrame = false;

		if (leftPressed)
		{
			posPlayer.x -= currentClimbHorizontalSpeed;
			movedPixelsForAnim += currentClimbHorizontalSpeed;
			facingDirection = -1;
		}
		else if (rightPressed)
		{
			posPlayer.x += currentClimbHorizontalSpeed;
			movedPixelsForAnim += currentClimbHorizontalSpeed;
			facingDirection = 1;
		}

		if (upPressed)
		{
			posPlayer.y -= currentClimbSpeed;
			movedPixelsForAnim += currentClimbSpeed;
		}
		else if (downPressed && canClimbDown())
		{
			posPlayer.y += currentClimbSpeed;
			movedPixelsForAnim += currentClimbSpeed;
		}

		int mapWidthPixels = map->getMapWidth() * map->getTileSize();
		int mapHeightPixels = map->getMapHeight() * map->getTileSize();

		if (posPlayer.x < 0) posPlayer.x = 0;
		if (posPlayer.y < 0) posPlayer.y = 0;
		if (posPlayer.x > mapWidthPixels - PLAYER_WIDTH) posPlayer.x = mapWidthPixels - PLAYER_WIDTH;
		if (posPlayer.y > mapHeightPixels - PLAYER_HEIGHT) posPlayer.y = mapHeightPixels - PLAYER_HEIGHT;

		const bool stillOnVineAfterMove = isTouchingVine();
		const bool reachedBottomOfVine = downPressed && isStandingOnNormalGround() && !canClimbDown();

		if (reachedBottomOfVine)
		{
			climbingVine = false;
			climbedPixelsAccum = 0;
			snapPlayerToGroundIfNeeded(false);
			setStandAnimationByFacing();
			leftVineThisFrame = true;
		}
		else if (!stillOnVineAfterMove)
		{
			climbingVine = false;
			climbedPixelsAccum = 0;
			if (isOnOrAboveTopOfVine(FALL_STEP) && !downPressed)
				snapPlayerToGroundIfNeeded(true);
			else
				snapPlayerToGroundIfNeeded(false);
			setStandAnimationByFacing();
			leftVineThisFrame = true;
		}
		else
		{
			if (isOnOrAboveTopOfVine(FALL_STEP) && !downPressed)
			{
				climbingVine = false;
				climbedPixelsAccum = 0;
				snapPlayerToGroundIfNeeded(true);
				setStandAnimationByFacing();
			}
			else if (isAtTopOfVine())
				setStandAnimationByFacing();
			else if (movedPixelsForAnim > 0)
				updateClimbAnimation(movedPixelsForAnim);
		}

		sprite->setPosition(glm::vec2(
			float(tileMapDispl.x + posPlayer.x),
			float(tileMapDispl.y + posPlayer.y)
		));

		if ((stillOnVineAfterMove && climbingVine) || leftVineThisFrame)
			return;
	}

	bool movedHorizontally = false;

	if (leftPressed)
	{
		facingDirection = -1;

		if (!shooting && sprite->animation() != MOVE_LEFT)
			sprite->changeAnimation(MOVE_LEFT);

		posPlayer.x -= currentMoveSpeed;
		movedHorizontally = true;

		glm::ivec2 sideCollisionPos = posPlayer + glm::ivec2(
			PLAYER_COLLISION_X_OFFSET,
			PLAYER_MAP_COLLISION_Y_OFFSET
		);

		if (map->collisionMoveLeft(sideCollisionPos, sideCollisionSize))
		{
			bool climbedSlope = false;
			for (int step = 1; step <= SLOPE_STEP_UP; ++step)
			{
				glm::ivec2 steppedPos = posPlayer;
				steppedPos.y -= step;
				glm::ivec2 steppedSidePos = steppedPos + glm::ivec2(
					PLAYER_COLLISION_X_OFFSET,
					PLAYER_MAP_COLLISION_Y_OFFSET
				);

				if (!map->collisionMoveLeft(steppedSidePos, sideCollisionSize))
				{
					posPlayer = steppedPos;
					climbedSlope = true;
					break;
				}
			}

			if (!climbedSlope)
			{
				posPlayer.x += currentMoveSpeed;
				movedHorizontally = false;
				if (!shooting)
					sprite->changeAnimation(STAND_LEFT);
			}
		}
	}
	else if (rightPressed)
	{
		facingDirection = 1;

		if (!shooting && sprite->animation() != MOVE_RIGHT)
			sprite->changeAnimation(MOVE_RIGHT);

		posPlayer.x += currentMoveSpeed;
		movedHorizontally = true;

		glm::ivec2 sideCollisionPos = posPlayer + glm::ivec2(
			PLAYER_COLLISION_X_OFFSET,
			PLAYER_MAP_COLLISION_Y_OFFSET
		);

		if (map->collisionMoveRight(sideCollisionPos, sideCollisionSize))
		{
			bool climbedSlope = false;
			for (int step = 1; step <= SLOPE_STEP_UP; ++step)
			{
				glm::ivec2 steppedPos = posPlayer;
				steppedPos.y -= step;
				glm::ivec2 steppedSidePos = steppedPos + glm::ivec2(
					PLAYER_COLLISION_X_OFFSET,
					PLAYER_MAP_COLLISION_Y_OFFSET
				);

				if (!map->collisionMoveRight(steppedSidePos, sideCollisionSize))
				{
					posPlayer = steppedPos;
					climbedSlope = true;
					break;
				}
			}

			if (!climbedSlope)
			{
				posPlayer.x -= currentMoveSpeed;
				movedHorizontally = false;
				if (!shooting)
					sprite->changeAnimation(STAND_RIGHT);
			}
		}
	}
	else
	{
		if (!shooting)
		{
			if (sprite->animation() == MOVE_LEFT)
				sprite->changeAnimation(STAND_LEFT);
			else if (sprite->animation() == MOVE_RIGHT)
				sprite->changeAnimation(STAND_RIGHT);
		}
	}

	if (movedHorizontally)
		snapPlayerToGroundIfNeeded(shouldTreatVineTopAsFloor());

	posPlayer.y += FALL_STEP;

	int hitboxY = posPlayer.y + PLAYER_MAP_COLLISION_Y_OFFSET;
	glm::ivec2 verticalCollisionPos = posPlayer + glm::ivec2(
		PLAYER_COLLISION_X_OFFSET,
		PLAYER_MAP_COLLISION_Y_OFFSET
	);

	if (map->collisionMoveDown(verticalCollisionPos, verticalCollisionSize, &hitboxY, shouldTreatVineTopAsFloor()))
		posPlayer.y = hitboxY - PLAYER_MAP_COLLISION_Y_OFFSET;

	int mapWidthPixels = map->getMapWidth() * map->getTileSize();
	int mapHeightPixels = map->getMapHeight() * map->getTileSize();

	if (posPlayer.x < 0) posPlayer.x = 0;
	if (posPlayer.y < 0) posPlayer.y = 0;
	if (posPlayer.x > mapWidthPixels - PLAYER_WIDTH) posPlayer.x = mapWidthPixels - PLAYER_WIDTH;
	if (posPlayer.y > mapHeightPixels - PLAYER_HEIGHT) posPlayer.y = mapHeightPixels - PLAYER_HEIGHT;

	sprite->setPosition(glm::vec2(
		float(tileMapDispl.x + posPlayer.x),
		float(tileMapDispl.y + posPlayer.y)
	));
}

void Player::render()
{
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

	if (shaderProgramRef != NULL)
		shaderProgramRef->setUniform4f("color", renderColor.r, renderColor.g, renderColor.b, renderAlpha);

	sprite->render();

	if (shaderProgramRef != NULL)
		shaderProgramRef->setUniform4f("color", 1.f, 1.f, 1.f, 1.f);

	glDisable(GL_BLEND);
}

void Player::setTileMap(TileMap* tileMap)
{
	map = tileMap;
}

glm::ivec2 Player::getPosition() const
{
	return posPlayer;
}

glm::ivec2 Player::getSize() const
{
	return glm::ivec2(TileConfig::Scale(32), TileConfig::Scale(64));
}

int Player::getFacingDirection() const
{
	return facingDirection;
}

void Player::setPosition(const glm::vec2& pos)
{
	posPlayer = pos;

	sprite->setPosition(glm::vec2(
		float(tileMapDispl.x + posPlayer.x),
		float(tileMapDispl.y + posPlayer.y)
	));
}

void Player::setStairsEnterFromLeftAnimation()
{
	if (sprite->animation() != STAIRS_ENTER_FROM_LEFT)
		sprite->changeAnimation(STAIRS_ENTER_FROM_LEFT);
}

void Player::setStairsExitToRightAnimation()
{
	if (sprite->animation() != STAIRS_EXIT_TO_RIGHT)
		sprite->changeAnimation(STAIRS_EXIT_TO_RIGHT);
}

void Player::setStairsEnterFromRightAnimation()
{
	if (sprite->animation() != STAIRS_ENTER_FROM_RIGHT)
		sprite->changeAnimation(STAIRS_ENTER_FROM_RIGHT);
}

void Player::setStairsExitToLeftAnimation()
{
	if (sprite->animation() != STAIRS_EXIT_TO_LEFT)
		sprite->changeAnimation(STAIRS_EXIT_TO_LEFT);
}

void Player::setDoorEnterAnimation()
{
	if (sprite->animation() != DOOR_ENTER)
		sprite->changeAnimation(DOOR_ENTER);
}

void Player::setDoorExitAnimation()
{
	if (sprite->animation() != DOOR_EXIT)
		sprite->changeAnimation(DOOR_EXIT);
}

void Player::setTeleportEnterAnimation()
{
	if (sprite->animation() != TELEPORT_ENTER)
		sprite->changeAnimation(TELEPORT_ENTER);
}

void Player::setTeleportExitAnimation()
{
	if (sprite->animation() != TELEPORT_EXIT)
		sprite->changeAnimation(TELEPORT_EXIT);
}

void Player::setTubeEnterAnimation()
{
	if (sprite->animation() != TUBE_ENTER)
		sprite->changeAnimation(TUBE_ENTER);
}

void Player::setTubeExitAnimation()
{
	if (sprite->animation() != TUBE_EXIT)
		sprite->changeAnimation(TUBE_EXIT);
}

void Player::setIdleRightAnimation()
{
	facingDirection = 1;
	if (sprite->animation() != STAND_RIGHT)
		sprite->changeAnimation(STAND_RIGHT);
}

void Player::setIdleLeftAnimation()
{
	facingDirection = -1;
	if (sprite->animation() != STAND_LEFT)
		sprite->changeAnimation(STAND_LEFT);
}

void Player::setRenderAlpha(float alpha)
{
	renderAlpha = std::max(0.f, std::min(1.f, alpha));
}

void Player::setRenderColor(const glm::vec3& color)
{
	renderColor = color;
}

void Player::resetRenderStyle()
{
	renderAlpha = 1.f;
	renderColor = glm::vec3(1.f, 1.f, 1.f);
}

void Player::activateSpeedBoost(int durationMs)
{
	speedBoostTimerMs = std::max(speedBoostTimerMs, durationMs);
}

void Player::activateImmortal(int durationMs)
{
	immortalTimerMs = std::max(immortalTimerMs, durationMs);
}

bool Player::isImmortal() const
{
	return (immortalTimerMs > 0) || immortalToggleActive;
}

void Player::addBomb()
{
	++bombCount;
}

void Player::addGun()
{
	++gunCount;
}

bool Player::useBomb()
{
	if (bombCount <= 0)
		return false;

	--bombCount;
	return true;
}

bool Player::useGun()
{
	if (gunCount <= 0)
		return false;

	--gunCount;
	return true;
}

int Player::getBombCount() const
{
	return bombCount;
}

int Player::getGunCount() const
{
	return gunCount;
}

void Player::resetPowerupsAndInventory()
{
	speedBoostTimerMs = 0;
	immortalTimerMs = 0;
	bombCount = 0;
	gunCount = 0;
	immortalToggleActive = false;
	shooting = false;
	shootingTimerMs = 0;

	bSpecialJumping = false;
	jumpAngle = 0;
	jumpApexPauseActive = false;
	jumpApexPauseTimerMs = 0;
	jumpPastApex = false;
	startY = 0;
	jumpHeight = 0;
	wasOnTile136 = false;
}

void Player::setImmortalToggle(bool enabled)
{
	immortalToggleActive = enabled;
}

bool Player::isImmortalToggleActive() const
{
	return immortalToggleActive;
}

void Player::startShootAnimation()
{
	shooting = true;
	shootingTimerMs = PLAYER_SHOOT_ANIMATION_MS;

	if (facingDirection < 0)
		sprite->changeAnimation(PLAYER_SHOOT_LEFT);
	else
		sprite->changeAnimation(PLAYER_SHOOT_RIGHT);
}

bool Player::isShooting() const
{
	return shooting;
}

void Player::setUpBlocks(const vector<UpBlockData>& upBlocks)
{
	upBlockMap.clear();
	for (const auto& ub : upBlocks)
		upBlockMap[ub.tilePos.x][ub.tilePos.y] = ub.jumpHeightTiles;
}

int Player::getSpeedBoostTimerMs() const 
{ 
	return speedBoostTimerMs; 
}

int Player::getImmortalTimerMs() const 
{ 
	return immortalTimerMs; 
}
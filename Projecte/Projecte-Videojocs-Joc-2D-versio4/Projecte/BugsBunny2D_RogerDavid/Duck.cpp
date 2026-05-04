#include "Duck.h"

#include <cstdlib>
#include <algorithm>
#include <cmath>
#include <GL/glew.h>
#include "TileConfig.h"

#define DUCK_WIDTH TileConfig::TILE_SIZE
#define DUCK_HEIGHT TileConfig::TILE_SIZE * 2

#define DUCK_COLLISION_WIDTH TileConfig::Scale(20)
#define DUCK_COLLISION_X_OFFSET TileConfig::Scale(6)
#define DUCK_COLLISION_HEIGHT TileConfig::Scale(48)
#define DUCK_COLLISION_Y_OFFSET TileConfig::Scale(16)

#define PLAYER_BASE_SPEED_FOR_DUCK TileConfig::Scale(2)
#define DUCK_PATROL_SPEED (PLAYER_BASE_SPEED_FOR_DUCK * (2.f / 3.f))
#define DUCK_CLIMB_SPEED 1
#define DUCK_SPECIAL_USE_DIVISOR 3
#define DUCK_SPECIAL_COOLDOWN_STEPS 36
#define DUCK_VINE_ATTEMPT_COOLDOWN_MS 1500.f
#define DUCK_VINE_TOP_REUSE_COOLDOWN_MS 3000.f
#define DUCK_TRANSPORT_MARGIN_PX TileConfig::Scale(4)
#define DUCK_CLIMB_ANIM_STEP_PIXELS TileConfig::Scale(8)
#define DUCK_VINE_MIN_OVERLAP_WIDTH TileConfig::Scale (16)
#define DUCK_VINE_TOP_EXIT_TOLERANCE_PX DUCK_CLIMB_SPEED

enum DuckAnims
{
	DUCK_STAND_RIGHT,
	DUCK_STAND_LEFT,
	DUCK_WALK_RIGHT,
	DUCK_WALK_LEFT,
	DUCK_STAIRS_ENTER,
	DUCK_STAIRS_EXIT,
	DUCK_TELEPORT_ENTER,
	DUCK_TELEPORT_EXIT,
	DUCK_TUBE_RIGHT,
	DUCK_TUBE_LEFT,
	DUCK_VINE_CLIMB_0,
	DUCK_VINE_CLIMB_1
};

static glm::ivec2 duckCollisionPosFor(const glm::ivec2& worldPos)
{
	return worldPos + glm::ivec2(DUCK_COLLISION_X_OFFSET, DUCK_COLLISION_Y_OFFSET);
}

static glm::ivec2 duckCollisionSize()
{
	return glm::ivec2(DUCK_COLLISION_WIDTH, DUCK_COLLISION_HEIGHT);
}

static float clamp01(float t)
{
	if (t < 0.f) return 0.f;
	if (t > 1.f) return 1.f;
	return t;
}

static glm::vec2 lerpVec2(const glm::vec2& a, const glm::vec2& b, float t)
{
	return a + (b - a) * t;
}

static glm::ivec2 vec2ToIvec2(const glm::vec2& v)
{
	return glm::ivec2(int(v.x), int(v.y));
}

Duck::Duck()
{
	moveAccumulator = 0.f;
	state = DUCK_STATE_PATROL;
	specialDecisionCooldown = 0;
	pendingTransportDestinationPx = glm::ivec2(0, 0);
	pendingTransportExitDirection = -1;
	transportTimerMs = 0.f;
	transportDurationMs = 0.f;
	activeTransportType = TransportType::Teleport;
	transportFromLeft = true;
	transportOriginVecPx = glm::vec2(0.f);
	transportDestinationVecPx = glm::vec2(0.f);
	teleportSwitched = false;
	stairsPhase = 0;
	stairsPhaseTimerMs = 0.f;
	stairsPhaseDurationMs = 0.f;
	stairsPhaseStartPx = glm::vec2(0.f);
	stairsPhaseEndPx = glm::vec2(0.f);
	tubePhase = 0;
	tubePhaseTimerMs = 0.f;
	tubeFadeDurationMs = 400.f;
	tubeSlideDurationMs = 0.f;
	tubeStartPosPx = glm::vec2(0.f);
	tubeEndPosPx = glm::vec2(0.f);
	renderColor = glm::vec3(1.f, 1.f, 1.f);
	renderAlpha = 1.f;
	movedThisFrame = false;
	vineDirection = 0;
	climbedPixelsAccum = 0;
	climbFrame = 0;
	activeVineColumn = -1;
	lastAttemptedVineColumn = -1;
	vineAttemptCooldownMs = 0.f;
	topVineFloorColumn = -1;
	topVineFloorCooldownMs = 0.f;
}

Duck::~Duck()
{
}

void Duck::init(const glm::ivec2& tileMapPos, ShaderProgram& shaderProgram)
{
	tileMapDispl = tileMapPos;
	shaderProgramRef = &shaderProgram;
	sizeEnemy = glm::ivec2(DUCK_WIDTH, DUCK_HEIGHT);

	moveSpeed = 1;
	direction = -1;
	moveAccumulator = 0.f;
	state = DUCK_STATE_PATROL;
	specialDecisionCooldown = 0;
	pendingTransportDestinationPx = glm::ivec2(0, 0);
	pendingTransportExitDirection = -1;
	transportTimerMs = 0.f;
	transportDurationMs = 0.f;
	activeTransportType = TransportType::Teleport;
	transportFromLeft = true;
	transportOriginVecPx = glm::vec2(0.f);
	transportDestinationVecPx = glm::vec2(0.f);
	teleportSwitched = false;
	stairsPhase = 0;
	stairsPhaseTimerMs = 0.f;
	stairsPhaseDurationMs = 0.f;
	stairsPhaseStartPx = glm::vec2(0.f);
	stairsPhaseEndPx = glm::vec2(0.f);
	tubePhase = 0;
	tubePhaseTimerMs = 0.f;
	tubeFadeDurationMs = 400.f;
	tubeSlideDurationMs = 0.f;
	tubeStartPosPx = glm::vec2(0.f);
	tubeEndPosPx = glm::vec2(0.f);
	resetRenderStyle();
	movedThisFrame = false;
	vineDirection = 0;
	climbedPixelsAccum = 0;
	climbFrame = 0;
	activeVineColumn = -1;
	lastAttemptedVineColumn = -1;
	vineAttemptCooldownMs = 0.f;
	topVineFloorColumn = -1;
	topVineFloorCooldownMs = 0.f;

	spritesheet.loadFromFile("images/BugsBunnySpritesheetComplete.png", TEXTURE_PIXEL_FORMAT_RGBA);

	sprite = Sprite::createSprite(
		sizeEnemy,
		glm::vec2(16.f / 256.f, 32.f / 256.f),
		&spritesheet,
		&shaderProgram
	);

	sprite->setNumberAnimations(12);

	sprite->setAnimationSpeed(DUCK_STAND_RIGHT, 8);
	sprite->addKeyframe(DUCK_STAND_RIGHT, glm::vec2(16.f / 256.f, 96.f / 256.f));

	sprite->setAnimationSpeed(DUCK_STAND_LEFT, 8);
	sprite->addKeyframe(DUCK_STAND_LEFT, glm::vec2(128.f / 256.f, 160.f / 256.f));

	sprite->setAnimationSpeed(DUCK_WALK_RIGHT, 8);
	sprite->addKeyframe(DUCK_WALK_RIGHT, glm::vec2(0.f / 256.f, 96.f / 256.f));
	sprite->addKeyframe(DUCK_WALK_RIGHT, glm::vec2(16.f / 256.f, 96.f / 256.f));
	sprite->addKeyframe(DUCK_WALK_RIGHT, glm::vec2(32.f / 256.f, 96.f / 256.f));
	sprite->addKeyframe(DUCK_WALK_RIGHT, glm::vec2(48.f / 256.f, 96.f / 256.f));

	sprite->setAnimationSpeed(DUCK_WALK_LEFT, 8);
	sprite->addKeyframe(DUCK_WALK_LEFT, glm::vec2(96.f / 256.f, 160.f / 256.f));
	sprite->addKeyframe(DUCK_WALK_LEFT, glm::vec2(112.f / 256.f, 160.f / 256.f));
	sprite->addKeyframe(DUCK_WALK_LEFT, glm::vec2(128.f / 256.f, 160.f / 256.f));
	sprite->addKeyframe(DUCK_WALK_LEFT, glm::vec2(144.f / 256.f, 160.f / 256.f));

	sprite->setAnimationSpeed(DUCK_STAIRS_ENTER, 8);
	sprite->addKeyframe(DUCK_STAIRS_ENTER, glm::vec2(0.f / 256.f, 128.f / 256.f));

	sprite->setAnimationSpeed(DUCK_STAIRS_EXIT, 8);
	sprite->addKeyframe(DUCK_STAIRS_EXIT, glm::vec2(32.f / 256.f, 128.f / 256.f));

	sprite->setAnimationSpeed(DUCK_TELEPORT_ENTER, 8);
	sprite->addKeyframe(DUCK_TELEPORT_ENTER, glm::vec2(64.f / 256.f, 128.f / 256.f));
	sprite->addKeyframe(DUCK_TELEPORT_ENTER, glm::vec2(80.f / 256.f, 128.f / 256.f));
	sprite->addKeyframe(DUCK_TELEPORT_ENTER, glm::vec2(96.f / 256.f, 128.f / 256.f));
	sprite->addKeyframe(DUCK_TELEPORT_ENTER, glm::vec2(112.f / 256.f, 128.f / 256.f));

	sprite->setAnimationSpeed(DUCK_TELEPORT_EXIT, 8);
	sprite->addKeyframe(DUCK_TELEPORT_EXIT, glm::vec2(112.f / 256.f, 128.f / 256.f));
	sprite->addKeyframe(DUCK_TELEPORT_EXIT, glm::vec2(96.f / 256.f, 128.f / 256.f));
	sprite->addKeyframe(DUCK_TELEPORT_EXIT, glm::vec2(80.f / 256.f, 128.f / 256.f));
	sprite->addKeyframe(DUCK_TELEPORT_EXIT, glm::vec2(64.f / 256.f, 128.f / 256.f));

	sprite->setAnimationSpeed(DUCK_TUBE_RIGHT, 8);
	sprite->addKeyframe(DUCK_TUBE_RIGHT, glm::vec2(16.f / 256.f, 96.f / 256.f));

	sprite->setAnimationSpeed(DUCK_TUBE_LEFT, 8);
	sprite->addKeyframe(DUCK_TUBE_LEFT, glm::vec2(128.f / 256.f, 160.f / 256.f));

	// Sprites de enredadera: dos frames entre 0x128y y 32x160y
	sprite->setAnimationSpeed(DUCK_VINE_CLIMB_0, 1);
	sprite->addKeyframe(DUCK_VINE_CLIMB_0, glm::vec2(0.f / 256.f, 128.f / 256.f));

	sprite->setAnimationSpeed(DUCK_VINE_CLIMB_1, 1);
	sprite->addKeyframe(DUCK_VINE_CLIMB_1, glm::vec2(16.f / 256.f, 128.f / 256.f));

	sprite->changeAnimation(DUCK_STAND_LEFT);
	updateSpritePosition();
}

void Duck::render()
{
	if (sprite == NULL || deadFinished)
		return;

	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

	if (shaderProgramRef != NULL)
		shaderProgramRef->setUniform4f("color", renderColor.r, renderColor.g, renderColor.b, renderAlpha);

	sprite->render();

	if (shaderProgramRef != NULL)
		shaderProgramRef->setUniform4f("color", 1.f, 1.f, 1.f, 1.f);

	glDisable(GL_BLEND);
}

void Duck::resetRenderStyle()
{
	renderAlpha = 1.f;
	renderColor = glm::vec3(1.f, 1.f, 1.f);
}

void Duck::setRenderAlpha(float alpha)
{
	renderAlpha = std::max(0.f, std::min(1.f, alpha));
}

void Duck::setStandAnimationByFacing()
{
	if (direction < 0)
	{
		if (sprite->animation() != DUCK_STAND_LEFT)
			sprite->changeAnimation(DUCK_STAND_LEFT);
	}
	else
	{
		if (sprite->animation() != DUCK_STAND_RIGHT)
			sprite->changeAnimation(DUCK_STAND_RIGHT);
	}
}

void Duck::setWalkAnimationByFacing()
{
	if (direction < 0)
	{
		if (sprite->animation() != DUCK_WALK_LEFT)
			sprite->changeAnimation(DUCK_WALK_LEFT);
	}
	else
	{
		if (sprite->animation() != DUCK_WALK_RIGHT)
			sprite->changeAnimation(DUCK_WALK_RIGHT);
	}
}

void Duck::setStairsEnterAnimation()
{
	if (sprite->animation() != DUCK_STAIRS_ENTER)
		sprite->changeAnimation(DUCK_STAIRS_ENTER);
}

void Duck::setStairsExitAnimation()
{
	if (sprite->animation() != DUCK_STAIRS_EXIT)
		sprite->changeAnimation(DUCK_STAIRS_EXIT);
}

void Duck::setTeleportEnterAnimation()
{
	if (sprite->animation() != DUCK_TELEPORT_ENTER)
		sprite->changeAnimation(DUCK_TELEPORT_ENTER);
}

void Duck::setTeleportExitAnimation()
{
	if (sprite->animation() != DUCK_TELEPORT_EXIT)
		sprite->changeAnimation(DUCK_TELEPORT_EXIT);
}

void Duck::setTubeAnimationByFacing()
{
	if (direction < 0)
	{
		if (sprite->animation() != DUCK_TUBE_LEFT)
			sprite->changeAnimation(DUCK_TUBE_LEFT);
	}
	else
	{
		if (sprite->animation() != DUCK_TUBE_RIGHT)
			sprite->changeAnimation(DUCK_TUBE_RIGHT);
	}
}

void Duck::setVineAnimation()
{
	if (climbFrame == 0)
	{
		if (sprite->animation() != DUCK_VINE_CLIMB_0)
			sprite->changeAnimation(DUCK_VINE_CLIMB_0);
	}
	else
	{
		if (sprite->animation() != DUCK_VINE_CLIMB_1)
			sprite->changeAnimation(DUCK_VINE_CLIMB_1);
	}
}

void Duck::updateVineAnimation(int movedPixels)
{
	if (movedPixels > 0)
	{
		climbedPixelsAccum += movedPixels;
		while (climbedPixelsAccum >= DUCK_CLIMB_ANIM_STEP_PIXELS)
		{
			climbedPixelsAccum -= DUCK_CLIMB_ANIM_STEP_PIXELS;
			climbFrame = 1 - climbFrame;
		}
	}

	setVineAnimation();
}

bool Duck::isTouchingVine() const
{
	if (map == NULL)
		return false;

	const int left = posEnemy.x + DUCK_COLLISION_X_OFFSET;
	const int right = left + DUCK_COLLISION_WIDTH - 1;
	const int top = posEnemy.y + DUCK_COLLISION_Y_OFFSET;
	const int bottom = top + DUCK_COLLISION_HEIGHT - 1;

	const int tileSize = map->getTileSize();
	const int x0 = std::max(0, left / tileSize - 1);
	const int x1 = std::min(map->getMapWidth() - 1, right / tileSize + 1);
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

			if (overlapWidth >= DUCK_VINE_MIN_OVERLAP_WIDTH)
				return true;
		}
	}

	return false;
}

void Duck::snapToVineCenter()
{
	if (map == NULL)
		return;

	const int tileSize = map->getTileSize();
	int tileX = activeVineColumn;

	if (tileX < 0)
		tileX = getNearbyVineColumn();

	if (tileX < 0)
		return;

	const int vineCenterX = tileX * tileSize + tileSize / 2;
	posEnemy.x = vineCenterX - DUCK_COLLISION_X_OFFSET - DUCK_COLLISION_WIDTH / 2;
}

bool Duck::canClimbUp() const
{
	if (map == NULL)
		return false;

	if (isTouchingVine())
		return true;

	const int left = posEnemy.x + DUCK_COLLISION_X_OFFSET;
	const int right = left + DUCK_COLLISION_WIDTH - 1;
	const int top = posEnemy.y + DUCK_COLLISION_Y_OFFSET;
	const int tileSize = map->getTileSize();
	const int sampleY = std::max(0, top - 1);
	const int sampleXs[3] = {
		left + 2,
		left + DUCK_COLLISION_WIDTH / 2,
		right - 2
	};

	for (int i = 0; i < 3; ++i)
	{
		if (map->isVineAtWorldPos(sampleXs[i], sampleY))
			return true;
	}

	return false;
}

bool Duck::canClimbDown() const
{
	if (map == NULL)
		return false;

	const int yBelow = posEnemy.y + DUCK_HEIGHT;
	const int left = posEnemy.x + DUCK_COLLISION_X_OFFSET;
	const int right = left + DUCK_COLLISION_WIDTH - 1;
	const int xCenter = left + DUCK_COLLISION_WIDTH / 2;
	const int xLeft = left + 2;
	const int xRight = right - 2;

	return map->isVineAtWorldPos(xCenter, yBelow) ||
		map->isVineAtWorldPos(xLeft, yBelow) ||
		map->isVineAtWorldPos(xRight, yBelow);
}

bool Duck::getTopVineTopWorldY(int& outTopWorldY) const
{
	if (map == NULL || !isTouchingVine())
		return false;

	const int tileSize = map->getTileSize();
	const int left = posEnemy.x + DUCK_COLLISION_X_OFFSET;
	const int right = left + DUCK_COLLISION_WIDTH - 1;
	const int top = posEnemy.y + DUCK_COLLISION_Y_OFFSET;
	const int bottom = top + DUCK_COLLISION_HEIGHT - 1;

	const int x0 = std::max(0, left / tileSize - 1);
	const int x1 = std::min(map->getMapWidth() - 1, right / tileSize + 1);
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
			if (overlapWidth < DUCK_VINE_MIN_OVERLAP_WIDTH)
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

bool Duck::getTopVineBelowFeetTopWorldY(int& outTopWorldY) const
{
	if (map == NULL)
		return false;

	const int tileSize = map->getTileSize();
	const int yBelow = posEnemy.y + DUCK_HEIGHT;
	const int left = posEnemy.x + DUCK_COLLISION_X_OFFSET;
	const int right = left + DUCK_COLLISION_WIDTH - 1;
	const int sampleXs[3] = {
		left + 2,
		left + DUCK_COLLISION_WIDTH / 2,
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

bool Duck::getVineTopWorldYForColumn(int vineColumn, int& outTopWorldY) const
{
	if (map == NULL || vineColumn < 0 || vineColumn >= map->getMapWidth())
		return false;

	for (int y = 0; y < map->getMapHeight(); ++y)
	{
		if (map->isVineTile(vineColumn, y) && !map->isVineTile(vineColumn, y - 1))
		{
			outTopWorldY = y * map->getTileSize();
			return true;
		}
	}

	return false;
}

bool Duck::isAtTopOfVine() const
{
	int vineTopWorldY;
	if (getTopVineBelowFeetTopWorldY(vineTopWorldY))
		return posEnemy.y + DUCK_HEIGHT <= vineTopWorldY;
	if (getTopVineTopWorldY(vineTopWorldY))
		return posEnemy.y + DUCK_HEIGHT <= vineTopWorldY;
	return false;
}

bool Duck::isOnOrAboveTopOfVine(int tolerancePixels) const
{
	int vineTopWorldY;
	if (getTopVineBelowFeetTopWorldY(vineTopWorldY))
		return posEnemy.y + DUCK_HEIGHT <= vineTopWorldY + tolerancePixels;
	if (getTopVineTopWorldY(vineTopWorldY))
		return posEnemy.y + DUCK_HEIGHT <= vineTopWorldY + tolerancePixels;
	return false;
}

void Duck::snapDuckToGroundIfNeeded(bool vinesAreFloor)
{
	if (map == NULL)
		return;

	int hitboxY = posEnemy.y + DUCK_COLLISION_Y_OFFSET;
	glm::ivec2 verticalCollisionPos = posEnemy + glm::ivec2(DUCK_COLLISION_X_OFFSET, DUCK_COLLISION_Y_OFFSET);
	glm::ivec2 verticalCollisionSize(DUCK_COLLISION_WIDTH, DUCK_COLLISION_HEIGHT);

	if (map->collisionMoveDown(verticalCollisionPos, verticalCollisionSize, &hitboxY, vinesAreFloor))
		posEnemy.y = hitboxY - DUCK_COLLISION_Y_OFFSET;
}

int Duck::getCurrentVineColumn() const
{
	if (map == NULL)
		return -1;

	const int tileSize = map->getTileSize();
	const int hitboxCenterX = posEnemy.x + DUCK_COLLISION_X_OFFSET + DUCK_COLLISION_WIDTH / 2;
	return hitboxCenterX / tileSize;
}

int Duck::getNearbyVineColumn() const
{
	if (map == NULL)
		return -1;

	const int left = posEnemy.x + DUCK_COLLISION_X_OFFSET;
	const int right = left + DUCK_COLLISION_WIDTH - 1;
	const int top = posEnemy.y + DUCK_COLLISION_Y_OFFSET;
	const int bottom = top + DUCK_COLLISION_HEIGHT - 1;
	const int tileSize = map->getTileSize();
	const int x0 = std::max(0, left / tileSize - 1);
	const int x1 = std::min(map->getMapWidth() - 1, right / tileSize + 1);
	const int y0 = std::max(0, top / tileSize - 1);
	const int y1 = std::min(map->getMapHeight() - 1, bottom / tileSize + 1);
	const int hitboxCenterX = left + DUCK_COLLISION_WIDTH / 2;

	int bestColumn = -1;
	int bestScore = 1 << 30;

	for (int y = y0; y <= y1; ++y)
	{
		for (int x = x0; x <= x1; ++x)
		{
			if (!map->isVineTile(x, y))
				continue;
			const int vineCenterX = x * tileSize + tileSize / 2;
			const int score = std::abs(vineCenterX - hitboxCenterX);
			if (score < bestScore)
			{
				bestScore = score;
				bestColumn = x;
			}
		}
	}

	if (bestColumn >= 0)
		return bestColumn;

	const int yBelow = posEnemy.y + DUCK_HEIGHT;
	const int sampleXs[3] = { left + 2, left + DUCK_COLLISION_WIDTH / 2, right - 2 };
	for (int i = 0; i < 3; ++i)
	{
		const int tileX = sampleXs[i] / tileSize;
		const int tileY = yBelow / tileSize;
		if (map->isVineTile(tileX, tileY))
			return tileX;
	}

	return getCurrentVineColumn();
}

bool Duck::tryExitVineAtTop()
{
	if (map == NULL)
		return false;

	const int tileSize = map->getTileSize();
	int dirs[2] = { direction, -direction };
	if (dirs[0] == 0)
		dirs[0] = -1;
	if (dirs[1] == 0)
		dirs[1] = 1;

	for (int i = 0; i < 2; ++i)
	{
		const int dir = dirs[i];
		for (int offset = moveSpeed; offset <= tileSize; ++offset)
		{
			glm::ivec2 candidate = posEnemy;
			candidate.x += dir * offset;

			glm::ivec2 collisionPos = duckCollisionPosFor(candidate);
			glm::ivec2 collisionSize = duckCollisionSize();

			bool blocked = (dir < 0)
				? map->collisionMoveLeft(collisionPos, collisionSize)
				: map->collisionMoveRight(collisionPos, collisionSize);
			if (blocked)
				continue;

			int snappedHitboxY = collisionPos.y;
			if (!map->collisionMoveDown(collisionPos, collisionSize, &snappedHitboxY, true))
				continue;

			candidate.y = snappedHitboxY - DUCK_COLLISION_Y_OFFSET;
			posEnemy = candidate;
			direction = dir;
			movedThisFrame = true;
			return true;
		}
	}

	return false;
}

void Duck::startVineAttemptCooldown(int vineColumn, float cooldownMs, const char* reason)
{
	lastAttemptedVineColumn = vineColumn;
	vineAttemptCooldownMs = cooldownMs;
}

void Duck::clearVineAttemptCooldownIfExpired()
{
	if (vineAttemptCooldownMs > 0.f)
		return;

	lastAttemptedVineColumn = -1;
	vineAttemptCooldownMs = 0.f;
}

bool Duck::shouldTreatVineTopAsFloor() const
{
	if (map == NULL || topVineFloorColumn < 0 || topVineFloorCooldownMs <= 0.f)
		return false;

	const int tileSize = map->getTileSize();
	const int hitboxCenterX = posEnemy.x + DUCK_COLLISION_X_OFFSET + DUCK_COLLISION_WIDTH / 2;
	const int currentColumn = hitboxCenterX / tileSize;
	if (currentColumn != topVineFloorColumn)
		return false;

	int vineTopWorldY = 0;
	if (!getVineTopWorldYForColumn(topVineFloorColumn, vineTopWorldY))
		return false;

	const int feetY = posEnemy.y + DUCK_HEIGHT;
	return feetY >= vineTopWorldY - 2 && feetY <= vineTopWorldY + TileConfig::Scale(8);
}

void Duck::enterVineTopCooldown()
{
	const int vineColumn = (activeVineColumn >= 0) ? activeVineColumn : getNearbyVineColumn();
	if (vineColumn < 0)
		return;

	topVineFloorColumn = vineColumn;
	topVineFloorCooldownMs = DUCK_VINE_TOP_REUSE_COOLDOWN_MS;
	startVineAttemptCooldown(vineColumn, DUCK_VINE_TOP_REUSE_COOLDOWN_MS, "reached_top");
}

void Duck::updateAnimationState(int deltaTime)
{
	(void)deltaTime;
	if (sprite == NULL || state == DUCK_STATE_USING_TRANSPORT)
		return;

	if (state == DUCK_STATE_CLIMBING)
	{
		setVineAnimation();
		return;
	}

	if (movedThisFrame)
		setWalkAnimationByFacing();
	else
		setStandAnimationByFacing();
}

bool Duck::tryStepForwardOffEdge(int dir)
{
	if (map == NULL)
		return false;

	glm::ivec2 candidate = posEnemy;
	candidate.x += dir * moveSpeed;

	const int tileSize = map->getTileSize();
	const int mapWidthPixels = map->getMapWidth() * tileSize;
	if (candidate.x < 0 || candidate.x > mapWidthPixels - sizeEnemy.x)
		return false;

	glm::ivec2 collisionPos = duckCollisionPosFor(candidate);
	glm::ivec2 collisionSize = duckCollisionSize();

	bool blocked = (dir < 0)
		? map->collisionMoveLeft(collisionPos, collisionSize)
		: map->collisionMoveRight(collisionPos, collisionSize);
	if (blocked)
		return false;

	int snappedHitboxY = collisionPos.y;
	if (map->collisionMoveDown(collisionPos, collisionSize, &snappedHitboxY, false) && snappedHitboxY == collisionPos.y)
		return false;

	posEnemy.x = candidate.x;
	movedThisFrame = true;
	return true;
}

void Duck::applyGravityStep()
{
	if (map == NULL)
		return;

	glm::ivec2 collisionPos = duckCollisionPosFor(posEnemy);
	glm::ivec2 collisionSize = duckCollisionSize();

	int snappedHitboxY = collisionPos.y;
	if (map->collisionMoveDown(collisionPos, collisionSize, &snappedHitboxY, shouldTreatVineTopAsFloor()))
	{
		const int snappedWorldY = snappedHitboxY - DUCK_COLLISION_Y_OFFSET;
		if (snappedWorldY < posEnemy.y)
			posEnemy.y = snappedWorldY;
		else if (snappedWorldY > posEnemy.y)
		{
			posEnemy.y += 1;
			movedThisFrame = true;
		}
	}
	else
	{
		posEnemy.y += 1;
		movedThisFrame = true;
	}
}

void Duck::advancePatrol()
{
	if (map == NULL)
		return;

	glm::ivec2 nextPos = posEnemy;
	nextPos.x += direction * moveSpeed;

	const int tileSize = map->getTileSize();
	const int mapWidthPixels = map->getMapWidth() * tileSize;
	if (nextPos.x < 0 || nextPos.x > mapWidthPixels - sizeEnemy.x)
	{
		direction = -direction;
		return;
	}

	glm::ivec2 collisionPos = duckCollisionPosFor(nextPos);
	glm::ivec2 collisionSize = duckCollisionSize();

	bool blocked = (direction < 0)
		? map->collisionMoveLeft(collisionPos, collisionSize)
		: map->collisionMoveRight(collisionPos, collisionSize);

	if (!blocked)
	{
		int snappedHitboxY = collisionPos.y;
		if (map->collisionMoveDown(collisionPos, collisionSize, &snappedHitboxY, shouldTreatVineTopAsFloor()))
		{
			posEnemy = nextPos;
			posEnemy.y = snappedHitboxY - DUCK_COLLISION_Y_OFFSET;
			movedThisFrame = true;
			return;
		}
	}

	// Si delante no hay suelo, gira y no se tira.
	// Las tiles diagonales siguen funcionando porque collisionMoveDown(...)
	// sí detecta suelo y ajusta la Y al avanzar sobre ellas.
	direction = -direction;
}

bool Duck::tryStartVineClimb()
{
	if (map == NULL)
		return false;

	const bool canUp = canClimbUp();
	const bool canDown = canClimbDown();
	if (!canUp && !canDown)
		return false;

	const int vineColumn = getNearbyVineColumn();
	if (vineColumn >= 0 && vineColumn == lastAttemptedVineColumn && vineAttemptCooldownMs > 0.f)
		return false;

	const int randomValue = std::rand() % DUCK_SPECIAL_USE_DIVISOR;

	startVineAttemptCooldown(vineColumn, DUCK_VINE_ATTEMPT_COOLDOWN_MS, "attempt");

	if (randomValue != 0)
	{
		specialDecisionCooldown = DUCK_SPECIAL_COOLDOWN_STEPS;
		return false;
	}

	activeVineColumn = vineColumn;

	if (canUp && canDown)
	{
		int vineTopWorldY = 0;
		const bool enteringFromTop = getTopVineBelowFeetTopWorldY(vineTopWorldY) &&
			(posEnemy.y + DUCK_HEIGHT <= vineTopWorldY + DUCK_CLIMB_SPEED * 2);
		vineDirection = enteringFromTop ? 1 : -1;
	}
	else if (canUp)
		vineDirection = -1;
	else
		vineDirection = 1;

	snapToVineCenter();
	if (vineDirection > 0)
	{
		int vineTopWorldY = 0;
		if (getVineTopWorldYForColumn(activeVineColumn, vineTopWorldY))
		{
			const int topStandingY = vineTopWorldY - DUCK_HEIGHT;
			if (std::abs(posEnemy.y - topStandingY) <= DUCK_CLIMB_SPEED + 2)
				posEnemy.y = topStandingY;
		}
	}
	climbedPixelsAccum = 0;
	climbFrame = 0;
	state = DUCK_STATE_CLIMBING;
	setVineAnimation();
	movedThisFrame = false;
	specialDecisionCooldown = DUCK_SPECIAL_COOLDOWN_STEPS;
	return true;
}

void Duck::updateClimb()
{
	if (map == NULL)
		return;

	snapToVineCenter();

	bool canContinue = (vineDirection < 0) ? canClimbUp() : canClimbDown();
	if (!canContinue && !isTouchingVine())
	{
		state = DUCK_STATE_PATROL;
		vineDirection = 0;
		activeVineColumn = -1;
		climbedPixelsAccum = 0;
		setStandAnimationByFacing();
		return;
	}

	int movedPixels = 0;
	if (vineDirection < 0)
	{
		if (canClimbUp())
		{
			posEnemy.y -= DUCK_CLIMB_SPEED;
			movedPixels = DUCK_CLIMB_SPEED;
			movedThisFrame = true;
		}
	}
	else if (canClimbDown())
	{
		posEnemy.y += DUCK_CLIMB_SPEED;
		movedPixels = DUCK_CLIMB_SPEED;
		movedThisFrame = true;
	}

	if (movedPixels > 0)
		updateVineAnimation(movedPixels);
	else
		setVineAnimation();

	snapToVineCenter();

	if (vineDirection < 0 && isOnOrAboveTopOfVine(DUCK_VINE_TOP_EXIT_TOLERANCE_PX))
	{
		int vineTopWorldY = 0;
		if (getVineTopWorldYForColumn(activeVineColumn, vineTopWorldY))
			posEnemy.y = vineTopWorldY - DUCK_HEIGHT;

		state = DUCK_STATE_PATROL;
		vineDirection = 0;
		climbedPixelsAccum = 0;
		enterVineTopCooldown();
		if (!tryExitVineAtTop())
			snapDuckToGroundIfNeeded(true);
		activeVineColumn = -1;
		setStandAnimationByFacing();
		return;
	}

	const bool stillTouching = isTouchingVine();
	const bool canStillContinue = (vineDirection < 0) ? canClimbUp() : canClimbDown();

	if (!stillTouching || !canStillContinue)
	{
		const bool wasClimbingUp = (vineDirection < 0);
		const bool reachedTop = wasClimbingUp && isOnOrAboveTopOfVine(DUCK_VINE_TOP_EXIT_TOLERANCE_PX);
		if (reachedTop)
		{
			int vineTopWorldY = 0;
			if (getVineTopWorldYForColumn(activeVineColumn, vineTopWorldY))
				posEnemy.y = vineTopWorldY - DUCK_HEIGHT;
		}

		state = DUCK_STATE_PATROL;
		vineDirection = 0;
		climbedPixelsAccum = 0;
		if (reachedTop)
			enterVineTopCooldown();
		if (!(reachedTop && tryExitVineAtTop()))
			snapDuckToGroundIfNeeded(reachedTop || shouldTreatVineTopAsFloor());
		activeVineColumn = -1;
		setStandAnimationByFacing();
	}
}

float Duck::getTransportDurationMs(const TransportData& transport) const
{
	switch (transport.type)
	{
	case TransportType::Teleport:
		return 2000.f;
	case TransportType::Escaleras:
		return 500.f;
	case TransportType::Tube:
	{
		int dx = std::abs(transport.tilePosA.x - transport.tilePosB.x);
		int dy = std::abs(transport.tilePosA.y - transport.tilePosB.y);
		int tilesMoved = dx + dy;
		return (0.5f + 0.15f * float(tilesMoved)) * 1000.f;
	}
	default:
		return 500.f;
	}
}

void Duck::updateTransportUse(int deltaTime)
{
	if (activeTransportType == TransportType::Escaleras)
	{
		stairsPhaseTimerMs += float(deltaTime);
		float t = clamp01(stairsPhaseDurationMs > 0.f ? stairsPhaseTimerMs / stairsPhaseDurationMs : 1.f);

		if (stairsPhase == 1)
		{
			setStairsEnterAnimation();
			posEnemy = vec2ToIvec2(lerpVec2(stairsPhaseStartPx, stairsPhaseEndPx, t));
			if (t >= 1.f)
			{
				posEnemy = vec2ToIvec2(transportDestinationVecPx);
				setStairsExitAnimation();
				stairsPhase = 2;
				stairsPhaseTimerMs = 0.f;
				stairsPhaseDurationMs = transportDurationMs * 0.5f;
				stairsPhaseStartPx = glm::vec2(float(posEnemy.x), float(posEnemy.y));
				stairsPhaseEndPx = stairsPhaseStartPx + glm::vec2(transportFromLeft ? 0.2f * map->getTileSize() : -0.2f * map->getTileSize(), 0.f);
			}
			return;
		}

		if (stairsPhase == 2)
		{
			setStairsExitAnimation();
			posEnemy = vec2ToIvec2(lerpVec2(stairsPhaseStartPx, stairsPhaseEndPx, t));
			if (t >= 1.f)
			{
				posEnemy = vec2ToIvec2(stairsPhaseEndPx);
				direction = transportFromLeft ? 1 : -1;
				setStandAnimationByFacing();
				resetRenderStyle();
				state = DUCK_STATE_PATROL;
				specialDecisionCooldown = DUCK_SPECIAL_COOLDOWN_STEPS;
				transportTimerMs = 0.f;
				transportDurationMs = 0.f;
			}
			return;
		}
	}

	if (activeTransportType == TransportType::Teleport)
	{
		transportTimerMs += float(deltaTime);
		float halfDuration = transportDurationMs * 0.5f;

		if (!teleportSwitched)
		{
			float t = clamp01(halfDuration > 0.f ? transportTimerMs / halfDuration : 1.f);
			setTeleportEnterAnimation();
			setRenderAlpha(1.f - t);

			if (t >= 1.f)
			{
				posEnemy = vec2ToIvec2(transportDestinationVecPx);
				setTeleportExitAnimation();
				setRenderAlpha(0.f);
				teleportSwitched = true;
				transportTimerMs = 0.f;
			}
		}
		else
		{
			float t = clamp01(halfDuration > 0.f ? transportTimerMs / halfDuration : 1.f);
			setTeleportExitAnimation();
			setRenderAlpha(t);

			if (t >= 1.f)
			{
				resetRenderStyle();
				direction = pendingTransportExitDirection;
				setStandAnimationByFacing();
				state = DUCK_STATE_PATROL;
				specialDecisionCooldown = DUCK_SPECIAL_COOLDOWN_STEPS;
				transportTimerMs = 0.f;
				transportDurationMs = 0.f;
			}
		}
		return;
	}

	if (activeTransportType == TransportType::Tube)
	{
		tubePhaseTimerMs += float(deltaTime);

		if (tubePhase == 1)
		{
			float t = clamp01(tubeFadeDurationMs > 0.f ? tubePhaseTimerMs / tubeFadeDurationMs : 1.f);
			float alpha = 1.f - 0.8f * t;
			setTubeAnimationByFacing();
			posEnemy = vec2ToIvec2(tubeStartPosPx);
			setRenderAlpha(alpha);
			if (t >= 1.f)
			{
				if (tubeSlideDurationMs > 0.f)
				{
					tubePhase = 2;
					tubePhaseTimerMs = 0.f;
				}
				else
				{
					tubePhase = 3;
					tubePhaseTimerMs = 0.f;
					posEnemy = vec2ToIvec2(tubeEndPosPx);
					setTubeAnimationByFacing();
					setRenderAlpha(0.2f);
				}
			}
			return;
		}

		if (tubePhase == 2)
		{
			float t = clamp01(tubeSlideDurationMs > 0.f ? tubePhaseTimerMs / tubeSlideDurationMs : 1.f);
			posEnemy = vec2ToIvec2(lerpVec2(tubeStartPosPx, tubeEndPosPx, t));
			setRenderAlpha(0.2f);
			setTubeAnimationByFacing();
			if (t >= 1.f)
			{
				tubePhase = 3;
				tubePhaseTimerMs = 0.f;
				posEnemy = vec2ToIvec2(tubeEndPosPx);
			}
			return;
		}

		if (tubePhase == 3)
		{
			float t = clamp01(tubeFadeDurationMs > 0.f ? tubePhaseTimerMs / tubeFadeDurationMs : 1.f);
			float alpha = 0.2f + 0.8f * t;
			setTubeAnimationByFacing();
			posEnemy = vec2ToIvec2(tubeEndPosPx);
			setRenderAlpha(alpha);
			if (t >= 1.f)
			{
				resetRenderStyle();
				direction = pendingTransportExitDirection;
				setStandAnimationByFacing();
				state = DUCK_STATE_PATROL;
				specialDecisionCooldown = DUCK_SPECIAL_COOLDOWN_STEPS;
				transportTimerMs = 0.f;
				transportDurationMs = 0.f;
			}
			return;
		}
	}

	transportTimerMs += float(deltaTime);
	if (transportTimerMs >= transportDurationMs)
	{
		posEnemy = pendingTransportDestinationPx;
		resetRenderStyle();
		direction = pendingTransportExitDirection;
		setStandAnimationByFacing();
		state = DUCK_STATE_PATROL;
		specialDecisionCooldown = DUCK_SPECIAL_COOLDOWN_STEPS;
	}
}

void Duck::update(int deltaTime, std::vector<Bullet*>& bullets)
{
	(void)bullets;
	movedThisFrame = false;

	if (sprite != NULL)
		sprite->update(deltaTime);

	if (updateDeathExplosion(deltaTime))
		return;

	if (vineAttemptCooldownMs > 0.f)
	{
		vineAttemptCooldownMs -= float(deltaTime);
		if (vineAttemptCooldownMs <= 0.f)
			clearVineAttemptCooldownIfExpired();
	}

	if (topVineFloorCooldownMs > 0.f)
	{
		topVineFloorCooldownMs -= float(deltaTime);
		if (topVineFloorCooldownMs <= 0.f)
		{
			topVineFloorCooldownMs = 0.f;
			topVineFloorColumn = -1;
		}
	}

	if (state == DUCK_STATE_USING_TRANSPORT)
	{
		updateTransportUse(deltaTime);
		clampToMap();
		updateSpritePosition();
		return;
	}

	if (state == DUCK_STATE_CLIMBING)
	{
		moveAccumulator += DUCK_PATROL_SPEED;
		while (moveAccumulator >= 1.f)
		{
			updateClimb();
			moveAccumulator -= 1.f;
			if (state != DUCK_STATE_CLIMBING)
				break;
		}

		updateAnimationState(deltaTime);
		clampToMap();
		updateSpritePosition();
		return;
	}

	moveAccumulator += DUCK_PATROL_SPEED;
	while (moveAccumulator >= 1.f)
	{
		if (specialDecisionCooldown > 0)
			--specialDecisionCooldown;

		if (!tryStartSpecialMove())
			advancePatrol();

		if (state == DUCK_STATE_PATROL)
			applyGravityStep();
		else if (state == DUCK_STATE_CLIMBING)
			break;

		moveAccumulator -= 1.f;
	}

	updateAnimationState(deltaTime);
	clampToMap();
	updateSpritePosition();
}

bool Duck::tryStartSpecialMove()
{
	if (map == NULL)
		return false;

	if (specialDecisionCooldown > 0)
		return false;

	if (tryUseTransport())
		return true;

	if (tryStartVineClimb())
		return true;

	return false;
}

bool Duck::tryUseTransport()
{
	if (transports == NULL || transports->empty() || map == NULL)
		return false;

	int bestTransportIndex = -1;
	bool bestOnA = false;
	int bestCenterDistance = 1 << 30;

	for (size_t i = 0; i < transports->size(); ++i)
	{
		const TransportData& transport = (*transports)[i];
		bool onA = isNearTransportTile(transport.tilePosA);
		bool onB = isNearTransportTile(transport.tilePosB);
		if (!onA && !onB)
			continue;

		const int tileSize = map->getTileSize();
		const int duckCenterX = posEnemy.x + sizeEnemy.x / 2;
		auto distanceToCenter = [&](const glm::ivec2& tilePos) -> int
			{
				const int tileCenterX = tilePos.x * tileSize + tileSize / 2;
				return std::abs(duckCenterX - tileCenterX);
			};

		if (onA)
		{
			const int dist = distanceToCenter(transport.tilePosA);
			if (dist < bestCenterDistance)
			{
				bestCenterDistance = dist;
				bestTransportIndex = int(i);
				bestOnA = true;
			}
		}
		if (onB)
		{
			const int dist = distanceToCenter(transport.tilePosB);
			if (dist < bestCenterDistance)
			{
				bestCenterDistance = dist;
				bestTransportIndex = int(i);
				bestOnA = false;
			}
		}
	}

	if (bestTransportIndex < 0)
		return false;

	const int randomValue = std::rand() % DUCK_SPECIAL_USE_DIVISOR;
	if (randomValue != 0)
	{
		specialDecisionCooldown = DUCK_SPECIAL_COOLDOWN_STEPS;
		return false;
	}

	const TransportData& transport = (*transports)[bestTransportIndex];
	const glm::ivec2 originTile = bestOnA ? transport.tilePosA : transport.tilePosB;
	const glm::ivec2 destinationTile = bestOnA ? transport.tilePosB : transport.tilePosA;
	const int tileSize = map->getTileSize();

	pendingTransportDestinationPx = glm::ivec2(destinationTile.x * tileSize, destinationTile.y * tileSize);
	pendingTransportExitDirection = (destinationTile.x >= originTile.x) ? 1 : -1;
	transportTimerMs = 0.f;
	transportDurationMs = getTransportDurationMs(transport);
	activeTransportType = transport.type;
	transportFromLeft = (originTile.x < destinationTile.x);
	transportOriginVecPx = glm::vec2(float(posEnemy.x), float(posEnemy.y));
	transportDestinationVecPx = glm::vec2(float(pendingTransportDestinationPx.x), float(pendingTransportDestinationPx.y));
	teleportSwitched = false;
	stairsPhase = 0;
	stairsPhaseTimerMs = 0.f;
	stairsPhaseDurationMs = 0.f;
	tubePhase = 0;
	tubePhaseTimerMs = 0.f;
	tubeFadeDurationMs = 400.f;
	tubeSlideDurationMs = 0.f;
	tubeStartPosPx = glm::vec2(0.f);
	tubeEndPosPx = glm::vec2(0.f);
	resetRenderStyle();

	if (activeTransportType == TransportType::Escaleras)
	{
		setStairsEnterAnimation();
		stairsPhase = 1;
		stairsPhaseTimerMs = 0.f;
		stairsPhaseDurationMs = transportDurationMs * 0.5f;
		float centeredX = float(originTile.x * tileSize + (tileSize - sizeEnemy.x) / 2);
		stairsPhaseStartPx = glm::vec2(float(posEnemy.x), float(posEnemy.y));
		stairsPhaseEndPx = glm::vec2(centeredX, float(posEnemy.y));
	}
	else if (activeTransportType == TransportType::Teleport)
	{
		setTeleportEnterAnimation();
		setRenderAlpha(1.f);
	}
	else if (activeTransportType == TransportType::Tube)
	{
		setTubeAnimationByFacing();
		setRenderAlpha(1.f);
		tubePhase = 1;
		tubePhaseTimerMs = 0.f;
		tubeStartPosPx = glm::vec2(float(posEnemy.x), float(posEnemy.y));
		tubeEndPosPx = glm::vec2(float(pendingTransportDestinationPx.x), float(pendingTransportDestinationPx.y));
		float total = transportDurationMs;
		tubeFadeDurationMs = std::min(400.f, total * 0.5f);
		tubeSlideDurationMs = std::max(0.f, total - 2.f * tubeFadeDurationMs);
	}

	state = DUCK_STATE_USING_TRANSPORT;
	specialDecisionCooldown = DUCK_SPECIAL_COOLDOWN_STEPS;
	return true;
}

bool Duck::isNearTransportTile(const glm::ivec2& tilePos) const
{
	if (map == NULL)
		return false;

	const int tileSize = map->getTileSize();
	const int tileCenterX = tilePos.x * tileSize + tileSize / 2;
	const int duckCenterX = posEnemy.x + sizeEnemy.x / 2;
	const int duckTopTileY = posEnemy.y / tileSize;
	if (duckTopTileY != tilePos.y)
		return false;

	return std::abs(duckCenterX - tileCenterX) <= DUCK_TRANSPORT_MARGIN_PX;
}

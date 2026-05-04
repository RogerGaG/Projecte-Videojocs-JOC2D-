#include "Hunter.h"
#include "TileConfig.h"
#include "AudioManager.h"

#define HUNTER_MAX_PIXELS_OUTSIDE_SOLID TileConfig::Scale(18)

enum HunterAnims
{
	HUNTER_STAND_LEFT,
	HUNTER_STAND_RIGHT,
	HUNTER_MOVE_LEFT,
	HUNTER_MOVE_RIGHT,
	HUNTER_SHOOT_LEFT,
	HUNTER_SHOOT_RIGHT
};

Hunter::Hunter()
{
	waitingTurn = false;
	waitTimerMs = 0;
	shootCooldownMs = HUNTER_SHOOT_INTERVAL_MS;
	shooting = false;
	shootingTimerMs = 0;
}

Hunter::~Hunter()
{
}

void Hunter::init(const glm::ivec2& tileMapPos, ShaderProgram& shaderProgram)
{
	tileMapDispl = tileMapPos;
	shaderProgramRef = &shaderProgram;
	sizeEnemy = glm::ivec2(TileConfig::TILE_SIZE, TileConfig::TILE_SIZE * 2);
	moveSpeed = HUNTER_SPEED;
	direction = -1;

	waitingTurn = false;
	waitTimerMs = 0;
	shootCooldownMs = HUNTER_SHOOT_INTERVAL_MS;
	shooting = false;
	shootingTimerMs = 0;

	spritesheet.loadFromFile("images/BugsBunnySpritesheetComplete.png", TEXTURE_PIXEL_FORMAT_RGBA);

	sprite = Sprite::createSprite(
		sizeEnemy,
		glm::vec2(16.f / 256.f, 32.f / 256.f),
		&spritesheet,
		&shaderProgram
	);

	sprite->setNumberAnimations(6);

	sprite->setAnimationSpeed(HUNTER_STAND_RIGHT, 8);
	sprite->addKeyframe(HUNTER_STAND_RIGHT, glm::vec2(16.f / 256.f, 224.f / 256.f));

	sprite->setAnimationSpeed(HUNTER_STAND_LEFT, 8);
	sprite->addKeyframe(HUNTER_STAND_LEFT, glm::vec2(160.f / 256.f, 224.f / 256.f));

	sprite->setAnimationSpeed(HUNTER_MOVE_RIGHT, 8);
	sprite->addKeyframe(HUNTER_MOVE_RIGHT, glm::vec2(0.f / 256.f, 224.f / 256.f));
	sprite->addKeyframe(HUNTER_MOVE_RIGHT, glm::vec2(16.f / 256.f, 224.f / 256.f));
	sprite->addKeyframe(HUNTER_MOVE_RIGHT, glm::vec2(32.f / 256.f, 224.f / 256.f));

	sprite->setAnimationSpeed(HUNTER_MOVE_LEFT, 8);
	sprite->addKeyframe(HUNTER_MOVE_LEFT, glm::vec2(144.f / 256.f, 224.f / 256.f));
	sprite->addKeyframe(HUNTER_MOVE_LEFT, glm::vec2(160.f / 256.f, 224.f / 256.f));
	sprite->addKeyframe(HUNTER_MOVE_LEFT, glm::vec2(176.f / 256.f, 224.f / 256.f));

	// Disparo derecha: 48x, 64x, 80x
	sprite->setAnimationSpeed(HUNTER_SHOOT_RIGHT, 8);
	sprite->addKeyframe(HUNTER_SHOOT_RIGHT, glm::vec2(48.f / 256.f, 224.f / 256.f));
	sprite->addKeyframe(HUNTER_SHOOT_RIGHT, glm::vec2(64.f / 256.f, 224.f / 256.f));
	sprite->addKeyframe(HUNTER_SHOOT_RIGHT, glm::vec2(80.f / 256.f, 224.f / 256.f));

	// Disparo izquierda: 96x, 112x, 128x
	sprite->setAnimationSpeed(HUNTER_SHOOT_LEFT, 8);
	sprite->addKeyframe(HUNTER_SHOOT_LEFT, glm::vec2(96.f / 256.f, 224.f / 256.f));
	sprite->addKeyframe(HUNTER_SHOOT_LEFT, glm::vec2(112.f / 256.f, 224.f / 256.f));
	sprite->addKeyframe(HUNTER_SHOOT_LEFT, glm::vec2(128.f / 256.f, 224.f / 256.f));

	sprite->changeAnimation(HUNTER_MOVE_LEFT);

	updateSpritePosition();
}

void Hunter::update(int deltaTime, std::vector<Bullet*>& bullets)
{
	if (sprite != NULL)
		sprite->update(deltaTime);

	if (updateDeathExplosion(deltaTime))
		return;

	if (shooting)
	{
		shootingTimerMs -= deltaTime;
		setShootAnimation();
		//AudioManager::instance().playSFX("audio/847604__metris__gun-shot-fx.wav");
		if (shootingTimerMs <= 0)
		{
			shooting = false;
			shootCooldownMs = HUNTER_SHOOT_INTERVAL_MS;
			setMoveAnimation();
		}

		updateSpritePosition();
		return;
	}

	shootCooldownMs -= deltaTime;
	if (shootCooldownMs <= 0)
	{
		shooting = true;
		shootingTimerMs = HUNTER_SHOOT_STOP_MS;
		spawnBullet(bullets);
		setShootAnimation();
		AudioManager::instance().playSFX("audio/847604__metris__gun-shot-fx.wav");
		updateSpritePosition();
		return;
	}

	if (waitingTurn)
	{
		waitTimerMs -= deltaTime;
		setStandAnimation();

		if (waitTimerMs <= 0)
		{
			waitingTurn = false;
			direction = -direction;
			setMoveAnimation();
		}

		updateSpritePosition();
		return;
	}

	glm::ivec2 nextPos;
	int snappedY = posEnemy.y;

	if (canMoveHorizontallyWithMargin(direction, HUNTER_MAX_PIXELS_OUTSIDE_SOLID, nextPos, snappedY))
	{
		posEnemy = nextPos;
		posEnemy.y = snappedY;
		setMoveAnimation();
	}
	else
	{
		waitingTurn = true;
		waitTimerMs = ENEMY_TURN_WAIT_MS;
		setStandAnimation();
	}

	clampToMap();
	updateSpritePosition();
}

void Hunter::setStandAnimation()
{
	if (direction < 0)
	{
		if (sprite->animation() != HUNTER_STAND_LEFT)
			sprite->changeAnimation(HUNTER_STAND_LEFT);
	}
	else
	{
		if (sprite->animation() != HUNTER_STAND_RIGHT)
			sprite->changeAnimation(HUNTER_STAND_RIGHT);
	}
}

void Hunter::setMoveAnimation()
{
	if (direction < 0)
	{
		if (sprite->animation() != HUNTER_MOVE_LEFT)
			sprite->changeAnimation(HUNTER_MOVE_LEFT);
	}
	else
	{
		if (sprite->animation() != HUNTER_MOVE_RIGHT)
			sprite->changeAnimation(HUNTER_MOVE_RIGHT);
	}
}

void Hunter::setShootAnimation()
{
	if (direction < 0)
	{
		if (sprite->animation() != HUNTER_SHOOT_LEFT)
			sprite->changeAnimation(HUNTER_SHOOT_LEFT);
	}
	else
	{
		if (sprite->animation() != HUNTER_SHOOT_RIGHT)
			sprite->changeAnimation(HUNTER_SHOOT_RIGHT);
	}
}

void Hunter::spawnBullet(std::vector<Bullet*>& bullets)
{
	if (map == NULL || shaderProgramRef == NULL)
		return;

	Bullet* bullet = new Bullet();
	bullet->init(tileMapDispl, *shaderProgramRef, direction, BulletOwner::Enemy);
	bullet->setTileMap(map);

	glm::ivec2 bulletPos = posEnemy;
	bulletPos.y += TileConfig::TILE_SIZE;

	if (direction < 0)
		bulletPos.x -= TileConfig::TILE_SIZE;
	else
		bulletPos.x += TileConfig::TILE_SIZE;

	bullet->setPosition(glm::vec2(float(bulletPos.x), float(bulletPos.y)));
	bullets.push_back(bullet);
}
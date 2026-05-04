#include "Bird.h"
#include "TileConfig.h"

#define BIRD_MAX_PIXELS_OUTSIDE_SOLID TileConfig::Scale(22)

enum BirdAnims
{
	BIRD_STAND_LEFT,
	BIRD_STAND_RIGHT,
	BIRD_MOVE_LEFT,
	BIRD_MOVE_RIGHT
};

Bird::Bird()
{
	waitingTurn = false;
	waitTimerMs = 0;
}

Bird::~Bird()
{
}

void Bird::init(const glm::ivec2& tileMapPos, ShaderProgram& shaderProgram)
{
	tileMapDispl = tileMapPos;
	shaderProgramRef = &shaderProgram;
	sizeEnemy = glm::ivec2(TileConfig::TILE_SIZE, TileConfig::TILE_SIZE);
	moveSpeed = BIRD_SPEED;
	direction = -1;
	waitingTurn = false;
	waitTimerMs = 0;

	spritesheet.loadFromFile("images/BugsBunnySpritesheetComplete.png", TEXTURE_PIXEL_FORMAT_RGBA);

	sprite = Sprite::createSprite(
		sizeEnemy,
		glm::vec2(16.f / 256.f, 16.f / 256.f),
		&spritesheet,
		&shaderProgram
	);

	sprite->setNumberAnimations(4);

	sprite->setAnimationSpeed(BIRD_STAND_RIGHT, 8);
	sprite->addKeyframe(BIRD_STAND_RIGHT, glm::vec2(176.f / 256.f, 112.f / 256.f));

	sprite->setAnimationSpeed(BIRD_STAND_LEFT, 8);
	sprite->addKeyframe(BIRD_STAND_LEFT, glm::vec2(176.f / 256.f, 144.f / 256.f));

	sprite->setAnimationSpeed(BIRD_MOVE_RIGHT, 8);
	sprite->addKeyframe(BIRD_MOVE_RIGHT, glm::vec2(160.f / 256.f, 112.f / 256.f));
	sprite->addKeyframe(BIRD_MOVE_RIGHT, glm::vec2(176.f / 256.f, 112.f / 256.f));
	sprite->addKeyframe(BIRD_MOVE_RIGHT, glm::vec2(192.f / 256.f, 112.f / 256.f));

	sprite->setAnimationSpeed(BIRD_MOVE_LEFT, 8);
	sprite->addKeyframe(BIRD_MOVE_LEFT, glm::vec2(160.f / 256.f, 144.f / 256.f));
	sprite->addKeyframe(BIRD_MOVE_LEFT, glm::vec2(176.f / 256.f, 144.f / 256.f));
	sprite->addKeyframe(BIRD_MOVE_LEFT, glm::vec2(192.f / 256.f, 144.f / 256.f));

	sprite->changeAnimation(BIRD_MOVE_LEFT);

	updateSpritePosition();
}

void Bird::update(int deltaTime, std::vector<Bullet*>& bullets)
{
	if (sprite != NULL)
		sprite->update(deltaTime);

	if (updateDeathExplosion(deltaTime))
		return;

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

	if (canMoveHorizontallyWithMargin(direction, BIRD_MAX_PIXELS_OUTSIDE_SOLID, nextPos, snappedY))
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

void Bird::setStandAnimation()
{
	if (direction < 0)
	{
		if (sprite->animation() != BIRD_STAND_LEFT)
			sprite->changeAnimation(BIRD_STAND_LEFT);
	}
	else
	{
		if (sprite->animation() != BIRD_STAND_RIGHT)
			sprite->changeAnimation(BIRD_STAND_RIGHT);
	}
}

void Bird::setMoveAnimation()
{
	if (direction < 0)
	{
		if (sprite->animation() != BIRD_MOVE_LEFT)
			sprite->changeAnimation(BIRD_MOVE_LEFT);
	}
	else
	{
		if (sprite->animation() != BIRD_MOVE_RIGHT)
			sprite->changeAnimation(BIRD_MOVE_RIGHT);
	}
}
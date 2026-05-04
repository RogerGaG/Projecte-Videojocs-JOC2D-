#include <GL/glew.h>
#include "Bullet.h"
#include "TileConfig.h"

// Fácil de cambiar
#define BULLET_SPEED TileConfig::Scale(2)
#define BULLET_HITBOX_WIDTH TileConfig::Scale(16)
#define PLAYER_ENEMY_BULLET_HITBOX_WIDTH TileConfig::Scale(28)

enum BulletAnims
{
	BULLET_LEFT,
	BULLET_RIGHT
};

Bullet::Bullet()
{
	sprite = NULL;
	map = NULL;
	shaderProgramRef = NULL;

	tileMapDispl = glm::ivec2(0, 0);
	posBullet = glm::ivec2(0, 0);
	sizeBullet = glm::ivec2(TileConfig::TILE_SIZE, TileConfig::TILE_SIZE);

	direction = 1;
	alive = true;
	bulletOwner = BulletOwner::Enemy;
}

Bullet::~Bullet()
{
	if (sprite != NULL)
		delete sprite;
}

void Bullet::init(const glm::ivec2& tileMapPos, ShaderProgram& shaderProgram, int dir, BulletOwner owner)
{
	tileMapDispl = tileMapPos;
	shaderProgramRef = &shaderProgram;
	direction = (dir < 0) ? -1 : 1;
	alive = true;
	bulletOwner = owner;

	spritesheet.loadFromFile("images/BugsBunnySpritesheetComplete.png", TEXTURE_PIXEL_FORMAT_RGBA);

	sprite = Sprite::createSprite(
		sizeBullet,
		glm::vec2(16.f / 256.f, 16.f / 256.f),
		&spritesheet,
		&shaderProgram
	);

	sprite->setNumberAnimations(2);

	sprite->setAnimationSpeed(BULLET_LEFT, 8);
	sprite->addKeyframe(BULLET_LEFT, glm::vec2(144.f / 256.f, 80.f / 256.f));

	sprite->setAnimationSpeed(BULLET_RIGHT, 8);
	sprite->addKeyframe(BULLET_RIGHT, glm::vec2(160.f / 256.f, 80.f / 256.f));

	if (direction < 0)
		sprite->changeAnimation(BULLET_LEFT);
	else
		sprite->changeAnimation(BULLET_RIGHT);

	updateSpritePosition();
}

void Bullet::update(int deltaTime)
{
	if (!alive || sprite == NULL)
		return;

	sprite->update(deltaTime);

	posBullet.x += direction * BULLET_SPEED;

	if (map != NULL)
	{
		int mapWidthPixels = map->getMapWidth() * map->getTileSize();
		int mapHeightPixels = map->getMapHeight() * map->getTileSize();

		if (posBullet.x < 0 || posBullet.x > mapWidthPixels - sizeBullet.x ||
			posBullet.y < 0 || posBullet.y > mapHeightPixels - sizeBullet.y)
		{
			alive = false;
		}
	}

	updateSpritePosition();
}

void Bullet::render()
{
	if (alive && sprite != NULL)
		sprite->render();
}

void Bullet::setTileMap(TileMap* tileMap)
{
	map = tileMap;
}

void Bullet::setPosition(const glm::vec2& pos)
{
	posBullet = glm::ivec2(int(pos.x), int(pos.y));
	updateSpritePosition();
}

glm::ivec2 Bullet::getPosition() const
{
	return posBullet;
}

glm::ivec2 Bullet::getSize() const
{
	return sizeBullet;
}

bool Bullet::isAlive() const
{
	return alive;
}

void Bullet::destroy()
{
	alive = false;
}

BulletOwner Bullet::getOwner() const
{
	return bulletOwner;
}

bool Bullet::collisionWithRect(const glm::ivec2& rectPos, const glm::ivec2& rectSize) const
{
	if (!alive) return false;

	// Hitbox horizontal central de la bala: 16 px dentro de sus 32 px
	const int bulletOffsetX = (sizeBullet.x - BULLET_HITBOX_WIDTH) / 2;
	const int bulletLeft = posBullet.x + bulletOffsetX;
	const int bulletRight = bulletLeft + BULLET_HITBOX_WIDTH;

	// Hitbox horizontal central del personaje: 28 px dentro de sus 32 px
	const int rectHitboxWidth = PLAYER_ENEMY_BULLET_HITBOX_WIDTH;
	const int rectOffsetX = (rectSize.x - rectHitboxWidth) / 2;
	const int rectLeft = rectPos.x + rectOffsetX;
	const int rectRight = rectLeft + rectHitboxWidth;

	const int bulletTop = posBullet.y;
	const int bulletBottom = posBullet.y + sizeBullet.y;

	const int rectTop = rectPos.y;
	const int rectBottom = rectPos.y + rectSize.y;

	return !(bulletRight <= rectLeft ||
		rectRight <= bulletLeft ||
		bulletBottom <= rectTop ||
		rectBottom <= bulletTop);
}

void Bullet::updateSpritePosition()
{
	if (sprite != NULL)
	{
		sprite->setPosition(glm::vec2(
			float(tileMapDispl.x + posBullet.x),
			float(tileMapDispl.y + posBullet.y)
		));
	}
}
#ifndef _ENEMY_INCLUDE
#define _ENEMY_INCLUDE

#include <vector>
#include <glm/glm.hpp>
#include "Sprite.h"
#include "TileMap.h"
#include "ShaderProgram.h"
#include "Bullet.h"
#include "LevelData.h"
#include "Player.h"
#include "TileConfig.h"

#define DUCK_SPEED 0
#define BIRD_SPEED TileConfig::Scale(1)
#define HUNTER_SPEED TileConfig::Scale(1)

#define ENEMY_TURN_WAIT_MS 2000
#define HUNTER_SHOOT_INTERVAL_MS 5000
#define HUNTER_SHOOT_STOP_MS 400
#define PLAYER_ENEMY_COLLISION_WIDTH TileConfig::Scale(28)
#define ENEMY_EXPLOSION_FRAME_TIME 125


class Enemy
{
public:
	Enemy();
	virtual ~Enemy();

	virtual void init(const glm::ivec2& tileMapPos, ShaderProgram& shaderProgram) = 0;
	virtual void update(int deltaTime, std::vector<Bullet*>& bullets) = 0;
	virtual void render();

	void setTileMap(TileMap* tileMap);
	void setPosition(const glm::vec2& pos);

	glm::ivec2 getPosition() const;
	glm::ivec2 getSize() const;

	bool collisionWithPlayer(const glm::ivec2& playerPos, const glm::ivec2& playerSize) const;
	bool collisionWithRect(const glm::ivec2& rectPos, const glm::ivec2& rectSize) const;

	void startDeathExplosion();
	bool isDeadFinished() const;
	bool isDying() const;

	// Nuevo: contexto para enemigos que persiguen
	virtual void setChaseContext(Player* playerRef, const std::vector<TransportData>* transportsRef);

protected:
	void updateSpritePosition();
	bool canMoveHorizontallyWithMargin(int dir, int maxPixelsOutsideSolid, glm::ivec2& nextPos, int& snappedY) const;
	void clampToMap();

	bool updateDeathExplosion(int deltaTime);

protected:
	glm::ivec2 tileMapDispl;
	glm::ivec2 posEnemy;
	glm::ivec2 sizeEnemy;

	Texture spritesheet;
	Sprite* sprite;
	TileMap* map;
	ShaderProgram* shaderProgramRef;

	int direction;
	int moveSpeed;

	// Nuevo
	Player* targetPlayer;
	const std::vector<TransportData>* transports;

	bool dying;
	bool deadFinished;
	int deathExplosionTimer;
	int deathExplosionFrame;
};

#endif // _ENEMY_INCLUDE
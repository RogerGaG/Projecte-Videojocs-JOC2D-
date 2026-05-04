#ifndef _HUNTER_INCLUDE
#define _HUNTER_INCLUDE

#include "Enemy.h"

class Hunter : public Enemy
{
public:
	Hunter();
	~Hunter();

	void init(const glm::ivec2& tileMapPos, ShaderProgram& shaderProgram) override;
	void update(int deltaTime, std::vector<Bullet*>& bullets) override;

private:
	void setStandAnimation();
	void setMoveAnimation();
	void setShootAnimation();
	void spawnBullet(std::vector<Bullet*>& bullets);

private:
	bool waitingTurn;
	int waitTimerMs;

	int shootCooldownMs;
	bool shooting;
	int shootingTimerMs;
};

#endif // _HUNTER_INCLUDE
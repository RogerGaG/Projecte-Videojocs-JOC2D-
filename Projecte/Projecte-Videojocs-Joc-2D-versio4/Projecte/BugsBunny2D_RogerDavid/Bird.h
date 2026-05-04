#ifndef _BIRD_INCLUDE
#define _BIRD_INCLUDE

#include "Enemy.h"

class Bird : public Enemy
{
public:
	Bird();
	~Bird();

	void init(const glm::ivec2& tileMapPos, ShaderProgram& shaderProgram) override;
	void update(int deltaTime, std::vector<Bullet*>& bullets) override;

private:
	void setStandAnimation();
	void setMoveAnimation();

private:
	bool waitingTurn;
	int waitTimerMs;
};

#endif // _BIRD_INCLUDE
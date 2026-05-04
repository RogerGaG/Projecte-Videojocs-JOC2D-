#ifndef _DUCK_INCLUDE
#define _DUCK_INCLUDE

#include "Enemy.h"

class Duck : public Enemy
{
public:
	Duck();
	~Duck();

	void init(const glm::ivec2& tileMapPos, ShaderProgram& shaderProgram) override;
	void update(int deltaTime, std::vector<Bullet*>& bullets) override;
	void render() override;

private:
	enum DuckState
	{
		DUCK_STATE_PATROL,
		DUCK_STATE_CLIMBING,
		DUCK_STATE_USING_TRANSPORT
	};

	void advancePatrol();
	void updateClimb();
	void updateTransportUse(int deltaTime);
	bool tryStartSpecialMove();
	bool tryUseTransport();
	bool tryStartVineClimb();

	bool isNearTransportTile(const glm::ivec2& tilePos) const;
	float getTransportDurationMs(const TransportData& transport) const;
	bool tryStepForwardOffEdge(int dir);
	void applyGravityStep();

	void updateAnimationState(int deltaTime);
	void setStandAnimationByFacing();
	void setWalkAnimationByFacing();
	void resetRenderStyle();
	void setRenderAlpha(float alpha);
	void setTeleportEnterAnimation();
	void setTeleportExitAnimation();
	void setTubeAnimationByFacing();
	void setStairsEnterAnimation();
	void setStairsExitAnimation();
	void setVineAnimation();

	bool isTouchingVine() const;
	void snapToVineCenter();
	bool canClimbUp() const;
	bool canClimbDown() const;
	bool getTopVineTopWorldY(int& outTopWorldY) const;
	bool getTopVineBelowFeetTopWorldY(int& outTopWorldY) const;
	bool getVineTopWorldYForColumn(int vineColumn, int& outTopWorldY) const;
	bool isAtTopOfVine() const;
	bool isOnOrAboveTopOfVine(int tolerancePixels = 0) const;
	void snapDuckToGroundIfNeeded(bool vinesAreFloor);
	void updateVineAnimation(int movedPixels);
	int getCurrentVineColumn() const;
	int getNearbyVineColumn() const;
	void startVineAttemptCooldown(int vineColumn, float cooldownMs, const char* reason);
	void clearVineAttemptCooldownIfExpired();
	bool tryExitVineAtTop();
	bool shouldTreatVineTopAsFloor() const;
	void enterVineTopCooldown();

private:
	float moveAccumulator;
	DuckState state;
	int specialDecisionCooldown;

	glm::ivec2 pendingTransportDestinationPx;
	int pendingTransportExitDirection;
	float transportTimerMs;
	float transportDurationMs;
	TransportType activeTransportType;
	bool transportFromLeft;
	glm::vec2 transportOriginVecPx;
	glm::vec2 transportDestinationVecPx;
	bool teleportSwitched;
	int stairsPhase;
	float stairsPhaseTimerMs;
	float stairsPhaseDurationMs;
	glm::vec2 stairsPhaseStartPx;
	glm::vec2 stairsPhaseEndPx;
	int tubePhase;
	float tubePhaseTimerMs;
	float tubeFadeDurationMs;
	float tubeSlideDurationMs;
	glm::vec2 tubeStartPosPx;
	glm::vec2 tubeEndPosPx;

	glm::vec3 renderColor;
	float renderAlpha;
	bool movedThisFrame;

	int vineDirection;
	int climbedPixelsAccum;
	int climbFrame;
	int activeVineColumn;
	int lastAttemptedVineColumn;
	float vineAttemptCooldownMs;
	int topVineFloorColumn;
	float topVineFloorCooldownMs;
};

#endif // _DUCK_INCLUDE

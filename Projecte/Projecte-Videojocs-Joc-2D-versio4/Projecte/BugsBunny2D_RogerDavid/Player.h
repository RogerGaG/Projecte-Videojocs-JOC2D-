#ifndef _PLAYER_INCLUDE
#define _PLAYER_INCLUDE

#include <glm/glm.hpp>
#include "Sprite.h"
#include "TileMap.h"
#include "ShaderProgram.h"
#include "LevelData.h"
#include <unordered_map>

struct MovementIntent
{
	bool left = false;
	bool right = false;
	bool up = false;
	bool down = false;
	bool useTransport = false;
};

class Player
{
public:
	Player();
	~Player();

	void init(const glm::ivec2& tileMapPos, ShaderProgram& shaderProgram);
	void update(int deltaTime);
	void updateWithIntent(int deltaTime, const MovementIntent& intent);
	void render();

	void setTileMap(TileMap* tileMap);
	void setPosition(const glm::vec2& pos);

	glm::ivec2 getPosition() const;
	glm::ivec2 getSize() const;
	int getFacingDirection() const;

	void setStairsEnterFromLeftAnimation();
	void setStairsExitToRightAnimation();
	void setStairsEnterFromRightAnimation();
	void setStairsExitToLeftAnimation();

	void setDoorEnterAnimation();
	void setDoorExitAnimation();

	void setTeleportEnterAnimation();
	void setTeleportExitAnimation();

	void setUpBlocks(const vector<UpBlockData>& upBlocks);

	void setTubeEnterAnimation();
	void setTubeExitAnimation();

	void setIdleRightAnimation();
	void setIdleLeftAnimation();

	void setRenderAlpha(float alpha);
	void setRenderColor(const glm::vec3& color);
	void resetRenderStyle();

	void activateSpeedBoost(int durationMs);
	void activateImmortal(int durationMs);
	bool isImmortal() const;

	void addBomb();
	void addGun();
	bool useBomb();
	bool useGun();

	void setImmortalToggle(bool enabled);
	bool isImmortalToggleActive() const;

	int getBombCount() const;
	int getGunCount() const;

	void resetPowerupsAndInventory();

	void startShootAnimation();
	bool isShooting() const;

	int getSpeedBoostTimerMs() const;
	int getImmortalTimerMs() const;

private:
	void updateClimbAnimation(int movedPixels);
	bool isTouchingVine() const;
	bool shouldStartClimbing() const;
	void snapToVineCenter();
	bool canClimbDown() const;
	bool isAtTopOfVine() const;
	bool isOnOrAboveTopOfVine(int tolerancePixels = 0) const;
	bool getTopVineTopWorldY(int& outTopWorldY) const;
	bool getTopVineBelowFeetTopWorldY(int& outTopWorldY) const;
	bool isStandingOnNormalGround() const;
	void setStandAnimationByFacing();
	void updateMovementInternal(int deltaTime, const MovementIntent& intent);

	bool getCurrentVineCenterX(int& outCenterX) const;
	void moveTowardsX(int targetX, int maxPixels);

private:
	bool climbingVine;
	glm::ivec2 tileMapDispl, posPlayer;
	int climbedPixelsAccum;
	int climbFrame;

	float climbVerticalRemainder;
	float climbAlignRemainder;

	Texture spritesheet;
	Sprite* sprite;
	TileMap* map;

	std::unordered_map<int, std::unordered_map<int, int>> upBlockMap; 

	ShaderProgram* shaderProgramRef;
	float renderAlpha;
	glm::vec3 renderColor;

	int facingDirection;
	int speedBoostTimerMs;
	int immortalTimerMs;
	int bombCount;
	int gunCount;

	bool shooting;
	int shootingTimerMs;

	bool immortalToggleActive;

	int jumpAngle, startY;
	bool bSpecialJumping;
	bool jumpApexPauseActive;
	int jumpApexPauseTimerMs;
	bool jumpPastApex;
	int jumpHeight;
	int bloc_up_jump;
	bool wasOnTile136;
};

#endif // _PLAYER_INCLUDE
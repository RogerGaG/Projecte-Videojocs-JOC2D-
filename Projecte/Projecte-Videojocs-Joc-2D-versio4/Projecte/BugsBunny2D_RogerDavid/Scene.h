#ifndef _SCENE_INCLUDE
#define _SCENE_INCLUDE

#include <string>
#include <set>
#include <vector>
#include <glm/glm.hpp>
#include "ShaderProgram.h"
#include "TileMap.h"
#include "Player.h"
#include "Key.h"
#include "Item.h"
#include "Dinamite.h"
#include "PlayerBomb.h"
#include "LevelData.h"
#include "Enemy.h"
#include "Bullet.h"
#include "Hud.h"
#include "MainMenu.h"

class Scene
{
public:
	Scene();
	~Scene();

	void init();
	void update(int deltaTime);
	void render();

	bool loadLevel(int levelNumber);

	void updateCamera();
	void checkDoorInteraction();
	void loadRoom(const string& objectType);
	void unloadRoom();

	void onPlayerDeath();

	void startLevelTransition(int targetLevel);

private:
	void initShaders();
	void clearLevel();
	std::string levelFileFromNumber(int levelNumber) const;

	bool overlaps(const glm::ivec2& posA, const glm::ivec2& sizeA,
		const glm::ivec2& posB, const glm::ivec2& sizeB) const;

	bool isPlayerOnTransport(const TransportData& transport, bool& onA, bool& onB) const;
	float getTransportDurationMs(const TransportData& transport) const;
	void startTransport(const TransportData& transport, bool fromA);
	void updateTransport(int deltaTime);

	glm::vec2 lerpVec2(const glm::vec2& a, const glm::vec2& b, float t) const;
	float clamp01(float t) const;
	glm::vec2 getPlayerTileAlignedPos(const glm::ivec2& tilePos) const;

	void startDoorTransport(bool entering);

private:
	TileMap* map;
	Player* player;
	std::vector<Key*> keys;
	std::vector<Item*> speedItems;
	std::vector<Item*> immortalItems;
	std::vector<Item*> bombItems;
	std::vector<Item*> gunItems;
	std::vector<Dinamite*> dinamites;
	std::vector<PlayerBomb*> playerBombs;
	std::vector<Enemy*> enemies;
	std::vector<Bullet*> bullets;
	std::vector<TransportData> transports;

	HUD hud;

	MainMenu mainMenu;

	ShaderProgram texProgram;
	float currentTime;
	glm::mat4 projection;

	int currentLevel;
	bool numberKeyWasPressed[5];
	bool downKeyWasPressed;
	bool nKeyWasPressed;
	bool mKeyWasPressed;
	bool gKeyWasPressed;
	bool kKeyWasPressed;

	int playerLives;

	bool transportActive;
	TransportType activeTransportType;
	bool transportFromLeft;

	glm::ivec2 transportOriginPx;
	glm::ivec2 transportDestinationPx;
	float transportTimerMs;
	float transportDurationMs;

	int stairsPhase;
	float stairsPhaseTimerMs;
	float stairsPhaseDurationMs;
	glm::vec2 stairsPhaseStartPx;
	glm::vec2 stairsPhaseEndPx;

	bool teleportSwitched;
	glm::vec2 teleportOriginVecPx;
	glm::vec2 teleportDestinationVecPx;

	int tubePhase;
	float tubePhaseTimerMs;
	float tubeFadeDurationMs;
	float tubeSlideDurationMs;
	glm::vec2 tubeStartPosPx;
	glm::vec2 tubeEndPosPx;

	bool upKeyWasPressed; 
	bool doorTransportEntering;
	float doorExitIdleDelayMs;

	std::set<int> collectedKeyIndices;  // índices de keys recogidas (persisten entre muertes)
	int totalKeysInLevel;               // total de llaves del nivel
	bool hasExitDoor;
	ExitDoorData exitDoor;

	enum SceneState
	{
		MAIN_MENU,
		WORLD,
		INSIDE_ROOM,
		LEVEL_TRANSITION,
		GAME_OVER,
		VICTORY
	};
	SceneState sceneState;

	glm::vec2 cameraOffset;
	vector<DoorData> doors;
	int currentDoorIndex;

	TileMap* roomMap;
	vector<Key*> roomKeys;
	vector<Dinamite*> roomDinamites;
	vector<Item*> roomBombes;
	vector<Item*> roomPistoles;
	std::set<int> collectedRoomGunIndices;
	std::set<int> collectedRoomBombIndices;

	static const int TILE_DOOR_CLOSED_BOTTOM = 193; 
	static const int TILE_DOOR_CLOSED_TOP = 177;
	static const int TILE_DOOR_OPEN_BOTTOM = 194; 
	static const int TILE_DOOR_OPEN_TOP = 178; 

	static const int ROOM_OBJECT_TILE_X = 5;  
	static const int ROOM_OBJECT_TILE_Y = 5;  
	static const int ROOM_DOOR_TILE_X = 3; 
	static const int ROOM_DOOR_TILE_Y = 4;  

	static const int ROOM_KEY_INDEX_OFFSET = 10000;

	static const string ROOM_TILEMAP_FILE;
	static const string ROOM_COLLISION_FILE;

	// ── Transición de nivel ────────────────────────────────────────
	float transitionTimerMs;
	float transitionTotalMs;
	int   transitionTargetLevel;

	// ── Game Over ──────────────────────────────────────────────────
	float gameOverTimerMs;
	bool  gameOverPromptVisible;   // parpadeo
	float gameOverBlinkTimerMs;
	static constexpr float GAME_OVER_BLINK_PERIOD_MS = 500.f;

	int  gameOverSelectedOption;
	bool gameOverUpWasPressed;
	bool gameOverDownWasPressed;

	// ── Victory ────────────────────────────────────────────────────
	bool victoryKeyWasPressed;
	bool victoryCloseArmed;
	bool victorySoundPlayed;
};

#endif // _SCENE_INCLUDE
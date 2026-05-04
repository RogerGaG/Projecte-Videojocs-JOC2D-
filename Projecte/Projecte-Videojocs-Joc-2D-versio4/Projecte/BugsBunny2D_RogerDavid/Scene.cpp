#include <iostream>
#include <cmath>
#include <algorithm>
#include <cstdlib>
#include <glm/gtc/matrix_transform.hpp>
#include "Scene.h"
#include "Game.h"
#include "Duck.h"
#include "Bird.h"
#include "Hunter.h"
#include "TileConfig.h"
#include "Instructions.h"
#include "Credits.h"
#include "AudioManager.h"

const string Scene::ROOM_TILEMAP_FILE = "levels/tilemapDoorMap.txt";
const string Scene::ROOM_COLLISION_FILE = "levels/collisionmapDoorMap.txt";

#define SCREEN_X 0
#define SCREEN_Y 0

#define PLAYER_ENEMY_HITBOX_WIDTH   TileConfig::Scale(20)
#define PLAYER_ENEMY_HITBOX_HEIGHT  TileConfig::Scale(48)
#define PLAYER_ENEMY_HITBOX_X_OFFSET TileConfig::Scale(6)
#define PLAYER_ENEMY_HITBOX_Y_OFFSET TileConfig::Scale(8)

#define BIRD_HITBOX_WIDTH   TileConfig::Scale(20)
#define BIRD_HITBOX_HEIGHT  TileConfig::Scale(20)
#define BIRD_HITBOX_X_OFFSET TileConfig::Scale(6)
#define BIRD_HITBOX_Y_OFFSET TileConfig::Scale(6)

#define DUCK_HITBOX_WIDTH   TileConfig::Scale(20)
#define DUCK_HITBOX_HEIGHT  TileConfig::Scale(40)
#define DUCK_HITBOX_X_OFFSET TileConfig::Scale(6)
#define DUCK_HITBOX_Y_OFFSET TileConfig::Scale(10)

#define PLAYER_SPEED_BOOST_DURATION_MS 10000
#define PLAYER_IMMORTAL_DURATION_MS 5000

namespace
{
	Instructions instructionsScreen;
	Credits creditsScreen;
	bool instructionsCloseArmed = false;
	bool creditsCloseArmed = false;
	bool anyGameplayKeyPressed()
	{
		for (int key = 32; key <= GLFW_KEY_LAST; ++key)
		{
			if (Game::instance().getKey(key))
				return true;
		}
		return false;
	}
}

Scene::Scene()
{
	playerLives = 3;
	kKeyWasPressed = false;

	victoryKeyWasPressed = false;
	victoryCloseArmed = false;
	victorySoundPlayed = false;

	gameOverSelectedOption = 0;
	gameOverUpWasPressed = false;
	gameOverDownWasPressed = false;

	map = NULL;
	player = NULL;
	currentLevel = 1;
	downKeyWasPressed = false;
	nKeyWasPressed = false;
	mKeyWasPressed = false;
	gKeyWasPressed = false;

	transportActive = false;
	activeTransportType = TransportType::Teleport;
	transportFromLeft = true;
	transportOriginPx = glm::ivec2(0, 0);
	transportDestinationPx = glm::ivec2(0, 0);
	transportTimerMs = 0.f;
	transportDurationMs = 0.f;

	stairsPhase = 0;
	stairsPhaseTimerMs = 0.f;
	stairsPhaseDurationMs = 0.f;
	stairsPhaseStartPx = glm::vec2(0.f, 0.f);
	stairsPhaseEndPx = glm::vec2(0.f, 0.f);

	teleportSwitched = false;
	teleportOriginVecPx = glm::vec2(0.f, 0.f);
	teleportDestinationVecPx = glm::vec2(0.f, 0.f);

	tubePhase = 0;
	tubePhaseTimerMs = 0.f;
	tubeFadeDurationMs = 400.f;
	tubeSlideDurationMs = 0.f;
	tubeStartPosPx = glm::vec2(0.f, 0.f);
	tubeEndPosPx = glm::vec2(0.f, 0.f);


	for (int i = 0; i < 5; ++i)
		numberKeyWasPressed[i] = false;

	sceneState = MAIN_MENU;
	currentDoorIndex = -1;
	roomMap = NULL;
	cameraOffset = glm::vec2(0.f, 0.f);

	upKeyWasPressed = false;
	doorTransportEntering = false;

	transitionTimerMs = 0.f;
	transitionTotalMs = 2000.f;   // 2 segundos de transición
	transitionTargetLevel = 1;

	gameOverTimerMs = 0.f;
	gameOverPromptVisible = false;
	gameOverBlinkTimerMs = 0.f;
}

Scene::~Scene()
{
	texProgram.free();
	clearLevel();

	if (player != NULL)
		delete player;

	unloadRoom();
}

void Scene::clearLevel()
{
	if (map != NULL)
	{
		delete map;
		map = NULL;
	}

	kKeyWasPressed = false;

	collectedRoomGunIndices.clear();
	collectedRoomBombIndices.clear();
	collectedKeyIndices.clear();
	totalKeysInLevel = 0;
	hasExitDoor = false;

	for (size_t i = 0; i < keys.size(); ++i)
		delete keys[i];
	keys.clear();

	for (size_t i = 0; i < speedItems.size(); ++i)
		delete speedItems[i];
	speedItems.clear();

	for (size_t i = 0; i < immortalItems.size(); ++i)
		delete immortalItems[i];
	immortalItems.clear();

	for (size_t i = 0; i < bombItems.size(); ++i)
		delete bombItems[i];
	bombItems.clear();

	for (size_t i = 0; i < gunItems.size(); ++i)
		delete gunItems[i];
	gunItems.clear();

	for (size_t i = 0; i < dinamites.size(); ++i)
		delete dinamites[i];
	dinamites.clear();

	for (size_t i = 0; i < playerBombs.size(); ++i)
		delete playerBombs[i];
	playerBombs.clear();

	for (size_t i = 0; i < enemies.size(); ++i)
		delete enemies[i];
	enemies.clear();

	for (size_t i = 0; i < bullets.size(); ++i)
		delete bullets[i];
	bullets.clear();

	transports.clear();

	transportActive = false;
	activeTransportType = TransportType::Teleport;
	transportFromLeft = true;
	transportOriginPx = glm::ivec2(0, 0);
	transportDestinationPx = glm::ivec2(0, 0);
	transportTimerMs = 0.f;
	transportDurationMs = 0.f;
	downKeyWasPressed = false;
	nKeyWasPressed = false;
	mKeyWasPressed = false;
	gKeyWasPressed = false;

	stairsPhase = 0;
	stairsPhaseTimerMs = 0.f;
	stairsPhaseDurationMs = 0.f;
	stairsPhaseStartPx = glm::vec2(0.f, 0.f);
	stairsPhaseEndPx = glm::vec2(0.f, 0.f);

	teleportSwitched = false;
	teleportOriginVecPx = glm::vec2(0.f, 0.f);
	teleportDestinationVecPx = glm::vec2(0.f, 0.f);

	tubePhase = 0;
	tubePhaseTimerMs = 0.f;
	tubeFadeDurationMs = 400.f;
	tubeSlideDurationMs = 0.f;
	tubeStartPosPx = glm::vec2(0.f, 0.f);
	tubeEndPosPx = glm::vec2(0.f, 0.f);

	if (player != NULL)
	{
		player->resetRenderStyle();
		player->resetPowerupsAndInventory();
	}

	if (sceneState == LEVEL_TRANSITION)
		sceneState = WORLD;

	doors.clear();
	unloadRoom();
	sceneState = WORLD;
	currentDoorIndex = -1;
	cameraOffset = glm::vec2(0.f, 0.f);

	upKeyWasPressed = false;
	doorTransportEntering = false;
}

std::string Scene::levelFileFromNumber(int levelNumber) const
{
	return "levels/dataLevel" + std::to_string(levelNumber) + ".txt";
}

void Scene::init()
{

	totalKeysInLevel = 0;
	hasExitDoor = false;
	collectedKeyIndices.clear();

	cameraOffset = glm::vec2(0.f, 0.f);
	initShaders();

	player = new Player();
	player->init(glm::ivec2(SCREEN_X, SCREEN_Y), texProgram);

	hud.init(texProgram, SCREEN_WIDTH, SCREEN_HEIGHT);
	instructionsScreen.init(texProgram, SCREEN_WIDTH, SCREEN_HEIGHT);
	creditsScreen.init(texProgram, SCREEN_WIDTH, SCREEN_HEIGHT);
	mainMenu.init(texProgram, SCREEN_WIDTH, SCREEN_HEIGHT);
	mainMenu.show();
	AudioManager::instance().playMusic("audio/IntroTheme.wav");
	instructionsCloseArmed = false;
	creditsCloseArmed = false;
	victorySoundPlayed = false;

	//loadLevel(1);

	projection = glm::ortho(
		cameraOffset.x, cameraOffset.x + float(SCREEN_WIDTH),
		cameraOffset.y + float(SCREEN_HEIGHT), cameraOffset.y
	);
	currentTime = 0.f;
}

bool Scene::loadLevel(int levelNumber)
{
	if (levelNumber < 1 || levelNumber > 5)
		return false;

	LevelData levelData;
	std::string levelFile = levelFileFromNumber(levelNumber);

	if (!loadLevelData(levelFile, levelData))
	{
		std::cout << "Error cargando el fichero de nivel: " << levelFile << std::endl;
		return false;
	}


	clearLevel();

	map = TileMap::createTileMap(
		levelData.tilemapFile,
		levelData.collisionmapFile,
		glm::vec2(SCREEN_X, SCREEN_Y),
		texProgram
	);

	if (map == NULL)
	{
		std::cout << "Error creando TileMap del nivel " << levelNumber << std::endl;
		return false;
	}

	player->setPosition(glm::vec2(
		levelData.playerSpawnTile.x * map->getTileSize(),
		levelData.playerSpawnTile.y * map->getTileSize()
	));
	player->setTileMap(map);
	player->resetRenderStyle();
	player->resetPowerupsAndInventory();
	player->setUpBlocks(levelData.upBlocks);

	glm::vec2 keySpritePos(64.f / 256.f, 80.f / 256.f);
	for (size_t i = 0; i < levelData.keys.size(); ++i)
	{
		Key* key = new Key();
		key->init(glm::ivec2(SCREEN_X, SCREEN_Y), texProgram, keySpritePos);
		key->setPosition(glm::vec2(
			levelData.keys[i].tilePos.x * map->getTileSize(),
			levelData.keys[i].tilePos.y * map->getTileSize()
		));
		key->setTileMap(map);
		keys.push_back(key);
	}

	glm::vec2 dinamiteSpritePos(112.f / 256.f, 80.f / 256.f);
	for (size_t i = 0; i < levelData.dinamites.size(); ++i)
	{
		Dinamite* dinamite = new Dinamite();
		dinamite->init(glm::ivec2(SCREEN_X, SCREEN_Y), texProgram, dinamiteSpritePos);
		dinamite->setPosition(glm::vec2(
			levelData.dinamites[i].tilePos.x * map->getTileSize(),
			levelData.dinamites[i].tilePos.y * map->getTileSize()
		));
		dinamite->setTileMap(map);
		dinamites.push_back(dinamite);
	}

	for (size_t i = 0; i < levelData.pendingObjects.size(); ++i)
	{
		const GenericObjectData& obj = levelData.pendingObjects[i];

		if (obj.params.size() < 2)
			continue;

		int tileX = std::stoi(obj.params[0]);
		int tileY = std::stoi(obj.params[1]);

		if (obj.type == "velocidad" || obj.type == "immortal" || obj.type == "bomba" || obj.type == "pistola")
		{
			Item* item = new Item();

			glm::vec2 spritePos(0.f, 0.f);
			if (obj.type == "velocidad")
				spritePos = glm::vec2(208.f / 256.f, 80.f / 256.f);
			else if (obj.type == "immortal")
				spritePos = glm::vec2(192.f / 256.f, 80.f / 256.f);
			else if (obj.type == "bomba")
				spritePos = glm::vec2(176.f / 256.f, 80.f / 256.f);
			else if (obj.type == "pistola")
				spritePos = glm::vec2(128.f / 256.f, 80.f / 256.f);

			item->init(glm::ivec2(SCREEN_X, SCREEN_Y), texProgram, spritePos);
			item->setPosition(glm::vec2(
				float(tileX * map->getTileSize()),
				float(tileY * map->getTileSize())
			));
			item->setTileMap(map);

			if (obj.type == "velocidad")
				speedItems.push_back(item);
			else if (obj.type == "immortal")
				immortalItems.push_back(item);
			else if (obj.type == "bomba")
				bombItems.push_back(item);
			else
				gunItems.push_back(item);

			continue;
		}

		Enemy* enemy = NULL;

		if (obj.type == "pato")
			enemy = new Duck();
		else if (obj.type == "pajaro")
			enemy = new Bird();
		else if (obj.type == "cazador")
			enemy = new Hunter();

		if (enemy != NULL)
		{
			enemy->init(glm::ivec2(SCREEN_X, SCREEN_Y), texProgram);
			enemy->setTileMap(map);
			enemy->setPosition(glm::vec2(
				float(tileX * map->getTileSize()),
				float(tileY * map->getTileSize())
			));
			enemies.push_back(enemy);
		}
	}

	transports = levelData.transports;
	doors = levelData.doors;

	// Contar llaves del mundo
	totalKeysInLevel = (int)keys.size();

	// Cargar datos de exitdoor
	hasExitDoor = levelData.hasExitDoor;
	exitDoor = levelData.exitDoor;

	for (size_t i = 0; i < doors.size(); ++i)
		if (doors[i].objectType == "key")
			totalKeysInLevel += 1;

	for (size_t i = 0; i < enemies.size(); ++i)
		enemies[i]->setChaseContext(player, &transports);

	currentLevel = levelNumber;
	std::cout << "Nivel cargado: " << currentLevel << std::endl;

	return true;
}

bool Scene::overlaps(const glm::ivec2& posA, const glm::ivec2& sizeA,
	const glm::ivec2& posB, const glm::ivec2& sizeB) const
{
	return !(posA.x + sizeA.x <= posB.x ||
		posB.x + sizeB.x <= posA.x ||
		posA.y + sizeA.y <= posB.y ||
		posB.y + sizeB.y <= posA.y);
}

bool Scene::isPlayerOnTransport(const TransportData& transport, bool& onA, bool& onB) const
{
	onA = false;
	onB = false;

	if (map == NULL || player == NULL)
		return false;

	const int tileSize = map->getTileSize();

	glm::ivec2 playerPos = player->getPosition();
	glm::ivec2 playerSize = player->getSize();

	glm::ivec2 posA(transport.tilePosA.x * tileSize, transport.tilePosA.y * tileSize);
	glm::ivec2 posB(transport.tilePosB.x * tileSize, transport.tilePosB.y * tileSize);

	auto enoughHorizontalOverlap = [&](const glm::ivec2& tilePos) -> bool
		{
			int playerLeft = playerPos.x;
			int playerRight = playerPos.x + playerSize.x;

			int tileLeft = tilePos.x;
			int tileRight = tilePos.x + tileSize;

			int overlapX = std::min(playerRight, tileRight) - std::max(playerLeft, tileLeft);
			if (overlapX < 0) overlapX = 0;

			bool enoughX = overlapX > (playerSize.x * 0.5f);

			bool overlapY = !(playerPos.y + playerSize.y <= tilePos.y ||
				tilePos.y + tileSize <= playerPos.y);

			return enoughX && overlapY;
		};

	onA = enoughHorizontalOverlap(posA);
	onB = enoughHorizontalOverlap(posB);

	return onA || onB;
}

float Scene::getTransportDurationMs(const TransportData& transport) const
{
	switch (transport.type)
	{
	case TransportType::Teleport:
		return 2000.f;

	case TransportType::Escaleras:
		return 500.f;

	case TransportType::Door:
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

glm::vec2 Scene::lerpVec2(const glm::vec2& a, const glm::vec2& b, float t) const
{
	return a + (b - a) * t;
}

float Scene::clamp01(float t) const
{
	if (t < 0.f) return 0.f;
	if (t > 1.f) return 1.f;
	return t;
}

glm::vec2 Scene::getPlayerTileAlignedPos(const glm::ivec2& tilePos) const
{
	if (map == NULL || player == NULL)
		return glm::vec2(0.f, 0.f);

	const int tileSize = map->getTileSize();
	return glm::vec2(float(tilePos.x * tileSize), float(tilePos.y * tileSize));
}

void Scene::startTransport(const TransportData& transport, bool fromA)
{
	if (map == NULL || player == NULL)
		return;

	const int tileSize = map->getTileSize();
	glm::ivec2 originTile = fromA ? transport.tilePosA : transport.tilePosB;
	glm::ivec2 destinationTile = fromA ? transport.tilePosB : transport.tilePosA;

	transportOriginPx = glm::ivec2(
		originTile.x * tileSize,
		originTile.y * tileSize
	);

	transportDestinationPx = glm::ivec2(
		destinationTile.x * tileSize,
		destinationTile.y * tileSize
	);

	transportDurationMs = getTransportDurationMs(transport);
	transportTimerMs = 0.f;
	transportActive = true;
	activeTransportType = transport.type;
	transportFromLeft = (originTile.x < destinationTile.x);

	player->resetRenderStyle();

	stairsPhase = 0;
	stairsPhaseTimerMs = 0.f;
	stairsPhaseDurationMs = 0.f;

	teleportSwitched = false;
	teleportOriginVecPx = glm::vec2(float(player->getPosition().x), float(player->getPosition().y));
	teleportDestinationVecPx = glm::vec2(float(transportDestinationPx.x), float(transportDestinationPx.y));

	tubePhase = 0;
	tubePhaseTimerMs = 0.f;
	tubeFadeDurationMs = 400.f;
	tubeSlideDurationMs = 0.f;
	tubeStartPosPx = glm::vec2(0.f, 0.f);
	tubeEndPosPx = glm::vec2(0.f, 0.f);

	if (transport.type == TransportType::Escaleras)
	{
		if (transportFromLeft)
			player->setStairsEnterFromLeftAnimation();
		else
			player->setStairsEnterFromRightAnimation();

		stairsPhase = 1;
		stairsPhaseTimerMs = 0.f;
		stairsPhaseDurationMs = transportDurationMs * 0.5f;

		glm::ivec2 currentPos = player->getPosition();
		int playerWidth = player->getSize().x;
		float centeredX = float(originTile.x * tileSize + (tileSize - playerWidth) / 2);

		stairsPhaseStartPx = glm::vec2(float(currentPos.x), float(currentPos.y));
		stairsPhaseEndPx = glm::vec2(centeredX, float(currentPos.y));
	}
	else if (transport.type == TransportType::Teleport)
	{
		AudioManager::instance().playSFX("audio/474179__dwoboyle__teleport-01b.wav");
		player->setTeleportEnterAnimation();
		player->setRenderAlpha(1.f);
	}
	else if (transport.type == TransportType::Tube)
	{
		player->setTubeEnterAnimation();
		player->setRenderAlpha(1.f);
		player->setRenderColor(glm::vec3(1.f, 1.f, 1.f));

		tubePhase = 1;
		tubePhaseTimerMs = 0.f;
		tubeStartPosPx = glm::vec2(float(player->getPosition().x), float(player->getPosition().y));
		tubeEndPosPx = glm::vec2(float(transportDestinationPx.x), float(transportDestinationPx.y));

		float total = transportDurationMs;
		tubeFadeDurationMs = std::min(400.f, total * 0.5f);
		tubeSlideDurationMs = std::max(0.f, total - 2.f * tubeFadeDurationMs);
	}
}

void Scene::updateTransport(int deltaTime)
{
	if (!transportActive || player == NULL)
		return;

	if (activeTransportType == TransportType::Door)
	{
		transportTimerMs += float(deltaTime);
		float t = clamp01(transportDurationMs > 0.f ? transportTimerMs / transportDurationMs : 1.f);
		player->setPosition(lerpVec2(stairsPhaseStartPx, stairsPhaseEndPx, t));
		player->setDoorEnterAnimation();

		if (transportTimerMs >= transportDurationMs)
		{
			if (doorTransportEntering)
			{
				loadRoom(doors[currentDoorIndex].objectType);
				sceneState = INSIDE_ROOM;
				player->setDoorExitAnimation();
			}
			else
			{
				unloadRoom();
				sceneState = WORLD;
				player->setDoorExitAnimation();
			}

			player->resetRenderStyle();
				transportActive = false;
			}
		return;
	}

	if (activeTransportType == TransportType::Escaleras)
	{
		stairsPhaseTimerMs += float(deltaTime);
		float t = clamp01(stairsPhaseDurationMs > 0.f ? stairsPhaseTimerMs / stairsPhaseDurationMs : 1.f);

		if (stairsPhase == 1)
		{
			player->setPosition(lerpVec2(stairsPhaseStartPx, stairsPhaseEndPx, t));

			if (t >= 1.f)
			{
				player->setPosition(glm::vec2(float(transportDestinationPx.x), float(transportDestinationPx.y)));

				if (transportFromLeft)
					player->setStairsExitToRightAnimation();
				else
					player->setStairsExitToLeftAnimation();

				stairsPhase = 2;
				stairsPhaseTimerMs = 0.f;
				stairsPhaseDurationMs = transportDurationMs * 0.5f;

				stairsPhaseStartPx = glm::vec2(float(transportDestinationPx.x), float(transportDestinationPx.y));
				stairsPhaseEndPx = stairsPhaseStartPx +
					glm::vec2(transportFromLeft ? 0.2f * map->getTileSize() : -0.2f * map->getTileSize(), 0.f);
			}
			return;
		}

		if (stairsPhase == 2)
		{
			player->setPosition(lerpVec2(stairsPhaseStartPx, stairsPhaseEndPx, t));

			if (t >= 1.f)
			{
				player->setPosition(stairsPhaseEndPx);

				if (transportFromLeft)
					player->setIdleRightAnimation();
				else
					player->setIdleLeftAnimation();

				player->resetRenderStyle();
				transportActive = false;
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
			player->setTeleportEnterAnimation();
			player->setRenderAlpha(1.f - t);

			if (t >= 1.f)
			{
				player->setPosition(teleportDestinationVecPx);
				player->setTeleportExitAnimation();
				player->setRenderAlpha(0.f);
				teleportSwitched = true;
				transportTimerMs = 0.f;
			}
		}
		else
		{
			float t = clamp01(halfDuration > 0.f ? transportTimerMs / halfDuration : 1.f);
			player->setTeleportExitAnimation();
			player->setRenderAlpha(t);

			if (t >= 1.f)
			{
				player->resetRenderStyle();

				if (transportFromLeft)
					player->setIdleRightAnimation();
				else
					player->setIdleLeftAnimation();

				transportActive = false;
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

			player->setTubeEnterAnimation();
			player->setPosition(tubeStartPosPx);
			player->setRenderAlpha(alpha);
			player->setRenderColor(glm::vec3(1.f, 1.f, 1.f));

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
					player->setPosition(tubeEndPosPx);
					player->setTubeExitAnimation();
					player->setRenderAlpha(0.2f);
				}
			}
			return;
		}

		if (tubePhase == 2)
		{
			float t = clamp01(tubeSlideDurationMs > 0.f ? tubePhaseTimerMs / tubeSlideDurationMs : 1.f);

			player->setTubeEnterAnimation();
			player->setPosition(lerpVec2(tubeStartPosPx, tubeEndPosPx, t));
			player->setRenderAlpha(0.2f);
			player->setRenderColor(glm::vec3(1.2f, 1.2f, 1.0f));

			if (t >= 1.f)
			{
				tubePhase = 3;
				tubePhaseTimerMs = 0.f;
				player->setPosition(tubeEndPosPx);
				player->setTubeExitAnimation();
				player->setRenderAlpha(0.2f);
				player->setRenderColor(glm::vec3(1.f, 1.f, 1.f));
			}
			return;
		}

		if (tubePhase == 3)
		{
			float t = clamp01(tubeFadeDurationMs > 0.f ? tubePhaseTimerMs / tubeFadeDurationMs : 1.f);
			float alpha = 0.2f + 0.8f * t;

			player->setTubeExitAnimation();
			player->setPosition(tubeEndPosPx);
			player->setRenderAlpha(alpha);
			player->setRenderColor(glm::vec3(1.f, 1.f, 1.f));

			if (t >= 1.f)
			{
				player->resetRenderStyle();

				if (transportFromLeft)
					player->setIdleRightAnimation();
				else
					player->setIdleLeftAnimation();

				transportActive = false;
			}
			return;
		}
	}

	transportTimerMs += float(deltaTime);
	if (transportTimerMs >= transportDurationMs)
	{
		player->setPosition(glm::vec2(float(transportDestinationPx.x), float(transportDestinationPx.y)));
		player->resetRenderStyle();
		transportActive = false;
	}
}

void Scene::update(int deltaTime)
{
	currentTime += deltaTime;

	// ── MAIN MENU ──────────────────────────────────────────────────
	if (sceneState == MAIN_MENU)
	{
		MainMenu::Option choice = mainMenu.update(deltaTime);

		if (choice == MainMenu::Option::Play)
		{
			loadLevel(1);
			sceneState = WORLD;
			AudioManager::instance().playMusic("audio/POL-aquatic-circus-short.wav");
		}
		else if (choice == MainMenu::Option::Instructions)
		{
			instructionsScreen.show();
			instructionsCloseArmed = false;
			// Quan l'usuari tanqui les instruccions, tornarem al menú
			mainMenu.show();   // reinicia fade i selecció
		}
		else if (choice == MainMenu::Option::Credits)
		{
			creditsScreen.show();
			creditsCloseArmed = false;
			mainMenu.show();
		}

		// Si hi ha instruccions o crèdits oberts damunt del menú,
		// els actualitzem aquí perquè puguin tancar-se
		if (instructionsScreen.isActive())
		{
			bool anyPressed = anyGameplayKeyPressed();
			if (!instructionsCloseArmed)
			{
				if (!anyPressed) instructionsCloseArmed = true;
			}
			else if (anyPressed)
			{
				instructionsScreen.hide();
				instructionsCloseArmed = false;
			}
		}

		if (creditsScreen.isActive())
		{
			bool anyPressed = anyGameplayKeyPressed();
			if (!creditsCloseArmed)
			{
				if (!anyPressed) creditsCloseArmed = true;
			}
			else if (anyPressed)
			{
				creditsScreen.hide();
				creditsCloseArmed = false;
			}
		}

		return;   // no actualitzem res més mentre estem al menú
	}

	bool creditsPressed = Game::instance().getKey(GLFW_KEY_C);
	static bool creditsKeyWasPressed = false;
	bool creditsJustPressed = creditsPressed && !creditsKeyWasPressed;

	if (!creditsScreen.isActive() && !instructionsScreen.isActive() && creditsJustPressed)
	{
		creditsScreen.show();
		creditsCloseArmed = false;
		creditsKeyWasPressed = creditsPressed;
		return;
	}

	if (creditsScreen.isActive())
	{
		bool anyPressed = anyGameplayKeyPressed();
		if (!creditsCloseArmed)
		{
			if (!anyPressed)
				creditsCloseArmed = true;
		}
		else if (anyPressed)
		{
			creditsScreen.hide();
			creditsCloseArmed = false;
			creditsKeyWasPressed = creditsPressed;
			return;
		}

		creditsKeyWasPressed = creditsPressed;
		return;
	}

	creditsKeyWasPressed = creditsPressed;

	bool instructionsPressed = Game::instance().getKey(GLFW_KEY_V);
	static bool instructionsKeyWasPressed = false;
	bool instructionsJustPressed = instructionsPressed && !instructionsKeyWasPressed;

	if (!instructionsScreen.isActive() && instructionsJustPressed)
	{
		instructionsScreen.show();
		instructionsCloseArmed = false;
		instructionsKeyWasPressed = instructionsPressed;
		return;
	}

	if (instructionsScreen.isActive())
	{
		bool anyPressed = anyGameplayKeyPressed();
		if (!instructionsCloseArmed)
		{
			if (!anyPressed)
				instructionsCloseArmed = true;
		}
		else if (anyPressed)
		{
			instructionsScreen.hide();
			instructionsCloseArmed = false;
			instructionsKeyWasPressed = instructionsPressed;
			return;
		}

		instructionsKeyWasPressed = instructionsPressed;
		return;
	}

	instructionsKeyWasPressed = instructionsPressed;

	bool key1 = Game::instance().getKey(GLFW_KEY_1);
	bool key2 = Game::instance().getKey(GLFW_KEY_2);
	bool key3 = Game::instance().getKey(GLFW_KEY_3);
	bool key4 = Game::instance().getKey(GLFW_KEY_4);
	bool key5 = Game::instance().getKey(GLFW_KEY_5);
	bool kPressed = Game::instance().getKey(GLFW_KEY_K);
	bool KJustPressed = kPressed && !kKeyWasPressed;

	if (KJustPressed)
	{
		for (size_t i = 0; i < keys.size(); ++i)
		{
			keys[i]->collect();
			collectedKeyIndices.insert((int)i);
		}
		for (int i = 0; i < (int)doors.size(); ++i)
		{
			if (doors[i].objectType == "key")
				collectedKeyIndices.insert(ROOM_KEY_INDEX_OFFSET + i);
		}
	}

	// ── GAME OVER ──────────────────────────────────────────────────
	if (sceneState == GAME_OVER)
	{
		gameOverTimerMs += deltaTime;
		gameOverBlinkTimerMs += deltaTime;

		if (gameOverBlinkTimerMs >= GAME_OVER_BLINK_PERIOD_MS)
		{
			gameOverBlinkTimerMs -= GAME_OVER_BLINK_PERIOD_MS;
			gameOverPromptVisible = !gameOverPromptVisible;
		}

		// Navegació entre opcions
		bool goUp = Game::instance().getKey(GLFW_KEY_UP);
		bool goDown = Game::instance().getKey(GLFW_KEY_DOWN);

		if (goUp && !gameOverUpWasPressed)
			gameOverSelectedOption = (gameOverSelectedOption + 1) % 2;
		if (goDown && !gameOverDownWasPressed)
			gameOverSelectedOption = (gameOverSelectedOption + 1) % 2;

		gameOverUpWasPressed = goUp;
		gameOverDownWasPressed = goDown;

		// Confirmació
		bool enterPressed = Game::instance().getKey(GLFW_KEY_ENTER)
			|| Game::instance().getKey(GLFW_KEY_SPACE);

		if (enterPressed && gameOverTimerMs > 600.f)
		{
			if (gameOverSelectedOption == 0)
			{
				// Reiniciar des del nivell 1
				playerLives = 3;
				loadLevel(1);
				sceneState = WORLD;
				AudioManager::instance().playMusic("audio/POL-aquatic-circus-short.wav");
			}
			else
			{
				// Tornar al menú principal
				playerLives = 3;
				mainMenu.reset();
				mainMenu.show();
				sceneState = MAIN_MENU;
				AudioManager::instance().stopMusic();
				AudioManager::instance().playMusic("audio/IntroTheme.wav");
			}
			gameOverSelectedOption = 0;
		}

		return;
	}

	// ── VICTORY ────────────────────────────────────────────────────
	if (sceneState == VICTORY)
	{
		bool anyPressed = anyGameplayKeyPressed();

		if (!victoryCloseArmed)
		{
			// Esperem que no hi hagi cap tecla polsada abans d'armar
			if (!anyPressed)
				victoryCloseArmed = true;
		}
		else if (anyPressed)
		{
			// Tecla polsada amb el tancament armat → anar al menú
			victoryCloseArmed = false;
			victoryKeyWasPressed = false;
			playerLives = 3;
			mainMenu.reset();
			mainMenu.show();
			sceneState = MAIN_MENU;
			AudioManager::instance().playMusic("audio/IntroTheme.wav");
		}

		victoryKeyWasPressed = anyPressed;
		return;
	}

	// ── LEVEL TRANSITION ───────────────────────────────────────────
	if (sceneState == LEVEL_TRANSITION)
	{
		transitionTimerMs += deltaTime;
		if (transitionTimerMs >= transitionTotalMs)
		{
			loadLevel(transitionTargetLevel);
			sceneState = WORLD;
		}
		return;
	}

	if (key1 && !numberKeyWasPressed[0]) loadLevel(1);
	if (key2 && !numberKeyWasPressed[1]) loadLevel(2);
	if (key3 && !numberKeyWasPressed[2]) loadLevel(3);
	if (key4 && !numberKeyWasPressed[3]) loadLevel(4);
	if (key5 && !numberKeyWasPressed[4]) loadLevel(5);

	numberKeyWasPressed[0] = key1;
	numberKeyWasPressed[1] = key2;
	numberKeyWasPressed[2] = key3;
	numberKeyWasPressed[3] = key4;
	numberKeyWasPressed[4] = key5;

	for (size_t i = 0; i < keys.size(); ++i)
	{
		keys[i]->update(deltaTime);
		if (!keys[i]->isCollected() && keys[i]->collisionWithPlayer(player->getPosition(), player->getSize()))
		{
				AudioManager::instance().playSFX("audio/key-176034.wav");
				keys[i]->collect();
				collectedKeyIndices.insert((int)i);
				
		}
	}

	bool downPressed = Game::instance().getKey(GLFW_KEY_DOWN);
	bool downJustPressed = downPressed && !downKeyWasPressed;

	bool gPressed = Game::instance().getKey(GLFW_KEY_G);
	bool gJustPressed = gPressed && !gKeyWasPressed;

	bool nPressed = Game::instance().getKey(GLFW_KEY_N);
	bool mPressed = Game::instance().getKey(GLFW_KEY_M);
	bool nJustPressed = nPressed && !nKeyWasPressed;
	bool mJustPressed = mPressed && !mKeyWasPressed;

	bool playerLockedByTransport = transportActive;

	bool upPressed = Game::instance().getKey(GLFW_KEY_UP);
	bool upJustPressed = upPressed && !upKeyWasPressed;

	if (transportActive)
	{
		updateTransport(deltaTime);
	}
	else
	{
		if (downJustPressed)
		{
			for (size_t i = 0; i < transports.size(); ++i)
			{
				bool onA, onB;
				if (isPlayerOnTransport(transports[i], onA, onB))
				{
					if (onA)
						startTransport(transports[i], true);
					else if (onB)
						startTransport(transports[i], false);

					playerLockedByTransport = transportActive;
					break;
				}
			}
		}
	}

	if (!transportActive && upJustPressed)
	{
		TileMap* currentMap = (sceneState == INSIDE_ROOM && roomMap != NULL) ? roomMap : map;
		glm::ivec2 playerPos = player->getPosition();
		glm::ivec2 playerSize = player->getSize();

		int tileX = (playerPos.x + playerSize.x / 2) / currentMap->getTileSize();
		int tileYBottom = (playerPos.y + playerSize.y - 1) / currentMap->getTileSize();
		int tileYTop = tileYBottom - 1;

		int bottom = currentMap->getTileAt(tileX, tileYBottom);
		int top = currentMap->getTileAt(tileX, tileYTop);

		std::cout << "UP detectado, tileX=" << tileX
			<< " tileYBottom=" << tileYBottom
			<< " bottom=" << bottom
			<< " top=" << top << std::endl;

		auto isClosedDoor = [&](int b, int t) {
			return (b == 193 && t == 177) ||
				(b == 195 && t == 179) ||
				(b == 197 && t == 181);
		};

		auto isOpenDoor = [&](int b, int t) {
			return (b == 194 && t == 178) ||
				(b == 196 && t == 180) ||
				(b == 198 && t == 182);
		};

		auto openDoorTiles = [&](int& b, int& t) {
			if (b == 193 && t == 177) { b = 194; t = 178; }
			else if (b == 195 && t == 179) { b = 196; t = 180; }
			else if (b == 197 && t == 181) { b = 198; t = 182; }
		};

		if (isClosedDoor(bottom, top) || isOpenDoor(bottom, top))
		{
			std::cout << "Puerta detectada! sceneState=" << sceneState
				<< " doors.size()=" << doors.size() << std::endl;

				if (sceneState == WORLD)
				{
					for (int i = 0; i < (int)doors.size(); ++i)
					{
						if (doors[i].tilePos.x == tileX && doors[i].tilePos.y == tileYTop)
						{

							currentDoorIndex = i;
							if (isClosedDoor(bottom, top))
							{
								int newBottom = bottom;
								int newTop = top;
								openDoorTiles(newBottom, newTop);

								map->setTile(tileX, tileYBottom, newBottom, texProgram);
								map->setTile(tileX, tileYTop, newTop, texProgram);
							}
							startDoorTransport(true);
							playerLockedByTransport = transportActive;
							break;
						}
					}
				}
				else if (sceneState == INSIDE_ROOM)
				{
					if (isClosedDoor(bottom, top) || isOpenDoor(bottom, top))
					{
						int newBottom = bottom;
						int newTop = top;
						openDoorTiles(newBottom, newTop);

						roomMap->setTile(tileX, tileYBottom, newBottom, texProgram);
						roomMap->setTile(tileX, tileYTop, newTop, texProgram);
						startDoorTransport(false);
						playerLockedByTransport = transportActive;
					}
				}

		}
	}

	if (!transportActive && upJustPressed && hasExitDoor && sceneState == WORLD)
	{

		TileMap* currentMap = map;
		glm::ivec2 playerPos = player->getPosition();
		glm::ivec2 playerSize = player->getSize();

		int tileX = (playerPos.x + playerSize.x / 2) / currentMap->getTileSize();
		int tileYBottom = (playerPos.y + playerSize.y - 1) / currentMap->getTileSize();
		int tileYTop = tileYBottom - 1;

		bool onExitDoor = (exitDoor.tilePos.x == tileX &&
			exitDoor.tilePos.y == tileYTop);  // tilePos es el tile superior

		std::cout << "Comprobando exitdoor: hasExitDoor=" << hasExitDoor
			<< " tileX=" << tileX << " tileYTop=" << tileYTop
			<< " exitDoor=(" << exitDoor.tilePos.x << "," << exitDoor.tilePos.y << ")"
			<< " collected=" << collectedKeyIndices.size()
			<< " total=" << totalKeysInLevel << std::endl;

		if (onExitDoor)
		{
			int collectedCount = (int)collectedKeyIndices.size();
			if (collectedCount >= totalKeysInLevel)
			{
				// ¡Todas las llaves! Pasar al siguiente nivel
				if (currentLevel < 5)
					startLevelTransition(currentLevel + 1);
				else {
					victoryCloseArmed = false;
					victoryKeyWasPressed = false;
					victorySoundPlayed = false;
					AudioManager::instance().stopMusic();
					AudioManager::instance().playSFX("audio/Victory.wav");
					victorySoundPlayed = true;
					sceneState = VICTORY;
				}
			}
			else
			{
				// Feedback: faltan llaves (puedes imprimir o mostrar HUD)
				std::cout << "Faltan llaves: " << collectedCount
					<< "/" << totalKeysInLevel << std::endl;
			}
		}
	}

	upKeyWasPressed = upPressed;

	glm::ivec2 oldPlayerPos = player->getPosition();

	if (!playerLockedByTransport)
		player->update(deltaTime);

	if (gJustPressed)
		player->setImmortalToggle(!player->isImmortalToggleActive());

	glm::ivec2 newPlayerPos = player->getPosition();
	int dx = newPlayerPos.x - oldPlayerPos.x;

	for (size_t i = 0; i < speedItems.size(); ++i)
	{
		speedItems[i]->update(deltaTime);
		if (speedItems[i]->collisionWithPlayer(player->getPosition(), player->getSize()))
		{
			speedItems[i]->collect();
			player->activateSpeedBoost(PLAYER_SPEED_BOOST_DURATION_MS);
		}
	}

	for (size_t i = 0; i < immortalItems.size(); ++i)
	{
		immortalItems[i]->update(deltaTime);
		if (immortalItems[i]->collisionWithPlayer(player->getPosition(), player->getSize()))
		{
			immortalItems[i]->collect();
			player->activateImmortal(PLAYER_IMMORTAL_DURATION_MS);
		}
	}

	for (size_t i = 0; i < bombItems.size(); ++i)
	{
		bombItems[i]->update(deltaTime);
		if (bombItems[i]->collisionWithPlayer(player->getPosition(), player->getSize()))
		{
			bombItems[i]->collect();
			player->addBomb();
		}
	}

	if (sceneState == INSIDE_ROOM)
	{
		for (size_t i = 0; i < roomKeys.size(); ++i)
		{
			roomKeys[i]->update(deltaTime);
			if (!roomKeys[i]->isCollected() && roomKeys[i]->collisionWithPlayer(player->getPosition(), player->getSize()))
			{
				AudioManager::instance().playSFX("audio/key-176034.wav");
				roomKeys[i]->collect();
				int roomKeyIdx = ROOM_KEY_INDEX_OFFSET + currentDoorIndex;
				collectedKeyIndices.insert(roomKeyIdx);
			}
		}
		for (size_t i = 0; i < roomDinamites.size(); ++i)
			roomDinamites[i]->update(deltaTime);
		for (size_t i = 0; i < roomPistoles.size(); ++i)
		{
			roomPistoles[i]->update(deltaTime);
			if (!roomPistoles[i]->isCollected() && roomPistoles[i]->collisionWithPlayer(player->getPosition(), player->getSize()))
			{
				roomPistoles[i]->collect();
				if (collectedRoomGunIndices.count(currentDoorIndex) == 0)
				{
					collectedRoomGunIndices.insert(currentDoorIndex);
					player->addGun();
				}
			}
		}
		for (size_t i = 0; i < roomBombes.size(); ++i)
		{
			roomBombes[i]->update(deltaTime);
			if (!roomBombes[i]->isCollected() && roomBombes[i]->collisionWithPlayer(player->getPosition(), player->getSize()))
			{
				roomBombes[i]->collect();
				if (collectedRoomBombIndices.count(currentDoorIndex) == 0)
				{
					collectedRoomBombIndices.insert(currentDoorIndex);
					player->addBomb();
				}
			}
		}

	}

	for (size_t i = 0; i < gunItems.size(); ++i)
	{
		gunItems[i]->update(deltaTime);
		if (gunItems[i]->collisionWithPlayer(player->getPosition(), player->getSize()))
		{
			gunItems[i]->collect();
			player->addGun();
		}
	}

	for (size_t i = 0; i < dinamites.size(); ++i)
	{
		dinamites[i]->update(deltaTime);
		if (dinamites[i]->shouldBePushedByPlayer(player->getPosition(), player->getSize(), dx))
			dinamites[i]->tryMove(dx);
	}

	if (!playerLockedByTransport && nJustPressed && player->useBomb())
	{
		PlayerBomb* bomb = new PlayerBomb();
		bomb->init(glm::ivec2(SCREEN_X, SCREEN_Y), texProgram);
		bomb->setTileMap(map);

		glm::ivec2 playerPos = player->getPosition();
		int dir = player->getFacingDirection();

		glm::ivec2 bombPos = playerPos;
		bombPos.x += (dir < 0) ? -8 : 8;
		bombPos.y += 16;

		bomb->setPosition(glm::vec2(float(bombPos.x), float(bombPos.y)));
		playerBombs.push_back(bomb);
	}

	if (!playerLockedByTransport && mJustPressed && player->useGun())
	{
		Bullet* bullet = new Bullet();
		int dir = player->getFacingDirection();

		bullet->init(glm::ivec2(SCREEN_X, SCREEN_Y), texProgram, dir, BulletOwner::Player);
		bullet->setTileMap(map);

		glm::ivec2 bulletPos = player->getPosition();
		glm::ivec2 playerSize = player->getSize();

		bulletPos.y += playerSize.y / 2;

		if (dir < 0)
			bulletPos.x -= TileConfig::Scale(16);
		else
			bulletPos.x += playerSize.x;

		bullet->setPosition(glm::vec2(float(bulletPos.x), float(bulletPos.y)));
		bullets.push_back(bullet);

		player->startShootAnimation();
		AudioManager::instance().playSFX("audio/847604__metris__gun-shot-fx.wav");
	}

	auto customEnemyHitsPlayer = [&](Enemy* enemy) -> bool
		{
			glm::ivec2 playerPos = player->getPosition();

			glm::ivec2 playerHitPos(
				playerPos.x + PLAYER_ENEMY_HITBOX_X_OFFSET,
				playerPos.y + PLAYER_ENEMY_HITBOX_Y_OFFSET
			);
			glm::ivec2 playerHitSize(
				PLAYER_ENEMY_HITBOX_WIDTH,
				PLAYER_ENEMY_HITBOX_HEIGHT
			);

			glm::ivec2 enemyPos = enemy->getPosition();
			glm::ivec2 enemyHitPos = enemyPos;
			glm::ivec2 enemyHitSize = enemy->getSize();

			if (dynamic_cast<Bird*>(enemy) != NULL)
			{
				enemyHitPos.x += BIRD_HITBOX_X_OFFSET;
				enemyHitPos.y += BIRD_HITBOX_Y_OFFSET;
				enemyHitSize = glm::ivec2(BIRD_HITBOX_WIDTH, BIRD_HITBOX_HEIGHT);
			}
			else if (dynamic_cast<Duck*>(enemy) != NULL)
			{
				enemyHitPos.x += DUCK_HITBOX_X_OFFSET;
				enemyHitPos.y += DUCK_HITBOX_Y_OFFSET;
				enemyHitSize = glm::ivec2(DUCK_HITBOX_WIDTH, DUCK_HITBOX_HEIGHT);
			}

			return overlaps(playerHitPos, playerHitSize, enemyHitPos, enemyHitSize);
		};

	for (size_t i = 0; i < enemies.size(); ++i)
	{
		enemies[i]->update(deltaTime, bullets);

		if (!transportActive && !player->isImmortal() &&
			!enemies[i]->isDying() && !enemies[i]->isDeadFinished() &&
			customEnemyHitsPlayer(enemies[i]))
		{
			onPlayerDeath();
			downKeyWasPressed = downPressed;
			nKeyWasPressed = nPressed;
			mKeyWasPressed = mPressed;
			gKeyWasPressed = gPressed;
			return;
		}
	}

	for (size_t i = 0; i < playerBombs.size(); ++i)
		playerBombs[i]->update(deltaTime);

	for (size_t i = 0; i < bullets.size(); )
	{
		bullets[i]->update(deltaTime);

		if (bullets[i]->getOwner() == BulletOwner::Enemy)
		{
			if (!transportActive && !player->isImmortal() &&
				bullets[i]->collisionWithRect(player->getPosition(), player->getSize()))
			{
				bullets[i]->destroy();
				onPlayerDeath();
				downKeyWasPressed = downPressed;
				nKeyWasPressed = nPressed;
				mKeyWasPressed = mPressed;
				gKeyWasPressed = gPressed;
				return;
			}
		}
		else
		{
			for (size_t j = 0; j < enemies.size(); ++j)
			{
				if (enemies[j]->isDying() || enemies[j]->isDeadFinished())
					continue;

				if (bullets[i]->collisionWithRect(enemies[j]->getPosition(), enemies[j]->getSize()))
				{
					bullets[i]->destroy();
					enemies[j]->startDeathExplosion();
					AudioManager::instance().playSFX("audio/8bit_bomb_explosion.wav");
					break;
				}
			}
		}

		if (!bullets[i]->isAlive())
		{
			delete bullets[i];
			bullets.erase(bullets.begin() + i);
		}
		else
		{
			++i;
		}
	}

	for (size_t i = 0; i < dinamites.size(); ++i)
	{
		if (!dinamites[i]->isActive() || dinamites[i]->isExploding())
			continue;

		for (size_t j = 0; j < enemies.size(); ++j)
		{
			if (enemies[j]->isDying() || enemies[j]->isDeadFinished())
				continue;

			if (dinamites[i]->collisionWithRect(enemies[j]->getPosition(), enemies[j]->getSize()))
			{
				dinamites[i]->explodeNow();
				enemies[j]->startDeathExplosion();
				AudioManager::instance().playSFX("audio/8bit_bomb_explosion.wav");
				break;
			}
		}
	}

	for (size_t i = 0; i < playerBombs.size(); ++i)
	{
		if (!playerBombs[i]->isAlive())
			continue;

		for (size_t j = 0; j < enemies.size(); ++j)
		{
			if (enemies[j]->isDying() || enemies[j]->isDeadFinished())
				continue;

			if (playerBombs[i]->collisionWithRect(enemies[j]->getPosition(), enemies[j]->getSize()))
			{
				playerBombs[i]->destroy();
				enemies[j]->startDeathExplosion();
				AudioManager::instance().playSFX("audio/8bit_bomb_explosion.wav");
				break;
			}
		}
	}

	for (size_t i = 0; i < playerBombs.size(); )
	{
		if (!playerBombs[i]->isAlive())
		{
			delete playerBombs[i];
			playerBombs.erase(playerBombs.begin() + i);
		}
		else
		{
			++i;
		}
	}

	for (size_t i = 0; i < enemies.size(); )
	{
		if (enemies[i]->isDeadFinished())
		{
			delete enemies[i];
			enemies.erase(enemies.begin() + i);
		}
		else
		{
			++i;
		}
	}

	updateCamera();

	downKeyWasPressed = downPressed;
	nKeyWasPressed = nPressed;
	mKeyWasPressed = mPressed;
	gKeyWasPressed = gPressed;
	kKeyWasPressed = kPressed;
}

void Scene::render()
{
	glm::mat4 modelview;

	texProgram.use();
	projection = glm::ortho(
		cameraOffset.x, cameraOffset.x + float(SCREEN_WIDTH),
		cameraOffset.y + float(SCREEN_HEIGHT), cameraOffset.y
	);
	texProgram.setUniformMatrix4f("projection", projection);
	texProgram.setUniform4f("color", 1.f, 1.f, 1.f, 1.f);

	modelview = glm::mat4(1.0f);
	texProgram.setUniformMatrix4f("modelview", modelview);
	texProgram.setUniform2f("texCoordDispl", 0.f, 0.f);

	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

	// ── MAIN MENU (renderitza al damunt de tot) ────────────────────
	if (sceneState == MAIN_MENU)
	{
		mainMenu.render();

		// Instruccions o crèdits oberts des del menú
		if (creditsScreen.isActive())
			creditsScreen.render();
		if (instructionsScreen.isActive())
			instructionsScreen.render();
		return;
	}

	if (sceneState == INSIDE_ROOM && roomMap != NULL)
	{
		roomMap->render();
		for (size_t i = 0; i < roomKeys.size(); ++i)
			roomKeys[i]->render();
		for (size_t i = 0; i < roomDinamites.size(); ++i)
			roomDinamites[i]->render();
		for (size_t i = 0; i < roomPistoles.size(); ++i)
			roomPistoles[i]->render();
		for (size_t i = 0; i < roomBombes.size(); ++i)
			roomBombes[i]->render();
	}
	else {

		if (map != NULL) map->render();

		for (size_t i = 0; i < keys.size(); ++i)
			keys[i]->render();

		for (size_t i = 0; i < speedItems.size(); ++i)
			speedItems[i]->render();

		for (size_t i = 0; i < immortalItems.size(); ++i)
			immortalItems[i]->render();

		for (size_t i = 0; i < bombItems.size(); ++i)
			bombItems[i]->render();

		for (size_t i = 0; i < gunItems.size(); ++i)
			gunItems[i]->render();

		for (size_t i = 0; i < dinamites.size(); ++i)
			dinamites[i]->render();

		for (size_t i = 0; i < playerBombs.size(); ++i)
			playerBombs[i]->render();

		for (size_t i = 0; i < enemies.size(); ++i)
			enemies[i]->render();

		for (size_t i = 0; i < bullets.size(); ++i)
			bullets[i]->render();
	}
	if (player != NULL)
		player->render();

	glDisable(GL_BLEND);

	if (creditsScreen.isActive())
	{
		creditsScreen.render();
		return;
	}

	if (instructionsScreen.isActive())
	{
		instructionsScreen.render();
		return;
	}

	hud.render(
		playerLives,
		(int)collectedKeyIndices.size(),
		totalKeysInLevel,
		player->getBombCount(),
		player->getGunCount(),
		player->getSpeedBoostTimerMs(),
		player->getImmortalTimerMs(),
		player->isImmortalToggleActive()
	);

	if (sceneState == LEVEL_TRANSITION)
	{
		// fade in: 0→600ms  alpha 0→1
		// hold:  600→1600ms  alpha 1
		// fade out: 1600→2200ms  alpha 1→0
		float alpha = 0.f;
		const float fadeIn = 600.f;
		const float hold = 1000.f;
		const float fadeOut = 600.f;

		if (transitionTimerMs < fadeIn)
			alpha = transitionTimerMs / fadeIn;
		else if (transitionTimerMs < fadeIn + hold)
			alpha = 1.f;
		else
			alpha = 1.f - (transitionTimerMs - fadeIn - hold) / fadeOut;

		alpha = std::max(0.f, std::min(1.f, alpha));
		hud.renderLevelTransition(transitionTargetLevel, alpha);
	}
	else if (sceneState == GAME_OVER)
	{
		hud.renderGameOver(gameOverPromptVisible, gameOverSelectedOption);
	}
	else if (sceneState == VICTORY)
	{
		hud.renderVictory();
	}
}

void Scene::initShaders()
{
	Shader vShader, fShader;

	vShader.initFromFile(VERTEX_SHADER, "shaders/texture.vert");
	if (!vShader.isCompiled())
	{
		std::cout << "Vertex Shader Error" << std::endl;
		std::cout << vShader.log() << std::endl << std::endl;
	}

	fShader.initFromFile(FRAGMENT_SHADER, "shaders/texture.frag");
	if (!fShader.isCompiled())
	{
		std::cout << "Fragment Shader Error" << std::endl;
		std::cout << fShader.log() << std::endl << std::endl;
	}

	texProgram.init();
	texProgram.addShader(vShader);
	texProgram.addShader(fShader);
	texProgram.link();

	if (!texProgram.isLinked())
	{
		std::cout << "Shader Linking Error" << std::endl;
		std::cout << texProgram.log() << std::endl << std::endl;
	}

	texProgram.bindFragmentOutput("outColor");
	vShader.free();
	fShader.free();
}

void Scene::updateCamera()
{
	if (player == NULL) return;

	TileMap* currentMap = (sceneState == INSIDE_ROOM && roomMap != NULL) ? roomMap : map;
	if (currentMap == NULL) return;

	glm::ivec2 playerPos = player->getPosition();
	glm::ivec2 playerSize = player->getSize();

	float centerX = playerPos.x + playerSize.x / 2.f;
	float centerY = playerPos.y + playerSize.y / 2.f;

	float camX = centerX - SCREEN_WIDTH / 2.f;
	float camY = centerY - SCREEN_HEIGHT / 2.f;

	float mapPixelW = currentMap->getMapWidth() * currentMap->getTileSize();
	float mapPixelH = currentMap->getMapHeight() * currentMap->getTileSize();

	camX = glm::clamp(camX, 0.f, glm::max(0.f, mapPixelW - float(SCREEN_WIDTH)));
	camY = glm::clamp(camY, 0.f, glm::max(0.f, mapPixelH - float(SCREEN_HEIGHT)));

	cameraOffset = glm::vec2(camX, camY);
}

void Scene::checkDoorInteraction()
{
	if (player == NULL || map == NULL) return;
	if (transportActive) return;

	bool upPressed = Game::instance().getKey(GLFW_KEY_UP);
	if (!upPressed) return;

	glm::ivec2 playerPos = player->getPosition();
	glm::ivec2 playerSize = player->getSize();
	TileMap* currentMap = (sceneState == INSIDE_ROOM && roomMap != NULL) ? roomMap : map;

	int tileX = (playerPos.x + playerSize.x / 2) / currentMap->getTileSize();
	int tileYBottom = (playerPos.y + playerSize.y - 1) / currentMap->getTileSize();
	int tileYTop = tileYBottom - 1;

	int bottom = currentMap->getTileAt(tileX, tileYBottom);
	int top = currentMap->getTileAt(tileX, tileYTop);

	auto isClosedDoor = [&](int b, int t) {
		return (b == 193 && t == 177) ||
			(b == 195 && t == 179) ||
			(b == 197 && t == 181);
	};

	auto openDoorTiles = [&](int& b, int& t) {
		if (b == 193 && t == 177) { b = 194; t = 178; }
		else if (b == 195 && t == 179) { b = 196; t = 180; }
		else if (b == 197 && t == 181) { b = 198; t = 182; }
	};

	if (sceneState == WORLD)
	{
		if (isClosedDoor(bottom, top))
		{
			for (int i = 0; i < (int)doors.size(); ++i)
			{
				if (doors[i].tilePos.x == tileX && doors[i].tilePos.y == tileYBottom)
				{
					currentDoorIndex = i;
					int newBottom = bottom;
					int newTop = top;
					openDoorTiles(newBottom, newBottom);

					map->setTile(tileX, tileYBottom, newBottom, texProgram);
					map->setTile(tileX, tileYTop, newBottom, texProgram);
					loadRoom(doors[i].objectType);
					sceneState = INSIDE_ROOM;
					return;
				}
			}
		}
	}
	else if (sceneState == INSIDE_ROOM)
	{
		if (isClosedDoor(bottom, top))
		{
			unloadRoom();
			sceneState = WORLD;
		}
	}
}

void Scene::loadRoom(const string& objectType)
{
	roomMap = TileMap::createTileMap(
		ROOM_TILEMAP_FILE,
		ROOM_COLLISION_FILE,
		glm::vec2(0, 0),
		texProgram
	);

	std::cout << "roomMap tileSize=" << roomMap->getTileSize()
		<< " mapSize=(" << roomMap->getMapWidth()
		<< "," << roomMap->getMapHeight() << ")" << std::endl;
	std::cout << "Colocando player en ROOM_DOOR_TILE=("
		<< ROOM_DOOR_TILE_X << "," << ROOM_DOOR_TILE_Y << ")"
		<< " px=(" << ROOM_DOOR_TILE_X * roomMap->getTileSize()
		<< "," << ROOM_DOOR_TILE_Y * roomMap->getTileSize() << ")" << std::endl;

	if (objectType == "key")
	{
		int roomKeyIdx = ROOM_KEY_INDEX_OFFSET + currentDoorIndex;

		Key* key = new Key();
		glm::vec2 keySpritePos(64.f / 256.f, 80.f / 256.f);
		key->init(glm::ivec2(0, 0), texProgram, keySpritePos);
		key->setPosition(glm::vec2(
			ROOM_OBJECT_TILE_X * roomMap->getTileSize(),
			ROOM_OBJECT_TILE_Y * roomMap->getTileSize()
		));
		key->setTileMap(roomMap);

		if (collectedKeyIndices.count(roomKeyIdx))
			key->collect();

		roomKeys.push_back(key);
	}
	else if (objectType == "dinamite")
	{
		Dinamite* din = new Dinamite();
		glm::vec2 dinSpritePos(112.f / 256.f, 80.f / 256.f);
		din->init(glm::ivec2(0, 0), texProgram, dinSpritePos);
		din->setPosition(glm::vec2(
			ROOM_OBJECT_TILE_X * roomMap->getTileSize(),
			ROOM_OBJECT_TILE_Y * roomMap->getTileSize()
		));
		din->setTileMap(roomMap);
		roomDinamites.push_back(din);
	}
	else if (objectType == "pistola")
	{
		int idx = currentDoorIndex;
		Item* item = new Item();
		glm::vec2 spritePos(0.f, 0.f);
		spritePos = glm::vec2(128.f / 256.f, 80.f / 256.f);

		item->init(glm::ivec2(0, 0), texProgram, spritePos);
		item->setPosition(glm::vec2(
			ROOM_OBJECT_TILE_X * roomMap->getTileSize(),
			ROOM_OBJECT_TILE_Y * roomMap->getTileSize()
		));
		item->setTileMap(roomMap);
		if (collectedRoomGunIndices.count(idx))
			item->collect();
		roomPistoles.push_back(item);
		
	}
	else if (objectType == "bomba")
	{
		int idx = currentDoorIndex;
		Item* item = new Item();
		glm::vec2 spritePos(0.f, 0.f);
		spritePos = glm::vec2(176.f / 256.f, 80.f / 256.f);

		item->init(glm::ivec2(0, 0), texProgram, spritePos);
		item->setPosition(glm::vec2(
			ROOM_OBJECT_TILE_X * roomMap->getTileSize(),
			ROOM_OBJECT_TILE_Y * roomMap->getTileSize()
		));
		item->setTileMap(roomMap);
		if (collectedRoomBombIndices.count(idx))
			item->collect();
		roomBombes.push_back(item);

	}

	player->setTileMap(roomMap);
	player->setPosition(glm::vec2(
		ROOM_DOOR_TILE_X * roomMap->getTileSize(),
		ROOM_DOOR_TILE_Y * roomMap->getTileSize()
	));
}

void Scene::unloadRoom()
{
	if (roomMap != NULL)
	{
		delete roomMap;
		roomMap = NULL;
	}

	for (size_t i = 0; i < roomKeys.size(); ++i)
		delete roomKeys[i];
	roomKeys.clear();

	for (size_t i = 0; i < roomDinamites.size(); ++i)
		delete roomDinamites[i];
	roomDinamites.clear();

	for (size_t i = 0; i < roomPistoles.size(); ++i)
		delete roomPistoles[i];
	roomPistoles.clear();

	for (size_t i = 0; i < roomBombes.size(); ++i)
		delete roomBombes[i];
	roomBombes.clear();

	if (currentDoorIndex >= 0 && map != NULL && player != NULL)
	{
		glm::vec2 returnPos = glm::vec2(
			doors[currentDoorIndex].tilePos.x * map->getTileSize(),
			(doors[currentDoorIndex].tilePos.y) * map->getTileSize()
		);
		std::cout << "unloadRoom: colocando player en tilePos=("
			<< doors[currentDoorIndex].tilePos.x << ","
			<< doors[currentDoorIndex].tilePos.y
			<< ") px=(" << returnPos.x << "," << returnPos.y << ")" << std::endl;
		player->setTileMap(map);
		player->setPosition(returnPos);
		currentDoorIndex = -1;
	}
}

void Scene::startDoorTransport(bool entering)
{
	transportActive = true;
	activeTransportType = TransportType::Door;
	transportFromLeft = (player->getFacingDirection() > 0);
	transportTimerMs = 0.f;
	transportDurationMs = 500.f;

	player->resetRenderStyle();
	player->setDoorEnterAnimation();
	AudioManager::instance().playSFX("audio/426590__mootmcnoodles__door-open-medium-distance.wav");

	stairsPhase = 1;
	stairsPhaseTimerMs = 0.f;
	stairsPhaseDurationMs = transportDurationMs;

	glm::ivec2 currentPos = player->getPosition();
	int tileSize = ((sceneState == INSIDE_ROOM && roomMap != NULL) ? roomMap : map)->getTileSize();
	int playerWidth = player->getSize().x;
	int tileX = (currentPos.x + playerWidth / 2) / tileSize;
	float centeredX = float(tileX * tileSize + (tileSize - playerWidth) / 2);

	stairsPhaseStartPx = glm::vec2(float(currentPos.x), float(currentPos.y));
	stairsPhaseEndPx = glm::vec2(centeredX, float(currentPos.y));

	// guardamos si estamos entrando para usarlo en updateTransport
	doorTransportEntering = entering;
}

void Scene::onPlayerDeath()
{
	--playerLives;

	if (playerLives <= 0)
	{
		AudioManager::instance().stopMusic();
		AudioManager::instance().playSFX("audio/533034__evretro__8-bit-game-over-soundtune.wav");
		playerLives = 3;
		sceneState = GAME_OVER;
		gameOverTimerMs = 0.f;
		gameOverPromptVisible = false;
		gameOverBlinkTimerMs = 0.f;
		gameOverSelectedOption = 0;          
		gameOverUpWasPressed = false;      
		gameOverDownWasPressed = false;
	}
	else
	{
		loadLevel(currentLevel);
	}
}

void Scene::startLevelTransition(int targetLevel)
{
	AudioManager::instance().playSFX("audio/122255__jivatma07__level_complete.wav");
	transitionTargetLevel = targetLevel;
	transitionTimerMs = 0.f;
	transitionTotalMs = 2200.f;  // fade in 600ms, stay 1000ms, fade out 600ms
	sceneState = LEVEL_TRANSITION;
}
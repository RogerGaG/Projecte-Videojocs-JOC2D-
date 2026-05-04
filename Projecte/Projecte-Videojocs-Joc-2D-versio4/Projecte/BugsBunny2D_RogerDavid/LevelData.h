#ifndef _LEVEL_DATA_INCLUDE
#define _LEVEL_DATA_INCLUDE

#include <string>
#include <vector>
#include <glm/glm.hpp>

using namespace std;

struct KeyData
{
	glm::ivec2 tilePos;
};

struct DinamiteData
{
	glm::ivec2 tilePos;
};

struct UpBlockData
{
	glm::ivec2 tilePos;
	int jumpHeightTiles;
};

struct DoorData {
	glm::ivec2 tilePos;
	string objectType;
};

enum class TransportType
{
	Teleport,
	Escaleras,
	Tube,
	Door
};

struct TransportData
{
	TransportType type;
	glm::ivec2 tilePosA;
	glm::ivec2 tilePosB;
};

struct GenericObjectData
{
	string type;
	vector<string> params;
};

struct ExitDoorData
{
	glm::ivec2 tilePos;
};

struct LevelData
{
	string tilemapFile;
	string collisionmapFile;
	glm::ivec2 playerSpawnTile = glm::ivec2(0, 0);

	vector<KeyData> keys;
	vector<DinamiteData> dinamites;
	vector<TransportData> transports;
	vector<GenericObjectData> pendingObjects;
	vector<DoorData> doors;
	vector<UpBlockData> upBlocks;

	ExitDoorData exitDoor;
	bool hasExitDoor = false;
	int totalKeys = 0; // total de llaves del nivel (world + room), se calcula al cargar
};

bool loadLevelData(const string& filename, LevelData& levelData);

#endif // _LEVEL_DATA_INCLUDE
#ifndef _TILE_MAP_INCLUDE
#define _TILE_MAP_INCLUDE

#include <string>
#include <glm/glm.hpp>
#include "Texture.h"
#include "ShaderProgram.h"

using namespace std;

class TileMap
{
private:
	TileMap(const string& levelFile, const string& collisionFile, const glm::vec2& minCoords, ShaderProgram& program);

public:
	static TileMap* createTileMap(const string& levelFile, const string& collisionFile,
		const glm::vec2& minCoords, ShaderProgram& program);

	~TileMap();

	void render() const;
	void free();

	int getTileSize() const { return tileSize; }
	int getMapWidth() const { return mapSize.x; }
	int getMapHeight() const { return mapSize.y; }

	bool collisionMoveLeft(const glm::ivec2& pos, const glm::ivec2& size) const;
	bool collisionMoveRight(const glm::ivec2& pos, const glm::ivec2& size) const;
	bool collisionMoveDown(const glm::ivec2& pos, const glm::ivec2& size, int* posY, bool vinesAreFloor = true) const;

	bool isVineTile(int x, int y) const;
	bool isVineAtWorldPos(int worldX, int worldY) const;
	bool rectOverlapsVine(const glm::ivec2& pos, const glm::ivec2& size) const;

	int getCollisionValueAt(int x, int y) const;
	bool isSlopeTile(int x, int y) const;

	int getTileAt(int x, int y) const;
	void setTile(int x, int y, int value, ShaderProgram& program);

private:
	bool loadLevel(const string& levelFile);
	bool loadCollisionMap(const string& collisionFile);
	bool isSolid(int x, int y) const;
	bool isVineValue(int value) const;
	void prepareArrays(const glm::vec2& minCoords, ShaderProgram& program);

	int getCollisionValue(int x, int y) const;
	bool isSlopeValue(int value) const;
	int getSlopeSurfaceY(int value, int worldX, int tileX, int tileY) const;

private:
	GLuint vao;
	GLuint vbo;
	GLint posLocation, texCoordLocation;
	int nTiles;
	glm::ivec2 position, mapSize, tilesheetSize, collisionMapSize;
	int tileSize, blockSize;
	Texture tilesheet;
	glm::vec2 tileTexSize;
	int* map;
	int* collisionMap;
	glm::vec2 minCoords;
	ShaderProgram* shaderProgram;

};

#endif // _TILE_MAP_INCLUDE

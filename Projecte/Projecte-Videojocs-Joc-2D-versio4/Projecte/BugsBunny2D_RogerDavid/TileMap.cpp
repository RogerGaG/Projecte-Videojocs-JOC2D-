#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <algorithm>
#include <cstdlib>
#include "TileMap.h"
#include "TileConfig.h"

using namespace std;

TileMap* TileMap::createTileMap(const string& levelFile, const string& collisionFile,
	const glm::vec2& minCoords, ShaderProgram& program)
{
	TileMap* map = new TileMap(levelFile, collisionFile, minCoords, program);
	return map;
}

TileMap::TileMap(const string& levelFile, const string& collisionFile,
	const glm::vec2& minCoords, ShaderProgram& program)
{
	this->minCoords = minCoords;
	this->shaderProgram = &program;
	map = NULL;
	collisionMap = NULL;
	nTiles = 0;
	vao = 0;
	vbo = 0;

	if (loadLevel(levelFile) && loadCollisionMap(collisionFile))
		prepareArrays(minCoords, program);
}

TileMap::~TileMap()
{
	if (map != NULL)
		delete[] map;
	if (collisionMap != NULL)
		delete[] collisionMap;
	free();
}

void TileMap::render() const
{
	glEnable(GL_TEXTURE_2D);
	tilesheet.use();
	glBindVertexArray(vao);
	glEnableVertexAttribArray(posLocation);
	glEnableVertexAttribArray(texCoordLocation);
	glDrawArrays(GL_TRIANGLES, 0, 6 * nTiles);
	glDisable(GL_TEXTURE_2D);
}

void TileMap::free()
{
	if (vao != 0) glDeleteVertexArrays(1, &vao);
	if (vbo != 0) glDeleteBuffers(1, &vbo);
	vao = 0;
	vbo = 0;
}

bool TileMap::loadLevel(const string& levelFile)
{
	ifstream fin(levelFile.c_str());
	string header, tilesheetFile;

	if (!fin.is_open()) {
		cout << "Error: no se puede abrir el nivel " << levelFile << endl;
		return false;
	}

	fin >> header;
	if (header != "TILEMAP") {
		cout << "Error: el fichero " << levelFile << " no empieza por TILEMAP" << endl;
		return false;
	}

	fin >> mapSize.x >> mapSize.y;
	tileSize = TileConfig::TILE_SIZE;
	blockSize = tileSize;
	fin >> tilesheetFile;

	if (!tilesheet.loadFromFile(tilesheetFile, TEXTURE_PIXEL_FORMAT_RGBA)) {
		cout << "Error: no se puede cargar el tilesheet " << tilesheetFile << endl;
		return false;
	}

	tilesheet.setWrapS(GL_CLAMP_TO_EDGE);
	tilesheet.setWrapT(GL_CLAMP_TO_EDGE);
	tilesheet.setMinFilter(GL_NEAREST);
	tilesheet.setMagFilter(GL_NEAREST);

	fin >> tilesheetSize.x >> tilesheetSize.y;
	tileTexSize = glm::vec2(1.f / tilesheetSize.x, 1.f / tilesheetSize.y);

	map = new int[mapSize.x * mapSize.y];

	for (int j = 0; j < mapSize.y; ++j)
	{
		for (int i = 0; i < mapSize.x; ++i)
		{
			if (!(fin >> map[j * mapSize.x + i])) {
				cout << "Error: no se pudo leer el tile (" << i << ", " << j << ")" << endl;
				return false;
			}
		}
	}

	fin.close();
	return true;
}

void TileMap::prepareArrays(const glm::vec2& minCoords, ShaderProgram& program)
{
	int tile;
	glm::vec2 posTile, texCoordTile[2];
	vector<float> vertices;

	nTiles = 0;

	for (int j = 0; j < mapSize.y; ++j)
	{
		for (int i = 0; i < mapSize.x; ++i)
		{
			tile = map[j * mapSize.x + i];
			if (tile != 0)
			{
				nTiles++;

				posTile = glm::vec2(
					minCoords.x + i * tileSize,
					minCoords.y + j * tileSize
				);

				// Coordenades exactes de la tile dins del tileset.
				// No retallem mig texel perquè això t'estava menjant part de la tile.
				texCoordTile[0] = glm::vec2(
					float((tile - 1) % tilesheetSize.x) / float(tilesheetSize.x),
					float((tile - 1) / tilesheetSize.x) / float(tilesheetSize.y)
				);

				texCoordTile[1] = texCoordTile[0] + tileTexSize;

				vertices.push_back(posTile.x);               vertices.push_back(posTile.y);
				vertices.push_back(texCoordTile[0].x);       vertices.push_back(texCoordTile[0].y);
				vertices.push_back(posTile.x + blockSize);   vertices.push_back(posTile.y);
				vertices.push_back(texCoordTile[1].x);       vertices.push_back(texCoordTile[0].y);
				vertices.push_back(posTile.x + blockSize);   vertices.push_back(posTile.y + blockSize);
				vertices.push_back(texCoordTile[1].x);       vertices.push_back(texCoordTile[1].y);

				vertices.push_back(posTile.x);               vertices.push_back(posTile.y);
				vertices.push_back(texCoordTile[0].x);       vertices.push_back(texCoordTile[0].y);
				vertices.push_back(posTile.x + blockSize);   vertices.push_back(posTile.y + blockSize);
				vertices.push_back(texCoordTile[1].x);       vertices.push_back(texCoordTile[1].y);
				vertices.push_back(posTile.x);               vertices.push_back(posTile.y + blockSize);
				vertices.push_back(texCoordTile[0].x);       vertices.push_back(texCoordTile[1].y);
			}
		}
	}

	glGenVertexArrays(1, &vao);
	glBindVertexArray(vao);

	glGenBuffers(1, &vbo);
	glBindBuffer(GL_ARRAY_BUFFER, vbo);

	if (!vertices.empty())
		glBufferData(GL_ARRAY_BUFFER, 24 * nTiles * sizeof(float), &vertices[0], GL_STATIC_DRAW);
	else
		glBufferData(GL_ARRAY_BUFFER, 0, nullptr, GL_STATIC_DRAW);

	posLocation = program.bindVertexAttribute("position", 2, 4 * sizeof(float), 0);
	texCoordLocation = program.bindVertexAttribute("texCoord", 2, 4 * sizeof(float), (void*)(2 * sizeof(float)));
}

bool TileMap::loadCollisionMap(const string& collisionFile)
{
	ifstream fin(collisionFile.c_str());
	string header;

	if (!fin.is_open()) {
		cout << "Error: no se puede abrir el fichero de colisiones " << collisionFile << endl;
		return false;
	}

	fin >> header;
	if (header != "TILEMAP") {
		cout << "Error: el fichero de colisiones no empieza por TILEMAP" << endl;
		return false;
	}

	fin >> collisionMapSize.x >> collisionMapSize.y;

	int collisionTileSize, collisionBlockSize;
	collisionTileSize = TileConfig::TILE_SIZE;
	collisionBlockSize = collisionTileSize;

	int collisionTilesheetW, collisionTilesheetH;
	fin >> collisionTilesheetW >> collisionTilesheetH;

	if (collisionMapSize.x != mapSize.x || collisionMapSize.y != mapSize.y) {
		cout << "Error: el mapa visual y el collision map no tienen el mismo tamano" << endl;
		return false;
	}

	collisionMap = new int[collisionMapSize.x * collisionMapSize.y];

	for (int j = 0; j < collisionMapSize.y; ++j)
	{
		for (int i = 0; i < collisionMapSize.x; ++i)
		{
			if (!(fin >> collisionMap[j * collisionMapSize.x + i])) {
				cout << "Error leyendo collision tile (" << i << ", " << j << ")" << endl;
				return false;
			}
		}
	}

	fin.close();
	return true;
}

int TileMap::getCollisionValue(int x, int y) const
{
	if (x < 0 || x >= collisionMapSize.x || y < 0 || y >= collisionMapSize.y)
		return 5;

	return collisionMap[y * collisionMapSize.x + x];
}

bool TileMap::isVineValue(int value) const
{
	return value == 4;
}

bool TileMap::isSolid(int x, int y) const
{
	int value = getCollisionValue(x, y);
	return value == 5;
}

bool TileMap::isVineTile(int x, int y) const
{
	return isVineValue(getCollisionValue(x, y));
}

int TileMap::getCollisionValueAt(int x, int y) const
{
	return getCollisionValue(x, y);
}

bool TileMap::isSlopeTile(int x, int y) const
{
	return isSlopeValue(getCollisionValue(x, y));
}

bool TileMap::isVineAtWorldPos(int worldX, int worldY) const
{
	int tileX = worldX / tileSize;
	int tileY = worldY / tileSize;
	return isVineTile(tileX, tileY);
}

bool TileMap::rectOverlapsVine(const glm::ivec2& pos, const glm::ivec2& size) const
{
	int x0 = pos.x / tileSize;
	int x1 = (pos.x + size.x - 1) / tileSize;
	int y0 = pos.y / tileSize;
	int y1 = (pos.y + size.y - 1) / tileSize;

	for (int y = y0; y <= y1; ++y)
	{
		for (int x = x0; x <= x1; ++x)
		{
			if (isVineTile(x, y))
				return true;
		}
	}

	return false;
}

bool TileMap::isSlopeValue(int value) const
{
	return value == 2 || value == 3;
}

int TileMap::getSlopeSurfaceY(int value, int worldX, int tileX, int tileY) const
{
	int tileWorldX = tileX * tileSize;
	int tileWorldY = tileY * tileSize;

	int localX = worldX - tileWorldX;
	if (localX < 0) localX = 0;
	if (localX >= tileSize) localX = tileSize - 1;

	if (value == 2)
		return tileWorldY + (tileSize - 1 - localX);

	return tileWorldY + localX;
}

bool TileMap::collisionMoveLeft(const glm::ivec2& pos, const glm::ivec2& size) const
{
	int x = pos.x / tileSize;
	int y0 = pos.y / tileSize;
	int y1 = (pos.y + size.y - 1) / tileSize;

	for (int y = y0; y <= y1; ++y)
	{
		if (isSolid(x, y))
			return true;
	}

	return false;
}

bool TileMap::collisionMoveRight(const glm::ivec2& pos, const glm::ivec2& size) const
{
	int x = (pos.x + size.x - 1) / tileSize;
	int y0 = pos.y / tileSize;
	int y1 = (pos.y + size.y - 1) / tileSize;

	for (int y = y0; y <= y1; ++y)
	{
		if (isSolid(x, y))
			return true;
	}

	return false;
}

bool TileMap::collisionMoveDown(const glm::ivec2& pos, const glm::ivec2& size, int* posY, bool vinesAreFloor) const
{
	const int SNAP_DOWN = TileConfig::Scale(4);
	const int SNAP_UP = TileConfig::Scale(8);

	int currentY = *posY;
	int bestY = currentY;
	bool found = false;

	int sampleXs[5] = {
		pos.x + 1,
		pos.x + size.x / 4,
		pos.x + size.x / 2,
		pos.x + (3 * size.x) / 4,
		pos.x + size.x - 2
	};

	int footPixel = currentY + size.y - 1;
	int y0 = (footPixel - SNAP_UP) / tileSize;
	int y1 = (footPixel + SNAP_DOWN) / tileSize;

	if (y0 < 0) y0 = 0;

	for (int i = 0; i < 5; ++i)
	{
		int sampleX = sampleXs[i];
		int tileX = sampleX / tileSize;

		for (int tileY = y0; tileY <= y1; ++tileY)
		{
			int value = getCollisionValue(tileX, tileY);
			int candidateY;
			bool validCandidate = false;

			if (value == 1 || value == 5 || (vinesAreFloor && value == 4))
			{
				candidateY = tileY * tileSize - size.y;
				validCandidate = true;
			}
			else if (isSlopeValue(value))
			{
				int surfaceY = getSlopeSurfaceY(value, sampleX, tileX, tileY);
				candidateY = surfaceY - size.y + 1;
				validCandidate = true;
			}

			if (validCandidate)
			{
				int delta = candidateY - currentY;

				if (delta >= -SNAP_UP && delta <= SNAP_DOWN)
				{
					if (!found || candidateY < bestY)
					{
						bestY = candidateY;
						found = true;
					}
				}
			}
		}
	}

	if (found)
	{
		*posY = bestY;
		return true;
	}

	return false;
}

int TileMap::getTileAt(int x, int y) const
{
	if (x < 0 || x >= mapSize.x || y < 0 || y >= mapSize.y)
		return 0;
	return map[y * mapSize.x + x];
}

void TileMap::setTile(int x, int y, int value, ShaderProgram& program)
{
	if (x < 0 || x >= mapSize.x || y < 0 || y >= mapSize.y)
		return;

	map[y * mapSize.x + x] = value;

	free();
	prepareArrays(minCoords, program);
}
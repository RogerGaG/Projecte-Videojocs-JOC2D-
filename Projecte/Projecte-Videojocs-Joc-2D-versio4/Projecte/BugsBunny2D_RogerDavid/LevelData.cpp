#include <fstream>
#include <iostream>
#include <sstream>
#include <vector>
#include <cctype>
#include "LevelData.h"

static vector<string> split(const string& line)
{
	vector<string> tokens;
	istringstream iss(line);
	string token;

	while (iss >> token)
		tokens.push_back(token);

	return tokens;
}

static bool isNumber(const string& s)
{
	if (s.empty()) return false;

	size_t i = 0;
	if (s[0] == '-' || s[0] == '+') i = 1;
	if (i >= s.size()) return false;

	for (; i < s.size(); ++i)
	{
		if (!isdigit(static_cast<unsigned char>(s[i])))
			return false;
	}
	return true;
}

static bool readTwoIntEntry(const vector<string>& entry, int& x, int& y)
{
	if (entry.size() < 2) return false;
	if (!isNumber(entry[0]) || !isNumber(entry[1])) return false;

	x = stoi(entry[0]);
	y = stoi(entry[1]);
	return true;
}

static bool readFourIntEntry(const vector<string>& entry, int& x1, int& y1, int& x2, int& y2)
{
	if (entry.size() < 4) return false;
	if (!isNumber(entry[0]) || !isNumber(entry[1]) || !isNumber(entry[2]) || !isNumber(entry[3]))
		return false;

	x1 = stoi(entry[0]);
	y1 = stoi(entry[1]);
	x2 = stoi(entry[2]);
	y2 = stoi(entry[3]);
	return true;
}

bool loadLevelData(const string& filename, LevelData& levelData)
{
	ifstream fin(filename.c_str());
	string line;

	if (!fin.is_open()) {
		cout << "Error: no se puede abrir el fichero de datos del nivel " << filename << endl;
		return false;
	}

	levelData = LevelData();

	if (!getline(fin, line)) {
		cout << "Error: fichero vacio " << filename << endl;
		return false;
	}
	{
		vector<string> tokens = split(line);
		if (tokens.empty() || tokens[0] != "LEVEL") {
			cout << "Error: el fichero " << filename << " no empieza por LEVEL" << endl;
			return false;
		}
	}

	if (!getline(fin, line)) {
		cout << "Error: falta la linea de tilemap en " << filename << endl;
		return false;
	}
	{
		vector<string> tokens = split(line);
		if (tokens.size() < 2 || tokens[0] != "tilemap") {
			cout << "Error: se esperaba 'tilemap <ruta>'" << endl;
			return false;
		}
		levelData.tilemapFile = tokens[1];
	}

	if (!getline(fin, line)) {
		cout << "Error: falta la linea de collisionmap en " << filename << endl;
		return false;
	}
	{
		vector<string> tokens = split(line);
		if (tokens.size() < 2 || tokens[0] != "collisionmap") {
			cout << "Error: se esperaba 'collisionmap <ruta>'" << endl;
			return false;
		}
		levelData.collisionmapFile = tokens[1];
	}

	while (getline(fin, line))
	{
		vector<string> tokens = split(line);

		if (tokens.empty())
			continue;

		if (tokens.size() == 1 && tokens[0] == "final")
			break;

		if (tokens[0] == "bugs")
		{
			if (tokens.size() < 3 || !isNumber(tokens[1]) || !isNumber(tokens[2])) {
				cout << "Error: formato invalido en bloque 'bugs'" << endl;
				return false;
			}

			levelData.playerSpawnTile = glm::ivec2(stoi(tokens[1]), stoi(tokens[2]));
			continue;
		}

		if (tokens[0] == "keys")
		{
			if (tokens.size() < 2 || !isNumber(tokens[1])) {
				cout << "Error: formato invalido en bloque 'keys'" << endl;
				return false;
			}

			int count = stoi(tokens[1]);
			levelData.keys.clear();

			for (int i = 0; i < count; ++i)
			{
				if (!getline(fin, line)) {
					cout << "Error: faltan lineas del bloque 'keys'" << endl;
					return false;
				}

				vector<string> entry = split(line);
				int x, y;
				if (!readTwoIntEntry(entry, x, y)) {
					cout << "Error: entrada invalida en bloque 'keys'" << endl;
					return false;
				}

				KeyData keyData;
				keyData.tilePos = glm::ivec2(x, y);
				levelData.keys.push_back(keyData);
			}
			continue;
		}


		if (tokens[0] == "dinamites")
		{
			if (tokens.size() < 2 || !isNumber(tokens[1])) {
				cout << "Error: formato invalido en bloque 'dinamites'" << endl;
				return false;
			}

			int count = stoi(tokens[1]);
			levelData.dinamites.clear();

			for (int i = 0; i < count; ++i)
			{
				if (!getline(fin, line)) {
					cout << "Error: faltan lineas del bloque 'dinamites'" << endl;
					return false;
				}

				vector<string> entry = split(line);
				int x, y;
				if (!readTwoIntEntry(entry, x, y)) {
					cout << "Error: entrada invalida en bloque 'dinamites'" << endl;
					return false;
				}

				DinamiteData dinamiteData;
				dinamiteData.tilePos = glm::ivec2(x, y);
				levelData.dinamites.push_back(dinamiteData);
			}
			continue;
		}

		if (tokens[0] == "teleport")
		{
			if (tokens.size() < 2 || !isNumber(tokens[1])) {
				cout << "Error: formato invalido en bloque 'teleport'" << endl;
				return false;
			}

			int count = stoi(tokens[1]);

			for (int i = 0; i < count; ++i)
			{
				if (!getline(fin, line)) {
					cout << "Error: faltan lineas del bloque 'teleport'" << endl;
					return false;
				}

				vector<string> entry = split(line);
				int x1, y1, x2, y2;
				if (!readFourIntEntry(entry, x1, y1, x2, y2)) {
					cout << "Error: entrada invalida en bloque 'teleport'" << endl;
					return false;
				}

				TransportData data;
				data.type = TransportType::Teleport;
				data.tilePosA = glm::ivec2(x1, y1);
				data.tilePosB = glm::ivec2(x2, y2);
				levelData.transports.push_back(data);
			}
			continue;
		}

		if (tokens[0] == "escaleras")
		{
			if (tokens.size() < 2 || !isNumber(tokens[1])) {
				cout << "Error: formato invalido en bloque 'escaleras'" << endl;
				return false;
			}

			int count = stoi(tokens[1]);

			for (int i = 0; i < count; ++i)
			{
				if (!getline(fin, line)) {
					cout << "Error: faltan lineas del bloque 'escaleras'" << endl;
					return false;
				}

				vector<string> entry = split(line);
				int x1, y1, x2, y2;
				if (!readFourIntEntry(entry, x1, y1, x2, y2)) {
					cout << "Error: entrada invalida en bloque 'escaleras'" << endl;
					return false;
				}

				TransportData data;
				data.type = TransportType::Escaleras;
				data.tilePosA = glm::ivec2(x1, y1);
				data.tilePosB = glm::ivec2(x2, y2);
				levelData.transports.push_back(data);
			}
			continue;
		}

		if (tokens[0] == "tube")
		{
			if (tokens.size() < 2 || !isNumber(tokens[1])) {
				cout << "Error: formato invalido en bloque 'tube'" << endl;
				return false;
			}

			int count = stoi(tokens[1]);

			for (int i = 0; i < count; ++i)
			{
				if (!getline(fin, line)) {
					cout << "Error: faltan lineas del bloque 'tube'" << endl;
					return false;
				}

				vector<string> entry = split(line);
				int x1, y1, x2, y2;
				if (!readFourIntEntry(entry, x1, y1, x2, y2)) {
					cout << "Error: entrada invalida en bloque 'tube'" << endl;
					return false;
				}

				TransportData data;
				data.type = TransportType::Tube;
				data.tilePosA = glm::ivec2(x1, y1);
				data.tilePosB = glm::ivec2(x2, y2);
				levelData.transports.push_back(data);
			}
			continue;
		}

		if (tokens[0] == "doors")
		{ 
			if (tokens.size() < 2 || !isNumber(tokens[1])) {
				cout << "Error: formato invalido en bloque 'doors'" << endl;
				return false;
			}

			int count = stoi(tokens[1]);
			levelData.doors.clear();

			for (int i = 0; i < count; ++i)
			{
				if (!getline(fin, line)) {
					cout << "Error: faltan lineas del bloque 'doors'" << endl;
					return false;
				}

				vector<string> entry = split(line);
				if (entry.size() < 3) {
					cout << "Error: entrada invalida en bloque 'doors'" << endl;
					return false;
				}

				DoorData doorData;
				doorData.tilePos = glm::ivec2(stoi(entry[0]), stoi(entry[1]));
				doorData.objectType = entry[2];
				levelData.doors.push_back(doorData);
			}
			continue;
		}

		if (tokens[0] == "up")
		{
			if (tokens.size() < 2 || !isNumber(tokens[1])) {
				cout << "Error: formato invalido en bloque 'up'" << endl;
				return false;
			}

			int count = stoi(tokens[1]);

			for (int i = 0; i < count; ++i)
			{
				if (!getline(fin, line)) {
					cout << "Error: faltan lineas del bloque 'up'" << endl;
					return false;
				}

				vector<string> entry = split(line);
				// formato: x y salto altura
				if (entry.size() < 4 || !isNumber(entry[0]) || !isNumber(entry[1]) || !isNumber(entry[3])) {
					cout << "Error: entrada invalida en bloque 'up'" << endl;
					return false;
				}

				UpBlockData upBlock;
				upBlock.tilePos = glm::ivec2(stoi(entry[0]), stoi(entry[1]));
				upBlock.jumpHeightTiles = stoi(entry[3]);
				levelData.upBlocks.push_back(upBlock);
			}
			continue;
		}

		if (tokens[0] == "exitdoor")
		{
			if (tokens.size() < 3 || !isNumber(tokens[1]) || !isNumber(tokens[2])) {
				cout << "Error: formato invalido en bloque 'exitdoor'" << endl;
				return false;
			}
			levelData.exitDoor.tilePos = glm::ivec2(stoi(tokens[1]), stoi(tokens[2]));
			levelData.hasExitDoor = true;
			continue;
		}

		bool treatedAsCountBlock = false;

		if (tokens.size() >= 2 && isNumber(tokens.back()))
		{
			string type = tokens[0];
			for (size_t i = 1; i + 1 < tokens.size(); ++i)
				type += " " + tokens[i];

			int count = stoi(tokens.back());

			if (!(tokens.size() == 4 && isNumber(tokens[tokens.size() - 2])))
			{
				treatedAsCountBlock = true;

				for (int i = 0; i < count; ++i)
				{
					if (!getline(fin, line)) {
						cout << "Error: faltan lineas del bloque '" << type << "'" << endl;
						return false;
					}

					vector<string> entry = split(line);
					GenericObjectData obj;
					obj.type = type;
					obj.params = entry;
					levelData.pendingObjects.push_back(obj);
				}
			}
		}

		if (treatedAsCountBlock)
			continue;

		GenericObjectData obj;
		obj.type = tokens[0];
		obj.params.clear();

		if (tokens.size() >= 3 && isNumber(tokens[tokens.size() - 1]) && isNumber(tokens[tokens.size() - 2]))
		{
			obj.type = tokens[0];
			for (size_t i = 1; i + 2 < tokens.size(); ++i)
				obj.type += " " + tokens[i];

			obj.params.push_back(tokens[tokens.size() - 2]);
			obj.params.push_back(tokens[tokens.size() - 1]);
		}
		else
		{
			for (size_t i = 1; i < tokens.size(); ++i)
				obj.params.push_back(tokens[i]);
		}

		levelData.pendingObjects.push_back(obj);
	}

	fin.close();
	return true;
}
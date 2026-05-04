#ifndef _TILE_CONFIG_INCLUDE
#define _TILE_CONFIG_INCLUDE

namespace TileConfig
{
    constexpr int BASE_TILE_SIZE = 32;
    constexpr int TILE_SIZE = 160;

	inline int getTileSize()
	{
		return TILE_SIZE;
	}

    inline int Scale(int px)
    {
        return (px * TILE_SIZE) / BASE_TILE_SIZE;
    }

    inline float ScaleF(float px)
    {
        return (px * float(TILE_SIZE)) / float(BASE_TILE_SIZE);
    }
}

#endif
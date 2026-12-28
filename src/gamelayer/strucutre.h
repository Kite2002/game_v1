#pragma once

#include <block.h>
#include <gamemap.h>
#include <raylib.h>

#include <vector>

struct Structure {
  /* data */
  int w = 0;
  int h = 0;

  std::vector<Block> mapData;
  void create(int w, int h);

  Block& getBlockUnsafe(int x, int y);
  Block* getBloackSafe(int x, int y);

  void copyFromMap(GameMap& map, Vector2 start, Vector2 end);
  void pasteIntoMap(GameMap& map, Vector2 start);
};

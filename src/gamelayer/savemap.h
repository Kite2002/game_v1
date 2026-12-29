#pragma once
#include <block.h>

#include <fstream>
#include <vector>

bool saveBlockDataToFile(const std::vector<Block> blocks, int w, int h,
                         const char* fileName);
bool loadBlockDatafromFile(std::vector<Block>& block, int& w, int& h,
                           const char* fileName);
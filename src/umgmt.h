#pragma once
#include <vector>
#include "asset_loader.h"

const std::vector<HighScore>& originalTopTenScores();

void showTopTen(bool original, bool fromMain = false);

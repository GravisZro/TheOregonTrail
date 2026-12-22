#pragma once

// Library/UI substitutes from the existing SDL app layer (src/uui.cpp) that
// the translated Pascal units call.  These are not part of the Pascal unit
// itself; they are the C++ replacement for the original library calls.

#include <string>
#include <vector>

#include "lib/save_format.h"

void ornamentFrame(int topY, int bottomY);
void ornamentStrip(int y);
void clearInner(int topY, int bottomY);
int savedGamesSelect(const std::vector<savefmt::GameRecord>& recs, const std::string& headingPrefix);

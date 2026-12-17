#pragma once
#include "app_runner.h"
#include <cstdint>
#include <vector>

void soundToggleScreen();
void drawMainMenuScreen();
void mainMenuLoop();
int runReplay(const std::vector<int>& keys, uint32_t seedValue, std::vector<std::vector<uint8_t>>* framesOut = nullptr,
              const ReplayRaftScript* raftScript = nullptr, ReplayExtras* extrasOut = nullptr);
int run(bool cgaStartup = false);

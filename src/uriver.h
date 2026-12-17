#pragma once
#include "real48.h"
#include <string>

void riverIntro();
int riverMenu();
void showRiverInfo();
std::string riverLossSupplies(const Real48& th);
std::string riverLossOxen(const Real48& th);
std::string riverLossDrown(Real48 th);
void drawBevelBorder(int A, int B, int C, int D, int borderColor);
void showRiverCrossingAnimation(int method, const std::string& msg, const std::string& lossList = "",
                                bool damage = false);
bool ferryCrossing(std::string& outMsg);
void handleRiver();
int riverMenuOptionsWaitIndex();
bool rngOrFalse();

#pragma once
#include "game_data.h"
#include <string>

int currentStatusBandColor();
void drawTravelStatus();
void redrawTravelStatusLower();
void updateTravelStatusValuesOnly();
void drawTravelAnimation(int moved);
void drawStatus();
void drawTravelScreen();
void drawSuppliesTextBlock(bool includeMoney = true);
void showSupplies();
void showMap();
void showTrailStart();
bool arrivalPrompt(const LandmarkDef& lm);
void distancePopup(const std::string& msg);
int branchMenu(const LandmarkDef& lm);
void handleArrival();
void drawEnterPromptBar();
void eventPopupMessage(const std::string& msg, int yOffset = 0);
void showPendingMessages();
void waitEventPrompt();
void eventLoseDays(const std::string& msg, int maxDays);
std::string eventItemName(int idx, int amt);
int pickEventPartyMember();
void eventSetIllness(int idx, int kind, int days);
void eventKillPartyMember(int idx);
void drawEventsCrop(int which, int dx, int dy);
void eventFlashPopup(const std::string& msg);
void handleBrokenWagonEvent();
void processDailyEvents();
void setupLandmarkState();
void recordMapVisit();
bool runContinueSegment();
bool dispatchTravelMenuChoice(int k, bool& arrived);
void mustTradePrompt();
void travelLoop(bool initialFromStart = true);

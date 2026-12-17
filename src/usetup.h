#pragma once
#include <string>
#include <vector>

std::string inputOnFamily(const std::string& prompt, int promptX, int promptY, int inputX, int inputY, int maxLen,
                          const std::string& initial, const std::vector<std::string>& listNames = {});
std::string inputOtherNames(const std::string& leader);
std::string readNameFieldAt(int x, int y, int maxLen);
bool nameConfirmation(std::vector<std::string>& names);
void storeBackdrop();
void storeNotice(const std::string& msg, int y = 130);
void storeIntro();
void drawStoreItemBase(int billSoFarCents, const int* crop = nullptr, int cropX = 0, int cropY = 0);
int storeReadQuantity(int ex, int ey, const std::string& allowed, int maxLen);
int storeMenu(int oxen, int food, int clothing, int bullets, int billCents, const int catBills[5],
              const std::string& actionVerb);
void storeFinishMessage();
bool openStore(bool initial);
int occupationMenu();
int monthMenu();
bool loadGame();
int occupationInt();
bool loadOrCreateGame();
bool newGameSetup();
void startNewTravel();

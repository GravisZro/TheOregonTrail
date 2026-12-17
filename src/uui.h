#pragma once
#include "save_format.h"
#include <string>
#include <vector>

void persistHighScores();
void syncTombstonesFromRecords();
void storeTombstone(int slot, const std::string& name, const std::string& epitaph);
void ornamentStrip(int y);
void ornamentFrame(int topY, int bottomY);
void clearInner(int topY, int bottomY);
void centeredText(int y, const std::string& t, int color = 15);
bool landmarkHasStore(int idx);
std::string landmarkDisplayName(int idx);
std::string dateString();
void promptAt(int x, int y);
void waitSpacePrompt();
void waitSpacePromptDeath();
std::string readMenuInput(int cursorX, int cursorY, const std::string& allowed, bool spaceLeaves = false,
                          int maxLen = 1, int minLen = 1);
char readYesNo(int x, int y);
void showMessage(const std::string& title, const std::string& text, const std::string& imgName = "", int clipY = 0,
                 int clipH = 200);
bool validNameChar(char c);
bool blankName(const std::string& s);
std::string money(int cents);
std::string storeMoney(int cents, bool padded = false);
void renderTombstone(const savefmt::TombstoneRecord& tr);
bool readTextFieldAt(int x, int y, int maxLen, bool (*valid)(char), std::string& out);
int savedGamesSelect(const std::vector<savefmt::GameRecord>& recs, const std::string& headingPrefix);

// Plays one ABC-style song line while polling for SPACE/ENTER.
// Returns the terminating SDL keycode, 0 when the tune ends, or -1 to quit.
int playMusicAndWait(const std::string& tune);

// UUI.LossAnimation: sound sweep/delay used by river loss animations.
void lossAnimation();

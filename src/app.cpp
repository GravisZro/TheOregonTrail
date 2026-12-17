#include "app.h"

bool eventStopRequested = false;
bool eventTradeStop = false;
bool landmarkTalk = true; // original DS:0x1729
AssetStore assets;
OplSound sound;
Game game;
bool joystickOn = false; // DS:0x1411
int talkCycle = 0;       // DS:0x1740
std::array<savefmt::TombstoneRecord, 2> tombRecords_ {};
int activeTombSlot_ = 0;

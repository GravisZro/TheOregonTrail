#pragma once
#include <array>
#include <string>
#include "renderer.h"
#include "game.h"
#include "save_format.h"
#include "sound.h"

// Original DS:0x1618 / DS:0x177c day-loop stop flags.
extern bool eventStopRequested;
extern bool eventTradeStop;
extern bool landmarkTalk; // original DS:0x1729
extern AssetStore assets;
extern OplSound sound;
extern Game game;
extern bool joystickOn; // DS:0x1411
extern int talkCycle;   // DS:0x1740
extern std::array<savefmt::TombstoneRecord, 2> tombRecords_;
extern int activeTombSlot_;

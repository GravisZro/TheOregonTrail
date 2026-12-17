#pragma once
#include <cstdint>
#include <cstddef>

// Extracted from re/oregon_unpacked.bin, DS:0x896 (landmark records, stride 0x25).
struct LandmarkDef
{
  const char* name;
  uint8_t field0;       // DS:0x8b2 (20 for early landmarks, 12 afterwards)
  uint8_t next;         // DS:0x8b3 default next landmark index
  uint8_t alt_next;     // DS:0x8b4 alternate branch index (0 = none)
  uint8_t distance;     // DS:0x8b5 miles to next landmark
  uint8_t alt_distance; // DS:0x8b6 miles for alternate branch
  uint16_t map_x;       // DS:0x8b7
  uint16_t map_y;       // DS:0x8b9
};
static const LandmarkDef kLandmarks[18] = {
  { "Independence",                20, 1,  0,  102, 0,   579, 149 },
  { "the Kansas River crossing",   20, 2,  0,  83,  0,   551, 145 },
  { "the Big Blue River crossing", 20, 3,  0,  119, 0,   535, 136 },
  { "Fort Kearney",                20, 4,  0,  250, 0,   503, 134 },
  { "Chimney Rock",                20, 5,  0,  86,  0,   461, 130 },
  { "Fort Laramie",                12, 6,  0,  190, 0,   414, 123 },
  { "Independence Rock",           12, 7,  0,  102, 0,   371, 111 },
  { "South Pass",                  12, 9,  8,  57,  125, 338, 117 },
  { "Fort Bridger",                12, 10, 0,  162, 0,   305, 136 },
  { "Green River crossing",        12, 10, 0,  144, 0,   306, 121 },
  { "Soda Springs",                12, 11, 0,  57,  0,   292, 116 },
  { "Fort Hall",                   12, 12, 0,  182, 0,   257, 107 },
  { "the Snake River crossing",    12, 13, 0,  114, 0,   212, 100 },
  { "Fort Boise",                  12, 14, 0,  160, 0,   194, 85  },
  { "the Blue Mountains",          12, 15, 16, 55,  125, 165, 71  },
  { "Fort Walla Walla",            12, 16, 0,  120, 0,   160, 57  },
  { "The Dalles",                  12, 17, 0,  100, 0,   139, 62  },
  { "the Willamette Valley",       12, 99, 0,  0,   0,   109, 62  },
};

static const char* const kMonthNames[12] = { "January", "February", "March",     "April",   "May",      "June",
                                             "July",    "August",   "September", "October", "November", "December" };

// DS:0x354 animal speed / direction table used by hunting (8 signed pairs).
struct AnimalVelocity
{
  int16_t a;
  int16_t b;
};
static const AnimalVelocity kAnimalVelocities[4] = {
  { 0, 4  },
  { 4, 2  },
  { 4, 0  },
  { 4, -2 },
};

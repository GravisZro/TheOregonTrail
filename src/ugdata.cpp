#include "ugdata.h"

// 0x6060:0x7e8 / 0x6060:0x815
int ot_min(int a, int b)
{
  return b <= a ? b : a;
}
int ot_max(int a, int b)
{
  return b >= a ? b : a;
}

// 0x7ce0:0x2a16 — original AABB intersection predicate.
bool ot_rects_intersect(const Rect& a, const Rect& b)
{
  int16_t aw[4] = { a.x, a.y, a.w, a.h };
  int16_t bw[4] = { b.x, b.y, b.w, b.h };
  if (bw[0] > aw[2])
    return false;
  if (bw[3] > aw[1])
    return false;
  if (aw[0] > bw[2])
    return false;
  if (aw[3] > bw[1])
    return false;
  return true;
}

// 0x6060:0xeec — hunting target step/facing helper.
void ot_hunt_step(int8_t animalX, int targetX, int8_t g342, int8_t g343, int8_t* outFacing, int16_t* outOffset)
{
  int d = (int)animalX - targetX;
  if ((d > 0 && d < 4) || d < -4)
  {
    if (outFacing)
      *outFacing = g343;
  }
  else
  {
    if (outFacing)
      *outFacing = g342;
  }
  int ad = d < 0 ? -d : d;
  if (outOffset)
    *outOffset = (int16_t)(ad < 4 ? ad : 8 - ad);
}

// UGDATA/UUI DaysInMonth table (always 28 days in February, as in the
// reconstructed Pascal table).
int daysInMonth(int month, int year)
{
  (void)year;
  static const int dm[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
  if (month < 0)
    month = 0;
  if (month > 11)
    month = 11;
  return dm[month];
}

// UUI TempTable (DS:0xb2f), seven climate zones x 24 entries.
static const uint8_t kUgClimate[7][24] = {
  { 0,  59, 43, 63, 44, 73, 56, 86, 63, 95, 78, 105, 78, 110, 69, 108, 70, 100, 72, 89, 60, 75, 49, 64 },
  { 45, 53, 35, 58, 35, 66, 40, 79, 51, 89, 60, 99,  63, 105, 57, 103, 52, 93,  46, 81, 40, 67, 35, 57 },
  { 35, 53, 35, 57, 35, 62, 39, 72, 46, 82, 51, 92,  43, 101, 40, 99,  36, 88,  39, 77, 39, 63, 37, 56 },
  { 35, 49, 35, 54, 37, 62, 42, 73, 53, 82, 55, 91,  43, 99,  38, 97,  35, 87,  41, 76, 44, 61, 38, 51 },
  { 36, 60, 45, 66, 43, 72, 43, 80, 42, 88, 42, 95,  39, 104, 33, 102, 33, 93,  36, 82, 40, 70, 43, 62 },
  { 44, 68, 87, 73, 71, 76, 66, 81, 53, 87, 51, 91,  46, 96,  35, 96,  40, 93,  47, 84, 63, 76, 84, 71 },
  { 94, 0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,   0,  0,   0,  0,   0,  0,   0,  0,  0,  0,  0,  0  },
};

int ug_climateByte(int idx)
{
  if (idx < 0 || idx >= 168)
    return 0;
  return kUgClimate[idx / 24][idx % 24];
}

// UGDATA name tables.
const char* const kUgWeatherNames[10] = { "very cold", "cold",  "cool",  "warm",       "hot",
                                          "very hot",  "rainy", "snowy", "very rainy", "very snowy" };
const char* const kUgHealthNames[4] = { "good", "fair", "poor", "very poor" };
const char* const kUgPaceNames[3] = { "steady", "strenuous", "grueling" };
const char* const kUgRationNames[3] = { "filling", "meager", "bare bones" };
const char* const kUgIllnessNames[6] = { "exhaustion", "typhoid", "cholera", "measles", "dysentery", "a fever" };
const char* const kUgResourceNames[7] = { "oxen",        "sets of clothing", "bullets",       "wagon wheels",
                                          "wagon axles", "wagon tongues",    "pounds of food" };

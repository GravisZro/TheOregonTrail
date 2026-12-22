#pragma once

// Direct C++ translation of pascal/v2.0/UUI.PAS (image 0x10490).
// The unit is a namespace, the records and globals keep their Pascal names,
// and every `absolute` alias points at the same DS offset as the original.
//
// UUI owns the text console, the keyboard/joystick polling, the original PRNG
// wrapper, the calendar/weather/health update and the high-score/tombstone
// file helpers.  The bodies live in uui.cpp and use render:: / assets / sound
// directly (the stopgap uui:: definitions in bridge.cpp are replaced).

#include "pascal/bridge.h"

namespace uui
{
using namespace pascal;

// ---------------------------------------------------------------------------
// Types
// ---------------------------------------------------------------------------
struct TSaveRecord
{
  Byte Valid;
  String<10> Leader;
  Byte PadA[86];
  Byte Location;
  Byte PadB[44];
};

using TSaveArray = TSaveRecord[40];

struct TTombstone
{
  Byte F0, F1, F2;
  String<10> Name;
  String<40> Epitaph;
};

using TResourceRecord = Real[7];

struct TScoreRecord
{
  String<15> Name;
  Integer Score;
};

// array[1..10] of TScoreRecord -- one-based operator[] so the translated
// bodies keep the Pascal indexing (`Scores[I]`).
struct TScoreTable
{
  TScoreRecord Entries[10];

  TScoreRecord& operator[](int i)
  {
    return Entries[i - 1];
  }
  const TScoreRecord& operator[](int i) const
  {
    return Entries[i - 1];
  }
};

using TStr6 = String<6>;
using TStr8 = String<8>;
using TStr10 = String<10>;
using TStr18 = String<18>;
using TStr27 = String<27>;

struct __attribute__((packed)) TJoyCalRecord
{
  Word XMin, XMax, YMin, YMax;
  Byte Flag;
};

// Small helper for the Pascal arrays whose lower bound is not zero.  It keeps
// the same bytes as `T[First..Last]` and lets the translated code use the
// original indices.
template <typename T, std::size_t N, int First>
struct TIndexedArray
{
  T Entries[N];

  T& operator[](int i)
  {
    return Entries[i - First];
  }
  const T& operator[](int i) const
  {
    return Entries[i - First];
  }
};

// TempTable: array[0..5, 1..24] of Byte.
struct TTempTable
{
  Byte Entries[6][24];

  Byte& operator()(int a, int b)
  {
    return Entries[a][b - 1];
  }
  const Byte& operator()(int a, int b) const
  {
    return Entries[a][b - 1];
  }
};

// ---------------------------------------------------------------------------
// UPCX absolute aliases
// ---------------------------------------------------------------------------
inline String<18> (&ResourceNames)[7] = reinterpret_cast<String<18>(&)[7]>(upcx::G_0804[0]);
inline String<10> (&RationNames)[3] = reinterpret_cast<String<10>(&)[3]>(upcx::G_0D44[0]);
inline TIndexedArray<String<10>, 6, 3>& IllnessNames =
    reinterpret_cast<TIndexedArray<String<10>, 6, 3>&>(upcx::G_0D66[0]);
inline String<10> (&HealthNames)[4] = reinterpret_cast<String<10>(&)[4]>(upcx::G_0CF6[0]);
inline String<10> (&PaceNames)[3] = reinterpret_cast<String<10>(&)[3]>(upcx::G_0D22[0]);
inline String<10> (&WeatherNames)[10] = reinterpret_cast<String<10>(&)[10]>(upcx::G_0C88[0]);
inline TIndexedArray<String<10>, 12, 1>& MonthNames =
    reinterpret_cast<TIndexedArray<String<10>, 12, 1>&>(upcx::G_06CC[0]);
inline TIndexedArray<Byte, 12, 1>& DaysInMonth = reinterpret_cast<TIndexedArray<Byte, 12, 1>&>(upcx::G_088A[0]);
inline TTempTable& TempTable = reinterpret_cast<TTempTable&>(upcx::G_0B30[0]);
inline Word (&NoteFreq)[12] = reinterpret_cast<Word(&)[12]>(upcx::G_0C50[0]);
inline String<36> (&LocationNames)[18] = reinterpret_cast<String<36>(&)[18]>(upcx::G_0896[0]);
inline Integer (&DrawRect)[4] = reinterpret_cast<Integer(&)[4]>(upcx::G_0C68[0]);
inline Integer (&BannerRect)[4] = reinterpret_cast<Integer(&)[4]>(upcx::G_0C80[0]);
inline TScoreTable& DefaultHighScores = reinterpret_cast<TScoreTable&>(upcx::G_0750[0]);

// implementation-section absolute aliases
inline TFrameRect& DrawRectRec = reinterpret_cast<TFrameRect&>(upcx::G_0C68[0]);
inline TFrameRect& BannerRectRec = reinterpret_cast<TFrameRect&>(upcx::G_0C80[0]);
inline Integer (&TombstonePoly)[8] = reinterpret_cast<Integer(&)[8]>(upcx::G_0C70[0]);
inline Byte& PanelDefaultOn = upcx::G_0662[0];
inline Byte& PanelDefaultOff = upcx::G_0663[0];
inline String<27>& PressSpace = reinterpret_cast<String<27>&>(upcx::G_0664[0]);

// ---------------------------------------------------------------------------
// UGlobals absolute aliases
// ---------------------------------------------------------------------------
inline Byte& SoundFlag = uglobals::G_1410[0];
inline Byte& JoystickSaved = uglobals::G_1411[0];
inline Word& EscCount = reinterpret_cast<Word&>(uglobals::G_1412[0]);
inline Word& InputResult = reinterpret_cast<Word&>(uglobals::G_1416[0]);
inline string& Answer = reinterpret_cast<string&>(uglobals::G_141A[0]);
inline Pointer& SavedExitProc = reinterpret_cast<Pointer&>(uglobals::G_151C[0]);
inline Boolean& GameQuitFlag = reinterpret_cast<Boolean&>(uglobals::G_1520[0]);
inline Pointer& OldTimerVector = reinterpret_cast<Pointer&>(uglobals::G_1536[0]);
inline Pointer& TimerVector = reinterpret_cast<Pointer&>(uglobals::G_153A[0]);
inline LongInt& TimerCounter = reinterpret_cast<LongInt&>(uglobals::G_153E[0]);
inline Integer& JoyXMin = reinterpret_cast<Integer&>(uglobals::G_1542[0]);
inline Integer& JoyXMax = reinterpret_cast<Integer&>(uglobals::G_1544[0]);
inline Integer& JoyYMin = reinterpret_cast<Integer&>(uglobals::G_1546[0]);
inline Integer& JoyYMax = reinterpret_cast<Integer&>(uglobals::G_1548[0]);
inline Byte& JoystickCalibrated = uglobals::G_154A[0];
inline Byte& LastButton1 = uglobals::G_154B[0];
inline Byte& LastButton2 = uglobals::G_154C[0];
inline Integer& LastJoyX = reinterpret_cast<Integer&>(uglobals::G_154E[0]);
inline Integer& LastJoyY = reinterpret_cast<Integer&>(uglobals::G_1550[0]);
inline String<12>& SettingsName = reinterpret_cast<String<12>&>(uglobals::G_1558[0]);
inline Pointer& SavedImage = reinterpret_cast<Pointer&>(uglobals::G_1566[0]);
inline Word& SavedImageSize = reinterpret_cast<Word&>(uglobals::G_156A[0]);
inline Pointer& BannerImage = reinterpret_cast<Pointer&>(uglobals::G_156C[0]);
inline Word& PanelX = reinterpret_cast<Word&>(uglobals::G_1574[0]);
inline Word& PanelY = reinterpret_cast<Word&>(uglobals::G_1576[0]);
inline Byte& PanelActive = uglobals::G_1578[0];
inline Word& CursorX = reinterpret_cast<Word&>(uglobals::G_157A[0]);
inline Word& CursorY = reinterpret_cast<Word&>(uglobals::G_157C[0]);
inline Word& SaveX = reinterpret_cast<Word&>(uglobals::G_157E[0]);
inline Word& SaveY = reinterpret_cast<Word&>(uglobals::G_1580[0]);
inline Word& TextTop = reinterpret_cast<Word&>(uglobals::G_1582[0]);
inline Word& TextBottom = reinterpret_cast<Word&>(uglobals::G_1584[0]);
inline Byte& PartyAbort = uglobals::G_1586[0];
inline String<10> (&PartyNames)[5] = reinterpret_cast<String<10>(&)[5]>(uglobals::G_1589[0]);
inline Byte& Day = uglobals::G_15C0[0];
inline Byte& Month = uglobals::G_15C1[0];
inline Integer& Year = reinterpret_cast<Integer&>(uglobals::G_15C2[0]);
inline Real& OxenCount = reinterpret_cast<Real&>(uglobals::G_15C4[0]);
inline Integer& FoodPounds = reinterpret_cast<Integer&>(uglobals::G_15CA[0]);
inline Byte& ClothingCount = uglobals::G_15CC[0];
inline Integer& Bullets = reinterpret_cast<Integer&>(uglobals::G_15CD[0]);
inline Byte& WagonWheels = uglobals::G_15CF[0];
inline Byte& WagonAxles = uglobals::G_15D0[0];
inline Byte& WagonTongues = uglobals::G_15D1[0];
inline Real& Money = reinterpret_cast<Real&>(uglobals::G_15D2[0]);
inline Real& Health = reinterpret_cast<Real&>(uglobals::G_15D8[0]);
inline Byte (&PartyStatus)[5] = reinterpret_cast<Byte(&)[5]>(uglobals::G_15DE[0]);
inline Byte (&PartyDays)[5] = reinterpret_cast<Byte(&)[5]>(uglobals::G_15E3[0]);
inline ShortInt& Pace = reinterpret_cast<ShortInt&>(uglobals::G_15E8[0]);
inline ShortInt& Rations = reinterpret_cast<ShortInt&>(uglobals::G_15E9[0]);
inline Integer& CurrentLandmark = reinterpret_cast<Integer&>(uglobals::G_15EA[0]);
inline Real& RiverVariation = reinterpret_cast<Real&>(uglobals::G_15EC[0]);
inline Real& RiverLevel = reinterpret_cast<Real&>(uglobals::G_15F2[0]);
inline Real& HealthTrend = reinterpret_cast<Real&>(uglobals::G_1611[0]);
inline Byte& EnterFlag = uglobals::G_1618[0];
inline TScoreTable& HighScores = reinterpret_cast<TScoreTable&>(uglobals::G_1674[0]);
inline TTombstone Tombstones[2];
inline Integer& DrownedCount = reinterpret_cast<Integer&>(uglobals::G_177A[0]);
inline Char& KeyOne = reinterpret_cast<Char&>(uglobals::G_178A[0]);
inline Char& KeyTwo = reinterpret_cast<Char&>(uglobals::G_178B[0]);
inline Word& TextCursorX = reinterpret_cast<Word&>(uglobals::G_1792[0]);
inline Word& TextCursorY = reinterpret_cast<Word&>(uglobals::G_1794[0]);
inline Byte& SoundKey = uglobals::G_1796[0];
inline Integer& FontHandle = reinterpret_cast<Integer&>(uglobals::G_1798[0]);
inline Byte& GraphicsColourFlag = uglobals::G_179A[0];
inline Byte& SickCount = uglobals::G_172A[0];
inline Byte& HealthAdj = uglobals::G_172B[0];
inline Byte& ClimateZone = uglobals::G_172C[0];
inline Integer& WeatherIndex = reinterpret_cast<Integer&>(uglobals::G_172E[0]);
inline Integer& WeatherValue = reinterpret_cast<Integer&>(uglobals::G_1730[0]);
inline Word& WeatherChanged = reinterpret_cast<Word&>(uglobals::G_1732[0]);
inline Real& WeatherFactor1 = reinterpret_cast<Real&>(uglobals::G_1734[0]);
inline Real& WeatherFactor2 = reinterpret_cast<Real&>(uglobals::G_173A[0]);

// ---------------------------------------------------------------------------
// Interface procedures/functions
// ---------------------------------------------------------------------------
void QuitProgram();
// RandomInt is declared by bridge.h with the same Pascal signature.
void PollKeys(Char& Key1, Char& Key2);
void PlayMusicAndWait(const string& Tune, const string& Keys, Char& Ch);
void ReadInput(int a, int b, const string& Choices, string& S);
// ReadChoice is declared by bridge.h.
Integer StringWidth(string& S);
void GetTextPos(Word& X, Word& Y);
void SetTextPos(Word X, Word Y);
// SetTextMode is declared by bridge.h.
void SetTextAttr(Word A, Word B);
void DrawFontText(const string& S);
void PlayTone(Integer StartFreq, Integer EndFreq, Integer Duration, Boolean KeepSound);
void PlayRandomTone(Integer Base, Integer Top, Integer Count);
void GetJoystickPosition(Byte Channel, Integer& A, Integer& B, Byte& B1, Byte& B2);
Boolean DetectJoystick();
void FatalDiskError(Byte Code);
Word HandleDiskError();
// PascalTextXY / ClearRegion / WaitSpace / GetKey / WrapText are declared
// by bridge.h.
Integer ParseChoice(const string& S);
// Compatibility overload used by the older translated callers (the bridge
// used to expose ParseChoice as an out-parameter helper).
void ParseChoice(const string& S, int& Choice);
// PascalText is declared by bridge.h.
void ReadLine(string& S);
void DrawRiverShape(Word X1, Word Y1, Word X2, Word Y2, Word Color);
Word CountLines(const string& S);
void InitScreen(Word A, Word B);
// HideCursor is declared by bridge.h.
void DrawResultPanel(Word X1, Word Y1, Word X2, Word Y2);
void RestorePalette();
TStr27 GetLocationName(Byte Index);
void ReadGameRecords(TSaveArray& Recs);
void WriteGameRecords(TSaveArray Recs);
void SelectSavedGame(TStr6 Prefix, Integer& Slot);
void ReadHighScores();
void WriteHighScores();
void ReadWriteTombstone(TTombstone& Rec, Boolean WriteFlag);
void DrawTombstone(TTombstone Rec);
void DrawTopTenTable(const string& Title, TScoreTable& Table, Word Count);
// DrawMainMenu is declared by bridge.h.
TStr18 GetDateString();
TStr8 FormatMoney(Real Amount, Boolean Pad);
TStr10 WeatherName();
TStr10 HealthName();
TStr10 PaceName();
TStr10 RationName();
Byte AliveCount();
Integer GetTemperature();
Real TempChangeProb();
// LossAnimation is declared by bridge.h.
void RemovePartyMember(Byte Index);
void LoadResourceRecord(TResourceRecord& R);
void StoreResourceRecord(TResourceRecord& R);
TStr27 ResourceLossLine(Word Index, Integer Count);
string DrownPeople(Real P);
string LoseOxen(Real P);
string LoseSupplies(Real P);
void WaitEnter();
void ShowSupplies(Byte MoneyFlag);
void DrawMessagePanel(const string& S, Word Offset);
void SelectRandomPerson(Byte& Index);
void RandomIllness();
void AddDay(ShortInt Flag);
// ShowLogo / ShutdownProgram / InitializeProgram are declared by bridge.h.

} // namespace uui

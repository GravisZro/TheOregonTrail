#pragma once

// Direct C++ translation of pascal/v2.0/UUI.PAS (image 0x10490).
// The unit is a namespace, the records and globals keep their Pascal names,
// and every `absolute` alias points at the same DS offset as the original.
//
// UUI owns the text console, the keyboard/joystick polling, the original PRNG
// wrapper, the calendar/weather/health update and the high-score/tombstone
// file helpers.  The bodies live in uui.cpp and use render:: / assets / sound
// directly (the stopgap uui:: definitions in bridge.cpp are replaced).

#include "bridge.h"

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

#if defined(_MSC_VER)
#pragma pack(push, 1)
struct TJoyCalRecord
#else
struct __attribute__((packed)) TJoyCalRecord
#endif
{
  Word XMin, XMax, YMin, YMax;
  Byte Flag;
};
#if defined(_MSC_VER)
#pragma pack(pop)
#endif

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
// UPCX constant aliases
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

// implementation-section constant aliases
inline TFrameRect& DrawRectRec = reinterpret_cast<TFrameRect&>(upcx::G_0C68[0]);
inline TFrameRect& BannerRectRec = reinterpret_cast<TFrameRect&>(upcx::G_0C80[0]);
inline Integer (&TombstonePoly)[8] = reinterpret_cast<Integer(&)[8]>(upcx::G_0C70[0]);
inline Byte& PanelDefaultOn = upcx::G_0662[0];
inline Byte& PanelDefaultOff = upcx::G_0663[0];
inline String<27>& PressSpace = reinterpret_cast<String<27>&>(upcx::G_0664[0]);

// ---------------------------------------------------------------------------
// Shared game state
// ---------------------------------------------------------------------------
  inline Pointer HunterImage;
  inline Pointer TerrainImage;
  inline Pointer AnimalsImage;
  inline Pointer SuppliesImage;
  inline Word FortFlag;
  inline Byte QuitRequested;
  inline Byte DialogStopped;
  inline Byte SetupStarted;
  inline Word Choice;
  inline Integer MenuChoice;
  inline Byte WinFlag;
  inline TSaveRecord CurrentSaveRecord;
  inline Byte VisitedLandmarks[18];
  inline Byte VisitedCount;
  inline Integer TotalMiles;
  inline Integer MilesSinceLandmark;
  inline Byte DistanceToNext;
  inline Byte NextLandmark;
  inline Real EventThreshold[15];
  inline Byte MapShownFlag;
  inline Byte AtLandmarkFlag;
  inline Integer TalkCounter;
  inline Byte EventFlag;
  inline String<10> EventItem;
  inline Char KeyResult;
  inline string ArchiveFileName;
  inline Byte FirstMenuFlag;
  inline TTombstone Tombstone;
  inline Word ImageHandle;
  inline Byte SoundFlag;
  inline Byte JoystickSaved;
  inline Word EscCount;
  inline Word InputResult;
  inline string Answer;
  inline Pointer SavedExitProc;
  inline Boolean& GameQuitFlag = reinterpret_cast<Boolean&>(QuitRequested);
  inline Pointer OldTimerVector;
  inline Pointer TimerVector;
  inline volatile LongInt TimerCounter;
  inline Integer JoyXMin;
  inline Integer JoyXMax;
  inline Integer JoyYMin;
  inline Integer JoyYMax;
  inline Byte JoystickCalibrated;
  inline Byte LastButton1;
  inline Byte LastButton2;
  inline Integer LastJoyX;
  inline Integer LastJoyY;
  inline String<12> SettingsName;
  inline Pointer SavedImage;
  inline Word SavedImageSize;
  inline Pointer BannerImage;
  inline Word PanelX;
  inline Word PanelY;
  inline Byte PanelActive;
  inline Word CursorX;
  inline Word CursorY;
  inline Word SaveX;
  inline Word SaveY;
  inline Word TextTop;
  inline Word TextBottom;
  inline Byte PartyAbort;
  inline String<10> PartyNames[5];
  inline Byte Day;
  inline Byte Month;
  inline Integer Year;
  inline Real OxenCount;
  inline Integer FoodPounds;
  inline Byte ClothingCount;
  inline Integer Bullets;
  inline Byte WagonWheels;
  inline Byte WagonAxles;
  inline Byte WagonTongues;
  inline Real Money;
  inline Real Health;
  inline Byte PartyStatus[5];
  inline Byte PartyDays[5];
  inline ShortInt Pace;
  inline ShortInt Rations;
  inline Integer CurrentLandmark;
  inline Real RiverVariation;
  inline Real RiverLevel;
  inline Real HealthTrend;
  inline Byte& EnterFlag = DialogStopped;
  inline TScoreTable HighScores;
inline TTombstone Tombstones[2];
  inline Integer DrownedCount;
  inline Char KeyOne;
  inline Char KeyTwo;
  inline Word TextCursorX;
  inline Word TextCursorY;
  inline Byte SoundKey;
  inline Integer FontHandle;
  inline Byte GraphicsColorFlag;
  inline Byte SickCount;
  inline Byte HealthAdj;
  inline Byte ClimateZone;
  inline Integer WeatherIndex;
  inline Integer WeatherValue;
  inline Word WeatherChanged;
  inline Real WeatherFactor1;
  inline Real WeatherFactor2;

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

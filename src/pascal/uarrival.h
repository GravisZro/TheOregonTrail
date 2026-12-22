#pragma once

// Direct C++ translation of pascal/v2.0/UARRIVAL.PAS (image 0x07ce0).
// The unit is a namespace, the records and globals keep their Pascal names,
// and the nested procedures are lambdas capturing the same locals.

#include "pascal/bridge.h"
#include "pascal/uimage.h"
#include "pascal/uui.h"

namespace uarrival
{
using namespace pascal;

// --- Record / type declarations -----------------------------------------
// TClipRect is UImage.TClipRect; the shared record is TFrameRect (A/B/C/D).
using TClipRect = uimage::TClipRect;
using TScoreRecord = uui::TScoreRecord;
using TScoreTable = uui::TScoreTable;
using TTombstone = uui::TTombstone;
using TResourceRecord = uui::TResourceRecord;

struct TObstacle
{
  Integer A, B, C, D;
  Integer Kind;
  Byte Active;
};

struct TStr6Pack
{
  String<6> PeopleStr, OxenStr, PartsStr, ClothesStr, BulletsStr, FoodStr;
};

// --- String constants ----------------------------------------------------
inline constexpr const char* S_Congrats =
    "Congratulations!  You have\\made it to Oregon!  Let's\\see how many points you have\\received.";
inline constexpr const char* S_PointsTitle = "Points for arriving in Oregon";
inline constexpr const char* S_People = " people";
inline constexpr const char* S_Person = " person";
inline constexpr const char* S_In = " in ";
inline constexpr const char* S_HealthWagon = " health\\    1 wagon\\";
inline constexpr const char* S_Oxen = " oxen";
inline constexpr const char* S_Ox = " ox";
inline constexpr const char* S_Backslash = "\\";
inline constexpr const char* S_SparePart = " spare wagon part";
inline constexpr const char* S_S = "s";
inline constexpr const char* S_Sets = " sets";
inline constexpr const char* S_Set = " set";
inline constexpr const char* S_OfClothing = " of clothing\\";
inline constexpr const char* S_Bullet = " bullet";
inline constexpr const char* S_FiveSpaces = "    1";
inline constexpr const char* S_Pound = " pound";
inline constexpr const char* S_OfFood = " of food\\";
inline constexpr const char* S_SixSpaces = "      ";
inline constexpr const char* S_Cash = " cash\\";
inline constexpr const char* S_Carpenter = "carpenter";
inline constexpr const char* S_Doubled = "doubled";
inline constexpr const char* S_Farmer = "farmer";
inline constexpr const char* S_Tripled = "tripled";
inline constexpr const char* S_ForGoingAs = "For going as a ";
inline constexpr const char* S_Your = ", your ";
inline constexpr const char* S_PointsAre = " points are ";
inline constexpr const char* S_Period = ".";
inline constexpr const char* S_TopTen = "The Oregon Top Ten";
inline constexpr const char* S_Empty = "";
inline constexpr const char* S_TypeName =
    "Congratulations!  Type your\\name as you would like to see\\it on the Oregon Top Ten list.";
inline constexpr const char* S_NameChars = "A-Za-z '.-";
inline constexpr const char* S_MakeChanges = "Would you like to make any\\   changes? ";
inline constexpr const char* S_Y = "Y";
inline constexpr const char* S_N = "N";
inline constexpr const char* S_Accumulated = "You have accumulated ";
inline constexpr const char* S_PointsTwo = " points.  ";
inline constexpr const char* S_NotEnough = "This is not enough to qualify for the Oregon Top Ten.";
inline constexpr const char* S_Total = "Total:";
inline constexpr const char* S_PressSpace = "Press SPACE BAR to continue";
inline constexpr const char* S_CrSpace = "\r ";
inline constexpr const char* S_EpitaphQ = "Would you like to write\\an epitaph? ";
inline constexpr const char* S_TombstoneQ = "What would you like on the\\tombstone?\\";
inline constexpr const char* S_TombChars = "0-9A-Za-z ,!?$@#%^&*()\"'.-";
inline constexpr const char* S_Changes = "Would you like to make\\changes? ";
inline constexpr const char* S_AllPeople = "All of the people";
inline constexpr const char* S_PartyDied = "in your party have died.";
inline constexpr const char* S_SuppliesPcc = "supplies.pcc";
inline constexpr const char* S_NoWant = "No one wants to";
inline constexpr const char* S_TradeToday = "trade with you today.";
inline constexpr const char* S_Meet = "You meet another emigrant who wants ";
inline constexpr const char* S_DotTwo = ".  ";
inline constexpr const char* S_DontHave = "You don't have this.";
inline constexpr const char* S_She = "She";
inline constexpr const char* S_He = "He";
inline constexpr const char* S_WillTrade = " will trade you ";
inline constexpr const char* S_Dot = ".";
inline constexpr const char* S_Willing = "Are you willing to trade? ";
inline constexpr const char* S_Wh = "wh";
inline constexpr const char* S_Ax = "ax";
inline constexpr const char* S_To = "to";
inline constexpr const char* S_OxItem = "ox";
inline constexpr const char* S_DialogsRec = "DIALOGS.REC";
inline constexpr const char* S_TellsYou = " tells you:";
inline constexpr const char* S_Quote = "\"";
inline constexpr const char* S_Per = " per ";
inline constexpr const char* S_CannotAfford = "You cannot afford that";
inline constexpr const char* S_MaxOxen = "You may only take 20 oxen.";
inline constexpr const char* S_MaxFood = "Your wagon may only carry 2000 pounds of food.";
inline constexpr const char* S_MaxParts = "Your wagon may only carry 3 ";
inline constexpr const char* S_YouMayBuy = "You may buy:\\";
inline constexpr const char* S_OxenLine = "1. Oxen           ";
inline constexpr const char* S_Menu2 =
    "2. Clothing\\3. Ammunition\\4. Wagon wheels\\5. Wagon axles\\6. Wagon tongues\\7. Food\\8. Leave store";
inline constexpr const char* S_YouHave = "You have ";
inline constexpr const char* S_ToSpend = " to spend.\\Which number? ";
inline constexpr const char* S_Choices18 = "1-8";
inline constexpr const char* S_Choice8 = "8";
inline constexpr const char* S_HowMany = "How many ";
inline constexpr const char* S_QSpace = "? ";
inline constexpr const char* S_Digits = "0-9";
inline constexpr const char* S_Many = " many";
inline constexpr const char* S_ChangePace = "Change pace";
inline constexpr const char* S_Currently = "(currently \"";
inline constexpr const char* S_QuoteClose = "\")";
inline constexpr const char* S_PaceMenu =
    "The pace at which you travel\\can change.  Your choices are:\\\\  1. a steady pace\\  2. a strenuous pace\\  "
    "3. a grueling pace\\  4. ";
inline constexpr const char* S_PaceFind = "find out what these\\different paces mean\\";
inline constexpr const char* S_Choices14 = "1-4";
inline constexpr const char* S_Steady =
    "steady - You travel about 8 hours a day, taking frequent rests.  You take care not to get too tired.\\";
inline constexpr const char* S_Strenuous =
    "strenuous - You travel about 12 hours a day, starting just after sunrise and stopping shortly before sunset.  "
    "You stop to rest only when necessary.  You finish each day feeling very tired.\\";
inline constexpr const char* S_Grueling =
    "grueling - You travel about 16 hours a day, starting before sunrise and continuing until dark.  You almost "
    "never stop to rest.  You do not get enough sleep at night.  You finish each day feeling absolutely exhausted, "
    "and your health suffers.";
inline constexpr const char* S_ChangeRations = "Change food rations";
inline constexpr const char* S_RationMenu =
    "The amount of food the people in\\your party eat each day can\\change.  These amounts are:\\\\  1. ";
inline constexpr const char* S_Filling = "filling - meals are large and\\generous.\\";
inline constexpr const char* S_TwoDot = "  2. ";
inline constexpr const char* S_Meager = "meager - meals are small, but\\adequate.\\";
inline constexpr const char* S_ThreeDot = "  3. ";
inline constexpr const char* S_BareBones = "bare bones - meals are very\\small; everyone stays hungry.\\";
inline constexpr const char* S_Choices13 = "1-3";
inline constexpr const char* S_RestQ = "How many days would you\\like to rest? ";
inline constexpr const char* S_Rock = "The raft has hit a rock.";
inline constexpr const char* S_Shore = "The raft has hit the shore.";
inline constexpr const char* S_Missed = "The raft has missed the landing.";
inline constexpr const char* S_Destroyed = "  The raft is destroyed; everything has been lost.";
inline constexpr const char* S_YouLost = "  You have lost:\\";
inline constexpr const char* S_EveryoneDied = "Everyone in the party\\has died.";
inline constexpr const char* S_RaftInstr1 =
    "Use the arrow keys to guide\\your raft through the rushing\\waters of the Columbia River.";
inline constexpr const char* S_RaftInstr2 =
    "After passing the third direction sign, land your raft at the trail to the Willamette Valley.";
inline constexpr const char* S_FloatPcc = "float.pcc";

// --- Absolute DS aliases (exact offsets from UARRIVAL.PAS) ---------------
inline TClipRect (&AnimRects)[14] = reinterpret_cast<TClipRect(&)[14]>(upcx::G_0522[0]);
inline TClipRect (&AnimRectsTail)[5] = reinterpret_cast<TClipRect(&)[5]>(upcx::G_0592[0]);
inline Integer (&WaveX)[10] = reinterpret_cast<Integer(&)[10]>(upcx::G_05BA[0]);
inline Integer (&WaveY)[10] = reinterpret_cast<Integer(&)[10]>(upcx::G_05CE[0]);
inline Integer (&PatternA)[6] = reinterpret_cast<Integer(&)[6]>(upcx::G_05EE[0]);
inline Integer (&PatternB)[6] = reinterpret_cast<Integer(&)[6]>(upcx::G_05E2[0]);
inline TClipRect& TradeRect1 = reinterpret_cast<TClipRect&>(upcx::G_0DD0[0]);
inline TClipRect& TradeRect2 = reinterpret_cast<TClipRect&>(upcx::G_0DC8[0]);
inline TClipRect& TradeRect3 = reinterpret_cast<TClipRect&>(upcx::G_0DB0[0]);
inline TClipRect& TradeRect4 = reinterpret_cast<TClipRect&>(upcx::G_0DC0[0]);
inline String<6> (&ItemNames)[7] = reinterpret_cast<String<6>(&)[7]>(upcx::G_04DA[0]);
inline String<2> (&ItemSuffix)[7] = reinterpret_cast<String<2>(&)[7]>(upcx::G_050C[0]);
inline Real (&BasePrices)[7] = reinterpret_cast<Real(&)[7]>(upcx::G_06A2[0]);
inline TScoreRecord& EmptyScore = reinterpret_cast<TScoreRecord&>(upcx::G_03C6[0]);
inline Byte& GraphicsColourFlag = uglobals::G_179A[0];
inline Byte& ShowSuppliesFlag = upcx::G_04D8[0];
inline string& LocationPrompt = reinterpret_cast<string&>(upcx::G_0684[0]);
inline Word& ScreenZero = reinterpret_cast<Word&>(upcx::G_069C[0]);
inline Word& HeaderTop = reinterpret_cast<Word&>(upcx::G_069E[0]);
inline Word& ScreenMargin = reinterpret_cast<Word&>(upcx::G_06A0[0]);
inline string& Answer = reinterpret_cast<string&>(uglobals::G_141A[0]);
inline Word& FortFlag = reinterpret_cast<Word&>(uglobals::G_151A[0]);
inline Byte& QuitRequested = uglobals::G_1520[0];
inline LongInt& TickCount = reinterpret_cast<LongInt&>(uglobals::G_153E[0]);
inline Word& MenuChoice = reinterpret_cast<Word&>(uglobals::G_1570[0]);
inline Integer& CursorX = reinterpret_cast<Integer&>(uglobals::G_157A[0]);
inline Integer& CursorY = reinterpret_cast<Integer&>(uglobals::G_157C[0]);
inline Integer& PrevCursorX = reinterpret_cast<Integer&>(uglobals::G_157E[0]);
inline Integer& PrevCursorY = reinterpret_cast<Integer&>(uglobals::G_1580[0]);
inline Byte& AbortFlag = uglobals::G_1586[0];
inline Byte& Occupation = uglobals::G_1588[0];
inline String<10>& LeaderName = reinterpret_cast<String<10>&>(uglobals::G_1589[0]);
inline Real& Oxen = reinterpret_cast<Real&>(uglobals::G_15C4[0]);
inline Integer& Food = reinterpret_cast<Integer&>(uglobals::G_15CA[0]);
inline Byte& ClothingCount = uglobals::G_15CC[0];
inline Integer& Bullets = reinterpret_cast<Integer&>(uglobals::G_15CD[0]);
inline Byte& SpareWheel = uglobals::G_15CF[0];
inline Byte& SpareAxle = uglobals::G_15D0[0];
inline Byte& SpareTongue = uglobals::G_15D1[0];
inline Real& Money = reinterpret_cast<Real&>(uglobals::G_15D2[0]);
inline Real& Health = reinterpret_cast<Real&>(uglobals::G_15D8[0]);
inline Byte& Pace = uglobals::G_15E8[0];
inline Byte& Rations = uglobals::G_15E9[0];
inline Integer& CurrentLandmark = reinterpret_cast<Integer&>(uglobals::G_15EA[0]);
inline Byte& DeathDateByte = uglobals::G_160F[0];
inline Byte& DeathPlaceByte = uglobals::G_1610[0];
inline Byte& TravelFlag1 = uglobals::G_1728[0];
inline Integer& DrownedCount = reinterpret_cast<Integer&>(uglobals::G_177A[0]);
inline Byte& EventFlag = uglobals::G_177C[0];
inline String<10>& EventItem = reinterpret_cast<String<10>&>(uglobals::G_177E[0]);
inline TScoreTable& HighScores = reinterpret_cast<TScoreTable&>(uglobals::G_1674[0]);
inline string& KeyWaitText = reinterpret_cast<string&>(upcx::G_03D8[0]);
inline Char& KeyResult = reinterpret_cast<Char&>(uglobals::G_1789[0]);
inline Integer& TalkCounter = reinterpret_cast<Integer&>(uglobals::G_1740[0]);

// --- Interface procedures ------------------------------------------------
void ArrivalInOregon();
void HandleDeath();
void TradeWithEmigrant();
void TalkToPeople();
void FortStore();
void ChangePace();
void ChangeFoodRations();
void RestPrompt();
void HandleDalles();

} // namespace uarrival

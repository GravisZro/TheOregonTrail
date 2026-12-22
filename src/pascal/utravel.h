#pragma once

// Direct C++ translation of pascal/v2.0/UTRAVEL.PAS (image 0x00320).
// The unit is a namespace, the records and globals keep their Pascal names,
// and the nested procedures are lambdas capturing the same locals.

#include "pascal/bridge.h"
#include "pascal/uui.h"

namespace utravel
{
using namespace pascal;

using TClipRect = TFrameRect;

// Turbo Pascal places the fields back-to-back here (37 bytes: 18 * 37 = 666,
// the size of the UPCX.G_0896 block).
#pragma pack(push, 1)
struct TLandmark
{
  String<27> Name;
  Byte Field0;
  Byte NextLandmark[2]; // Pascal array[1..2]
  Byte Distance[2];     // Pascal array[1..2]
  Word MapX;
  Word MapY;
};
#pragma pack(pop)

using TResourceRecord = uui::TResourceRecord;
using TSupplyRecord = TResourceRecord;

struct TSceneEntry
{
  Byte A, B;
};

using FillPatternType = Byte[8];

using TTombstone = uui::TTombstone;

// --- UPCX absolute aliases ----------------------------------------------
inline TClipRect (&SceneRects)[17] = reinterpret_cast<TClipRect(&)[17]>(upcx::G_0DD0[0]);
inline TClipRect (&AllRects)[4] = reinterpret_cast<TClipRect(&)[4]>(upcx::G_0DB0[0]);
inline TClipRect (&SmallRects)[11] = reinterpret_cast<TClipRect(&)[11]>(upcx::G_0E58[0]);
inline Integer& BaseWord0 = reinterpret_cast<Integer&>(upcx::G_0000[0]);
inline Integer& BaseWord2 = reinterpret_cast<Integer&>(upcx::G_0002[0]);
inline Integer& BaseWord4 = reinterpret_cast<Integer&>(upcx::G_0004[0]);
inline FillPatternType& FillPatternData = reinterpret_cast<FillPatternType&>(upcx::G_0006[0]);
inline TSceneEntry (&SceneTable)[18] = reinterpret_cast<TSceneEntry(&)[18]>(upcx::G_000C[0]);
inline Byte& ShowSuppliesFlag = upcx::G_0030[0];
inline Byte& GameTick662 = upcx::G_0662[0];
inline Byte& GameTick663 = upcx::G_0663[0];
inline Word& SecondMargin = reinterpret_cast<Word&>(upcx::G_069C[0]);
inline Word& HeaderTop = reinterpret_cast<Word&>(upcx::G_069E[0]);
inline Word& ScreenMargin = reinterpret_cast<Word&>(upcx::G_06A0[0]);
inline TLandmark (&Landmarks)[18] = reinterpret_cast<TLandmark(&)[18]>(upcx::G_0896[0]);
inline string& LocationPrompt = reinterpret_cast<string&>(upcx::G_0684[0]);
inline string& PressSpacePrompt = reinterpret_cast<string&>(upcx::G_0664[0]);

// --- Shared UGlobals aliases --------------------------------------------
inline Byte& SoundFlag = uglobals::G_1410[0];
inline string& Answer = reinterpret_cast<string&>(uglobals::G_141A[0]);
inline Byte& QuitRequested = uglobals::G_1520[0];
inline Pointer& OldTimerVector = reinterpret_cast<Pointer&>(uglobals::G_1536[0]);
inline Pointer& NewTimerVector = reinterpret_cast<Pointer&>(uglobals::G_153A[0]);
inline Pointer& TimerState = reinterpret_cast<Pointer&>(uglobals::G_153E[0]);
inline Byte& BetweenLandmarks = uglobals::G_1552[0];
inline Word& MenuChoice = reinterpret_cast<Word&>(uglobals::G_1570[0]);
inline Byte& DisplayModeFlag = uglobals::G_1578[0];
inline Word& CursorX = reinterpret_cast<Word&>(uglobals::G_157A[0]);
inline Word& CursorY = reinterpret_cast<Word&>(uglobals::G_157C[0]);
inline Integer& EditCursorX = reinterpret_cast<Integer&>(uglobals::G_157E[0]);
inline Integer EditCursorY;
inline Byte& AbortFlag = uglobals::G_1586[0];
inline Byte& WinFlag = uglobals::G_1587[0];
inline String<10> (&PartyNames)[5] = reinterpret_cast<String<10>(&)[5]>(uglobals::G_1589[0]);
inline Byte& Month = uglobals::G_15C1[0];
inline Real& Oxen = reinterpret_cast<Real&>(uglobals::G_15C4[0]);
inline Integer& Food = reinterpret_cast<Integer&>(uglobals::G_15CA[0]);
inline Byte Clothing;
inline Word Bullets;
inline Byte& SpareWheels = uglobals::G_15CF[0];
inline Byte& SpareAxles = uglobals::G_15D0[0];
inline Byte& SpareTongues = uglobals::G_15D1[0];
inline Real& Money = reinterpret_cast<Real&>(uglobals::G_15D2[0]);
inline Real& Health = reinterpret_cast<Real&>(uglobals::G_15D8[0]);
inline Byte (&PartyIllness)[5] = reinterpret_cast<Byte(&)[5]>(uglobals::G_15DE[0]);
inline Byte (&PartyIllnessDays)[5] = reinterpret_cast<Byte(&)[5]>(uglobals::G_15E3[0]);
inline ShortInt& Pace = reinterpret_cast<ShortInt&>(uglobals::G_15E8[0]);
inline Integer& CurrentLandmark = reinterpret_cast<Integer&>(uglobals::G_15EA[0]);
inline Real& WeatherFactor = reinterpret_cast<Real&>(uglobals::G_15EC[0]);
inline Real& ConditionFactor = reinterpret_cast<Real&>(uglobals::G_15F2[0]);
inline Byte (&VisitedLandmarks)[18] = reinterpret_cast<Byte(&)[18]>(uglobals::G_15F8[0]);
inline Byte& VisitedCount = uglobals::G_160A[0];
inline Integer& TotalMiles = reinterpret_cast<Integer&>(uglobals::G_160B[0]);
inline Integer& MilesSinceLandmark = reinterpret_cast<Integer&>(uglobals::G_160D[0]);
inline Byte& DistanceToNext = uglobals::G_160F[0];
inline Byte& NextLandmark = uglobals::G_1610[0];
inline Byte& FirstMenuFlag = uglobals::G_1617[0];
inline Byte& DialogStopped = uglobals::G_1618[0];
inline Real (&EventThreshold)[15] = reinterpret_cast<Real(&)[15]>(uglobals::G_161A[0]);
inline Byte& MapShownFlag = uglobals::G_1728[0];
inline Byte& AtLandmarkFlag = uglobals::G_1729[0];
inline Byte& IllnessCount = uglobals::G_172A[0];
inline Byte& TrailDelay = uglobals::G_172B[0];
inline Byte& TerrainZone = uglobals::G_172C[0];
inline Integer& WeatherIndex = reinterpret_cast<Integer&>(uglobals::G_172E[0]);
inline Integer& WeatherSeverity = reinterpret_cast<Integer&>(uglobals::G_1730[0]);
inline Integer& EventRandom = reinterpret_cast<Integer&>(uglobals::G_1740[0]);
inline TTombstone& Tombstone = reinterpret_cast<TTombstone&>(uglobals::G_1742[0]);
inline Byte& NoOxenFlag = uglobals::G_177C[0];
inline String<10>& MissingPart = reinterpret_cast<String<10>&>(uglobals::G_177E[0]);
inline Char& SongKey = reinterpret_cast<Char&>(uglobals::G_1789[0]);
inline Char& KeyChar = reinterpret_cast<Char&>(uglobals::G_178A[0]);
inline Char& KeyScan = reinterpret_cast<Char&>(uglobals::G_178B[0]);
inline Byte& GraphicsColourFlag = uglobals::G_179A[0];
inline string& CurrentArchiveName = reinterpret_cast<string&>(uglobals::G_179C[0]);

// --- Constants ----------------------------------------------------------
inline const string FortText = "Fort";
inline const string YouAreNowAt = "You are now at ";
inline const string LookAroundText = ".  Would you like to look around? ";
inline const string YesAnswer = "Y";
inline const string NoAnswer = "N";
inline const string JustText = "just";
inline const string MilesText = " miles";
inline const string MileText = " mile";
inline const string YourPartyNow = "Your party is now ";
inline const string PastText = " past ";
inline const string NextLandmarkIs = ".  The next landmark is ";
inline const string CommaSpace = ", ";
inline const string AwayText = " away.";
inline const string PressEnterPrompt = "Press ENTER to size up the situation";
inline const string DateLabel = "Date:";
inline const string WeatherLabel = "Weather:";
inline const string HealthLabel = "Health:";
inline const string FoodLabel = "Food:";
inline const string NextLandmarkLabel = "Next landmark:";
inline const string MilesTraveledLabel = "Miles traveled:";
inline const string PoundsText = " pounds";
inline const string LoseText = ".  Lose ";
inline const string DayText = " day";
inline const string DaysText = "s.";
inline const string DotText = ".";
inline const string EventsPcc = "events.pcc";
inline const string SnowBoundText = "Snow bound";
inline const string SnakebiteSuffix = " has a snakebite.";
inline const string GravesitePrompt = "You pass a gravesite.  Would you\\like to look closer? ";
inline const string IndiansFoodText = "Indians help find food.";
inline const string RoughTrailText = "Rough trail";
inline const string ImpassableTrailText = "Impassable trail";
inline const string LoseTrailText = "Lose trail";
inline const string WrongTrailText = "Wrong trail";
inline const string FireInWagonText = "A fire in the wagon results\\in the loss of:";
inline const string ThreeSpacesBreak = "\\   ";
inline const string OxWandersText = "Ox wanders off";
inline const string IsLostText = " is lost";
inline const string OneOfTheOxen = "One of the oxen ";
inline const string HasDiedText = "has died.";
inline const string IsInjuredText = "is injured.";
inline const string AnOxText = "an ox";
inline const string WheelText = "wheel";
inline const string AxleText = "axle";
inline const string TongueText = "tongue";
inline const string BrokenWagonText = "Broken wagon ";
inline const string WouldYouText = ".  Would you";
inline const string TryRepairText = " like to try to repair it? ";
inline const string RepairedText = "You were able to repair the wagon ";
inline const string WereUnableText = "were unable to";
inline const string DidNotText = "did not";
inline const string YouText = "You ";
inline const string RepairBrokenWagonText = " repair the broken wagon ";
inline const string MustReplaceText = ".  You must replace it with a spare part.";
inline const string AWheelText = "a wheel";
inline const string AnAxleText = "an axle";
inline const string ATongueText = "a tongue";
inline const string SinceNoSpareText = "Since you don't have a spare ";
inline const string MustTradeForOneText = ", you must trade for one.";
inline const string HasBrokenText = " has a broken ";
inline const string ArmText = "arm.";
inline const string LegText = "leg.";
inline const string HeavyFogText = "Heavy fog";
inline const string HailStormText = "Hail storm";
inline const string SevereText = "Severe ";
inline const string BlizzardText = "blizzard";
inline const string ThunderstormText = "thunderstorm";
inline const string FindWildFruitText = "Find wild fruit.";
inline const string AbandonedWagonText = "You find an abandoned wagon";
inline const string ItIsEmptyText = ",\\but it is empty.";
inline const string WithFollowingText = "\\with the following:";
inline const string ThiefText = "A thief comes during the night\\and steals ";
inline const string BadWaterText = "Bad Water";
inline const string VeryLittleWaterText = "Very little water";
inline const string InadequateGrassText = "Inadequate grass";
inline const string MapFileName = "MAP.PCX";
inline const string TrailDividesText = "The trail divides here.  You may:\\\\ 1. head for ";
inline const string HeadForText = "\\ 2. head for ";
inline const string SeeMapText = "\\ 3. see the map\\\\";
inline const string Choices123 = "1-3";
inline const string DallesText =
    "The trail divides here.\\You may:\\\\\\  1. float down the Columbia River\\"
    "  2. take the Barlow Toll Road\\\\\\";
inline const string Choices12 = "1-2";
inline const string Choice1 = "1";
inline const string BarlowPayPrefix = "You must pay ";
inline const string BarlowPaySuffix = " to travel the\\Barlow road.  Are you willing to do\\this?\\";
inline const string NotEnoughCashText = "You do not have enough cash.";
inline const string NoOxenJourneyText =
    "You are unable to continue your journey.  You have no oxen to pull your wagon.";
inline const string RiverText = "River";
inline const string P16File = "P16.PCC";
inline const string FromText = "From ";
inline const string ItIsText = " it is ";
inline const string MilesToText = " miles to ";
inline const string RiverDot = ".";
inline const string SuppliesFile = "supplies.pcc";
inline const string MustTradePrefix = "You must trade for ";
inline const string MustTradeSuffix = "\\to be able to continue.";
inline const string TravelWeatherLabel = "Weather: ";
inline const string TravelHealthLabel = "\\Health: ";
inline const string TravelPaceLabel = "\\Pace: ";
inline const string TravelRationsLabel = "\\Rations: ";
inline const string YouMayText = "You may:\\";
inline const string TravelMenuItems =
    "1. Continue on trail\\2. Check supplies\\3. Look at map\\4. Change pace\\5. Change food rations"
    "\\6. Stop to rest\\7. Attempt to trade";
inline const string Choices18 = "1-8";
inline const string TalkToPeopleText = "8. Talk to people";
inline const string BuySuppliesText = "9. Buy supplies";
inline const string Choices19 = "1-9";
inline const string HuntForFoodText = "8. Hunt for food";
inline const string TravelOxFile = "travelox.pcc";
inline const string SceneryFile = "scenery.pcc";
inline const string CrSpaceKeys = "\r ";
inline const string SpaceCrKeys = " \r";
inline const string PressSpaceText = "Press SPACE BAR to continue";
inline const string LocationPromptText = "What is your choice? ";

void TravelTheTrail();

} // namespace utravel

#pragma once

// Direct C++ translation of pascal/v2.0/UMGMT.PAS (image 0x0C000).
// The Oregon Top Ten display and the "how points are earned" pages.

#include "pascal/bridge.h"

namespace umgmt
{
using namespace pascal;

const string TopTenTitle = "The Oregon Top Ten";
const string EmptyTitle = "";
const string PointsQuestion = "Would you like to see how\\points are earned? ";
const string NoAnswer = "N";
const string OnArrivingTitle = "On Arriving in Oregon";
const string PeoplePointsText =
    "Your most important resource is the\\people you have with you.  You\\receive points for each member "
    "of\\your party who arrives safely; you\\receive more points if they arrive\\in good health!\\";
const string HealthOf = "Health of";
const string PartyWord = "Party";
const string PointsPer = "Points per";
const string PersonWord = "Person";
const string HealthValues = "good\\fair\\poor\\very poor";
const string HealthPoints = "500\\400\\300\\200";
const string ResourcesText =
    "The resources you arrive with will\\help you get started in the new\\land.  You receive points for "
    "each\\item you bring safely to Oregon.\\";
const string ResourcesOf = "Resources of";
const string ItemWord = "Item";
const string ResourceItems =
    "wagon\\ox\\spare wagon part\\set of clothing\\bullets (each 50)\\food (each 25 pounds)\\cash (each 5 "
    "dollars)";
const string ResourcePoints = "50\\ 4\\ 2\\ 2\\ 1\\ 1\\ 1";
const string OccupationText =
    "You receive points for your\\occupation in the new land.\\Because more farmers and\\carpenters were needed "
    "than\\bankers, you receive double\\points upon arriving in Oregon\\as a carpenter, and triple\\points for "
    "arriving as a farmer.";

// --- Shared UGlobals / UPCX aliases -------------------------------------
inline Byte& QuitRequested = uglobals::G_1520[0];
inline string& Answer = reinterpret_cast<string&>(uglobals::G_141A[0]);
inline Word& CursorX = reinterpret_cast<Word&>(uglobals::G_157A[0]);
inline Word& CursorY = reinterpret_cast<Word&>(uglobals::G_157C[0]);
inline Word& ScreenMargin = reinterpret_cast<Word&>(upcx::G_06A0[0]);
inline Word& HeaderTop = reinterpret_cast<Word&>(upcx::G_069E[0]);

// 0x0C000:0x0433 -- display Top Ten and points explanation screens.
void ShowTopTenScreen();

} // namespace umgmt

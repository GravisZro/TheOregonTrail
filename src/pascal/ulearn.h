#pragma once

// Direct C++ translation of pascal/v2.0/ULEARN.PAS (image 0x0C6B0).
// "Learn about the trail" text pages shown from the options screen.

#include "pascal/bridge.h"

namespace ulearn
{
using namespace pascal;

const string IntroText =
    "Try taking a journey by\\covered wagon across 2000\\miles of plains, rivers, and\\mountains.  Try!  On "
    "the\\plains, will you slosh your\\oxen through mud and\\water-filled ruts or will you\\plod through dust six "
    "inches\\deep?";
const string RiversText =
    "How will you cross the rivers?\\If you have money, you might\\take a ferry (if there is a\\ferry).  Or, you "
    "can ford the\\river and hope you and your\\wagon aren't swallowed alive!";
const string SuppliesText =
    "What about supplies?  Well, if\\you're low on food you can\\hunt.  You might get a buffalo...\\you might.  "
    "And there are\\bear in the mountains.";
const string DallesText =
    "At the Dalles, you can try\\navigating the Columbia River,\\but if running the rapids with\\a makeshift raft "
    "makes you\\queasy, better take the Barlow\\Road.";
const string SurvivalText =
    "If for some reason you don't\\survive -- your wagon burns,\\or thieves steal your oxen, or\\you run out of "
    "provisions, or\\you die of cholera -- don't\\give up!  Try again...and\\again...until your name is up\\with "
    "the others on The Oregon\\Top Ten.";
const string ControlSKey = "Control-S key";
const string ControlSText = "You may turn the sound on or\\off during the program by\\pressing Control-S.";
const string EscKey = "Esc key";
const string EscText =
    "You may want to quit in the\\middle of the program.  If so,\\press the Escape (Esc) key\\twice whenever the "
    "computer is\\waiting for a response.";
const string TeamHeader = "The software team responsible";
const string TeamIntro = "for creation of this product includes:";
const string EdGratz = "Ed Gratz";
const string CharolynKapplinger = "Charolyn Kapplinger";
const string MarkPaquette = "Mark Paquette";
const string LarryPhenow = "Larry Phenow";
const string JulieRedland = "Julie Redland";

// --- Shared UGlobals / UPCX aliases -------------------------------------
inline Byte& QuitRequested = uglobals::G_1520[0];
inline Word& ScreenMargin = reinterpret_cast<Word&>(upcx::G_06A0[0]);
inline Word& BaseY = reinterpret_cast<Word&>(uglobals::G_1582[0]);

// 0x0C6B0:0x051B
void LearnAboutTrail();

} // namespace ulearn

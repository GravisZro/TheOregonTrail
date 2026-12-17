#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include "asset_loader.h"
#include "real48.h"

enum class Occupation { Banker = 0, Carpenter = 1, Farmer = 2 };
enum class Pace { Steady = 0, Strenuous = 1, Grueling = 2 };
enum class Rations { Filling = 0, Meager = 1, BareBones = 2 };

struct Person {
    std::string name;
    int health = 3;        // 0 very poor .. 3 good
    int illnessDays = 0;
    bool alive = true;
};

struct Rect {
    int16_t x = 0, y = 0, w = 0, h = 0;
};

// Small pure functions mirrored from the original binary (tested against the
// emulated executable in tests/test_against_original.py).
uint32_t ot_seed_advance(uint32_t seed);    // 0x20a40:0xb89
int ot_random_int(uint32_t& seed, int n);  // 0x10490:0x8c / 0x20a40:0xb3a
Real48 ot_random_real(uint32_t& seed);      // 0x20a40:0xb50
int ot_min(int a, int b);                 // 0x6060:0x7e8
int ot_max(int a, int b);                 // 0x6060:0x815
bool ot_rects_intersect(const Rect& a, const Rect& b); // 0x7ce0:0x2a16
void ot_hunt_step(int8_t animalX, int targetX, int8_t g342, int8_t g343,
                  int8_t* outFacing, int16_t* outOffset); // 0x6060:0xeec

class Game {
public:
    Game();

    void newGame();
    void setSeed(uint32_t seed);
    int rngInt(int n);        // 0..n-1 (original PRNG high-word mod n)
    int rngRange(int lo, int hi) { return lo + rngInt(hi - lo + 1); }
    Real48 rngReal();         // original Real48 random [0,1)

    // ----- setup -----
    Occupation occupation = Occupation::Banker;
    std::string leaderName;
    std::vector<Person> party;
    int month = 2; // 0 = January, 2 = March ... default March
    int day = 1;
    int year = 1848;

    // ----- resources -----
    int cashCents = 160000;
    int oxen = 0;
    bool oxenHalfWounded = false; // Real48 oxen half injury state
    int food = 0;
    int clothing = 0;
    int bullets = 0;
    int wheels = 0;
    int axles = 0;
    int tongues = 0;
    int spareParts() const { return wheels + axles + tongues; }

    // ----- journey state -----
    int currentLandmark = 0;
    int nextLandmark = 1;
    int distanceRemaining = 102;
    int milesTraveled = 0;
    int totalMiles = 0;
    int totalDistance = 2083;
    int pace = 0;    // Pace
    int rations = 0; // Rations
    int weather = 3; // index into weather table
    int daysOnTrail = 0;
    int branchChoice = -1;
    bool arrivedAtLandmark = true;
    bool riverCrossed = true;
    int riverWidth = 0, riverDepth = 0;
    int riverDepth10 = 30;
    Real48 riverDepthReal;
    Real48 riverSpeedReal;
    bool riverHasFerry = false, riverHasGuide = false;
    int guideClothingCost = 0;
    bool atFort = false;
    bool gameOver = false;
    bool reachedOregon = false;
    bool won = false;
    std::string deathMessage;
    uint32_t seed = 0x12345678;
    bool soundOn = true;
    bool roughTrail = false;
    bool debugTravel = false;
    // Original saved-state / map state bytes (DS:0x15f8..0x1616).
    uint8_t mapVisited[18]{};
    uint8_t mapFlag160a = 0;
    uint8_t rawWeatherA[6]{};
    uint8_t rawWeatherB[6]{};
    uint8_t rawIllness[5]{};
    uint8_t rawIllnessDays[5]{};
    int weatherZone = 0;
    int weather172a = 0;
    int weather172e = 1;
    int weather1730 = 1;
    int weather1732 = 0;
    int weather172b = 0;
    Real48 weatherAdjustA;
    Real48 weatherAdjustB;
    uint8_t rawHealthPenalty[6]{};
    uint8_t rawHealthAccum[6]{};

    // Additional reconstructed shared state (UTRAVEL / URIVER).
    int drownedCount = 0;
    bool noOxenFlag = false;
    std::string missingPart;
    std::string lastLossText;
    uint8_t trailTomb[4]{};

    // ----- UI-facing logs -----
    std::string lastEventText;
    std::vector<std::string> pendingMessages;

    // ----- helpers -----
    int aliveCount() const;
    int overallHealth() const; // 0..3
    int healthIndex() const;   // original 0x15d8/35: 0 good..3 very poor
    std::string healthName() const;
    static std::string weatherName(int w);
    static std::string paceName(int p);
    static std::string rationName(int r);
    static std::string monthName(int m);
    static std::string occupationName(Occupation o);
    const char* currentLandmarkName() const;
    const char* nextLandmarkName() const;

    void setOccupation(Occupation o);
    void initParty(const std::vector<std::string>& names);
    int occupationCashCents() const;
    int occupationMultiplier() const;

    // ----- store -----
    int priceOxenYokeCents() const { return 4000; }
    int priceFoodPoundCents() const { return 20; }
    int priceClothingSetCents() const { return 1000; }
    int priceAmmoBoxCents() const { return 200; } // 20 bullets
    int pricePartCents() const { return 1000; }

    // ----- calendar / travel -----
    void advanceDate(int days);
    void dailyUpdate(int arg);
    Real48 baseMilesForDay();
    int computeTravelDayMiles();
    void consumeFood();
    void updateHealthDaily();
    void rollWeather();
    int paceMiles() const;
    // Advances one day of travel; returns true if a landmark was reached.
    bool travelOneDay();
    void restDays(int n);
    void arriveAtLandmark();
    bool continueJourney(); // handles branch choice / next segment
    void chooseBranch(int option); // 1 = default/next, 2 = alt
    void startRiverIfNeeded();
    std::string crossRiver(int method); // 0 ford,1 caulk,2 ferry,3 guide,4 wait
    void waitAtRiver();
    void resetRiver();

    // ----- random events / hunting / food -----
    std::string maybeEvent();
    std::string addFoodFromHunt(int pounds);
    std::string takeDamageOrLose(const std::string& what, int amount);

    // ----- original save record helpers -----
    void encodeSaveRecord(uint8_t out[143]) const;
    bool decodeSaveRecord(const uint8_t in[143]);

    // ----- score / death -----
    int computeScore() const;
    std::string ratingForScore(int score) const;
    void killPerson(int index, const std::string& cause);
    void checkDeath();

    // ----- top ten / tombstones -----
    std::vector<HighScore> highScores;
    std::vector<Tombstone> tombstones;
    void resetTopTen(const std::vector<HighScore>& defaults);
    bool qualifiesForTopTen(int score) const;
    void insertHighScore(const std::string& name, int score);

private:
    void addMessage(const std::string& s) { pendingMessages.push_back(s); }

    // Shared Pascal helper routines (UGDATA / UUI / URIVER).
    Real48 oxenValue() const;
    void setOxenValue(double v);
    int riverWeatherIndex() const;
    void updateRiverConditions();
    int selectRandomPerson();
    void removePartyMember(int index);
    std::string randomIllness();
    std::string loseSupplies(const Real48& p);
    std::string loseOxen(const Real48& p);
    std::string drownPeople(const Real48& p);
    std::string loseDaysEvent(const std::string& msg, int count);
};

int daysInMonth(int month, int year);
std::string uuiSupplyText(int index, int count);

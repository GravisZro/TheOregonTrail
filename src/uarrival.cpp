#include "uarrival.h"
#include "helpers.h"
#include <cstring>
#include "ugdata.h"
#include "uhunt.h"
#include "utravel.h"
#include "uui.h"
#include "game_data.h"
// UARRIVAL module: core logic (built into ot_core with OT_CORE_ONLY)
// and UI methods (built into ot_app with OT_APP_ONLY).
#ifndef OT_APP_ONLY
#include "uarrival.h"
#include "helpers.h"

#include <algorithm>

namespace uarrival {

static const char* const kSingular[7] = {
    "ox", "set", "box", "wheel", "axle", "tongue", "pound"
};
static const char* const kUnitSuffix[7] = {
    "en", "s", "es", "s", "s", "s", "s"
};
static const char* const kWagonPartName[3] = {
    "wagon wheels", "wagon axles", "wagon tongues"
};

// UARRIVAL.PAS: BasePrices: array[0..6] of Real.
static const double kBasePriceDollars[7] = {
    20.0, 10.0, 2.0, 10.0, 10.0, 10.0, 0.2
};

static bool validItem(int item) { return item >= 0 && item <= 6; }

static int inventoryItem(const Inventory& inv, int item) {
    switch (item) {
        case Oxen: return inv.oxen;
        case Clothing: return inv.clothing;
        case Ammunition: return inv.bullets;
        case Wheels: return inv.wheels;
        case Axles: return inv.axles;
        case Tongues: return inv.tongues;
        case Food: return inv.food;
        default: return 0;
    }
}

static void setInventoryItem(Inventory& inv, int item, int value) {
    switch (item) {
        case Oxen: inv.oxen = value; break;
        case Clothing: inv.clothing = value; break;
        case Ammunition: inv.bullets = value; break;
        case Wheels: inv.wheels = value; break;
        case Axles: inv.axles = value; break;
        case Tongues: inv.tongues = value; break;
        case Food: inv.food = value; break;
        default: break;
    }
}

static bool exceedsReal(int have, int add, int limit) {
    Real48 sum = Real48::add(Real48::fromInt(have), Real48::fromInt(add));
    return Real48::compare(sum, Real48::fromInt(limit)) > 0;
}

static std::string truncatePascal(const std::string& s, size_t maxLen) {
    return s.size() > maxLen ? s.substr(0, maxLen) : s;
}

// ---------------------------------------------------------------------------
// FortStore / ValidatePurchase
// ---------------------------------------------------------------------------

Real48 basePriceReal(int item) {
    if (!validItem(item)) return Real48::zero();
    return Real48::fromDouble(kBasePriceDollars[item]);
}

Real48 priceMultiplierReal(int landmark) {
    // FortStore case CurrentLandmark of:
    if (landmark >= 0 && landmark <= 2) return Real48::fromDouble(1.0);
    if (landmark >= 3 && landmark <= 4) return Real48::fromDouble(1.25);
    if (landmark >= 5 && landmark <= 7) return Real48::fromDouble(1.5);
    if (landmark >= 8 && landmark <= 10) return Real48::fromDouble(1.75);
    if (landmark >= 11 && landmark <= 12) return Real48::fromDouble(2.0);
    if (landmark == 13) return Real48::fromDouble(2.25);
    if (landmark >= 14 && landmark <= 17) return Real48::fromDouble(2.5);
    // The Pascal case has no else branch (PriceMult is uninitialized for an
    // impossible landmark).  Keep the historical C++ fallback of 1.0.
    return Real48::fromDouble(1.0);
}

Real48 priceReal(int item, int landmark) {
    if (!validItem(item)) return Real48::zero();
    return Real48::mul(basePriceReal(item), priceMultiplierReal(landmark));
}

int multiplierPercent(int landmark) {
    if (landmark >= 0 && landmark <= 2) return 100;
    if (landmark >= 3 && landmark <= 4) return 125;
    if (landmark >= 5 && landmark <= 7) return 150;
    if (landmark >= 8 && landmark <= 10) return 175;
    if (landmark >= 11 && landmark <= 12) return 200;
    if (landmark == 13) return 225;
    if (landmark >= 14 && landmark <= 17) return 250;
    return 100;
}

int basePriceCents(int item) {
    if (!validItem(item)) return 0;
    // BasePrices are dollars; convert to cents with the Real48 rules.
    Real48 cents = Real48::mul(basePriceReal(item), Real48::fromInt(100));
    return cents.toIntRound();
}

int priceCents(int item, int landmark) {
    if (!validItem(item)) return 0;
    Real48 cents = Real48::mul(priceReal(item, landmark), Real48::fromInt(100));
    return cents.toIntRound();
}

std::string priceText(int item, int landmark) {
    if (!validItem(item)) return "";
    std::string amount = otFormatMoneyCents(priceCents(item, landmark), false);
    if (!amount.empty() && amount[0] == '$') amount.erase(0, 1);
    if (amount.size() < 5) amount = std::string(5 - amount.size(), ' ') + amount;
    return amount + " per " + kSingular[item];
}

std::string quantityPrompt(int item) {
    if (!validItem(item)) return "";
    return std::string("How many ") + kSingular[item] + kUnitSuffix[item] + "? ";
}

std::string validate(int item, int qty, const Inventory& inv,
                     int cashCents, int landmark, bool quantityEntered) {
    if (!validItem(item)) return "";

    // ValidatePurchase: Amount * Prices[ItemIndex] > Money
    Real48 money = Real48::div(Real48::fromInt(cashCents), Real48::fromInt(100));
    Real48 cost = Real48::mul(Real48::fromInt(qty), priceReal(item, landmark));
    if (Real48::compare(cost, money) > 0) {
        return std::string("You cannot afford that") +
               (quantityEntered ? " many" : "") + ".";
    }

    // if ItemIndex = 0 then if Supplies[0] + Amount > 20.0
    if (item == Oxen && exceedsReal(inv.oxen, qty, 20)) {
        return "You may only take 20 oxen.";
    }

    // if ItemIndex = 6 then if Supplies[6] + Amount > 2000.0
    if (item == Food && exceedsReal(inv.food, qty, 2000)) {
        return "Your wagon may only carry 2000 pounds of food.";
    }

    // if (ItemIndex > 2) and (ItemIndex < 6) then
    //   if Supplies[ItemIndex] + Amount > 3.0
    if (item >= Wheels && item <= Tongues) {
        int stock = inventoryItem(inv, item);
        if (exceedsReal(stock, qty, 3)) {
            return std::string("Your wagon may only carry 3 ") +
                   kWagonPartName[item - Wheels] + ".";
        }
    }
    return "";
}

void applyPurchase(int item, int qty, Inventory& inv, int& cashCents, int landmark) {
    if (!validItem(item)) return;
    if (item == Ammunition) {
        inv.bullets += qty * 20;
    } else {
        setInventoryItem(inv, item, inventoryItem(inv, item) + qty);
    }
    // Money := Money - Amount * Prices[ItemIndex]
    cashCents -= qty * priceCents(item, landmark);
}

// ---------------------------------------------------------------------------
// TradeWithEmigrant (0x07ce0:0x11c3)
// ---------------------------------------------------------------------------

TradeResult tradeWithEmigrant(const Inventory& inv, int eventFlag,
                              const std::string& eventItem,
                              bool willingToTrade,
                              const std::function<int(int)>& randomInt,
                              const std::function<Real48()>& randomReal) {
    TradeResult result;
    result.inventory = inv;
    result.eventFlag = eventFlag;
    result.eventItem = eventItem;
    if (!randomInt || !randomReal) return result;

    // RType := RandomInt(7); GType := RandomInt(7);
    // if GType = RType then GType := (RType + 1) mod 7;
    int rType = randomInt(7);
    int gType = randomInt(7);
    if (gType == rType) gType = (rType + 1) % 7;
    result.needItem = rType;
    result.offerItem = gType;

    // PriceR := BasePrices[RType] / Factor, with Factor = $14 for ammunition
    // (item 2), else 1; the same for PriceG.
    Real48 priceR = basePriceReal(rType);
    Real48 priceG = basePriceReal(gType);
    if (rType == Ammunition) priceR = Real48::div(priceR, Real48::fromInt(20));
    if (gType == Ammunition) priceG = Real48::div(priceG, Real48::fromInt(20));

    // Ratio := Random * 1.2 + 1.0; Ratio := PriceR / (PriceG * Ratio);
    Real48 randomFactor = Real48::add(
        Real48::mul(randomReal(), Real48::fromDouble(1.2)),
        Real48::fromDouble(1.0));
    Real48 ratio = Real48::div(priceR, Real48::mul(priceG, randomFactor));

    // HaveCount := Trunc(Supplies[RType] + 0.5);
    int haveCount = Real48::add(Real48::fromInt(inventoryItem(inv, rType)),
                                Real48::fromDouble(0.5)).toIntTrunc();

    // if Ratio < 1.0 then Want := Trunc(1.0 / Ratio); Give := 1;
    // else Want := 1; Give := Trunc(Ratio);
    int want = 1;
    int give = 1;
    if (Real48::compare(ratio, Real48::fromInt(1)) < 0) {
        want = Real48::div(Real48::fromInt(1), ratio).toIntTrunc();
        give = 1;
    } else {
        want = 1;
        give = ratio.toIntTrunc();
    }
    if ((rType == Food && gType == Ammunition) ||
        (rType == Ammunition && gType == Food)) {
        want *= 50;
        give *= 50;
    }
    result.want = want;
    result.give = give;

    // AcceptFlag := ((GType > 2) and (GType < 6) and (Give + Supplies[GType] > 3.0)) or
    //               ((GType = 6) and (Give + Supplies[6] > 2000.0)) or
    //               ((GType = 0) and (Give + Supplies[0] > 20.0));
    int haveGive = inventoryItem(inv, gType);
    bool acceptFlag =
        ((gType > 2) && (gType < 6) && exceedsReal(haveGive, give, 3)) ||
        ((gType == 6) && exceedsReal(haveGive, give, 2000)) ||
        ((gType == 0) && exceedsReal(haveGive, give, 20));

    // if AcceptFlag or (Random > 0.95) then ... No one wants to trade ...
    // Turbo Pascal short-circuit boolean evaluation means the extra Random is
    // consumed only when AcceptFlag is false.
    if (acceptFlag ||
        Real48::compare(randomReal(), Real48::fromDouble(0.95)) > 0) {
        result.status = TradeResult::NoWant;
        return result;
    }

    // if HaveCount < Want then "You don't have this."
    if (haveCount < want) {
        result.status = TradeResult::DontHave;
        return result;
    }

    // if Random > 0.67 then SexStr := S_She else SexStr := S_He;
    result.emigrantShe =
        Real48::compare(randomReal(), Real48::fromDouble(0.67)) > 0;

    if (!willingToTrade) {
        result.status = TradeResult::Declined;
        return result;
    }

    // SpecialFlag := ((Pos(S_Wh, EventItem) > 0) and (GType = 3)) or
    //                ((Pos(S_Ax, EventItem) > 0) and (GType = 4)) or
    //                ((Pos(S_To, EventItem) > 0) and (GType = 5));
    bool specialFlag =
        ((eventItem.find("wh") != std::string::npos) && (gType == 3)) ||
        ((eventItem.find("ax") != std::string::npos) && (gType == 4)) ||
        ((eventItem.find("to") != std::string::npos) && (gType == 5));

    // Supplies[GType] := Give + Supplies[GType] - Ord(SpecialFlag);
    // Supplies[RType] := HaveCount - Want;
    setInventoryItem(result.inventory, gType,
                     give + inventoryItem(result.inventory, gType) -
                         (specialFlag ? 1 : 0));
    setInventoryItem(result.inventory, rType, haveCount - want);

    if (result.eventFlag != 0) {
        if (((result.eventItem.find("ox") != std::string::npos) && (gType == 0)) ||
            specialFlag) {
            result.eventFlag = 0;
            result.eventItem.clear();
        }
    }
    result.status = TradeResult::Traded;
    return result;
}

// ---------------------------------------------------------------------------
// TalkToPeople (0x07ce0:0x17eb)
// ---------------------------------------------------------------------------

DialogueSelection selectDialogue(int currentLandmark, int talkCounter) {
    DialogueSelection s;
    s.index = currentLandmark * 3 + talkCounter;
    s.nextTalkCounter = (talkCounter + 1) % 3;
    if (s.nextTalkCounter < 0) s.nextTalkCounter += 3;
    return s;
}

// ---------------------------------------------------------------------------
// ArrivalInOregon (0x07ce0:0x039a)
// ---------------------------------------------------------------------------

ArrivalScore arrivalScore(int partySize, const Real48& health,
                          const Real48& oxen,
                          int spareWheels, int spareAxles, int spareTongues,
                          int clothing, int bullets, int food,
                          const Real48& moneyDollars, int occupation) {
    ArrivalScore score;
    int healthBucket = Real48::div(health, Real48::fromInt(35)).toIntTrunc();
    score.values[0] = partySize * (500 - healthBucket * 100);
    score.values[1] = 50;
    int roundedOxen = Real48::add(oxen, Real48::fromDouble(0.5)).toIntTrunc();
    score.values[2] = roundedOxen * 4;
    score.values[3] = (spareWheels + spareAxles + spareTongues) * 2;
    score.values[4] = clothing * 2;
    score.values[5] = Real48::div(Real48::fromInt(bullets),
                                  Real48::fromInt(50)).toIntTrunc();
    score.values[6] = Real48::div(Real48::fromInt(food),
                                  Real48::fromInt(25)).toIntTrunc();
    score.values[7] = Real48::div(moneyDollars,
                                  Real48::fromInt(5)).toIntTrunc();

    score.total = 0;
    for (int v : score.values) score.total += v;

    // Non-banker occupations multiply every score value by Occupation
    // (2 carpenter, 3 farmer); banker (1) leaves the values unchanged.
    if (occupation > 1) {
        score.total = 0;
        for (int i = 0; i < 8; ++i) {
            score.values[i] *= occupation;
            score.total += score.values[i];
        }
    }
    return score;
}

ArrivalScore arrivalScore(int partySize, int healthIndex, int oxen,
                          int spareParts, int clothing, int bullets, int food,
                          int cashCents, int occupationMultiplier) {
    // healthIndex is Trunc(Health / 35.0); pass the matching raw threshold so
    // the primary overload performs the same Real48 truncation.
    Real48 health = Real48::fromInt(healthIndex * 35);
    Real48 moneyDollars = Real48::div(Real48::fromInt(cashCents),
                                      Real48::fromInt(100));
    return arrivalScore(partySize, health, Real48::fromInt(oxen),
                        spareParts, 0, 0, clothing, bullets, food,
                        moneyDollars, occupationMultiplier);
}

int topTenRank(const std::array<int, 10>& existingScores, int totalScore) {
    for (int i = 0; i < 10; ++i) {
        if (existingScores[i] < totalScore) return i + 1;
    }
    return 0;
}

std::string occupationBonusPhrase(int occupation) {
    if (occupation == 2) {
        return "For going as a carpenter, your points are doubled.";
    }
    if (occupation == 3) {
        return "For going as a farmer, your points are tripled.";
    }
    return "";
}

// ---------------------------------------------------------------------------
// HandleDeath (0x07ce0:0x0f37)
// ---------------------------------------------------------------------------

TombstoneInfo makeTombstoneInfo(int currentLandmark, int deathPlaceByte,
                                int deathDateByte, const std::string& leaderName,
                                const std::string& epitaph) {
    TombstoneInfo tomb;
    tomb.landmark = currentLandmark & 0xFF; // Tomb.A := Lo(CurrentLandmark)
    tomb.deathPlace = deathPlaceByte & 0xFF;
    tomb.deathDate = deathDateByte & 0xFF;
    tomb.name = truncatePascal(leaderName, 10);   // string[10]
    tomb.epitaph = truncatePascal(epitaph, 40);   // string[40]
    return tomb;
}

bool isValidEpitaphChar(char c) {
    static const std::string chars = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ"
                                     "abcdefghijklmnopqrstuvwxyz ,!?$@#%^&*()\"'.-";
    return chars.find(c) != std::string::npos;
}

// ---------------------------------------------------------------------------
// ChangePace / ChangeFoodRations / RestPrompt
// ---------------------------------------------------------------------------

int paceForChoice(int choice) {
    // case Choice of 1: Pace:=0; 2: Pace:=1; 3: Pace:=2; 4: help end
    switch (choice) {
        case 1: return 0;
        case 2: return 1;
        case 3: return 2;
        default: return -1;
    }
}

int rationForChoice(int choice) {
    // case MenuChoice of 1: Rations:=0; 2: Rations:=1; 3: Rations:=2 end;
    switch (choice) {
        case 1: return 0;
        case 2: return 1;
        case 3: return 2;
        default: return -1;
    }
}

int restDaysForDigit(char digit) {
    if (digit < '0' || digit > '9') return -1;
    return digit - '0';
}

// ---------------------------------------------------------------------------
// USETUP.PAS (0x0d080): Matt's General Store
// ---------------------------------------------------------------------------

namespace setup {

int startingCashCents(int occupation) {
    // ChooseOccupation: 1: Money := 1600.0; 2: 800.0; 3: 400.0;
    switch (occupation) {
        case 1: return 160000;
        case 2: return 80000;
        case 3: return 40000;
        default: return 0;
    }
}

int startingMonthForChoice(int choice) {
    // ChooseMonth: if MenuChoice < 6 then StartingMonth := MenuChoice + 2
    // (1..5 -> March..July; 6 is the advice screen).
    if (choice >= 1 && choice <= 5) return choice + 2;
    return -1;
}

int oxenCostCents(int yoke) {
    // Costs[1] := ParseChoice(Answer) * 40;
    return yoke * 4000;
}

int foodCostCents(int pounds) {
    // Costs[2] := Pounds * 0.2;
    return pounds * 20;
}

int clothingCostCents(int sets) {
    // Costs[3] := ClothingCount * 10;
    return sets * 1000;
}

int ammunitionCostCents(int boxes) {
    // Costs[4] := ParseChoice(Answer) * 2;
    return boxes * 200;
}

int sparePartsCostCents(int wheels, int axles, int tongues) {
    // Costs[5] := (WheelParts + AxleParts + TongueParts) * 10;
    return (wheels + axles + tongues) * 1000;
}

bool foodQuantityAllowed(int pounds) {
    // BuyFood repeats while Pounds > 2000.
    return pounds <= 2000;
}

bool sparePartQuantityAllowed(int quantity) {
    // BuyWagonPart repeats while SpareCount > 3.
    return quantity <= 3;
}

int totalBillCents(const Order& order) {
    return oxenCostCents(order.oxenYoke) +
           foodCostCents(order.foodPounds) +
           clothingCostCents(order.clothingSets) +
           ammunitionCostCents(order.ammunitionBoxes) +
           sparePartsCostCents(order.wheels, order.axles, order.tongues);
}

int oxenCount(const Order& order) {
    // OxenCount := ParseChoice(Answer) * 2;  (2 oxen in a yoke)
    return order.oxenYoke * 2;
}

int ammunitionCount(const Order& order) {
    // Ammunition := ParseChoice(Answer) * 20;  (boxes of 20 bullets)
    return order.ammunitionBoxes * 20;
}

CheckoutError validateCheckout(const Order& order, int cashCents) {
    // if Costs[1] = 0.0 then "Don't forget, you'll need oxen..."
    if (order.oxenYoke == 0) return CheckoutError::NeedOxen;
    // if TotalBill > Money then "Okay, that comes to a total of ..."
    if (totalBillCents(order) > cashCents) return CheckoutError::TooExpensive;
    return CheckoutError::None;
}

} // namespace setup

} // namespace uarrival

#include "uarrival.h"
#include "game.h"
#include <algorithm>
#include <cmath>
#include <sstream>
#include <cstring>

namespace raft {

static const FloatRect kMainRects[14] = {
    {148, 85, 20, 1}, {140, 83, 32, 1}, {140, 81, 36, 1}, {140, 79, 40, 1},
    {144, 77, 40, 1}, {148, 75, 36, 1}, {148, 73, 36, 1}, {148, 66, 32, 6},
    {148, 64, 32, 1}, {152, 60, 24, 3},
    {188, 59, 20, 9}, {188, 70, 20, 9}, {80, 68, 24, 23}, {108, 67, 28, 31},
};
static const FloatRect kSplashRects[5] = {
    {188, 83, 12, 5}, {188, 83, 16, 9}, {188, 83, 20, 13},
    {188, 83, 20, 17}, {180, 83, 28, 22},
};
static const int kXOffsets[10] = {8, 0, 0, 0, 4, 8, 8, 8, 8, 12};
static const int kYOffsets[10] = {23, 21, 19, 17, 15, 13, 11, 9, 2, 0};

static int halfTrunc(int v) { return v / 2; }
// Round((v) * 0.5) as done by real multiply 0x80 then 0xb20.
static int roundHalfPos(int v) { return (v >= 0) ? ((v + 1) / 2) : -(((-v) + 1) / 2); }

static const char* kPluralLabels[7] = {
    "oxen", "sets of clothing", "bullets", "wagon wheels", "wagon axles",
    "wagon tongues", "pounds of food"
};
static const char* kSingularLabels[7] = {
    "ox", "set of clothing", "bullet", "wagon wheel", "wagon axle",
    "wagon tongue", "pound of food"
};

bool mainRect(int index, FloatRect& out) {
    if (index < 0 || index >= 14) return false;
    out = kMainRects[index];
    return true;
}
bool splashRect(int index, FloatRect& out) {
    if (index < 0 || index >= 5) return false;
    out = kSplashRects[index];
    return true;
}
bool waveOffset(int index, int& ox, int& oy) {
    if (index < 0 || index >= 10) return false;
    ox = kXOffsets[index]; oy = kYOffsets[index];
    return true;
}

std::string resourceLossLine(int idx, int count) {
    // 0x10490:0x3244 / UUI.ResourceLossLine.  ResourceNames is indexed 0..6;
    // singular labels are formed by the original Delete operations.
    if (idx < 0 || idx > 6) return "";
    const char* label = (count == 1) ? kSingularLabels[idx] : kPluralLabels[idx];
    return std::to_string(count) + " " + label;
}

bool collisionGeometry(const Obj& raftObj, const Obj& obst, int& outFront, int& outState) {
    outFront = 0;
    outState = 0;
    int u = obst.x + 0x13 - raftObj.x;
    int v = raftObj.yb - obst.yb + 8;
    if (u < 0 || u > 0x32) return false;
    if (v < 0 || v > 0x24) return false;
    outState = 1;
    bool c1 = (v + 5) > halfTrunc(u - 0x13);
    bool c2 = (2 * v + u) > 0x0b;
    bool c3 = (v - 0x0b) < halfTrunc(u);
    bool c4 = (v - 0x0a) < (0x10 - halfTrunc(u - 0x1b));
    if (!(c1 && c2 && c3 && c4)) return false;
    outState = 2;
    // Compare Real(v) against Real(u)/2 (0x351b..0x3549).
    if (2 * v <= u) outFront = 1;
    return true;
}

void Simulation::emitFill(int x1, int y1, int x2, int y2, int color) {
    Op op; op.type = Op::FillRect;
    op.x1 = std::min(x1, x2); op.x2 = std::max(x1, x2);
    op.y1 = std::min(y1, y2); op.y2 = std::max(y1, y2);
    op.color = color;
    ops_.push_back(op);
}
void Simulation::emitLine(int x1, int y1, int x2, int y2, int color) {
    Op op; op.type = Op::Line;
    op.x1 = x1; op.y1 = y1; op.x2 = x2; op.y2 = y2; op.color = color;
    ops_.push_back(op);
}
void Simulation::emitSprite(const FloatRect& r, int dx, int dy, int keyColor, bool expand) {
    Op op; op.type = Op::Sprite;
    op.sx = r.x; op.sy = r.y;
    // 0x24d6:0x3ea passes destX+rect.w / destY+rect.h to the blit and treats
    // the rectangle corners as inclusive, so directly-blitted wave sprites are
    // one pixel wider and taller than the stored table extents.  The four
    // pre-extracted special sprites keep the stored extents.
    op.sw = r.w + (expand ? 1 : 0); op.sh = r.h + 1;
    op.dx = dx; op.dy = dy;
    op.keyColor = keyColor;
    ops_.push_back(op);
}

void Simulation::start(Game& game, Rng rng, RngReal rngReal) {
    game_ = &game;
    rng_ = std::move(rng);
    if (rngReal) rngReal_ = std::move(rngReal);
    else rngReal_ = []() { return Real48::fromInt(1); };
    ops_.clear();
    keyQueue_.clear();
    pendingLines_.clear();
    for (int i = 0; i < 9; ++i) objs_[i] = Obj{};
    aliveOrder_.clear();
    for (int i = 0; i < (int)game.party.size(); ++i)
        if (game.party[i].alive) aliveOrder_.push_back(i);

    // 0x412e color setup using VGA mode (DS:0x179a = 1).
    vga_ = true;
    bgColor_ = vga_ ? 0x85 : 1;
    lineColor_ = vga_ ? 0xc7 : 0;

    // 0x3b21 initialization.
    emitFill(0, 0, 319, 199, bgColor_);
    // 0x7ce0:0x3c16/0x3c24 fill the two river-bank triangles with lineColor
    // using the 3-point arrays at DS:0x5ee and DS:0x5e2.
    for (int y = 0; y <= 95; ++y) {
        int xr = 190 - 2 * y;
        if (xr < 0) xr = 0;
        emitFill(0, y, xr, y, lineColor_);
    }
    for (int y = 89; y <= 199; ++y) {
        int xl = (y <= 198) ? (318 - 2 * (y - 89)) : 99;
        emitFill(xl, y, 319, y, lineColor_);
    }
    for (int i = 2; i <= 5; ++i) objs_[i] = Obj{};
    rightBase_ = 0x64;
    midB_ = 0x59;
    midA_ = 0xbe;
    leftBase_ = 0x5f;

    // Raft (object 0).
    objs_[0].frame = 0;
    objs_[0].x = 0xbe;
    objs_[0].yb = 0x73;
    objs_[0].xr = 0xe1;
    objs_[0].yt = 0x59;

    // Object 8 (trail / landing, frame 13).
    objs_[8].frame = 13;
    objs_[8].x = rightBase_ + 0x3e;
    objs_[8].yb = 0xc7;
    objs_[8].xr = objs_[8].x + 0x21;
    objs_[8].yt = 0xc7 - 0x1f;
    objs_[8].active = 0;

    // Object 7 (direction sign, frame 12).
    objs_[7].frame = 12;
    objs_[7].x = rightBase_ + 0x2e;
    objs_[7].yb = 0xc7;
    objs_[7].xr = objs_[7].x + 0x19;
    objs_[7].yt = 0xc7 - 0x16;
    objs_[7].active = 0;

    curSteer_ = 0;
    targetSteer_ = -1;
    f6_ = -12;
    f4_ = 1;
    fd_ = false;
    fe_ = false;
    landingFlag_ = false;
    fb_ = fc_ = false;
    done_ = landed_ = allDead_ = false;
    lostCount_ = 0;

    drawScene();
}

void Simulation::queueKey(int keyCode) { keyQueue_.push_back(keyCode); }

void Simulation::drawScene() {
    int lastX = 0, lastY = 0;
    const Obj& raftObj = objs_[0];
    for (int i = 0; i <= 9; ++i) {
        FloatRect r = kMainRects[i];
        int x = raftObj.x + kXOffsets[i] - 2;
        int y = raftObj.yb - 0x1a + kYOffsets[i] - r.h;
        emitSprite(r, x, y);
        lastX = x; lastY = y;
    }
    if (lastY < 0x32) {
        int count = 0x35 - lastY;
        if (count >= 0) {
            for (int k = count; ; --k) {
                int x1 = raftObj.x - 4;
                int y1 = leftBase_ - halfTrunc(x1) - k;
                int x2 = raftObj.xr;
                int y2 = leftBase_ - halfTrunc(x2) - k - 1;
                emitLine(x1, y1, x2, y2, lineColor_);
                if (k == 0) break;
            }
        }
        if (lastY < 0x26) {
            int cnt = roundHalfPos(0x26 - lastY);
            if (vga_) ++lastY;
            if (cnt >= 1) {
                FloatRect r;
                int idx = std::max(0, std::min(4, cnt));
                if (splashRect(idx, r)) {
                    for (int n = 0; n < cnt; ++n) emitSprite(r, lastX, lastY);
                }
            }
        }
    }
    if (raftObj.yb + 9 > 0x84) {
        int count = raftObj.yb + 9 - 0x84;
        if (count >= 0) {
            for (int k = count; ; --k) {
                int x1 = raftObj.x - 0x0c;
                int y1 = k + 0xc7 - halfTrunc(x1 - rightBase_);
                int x2 = raftObj.xr + 8;
                int y2 = k + 0xc7 - halfTrunc(x2 - rightBase_);
                emitLine(x1, y1, x2, y2, lineColor_);
                if (k == 0) break;
            }
        }
        int x1 = raftObj.x - 0x0a;
        int y1 = 0xc7 - halfTrunc(raftObj.x - 0x0c - rightBase_);
        int x2 = raftObj.xr + 6;
        int y2 = 0xc7 - halfTrunc(raftObj.xr + 8 - rightBase_);
        emitLine(x1, y1, x2, y2, lineColor_);
    }
}

void Simulation::moveRaft(int delta) {
    if (std::abs(delta) > 1) delta = delta / 2; // C truncation toward zero
    objs_[0].yb += delta;
    objs_[0].yt += delta;
    objs_[0].x += 2 * delta;
    objs_[0].xr += 2 * delta;
    if (delta != 0) {
        drawScene();
    } else {
        Op op; op.type = Op::Delay; op.ms = 6; ops_.push_back(op);
    }
}

void Simulation::handleKey(int key) {
    if (key == 0) return;
    bool left = false, right = false;
    // 0x3d89: left group 0xc8/0x38, 0xc7/0x37, 0xcb/0x34, 0x3c/0x2c
    if (key == 0xc8 || key == 0x38 || key == 0xc7 || key == 0x37 ||
        key == 0xcb || key == 0x34 || key == 0x3c || key == 0x2c) left = true;
    if (key == 0xd0 || key == 0x32 || key == 0xd1 || key == 0x33 ||
        key == 0xcd || key == 0x36 || key == 0x3e || key == 0x2e) right = true;
    if (!left && !right) return;
    if (left) --targetSteer_;
    else ++targetSteer_;
    if (targetSteer_ < -1) targetSteer_ = -1;
    if (targetSteer_ > 1) targetSteer_ = 1;
    if (targetSteer_ != curSteer_) f6_ = 0;
}

bool Simulation::rectsOverlap(const Obj& a, const Obj& b) const {
    // Original 0x7ce0:0x2a16 with Obj words [left,bottom,right,top].
    if (b.x > a.xr) return false;
    if (b.yt > a.yb) return false;
    if (a.x > b.xr) return false;
    if (a.yt > b.yb) return false;
    return true;
}

void Simulation::removeObstacle(int idx) {
    Obj& o = objs_[idx];
    // 0x3554 clamps right/bottom before Bar(A, D, C, B) and then zeros the
    // four rectangle fields in the order C, A, D, B.
    int x2 = std::min(o.xr, 0x13f);
    int yt = std::max(o.yt, 0);
    emitFill(o.x, yt, x2, o.yb, bgColor_);
    o.xr = o.x = o.yb = o.yt = 0;
}

void Simulation::collision(int idx, int& outFront, int& outState) const {
    collisionGeometry(objs_[0], objs_[idx], outFront, outState);
}

void Simulation::updateObstacles() {
    int freeSlot = 0;
    for (int i = 2; i <= 5; ++i) {
        if (objs_[i].xr == 0) freeSlot = i;
    }
    static const uint8_t kRaw004[6] = {0x7c,0x71,0x3d,0x0a,0xd7,0x23};
    Real48 gate = rngReal_();
    Real48 c04; std::memcpy(c04.b, kRaw004, 6);
    if (Real48::compare(gate, c04) < 0 && freeSlot > 0) {
        while (true) {
            int frame = rng_(2) + 10;
            int type = rng_(2);
            Obj& o = objs_[freeSlot];
            o.frame = frame;
            if (type == 0) {
                o.x = 0;
                o.xr = 0x14;
                int y = rng_(0xb4 - leftBase_) + leftBase_ + 0x14;
                o.yb = y;
                o.yt = y - 0x13;
            } else if (type == 1) {
                o.x = rng_(rightBase_ - 0x14);
                o.xr = o.x + 0x14;
                o.yb = 0xc7;
                o.yt = 0xc7 - 0x13;
            }
            bool ok = true;
            for (int j = 2; j <= 5; ++j) {
                if (j == freeSlot) continue;
                // Pascal calls RectIntersect() for every other slot; an empty
                // slot (all four coordinates zero) cannot overlap a spawned
                // obstacle because spawned obstacles have yt > 0.
                if (rectsOverlap(o, objs_[j])) { ok = false; break; }
            }
            if (ok) break;
        }
    }
    lostCount_ = 0; // DS:0x177a reset at 0x3781
    for (int i = 2; i <= 5; ++i) {
        Obj& o = objs_[i];
        if (!(o.xr > 0)) continue;
        o.x += 2;
        o.xr += 2;
        o.yb -= 1;
        o.yt -= 1;
        if (o.xr > 0x13f || o.yt < 0) {
            removeObstacle(i);
            continue;
        }
        int outFront = 0, outState = 0;
        collision(i, outFront, outState);
        FloatRect r2;
        int frame = (o.frame == 10) ? 10 : 11;
        if (mainRect(frame, r2)) emitSprite(r2, o.x, o.yb - r2.h, -1, false);
        if (outState > 0 && outFront == 0) drawScene();
        if (outState == 2) {
            Damage d = buildDamage(i);
            Op op; op.type = Op::DamageOp; op.damage = d; ops_.push_back(op);
            if (allDead_ || game_->gameOver) return;
            removeObstacle(i);
            drawScene();
        }
    }
}

void Simulation::updateSpecial(int idx) {
    Obj& o = objs_[idx];
    if (o.xr > 0x13d) {
        o.active = 0;
        emitFill(o.x, o.yt, 0x13f, o.yb, lineColor_);
        return;
    }
    FloatRect r;
    if (mainRect(o.frame, r)) emitSprite(r, o.x, o.yb - r.h, -1, false);
    o.x += 2;
    o.xr += 2;
    o.yt -= 1;
    o.yb -= 1;
}

void Simulation::updateSpecials() {
    Obj& sign = objs_[7];
    if (sign.active == 0) {
        Op op; op.type = Op::Delay; op.ms = 6; ops_.push_back(op);
    } else {
        updateSpecial(7);
        if (sign.active == 0) {
            sign.x = rightBase_ + 0x2e;
            sign.yb = 0xc7;
            sign.xr = sign.x + 0x17; // 0x32fa reset uses 0x17 (setup used 0x19)
            sign.yt = 0xc7 - 0x16;
        }
    }
    // Original tests Obstacles[8].Active here (not a separate permanent
    // flag); UpdateSpecial(8) clears Active when the trail scrolls past 0x13D.
    if (objs_[8].active != 0) {
        updateSpecial(8);
    } else {
        Op op; op.type = Op::Delay; op.ms = 6; ops_.push_back(op);
    }
}

void Simulation::killAllParty() {
    for (int i = 0; i < (int)game_->party.size(); ++i) {
        game_->party[i].alive = false;
        game_->party[i].health = 0;
    }
    allDead_ = true;
}

void Simulation::removePartySlot(int idx) {
    // 0x10490:0x2fcb: drowning the leader sets the all-dead flag; otherwise
    // move the last active party member into the vacated slot and mark the
    // trailing slot dead.
    if (idx == 0 && game_->aliveCount() <= 1) {
        if (!game_->party.empty()) {
            game_->party[0].alive = false;
            game_->party[0].health = 0;
        }
        allDead_ = true;
        game_->gameOver = true;
        game_->won = false;
        game_->deathMessage = "Everyone in the party\\has died.";
        return;
    }
    int last = -1;
    for (int i = (int)game_->party.size() - 1; i >= 0; --i)
        if (game_->party[i].alive) { last = i; break; }
    if (last < 0) return;
    if (idx == 0) { allDead_ = true; }
    if (idx == last) {
        game_->party[last].alive = false;
        game_->party[last].health = 0;
        return;
    }
    Person moved = game_->party[last];
    moved.alive = true;
    game_->party[idx] = moved;
    game_->party[last].alive = false;
    game_->party[last].health = 0;
}

void Simulation::drownParty(const Real48& threshold) {
    static const uint8_t zeroBytes[6] = {0,0,0,0,0,0};
    Real48 zero; std::memcpy(zero.b, zeroBytes, 6);
    int n = game_->aliveCount();
    if (n <= 0) return;
    int start = (n > 1) ? 1 : 0;
    Real48 th = threshold;
    for (int idx = n - 1; idx >= start; --idx) {
        // 0x10490:0x3325 compares random_real() against the loss probability
        // for each party slot from the last active slot down to slot 1 (or
        // slot 0 when only the leader remains).
        Real48 rv = rngReal_();
        if (Real48::compare(rv, th) < 0) {
            std::string name;
            if (idx >= 0 && idx < (int)game_->party.size())
                name = game_->party[idx].name;
            pendingLines_.push_back(name + " (drowned)\\");
            removePartySlot(idx);
            ++lostCount_;
            // UUI.DrownPeople checks DrownedCount > 10 (0x10490:0x33dd),
            // one beyond the >9 raft-destruction threshold.
            if (lostCount_ > 10) {
                th = zero;
            }
        }
    }
}

void Simulation::loseOxen(const Real48& threshold) {
    // 0x10490:0x3426: Oxen := Trunc(OxenCount + 0.5); roll once per ox;
    // OxenCount := Oxen - Lost (clamped at zero).  Game keeps the fractional
    // original oxen value as oxen - (oxenHalfWounded ? 0.5 : 0).
    Real48 ox = Real48::fromInt(game_->oxen);
    Real48 half = Real48::fromDouble(0.5);
    if (game_->oxenHalfWounded) ox = Real48::sub(ox, half);
    int n = Real48::add(ox, half).toIntTrunc();
    int lost = 0;
    if (n > 0) {
        for (int i = 1; i <= n; ++i) {
            Real48 rv = rngReal_();
            if (Real48::compare(rv, threshold) < 0) ++lost;
        }
    }
    if (lost == 0) {
        // no line
    } else if (lost == 1) {
        pendingLines_.push_back("1 ox\\");
    } else if (lost >= 2 && lost <= 20) {
        pendingLines_.push_back(std::to_string(lost) + " oxen\\");
    }
    if (lost > 0) ++lostCount_;
    int remain = n - lost;
    if (remain < 0) remain = 0;
    game_->oxen = remain;
    game_->oxenHalfWounded = false;
}

void Simulation::loseSupplies(const Real48& threshold) {
    // 0x10490:0x358f: LoadResourceRecord / loop items 1..6 (clothing..food)
    // with short-circuit (R[I] > 0) and Random < P, then StoreResourceRecord.
    // Oxen (item 0) are not touched by LoseSupplies.
    int rec[7] = {
        0, game_->clothing, game_->bullets, game_->wheels,
        game_->axles, game_->tongues, game_->food
    };
    for (int idx = 1; idx <= 6; ++idx) {
        if (!(rec[idx] > 0)) continue;
        Real48 rv = rngReal_();
        if (Real48::compare(rv, threshold) < 0) {
            int lost = rng_(rec[idx]) + 1;
            rec[idx] -= lost;
            pendingLines_.push_back(resourceLossLine(idx, lost) + "\\");
            ++lostCount_;
        }
    }
    game_->clothing = std::max(0, rec[1]);
    game_->bullets  = std::max(0, rec[2]);
    game_->wheels   = std::max(0, rec[3]);
    game_->axles    = std::max(0, rec[4]);
    game_->tongues  = std::max(0, rec[5]);
    game_->food     = std::max(0, rec[6]);
}

Damage Simulation::buildDamage(int code) {
    Damage d;
    d.code = code;
    pendingLines_.clear();
    auto rb = [](uint8_t a, uint8_t b, uint8_t c, uint8_t d0,
                 uint8_t e, uint8_t f) {
        Real48 r; r.b[0]=a; r.b[1]=b; r.b[2]=c; r.b[3]=d0; r.b[4]=e; r.b[5]=f;
        return r;
    };
    // 0x7ce0:0x2f03 calls 0x10490:0x2f2d for every outcome except missed
    // landing (crash animation/sound, or a 500 ms pause when sound is off).
    if (code != 8) {
        if (!game_->soundOn) {
            Op delay; delay.type = Op::Delay; delay.ms = 500; ops_.push_back(delay);
        } else {
            // 0x10490:0x2f2d plays three crash-sound bursts through
            // 0x10490:0x1161.  Each burst makes 4 random_int calls per outer
            // loop iteration (n = |freq2 - freq1|); those calls advance the
            // shared game PRNG even though only sound timing is affected.
            auto burst = [&](int outer, int n) {
                for (int i = 0; i <= outer; ++i)
                    for (int j = 0; j < 4; ++j) (void)rng_(n);
            };
            burst(0x2bc, 0x898 - 0xc8);
            burst(0x7d0, 0x2710 - 0x7d0);
            burst(0x3e8, 0x4e20 - 0xbb8);
            Op b1; b1.type = Op::Beep; b1.freq = 700; b1.ms = 60; ops_.push_back(b1);
            Op b2; b2.type = Op::Beep; b2.freq = 4000; b2.ms = 60; ops_.push_back(b2);
            Op b3; b3.type = Op::Beep; b3.freq = 8000; b3.ms = 60; ops_.push_back(b3);
        }
    }
    if (code >= 2 && code <= 5) {
        // 0.6 / 0.6 / 0.7 Real48 thresholds.
        drownParty(rb(0x80,0x9a,0x99,0x99,0x99,0x19));
        loseOxen(rb(0x80,0x9a,0x99,0x99,0x99,0x19));
        loseSupplies(rb(0x80,0x33,0x33,0x33,0x33,0x33));
    } else if (code == 9) {
        // 0.15 / 0.30 / 0.5 from 0x2fbb..0x2fee.
        drownParty(rb(0x7e,0x9a,0x99,0x99,0x99,0x19));
        loseOxen(rb(0x7f,0x9a,0x99,0x99,0x99,0x19));
        loseSupplies(rb(0x80,0x00,0x00,0x00,0x00,0x00));
    } else if (code == 8) {
        loseSupplies(rb(0x80,0x00,0x00,0x00,0x00,0x00));
    }

    std::string intro;
    if (code >= 2 && code <= 5) intro = "The raft has hit a rock.";
    else if (code == 9) intro = "The raft has hit the shore.";
    else if (code == 8) intro = "The raft has missed the landing.";

    d.lossLines = pendingLines_;
    for (const auto& ln : d.lossLines) d.lossList += ln;

    if (lostCount_ > 9) {
        d.destroyed = true;
        d.allDead = true;
        d.mainText = intro + "  The raft is destroyed; everything has been lost.";
        d.lossLines.clear();
        d.lossList = "\\"; // 0x2e9c single separator byte
        killAllParty();
        allDead_ = true;
        game_->gameOver = true;
        game_->won = false;
        game_->deathMessage = "Everyone in the party\\has died.";
    } else {
        if (code == 8 && d.lossList.empty()) {
            d.lossList = "\\";
            d.lossLines.push_back("");
        }
        if (!d.lossList.empty()) d.mainText = intro + "  You have lost:\\";
        else d.mainText = intro;
        d.allDead = allDead_;
        if (allDead_) {
            game_->gameOver = true;
            game_->won = false;
            game_->deathMessage = "Everyone in the party\\has died.";
        }
    }
    return d;
}

void Simulation::frameStep() {
    if (done_ || allDead_) return;
    int key = 0;
    if (!keyQueue_.empty()) {
        key = keyQueue_.front();
        keyQueue_.erase(keyQueue_.begin());
    }
    handleKey(key);

    if ((f6_ & 1) != 0 || f6_ > 6) {
        int delta = curSteer_ + targetSteer_;
        moveRaft(delta);
        fb_ = (objs_[0].yb > 0x82);
        fc_ = (objs_[0].yt + 0x0e < 0x32);
        if (fc_ || (fb_ && !fe_)) {
            Damage d = buildDamage(9);
            Op op; op.type = Op::DamageOp; op.damage = d; ops_.push_back(op);
            curSteer_ = -curSteer_;
            if (fb_) targetSteer_ = -1;
            else targetSteer_ = 1;
        }
        if (fb_ && fe_) {
            fd_ = true;
            landed_ = true;
        }
    }

    updateObstacles();
    if (allDead_ || game_->gameOver) {
        done_ = true;
        return;
    }
    if (game_->gameOver) { done_ = true; return; }
    updateSpecials();

    if (f6_ == 6) curSteer_ = targetSteer_;

    if (f4_ % 600 == 0) objs_[7].active = 1;
    if (f4_ == 0x7d0) {
        landingFlag_ = true;
        objs_[8].active = 1;
    }
    if (f4_ == 0x7df) fe_ = true;
    if (f4_ == 0x834) {
        Damage d = buildDamage(8);
        Op op; op.type = Op::DamageOp; op.damage = d; ops_.push_back(op);
        fd_ = true;
        if (allDead_) done_ = true;
    }

    ++f6_;
    ++f4_;
    if (fd_) done_ = true;
    if (allDead_) done_ = true;
}

} // namespace raft

// UARRIVAL.PAS — arrival score, death handling and Top Ten helpers.

#include <algorithm>
#include <cstring>
#include <sstream>

int Game::computeScore() const {
    // ArrivalInOregon.ComputeScore / ScoreValues[0..7].
    int partySize = aliveCount();
    int healthIdx = healthIndex();
    int score = partySize * (500 - healthIdx * 100);
    score += 50; // wagon
    int oxenRounded = Real48::add(oxenValue(), ug_c_half()).toIntTrunc();
    score += oxenRounded * 4;
    score += spareParts() * 2;
    score += clothing * 2;
    score += Real48::div(Real48::fromInt(bullets), Real48::fromInt(50)).toIntTrunc();
    score += Real48::div(Real48::fromInt(food), Real48::fromInt(25)).toIntTrunc();
    Real48 money = Real48::fromDouble(cashCents / 100.0);
    score += Real48::div(money, ug_c_5()).toIntTrunc();
    // Pascal multiplies each ScoreValue by 1-based Occupation.
    return score * occupationMultiplier();
}

std::string Game::ratingForScore(int score) const {
    // Exact thresholds from 0x10490:0x2b22..0x2bc0.
    if (score < 0) return "";
    if (score <= 2999) return "Greenhorn";
    if (score <= 5999) return "Adventurer";
    if (score <= 30000) return "Trail guide";
    return "";
}

void Game::killPerson(int index, const std::string& cause) {
    if (index < 0 || index >= (int)party.size()) return;
    if (!party[index].alive) return;
    party[index].alive = false;
    party[index].health = 0;
    party[index].illnessDays = 0;
    if (index < 5) {
        rawIllness[index] = 0xff;
        rawIllnessDays[index] = 0;
    }
    addMessage(party[index].name + " has " + cause + ".");
    checkDeath();
}

void Game::checkDeath() {
    if (aliveCount() == 0 && !party.empty() && !gameOver) {
        gameOver = true;
        won = false;
        deathMessage = "All of the people in your party have died.";
    }
}

void Game::resetTopTen(const std::vector<HighScore>& defaults) {
    highScores = defaults;
    std::sort(highScores.begin(), highScores.end(), [](const HighScore& a, const HighScore& b) {
        return a.score > b.score;
    });
    if (highScores.size() > 10) highScores.resize(10);
}

bool Game::qualifiesForTopTen(int score) const {
    if (highScores.size() < 10) return true;
    return score > highScores.back().score;
}

void Game::insertHighScore(const std::string& name, int score) {
    if (score < 0) score = 0;
    HighScore h;
    h.name = name.substr(0, 15);
    h.score = (uint16_t)std::min(score, 65535);
    highScores.push_back(h);
    std::sort(highScores.begin(), highScores.end(), [](const HighScore& a, const HighScore& b) {
        return a.score > b.score;
    });
    if (highScores.size() > 10) highScores.resize(10);
}

#endif // OT_APP_ONLY

#ifndef OT_CORE_ONLY
#include "app.h"

    void openFortStore() {
        const int landmark = game.currentLandmark;
        const int kWhite = 3;
        const int kBlack = 0;
        fortstore::Inventory inv;
        inv.oxen = game.oxen;
        inv.clothing = game.clothing;
        inv.bullets = game.bullets;
        inv.wheels = game.wheels;
        inv.axles = game.axles;
        inv.tongues = game.tongues;
        inv.food = game.food;
        int cash = game.cashCents;

        // 0x7ce0:0x1d55..0x1e87: header, centered location/date, menu and
        // price list; the bottom prompt is cleared/reprinted after purchases.
        renderer::clear(0);
        renderer::fillRect(86, 0, 234 - 86 + 1, 23 - 0 + 1, kWhite);

        std::string title = kLandmarks[std::max(0, std::min(17, landmark))].name;
        if (title.size() >= 4 && title.compare(0, 4, "the ") == 0) title.erase(0, 4);
        if (title.size() > 27) title.resize(27);
        renderer::pascalText(160 - (int)title.size() * 4, 3, title, kBlack, kWhite);
        std::string date = dateString();
        renderer::pascalText(160 - (int)date.size() * 4, 12, date, kBlack, kWhite);

        int y = renderer::pascalText(0, 38, "You may buy:\\", kWhite, kBlack);
        int itemY = renderer::pascalText(20, y, "1. Oxen           ", kWhite, kBlack);
        renderer::pascalText(20, itemY,
            "2. Clothing\\3. Ammunition\\4. Wagon wheels\\5. Wagon axles\\"
            "6. Wagon tongues\\7. Food\\8. Leave store", kWhite, kBlack);
        for (int i = 0; i < 7; ++i) {
            renderer::pascalText(164, y + i * 9, fortstore::priceText(i, landmark), kWhite, kBlack);
        }

        auto showError = [&](const std::string& msg, bool wrap) {
            renderer::fillRect(0, 160, SCR_W, SCR_H - 160, kBlack);
            if (wrap)
                renderer::pascalText(0, 160, otWrapText(msg, 270), kWhite, kBlack);
            else
                renderer::pascalText(0, 160, msg, kWhite, kBlack);
            renderer::present();
            waitSpacePrompt();
        };
        auto validateAndReport = [&](int item, int qty, bool quantityEntered) -> bool {
            std::string err = fortstore::validate(item, qty, inv, cash, landmark,
                                                  quantityEntered);
            if (err.empty()) return true;
            bool wrap = (item == fortstore::Food) ||
                        (item >= fortstore::Wheels && item <= fortstore::Tongues);
            showError(err, wrap);
            return false;
        };

        while (!renderer::quit) {
            // 0x7ce0:0x1f8f clears only the lower prompt area (y133..199).
            renderer::fillRect(0, 133, SCR_W, SCR_H - 133, kBlack);
            std::string prompt = "You have " + money(cash) +
                                 " to spend.\\Which number? ";
            int ex = 0, ey = 0;
            renderer::pascalTextEx(0, 135, prompt, kWhite, &ex, &ey);
            renderer::present();
            std::string in = readMenuInput(ex, ey, "12345678", false, 1, 1);
            if (renderer::quit) return;
            if (in.empty()) continue;
            if (in[0] == '8') {
                game.oxen = inv.oxen;
                game.clothing = inv.clothing;
                game.bullets = inv.bullets;
                game.wheels = inv.wheels;
                game.axles = inv.axles;
                game.tongues = inv.tongues;
                game.food = inv.food;
                game.cashCents = cash;
                return;
            }
            int item = in[0] - '1';
            // 0x7ce0:0x2056 pre-validates quantity 1 with no error suffix.
            if (!validateAndReport(item, 1, false)) {
                if (renderer::quit) return;
                continue;
            }
            std::string qprompt = fortstore::quantityPrompt(item);
            int qex = 0, qey = 0;
            renderer::pascalTextEx(0, 160, qprompt, kWhite, &qex, &qey);
            renderer::present();
            int maxLen = (item == fortstore::Food) ? 4 : 3;
            std::string qin = readMenuInput(qex, qey, "0123456789", false, maxLen, 1);
            if (renderer::quit) return;
            int qty = qin.empty() ? 0 : std::atoi(qin.c_str());
            if (!validateAndReport(item, qty, true)) {
                if (renderer::quit) return;
                continue;
            }
            fortstore::applyPurchase(item, qty, inv, cash, landmark);
        }
    }

    std::string tradeItemName(int item, int qty) {
        static const char* names[7] = {
            "oxen", "sets of clothing", "bullets", "wagon wheels",
            "wagon axles", "wagon tongues", "pounds of food"
        };
        std::string n = names[std::max(0, std::min(6, item))];
        if (qty == 1) {
            if (item == 0) n = "ox";
            else if (item == 1) n = "set of clothing";
            else {
                size_t p = n.find('s');
                if (p != std::string::npos) n.erase(p, 1);
            }
        }
        return n;
    }

    std::string tradeItemPhrase(int item, int qty) {
        return std::to_string(qty) + " " + tradeItemName(item, qty);
    }

    bool doTrade() {
        // Exact port of 0x7ce0:0x11c3.
        using R = Real48;
        auto fromBytes = [](const uint8_t* b) { return real48FromBytes(b); };
        static const uint8_t raw20[6] = {0x85,0,0,0,0,0x20};
        static const uint8_t raw10[6] = {0x84,0,0,0,0,0x20};
        static const uint8_t raw2[6]  = {0x82,0,0,0,0,0x00};
        static const uint8_t raw02[6] = {0x7e,0xcd,0xcc,0xcc,0xcc,0x4c};
        static const uint8_t raw1[6]  = {0x81,0,0,0,0,0};
        static const uint8_t raw05[6] = {0x80,0,0,0,0,0};
        static const uint8_t raw12[6] = {0x81,0x9a,0x99,0x99,0x99,0x19};
        static const uint8_t raw95[6] = {0x80,0x33,0x33,0x33,0x33,0x73};
        static const uint8_t raw67[6] = {0x80,0x52,0xb8,0x1e,0x85,0x2b};
        static const uint8_t raw3[6]  = {0x82,0,0,0,0,0x40};
        static const uint8_t raw2000[6] = {0x8b,0,0,0,0,0x7a};
        R table[7] = {fromBytes(raw20), fromBytes(raw10), fromBytes(raw2),
                      fromBytes(raw10), fromBytes(raw10), fromBytes(raw10),
                      fromBytes(raw02)};
        int inv[7] = {game.oxen, game.clothing, game.bullets,
                      game.wheels, game.axles, game.tongues, game.food};
        R x[7];
        for (int i = 0; i < 7; ++i) x[i] = R::fromInt(inv[i]);

        auto drawTradeScreen = [&]() {
            renderer::clear(0);
            if (auto* sup = assets.image("SUPPLIES")) {
                renderer::drawSprite(sup, 0, 0, 54, 33, 10, 38, true);
                renderer::drawSprite(sup, 59, 0, 46, 45, 24, 86, true);
                renderer::drawSprite(sup, 109, 0, 72, 50, 100, 96, true);
                renderer::drawSprite(sup, 67, 51, 80, 42, 200, 94, true);
                // 0x14c60:0x3ea's inclusive crop at this call leaves the
                // topmost rifle pixel (source 135,52) transparent.
                renderer::pixel(268, 95, 0);
            }
            drawSuppliesTextBlock(false);
        };
        auto noTrade = [&]() {
            centeredText(160, "No one wants to", 15);
            centeredText(169, "trade with you today.", 15);
            renderer::present();
            waitSpacePrompt();
        };

        drawTradeScreen();
        // 0x7ce0:0x1272 calls 0x10490:0x3be4(0): advances date/health for the
        // spent day (and consumes one PRNG step).
        game.dailyUpdate(0);
        renderer::present();

        int needItem = game.rngInt(7);
        int offerItem = game.rngInt(7);
        if (offerItem == needItem) offerItem = (needItem + 1) % 7;
        auto unitFactor = [&](int item) -> R {
            return item == 2 ? fromBytes(raw20) : fromBytes(raw1);
        };
        // 0x7ce0:0x12b6..1334: price table value divided by 20 for bullets
        // (table stores $2 per box of 20, not per bullet).
        auto itemValue = [&](int item) -> R {
            return R::div(table[item], unitFactor(item));
        };
        R needValue = itemValue(needItem);
        R offerValue = itemValue(offerItem);
        R factor = R::add(R::mul(game.rngReal(), fromBytes(raw12)), fromBytes(raw1));
        R ratio = R::div(needValue, R::mul(offerValue, factor));
        int wanted = 1, offered = 1;
        if (R::compare(ratio, fromBytes(raw1)) >= 0) {
            wanted = 1;
            offered = ratio.toIntTrunc();
        } else {
            wanted = R::div(fromBytes(raw1), ratio).toIntTrunc();
            offered = 1;
        }
        if ((needItem == 6 && offerItem == 2) || (needItem == 2 && offerItem == 6)) {
            wanted *= 50;
            offered *= 50;
        }
        bool invalid = false;
        if (offerItem >= 3 && offerItem <= 5) {
            R cap = fromBytes(raw3);
            if (R::compare(R::add(x[offerItem], R::fromInt(offered)), cap) > 0)
                invalid = true;
        } else if (offerItem == 6) {
            R cap = fromBytes(raw2000);
            if (R::compare(R::add(x[offerItem], R::fromInt(offered)), cap) > 0)
                invalid = true;
        } else if (offerItem == 0) {
            if (R::compare(R::add(x[offerItem], R::fromInt(offered)), fromBytes(raw20)) > 0)
                invalid = true;
        }
        if (invalid) { noTrade(); return false; }
        if (R::compare(game.rngReal(), fromBytes(raw95)) > 0) {
            noTrade();
            return false;
        }
        bool he = R::compare(game.rngReal(), fromBytes(raw67)) <= 0;
        // 0x7ce0:0x152a..1673: if the party does not have the requested
        // amount, print the first sentence plus "You don't have this." and
        // wait SPACE instead of offering the trade.  Otherwise wrap the two
        // sentences separately (276px then 274px) at the saved cursor.
        int haveNeed = R::add(x[needItem], fromBytes(raw05)).toIntTrunc();
        std::string part1 = "You meet another emigrant who wants " +
            tradeItemPhrase(needItem, wanted) + ".  ";
        if (haveNeed < wanted) {
            part1 += "You don't have this.";
            renderer::pascalText(14, 155, otWrapText(part1, 276), 15);
            renderer::present();
            waitSpacePrompt();
            return false;
        }
        std::string msg = part1 + std::string(he ? "He" : "She") +
            " will trade you " + tradeItemPhrase(offerItem, offered) + ".";
        // 0x7ce0:0x1664 wraps the complete offer sentence at 274 px.
        renderer::pascalText(14, 155, otWrapText(msg, 274), 15);
        renderer::pascalText(14, 192, "Are you willing to trade? ", 15);
        renderer::present();
        if (readYesNo(14 + 26 * 8, 192) != 'Y') return false;
        // Apply trade to supplies (inventory snapshot arithmetic).  The
        // broken-wagon missing-part special case consumes one of the received
        // spare parts (UARRIVAL.TradeWithEmigrant SpecialFlag).
        bool eventActive = game.noOxenFlag || eventTradeStop;
        std::string ev = game.missingPart;
        bool specialFlag =
            ((ev.find("wh") != std::string::npos) && (offerItem == 3)) ||
            ((ev.find("ax") != std::string::npos) && (offerItem == 4)) ||
            ((ev.find("to") != std::string::npos) && (offerItem == 5));
        bool special = eventActive && specialFlag;
        x[offerItem] = R::add(x[offerItem], R::fromInt(offered));
        if (special) x[offerItem] = R::sub(x[offerItem], R::fromInt(1));
        x[needItem] = R::sub(x[needItem], R::fromInt(wanted));
        int out[7];
        for (int i = 0; i < 7; ++i) out[i] = std::max(0, x[i].toIntRound());
        game.oxen = out[0]; game.clothing = out[1]; game.bullets = out[2];
        game.wheels = out[3]; game.axles = out[4]; game.tongues = out[5];
        game.food = out[6];
        if (eventActive) {
            if (((ev.find("ox") != std::string::npos) && (offerItem == 0)) || special) {
                eventTradeStop = false;
                game.noOxenFlag = false;
                game.missingPart.clear();
            }
        }
        drawSuppliesTextBlock(false);
        renderer::present();
        if (!renderer::headless) SDL_Delay(1000);
        return true;
    }

    void talkToPeople() {
        if (assets.dialogues().empty()) { showMessage("Talk", "There is no one here to talk to."); return; }
        // Exact 0x7ce0:0x17eb selection: index = currentLandmark*3 +
        // DS:0x1740; advance DS:0x1740 = (old+1) % 3.
        int idx = game.currentLandmark * 3 + talkCycle;
        talkCycle = (talkCycle + 1) % 3;
        if (idx < 0 || idx >= (int)assets.dialogues().size()) idx = 0;
        const auto& d = assets.dialogues()[idx];
        // Exact 0x7ce0:0x17eb dialogue screen: 1df2(0,170) ornament frame,
        // wrapped " speaker tells you: " at (36,45), then wrapped text at the
        // saved cursor, SPACE wait.
        renderer::clear(0);
        ornamentFrame(0, 170);
        std::string header = d.speaker + " tells you:";
        std::string wrappedHeader = otWrapText(header, 248);
        int ex = 0, ey = 0;
        renderer::pascalTextEx(36, 45, wrappedHeader, 15, &ex, &ey);
        // Original body starts on the line after the header cursor (y=63)
        // and is wrapped with surrounding double quotes at width 248.
        std::string wrappedBody = otWrapText("\"" + d.text + "\"", 248);
        renderer::pascalText(36, 63, wrappedBody, 15);
        waitSpacePrompt();
    }

    void changePace() {
        // Exact port of 0x7ce0:0x24bf.
        const std::string paceStr =
            "The pace at which you travel\\can change.  Your choices are:\\\\"
            "  1. a steady pace\\  2. a strenuous pace\\  3. a grueling pace\\  4. ";
        const std::string dynStr = "find out what these\\different paces mean\\";
        while (true) {
            renderer::clear(0);
            ornamentFrame(0, 170);
            centeredText(27, "Change pace");
            centeredText(36, "(currently \"" + Game::paceName(game.pace) + "\")");
            int ex = 0, ey = 0;
            int storedY = renderer::pascalTextEx(36, 55, paceStr, 15, &ex, &ey);
            storedY = renderer::pascalTextEx(ex, ey, dynStr, 15, &ex, &ey);
            promptAt(36, storedY);
            renderer::present();
            std::string in = readMenuInput(204, storedY, "1234");
            if (renderer::quit || in.empty()) return;
            {
                int c = in[0] - '0';
                if (c <= 3) { game.pace = c - 1; return; }
                // 0x7ce0:0x25d7..2693 exact pace-help layout.
                renderer::clear(0);
                // setcolor(1); line(10,18)-(56,18) in cyan.
                renderer::fillRect(10, 18, 56 - 10 + 1, 1, 1);
                const char* paras[3] = {
                    "steady - You travel about 8 hours a day, taking frequent rests.  You take care not to get too tired.",
                    "strenuous - You travel about 12 hours a day, starting just after sunrise and stopping shortly before sunset.  You stop to rest only when necessary.  You finish each day feeling very tired.",
                    "grueling - You travel about 16 hours a day, starting before sunrise and continuing until dark.  You almost never stop to rest.  You do not get enough sleep at night.  You finish each day feeling absolutely exhausted, and your health suffers."
                };
                int ex2 = 0, ey2 = 0;
                // First two source strings carry a trailing '\' newline.
                int y = renderer::pascalTextEx(10, 10, otWrapText(paras[0], 300) + "\\",
                                       15, &ex2, &ey2);
                renderer::fillRect(10, y + 8, 80 - 10 + 1, 1, 1);
                y = renderer::pascalTextEx(10, y, otWrapText(paras[1], 300) + "\\",
                                   15, &ex2, &ey2);
                renderer::fillRect(10, y + 8, 68 - 10 + 1, 1, 1);
                renderer::pascalText(10, y, otWrapText(paras[2], 300), 15);
                renderer::present();
                waitSpacePrompt();
                if (renderer::quit) return;
                // 0x7ce0:0x26a1 loops back to the pace menu after option 4.
                continue;
            }
        }
    }

    void changeRations() {
        // Exact port of 0x7ce0:0x27cf.
        const std::string head =
            "The amount of food the people in\\your party eat each day can\\"
            "change.  These amounts are:\\\\  1. ";
        const std::string s1 = "filling - meals are large and\\generous.\\";
        const std::string s2 = "meager - meals are small, but\\adequate.\\";
        const std::string s3 = "bare bones - meals are very\\small; everyone stays hungry.\\";
        while (true) {
            renderer::clear(0);
            ornamentFrame(0, 182);
            centeredText(24, "Change food rations");
            centeredText(33, "(currently \"" + Game::rationName(game.rations) + "\")");
            int ex = 0, ey = 0;
            int storedY = renderer::pascalTextEx(36, 51, head, 15, &ex, &ey);
            int descX = ex;
            storedY = renderer::pascalTextEx(descX, ey, s1, 15, &ex, &ey);
            storedY = renderer::pascalTextEx(36, storedY, "  2. ", 15, &ex, &ey);
            storedY = renderer::pascalTextEx(descX, ey, s2, 15, &ex, &ey);
            storedY = renderer::pascalTextEx(36, storedY, "  3. ", 15, &ex, &ey);
            storedY = renderer::pascalTextEx(descX, ey, s3, 15, &ex, &ey);
            promptAt(36, storedY);
            renderer::present();
            std::string in = readMenuInput(204, storedY, "123");
            if (renderer::quit || in.empty()) return;
            game.rations = in[0] - '1';
            return;
        }
    }

    void restPrompt() {
        // 0x7ce0:0x2950: 1e64 popup(55,64,264,93) over the current travel
        // screen (without a full redraw, preserving the typed choice),
        // prompt at the saved text cursor, 1-digit 0-9 input, calendar update
        // redrawing the date strip, then 1ee3 restores the popup background.
        renderer::popupOpen(55, 64, 264, 93, 3);
        // 1e64 leaves the text cursor at (x1+13, y1+7) = (68,71).
        int ex = 0, ey = 0;
        renderer::pascalTextEx(68, 71, "How many days would you\\like to rest? ", 15, &ex, &ey);
        renderer::present();
        std::string in = readMenuInput(68 + 14 * 8, 71 + 9, "0123456789");
        if (renderer::quit) { renderer::popupClose(); return; }
        if (!in.empty()) {
            int days = in[0] - '0';
            for (int i = 0; i < days; ++i) {
                // 0x7ce0:0x29d3 / UARRIVAL.RestPrompt: Delay(700), AddDay(0),
                // clear date strip (0,9)-(319,19), redraw centered date.
                SDL_Delay(700);
                game.dailyUpdate(0);
                renderer::resetClip();
                renderer::fillRect(0, 9, SCR_W, 11, 0);
                centeredText(9, dateString());
                renderer::present();
            }
        }
        renderer::popupClose();
        renderer::present();
    }

    int dallesMenu() {
        // Exact port of 0x320:0x2ff5.
        const std::string sDalles =
            "The trail divides here.\\You may:\\\\\\  1. float down the Columbia River\\\\"
            "  2. take the Barlow Toll Road\\\\\\What is your choice? ";
        renderer::clear(0);
        ornamentFrame(20, 170);
        clearInner(20, 170);
        int ex = 0, ey = 0;
        renderer::pascalTextEx(26, 55, sDalles, 15, &ex, &ey);
        renderer::present();
        std::string in = readMenuInput(26 + 21 * 8, ey, "12");
        if (renderer::quit || in.empty()) return -1;
        return in[0] - '1';
    }

    bool barlowPrompt() {
        // 0x320:0x30e2: ornament frame, inner clear, exact Barlow question at
        // X=26,Y=78, inline Y/N input at the saved cursor.
        renderer::clear(0);
        ornamentFrame(20, 170);
        clearInner(20, 170);
        // 0x320:0x309f: cost = trunc(oxen * 0.5) * 0.5 + 5.0 dollars.
        int costCents = game.oxen * 50 + 500;
        std::string msg = "You must pay " + money(costCents) +
            " to travel the\\Barlow road.  Are you willing to do\\this?\\";
        int ex = 0, ey = 0;
        int finalY = renderer::pascalTextEx(26, 78, msg, 15, &ex, &ey);
        renderer::present();
        char ans = readYesNo(ex, ey);
        if (renderer::quit) return false;
        if (ans != 'Y') return false;
        if (game.cashCents < costCents) {
            renderer::pascalText(26, finalY, "You do not have enough cash.", 15);
            renderer::present();
            waitSpacePrompt();
            return false;
        }
        return true;
    }

    void showRaftDamage(const raft::Damage& d) {
        // 0x7ce0:0x30e7..0x31e9: wrap the main message to 240 px, append the
        // loss list ('\\'-separated), count newlines for the popup height.
        std::string wrapped = otWrapText(d.mainText, 240);
        std::string combined = wrapped + d.lossList;
        int lineCount = 0;
        for (char c : combined) if (c == '\\') ++lineCount;
        if (lineCount == 0) lineCount = 1;
        int y2 = 0x3d + 9 * lineCount;
        renderer::popupOpen(30, 50, 290, y2, 3);
        int ex = 0, ey = 57;
        renderer::pascalTextEx(43, 57, wrapped, 15, &ex, &ey);
        if (!d.lossList.empty()) renderer::pascalText(67, ey, d.lossList, 15);
        renderer::present();
        waitSpacePrompt();
        if (renderer::quit) { renderer::popupClose(); return; }
        renderer::popupClose();
        renderer::present();
        SDL_Delay(500);
        if (d.allDead) {
            renderer::popupOpen(62, 80, 258, 109, 3);
            renderer::pascalText(75, 87, "Everyone in the party\\has died.", 15);
            renderer::present();
            waitSpacePrompt();
            if (renderer::quit) { renderer::popupClose(); return; }
            renderer::popupClose();
            renderer::present();
            SDL_Delay(500);
        }
    }

    void applyRaftOps(const std::vector<raft::Op>& ops) {
        for (const auto& op : ops) {
            switch (op.type) {
                case raft::Op::FillRect:
                    renderer::fillRect(op.x1, op.y1, op.x2 - op.x1 + 1, op.y2 - op.y1 + 1, op.color);
                    break;
                case raft::Op::Line:
                    renderer::line(op.x1, op.y1, op.x2, op.y2, op.color);
                    break;
                case raft::Op::Sprite:
                    if (auto* img = assets.image("FLOAT"))
                        renderer::drawSpriteKey(img, op.sx, op.sy, op.sw, op.sh,
                                        op.dx, op.dy, op.keyColor);
                    break;
                case raft::Op::Delay:
                    SDL_Delay((Uint32)op.ms);
                    break;
                case raft::Op::Beep:
                    if (game.soundOn) sound.playTone(op.freq, op.ms);
                    break;
                case raft::Op::DamageOp:
                    showRaftDamage(op.damage);
                    break;
            }
        }
    }

    void showRaftInstructions() {
        auto restoreP16 = [&](int x1, int y1, int x2, int y2) {
            if (auto* img = assets.image("P16")) {
                int w = x2 - x1 + 1, h = y2 - y1 + 1;
                renderer::drawSprite(img, x1, y1, w, h, x1, y1, false);
            }
        };
        // 0x412e: save/clear (38,49)-(282,82), draw 3-line instructions, wait.
        renderer::fillRect(38, 49, 282 - 38 + 1, 82 - 49 + 1, 0);
        renderer::pascalText(44, 53,
            "Use the arrow keys to guide\\your raft through the rushing\\waters of the Columbia River.", 15);
        waitSpacePrompt();
        if (renderer::quit) return;
        restoreP16(38, 49, 282, 82);
        renderer::present();
        SDL_Delay(300);
        // Second overlay: clear (34,49)-(284,92), wrap 240 px at (40,53), wait.
        renderer::fillRect(34, 49, 284 - 34 + 1, 92 - 49 + 1, 0);
        std::string s2 = otWrapText(
            "After passing the third direction sign, land your raft at the trail to the Willamette Valley.", 240);
        renderer::pascalText(40, 53, s2, 15);
        waitSpacePrompt();
        if (renderer::quit) return;
        restoreP16(34, 49, 284, 92);
        renderer::present();
        SDL_Delay(600);
    }

    void handleDalles() {
        int c;
        while (true) {
            c = dallesMenu();
            if (renderer::quit || c < 0) return;
            if (c == 1) {
                int costCents = game.oxen * 50 + 500;
                if (barlowPrompt()) {
                    if (renderer::quit) return;
                    game.cashCents -= costCents;
                    game.chooseBranch(2);
                    return;
                }
                if (renderer::quit) return;
                // Decline / unaffordable Barlow re-prompts the Dalles menu.
                continue;
            }
            break;
        }
        {
            // 0x320:0x36c6..0x36fa: show P16.PCC, then play the raft game.
            renderer::clear(0);
            if (auto* p16 = assets.image("P16")) renderer::drawImage(p16, 0, 0);
            renderer::present();
            showRaftInstructions();
            if (renderer::quit) return;

            // Flush key presses left over from instructions.
            SDL_Event ev;
            while (SDL_PollEvent(&ev)) {
                if (ev.type == SDL_QUIT) { renderer::quit = true; return; }
                if (ev.type == SDL_WINDOWEVENT) renderer::handleWindowEvent(ev);
            }

            raft::Simulation sim;
            sim.start(game, [](int n) { return game.rngInt(n); }, []() { return game.rngReal(); });
            applyRaftOps(sim.takeOps());
            renderer::present();
            if (renderer::replayRaft) {
                auto captureRaftFrame = [&]() {
                    if (renderer::replayRaftCaptures.count(sim.frameNumber()))
                        renderer::replayFrames.emplace_back(renderer::fb, renderer::fb + SCR_W * SCR_H);
                };
                captureRaftFrame();
                while (!sim.finished() && !renderer::quit) {
                    auto kit = renderer::replayRaftKeys.find(sim.frameNumber());
                    if (kit != renderer::replayRaftKeys.end()) sim.queueKey(kit->second);
                    sim.frameStep();
                    auto ops = sim.takeOps();
                    if (!ops.empty()) {
                        applyRaftOps(ops);
                        renderer::present();
                    }
                    if (renderer::quit) break;
                    // An all-dead/destroyed outcome aborts the original raft
                    // loop before the next 0x3e82 frame-header capture.
                    if (!sim.allDead() && !game.gameOver) captureRaftFrame();
                }
            } else {
            auto pump = [&]() {
                SDL_Event e;
                while (SDL_PollEvent(&e)) {
                    if (e.type == SDL_QUIT) { renderer::quit = true; break; }
                    if (e.type == SDL_WINDOWEVENT) { renderer::handleWindowEvent(e); continue; }
                    if (e.type == SDL_KEYDOWN) {
                        int code = mapHuntingKey(e.key.keysym.sym);
                        if (code) sim.queueKey(code);
                    }
                }
            };
            uint64_t nextTick = SDL_GetTicks() + 55;
            while (!sim.finished() && !renderer::quit) {
                pump();
                if (renderer::quit) break;
                sim.frameStep();
                auto ops = sim.takeOps();
                if (!ops.empty()) {
                    applyRaftOps(ops);
                    renderer::present();
                }
                if (sim.finished() || renderer::quit) break;
                while (!renderer::quit && SDL_GetTicks() < nextTick) {
                    pump();
                    SDL_Delay(1);
                }
                nextTick += 55;
                if (SDL_GetTicks() > nextTick + 110)
                    nextTick = SDL_GetTicks() + 55;
            }
            }
            if (renderer::quit) return;
            if (renderer::replayRaft && renderer::replayRaftStopAtEnd) { renderer::quit = true; return; }
            if (sim.allDead() || game.gameOver) return;
            // 0x412e end: 1000 ms pause, clear, distance remaining=0 and
            // arrival flag set for landmark 17 (Willamette Valley).
            SDL_Delay(1000);
            renderer::clear(0);
            renderer::present();
            game.nextLandmark = 17;
            game.currentLandmark = 17;
            game.distanceRemaining = 0;
            game.arrivedAtLandmark = false;
            game.reachedOregon = true;
            game.won = game.aliveCount() > 0;
            game.branchChoice = -1;
        }
    }

    void handleVictory() {
        // 0x7ce0:0x39a opening popup: 1e64(36,65,284,115), congrats message,
        // SPACE wait, then 1ee3 restore.
        renderer::popupOpen(36, 65, 284, 115, 3);
        renderer::pascalText(49, 72,
            "Congratulations!  You have\\made it to Oregon!  Let's\\see how many points you have\\received.", 15);
        waitSpacePrompt();
        renderer::popupClose();
        if (renderer::quit) return;

        // Points breakdown screen (0x7ce0:0x3e4..0xb99).
        // Values are drawn unmultiplied first; non-banker occupations get
        // an explanation prompt, then the values/total are multiplied and
        // redrawn before the second SPACE prompt.
        int vals[8];
        {
            vals[0] = game.aliveCount() * (500 - 100 * game.healthIndex());
            vals[1] = 50;
            vals[2] = game.oxen * 4;
            vals[3] = game.spareParts() * 2;
            vals[4] = game.clothing * 2;
            vals[5] = game.bullets / 50;
            vals[6] = game.food / 25;
            vals[7] = (game.cashCents / 100) / 5;
        }
        int score = 0;
        for (int i = 0; i < 8; ++i) score += vals[i];
        auto fmt5 = [](int v) {
            char b[32];
            std::snprintf(b, sizeof(b), "%5d", v);
            return std::string(b);
        };
        const std::string title = "Points for arriving in Oregon";
        int half = (int)title.size() * 8 / 2;
        renderer::clear(0);
        int bx1 = 156 - half, bx2 = 164 + half;
        renderer::fillRect(bx1, 2, bx2 - bx1 + 1, 12, 15);
        renderer::text(160 - half, 4, title, 0, 15);
        int alive = game.aliveCount();
        std::vector<std::string> body;
        body.push_back(fmt5(alive) + (alive > 1 ? " people" : " person") +
                       " in " + game.healthName() + " health");
        body.push_back("    1 wagon");
        body.push_back(fmt5(game.oxen) + (game.oxen > 1 ? " oxen" : " ox"));
        body.push_back(fmt5(game.spareParts()) + " spare wagon part" +
                       (game.spareParts() == 1 ? "" : "s"));
        body.push_back(fmt5(game.clothing) + (game.clothing == 1 ? " set" : " sets") +
                       " of clothing");
        body.push_back(fmt5(game.bullets) + " bullet" + (game.bullets == 1 ? "" : "s"));
        body.push_back(fmt5(game.food) + " pound" + (game.food == 1 ? "" : "s") + " of food");
        body.push_back(std::string(6, ' ') + money(game.cashCents) + " cash");
        for (int i = 0; i < 8; ++i) {
            renderer::text(0, 36 + i * 9, body[i], 15, 0);
            renderer::text(260, 36 + i * 9, fmt5(vals[i]), 15, 0);
        }
        renderer::text(206, 117, "Total:", 15, 0);
        renderer::text(260, 117, fmt5(score), 15, 0);
        if (game.occupation != Occupation::Banker) {
            int mult = game.occupationMultiplier();
            const char* who = game.occupation == Occupation::Carpenter
                                  ? "carpenter" : "farmer";
            const char* how = mult == 2 ? "doubled" : "tripled";
            std::string phrase = std::string("For going as a ") + who +
                ", your points are " + how + ".";
            renderer::pascalText(30, 144, otWrapText(phrase, 260), 15, 0);
            waitSpacePrompt();
            if (renderer::quit) return;
            score = 0;
            for (int i = 0; i < 8; ++i) {
                vals[i] *= mult;
                score += vals[i];
            }
            // 0x7ce0:0xadc function 9 redraws right-hand values + total.
            renderer::fillRect(260, 30, SCR_W - 260, 116 - 30 + 1, 0);
            for (int i = 0; i < 8; ++i)
                renderer::text(260, 36 + i * 9, fmt5(vals[i]), 15, 0);
            renderer::text(260, 117, fmt5(score), 15, 0);
            renderer::present();
            waitSpacePrompt();
            if (renderer::quit) return;
        } else {
            waitSpacePrompt();
            if (renderer::quit) return;
        }
        // 0x7ce0:0xaef..0xb9e: find insertion rank (1-based) in the
        // current top-ten table.  Equal scores stay above the new entry.
        int rank = 0;
        for (int i = 1; i <= 10; ++i) {
            int existing = (i - 1 < (int)game.highScores.size())
                               ? (int)game.highScores[i - 1].score : 0;
            if (existing < score) { rank = i; break; }
        }
        if (rank > 0) {
            // Shift records down and insert the blank 0x7fff record.
            while ((int)game.highScores.size() < 10)
                game.highScores.push_back({"", 0x7fff});
            for (int j = 9; j > rank - 1; --j)
                game.highScores[j] = game.highScores[j - 1];
            game.highScores[rank - 1] = {"", 0x7fff};

            auto drawTopTen = [&]() {
                renderer::text(160 - 9 * 8, 10, "The Oregon Top Ten", 15, 0);
                renderer::pascalText(0, 31, "  Name            Points    Rating", 15, 0);
                int firstY = 58 - rank - 1;
                for (int i = 0; i < 10; ++i) {
                    int y = firstY + i * 9;
                    if (i < (int)game.highScores.size()) {
                        const auto& h = game.highScores[i];
                        if (!h.name.empty())
                            renderer::text(8, y, h.name, 15, 0);
                        int sc = (int)h.score;
                        if (sc >= 0 && sc < 0x7fff) {
                            char sb[32];
                            std::snprintf(sb, sizeof(sb), "%5d", sc);
                            std::string line = sb;
                            std::string rating = game.ratingForScore(sc);
                            if (!rating.empty()) line += "   " + rating;
                            renderer::text(144, y, line, 15, 0);
                        }
                    }
                }
            };

            renderer::clear(0);
            drawTopTen();
            renderer::pascalText(24, 160,
                "Congratulations!  Type your\\name as you would like to see\\it on the Oregon Top Ten list.",
                15, 0);
            int fieldY = rank * 8 + 48;
            std::string name;
            if (!readTextFieldAt(8, fieldY, 15, validNameChar, name)) return;
            if (blankName(name)) name = game.leaderName.empty() ? "Traveler" : game.leaderName;
            game.highScores[rank - 1].name = name.substr(0, 15);
            game.highScores[rank - 1].score = (uint16_t)score;
            persistHighScores();
            // Refresh list below the title and ask whether to change the name.
            renderer::fillRect(0, 20, SCR_W, 180, 0);
            drawTopTen();
            renderer::pascalText(32, 168, "Would you like to make any\\   changes? ", 15, 0);
            renderer::present();
            while (true) {
                std::string ans = readMenuInput(128, 177, "YESNOyesno", false, 3, 1);
                if (renderer::quit || ans.empty()) return;
                char c = ans[0];
                if (c == 'Y' || c == 'y') {
                    game.highScores[rank - 1] = {"", 0x7fff};
                    persistHighScores();
                    renderer::clear(0);
                    drawTopTen();
                    renderer::pascalText(24, 160,
                        "Congratulations!  Type your\\name as you would like to see\\it on the Oregon Top Ten list.",
                        15, 0);
                    if (!readTextFieldAt(8, fieldY, 15, validNameChar, name)) return;
                    if (blankName(name)) name = game.leaderName.empty() ? "Traveler" : game.leaderName;
                    game.highScores[rank - 1].name = name.substr(0, 15);
                    game.highScores[rank - 1].score = (uint16_t)score;
                    persistHighScores();
                    renderer::fillRect(0, 20, SCR_W, 180, 0);
                    drawTopTen();
                    renderer::pascalText(32, 168, "Would you like to make any\\   changes? ", 15, 0);
                    renderer::present();
                } else if (c == 'N' || c == 'n') {
                    return;
                }
            }
        } else {
            // 0x7ce0:0xb9e: show empty-rank table then the qualification
            // message at (24,160) wrapped to 270 px, followed by WaitSpace.
            renderer::clear(0);
            renderer::text(160 - 9 * 8, 10, "The Oregon Top Ten", 15, 0);
            renderer::pascalText(0, 31, "  Name            Points    Rating", 15, 0);
            int firstY = 58 - 1;
            for (int i = 0; i < 10 && i < (int)game.highScores.size(); ++i) {
                int y = firstY + i * 9;
                if (!game.highScores[i].name.empty())
                    renderer::text(8, y, game.highScores[i].name, 15, 0);
                int sc = (int)game.highScores[i].score;
                if (sc >= 0 && sc < 0x7fff) {
                    char sb[32];
                    std::snprintf(sb, sizeof(sb), "%5d", sc);
                    std::string line = sb;
                    std::string rating = game.ratingForScore(sc);
                    if (!rating.empty()) line += "   " + rating;
                    renderer::text(144, y, line, 15, 0);
                }
            }
            std::string msg = "You have accumulated " + std::to_string(score) +
                " points.  This is not enough to qualify for the Oregon Top Ten.";
            renderer::pascalText(24, 160, otWrapText(msg, 270), 15, 0);
            renderer::present();
            waitSpacePrompt();
        }
    }

    bool validEpitaphChar(char c) {
        unsigned char u = (unsigned char)c;
        if ((u >= '0' && u <= '9') || (u >= 'A' && u <= 'Z') ||
            (u >= 'a' && u <= 'z') || c == ' ' || c == ',' || c == '!' ||
            c == '?' || c == '$' || c == '@' || c == '#' || c == '%' ||
            c == '^' || c == '&' || c == '*' || c == '(' || c == ')' ||
            c == '"' || c == '\'' || c == '.' || c == '-') return true;
        return false;
    }

    void showTopTenVictory() {
        // 0x7ce0:0x0c63: display updated Top Ten, then loop on
        // "Would you like to make any changes? " with 1-10 rank editing.
        while (true) {
            renderer::clear(0);
            renderer::fillRect(0, 0, SCR_W, 1, 1);
            renderer::fillRect(0, 20, SCR_W, 1, 1);
            centeredText(7, "The Oregon Top Ten", 15);
            renderer::pascalText(0, 31, "  Name            Points    Rating\\\\", 15);
            const int startY = 48;
            for (int i = 0; i < 10 && i < (int)game.highScores.size(); ++i) {
                int y = startY + i * 9;
                renderer::text(8, y, game.highScores[i].name, 15);
                int sc = (int)game.highScores[i].score;
                std::string line;
                if (sc < 0x7fff) {
                    char scoreBuf[32];
                    snprintf(scoreBuf, sizeof(scoreBuf), "%5d", sc);
                    line = scoreBuf;
                }
                if (sc >= 0 && sc <= 0xbb7) line += "   Greenhorn";
                else if (sc >= 0xbb8 && sc <= 0x176f) line += "   Adventurer";
                else if (sc >= 0x1770 && sc <= 0x7530) line += "   Trail guide";
                renderer::text(144, y, line, 15);
            }
            int cex = 0, cey = 0;
            renderer::pascalTextEx(32, 157, "Would you like to make any\\   changes? ", 15, &cex, &cey);
            renderer::present();
            std::string ans;
            while (true) {
                ans = readMenuInput(cex, cey, "YESNOyesno", false, 3, 1);
                if (renderer::quit || ans.empty()) return;
                char c = ans[0];
                if (c == 'Y' || c == 'y') break;
                if (c == 'N' || c == 'n') return;
                renderer::fillRect(cex, cey, 33, 8, 0); renderer::present();
            }
            renderer::fillRect(0, 150, SCR_W, 50, 0);
            int qx = 0, qy = 0;
            renderer::pascalTextEx(32, 157, "Change which name? ", 15, &qx, &qy);
            renderer::present();
            std::string which = readMenuInput(qx, qy, "1234567890");
            if (renderer::quit || which.empty()) return;
            int rank = std::atoi(which.c_str());
            if (rank < 1 || rank > 10) continue;
            if (rank > (int)game.highScores.size()) continue;
            int lineY = startY + (rank - 1) * 9;
            std::string newName;
            if (!readTextFieldAt(8, lineY, 15, validNameChar, newName)) return;
            if (!newName.empty() && !blankName(newName)) game.highScores[rank - 1].name = newName;
        }
    }

    void handleDeath() {
        // 0x7ce0:0xf37 death / epitaph / tombstone flow.
        std::string name = game.party.empty() ? "Traveler" : game.party[0].name;
        savefmt::TombstoneRecord rec =
            savefmt::makeTombstoneRecord(game, name, "");
        int slot = game.currentLandmark < 8 ? 0 : 1;
        // Initial tombstone display with no epitaph, then 0xdb9 SPACE wait.
        renderTombstone(rec);
        renderer::present();
        waitSpacePromptDeath();
        if (renderer::quit) return;
        // Clear bottom strip (0,170)-(319,199) and ask about epitaph.
        renderer::fillRect(0, 170, SCR_W, 30, 0);
        int ex = 0, ey = 0;
        renderer::pascalTextEx(0, 175, "Would you like to write\\an epitaph? ", 15, &ex, &ey);
        renderer::present();
        char ans = readYesNo(ex, ey);
        if (!ans) return;
        if (ans == 'N') {
            tombRecords_[slot] = rec;
            savefmt::writeTombstoneRecords(tombRecords_, "TOMB.REC");
            syncTombstonesFromRecords();
            renderer::fillRect(0, 172, SCR_W, SCR_H - 172, 0);
            centeredText(172, "All of the people", 15);
            centeredText(181, "in your party have died.", 15);
            renderer::present();
            waitSpacePromptDeath();
            return;
        }
        std::string epi;
        while (true) {
            // 0x7ce0:0xfe3: clear bottom strip and ask for the epitaph text.
            renderer::fillRect(0, 170, SCR_W, 30, 0);
            int pex = 0, pey = 0;
            renderer::pascalTextEx(0, 173, "What would you like on the\\tombstone?\\", 15, &pex, &pey);
            renderer::present();
            std::string e;
            if (!readTextFieldAt(pex, pey, 39, validEpitaphChar, e)) return;
            epi = e;
            int nl = std::min<int>(10, (int)name.size());
            rec[3] = (uint8_t)nl;
            if (nl) std::memcpy(rec.data() + 4, name.data(), nl);
            int el = std::min<int>(40, (int)epi.size());
            rec[14] = (uint8_t)el;
            if (el) std::memcpy(rec.data() + 15, epi.data(), el);
            if (epi.empty()) break;
            renderTombstone(rec);
            renderer::fillRect(0, 170, SCR_W, 30, 0);
            int cex = 0, cey = 0;
            renderer::pascalTextEx(0, 175, "Would you like to make\\changes? ", 15, &cex, &cey);
            renderer::present();
            char ch = readYesNo(cex, cey);
            if (!ch) return;
            if (ch == 'N') break;
        }
        tombRecords_[slot] = rec;
        savefmt::writeTombstoneRecords(tombRecords_, "TOMB.REC");
        syncTombstonesFromRecords();
        renderer::fillRect(0, 172, SCR_W, SCR_H - 172, 0);
        centeredText(172, "All of the people", 15);
        centeredText(181, "in your party have died.", 15);
        renderer::present();
        waitSpacePromptDeath();
    }


#endif // OT_CORE_ONLY

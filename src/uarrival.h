#pragma once
#include <array>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#include "real48.h"

// Pure C++ reconstruction of the trading-post store and the related
// pricing/validation logic in other/src/UARRIVAL.PAS (0x07ce0) and
// other/src/USETUP.PAS (0x0d080).
namespace uarrival
{

  struct Inventory
  {
    int oxen = 0;
    int clothing = 0;
    int bullets = 0;
    int wheels = 0;
    int axles = 0;
    int tongues = 0;
    int food = 0;
  };

  enum Item
  {
    Oxen = 0,
    Clothing = 1,
    Ammunition = 2,
    Wheels = 3,
    Axles = 4,
    Tongues = 5,
    Food = 6
  };

  // ---------------------------------------------------------------------------
  // UARRIVAL.PAS: FortStore / ValidatePurchase (0x07ce0:0x19cf / 0x1d3c)
  // ---------------------------------------------------------------------------

  // BasePrices: array[0..6] of Real = (20.0, 10.0, 2.0, 10.0, 10.0, 10.0, 0.2)
  // and the per-landmark PriceMult case statement in FortStore.
  Real48 basePriceReal(int item); // dollars
  Real48 priceMultiplierReal(int landmark);
  Real48 priceReal(int item, int landmark); // dollars, BasePrices * PriceMult

  // Fort price multiplier by current landmark index: 1.00, 1.25, 1.50, 1.75,
  // 2.00, 2.25, 2.50 for landmarks 0..2, 3..4, 5..7, 8..10, 11..12, 13, 14..17.
  int multiplierPercent(int landmark);

  // Base prices from DS:0x6a2 in cents: $20/ox, $10/set, $2/box,
  // $10/wheel, $10/axle, $10/tongue, $0.20/lb.
  int basePriceCents(int item);
  int priceCents(int item, int landmark);

  // Price column text built by FortStore's Str(Prices[LoopI]:5:2) +
  // " per " + ItemNames[LoopI].
  std::string priceText(int item, int landmark);

  // S_HowMany + ItemNames[ItemIndex] + ItemSuffix[ItemIndex] + S_QSpace.
  std::string quantityPrompt(int item);

  // ValidatePurchase in FortStore.  Returns empty when the purchase is allowed,
  // otherwise the exact error text before UI wrapping:
  //   Amount * Prices[ItemIndex] > Money -> "You cannot afford that" +
  //                                         (quantityEntered ? " many" : "") + "."
  //   Supplies[0] + Amount > 20          -> "You may only take 20 oxen."
  //   Supplies[6] + Amount > 2000        -> "Your wagon may only carry 2000 pounds of food."
  //   Supplies[3..5] + Amount > 3        -> "Your wagon may only carry 3 wagon <parts>."
  // The checks are performed in that exact order.
  std::string validate(int item, int qty, const Inventory& inv, int cashCents, int landmark, bool quantityEntered);

  // Apply a validated purchase: ammo adds qty * 20; other items add qty; cash
  // decreases by qty * Prices[item].
  void applyPurchase(int item, int qty, Inventory& inv, int& cashCents, int landmark);

  // ---------------------------------------------------------------------------
  // UARRIVAL.PAS: TradeWithEmigrant (0x07ce0:0x11c3)
  // ---------------------------------------------------------------------------

  struct TradeResult
  {
    enum Status
    {
      NoWant,   // "No one wants to trade with you today."
      DontHave, // party lacks the requested amount
      Declined, // player answered anything other than 'Y'
      Traded    // trade applied to inventory
    };

    Status status = NoWant;
    int needItem = 0;         // RType: item the emigrant wants from the party
    int offerItem = 0;        // GType: item the emigrant gives to the party
    int want = 0;             // units requested
    int give = 0;             // units offered
    bool emigrantShe = false; // S_She when Random > 0.67, else S_He
    Inventory inventory;      // updated only when status == Traded
    int eventFlag = 0;        // updated only when status == Traded
    std::string eventItem;
  };

  // Models TradeWithEmigrant after the daily AddDay(0) call (which the caller
  // performs separately).  The callbacks supply RandomInt(n) -> 0..n-1 and
  // Random -> Real48 in [0,1); callback evaluation order/short-circuiting matches
  // the Pascal procedure.  eventItem is the DS:0x177e event item string used by
  // the broken-wagon special-case and event clearing.
  TradeResult tradeWithEmigrant(const Inventory& inv, int eventFlag, const std::string& eventItem, bool willingToTrade,
                                const std::function<int(int)>& randomInt, const std::function<Real48()>& randomReal);

  // ---------------------------------------------------------------------------
  // UARRIVAL.PAS: TalkToPeople (0x07ce0:0x17eb)
  // ---------------------------------------------------------------------------

  // DialogIndex = CurrentLandmark * 3 + TalkCounter; then TalkCounter is advanced
  // modulo 3.  Returns the 0-based DIALOGS.REC record index.
  struct DialogueSelection
  {
    int index = 0;
    int nextTalkCounter = 0;
  };
  DialogueSelection selectDialogue(int currentLandmark, int talkCounter);

  // ---------------------------------------------------------------------------
  // UARRIVAL.PAS: ArrivalInOregon (0x07ce0:0x039a)
  // ---------------------------------------------------------------------------

  struct ArrivalScore
  {
    // ScoreValues[0..7] after applying the occupation multiplier.
    std::array<int, 8> values {};
    int total = 0;
  };

  // Computes the eight score values from ArrivalInOregon:
  //   [0] partySize * (500 - Trunc(Health / 35.0) * 100)
  //   [1] 50
  //   [2] Trunc(Oxen + 0.5) * 4
  //   [3] (SpareWheel + SpareAxle + SpareTongue) * 2
  //   [4] ClothingCount * 2
  //   [5] Trunc(Bullets / 50.0)
  //   [6] Trunc(Food / 25.0)
  //   [7] Trunc(Money / 5.0)        (Money is in dollars)
  // occupation is the Pascal Occupation value: 1 banker, 2 carpenter, 3 farmer;
  // values are multiplied by occupation when occupation > 1.
  ArrivalScore arrivalScore(int partySize, const Real48& health, const Real48& oxen, int spareWheels, int spareAxles,
                            int spareTongues, int clothing, int bullets, int food, const Real48& moneyDollars,
                            int occupation);

  // Convenience overload using the C++ game's integer fields (cash in cents).
  ArrivalScore arrivalScore(int partySize, int healthIndex, int oxen, int spareParts, int clothing, int bullets,
                            int food, int cashCents, int occupationMultiplier);

  // Top-ten insertion scan: returns 1..10 for the first existing score strictly
  // less than totalScore, or 0 when the score does not qualify.
  int topTenRank(const std::array<int, 10>& existingScores, int totalScore);

  // Non-banker arrival explanation phrase.
  std::string occupationBonusPhrase(int occupation);

  // ---------------------------------------------------------------------------
  // UARRIVAL.PAS: HandleDeath (0x07ce0:0x0f37)
  // ---------------------------------------------------------------------------

  struct TombstoneInfo
  {
    int landmark = 0;   // Tomb.A := Lo(CurrentLandmark)
    int deathPlace = 0; // Tomb.B := DeathPlaceByte
    int deathDate = 0;  // Tomb.C := DeathDateByte
    std::string name;   // LeaderName
    std::string epitaph;
  };

  TombstoneInfo makeTombstoneInfo(int currentLandmark, int deathPlaceByte, int deathDateByte,
                                  const std::string& leaderName, const std::string& epitaph = {});
  // S_TombChars = '0-9A-Za-z ,!?$@#%^&*()"''.-'
  bool isValidEpitaphChar(char c);

  // ---------------------------------------------------------------------------
  // UARRIVAL.PAS: ChangePace / ChangeFoodRations / RestPrompt
  // ---------------------------------------------------------------------------

  // Choice 1..3 -> Pace 0..2; choice 4 means "show pace help"; anything else
  // (including empty input) returns -1.
  int paceForChoice(int choice);
  // Choice 1..3 -> Rations 0..2; otherwise -1.
  int rationForChoice(int choice);
  // RestPrompt accepts one digit; returns 0..9 or -1 for non-digits.
  int restDaysForDigit(char digit);

  // ---------------------------------------------------------------------------
  // USETUP.PAS (0x0d080): Matt's General Store pricing and checkout validation
  // ---------------------------------------------------------------------------

  namespace setup
  {

    // Pascal Occupation values: 1 banker, 2 carpenter, 3 farmer.
    int startingCashCents(int occupation);
    // Choice 1..5 -> StartingMonth 3..7 (March..July); choice 6 = advice, -1 invalid.
    int startingMonthForChoice(int choice);

    // Store costs from USETUP.PAS Cost arrays:
    // oxen $40 per yoke (2 oxen), food $0.20/lb, clothing $10/set,
    // ammunition $2/box (20 bullets), spare parts $10 each.
    int oxenCostCents(int yoke);
    int foodCostCents(int pounds);
    int clothingCostCents(int sets);
    int ammunitionCostCents(int boxes);
    int sparePartsCostCents(int wheels, int axles, int tongues);

    bool foodQuantityAllowed(int pounds);        // Pounds <= 2000
    bool sparePartQuantityAllowed(int quantity); // SpareCount <= 3

    struct Order
    {
      int oxenYoke = 0;
      int foodPounds = 0;
      int clothingSets = 0;
      int ammunitionBoxes = 0;
      int wheels = 0;
      int axles = 0;
      int tongues = 0;
    };

    int totalBillCents(const Order& order);
    int oxenCount(const Order& order);       // ParseChoice(yoke) * 2
    int ammunitionCount(const Order& order); // ParseChoice(boxes) * 20

    enum class CheckoutError
    {
      None,
      NeedOxen,    // (SpaceFlag and Costs[1] = 0.0) -> NeedOxenWarning
      TooExpensive // TotalBill > Money
    };

    // OpenStore checkout gate: pressing SPACE leaves only when oxen were bought
    // and TotalBill <= Money.
    CheckoutError validateCheckout(const Order& order, int cashCents);

  } // namespace setup

} // namespace uarrival

// ---------------------------------------------------------------------------
// UARRIVAL.HandleDalles raft simulation (original 0x7CE0:0x2A83..0x412E)
// ---------------------------------------------------------------------------

struct Game;

namespace raft
{

  struct FloatRect
  {
    int x = 0, y = 0, w = 0, h = 0;
  };

  // Tables from FLOAT.PCC / DS:0x522 and DS:0x592.
  bool mainRect(int index, FloatRect& out);     // 0..13 (0..9 raft/waves, 10..11 obstacles, 12..13 signs/trail)
  bool splashRect(int index, FloatRect& out);   // 0..4
  bool waveOffset(int index, int& ox, int& oy); // 0..9, DS:0x5ba/0x5ce

  struct Obj
  {
    int x = 0;          // left
    int yb = 0;         // bottom (larger y)
    int xr = 0;         // right
    int yt = 0;         // top (smaller y)
    int frame = 0;      // +8, Kind in the original
    uint8_t active = 0; // +10
  };

  struct Damage
  {
    int code = 0;
    std::string mainText;
    std::vector<std::string> lossLines;
    // Concatenated loss lines using the original '\\' line separator. The
    // original also uses the single byte "\\" for empty / destroyed lists.
    std::string lossList;
    bool allDead = false;
    bool destroyed = false;
  };

  // 0x10490:0x3244 resource label formatting (idx 0..6; "N label" without '\\').
  std::string resourceLossLine(int idx, int count);

  struct Op
  {
    enum Type
    {
      FillRect,
      Line,
      Sprite,
      Delay,
      DamageOp,
      Beep
    };
    Type type = FillRect;
    int x1 = 0, y1 = 0, x2 = 0, y2 = 0;
    int color = 0;
    int sx = 0, sy = 0, sw = 0, sh = 0;
    int dx = 0, dy = 0;
    int keyColor = -1;
    int ms = 0;
    int freq = 0;
    Damage damage;
  };

  // Faithful C++ port of HandleDalles (image module 0x7ce0:0x2a83..0x412e) and
  // its nested procedures: RectIntersect, DrawScene, MoveRaft, BuildDamage,
  // UpdateSpecials/UpdateSpecial, UpdateObstacles/CollisionGeometry/
  // RemoveObstacle, InitSimulation, HandleKey and FrameStep.
  class Simulation
  {
  public:
    using Rng = std::function<int(int)>;
    using RngReal = std::function<Real48()>;

    void start(Game& game, Rng rng, RngReal rngReal = {});
    void queueKey(int keyCode);
    void frameStep();

    bool finished() const
    {
      return m_done || m_allDead;
    }
    bool allDead() const
    {
      return m_allDead;
    }
    bool landed() const
    {
      return m_landed;
    }
    int frameNumber() const
    {
      return m_f4;
    }
    int lostCount() const
    {
      return m_lostCount;
    }
    int currentSteer() const
    {
      return m_curSteer;
    }
    int targetSteer() const
    {
      return m_targetSteer;
    }
    int steeringTimer() const
    {
      return m_f6;
    }
    const Obj& object(int index) const
    {
      return m_objs[index];
    }

    std::vector<Op> takeOps()
    {
      return std::move(m_ops);
    }
    // Test helper: apply a raft damage outcome with lost counter reset.
    Damage debugDamage(int code)
    {
      m_lostCount = 0;
      return buildDamage(code);
    }

  private:
    void emitFill(int x1, int y1, int x2, int y2, int color);
    void emitLine(int x1, int y1, int x2, int y2, int color);
    void emitSprite(const FloatRect& r, int dx, int dy, int keyColor = -1, bool expand = true);
    void drawScene();
    void moveRaft(int delta);
    bool rectsOverlap(const Obj& a, const Obj& b) const;
    void removeObstacle(int idx);
    void updateObstacles();
    void collision(int idx, int& outFront, int& outState) const;
    void updateSpecial(int idx);
    void updateSpecials();
    void handleKey(int key);
    Damage buildDamage(int code);
    void drownParty(const Real48& threshold);
    void loseOxen(const Real48& threshold);
    void loseSupplies(const Real48& threshold);
    void killAllParty();
    void removePartySlot(int idx);

    Game* m_game = nullptr;
    Rng m_rng;
    RngReal m_rngReal;
    std::vector<int> m_aliveOrder;
    std::vector<int> m_keyQueue;
    std::vector<Op> m_ops;
    std::vector<std::string> m_pendingLines;

    Obj m_objs[9];
    bool m_vga = true;
    int m_bgColor = 0x85;       // FillColor
    int m_lineColor = 0xc7;     // LineColor
    int m_rightBase = 0x64;     // P-0x66
    int m_midB = 0x59;          // P-0x68
    int m_midA = 0xbe;          // P-0x6a
    int m_leftBase = 0x5f;      // P-0x6c
    int m_curSteer = 0;         // Speed, P-0x6e
    int m_targetSteer = -1;     // Direction, P-0x70
    int m_f6 = -12;             // Timer, P-0xf6
    int m_f4 = 1;               // FrameCounter, P-0xf4
    bool m_fd = false;          // FlagFD (finished)
    bool m_fe = false;          // FlagFE (landing window at frame 2015)
    bool m_landingFlag = false; // Obstacles[8].Active (frame 2000)
    bool m_fb = false;          // FlagFB (raft bottom > 0x82)
    bool m_fc = false;          // FlagFC (raft top + 14 < 0x32)
    bool m_done = false;
    bool m_landed = false;
    bool m_allDead = false;
    int m_lostCount = 0; // DrownedCount, DS:0x177a
  };

  // Direct mapping of DS:0x3399 collision geometry (also parity-testable).
  bool collisionGeometry(const Obj& raftObj, const Obj& obst, int& outFront, int& outState);

} // namespace raft

namespace fortstore = uarrival;

// UI/front-end entry points implemented in uarrival.cpp
void openFortStore();
std::string tradeItemName(int item, int qty);
std::string tradeItemPhrase(int item, int qty);
bool doTrade();
void talkToPeople();
void changePace();
void changeRations();
void restPrompt();
int dallesMenu();
bool barlowPrompt();
void showRaftDamage(const raft::Damage& d);
void applyRaftOps(const std::vector<raft::Op>& ops);
void showRaftInstructions();
void handleDalles();
void handleVictory();
bool validEpitaphChar(char c);
void showTopTenVictory();
void handleDeath();

#pragma once
#include <string>

// Exact logic for the fort trading-post store at 0x7ce0:0x19cf / 0x1d3c.
namespace fortstore {

struct Inventory {
    int oxen = 0;
    int clothing = 0;
    int bullets = 0;
    int wheels = 0;
    int axles = 0;
    int tongues = 0;
    int food = 0;
};

enum Item {
    Oxen = 0,
    Clothing = 1,
    Ammunition = 2,
    Wheels = 3,
    Axles = 4,
    Tongues = 5,
    Food = 6
};

// Fort price multiplier by current landmark index (Real48 constants at
// 0x7ce0:0x1d55..0x1e0b): 1.00, 1.25, 1.50, 1.75, 2.00, 2.25, 2.50.
int multiplierPercent(int landmark);

// Base prices from DS:0x6a2 (dollars): $20/ox, $10/set, $2/box,
// $10/wheel, $10/axle, $10/tongue, $0.20/lb.
int basePriceCents(int item);
int priceCents(int item, int landmark);

// Price column text built by 0x7ce0:0x1f20..0x1f81: formatted 2-decimal
// amount right-justified to width 5, then " per <singular>".
std::string priceText(int item, int landmark);

// "How many <name><suffix>? " quantity prompt from 0x7ce0:0x2061..0x20ab.
std::string quantityPrompt(int item);

// Validation in 0x7ce0:0x19cf.  Returns empty when the purchase is allowed,
// otherwise the exact error text (before wrapping for food/parts messages).
// quantityEntered selects the " many" suffix on the affordability error.
std::string validate(int item, int qty, const Inventory& inv,
                     int cashCents, int landmark, bool quantityEntered);

// Apply a validated purchase: inventory updates and cash deduction.
void applyPurchase(int item, int qty, Inventory& inv, int& cashCents, int landmark);

} // namespace fortstore

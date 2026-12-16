#include "fort_store.h"
#include "text_layout.h"

namespace fortstore {

namespace {
const char* const kSingular[7] = {
    "ox", "set", "box", "wheel", "axle", "tongue", "pound"
};
const char* const kUnitSuffix[7] = {
    "en", "s", "es", "s", "s", "s", "s"
};
const char* const kWagonPartName[3] = {
    "wagon wheels", "wagon axles", "wagon tongues"
};
const int kBasePriceCents[7] = {
    2000, 1000, 200, 1000, 1000, 1000, 20
};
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
    if (item < 0 || item > 6) return 0;
    return kBasePriceCents[item];
}

int priceCents(int item, int landmark) {
    return basePriceCents(item) * multiplierPercent(landmark) / 100;
}

std::string priceText(int item, int landmark) {
    if (item < 0 || item > 6) return "";
    std::string amount = otFormatMoneyCents(priceCents(item, landmark), false);
    if (!amount.empty() && amount[0] == '$') amount.erase(0, 1);
    if (amount.size() < 5) amount = std::string(5 - amount.size(), ' ') + amount;
    return amount + " per " + kSingular[item];
}

std::string quantityPrompt(int item) {
    if (item < 0 || item > 6) return "";
    return std::string("How many ") + kSingular[item] + kUnitSuffix[item] + "? ";
}

std::string validate(int item, int qty, const Inventory& inv,
                     int cashCents, int landmark, bool quantityEntered) {
    if (item < 0 || item > 6) return "";
    long long cost = (long long)qty * priceCents(item, landmark);
    if (cost > cashCents) {
        return std::string("You cannot afford that") +
               (quantityEntered ? " many" : "") + ".";
    }
    if (item == Oxen && inv.oxen + qty > 20) {
        return "You may only take 20 oxen.";
    }
    if (item == Food && inv.food + qty > 2000) {
        return "Your wagon may only carry 2000 pounds of food.";
    }
    if (item >= Wheels && item <= Tongues) {
        int stock = 0;
        if (item == Wheels) stock = inv.wheels;
        else if (item == Axles) stock = inv.axles;
        else stock = inv.tongues;
        if (stock + qty > 3) {
            return std::string("Your wagon may only carry 3 ") +
                   kWagonPartName[item - Wheels] + ".";
        }
    }
    return "";
}

void applyPurchase(int item, int qty, Inventory& inv, int& cashCents, int landmark) {
    if (item < 0 || item > 6) return;
    switch (item) {
        case Oxen: inv.oxen += qty; break;
        case Clothing: inv.clothing += qty; break;
        case Ammunition: inv.bullets += qty * 20; break;
        case Wheels: inv.wheels += qty; break;
        case Axles: inv.axles += qty; break;
        case Tongues: inv.tongues += qty; break;
        case Food: inv.food += qty; break;
    }
    cashCents -= qty * priceCents(item, landmark);
}

} // namespace fortstore

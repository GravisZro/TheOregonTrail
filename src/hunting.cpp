#include "hunting.h"
#include "game_data.h"
#include <algorithm>

namespace hunting {
Rect animal_bounds(const Animal& a) { return Rect{(int16_t)a.x, (int16_t)a.y, (int16_t)a.w, (int16_t)a.h}; }
bool animal_hit(const Animal& a, int aimX, int aimY) {
    return a.alive && aimX >= a.x - 2 && aimX <= a.x + a.w + 2 && aimY >= a.y - 2 && aimY <= a.y + a.h + 2;
}
int animal_velocity_index(int type) { return std::max(0, std::min(3, type)); }
void apply_velocity(int index, int& vx, int& vy) {
    index = std::max(0, std::min(3, index));
    vx = kAnimalVelocities[index].a;
    vy = kAnimalVelocities[index].b;
}
std::string instructions_text() {
    return "Hunting Instructions\nEnter Key: start or stop walking\nSpace Bar: point/fire the rifle\nArrow keys: aim";
}
void spawn_animals(std::vector<Animal>& animals, Game& game, int count) {
    animals.clear();
    static const int meats[4] = {40, 90, 180, 400};
    for (int i = 0; i < count; ++i) {
        Animal a;
        a.x = game.rngRange(20, 260);
        a.y = game.rngRange(55, 120);
        a.type = game.rngInt(4);
        apply_velocity(animal_velocity_index(a.type), a.vx, a.vy);
        if (a.vx == 0) a.vx = (game.rngInt(2) ? 1 : -1);
        a.vx = a.vx > 0 ? 1 : -1;
        a.meat = meats[a.type];
        animals.push_back(a);
    }
}
void update_animals(std::vector<Animal>& animals, int width, int minY, int maxY) {
    for (auto& a : animals) {
        if (!a.alive) continue;
        a.x += a.vx;
        a.y += a.vy / 2;
        if (a.x < 10) { a.x = 10; a.vx = 1; }
        if (a.x > width - 20) { a.x = width - 20; a.vx = -1; }
        if (a.y < minY) a.y = minY;
        if (a.y > maxY) a.y = maxY;
    }
}
bool shoot(std::vector<Animal>& animals, Game& game, int aimX, int aimY, int& meatOut) {
    if (game.bullets <= 0) return false;
    --game.bullets;
    for (auto& a : animals) {
        if (animal_hit(a, aimX, aimY)) {
            meatOut += a.meat;
            a.x = game.rngRange(20, 280);
            a.y = game.rngRange(55, 120);
            return true;
        }
    }
    return false;
}
std::string meat_result(Game& game, int meatLbs) { return game.addFoodFromHunt(meatLbs); }
}

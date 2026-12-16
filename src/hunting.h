#pragma once
#include <string>
#include <vector>
#include "game.h"

// C++ equivalents of the original hunting module (image base 0x6060).
namespace hunting {
struct Animal {
    int x = 0, y = 0, w = 14, h = 8;
    int vx = 1, vy = 0;
    int type = 0;
    int meat = 40;
    bool alive = true;
};

Rect animal_bounds(const Animal& a);
bool animal_hit(const Animal& a, int aimX, int aimY);
int animal_velocity_index(int type);
void apply_velocity(int index, int& vx, int& vy);
std::string instructions_text();
void spawn_animals(std::vector<Animal>& animals, Game& game, int count);
void update_animals(std::vector<Animal>& animals, int width, int minY, int maxY);
bool shoot(std::vector<Animal>& animals, Game& game, int aimX, int aimY, int& meatOut);
std::string meat_result(Game& game, int meatLbs);
}

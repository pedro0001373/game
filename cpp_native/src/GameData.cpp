#include "GameTypes.h"

namespace siege {

const HeroTemplate& HeroData(HeroId id) {
  static const std::array<HeroTemplate, 3> heroes = {{
      {HeroId::Samurai, "Crimson Samurai", "Moon Slash",
       RGB(184, 58, 70), RGB(214, 183, 116), 126.0f, 110.0f, 43.0f, 214.0f, 22.0f, 39.0f, 76.0f, 0.28f, 0.82f, 4.8f, 0.09f},
      {HeroId::Shinobi, "Azure Shinobi", "Shadow Drift",
       RGB(42, 111, 162), RGB(131, 214, 255), 92.0f, 132.0f, 48.0f, 282.0f, 17.0f, 31.0f, 64.0f, 0.21f, 0.62f, 3.6f, 0.14f},
      {HeroId::Shrine, "Sun Shrine Maiden", "Healing Prayer",
       RGB(201, 93, 93), RGB(123, 240, 210), 110.0f, 126.0f, 46.0f, 208.0f, 19.0f, 33.0f, 84.0f, 0.32f, 0.84f, 6.2f, 0.07f},
  }};
  return heroes[static_cast<int>(id)];
}

const EnemyTemplate& EnemyData(EnemyKind kind) {
  static const std::array<EnemyTemplate, 5> enemies = {{
      {EnemyKind::Raider, RGB(134, 190, 111), RGB(72, 103, 61), 17.0f, 46.0f, 92.0f, 10.0f, 44.0f, 1.05f, 0.30f, 24.0f, 110, false, 0.0f},
      {EnemyKind::Shade, RGB(95, 197, 237), RGB(37, 90, 122), 14.0f, 32.0f, 142.0f, 8.0f, 34.0f, 0.82f, 0.22f, 28.0f, 140, false, 0.0f},
      {EnemyKind::Archer, RGB(180, 130, 218), RGB(107, 67, 141), 16.0f, 36.0f, 74.0f, 9.0f, 210.0f, 1.25f, 0.45f, 34.0f, 170, true, 360.0f},
      {EnemyKind::Brute, RGB(206, 138, 76), RGB(123, 75, 41), 23.0f, 98.0f, 66.0f, 18.0f, 52.0f, 1.60f, 0.48f, 46.0f, 260, false, 0.0f},
      {EnemyKind::Boss, RGB(216, 77, 127), RGB(127, 38, 67), 28.0f, 440.0f, 116.0f, 22.0f, 60.0f, 1.25f, 0.38f, 180.0f, 1000, true, 420.0f},
  }};
  return enemies[static_cast<int>(kind)];
}

const std::array<StageDefinition, 3> kStages = {{
    {"Temple Gate", "Bandits test the first wall with light skirmishers.",
     RGB(29, 23, 44), RGB(16, 13, 26), 12, 5, 1.25f},
    {"Crimson Courtyard", "Archers and brutes force tighter spacing and cleaner stamina use.",
     RGB(47, 24, 32), RGB(20, 13, 19), 16, 6, 1.05f},
    {"Storm Keep", "Elite pressure builds before the warlord steps in.",
     RGB(25, 33, 54), RGB(14, 18, 27), 20, 7, 0.92f},
}};

}

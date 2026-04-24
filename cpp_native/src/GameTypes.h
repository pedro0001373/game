#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <windows.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <random>
#include <string>

namespace siege {

constexpr int kWindowWidth = 960;
constexpr int kWindowHeight = 600;
constexpr float kPi = 3.1415926535f;

constexpr int kTileSize = 24;
constexpr int kMapCols = 96;
constexpr int kMapRows = 36;
constexpr int kWorldPixelWidth = kTileSize * kMapCols;
constexpr int kWorldPixelHeight = kTileSize * kMapRows;

constexpr float kGravity = 1800.0f;
constexpr float kTerminalVelocity = 900.0f;
constexpr float kJumpSpeed = 560.0f;

struct Vec2 {
  float x = 0.0f;
  float y = 0.0f;
};

inline Vec2 operator+(const Vec2& a, const Vec2& b) { return {a.x + b.x, a.y + b.y}; }
inline Vec2 operator-(const Vec2& a, const Vec2& b) { return {a.x - b.x, a.y - b.y}; }
inline Vec2 operator*(const Vec2& a, float scalar) { return {a.x * scalar, a.y * scalar}; }
inline Vec2 operator/(const Vec2& a, float scalar) { return {a.x / scalar, a.y / scalar}; }

inline float Dot(const Vec2& a, const Vec2& b) { return a.x * b.x + a.y * b.y; }
inline float LengthSq(const Vec2& v) { return Dot(v, v); }
inline float Length(const Vec2& v) { return std::sqrt(LengthSq(v)); }

inline Vec2 Normalize(const Vec2& v) {
  const float len = Length(v);
  if (len <= 0.0001f) {
    return {1.0f, 0.0f};
  }
  return v / len;
}

inline float Clamp(float value, float lo, float hi) {
  return std::max(lo, std::min(hi, value));
}

inline float Lerp(float a, float b, float t) {
  return a + (b - a) * t;
}

inline float Distance(const Vec2& a, const Vec2& b) {
  return Length(a - b);
}

enum class GameMode {
  Menu,
  Playing,
  LevelUp,
  GameOver,
  Victory
};

enum class HeroId {
  Samurai = 0,
  Shinobi = 1,
  Shrine = 2
};

enum class EnemyKind {
  Raider,
  Shade,
  Archer,
  Brute,
  Boss
};

enum class AttackKind {
  None,
  Light,
  Heavy,
  Ability
};

enum class PickupKind {
  Health,
  Stamina,
  Ember
};

enum class UpgradeKind {
  Vitality,
  Precision,
  Flow,
  Resolve,
  Arcana,
  Guardian
};

enum class TileKind : unsigned char {
  Empty = 0,
  Solid = 1,
  Platform = 2
};

struct Tile {
  TileKind kind = TileKind::Empty;
  unsigned char variant = 0;
};

struct World {
  std::array<Tile, kMapCols * kMapRows> tiles = {};
  int spawnCol = 4;
  int spawnRow = 4;
  int bossCol = kMapCols - 8;
  int bossRow = 4;

  Tile& At(int c, int r) { return tiles[r * kMapCols + c]; }
  const Tile& At(int c, int r) const { return tiles[r * kMapCols + c]; }

  bool Inside(int c, int r) const {
    return c >= 0 && c < kMapCols && r >= 0 && r < kMapRows;
  }

  bool IsSolidAt(int c, int r) const {
    if (!Inside(c, r)) return true;
    return At(c, r).kind == TileKind::Solid;
  }

  bool IsPlatformAt(int c, int r) const {
    if (!Inside(c, r)) return false;
    return At(c, r).kind == TileKind::Platform;
  }
};

struct HeroTemplate {
  HeroId id = HeroId::Samurai;
  const char* name = "";
  const char* abilityName = "";
  COLORREF primary = RGB(255, 255, 255);
  COLORREF accent = RGB(255, 255, 255);
  float maxHp = 100.0f;
  float maxStamina = 100.0f;
  float staminaRegen = 40.0f;
  float moveSpeed = 210.0f;
  float attackDamage = 18.0f;
  float heavyDamage = 32.0f;
  float attackRange = 72.0f;
  float attackCooldown = 0.28f;
  float heavyCooldown = 0.76f;
  float abilityCooldown = 4.8f;
  float critChance = 0.08f;
};

struct EnemyTemplate {
  EnemyKind kind = EnemyKind::Raider;
  COLORREF fill = RGB(255, 255, 255);
  COLORREF outline = RGB(40, 40, 40);
  float radius = 18.0f;
  float hp = 44.0f;
  float speed = 90.0f;
  float damage = 10.0f;
  float attackRange = 46.0f;
  float cooldown = 1.0f;
  float windup = 0.35f;
  float xp = 20.0f;
  int score = 100;
  bool ranged = false;
  float projectileSpeed = 300.0f;
};

struct StageDefinition {
  const char* name = "";
  const char* subtitle = "";
  COLORREF backgroundTop = RGB(0, 0, 0);
  COLORREF backgroundBottom = RGB(0, 0, 0);
  int spawnBudget = 0;
  int maxAlive = 0;
  float spawnInterval = 1.0f;
};

struct Player {
  Vec2 pos = {0, 0};
  Vec2 facing = {1.0f, 0.0f};
  Vec2 dashDir = {1.0f, 0.0f};
  float velocityX = 0.0f;
  float velocityY = 0.0f;
  float width = 24.0f;
  float height = 40.0f;
  float radius = 18.0f;
  bool grounded = false;
  float coyoteTimer = 0.0f;
  float jumpBuffer = 0.0f;
  float dropThroughTimer = 0.0f;
  float hp = 100.0f;
  float maxHp = 100.0f;
  float stamina = 100.0f;
  float maxStamina = 100.0f;
  float staminaRegen = 40.0f;
  float staminaDelay = 0.0f;
  float moveSpeed = 210.0f;
  float attackDamage = 18.0f;
  float heavyDamage = 32.0f;
  float attackRange = 72.0f;
  float attackCooldown = 0.28f;
  float heavyCooldown = 0.76f;
  float abilityCooldown = 4.8f;
  float attackCooldownLeft = 0.0f;
  float heavyCooldownLeft = 0.0f;
  float abilityCooldownLeft = 0.0f;
  float dashCooldownLeft = 0.0f;
  float dashTimer = 0.0f;
  float parryTimer = 0.0f;
  float parryWindow = 0.22f;
  float invulnTimer = 0.0f;
  float hitFlash = 0.0f;
  float attackTimer = 0.0f;
  float attackDuration = 0.0f;
  bool attackDamageApplied = false;
  AttackKind attackKind = AttackKind::None;
  HeroId hero = HeroId::Samurai;
  int level = 1;
  float xp = 0.0f;
  float xpToNext = 60.0f;
  int pendingLevels = 0;
  float critChance = 0.08f;
  float abilityPower = 1.0f;
  float pickupBonus = 1.0f;
  int ember = 0;
};

struct Enemy {
  EnemyKind kind = EnemyKind::Raider;
  Vec2 pos = {};
  float velocityX = 0.0f;
  float velocityY = 0.0f;
  float width = 32.0f;
  float height = 40.0f;
  float radius = 16.0f;
  bool grounded = false;
  bool canFly = false;
  float hp = 44.0f;
  float maxHp = 44.0f;
  float speed = 90.0f;
  float damage = 10.0f;
  float attackRange = 46.0f;
  float cooldown = 1.0f;
  float cooldownLeft = 0.2f;
  float windup = 0.30f;
  float attackTimer = 0.0f;
  bool attackResolved = false;
  bool ranged = false;
  float projectileSpeed = 0.0f;
  float hitFlash = 0.0f;
  float stunTimer = 0.0f;
  float specialTimer = 2.0f;
  int phase = 0;
  float xpReward = 20.0f;
  int scoreValue = 100;
  bool dead = false;
  int facing = 1;
  float patrolTimer = 0.0f;
  float jumpCooldown = 0.0f;
};

struct Projectile {
  Vec2 pos = {};
  Vec2 vel = {};
  float radius = 6.0f;
  float damage = 8.0f;
  float life = 2.0f;
  bool fromPlayer = false;
  bool parryable = false;
  COLORREF color = RGB(255, 255, 255);
};

struct Pickup {
  PickupKind kind = PickupKind::Health;
  Vec2 pos = {};
  float velocityY = 0.0f;
  float radius = 12.0f;
  float bob = 0.0f;
  float life = 10.0f;
  bool grounded = false;
};

struct Particle {
  Vec2 pos = {};
  Vec2 vel = {};
  float life = 0.0f;
  float maxLife = 1.0f;
  float size = 3.0f;
  COLORREF color = RGB(255, 255, 255);
};

struct UpgradeCard {
  UpgradeKind kind = UpgradeKind::Vitality;
  std::string title;
  std::string body;
  COLORREF accent = RGB(255, 255, 255);
};

const HeroTemplate& HeroData(HeroId id);
const EnemyTemplate& EnemyData(EnemyKind kind);
extern const std::array<StageDefinition, 3> kStages;

class Random {
 public:
  Random() : engine_(std::random_device{}()) {}

  float Range(float lo, float hi) {
    std::uniform_real_distribution<float> dist(lo, hi);
    return dist(engine_);
  }

  int RangeInt(int lo, int hiInclusive) {
    if (hiInclusive < lo) hiInclusive = lo;
    std::uniform_int_distribution<int> dist(lo, hiInclusive);
    return dist(engine_);
  }

  bool Chance(float probability) {
    return Range(0.0f, 1.0f) < probability;
  }

 private:
  std::mt19937 engine_;
};

}

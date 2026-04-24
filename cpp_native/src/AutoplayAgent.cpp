#include "AutoplayAgent.h"
#include "GameApp.h"

#include <cmath>

namespace siege {

void AutoplayAgent::Toggle() {
  active_ = !active_;
  decisionTimer_ = 0.0f;
  stuckTimer_ = 0.0f;
  parryCooldown_ = 0.0f;
  dropTimer_ = 0.0f;
}

int AutoplayAgent::RndInt(int lo, int hi) {
  seed_ ^= seed_ << 13;
  seed_ ^= seed_ >> 17;
  seed_ ^= seed_ << 5;
  if (hi < lo) hi = lo;
  return lo + static_cast<int>(seed_ % static_cast<unsigned int>(hi - lo + 1));
}

void AutoplayAgent::Step(GameApp& app, float dt) {
  app.keys_.fill(false);
  app.pressedKeys_.fill(false);
  app.mouseClicked_ = false;

  decisionTimer_ += dt;
  parryCooldown_ = std::max(0.0f, parryCooldown_ - dt);
  dropTimer_ = std::max(0.0f, dropTimer_ - dt);

  if (app.mode_ == GameMode::Menu) {
    if (decisionTimer_ > 0.6f) {
      app.pressedKeys_[VK_RETURN] = true;
      decisionTimer_ = 0.0f;
    }
    return;
  }
  if (app.mode_ == GameMode::LevelUp) {
    if (decisionTimer_ > 0.5f) {
      const int pick = '1' + RndInt(0, 2);
      app.pressedKeys_[pick] = true;
      decisionTimer_ = 0.0f;
    }
    return;
  }
  if (app.mode_ == GameMode::GameOver || app.mode_ == GameMode::Victory) {
    if (decisionTimer_ > 1.2f) {
      app.pressedKeys_[VK_RETURN] = true;
      decisionTimer_ = 0.0f;
    }
    return;
  }
  if (app.mode_ != GameMode::Playing) return;

  const Player& pl = app.player_;

  const Enemy* nearest = nullptr;
  float nearestDist = 1e9f;
  for (const Enemy& e : app.enemies_) {
    if (e.dead) continue;
    const float d = Distance(e.pos, pl.pos);
    if (d < nearestDist) { nearest = &e; nearestDist = d; }
  }

  const Pickup* pickup = nullptr;
  float pickupDist = 1e9f;
  for (const Pickup& p : app.pickups_) {
    const float d = Distance(p.pos, pl.pos);
    if (d < pickupDist) { pickup = &p; pickupDist = d; }
  }

  Vec2 target = {};
  bool hasTarget = false;
  bool targetIsEnemy = false;
  if (pickup && pickupDist < 300.0f && (!nearest || pickupDist < nearestDist * 0.7f)) {
    target = pickup->pos;
    hasTarget = true;
  } else if (nearest) {
    target = nearest->pos;
    hasTarget = true;
    targetIsEnemy = true;
  }

  if (!hasTarget) {
    app.keys_['D'] = true;
    return;
  }

  const float dx = target.x - pl.pos.x;
  const float dy = target.y - pl.pos.y;
  const float absDx = std::fabs(dx);
  const float absDy = std::fabs(dy);

  if (dx > 6.0f) app.keys_['D'] = true;
  else if (dx < -6.0f) app.keys_['A'] = true;

  if (dy < -40.0f && pl.grounded) {
    app.pressedKeys_[VK_SPACE] = true;
  }

  if (dy > 36.0f && pl.grounded && dropTimer_ <= 0.0f) {
    app.pressedKeys_['S'] = true;
    dropTimer_ = 1.5f;
  }

  if (targetIsEnemy && absDx < 80.0f && absDy < 50.0f) {
    if (pl.heavyCooldownLeft <= 0.0f && pl.stamina > 24.0f && RndInt(0, 3) == 0) {
      app.pressedKeys_['K'] = true;
    } else {
      app.pressedKeys_['J'] = true;
    }
  }

  if (targetIsEnemy && pl.abilityCooldownLeft <= 0.0f && pl.stamina > 20.0f && absDx < 140.0f && absDy < 60.0f) {
    app.pressedKeys_['L'] = true;
  }

  if (targetIsEnemy && pl.stamina > pl.maxStamina * 0.6f && pl.dashCooldownLeft <= 0.0f &&
      absDx > 150.0f && absDx < 380.0f && absDy < 80.0f) {
    app.pressedKeys_[VK_SHIFT] = true;
  }

  if (parryCooldown_ <= 0.0f) {
    for (const Enemy& e : app.enemies_) {
      if (e.dead) continue;
      if (e.attackTimer <= 0.0f) continue;
      if (e.attackTimer < e.windup * 0.45f) continue;
      if (Distance(e.pos, pl.pos) < 110.0f) {
        app.pressedKeys_['F'] = true;
        parryCooldown_ = 0.6f;
        break;
      }
    }
  }

  if (absDx > 30.0f && std::fabs(pl.velocityX) < 20.0f) {
    stuckTimer_ += dt;
    if (stuckTimer_ > 0.5f && pl.grounded) {
      app.pressedKeys_[VK_SPACE] = true;
      stuckTimer_ = 0.0f;
    }
  } else {
    stuckTimer_ = 0.0f;
  }
}

}

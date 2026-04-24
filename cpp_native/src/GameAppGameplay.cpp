#include "GameApp.h"

#include <cmath>

namespace siege {

void GameApp::GenerateDungeon() {
  for (int r = 0; r < kMapRows; ++r) {
    for (int c = 0; c < kMapCols; ++c) {
      Tile& t = world_.At(c, r);
      t.kind = TileKind::Solid;
      t.variant = static_cast<unsigned char>((c * 7 + r * 11) % 4);
    }
  }

  struct Room { int c0, r0, c1, r1; };
  std::vector<Room> rooms;
  const int roomCount = random_.RangeInt(5, 7);
  const int sliceWidth = kMapCols / roomCount;
  int lastCx = 0;
  int lastCy = 0;
  for (int i = 0; i < roomCount; ++i) {
    const int baseC = i * sliceWidth + 2;
    const int maxC = (i + 1) * sliceWidth - 2;
    const int w = random_.RangeInt(8, std::max(9, std::min(14, maxC - baseC - 1)));
    const int h = random_.RangeInt(5, 7);
    const int c0 = baseC;
    const int c1 = std::min(c0 + w, maxC);
    const int r0 = random_.RangeInt(6, kMapRows - 8);
    const int r1 = r0 + h;
    CarveRoom(c0, r0, c1, r1);
    rooms.push_back({c0, r0, c1, r1});

    const int cx = (c0 + c1) / 2;
    const int cy = (r0 + r1) / 2;
    if (i > 0) {
      CarveCorridor(lastCx, lastCy, cx, cy);
    }
    lastCx = cx;
    lastCy = cy;
  }

  AddPlatforms();
  SealBorders();

  if (!rooms.empty()) {
    world_.spawnCol = (rooms.front().c0 + rooms.front().c1) / 2;
    world_.spawnRow = rooms.front().r1 - 1;
    world_.bossCol = (rooms.back().c0 + rooms.back().c1) / 2;
    world_.bossRow = rooms.back().r1 - 1;
  }
}

void GameApp::CarveRoom(int c0, int r0, int c1, int r1) {
  if (c0 > c1) std::swap(c0, c1);
  if (r0 > r1) std::swap(r0, r1);
  c0 = std::max(1, c0);
  r0 = std::max(1, r0);
  c1 = std::min(kMapCols - 2, c1);
  r1 = std::min(kMapRows - 2, r1);
  for (int r = r0; r <= r1; ++r) {
    for (int c = c0; c <= c1; ++c) {
      world_.At(c, r).kind = TileKind::Empty;
    }
  }
}

void GameApp::CarveCorridor(int c0, int r0, int c1, int r1) {
  const int horizontalFirst = random_.Chance(0.5f);
  auto carveBox = [&](int a, int b, int yv, int width) {
    const int lo = std::min(a, b);
    const int hi = std::max(a, b);
    for (int x = lo; x <= hi; ++x) {
      for (int dy = -width / 2; dy <= width / 2; ++dy) {
        if (world_.Inside(x, yv + dy)) world_.At(x, yv + dy).kind = TileKind::Empty;
      }
    }
  };
  auto carveVBox = [&](int xv, int a, int b, int width) {
    const int lo = std::min(a, b);
    const int hi = std::max(a, b);
    for (int y = lo; y <= hi; ++y) {
      for (int dx = -width / 2; dx <= width / 2; ++dx) {
        if (world_.Inside(xv + dx, y)) world_.At(xv + dx, y).kind = TileKind::Empty;
      }
    }
  };

  const int width = 3;
  if (horizontalFirst) {
    carveBox(c0, c1, r0, width);
    carveVBox(c1, r0, r1, width);
  } else {
    carveVBox(c0, r0, r1, width);
    carveBox(c0, c1, r1, width);
  }
}

void GameApp::AddPlatforms() {
  for (int r = 6; r < kMapRows - 3; ++r) {
    for (int c = 2; c < kMapCols - 2; ++c) {
      if (world_.At(c, r).kind != TileKind::Empty) continue;
      if (!world_.IsSolidAt(c, r + 1)) continue;
      if (!world_.IsSolidAt(c - 1, r) || !world_.IsSolidAt(c + 1, r)) continue;
      if (world_.IsPlatformAt(c - 1, r) || world_.IsPlatformAt(c - 2, r)) continue;
      if (random_.Chance(0.04f)) {
        const int len = random_.RangeInt(3, 6);
        const int rise = random_.RangeInt(3, 4);
        const int plr = r - rise;
        for (int k = 0; k < len; ++k) {
          const int cc = c + k;
          if (!world_.Inside(cc, plr)) break;
          if (world_.At(cc, plr).kind != TileKind::Empty) break;
          world_.At(cc, plr).kind = TileKind::Platform;
        }
      }
    }
  }
}

void GameApp::SealBorders() {
  for (int c = 0; c < kMapCols; ++c) {
    world_.At(c, 0).kind = TileKind::Solid;
    world_.At(c, kMapRows - 1).kind = TileKind::Solid;
  }
  for (int r = 0; r < kMapRows; ++r) {
    world_.At(0, r).kind = TileKind::Solid;
    world_.At(kMapCols - 1, r).kind = TileKind::Solid;
  }
}

bool GameApp::IsInsideWall(float px, float py, float w, float h) const {
  const int c0 = static_cast<int>(std::floor(px / kTileSize));
  const int r0 = static_cast<int>(std::floor(py / kTileSize));
  const int c1 = static_cast<int>(std::floor((px + w - 0.001f) / kTileSize));
  const int r1 = static_cast<int>(std::floor((py + h - 0.001f) / kTileSize));
  for (int r = r0; r <= r1; ++r) {
    for (int c = c0; c <= c1; ++c) {
      if (world_.IsSolidAt(c, r)) return true;
    }
  }
  return false;
}

Vec2 GameApp::FindFloorNear(int col, int row) const {
  col = std::max(1, std::min(kMapCols - 2, col));
  row = std::max(1, std::min(kMapRows - 2, row));
  for (int dcol = 0; dcol < 16; ++dcol) {
    for (int sign = -1; sign <= 1; sign += 2) {
      const int c = col + dcol * sign;
      if (c < 1 || c >= kMapCols - 1) continue;
      for (int r = std::max(1, row - 6); r < kMapRows - 1; ++r) {
        if (world_.At(c, r).kind != TileKind::Empty) continue;
        if (world_.At(c, r - 1).kind == TileKind::Solid) continue;
        if (world_.IsSolidAt(c, r + 1) || world_.IsPlatformAt(c, r + 1)) {
          return {c * kTileSize + kTileSize * 0.5f, (r + 1) * kTileSize - 1.0f};
        }
      }
    }
  }
  return {col * kTileSize + kTileSize * 0.5f, row * kTileSize * 1.0f};
}

bool GameApp::MoveAndCollide(Vec2& pos, float& velX, float& velY, float w, float h, bool ignorePlatforms, float dt) {
  const float halfW = w * 0.5f;

  pos.x += velX * dt;
  {
    const float left = pos.x - halfW;
    const float right = pos.x + halfW;
    const float top = pos.y - h;
    const float bottom = pos.y - 0.001f;
    const int r0 = static_cast<int>(std::floor(top / kTileSize));
    const int r1 = static_cast<int>(std::floor(bottom / kTileSize));
    if (velX > 0) {
      const int cRight = static_cast<int>(std::floor(right / kTileSize));
      for (int r = r0; r <= r1; ++r) {
        if (world_.IsSolidAt(cRight, r)) {
          pos.x = cRight * kTileSize - halfW - 0.01f;
          velX = 0;
          break;
        }
      }
    } else if (velX < 0) {
      const int cLeft = static_cast<int>(std::floor(left / kTileSize));
      for (int r = r0; r <= r1; ++r) {
        if (world_.IsSolidAt(cLeft, r)) {
          pos.x = (cLeft + 1) * kTileSize + halfW + 0.01f;
          velX = 0;
          break;
        }
      }
    }
  }

  const float prevBottom = pos.y;
  pos.y += velY * dt;
  bool landed = false;
  {
    const float left = pos.x - halfW;
    const float right = pos.x + halfW;
    const int c0 = static_cast<int>(std::floor(left / kTileSize));
    const int c1 = static_cast<int>(std::floor((right - 0.001f) / kTileSize));
    if (velY >= 0) {
      const int rBottom = static_cast<int>(std::floor((pos.y - 0.001f) / kTileSize));
      for (int c = c0; c <= c1; ++c) {
        if (world_.IsSolidAt(c, rBottom)) {
          pos.y = rBottom * kTileSize - 0.01f;
          velY = 0;
          landed = true;
          break;
        }
        if (!ignorePlatforms && world_.IsPlatformAt(c, rBottom)) {
          const float platformTop = rBottom * kTileSize * 1.0f;
          if (prevBottom <= platformTop + 0.5f && pos.y > platformTop) {
            pos.y = platformTop - 0.01f;
            velY = 0;
            landed = true;
            break;
          }
        }
      }
    } else {
      const float top = pos.y - h;
      const int rTop = static_cast<int>(std::floor(top / kTileSize));
      for (int c = c0; c <= c1; ++c) {
        if (world_.IsSolidAt(c, rTop)) {
          pos.y = (rTop + 1) * kTileSize + h + 0.01f;
          velY = 0;
          break;
        }
      }
    }
  }

  pos.x = Clamp(pos.x, halfW + 1.0f, kWorldPixelWidth - halfW - 1.0f);
  if (pos.y > kWorldPixelHeight - 1) {
    pos.y = kWorldPixelHeight - 1;
    velY = 0;
    landed = true;
  }

  if (!landed) {
    const float probeY = pos.y + 1.5f;
    const int rProbe = static_cast<int>(std::floor(probeY / kTileSize));
    const int probeC0 = static_cast<int>(std::floor((pos.x - halfW) / kTileSize));
    const int probeC1 = static_cast<int>(std::floor((pos.x + halfW - 0.001f) / kTileSize));
    for (int c = probeC0; c <= probeC1; ++c) {
      if (world_.IsSolidAt(c, rProbe)) { landed = true; break; }
      if (!ignorePlatforms && world_.IsPlatformAt(c, rProbe)) {
        if (pos.y <= rProbe * kTileSize + 1.0f) { landed = true; break; }
      }
    }
    if (landed && velY >= 0.0f) velY = 0.0f;
  }

  return landed;
}

void GameApp::UpdateGameplay(float dt) {
  UpdatePlayer(dt);
  UpdateSpawner(dt);
  UpdateEnemies(dt);
  UpdateProjectiles(dt);
  UpdatePickups(dt);
  UpdateParticles(dt);
  UpdateCamera(dt);
  UpdateTransitions();

  if (player_.hp <= 0.0f) {
    FinishRun(GameMode::GameOver);
  }
}

void GameApp::UpdateCamera(float dt) {
  const float targetX = player_.pos.x - kWindowWidth * 0.5f;
  const float targetY = player_.pos.y - kWindowHeight * 0.65f;
  cameraX_ += (targetX - cameraX_) * std::min(1.0f, dt * 6.0f);
  cameraY_ += (targetY - cameraY_) * std::min(1.0f, dt * 6.0f);
  cameraX_ = Clamp(cameraX_, 0.0f, static_cast<float>(kWorldPixelWidth - kWindowWidth));
  cameraY_ = Clamp(cameraY_, 0.0f, static_cast<float>(kWorldPixelHeight - kWindowHeight));
}

void GameApp::UpdatePlayer(float dt) {
  player_.attackCooldownLeft = std::max(0.0f, player_.attackCooldownLeft - dt);
  player_.heavyCooldownLeft = std::max(0.0f, player_.heavyCooldownLeft - dt);
  player_.abilityCooldownLeft = std::max(0.0f, player_.abilityCooldownLeft - dt);
  player_.dashCooldownLeft = std::max(0.0f, player_.dashCooldownLeft - dt);
  player_.invulnTimer = std::max(0.0f, player_.invulnTimer - dt);
  player_.parryTimer = std::max(0.0f, player_.parryTimer - dt);
  player_.hitFlash = std::max(0.0f, player_.hitFlash - dt);
  player_.staminaDelay = std::max(0.0f, player_.staminaDelay - dt);
  player_.coyoteTimer = std::max(0.0f, player_.coyoteTimer - dt);
  player_.jumpBuffer = std::max(0.0f, player_.jumpBuffer - dt);
  player_.dropThroughTimer = std::max(0.0f, player_.dropThroughTimer - dt);

  float moveX = 0.0f;
  if (Down('A') || Down(VK_LEFT)) moveX -= 1.0f;
  if (Down('D') || Down(VK_RIGHT)) moveX += 1.0f;
  if (moveX > 0.0f) player_.facing = {1.0f, 0.0f};
  if (moveX < 0.0f) player_.facing = {-1.0f, 0.0f};

  if (Pressed(VK_SPACE) || Pressed('W') || Pressed(VK_UP)) {
    player_.jumpBuffer = 0.14f;
  }

  if ((Pressed('S') || Pressed(VK_DOWN)) && player_.grounded) {
    player_.dropThroughTimer = 0.18f;
    player_.grounded = false;
    player_.velocityY = 40.0f;
  }

  if (player_.attackTimer > 0.0f) {
    player_.attackTimer -= dt;
    const float triggerPoint = player_.attackDuration * 0.55f;
    if (!player_.attackDamageApplied && player_.attackTimer <= triggerPoint) {
      player_.attackDamageApplied = true;
      ResolveAttack(player_.attackKind);
    }
    if (player_.attackTimer <= 0.0f) {
      player_.attackKind = AttackKind::None;
      player_.attackDuration = 0.0f;
      player_.attackDamageApplied = false;
    }
  }

  const float accel = player_.grounded ? 2400.0f : 1600.0f;
  const float friction = player_.grounded ? 2200.0f : 400.0f;
  const float maxSpeed = player_.moveSpeed * (player_.stamina <= 0.0f ? 0.82f : 1.0f);

  if (player_.dashTimer > 0.0f) {
    player_.dashTimer -= dt;
    player_.invulnTimer = std::max(player_.invulnTimer, 0.08f);
    player_.velocityX = player_.dashDir.x * 640.0f;
    player_.velocityY = std::min(player_.velocityY, 40.0f);
  } else {
    if (moveX != 0.0f) {
      player_.velocityX += moveX * accel * dt;
      player_.velocityX = Clamp(player_.velocityX, -maxSpeed, maxSpeed);
    } else {
      if (player_.velocityX > 0.0f) {
        player_.velocityX = std::max(0.0f, player_.velocityX - friction * dt);
      } else if (player_.velocityX < 0.0f) {
        player_.velocityX = std::min(0.0f, player_.velocityX + friction * dt);
      }
    }

    if (player_.jumpBuffer > 0.0f && (player_.grounded || player_.coyoteTimer > 0.0f)) {
      player_.velocityY = -kJumpSpeed;
      player_.grounded = false;
      player_.coyoteTimer = 0.0f;
      player_.jumpBuffer = 0.0f;
      SpawnBurst({player_.pos.x, player_.pos.y - 2.0f}, RGB(214, 183, 116), 4, 20.0f, 70.0f);
    }

    const bool jumpHeld = Down(VK_SPACE) || Down('W') || Down(VK_UP);
    if (!jumpHeld && player_.velocityY < -180.0f) {
      player_.velocityY = -180.0f;
    }

    player_.velocityY += kGravity * dt;
    if (player_.velocityY > kTerminalVelocity) player_.velocityY = kTerminalVelocity;
  }

  const bool wasGrounded = player_.grounded;
  const bool landed = MoveAndCollide(player_.pos, player_.velocityX, player_.velocityY,
                                     player_.width, player_.height,
                                     player_.dropThroughTimer > 0.0f, dt);
  player_.grounded = landed;
  if (!player_.grounded && wasGrounded) {
    player_.coyoteTimer = 0.10f;
  }
  if (landed && !wasGrounded && player_.velocityY == 0.0f) {
    SpawnBurst({player_.pos.x, player_.pos.y - 1.0f}, RGB(180, 160, 120), 3, 20.0f, 60.0f);
  }

  if (player_.staminaDelay <= 0.0f) {
    player_.stamina = std::min(player_.maxStamina, player_.stamina + player_.staminaRegen * dt);
  }

  if (Pressed('J') || MouseClicked()) TryStartLightAttack();
  if (Pressed('K') || Pressed('E')) TryStartHeavyAttack();
  if (Pressed('Q') || Pressed('L')) TryUseAbility();
  if (Pressed(VK_SHIFT)) TryDash(moveX != 0.0f ? moveX : player_.facing.x);
  if (Pressed('F')) TryParry();
}

void GameApp::TryStartLightAttack() {
  if (player_.attackCooldownLeft > 0.0f || player_.attackTimer > 0.0f || player_.stamina < 12.0f) return;
  player_.stamina -= 12.0f;
  player_.staminaDelay = 0.55f;
  player_.attackCooldownLeft = player_.attackCooldown;
  player_.attackKind = AttackKind::Light;
  player_.attackDuration = 0.18f;
  player_.attackTimer = player_.attackDuration;
  player_.attackDamageApplied = false;
}

void GameApp::TryStartHeavyAttack() {
  if (player_.heavyCooldownLeft > 0.0f || player_.attackTimer > 0.0f || player_.stamina < 24.0f) return;
  player_.stamina -= 24.0f;
  player_.staminaDelay = 0.65f;
  player_.heavyCooldownLeft = player_.heavyCooldown;
  player_.attackKind = AttackKind::Heavy;
  player_.attackDuration = 0.28f;
  player_.attackTimer = player_.attackDuration;
  player_.attackDamageApplied = false;
}

void GameApp::TryUseAbility() {
  if (player_.abilityCooldownLeft > 0.0f || player_.attackTimer > 0.0f || player_.stamina < 18.0f) return;
  player_.stamina -= 18.0f;
  player_.staminaDelay = 0.70f;
  player_.abilityCooldownLeft = player_.abilityCooldown;
  player_.attackKind = AttackKind::Ability;
  player_.attackDuration = 0.20f;
  player_.attackTimer = player_.attackDuration;
  player_.attackDamageApplied = false;
}

void GameApp::TryDash(float desiredDirX) {
  if (player_.dashCooldownLeft > 0.0f || player_.dashTimer > 0.0f || player_.stamina < 20.0f) return;
  player_.stamina -= 20.0f;
  player_.staminaDelay = 0.80f;
  player_.dashCooldownLeft = 1.05f;
  player_.dashTimer = 0.18f;
  player_.dashDir = {desiredDirX >= 0.0f ? 1.0f : -1.0f, 0.0f};
}

void GameApp::TryParry() {
  if (player_.parryTimer > 0.0f || player_.stamina < 14.0f) return;
  player_.stamina -= 14.0f;
  player_.staminaDelay = 0.45f;
  player_.parryTimer = player_.parryWindow;
}

void GameApp::ResolveAttack(AttackKind kind) {
  const Vec2 hitOrigin = {player_.pos.x, player_.pos.y - player_.height * 0.5f};
  switch (kind) {
    case AttackKind::Light: {
      bool hitAny = false;
      const float range = player_.attackRange;
      for (Enemy& enemy : enemies_) {
        if (enemy.dead) continue;
        const Vec2 enemyCenter = {enemy.pos.x, enemy.pos.y - enemy.height * 0.5f};
        const Vec2 diff = enemyCenter - hitOrigin;
        const float horizontalDist = diff.x * player_.facing.x;
        const float verticalDist = std::fabs(diff.y);
        if (horizontalDist >= -6.0f && horizontalDist <= range + enemy.radius && verticalDist <= 36.0f) {
          const Vec2 push = {player_.facing.x * 22.0f, -10.0f};
          DamageEnemy(enemy, player_.attackDamage * comboMultiplier_, push, true);
          hitAny = true;
        }
      }
      if (!hitAny) {
        SpawnBurst({hitOrigin.x + player_.facing.x * 34.0f, hitOrigin.y}, RGB(214, 183, 116), 3, 20.0f, 70.0f);
      }
      break;
    }
    case AttackKind::Heavy: {
      const float range = player_.attackRange + 24.0f;
      for (Enemy& enemy : enemies_) {
        if (enemy.dead) continue;
        const Vec2 enemyCenter = {enemy.pos.x, enemy.pos.y - enemy.height * 0.5f};
        const Vec2 diff = enemyCenter - hitOrigin;
        const float horizontalDist = diff.x * player_.facing.x;
        const float verticalDist = std::fabs(diff.y);
        if (horizontalDist >= -8.0f && horizontalDist <= range + enemy.radius && verticalDist <= 44.0f) {
          const Vec2 push = {player_.facing.x * 46.0f, -28.0f};
          DamageEnemy(enemy, player_.heavyDamage * comboMultiplier_, push, true);
          enemy.stunTimer = std::max(enemy.stunTimer, 0.38f);
        }
      }
      SpawnBurst({hitOrigin.x + player_.facing.x * 48.0f, hitOrigin.y}, RGB(255, 224, 138), 10, 80.0f, 180.0f);
      screenShake_ = std::max(screenShake_, 4.0f);
      break;
    }
    case AttackKind::Ability:
      if (player_.hero == HeroId::Samurai) ResolveSamuraiAbility();
      if (player_.hero == HeroId::Shinobi) ResolveShinobiAbility();
      if (player_.hero == HeroId::Shrine) ResolveShrineAbility();
      break;
    default:
      break;
  }
}

void GameApp::ResolveSamuraiAbility() {
  screenShake_ = std::max(screenShake_, 7.0f);
  const Vec2 origin = {player_.pos.x, player_.pos.y - player_.height * 0.5f};
  for (Enemy& enemy : enemies_) {
    if (enemy.dead) continue;
    const Vec2 enemyCenter = {enemy.pos.x, enemy.pos.y - enemy.height * 0.5f};
    const Vec2 diff = enemyCenter - origin;
    if (Length(diff) <= 148.0f + enemy.radius) {
      const Vec2 dir = Normalize(diff);
      DamageEnemy(enemy, player_.heavyDamage * 1.55f * player_.abilityPower,
                  {dir.x * 72.0f, dir.y * 30.0f - 20.0f}, false);
      enemy.stunTimer = std::max(enemy.stunTimer, 0.55f);
    }
  }
  SpawnBurst(origin, RGB(214, 183, 116), 18, 100.0f, 260.0f);
}

void GameApp::ResolveShinobiAbility() {
  const float dashDirX = player_.facing.x >= 0.0f ? 1.0f : -1.0f;
  const Vec2 origin = {player_.pos.x, player_.pos.y - player_.height * 0.5f};
  player_.velocityX = dashDirX * 780.0f;
  player_.velocityY = -90.0f;
  player_.dashTimer = 0.16f;
  player_.dashDir = {dashDirX, 0.0f};
  player_.invulnTimer = std::max(player_.invulnTimer, 0.22f);

  for (Enemy& enemy : enemies_) {
    if (enemy.dead) continue;
    const Vec2 enemyCenter = {enemy.pos.x, enemy.pos.y - enemy.height * 0.5f};
    const Vec2 diff = enemyCenter - origin;
    const float horizontalDist = diff.x * dashDirX;
    const float verticalDist = std::fabs(diff.y);
    if (horizontalDist > -20.0f && horizontalDist < 180.0f && verticalDist < 60.0f) {
      DamageEnemy(enemy, (player_.attackDamage * 1.8f + 10.0f) * player_.abilityPower,
                  {dashDirX * 60.0f, -24.0f}, true);
    }
  }
  for (int i = 0; i < 8; ++i) {
    SpawnBurst({origin.x + dashDirX * i * 18.0f, origin.y + random_.Range(-6.0f, 6.0f)},
               RGB(131, 214, 255), 2, 10.0f, 80.0f);
  }
}

void GameApp::ResolveShrineAbility() {
  const Vec2 origin = {player_.pos.x, player_.pos.y - player_.height * 0.5f};
  player_.hp = std::min(player_.maxHp, player_.hp + 28.0f * player_.abilityPower);
  player_.stamina = std::min(player_.maxStamina, player_.stamina + 26.0f);
  for (Enemy& enemy : enemies_) {
    if (enemy.dead) continue;
    const Vec2 enemyCenter = {enemy.pos.x, enemy.pos.y - enemy.height * 0.5f};
    const Vec2 diff = enemyCenter - origin;
    if (Length(diff) <= 130.0f + enemy.radius) {
      const Vec2 dir = Normalize(diff);
      DamageEnemy(enemy, (player_.attackDamage + 16.0f) * player_.abilityPower,
                  {dir.x * 40.0f, dir.y * 20.0f - 20.0f}, false);
      enemy.stunTimer = std::max(enemy.stunTimer, 0.24f);
    }
  }
  SpawnBurst(origin, RGB(123, 240, 210), 16, 80.0f, 180.0f);
}

void GameApp::UpdateEnemies(float dt) {
  for (Enemy& enemy : enemies_) {
    if (enemy.dead) continue;
    enemy.hitFlash = std::max(0.0f, enemy.hitFlash - dt);
    enemy.cooldownLeft = std::max(0.0f, enemy.cooldownLeft - dt);
    enemy.specialTimer = std::max(0.0f, enemy.specialTimer - dt);
    enemy.patrolTimer = std::max(0.0f, enemy.patrolTimer - dt);
    enemy.jumpCooldown = std::max(0.0f, enemy.jumpCooldown - dt);

    if (enemy.stunTimer > 0.0f) {
      enemy.stunTimer -= dt;
      enemy.velocityX *= 0.75f;
      if (!enemy.canFly) enemy.velocityY += kGravity * dt;
      MoveAndCollide(enemy.pos, enemy.velocityX, enemy.velocityY,
                     enemy.width, enemy.height, false, dt);
      continue;
    }

    const Vec2 toPlayer = player_.pos - enemy.pos;
    const float distance = Length(toPlayer);
    enemy.facing = toPlayer.x >= 0.0f ? 1 : -1;

    if (enemy.kind == EnemyKind::Boss) {
      const float hpRatio = enemy.hp / std::max(enemy.maxHp, 1.0f);
      int targetPhase = 0;
      if (hpRatio < 0.66f) targetPhase = 1;
      if (hpRatio < 0.32f) targetPhase = 2;
      if (targetPhase != enemy.phase) {
        enemy.phase = targetPhase;
        enemy.speed = EnemyData(EnemyKind::Boss).speed + 18.0f * static_cast<float>(enemy.phase);
        enemy.damage = EnemyData(EnemyKind::Boss).damage + 5.0f * static_cast<float>(enemy.phase);
        bannerText_ = std::string("Warlord phase ") + std::to_string(enemy.phase + 1);
        bannerTimer_ = 2.4f;
        SpawnBurst({enemy.pos.x, enemy.pos.y - enemy.height * 0.5f},
                   RGB(240, 107, 114), 18, 80.0f, 220.0f);
        screenShake_ = std::max(screenShake_, 8.0f);
      }

      if (enemy.specialTimer <= 0.0f && distance < 680.0f) {
        enemy.specialTimer = 2.8f - 0.45f * static_cast<float>(enemy.phase);
        const Vec2 shotOrigin = {enemy.pos.x, enemy.pos.y - enemy.height * 0.5f};
        const Vec2 dir = Normalize(player_.pos - shotOrigin);
        for (int i = -2; i <= 2; ++i) {
          const float angle = std::atan2(dir.y, dir.x) + i * 0.25f;
          const Vec2 velocity = {
              std::cos(angle) * (enemy.projectileSpeed + 40.0f * enemy.phase),
              std::sin(angle) * (enemy.projectileSpeed + 40.0f * enemy.phase)};
          SpawnProjectile(shotOrigin, velocity, 7.0f, enemy.damage + 4.0f, false, true, RGB(240, 107, 114));
        }
      }
    }

    if (enemy.attackTimer > 0.0f) {
      enemy.attackTimer -= dt;
      enemy.velocityX *= 0.55f;
      if (!enemy.canFly) enemy.velocityY += kGravity * dt;
      MoveAndCollide(enemy.pos, enemy.velocityX, enemy.velocityY,
                     enemy.width, enemy.height, false, dt);
      if (!enemy.attackResolved && enemy.attackTimer <= enemy.windup * 0.45f) {
        enemy.attackResolved = true;
        if (enemy.ranged) {
          const Vec2 shotOrigin = {enemy.pos.x + enemy.facing * 12.0f, enemy.pos.y - enemy.height * 0.5f};
          const Vec2 dir = Normalize(player_.pos - shotOrigin);
          SpawnProjectile(shotOrigin, dir * enemy.projectileSpeed, 6.0f, enemy.damage, false, true, RGB(235, 219, 170));
        } else if (distance <= enemy.attackRange + player_.radius + 18.0f) {
          const Vec2 push = {toPlayer.x >= 0.0f ? 1.0f : -1.0f, -0.4f};
          DamagePlayer(enemy.damage, push, &enemy);
        }
      }
      continue;
    }

    const bool chasing = distance < 520.0f;
    float wantDir = 0.0f;
    if (enemy.kind == EnemyKind::Shade) {
      enemy.canFly = true;
      const Vec2 dir = Normalize(toPlayer);
      enemy.velocityX = dir.x * enemy.speed;
      enemy.velocityY = dir.y * enemy.speed * 0.8f;
    } else {
      enemy.canFly = false;
      if (chasing) {
        if (enemy.ranged && distance < enemy.attackRange * 0.6f) {
          wantDir = toPlayer.x >= 0.0f ? -1.0f : 1.0f;
        } else {
          wantDir = toPlayer.x >= 0.0f ? 1.0f : -1.0f;
        }
      } else {
        if (enemy.patrolTimer <= 0.0f) {
          enemy.patrolTimer = random_.Range(1.4f, 2.8f);
          enemy.facing = random_.Chance(0.5f) ? 1 : -1;
        }
        wantDir = static_cast<float>(enemy.facing);
        const float probeX = enemy.pos.x + wantDir * (enemy.width * 0.55f + 4.0f);
        const int probeCol = static_cast<int>(probeX / kTileSize);
        const int belowRow = static_cast<int>((enemy.pos.y + 6.0f) / kTileSize);
        const bool wallAhead = world_.IsSolidAt(probeCol, static_cast<int>((enemy.pos.y - 10.0f) / kTileSize));
        const bool floorAhead = world_.IsSolidAt(probeCol, belowRow) || world_.IsPlatformAt(probeCol, belowRow);
        if (wallAhead || !floorAhead) {
          enemy.facing = -enemy.facing;
          wantDir = static_cast<float>(enemy.facing);
          enemy.patrolTimer = random_.Range(1.0f, 2.0f);
        }
      }

      const float accel = chasing ? 900.0f : 500.0f;
      enemy.velocityX += wantDir * accel * dt;
      enemy.velocityX = Clamp(enemy.velocityX, -enemy.speed, enemy.speed);

      if (chasing && enemy.grounded && enemy.jumpCooldown <= 0.0f && toPlayer.y < -20.0f && std::fabs(toPlayer.x) < 120.0f) {
        enemy.velocityY = -480.0f;
        enemy.grounded = false;
        enemy.jumpCooldown = 1.2f;
      }

      enemy.velocityY += kGravity * dt;
      if (enemy.velocityY > kTerminalVelocity) enemy.velocityY = kTerminalVelocity;
    }

    enemy.grounded = MoveAndCollide(enemy.pos, enemy.velocityX, enemy.velocityY,
                                    enemy.width, enemy.height, false, dt);

    if (distance <= enemy.attackRange + player_.radius && enemy.cooldownLeft <= 0.0f) {
      enemy.attackTimer = enemy.windup;
      enemy.attackResolved = false;
      enemy.cooldownLeft = enemy.cooldown;
      if (enemy.kind == EnemyKind::Boss) {
        enemy.cooldownLeft = std::max(0.55f, enemy.cooldown - 0.14f * enemy.phase);
      }
    }
  }
}

void GameApp::UpdateProjectiles(float dt) {
  for (Projectile& projectile : projectiles_) {
    projectile.life -= dt;
    projectile.pos = projectile.pos + projectile.vel * dt;

    if (IsInsideWall(projectile.pos.x - projectile.radius, projectile.pos.y - projectile.radius,
                     projectile.radius * 2.0f, projectile.radius * 2.0f)) {
      SpawnBurst(projectile.pos, projectile.color, 4, 30.0f, 100.0f);
      projectile.life = 0.0f;
      continue;
    }

    if (projectile.fromPlayer) {
      for (Enemy& enemy : enemies_) {
        if (enemy.dead) continue;
        const Vec2 enemyCenter = {enemy.pos.x, enemy.pos.y - enemy.height * 0.5f};
        if (Distance(projectile.pos, enemyCenter) <= projectile.radius + enemy.radius) {
          HandleProjectileVsEnemy(projectile, enemy);
          break;
        }
      }
      continue;
    }

    const Vec2 playerCenter = {player_.pos.x, player_.pos.y - player_.height * 0.5f};
    if (Distance(projectile.pos, playerCenter) <= projectile.radius + player_.radius) {
      if (player_.parryTimer > 0.0f && projectile.parryable) {
        projectile.fromPlayer = true;
        projectile.vel = projectile.vel * -1.35f;
        projectile.damage *= 1.5f;
        projectile.color = RGB(99, 198, 187);
        projectile.life = std::max(projectile.life, 0.8f);
        player_.stamina = std::min(player_.maxStamina, player_.stamina + 20.0f);
        SpawnBurst(playerCenter, RGB(99, 198, 187), 10, 60.0f, 180.0f);
        screenShake_ = std::max(screenShake_, 5.0f);
      } else {
        const Vec2 pushDir = Normalize(playerCenter - projectile.pos);
        DamagePlayer(projectile.damage, pushDir, nullptr);
        projectile.life = 0.0f;
      }
    }
  }

  projectiles_.erase(
      std::remove_if(projectiles_.begin(), projectiles_.end(),
                     [&](const Projectile& projectile) {
                       return projectile.life <= 0.0f;
                     }),
      projectiles_.end());
}

void GameApp::UpdatePickups(float dt) {
  for (Pickup& pickup : pickups_) {
    pickup.life -= dt;
    pickup.bob += dt * 4.0f;

    if (!pickup.grounded) {
      pickup.velocityY += kGravity * 0.7f * dt;
      pickup.pos.y += pickup.velocityY * dt;
      const int col = static_cast<int>(pickup.pos.x / kTileSize);
      const int row = static_cast<int>((pickup.pos.y + pickup.radius) / kTileSize);
      if (world_.IsSolidAt(col, row) || world_.IsPlatformAt(col, row)) {
        pickup.pos.y = row * kTileSize - pickup.radius;
        pickup.velocityY = 0.0f;
        pickup.grounded = true;
      }
    }

    const Vec2 playerCenter = {player_.pos.x, player_.pos.y - player_.height * 0.5f};
    if (Distance(pickup.pos, playerCenter) <= pickup.radius + player_.radius + 4.0f) {
      if (pickup.kind == PickupKind::Health) {
        player_.hp = std::min(player_.maxHp, player_.hp + 18.0f + 4.0f * player_.pickupBonus);
      } else if (pickup.kind == PickupKind::Stamina) {
        player_.stamina = std::min(player_.maxStamina, player_.stamina + 26.0f);
      } else if (pickup.kind == PickupKind::Ember) {
        score_ += static_cast<int>(50.0f * comboMultiplier_);
        AwardXp(10.0f * player_.pickupBonus);
        player_.ember += 1;
      }
      SpawnBurst(pickup.pos,
                 pickup.kind == PickupKind::Health ? RGB(123, 240, 210)
                 : pickup.kind == PickupKind::Stamina ? RGB(131, 214, 255)
                 : RGB(255, 224, 138),
                 8, 30.0f, 140.0f);
      pickup.life = 0.0f;
      testStats_.pickups += 1;
    }
  }

  pickups_.erase(
      std::remove_if(pickups_.begin(), pickups_.end(),
                     [](const Pickup& pickup) { return pickup.life <= 0.0f; }),
      pickups_.end());
}

void GameApp::UpdateParticles(float dt) {
  for (Particle& particle : particles_) {
    particle.life -= dt;
    particle.pos = particle.pos + particle.vel * dt;
    particle.vel.y += 500.0f * dt;
    particle.vel = particle.vel * 0.96f;
  }

  particles_.erase(
      std::remove_if(particles_.begin(), particles_.end(),
                     [](const Particle& particle) { return particle.life <= 0.0f; }),
      particles_.end());
}

void GameApp::UpdateSpawner(float dt) {
  if (stageIndex_ >= static_cast<int>(kStages.size())) return;

  const StageDefinition& stage = CurrentStage();
  spawnTimer_ -= dt;

  const int aliveNonBoss = static_cast<int>(std::count_if(enemies_.begin(), enemies_.end(), [](const Enemy& enemy) {
    return !enemy.dead && enemy.kind != EnemyKind::Boss;
  }));

  if (stageSpawned_ < stage.spawnBudget && aliveNonBoss < stage.maxAlive && spawnTimer_ <= 0.0f) {
    SpawnStageEnemy();
    spawnTimer_ = stage.spawnInterval + random_.Range(-0.15f, 0.18f);
  }

  if (stageSpawned_ >= stage.spawnBudget && aliveNonBoss == 0 &&
      stageIndex_ < static_cast<int>(kStages.size()) - 1 && !bossSpawned_) {
    stageIndex_ += 1;
    stageSpawned_ = 0;
    stageKills_ = 0;
    spawnTimer_ = 1.0f;
    player_.hp = std::min(player_.maxHp, player_.hp + 16.0f);
    player_.stamina = player_.maxStamina;
    bannerText_ = std::string(CurrentStage().name) + " - " + CurrentStage().subtitle;
    bannerTimer_ = 3.0f;
    pickups_.clear();
    projectiles_.clear();
  }

  if (stageIndex_ == static_cast<int>(kStages.size()) - 1 &&
      stageSpawned_ >= CurrentStage().spawnBudget &&
      aliveNonBoss == 0 &&
      !bossSpawned_) {
    SpawnBoss();
  }
}

void GameApp::UpdateTransitions() {
  enemies_.erase(
      std::remove_if(enemies_.begin(), enemies_.end(),
                     [](const Enemy& enemy) { return enemy.dead && enemy.hp <= -9999.0f; }),
      enemies_.end());
}

void GameApp::FinishRun(GameMode result) {
  mode_ = result;
  testStats_.runs += 1;
  if (result == GameMode::GameOver) testStats_.playerDied = true;
  if (score_ > bestScore_) {
    bestScore_ = score_;
    SaveBestScore();
  }
}

void GameApp::SpawnStageEnemy() {
  SpawnEnemy(PickEnemyForStage(), RandomSpawnPoint());
  stageSpawned_ += 1;
}

void GameApp::SpawnEnemy(EnemyKind kind, const Vec2& pos) {
  const EnemyTemplate& data = EnemyData(kind);
  Enemy enemy = {};
  enemy.kind = kind;
  enemy.pos = pos;
  enemy.radius = data.radius;
  enemy.width = data.radius * 1.8f;
  enemy.height = data.radius * 2.3f;
  enemy.hp = data.hp;
  enemy.maxHp = data.hp;
  enemy.speed = data.speed;
  enemy.damage = data.damage;
  enemy.attackRange = data.attackRange;
  enemy.cooldown = data.cooldown;
  enemy.cooldownLeft = random_.Range(0.15f, 0.65f);
  enemy.windup = data.windup;
  enemy.ranged = data.ranged;
  enemy.projectileSpeed = data.projectileSpeed;
  enemy.xpReward = data.xp;
  enemy.scoreValue = data.score;
  enemy.canFly = (kind == EnemyKind::Shade);
  enemy.facing = random_.Chance(0.5f) ? 1 : -1;
  if (kind == EnemyKind::Boss) {
    enemy.cooldownLeft = 1.0f;
    enemy.specialTimer = 1.8f;
    enemy.width = data.radius * 2.0f;
    enemy.height = data.radius * 2.7f;
  }
  enemies_.push_back(enemy);
}

void GameApp::SpawnBoss() {
  bossSpawned_ = true;
  testStats_.reachedBoss = true;
  const Vec2 bossSpawn = FindFloorNear(world_.bossCol, world_.bossRow);
  SpawnEnemy(EnemyKind::Boss, bossSpawn);
  bannerText_ = "Warlord arrives";
  bannerTimer_ = 3.0f;
  SpawnBurst(bossSpawn, RGB(240, 107, 114), 20, 80.0f, 240.0f);
  screenShake_ = std::max(screenShake_, 10.0f);
}

void GameApp::SpawnProjectile(const Vec2& pos, const Vec2& vel, float radius, float damage, bool fromPlayer, bool parryable, COLORREF color) {
  Projectile projectile = {};
  projectile.pos = pos;
  projectile.vel = vel;
  projectile.radius = radius;
  projectile.damage = damage;
  projectile.life = 2.5f;
  projectile.fromPlayer = fromPlayer;
  projectile.parryable = parryable;
  projectile.color = color;
  projectiles_.push_back(projectile);
}

void GameApp::SpawnBurst(const Vec2& pos, COLORREF color, int count, float speedMin, float speedMax) {
  for (int i = 0; i < count; ++i) {
    const float angle = random_.Range(0.0f, kPi * 2.0f);
    const float speed = random_.Range(speedMin, speedMax);
    Particle particle = {};
    particle.pos = pos;
    particle.vel = {std::cos(angle) * speed, std::sin(angle) * speed};
    particle.life = random_.Range(0.22f, 0.65f);
    particle.maxLife = particle.life;
    particle.size = random_.Range(2.0f, 5.0f);
    particle.color = color;
    particles_.push_back(particle);
  }
}

void GameApp::DamageEnemy(Enemy& enemy, float damage, const Vec2& push, bool allowCrit) {
  if (enemy.dead) return;

  bool crit = false;
  if (allowCrit && random_.Chance(player_.critChance)) {
    crit = true;
    damage *= 1.5f;
  }

  enemy.hp -= damage;
  enemy.hitFlash = 0.16f;
  enemy.velocityX += push.x;
  enemy.velocityY += push.y;
  player_.stamina = std::min(player_.maxStamina, player_.stamina + 3.0f);
  comboMultiplier_ = std::min(3.0f, comboMultiplier_ + 0.12f);
  comboTimer_ = 2.0f;
  score_ += static_cast<int>(damage * (crit ? 3.0f : 2.0f));
  SpawnBurst({enemy.pos.x, enemy.pos.y - enemy.height * 0.5f},
             crit ? RGB(255, 224, 138) : RGB(245, 238, 216), crit ? 10 : 5, 40.0f, 160.0f);

  if (enemy.hp <= 0.0f) {
    OnEnemyKilled(enemy);
  }
}

void GameApp::DamagePlayer(float damage, const Vec2& pushDir, Enemy* source) {
  if (player_.invulnTimer > 0.0f) return;

  if (player_.parryTimer > 0.0f && source != nullptr) {
    source->stunTimer = std::max(source->stunTimer, 0.95f);
    source->attackTimer = 0.0f;
    source->cooldownLeft = std::max(source->cooldownLeft, 0.85f);
    player_.stamina = std::min(player_.maxStamina, player_.stamina + 20.0f);
    SpawnBurst({source->pos.x, source->pos.y - source->height * 0.5f}, RGB(99, 198, 187), 12, 60.0f, 180.0f);
    bannerText_ = "Parry break";
    bannerTimer_ = 0.9f;
    screenShake_ = std::max(screenShake_, 6.0f);
    return;
  }

  player_.hp -= damage;
  player_.invulnTimer = 0.55f;
  player_.hitFlash = 0.20f;
  player_.velocityX += pushDir.x * 180.0f;
  player_.velocityY += pushDir.y * 100.0f - 80.0f;
  SpawnBurst({player_.pos.x, player_.pos.y - player_.height * 0.5f}, RGB(240, 107, 114), 8, 40.0f, 150.0f);
  screenShake_ = std::max(screenShake_, 5.0f);
}

void GameApp::OnEnemyKilled(const Enemy& enemy) {
  for (Enemy& current : enemies_) {
    if (&current == &enemy) {
      current.dead = true;
      current.hp = -10000.0f;
      break;
    }
  }

  stageKills_ += 1;
  testStats_.kills += 1;
  score_ += static_cast<int>(enemy.scoreValue * comboMultiplier_);
  AwardXp(enemy.xpReward);

  if (random_.Chance(Clamp(0.20f * player_.pickupBonus, 0.0f, 0.85f))) {
    Pickup pickup = {};
    const float roll = random_.Range(0.0f, 1.0f);
    pickup.kind = roll < 0.34f ? PickupKind::Health : (roll < 0.68f ? PickupKind::Stamina : PickupKind::Ember);
    pickup.pos = {enemy.pos.x, enemy.pos.y - enemy.height * 0.5f};
    pickup.velocityY = -120.0f;
    pickups_.push_back(pickup);
  }

  SpawnBurst({enemy.pos.x, enemy.pos.y - enemy.height * 0.5f},
             enemy.kind == EnemyKind::Boss ? RGB(240, 107, 114) : RGB(190, 174, 134),
             enemy.kind == EnemyKind::Boss ? 26 : 12, 60.0f, 220.0f);

  if (enemy.kind == EnemyKind::Boss) {
    FinishRun(GameMode::Victory);
  }
}

void GameApp::AwardXp(float xp) {
  player_.xp += xp;
  while (player_.xp >= player_.xpToNext) {
    player_.xp -= player_.xpToNext;
    player_.xpToNext = std::floor(player_.xpToNext * 1.28f + 12.0f);
    player_.level += 1;
    player_.pendingLevels += 1;
  }
  if (player_.pendingLevels > 0 && mode_ == GameMode::Playing) {
    QueueLevelUp();
  }
}

void GameApp::QueueLevelUp() {
  mode_ = GameMode::LevelUp;
  GenerateUpgradeCards();
  bannerText_ = "Level up - pick an upgrade";
  bannerTimer_ = 2.2f;
}

void GameApp::GenerateUpgradeCards() {
  upgradeCards_.clear();
  std::vector<UpgradeKind> pool = {
      UpgradeKind::Vitality,
      UpgradeKind::Precision,
      UpgradeKind::Flow,
      UpgradeKind::Resolve,
      UpgradeKind::Arcana,
      UpgradeKind::Guardian,
  };

  for (int i = 0; i < 3; ++i) {
    const int index = random_.RangeInt(0, static_cast<int>(pool.size()) - 1);
    const UpgradeKind kind = pool[index];
    pool.erase(pool.begin() + index);

    UpgradeCard card = {};
    card.kind = kind;
    switch (kind) {
      case UpgradeKind::Vitality:
        card.title = "Vitality";
        card.body = "+24 max HP and a burst heal.";
        card.accent = RGB(240, 107, 114);
        break;
      case UpgradeKind::Precision:
        card.title = "Precision";
        card.body = "+damage, +range, +crit chance.";
        card.accent = RGB(255, 224, 138);
        break;
      case UpgradeKind::Flow:
        card.title = "Flow";
        card.body = "+stamina, +regen, shorter cooldowns.";
        card.accent = RGB(131, 214, 255);
        break;
      case UpgradeKind::Resolve:
        card.title = "Resolve";
        card.body = "+move speed and a larger parry window.";
        card.accent = RGB(99, 198, 187);
        break;
      case UpgradeKind::Arcana:
        card.title = "Arcana";
        card.body = "+ability power and better pickup value.";
        card.accent = RGB(204, 191, 255);
        break;
      case UpgradeKind::Guardian:
        card.title = "Guardian";
        card.body = "Hybrid defense and stamina sustain.";
        card.accent = RGB(214, 183, 116);
        break;
    }
    upgradeCards_.push_back(card);
  }
}

void GameApp::ApplyUpgrade(const UpgradeCard& card) {
  switch (card.kind) {
    case UpgradeKind::Vitality:
      player_.maxHp += 24.0f;
      player_.hp = std::min(player_.maxHp, player_.hp + 20.0f);
      break;
    case UpgradeKind::Precision:
      player_.attackDamage += 4.0f;
      player_.heavyDamage += 7.0f;
      player_.attackRange += 8.0f;
      player_.critChance = std::min(0.35f, player_.critChance + 0.03f);
      break;
    case UpgradeKind::Flow:
      player_.maxStamina += 18.0f;
      player_.stamina = std::min(player_.maxStamina, player_.stamina + 18.0f);
      player_.staminaRegen += 8.0f;
      player_.attackCooldown = std::max(0.14f, player_.attackCooldown * 0.92f);
      player_.heavyCooldown = std::max(0.42f, player_.heavyCooldown * 0.94f);
      player_.abilityCooldown = std::max(2.0f, player_.abilityCooldown * 0.94f);
      break;
    case UpgradeKind::Resolve:
      player_.moveSpeed += 18.0f;
      player_.parryWindow = std::min(0.40f, player_.parryWindow + 0.05f);
      player_.dashCooldownLeft = std::max(0.0f, player_.dashCooldownLeft - 0.2f);
      break;
    case UpgradeKind::Arcana:
      player_.abilityPower += 0.18f;
      player_.pickupBonus += 0.18f;
      break;
    case UpgradeKind::Guardian:
      player_.maxHp += 10.0f;
      player_.hp = std::min(player_.maxHp, player_.hp + 10.0f);
      player_.maxStamina += 10.0f;
      player_.stamina = std::min(player_.maxStamina, player_.stamina + 12.0f);
      player_.staminaRegen += 4.0f;
      break;
  }
}

void GameApp::PickLevelCard(int index) {
  if (index < 0 || index >= static_cast<int>(upgradeCards_.size())) return;
  ApplyUpgrade(upgradeCards_[index]);
  testStats_.levelUps += 1;
  player_.pendingLevels = std::max(0, player_.pendingLevels - 1);
  if (player_.pendingLevels > 0) {
    GenerateUpgradeCards();
  } else {
    mode_ = GameMode::Playing;
    bannerText_ = "Back to the fight";
    bannerTimer_ = 1.0f;
  }
}

void GameApp::HandleProjectileVsEnemy(Projectile& projectile, Enemy& enemy) {
  DamageEnemy(enemy, projectile.damage, {Normalize(projectile.vel).x * 24.0f, -12.0f}, false);
  projectile.life = 0.0f;
}

Vec2 GameApp::RandomSpawnPoint() {
  for (int attempts = 0; attempts < 80; ++attempts) {
    const int c = random_.RangeInt(2, kMapCols - 3);
    const int r = random_.RangeInt(2, kMapRows - 3);
    if (world_.At(c, r).kind != TileKind::Empty) continue;
    if (!world_.IsSolidAt(c, r + 1) && !world_.IsPlatformAt(c, r + 1)) continue;
    const float wx = c * kTileSize + kTileSize * 0.5f;
    const float wy = r * kTileSize - 1.0f;
    if (std::fabs(wx - player_.pos.x) < 220.0f && std::fabs(wy - player_.pos.y) < 140.0f) continue;
    if (std::fabs(wx - player_.pos.x) > 720.0f) continue;
    return {wx, wy};
  }
  return {player_.pos.x + 200.0f, player_.pos.y};
}

EnemyKind GameApp::PickEnemyForStage() {
  const float roll = random_.Range(0.0f, 1.0f);
  if (stageIndex_ == 0) {
    if (roll < 0.55f) return EnemyKind::Raider;
    if (roll < 0.82f) return EnemyKind::Shade;
    return EnemyKind::Archer;
  }
  if (stageIndex_ == 1) {
    if (roll < 0.38f) return EnemyKind::Raider;
    if (roll < 0.64f) return EnemyKind::Archer;
    if (roll < 0.84f) return EnemyKind::Shade;
    return EnemyKind::Brute;
  }
  if (roll < 0.30f) return EnemyKind::Brute;
  if (roll < 0.58f) return EnemyKind::Archer;
  if (roll < 0.82f) return EnemyKind::Shade;
  return EnemyKind::Raider;
}

}

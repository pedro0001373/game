#include "GameApp.h"

#include <cstring>
#include <sstream>

namespace siege {

namespace {

COLORREF MixColor(COLORREF a, COLORREF b, float t) {
  t = Clamp(t, 0.0f, 1.0f);
  return RGB(
      static_cast<int>(Lerp(static_cast<float>(GetRValue(a)), static_cast<float>(GetRValue(b)), t)),
      static_cast<int>(Lerp(static_cast<float>(GetGValue(a)), static_cast<float>(GetGValue(b)), t)),
      static_cast<int>(Lerp(static_cast<float>(GetBValue(a)), static_cast<float>(GetBValue(b)), t)));
}

COLORREF Darken(COLORREF color, float amount) {
  return MixColor(color, RGB(10, 8, 14), amount);
}

COLORREF Lighten(COLORREF color, float amount) {
  return MixColor(color, RGB(245, 238, 216), amount);
}

void FillRectRaw(HDC dc, int x, int y, int w, int h, COLORREF color) {
  if (w <= 0 || h <= 0) return;
  RECT rect = {x, y, x + w, y + h};
  HBRUSH brush = CreateSolidBrush(color);
  FillRect(dc, &rect, brush);
  DeleteObject(brush);
}

void PixelRectRaw(HDC dc, int originX, int originY, int px, int py, int pw, int ph, int scale, COLORREF color) {
  FillRectRaw(dc, originX + px * scale, originY + py * scale, pw * scale, ph * scale, color);
}

void FillEllipseSoft(HDC dc, int cx, int cy, int rx, int ry, COLORREF base) {
  for (int i = 0; i < 3; ++i) {
    const float t = 0.70f - i * 0.18f;
    const COLORREF c = MixColor(RGB(14, 10, 20), base, t);
    HBRUSH brush = CreateSolidBrush(c);
    HPEN pen = CreatePen(PS_SOLID, 1, c);
    HGDIOBJ oldBrush = SelectObject(dc, brush);
    HGDIOBJ oldPen = SelectObject(dc, pen);
    const int shrink = i * 2;
    Ellipse(dc, cx - rx + shrink, cy - ry + shrink / 2, cx + rx - shrink, cy + ry - shrink / 2);
    SelectObject(dc, oldPen);
    SelectObject(dc, oldBrush);
    DeleteObject(pen);
    DeleteObject(brush);
  }
}

struct Palette {
  COLORREF colors[128] = {};
  bool defined[128] = {};
  void Set(char c, COLORREF v) {
    const unsigned int idx = static_cast<unsigned int>(static_cast<unsigned char>(c)) & 0x7Fu;
    colors[idx] = v;
    defined[idx] = true;
  }
};

void DrawSpriteMask(HDC dc, int originX, int originY, int scale,
                    const char* const* rows, int rowCount, const Palette& p, bool flipX = false) {
  for (int ry = 0; ry < rowCount; ++ry) {
    const char* row = rows[ry];
    const int cols = static_cast<int>(std::strlen(row));
    for (int cx = 0; cx < cols; ++cx) {
      const int srcCx = flipX ? (cols - 1 - cx) : cx;
      const char c = row[srcCx];
      if (c == ' ' || c == '.') continue;
      const unsigned int idx = static_cast<unsigned int>(static_cast<unsigned char>(c)) & 0x7Fu;
      if (!p.defined[idx]) continue;
      FillRectRaw(dc, originX + cx * scale, originY + ry * scale, scale, scale, p.colors[idx]);
    }
  }
}

static const char* kHeroIdle[16] = {
  "...OOOOOO...",
  "..OHHHHHHO..",
  ".OHhhHHhhO..",
  ".OSSsESESsO.",
  ".OSSsSSSsSO.",
  "..OsssssoO..",
  "..OMMAAMMO..",
  ".OMLMMMMmO..",
  ".OMLMMMMmO..",
  ".OMMBBBBmO..",
  "..OMMDDMMO..",
  "..OMDDDDMO..",
  "..OdDDDDdO..",
  "..OdDDDDdO..",
  "...OODDOO...",
  "...OO..OO...",
};

static const char* kHeroRunA[16] = {
  "...OOOOOO...",
  "..OHHHHHHO..",
  ".OHhhHHhhO..",
  ".OSSsESESsO.",
  ".OSSsSSSsSO.",
  "..OsssssoO..",
  "..OMMAAMMO..",
  ".OMLMMMMmO..",
  ".OMLMMMMmO..",
  ".OMMBBBBmO..",
  "..OMMDDMMO..",
  "..OMDDDDMO..",
  ".OdDDDDdO...",
  ".OdDDD.dO...",
  "OODD...OOO..",
  ".OO.....OO..",
};

static const char* kHeroRunB[16] = {
  "...OOOOOO...",
  "..OHHHHHHO..",
  ".OHhhHHhhO..",
  ".OSSsESESsO.",
  ".OSSsSSSsSO.",
  "..OsssssoO..",
  "..OMMAAMMO..",
  ".OMLMMMMmO..",
  ".OMLMMMMmO..",
  ".OMMBBBBmO..",
  "..OMMDDMMO..",
  "..OMDDDDMO..",
  "...OdDDDDdO.",
  "...OdDDD.dO.",
  "..OOO...DDOO",
  ".OO.....OO..",
};

static const char* kHeroJump[16] = {
  "...OOOOOO...",
  "..OHHHHHHO..",
  ".OHhhHHhhO..",
  ".OSSsESESsO.",
  ".OSSsSSSsSO.",
  "..OsssssoO..",
  "..OMMAAMMO..",
  ".OMLMMMMmO..",
  ".OMLMMMMmO..",
  ".OMMBBBBmO..",
  "..OMMDDMMO..",
  "..OMDDDDMO..",
  "..OdDDDDdO..",
  "...OdDDdO...",
  "...OOO.OO...",
  "...OO...O...",
};

static const char* kHeroFall[16] = {
  "...OOOOOO...",
  "..OHHHHHHO..",
  ".OHhhHHhhO..",
  ".OSSsESESsO.",
  ".OSSsSSSsSO.",
  "..OsssssoO..",
  "..OMMAAMMO..",
  ".OMLMMMMmO..",
  ".OMLMMMMmO..",
  ".OMMBBBBmO..",
  "..OMMDDMMO..",
  ".OMDDDDDDMO.",
  ".OdDDDDDdO..",
  ".OdDDDDDdO..",
  "..OODDDDOO..",
  "..OO....OO..",
};

static const char* kHeroAttackSide[16] = {
  "...OOOOOO.......",
  "..OHHHHHHO......",
  ".OHhhHHhhO......",
  ".OSSsESESsO.....",
  ".OSSsSSSsSO.....",
  ".OOsssssoO......",
  "..OMMAAMMOWWWWWW",
  ".OMLMMMMmOwWWWWW",
  ".OMLMMMMmOOOOOOO",
  ".OMMBBBBmO......",
  "..OMMDDMMO......",
  "..OMDDDDMO......",
  "..OdDDDDdO......",
  "..OdDDDDdO......",
  "...OODDOO.......",
  "...OO..OO.......",
};

static const char* kRaiderIdle[14] = {
  "...OOOO.....",
  "..OHHHHO....",
  ".OHBBBBHO...",
  ".OSSEESSO...",
  ".OSSsSSsO...",
  "..OSSSSO....",
  "..OMMMAMO...",
  ".OmMMMMMOw..",
  ".OmMLLLMOW..",
  ".OmMLLMmOw..",
  "..OBBBBmO...",
  "..OdDDDdO...",
  "..OdDDDdO...",
  "...OO.OO....",
};
static const char* kRaiderWalk[14] = {
  "...OOOO.....",
  "..OHHHHO....",
  ".OHBBBBHO...",
  ".OSSEESSO...",
  ".OSSsSSsO...",
  "..OSSSSO....",
  "..OMMMAMO...",
  ".OmMMMMMOw..",
  ".OmMLLLMOW..",
  ".OmMLLMmOw..",
  "..OBBBBmO...",
  ".OdDDDDdO...",
  "OODD..DDOO..",
  ".OO....OO...",
};

static const char* kShadeIdle[14] = {
  "....OOOO....",
  "...OLLLLO...",
  "..OLmmmmLO..",
  "..OLEMMELO..",
  "..OLmmmmLO..",
  "..OLLLLLLO..",
  "..OLmMMmLO..",
  "...OmMMmO...",
  "...OmMmmO...",
  "....OmmO....",
  "....OmmO....",
  "...OmOOmO...",
  "..OmO..OmO..",
  "..OO....OO..",
};
static const char* kShadeIdleB[14] = {
  "....OOOO....",
  "...OLLLLO...",
  "..OLmmmmLO..",
  "..OLEMMELO..",
  "..OLmmmmLO..",
  "..OLLLLLLO..",
  "..OLmMMmLO..",
  "...OmMMmO...",
  "...OmmMmO...",
  "....OmmO....",
  "....OmmO....",
  "...OmOOmO...",
  "...OmO.Om...",
  "...OO...O...",
};

static const char* kArcherIdle[14] = {
  "....OOOO....",
  "...OHHHHO...",
  "..OHhHHhHO..",
  "..OSSEESsO..",
  "..OSSsSSsO..",
  "...OSssSO...",
  "..OMMMMMmO..",
  ".OmMLLLmMmO.",
  ".OmMLLmmMmO.",
  ".OmMBBBBMmO.",
  "..OBBBAAMO..",
  "..OdDDDDdO..",
  "..OdDDDDdO..",
  "...OO.OO....",
};

static const char* kBruteIdle[15] = {
  "....OOOOOO....",
  "...OHHHHHHO...",
  "..OHHhhhhHHO..",
  "..OSSEEESsSO..",
  "..OSSsSSsSSO..",
  "..OMMMAAMMMO..",
  ".OMLLLLLMmmO..",
  ".OMLLMMLMmmO..",
  ".OMLLMMLMmmO..",
  ".OMBBBBMMmmO..",
  "..OMMBBBMMO...",
  "..OMDDDDMmO...",
  "..OdDDDDdmO...",
  "..OdDDDDdmO...",
  "...OO..OOO....",
};

static const char* kBossIdle[18] = {
  "....W......W....",
  "....W.OOOO.W....",
  "...WOOHHOOWW....",
  "...OHHhhHHO.....",
  "..OHhLLLLhHO....",
  "..OSSsEESsSO....",
  "..OSSsSSSSsO....",
  "..OSSsSSSSsO....",
  "..OAAABBAAAOAa..",
  ".OMLLLLLLLmOAAaa",
  ".OMLLMMLLLmOAa..",
  ".OMMMBBBMMmO....",
  ".OMBBBBBBBmO....",
  ".OMDDDDDDDmO....",
  "..OdDDDDDDdO....",
  "..OdDDDDDDdO....",
  "...OOO..OOO.....",
  "...OO....OO.....",
};

Palette BuildHeroPalette(HeroId hero, const HeroTemplate& data, bool attacking, bool hit) {
  Palette p;
  const COLORREF main = hit ? Lighten(data.primary, 0.55f) : data.primary;
  const COLORREF accent = data.accent;
  const COLORREF skin = (hero == HeroId::Shrine) ? RGB(240, 206, 170)
                      : (hero == HeroId::Shinobi) ? RGB(220, 178, 141)
                      : RGB(232, 190, 156);
  const COLORREF hair = (hero == HeroId::Samurai) ? RGB(36, 22, 30)
                      : (hero == HeroId::Shinobi) ? RGB(24, 24, 34)
                      : RGB(180, 66, 72);
  const COLORREF pants = (hero == HeroId::Samurai) ? RGB(54, 36, 44)
                       : (hero == HeroId::Shinobi) ? RGB(22, 30, 46)
                       : RGB(66, 42, 60);
  const COLORREF belt = (hero == HeroId::Shrine) ? RGB(214, 183, 116) : RGB(104, 70, 42);

  p.Set('O', RGB(18, 13, 24));
  p.Set('o', RGB(34, 24, 40));
  p.Set('S', skin);
  p.Set('s', Darken(skin, 0.28f));
  p.Set('H', hair);
  p.Set('h', Darken(hair, 0.35f));
  p.Set('E', RGB(22, 16, 30));
  p.Set('M', main);
  p.Set('L', Lighten(main, 0.22f));
  p.Set('m', Darken(main, 0.30f));
  p.Set('A', accent);
  p.Set('a', Darken(accent, 0.28f));
  p.Set('B', belt);
  p.Set('b', Darken(belt, 0.35f));
  p.Set('D', pants);
  p.Set('d', Darken(pants, 0.35f));
  p.Set('W', attacking ? RGB(250, 244, 224) : RGB(214, 214, 200));
  p.Set('w', attacking ? RGB(180, 170, 150) : RGB(120, 112, 96));
  return p;
}

Palette BuildEnemyPalette(const Enemy& enemy, const EnemyTemplate& data) {
  Palette p;
  const bool hit = enemy.hitFlash > 0.0f;
  const COLORREF main = hit ? Lighten(data.fill, 0.65f) : data.fill;
  const COLORREF dark = data.outline;

  p.Set('O', RGB(18, 13, 24));
  p.Set('o', RGB(28, 20, 34));
  p.Set('S', RGB(210, 180, 142));
  p.Set('s', RGB(140, 106, 82));
  p.Set('H', Darken(main, 0.1f));
  p.Set('h', Darken(main, 0.35f));
  p.Set('E', RGB(250, 240, 200));
  p.Set('M', main);
  p.Set('L', Lighten(main, 0.28f));
  p.Set('m', Darken(main, 0.35f));
  p.Set('A', RGB(255, 224, 138));
  p.Set('a', RGB(170, 130, 80));
  p.Set('B', RGB(62, 42, 32));
  p.Set('b', RGB(40, 26, 20));
  p.Set('D', dark);
  p.Set('d', Darken(dark, 0.25f));
  p.Set('W', RGB(220, 210, 190));
  p.Set('w', RGB(110, 96, 78));
  return p;
}

const char* HeroStyle(HeroId hero) {
  switch (hero) {
    case HeroId::Samurai: return "Wide arcs, steady control";
    case HeroId::Shinobi: return "Burst mobility, crit pressure";
    case HeroId::Shrine:  return "Sustain, zoning, recovery";
  }
  return "";
}

const char* HeroSummary(HeroId hero) {
  switch (hero) {
    case HeroId::Samurai: return "Reliable for first clears and crowd control.";
    case HeroId::Shinobi: return "Rewards aggression and clean repositioning.";
    case HeroId::Shrine:  return "Safer runs with healing and tempo resets.";
  }
  return "";
}

const char* HeroKey(HeroId hero) {
  switch (hero) {
    case HeroId::Samurai: return "1 - Vanguard";
    case HeroId::Shinobi: return "2 - Assassin";
    case HeroId::Shrine:  return "3 - Mystic";
  }
  return "";
}

COLORREF StageAccent(int stageIndex) {
  switch (stageIndex) {
    case 0: return RGB(99, 198, 187);
    case 1: return RGB(240, 107, 114);
    default: return RGB(131, 214, 255);
  }
}

void DrawStoneTile(HDC dc, int sx, int sy, COLORREF base, COLORREF highlight, COLORREF shadow, unsigned char variant) {
  FillRectRaw(dc, sx, sy, kTileSize, kTileSize, base);
  FillRectRaw(dc, sx, sy, kTileSize, 2, highlight);
  FillRectRaw(dc, sx, sy, 2, kTileSize, Lighten(base, 0.10f));
  FillRectRaw(dc, sx, sy + kTileSize - 2, kTileSize, 2, shadow);
  FillRectRaw(dc, sx + kTileSize - 2, sy, 2, kTileSize, Darken(base, 0.25f));
  switch (variant % 4) {
    case 0:
      FillRectRaw(dc, sx + 6, sy + 10, 4, 2, Darken(base, 0.25f));
      FillRectRaw(dc, sx + 14, sy + 16, 6, 2, Darken(base, 0.20f));
      break;
    case 1:
      FillRectRaw(dc, sx + 4, sy + 6, 2, 6, Darken(base, 0.28f));
      FillRectRaw(dc, sx + 16, sy + 12, 3, 3, Darken(base, 0.22f));
      break;
    case 2:
      FillRectRaw(dc, sx + 8, sy + 8, 3, 3, Lighten(base, 0.15f));
      FillRectRaw(dc, sx + 14, sy + 18, 4, 2, Darken(base, 0.24f));
      break;
    case 3:
      FillRectRaw(dc, sx + 5, sy + 14, 6, 2, Darken(base, 0.26f));
      FillRectRaw(dc, sx + 14, sy + 6, 3, 2, Lighten(base, 0.10f));
      break;
  }
}

void DrawPlatformTile(HDC dc, int sx, int sy, COLORREF wood, COLORREF dark) {
  FillRectRaw(dc, sx, sy, kTileSize, 6, wood);
  FillRectRaw(dc, sx, sy, kTileSize, 2, Lighten(wood, 0.25f));
  FillRectRaw(dc, sx, sy + 4, kTileSize, 2, dark);
  FillRectRaw(dc, sx + 2, sy + 6, 2, 4, dark);
  FillRectRaw(dc, sx + kTileSize - 4, sy + 6, 2, 4, dark);
}

void DrawTorchAt(HDC dc, int sx, int sy, float elapsed, int idx) {
  FillRectRaw(dc, sx - 2, sy, 4, 14, RGB(110, 78, 42));
  FillRectRaw(dc, sx + 0, sy, 2, 14, RGB(72, 50, 30));
  FillRectRaw(dc, sx - 5, sy - 2, 12, 3, RGB(86, 64, 38));
  const int frame = (static_cast<int>(elapsed * 12.0f) + idx) % 3;
  const int by = sy - 12;
  const COLORREF hot = RGB(255, 224, 138);
  const COLORREF mid = RGB(255, 170, 68);
  const COLORREF low = RGB(210, 88, 40);
  switch (frame) {
    case 0:
      FillRectRaw(dc, sx - 3, by + 6, 10, 4, low);
      FillRectRaw(dc, sx - 2, by + 3, 8, 4, mid);
      FillRectRaw(dc, sx - 1, by, 6, 4, hot);
      FillRectRaw(dc, sx + 1, by - 2, 2, 2, RGB(255, 250, 210));
      break;
    case 1:
      FillRectRaw(dc, sx - 4, by + 6, 12, 4, low);
      FillRectRaw(dc, sx - 2, by + 2, 8, 5, mid);
      FillRectRaw(dc, sx - 1, by - 1, 6, 4, hot);
      FillRectRaw(dc, sx + 1, by - 4, 2, 3, RGB(255, 250, 210));
      break;
    case 2:
      FillRectRaw(dc, sx - 3, by + 6, 10, 4, low);
      FillRectRaw(dc, sx - 3, by + 2, 10, 4, mid);
      FillRectRaw(dc, sx,     by, 4, 3, hot);
      FillRectRaw(dc, sx + 1, by - 2, 2, 2, RGB(255, 250, 210));
      break;
  }
  HBRUSH brush = CreateSolidBrush(RGB(60, 40, 20));
  HPEN pen = CreatePen(PS_SOLID, 1, RGB(60, 40, 20));
  HGDIOBJ ob = SelectObject(dc, brush);
  HGDIOBJ op = SelectObject(dc, pen);
  Ellipse(dc, sx - 14, by - 12, sx + 18, by + 16);
  SelectObject(dc, op);
  SelectObject(dc, ob);
  DeleteObject(pen);
  DeleteObject(brush);
}

enum class SpriteDir { Right, Left };

SpriteDir FacingToDir(float facingX) {
  return facingX >= 0.0f ? SpriteDir::Right : SpriteDir::Left;
}

void DrawHeroSprite(HDC dc, const HeroTemplate& hero, HeroId heroId, int sx, int sy,
                    SpriteDir dir, float velocityY, bool grounded,
                    float runT, bool attacking, bool dashing, bool hit, float elapsed) {
  const Palette p = BuildHeroPalette(heroId, hero, attacking, hit);
  const int scale = 3;
  const int cols = attacking ? 16 : 12;
  const int rows = 16;
  const int originX = sx - (cols / 2) * scale;
  const int originY = sy - rows * scale;

  FillEllipseSoft(dc, sx, sy - 1, 22, 4, RGB(20, 14, 28));

  const char* const* frame = kHeroIdle;
  bool flip = (dir == SpriteDir::Left);
  if (attacking) {
    frame = kHeroAttackSide;
  } else if (!grounded) {
    frame = (velocityY < 0.0f) ? kHeroJump : kHeroFall;
  } else {
    const int phase = static_cast<int>(runT * 8.0f) % 4;
    switch (phase) {
      case 0: frame = kHeroIdle; break;
      case 1: frame = kHeroRunA; break;
      case 2: frame = kHeroIdle; break;
      case 3: frame = kHeroRunB; break;
    }
  }

  DrawSpriteMask(dc, originX, originY, scale, frame, rows, p, flip);

  if (dashing) {
    for (int i = 1; i <= 4; ++i) {
      const int s = scale;
      FillRectRaw(dc, sx - (dir == SpriteDir::Right ? i * 8 : -i * 8 + 4) - s,
                  sy - 18 - s,
                  s * 3, s, MixColor(hero.accent, RGB(14, 11, 25), 0.5f + i * 0.12f));
    }
  }
}

void DrawEnemySprite(HDC dc, const Enemy& enemy, int sx, int sy, float elapsed) {
  const EnemyTemplate& data = EnemyData(enemy.kind);
  const Palette p = BuildEnemyPalette(enemy, data);

  int scale = 3;
  const char* const* frameA = nullptr;
  const char* const* frameB = nullptr;
  int cols = 12;
  int rows = 14;

  int drawSy = sy;
  switch (enemy.kind) {
    case EnemyKind::Raider:
      frameA = kRaiderIdle; frameB = kRaiderWalk; cols = 12; rows = 14; break;
    case EnemyKind::Shade:
      frameA = kShadeIdle;  frameB = kShadeIdleB; cols = 12; rows = 14;
      drawSy += static_cast<int>(std::sin(elapsed * 2.4f + enemy.pos.x * 0.02f) * 4.0f);
      break;
    case EnemyKind::Archer:
      frameA = kArcherIdle; frameB = kArcherIdle; cols = 12; rows = 14; break;
    case EnemyKind::Brute:
      frameA = kBruteIdle;  frameB = kBruteIdle;  cols = 14; rows = 15; scale = 4; break;
    case EnemyKind::Boss:
      frameA = kBossIdle;   frameB = kBossIdle;   cols = 16; rows = 18; scale = 4; break;
  }

  if (enemy.kind != EnemyKind::Shade) {
    FillEllipseSoft(dc, sx, sy - 1, (cols / 2) * scale - 2, scale + 1, RGB(20, 14, 28));
  }

  const int originX = sx - (cols / 2) * scale;
  const int originY = drawSy - rows * scale;

  const int walkPhase = (std::fabs(enemy.velocityX) > 20.0f) ? static_cast<int>(elapsed * 10.0f) & 1 : 0;
  const char* const* frame = walkPhase ? frameB : frameA;
  const bool flip = enemy.facing < 0;
  DrawSpriteMask(dc, originX, originY, scale, frame, rows, p, flip);

  if (enemy.kind == EnemyKind::Boss) {
    const float pulse = 0.5f + 0.5f * std::sin(elapsed * 3.5f);
    const int glowR = static_cast<int>(30 + pulse * 6.0f);
    HPEN pen = CreatePen(PS_SOLID, 2, MixColor(RGB(240, 107, 114), RGB(255, 224, 138), pulse));
    HGDIOBJ oldPen = SelectObject(dc, pen);
    HGDIOBJ oldBrush = SelectObject(dc, GetStockObject(HOLLOW_BRUSH));
    Ellipse(dc, sx - glowR, drawSy - rows * scale / 2 - glowR,
            sx + glowR, drawSy - rows * scale / 2 + glowR);
    SelectObject(dc, oldBrush);
    SelectObject(dc, oldPen);
    DeleteObject(pen);
  }
}

void DrawPickupSprite(HDC dc, const Pickup& pickup, int sx, int sy, float elapsed) {
  const int scale = 3;
  const int originX = sx - 4 * scale;
  const int originY = sy - 4 * scale;

  const COLORREF glowCol = pickup.kind == PickupKind::Health ? RGB(240, 107, 114)
                         : pickup.kind == PickupKind::Stamina ? RGB(99, 198, 187)
                         : RGB(255, 224, 138);
  const int radius = 13 + static_cast<int>(std::sin(elapsed * 4.0f) * 2.0f);
  HBRUSH brush = CreateSolidBrush(MixColor(glowCol, RGB(14, 11, 25), 0.75f));
  HPEN pen = CreatePen(PS_SOLID, 1, MixColor(glowCol, RGB(14, 11, 25), 0.6f));
  HGDIOBJ ob = SelectObject(dc, brush);
  HGDIOBJ op = SelectObject(dc, pen);
  Ellipse(dc, sx - radius, sy - 6 - radius / 2, sx + radius, sy - 6 + radius / 2);
  SelectObject(dc, op);
  SelectObject(dc, ob);
  DeleteObject(pen);
  DeleteObject(brush);

  if (pickup.kind == PickupKind::Health) {
    PixelRectRaw(dc, originX, originY, 1, 1, 2, 2, scale, RGB(120, 32, 42));
    PixelRectRaw(dc, originX, originY, 5, 1, 2, 2, scale, RGB(120, 32, 42));
    PixelRectRaw(dc, originX, originY, 0, 3, 8, 1, scale, RGB(240, 107, 114));
    PixelRectRaw(dc, originX, originY, 1, 4, 6, 1, scale, RGB(240, 107, 114));
    PixelRectRaw(dc, originX, originY, 2, 5, 4, 1, scale, RGB(190, 58, 72));
    PixelRectRaw(dc, originX, originY, 3, 6, 2, 1, scale, RGB(160, 38, 52));
    PixelRectRaw(dc, originX, originY, 1, 1, 1, 1, scale, RGB(255, 180, 190));
  } else if (pickup.kind == PickupKind::Stamina) {
    PixelRectRaw(dc, originX, originY, 3, 0, 2, 1, scale, RGB(180, 160, 110));
    PixelRectRaw(dc, originX, originY, 2, 1, 4, 1, scale, RGB(190, 172, 120));
    PixelRectRaw(dc, originX, originY, 1, 2, 6, 2, scale, RGB(99, 198, 187));
    PixelRectRaw(dc, originX, originY, 2, 4, 4, 2, scale, RGB(131, 214, 255));
    PixelRectRaw(dc, originX, originY, 3, 6, 2, 1, scale, RGB(69, 148, 147));
  } else {
    PixelRectRaw(dc, originX, originY, 3, 0, 2, 1, scale, RGB(255, 240, 160));
    PixelRectRaw(dc, originX, originY, 2, 1, 4, 2, scale, RGB(255, 200, 88));
    PixelRectRaw(dc, originX, originY, 1, 3, 6, 2, scale, RGB(255, 170, 60));
    PixelRectRaw(dc, originX, originY, 2, 5, 4, 1, scale, RGB(200, 110, 38));
    PixelRectRaw(dc, originX, originY, 3, 6, 2, 1, scale, RGB(140, 70, 28));
  }
}

void DrawProjectileSprite(HDC dc, const Projectile& projectile, int sx, int sy, float cameraX, float cameraY) {
  const int scale = projectile.radius >= 7.0f ? 3 : 2;
  const int originX = sx - 2 * scale;
  const int originY = sy - 2 * scale;

  for (int i = 1; i <= 3; ++i) {
    const Vec2 back = {projectile.pos.x - projectile.vel.x * 0.02f * i,
                       projectile.pos.y - projectile.vel.y * 0.02f * i};
    const int tx = static_cast<int>(back.x - cameraX);
    const int ty = static_cast<int>(back.y - cameraY);
    FillRectRaw(dc, tx - scale, ty - scale, 2 * scale, 2 * scale,
                MixColor(projectile.color, RGB(14, 11, 25), 0.35f + i * 0.15f));
  }

  PixelRectRaw(dc, originX, originY, 1, 0, 2, 1, scale, projectile.color);
  PixelRectRaw(dc, originX, originY, 0, 1, 4, 2, scale, MixColor(projectile.color, RGB(245, 238, 216), 0.2f));
  PixelRectRaw(dc, originX, originY, 1, 3, 2, 1, scale, projectile.color);
}

void DrawHeartIcon(HDC dc, int x, int y) {
  const int s = 2;
  FillRectRaw(dc, x + s, y, s, s, RGB(240, 107, 114));
  FillRectRaw(dc, x + 4 * s, y, s, s, RGB(240, 107, 114));
  FillRectRaw(dc, x, y + s, 6 * s, s, RGB(240, 107, 114));
  FillRectRaw(dc, x + s, y + 2 * s, 4 * s, s, RGB(190, 58, 72));
  FillRectRaw(dc, x + 2 * s, y + 3 * s, 2 * s, s, RGB(140, 30, 48));
}

void DrawFlaskIcon(HDC dc, int x, int y) {
  const int s = 2;
  FillRectRaw(dc, x + 2 * s, y, 2 * s, s, RGB(180, 160, 110));
  FillRectRaw(dc, x + s, y + s, 4 * s, s, RGB(99, 198, 187));
  FillRectRaw(dc, x, y + 2 * s, 6 * s, 2 * s, RGB(131, 214, 255));
}

void DrawRuneIcon(HDC dc, int x, int y) {
  const int s = 2;
  FillRectRaw(dc, x + 2 * s, y, 2 * s, s, RGB(131, 214, 255));
  FillRectRaw(dc, x + s, y + s, 4 * s, s, RGB(131, 214, 255));
  FillRectRaw(dc, x, y + 2 * s, 6 * s, s, RGB(99, 170, 230));
  FillRectRaw(dc, x + 2 * s, y + 3 * s, 2 * s, s, RGB(80, 130, 190));
}

void DrawUpgradeIcon(HDC dc, int x, int y, UpgradeKind kind, COLORREF accent) {
  const int s = 3;
  const COLORREF outline = Darken(accent, 0.45f);
  switch (kind) {
    case UpgradeKind::Vitality:
      FillRectRaw(dc, x + 1 * s, y, s, s, accent);
      FillRectRaw(dc, x + 4 * s, y, s, s, accent);
      FillRectRaw(dc, x, y + s, 6 * s, 2 * s, accent);
      FillRectRaw(dc, x + s, y + 3 * s, 4 * s, s, outline);
      FillRectRaw(dc, x + 2 * s, y + 4 * s, 2 * s, s, outline);
      break;
    case UpgradeKind::Precision:
      FillRectRaw(dc, x + 2 * s, y, s, 5 * s, accent);
      FillRectRaw(dc, x + s, y + 2 * s, 3 * s, s, accent);
      FillRectRaw(dc, x + 3 * s, y + 3 * s, 2 * s, s, outline);
      break;
    case UpgradeKind::Flow:
      FillRectRaw(dc, x + 1 * s, y, 3 * s, s, accent);
      FillRectRaw(dc, x, y + s, 5 * s, s, accent);
      FillRectRaw(dc, x + s, y + 2 * s, 3 * s, s, outline);
      FillRectRaw(dc, x + 2 * s, y + 3 * s, s, 2 * s, accent);
      break;
    case UpgradeKind::Resolve:
      FillRectRaw(dc, x + 1 * s, y, 3 * s, s, accent);
      FillRectRaw(dc, x, y + s, 5 * s, 2 * s, accent);
      FillRectRaw(dc, x + s, y + 3 * s, 3 * s, s, outline);
      FillRectRaw(dc, x + 2 * s, y + 4 * s, s, s, outline);
      break;
    case UpgradeKind::Arcana:
      FillRectRaw(dc, x + 2 * s, y, s, s, accent);
      FillRectRaw(dc, x + s, y + s, 3 * s, s, accent);
      FillRectRaw(dc, x, y + 2 * s, 5 * s, s, accent);
      FillRectRaw(dc, x + s, y + 3 * s, 3 * s, s, outline);
      FillRectRaw(dc, x + 2 * s, y + 4 * s, s, s, outline);
      break;
    case UpgradeKind::Guardian:
      FillRectRaw(dc, x + s, y, 3 * s, s, accent);
      FillRectRaw(dc, x, y + s, 5 * s, 2 * s, accent);
      FillRectRaw(dc, x + s, y + 3 * s, 3 * s, s, outline);
      FillRectRaw(dc, x + 2 * s, y + 4 * s, s, s, outline);
      break;
  }
}

void DrawMenuBadge(HDC dc, HeroId heroId, const HeroTemplate& hero, int centerX, int centerY, bool selected, float anim) {
  const COLORREF halo = MixColor(hero.accent, RGB(16, 12, 24), 0.78f);
  HBRUSH brush = CreateSolidBrush(halo);
  HPEN pen = CreatePen(PS_SOLID, 1, halo);
  HGDIOBJ ob = SelectObject(dc, brush);
  HGDIOBJ op = SelectObject(dc, pen);
  Ellipse(dc, centerX - 48, centerY - 48, centerX + 48, centerY + 48);
  SelectObject(dc, op);
  SelectObject(dc, ob);
  DeleteObject(pen);
  DeleteObject(brush);

  DrawHeroSprite(dc, hero, heroId, centerX, centerY + 32, SpriteDir::Right, 0.0f, true, anim, false, false, false, anim);
  HPEN fp = CreatePen(PS_SOLID, selected ? 2 : 1, selected ? hero.accent : RGB(88, 79, 65));
  HGDIOBJ oldPen2 = SelectObject(dc, fp);
  HGDIOBJ oldBrush2 = SelectObject(dc, GetStockObject(HOLLOW_BRUSH));
  Rectangle(dc, centerX - 46, centerY - 56, centerX + 46, centerY + 46);
  SelectObject(dc, oldBrush2);
  SelectObject(dc, oldPen2);
  DeleteObject(fp);
}

}

void GameApp::Render() {
  if (!backDc_) return;

  const StageDefinition& stage = CurrentStage();
  const int shake = static_cast<int>(std::max(0.0f, screenShake_));
  const int shakeX = (mode_ == GameMode::Playing && shake > 0) ? random_.RangeInt(-shake, shake) : 0;
  const int shakeY = (mode_ == GameMode::Playing && shake > 0) ? random_.RangeInt(-shake, shake) : 0;

  for (int i = 0; i < kWindowHeight; i += 2) {
    const float t = static_cast<float>(i) / static_cast<float>(kWindowHeight);
    FillRectColor(backDc_, 0, i, kWindowWidth, 2,
                  MixColor(stage.backgroundTop, stage.backgroundBottom, t));
  }

  if (mode_ == GameMode::Menu) {
    RenderMenu(backDc_);
  } else if (mode_ == GameMode::LevelUp) {
    RenderDungeon(backDc_, shakeX, shakeY);
    RenderWorld(backDc_, shakeX, shakeY);
    RenderHud(backDc_);
    RenderLevelUp(backDc_);
  } else {
    RenderDungeon(backDc_, shakeX, shakeY);
    RenderWorld(backDc_, shakeX, shakeY);
    RenderHud(backDc_);
    if (mode_ == GameMode::GameOver) {
      RenderEndScreen(backDc_, "Game Over", RGB(240, 107, 114));
    } else if (mode_ == GameMode::Victory) {
      RenderEndScreen(backDc_, "Victory", RGB(99, 198, 187));
    }
  }

  HDC windowDc = GetDC(hwnd_);
  BitBlt(windowDc, 0, 0, kWindowWidth, kWindowHeight, backDc_, 0, 0, SRCCOPY);
  ReleaseDC(hwnd_, windowDc);
}

void GameApp::RenderMenu(HDC dc) {
  const HeroTemplate& selected = HeroData(selectedHero_);

  FillRectColor(dc, 56, 48, 848, 504, RGB(13, 11, 22));
  StrokeRectColor(dc, 56, 48, 848, 504, RGB(214, 183, 116), 3);
  FillRectColor(dc, 56, 48, 848, 78, MixColor(selected.accent, RGB(18, 13, 31), 0.82f));

  DrawTextLine(dc, 480, 64, "SAMURAI SIEGE", fontTitle_, RGB(245, 238, 216), TA_CENTER);
  DrawTextLine(dc, 480, 102, "Dungeon crawl edition", fontBody_, RGB(232, 220, 196), TA_CENTER);
  DrawTextLine(dc, 480, 128, "Click a hero or press 1 / 2 / 3 and press Enter.", fontSmall_, RGB(190, 174, 134), TA_CENTER);

  const HeroId heroes[3] = {HeroId::Samurai, HeroId::Shinobi, HeroId::Shrine};
  for (int i = 0; i < 3; ++i) {
    const HeroId heroId = heroes[i];
    const HeroTemplate& hero = HeroData(heroId);
    const bool selectedCard = selectedHero_ == heroId;
    const int x = 92 + i * 258;
    const int y = 182;
    const int w = 220;
    const int h = 238;

    FillRectColor(dc, x, y, w, h, selectedCard ? MixColor(hero.primary, RGB(20, 18, 31), 0.90f) : RGB(18, 15, 28));
    StrokeRectColor(dc, x, y, w, h, selectedCard ? hero.accent : RGB(88, 79, 65), selectedCard ? 3 : 2);
    FillRectColor(dc, x, y, w, 18, MixColor(hero.accent, RGB(14, 11, 25), 0.28f));

    DrawMenuBadge(dc, heroId, hero, x + w / 2, y + 70, selectedCard, elapsed_);
    DrawTextLine(dc, x + w / 2, y + 138, hero.name, fontBody_, RGB(245, 238, 216), TA_CENTER);
    DrawTextLine(dc, x + w / 2, y + 164, HeroStyle(heroId), fontSmall_, hero.accent, TA_CENTER);
    DrawTextLine(dc, x + w / 2, y + 188, std::string("Skill: ") + hero.abilityName, fontSmall_, RGB(214, 183, 116), TA_CENTER);

    DrawBar(dc, x + 20, y + 214, 180, 8, hero.maxHp, 140.0f, RGB(240, 107, 114), RGB(46, 20, 26), RGB(18, 13, 31));
    DrawBar(dc, x + 20, y + 232, 180, 8, hero.maxStamina, 140.0f, RGB(99, 198, 187), RGB(20, 40, 40), RGB(18, 13, 31));
    DrawTextLine(dc, x + w / 2, y + 252, HeroKey(heroId), fontSmall_, selectedCard ? RGB(255, 224, 138) : RGB(190, 174, 134), TA_CENTER);
  }

  FillRectColor(dc, 92, 442, 744, 76, RGB(19, 15, 29));
  StrokeRectColor(dc, 92, 442, 744, 76, selected.accent, 2);
  DrawTextLine(dc, 116, 456, std::string("Selected: ") + selected.name, fontBody_, RGB(245, 238, 216));
  DrawTextLine(dc, 116, 482, HeroSummary(selectedHero_), fontSmall_, RGB(206, 197, 171));
  DrawTextLine(dc, 820, 456, "Click here or Enter to start", fontBody_, RGB(255, 224, 138), TA_RIGHT);
  DrawTextLine(dc, 820, 482, "Best score " + std::to_string(bestScore_), fontSmall_, selected.accent, TA_RIGHT);

  DrawTextLine(dc, 480, 530, "WASD move | W/Space jump | J light | K heavy | L ability | Shift dash | F parry", fontSmall_, RGB(190, 174, 134), TA_CENTER);
}

void GameApp::RenderDungeon(HDC dc, int shakeX, int shakeY) {
  const int parallaxOffsetX = static_cast<int>(-cameraX_ * 0.25f);
  const int parallaxOffsetY = static_cast<int>(-cameraY_ * 0.25f);
  for (int r = 0; r < kWindowHeight; r += 16) {
    const float t = static_cast<float>(r) / static_cast<float>(kWindowHeight);
    const COLORREF c = MixColor(RGB(22, 18, 34), RGB(12, 10, 20), t);
    FillRectColor(dc, 0, r, kWindowWidth, 16, c);
  }
  for (int i = 0; i < 14; ++i) {
    const int bx = (i * 120 + parallaxOffsetX) % (kWindowWidth + 200) - 100;
    const int by = 40 + (i % 3) * 50 + parallaxOffsetY;
    const int h = 50 + (i % 5) * 12;
    FillRectColor(dc, bx, by, 10, h, RGB(18, 14, 28));
    FillRectColor(dc, bx + 2, by, 6, h, RGB(26, 20, 40));
    FillRectColor(dc, bx - 2, by + h - 4, 14, 4, RGB(18, 14, 28));
  }
  for (int i = 0; i < 8; ++i) {
    const int bx = (i * 200 + parallaxOffsetX) % (kWindowWidth + 300) - 150;
    const int by = 140 + (i % 2) * 40 + parallaxOffsetY;
    DrawTorchAt(dc, bx, by, elapsed_ + i * 0.3f, i);
  }

  const int startCol = std::max(0, static_cast<int>(cameraX_ / kTileSize) - 1);
  const int startRow = std::max(0, static_cast<int>(cameraY_ / kTileSize) - 1);
  const int endCol = std::min(kMapCols, startCol + kWindowWidth / kTileSize + 3);
  const int endRow = std::min(kMapRows, startRow + kWindowHeight / kTileSize + 3);

  const COLORREF stoneBase = RGB(58, 46, 70);
  const COLORREF stoneHi = RGB(92, 76, 108);
  const COLORREF stoneLo = RGB(28, 22, 40);
  const COLORREF wood = RGB(120, 78, 44);
  const COLORREF woodDark = RGB(52, 32, 20);

  for (int r = startRow; r < endRow; ++r) {
    for (int c = startCol; c < endCol; ++c) {
      const Tile& t = world_.At(c, r);
      const int sx = c * kTileSize - static_cast<int>(cameraX_) + shakeX;
      const int sy = r * kTileSize - static_cast<int>(cameraY_) + shakeY;
      if (t.kind == TileKind::Solid) {
        DrawStoneTile(dc, sx, sy, stoneBase, stoneHi, stoneLo, t.variant);
        if (world_.Inside(c, r - 1) && world_.At(c, r - 1).kind == TileKind::Empty) {
          FillRectColor(dc, sx, sy, kTileSize, 3, RGB(120, 90, 140));
          FillRectColor(dc, sx, sy + 3, kTileSize, 1, RGB(70, 54, 90));
          if (t.variant == 0) {
            FillRectColor(dc, sx + 4, sy - 2, 3, 2, RGB(96, 130, 70));
            FillRectColor(dc, sx + 16, sy - 2, 2, 2, RGB(96, 130, 70));
          }
        }
      } else if (t.kind == TileKind::Platform) {
        DrawPlatformTile(dc, sx, sy, wood, woodDark);
      }
    }
  }

  for (int r = startRow; r < endRow; ++r) {
    for (int c = startCol; c < endCol; ++c) {
      if (world_.IsSolidAt(c, r)) continue;
      if (world_.IsSolidAt(c, r + 1) && (c % 8) == 3 && (r % 6) == 0) {
        const int sx = c * kTileSize - static_cast<int>(cameraX_) + shakeX + kTileSize / 2;
        const int sy = r * kTileSize - static_cast<int>(cameraY_) + shakeY + 6;
        DrawTorchAt(dc, sx, sy, elapsed_ + c * 0.1f, c);
      }
    }
  }
}

void GameApp::RenderWorld(HDC dc, int shakeX, int shakeY) {
  for (const Pickup& pickup : pickups_) {
    const int yBob = static_cast<int>(std::sin(pickup.bob) * 2.0f);
    const int sx = WorldToScreenX(pickup.pos.x) + shakeX;
    const int sy = WorldToScreenY(pickup.pos.y) + shakeY + yBob;
    DrawPickupSprite(dc, pickup, sx, sy, elapsed_);
  }

  for (const Projectile& projectile : projectiles_) {
    const int sx = WorldToScreenX(projectile.pos.x) + shakeX;
    const int sy = WorldToScreenY(projectile.pos.y) + shakeY;
    DrawProjectileSprite(dc, projectile, sx, sy, cameraX_, cameraY_);
  }

  for (const Enemy& enemy : enemies_) {
    if (enemy.dead) continue;
    const int sx = WorldToScreenX(enemy.pos.x) + shakeX;
    const int sy = WorldToScreenY(enemy.pos.y) + shakeY;
    DrawEnemySprite(dc, enemy, sx, sy, elapsed_);

    const int barW = enemy.kind == EnemyKind::Boss ? 120 : 42;
    DrawBar(dc, sx - barW / 2, sy - static_cast<int>(enemy.height) - 16,
            barW, 5, enemy.hp, enemy.maxHp, RGB(240, 107, 114), RGB(36, 20, 26), RGB(18, 13, 31));

    if (enemy.attackTimer > enemy.windup * 0.45f) {
      const int dotR = 3 + static_cast<int>(std::sin(elapsed_ * 14.0f) * 1.0f);
      HBRUSH brush = CreateSolidBrush(RGB(240, 107, 114));
      HPEN pen = CreatePen(PS_SOLID, 1, RGB(240, 107, 114));
      HGDIOBJ ob = SelectObject(dc, brush);
      HGDIOBJ op = SelectObject(dc, pen);
      Ellipse(dc, sx - dotR, sy - static_cast<int>(enemy.height) - 28 - dotR,
              sx + dotR, sy - static_cast<int>(enemy.height) - 28 + dotR);
      SelectObject(dc, op);
      SelectObject(dc, ob);
      DeleteObject(pen);
      DeleteObject(brush);
    }

    if (enemy.kind == EnemyKind::Boss) {
      DrawTextLine(dc, sx, sy - static_cast<int>(enemy.height) - 30, "Warlord",
                   fontSmall_, RGB(245, 238, 216), TA_CENTER);
    }
  }

  const HeroTemplate& hero = HeroData(player_.hero);
  const int sx = WorldToScreenX(player_.pos.x) + shakeX;
  const int sy = WorldToScreenY(player_.pos.y) + shakeY;

  const SpriteDir dir = FacingToDir(player_.facing.x);
  const float runT = elapsed_ + std::fabs(player_.velocityX) * 0.001f;
  const bool attacking = player_.attackTimer > 0.0f;
  const bool dashing = player_.dashTimer > 0.0f;
  const bool hit = player_.hitFlash > 0.0f;

  DrawHeroSprite(dc, hero, player_.hero, sx, sy, dir, player_.velocityY, player_.grounded,
                 runT, attacking, dashing, hit, elapsed_);

  if (player_.parryTimer > 0.0f) {
    const float pulse = player_.parryTimer / std::max(player_.parryWindow, 0.001f);
    StrokeCircle(dc, sx, sy - static_cast<int>(player_.height * 0.5f),
                 static_cast<int>(22 + (1.0f - pulse) * 6.0f),
                 RGB(99, 198, 187), 2);
  }

  for (const Particle& particle : particles_) {
    const float alpha = Clamp(particle.life / std::max(particle.maxLife, 0.001f), 0.0f, 1.0f);
    const int s = static_cast<int>(std::max(2.0f, particle.size * alpha));
    const COLORREF c = MixColor(RGB(14, 11, 25), particle.color, alpha);
    const int px = WorldToScreenX(particle.pos.x) + shakeX - s / 2;
    const int py = WorldToScreenY(particle.pos.y) + shakeY - s / 2;
    FillRectColor(dc, px, py, s, s, c);
  }
}

void GameApp::RenderHud(HDC dc) {
  const HeroTemplate& hero = HeroData(player_.hero);

  FillRectColor(dc, 18, 14, 924, 64, RGB(17, 13, 28));
  StrokeRectColor(dc, 18, 14, 924, 64, RGB(214, 183, 116), 2);
  FillRectColor(dc, 20, 16, 920, 2, Lighten(RGB(17, 13, 28), 0.2f));

  DrawHeartIcon(dc, 24, 28);
  DrawFlaskIcon(dc, 24, 48);
  DrawRuneIcon(dc, 510, 48);

  DrawBar(dc, 44, 36, 220, 14, player_.hp, player_.maxHp, RGB(240, 107, 114), RGB(46, 20, 26), RGB(18, 13, 31));
  DrawBar(dc, 280, 36, 220, 14, player_.stamina, player_.maxStamina,
          player_.stamina <= 0.0f ? RGB(200, 80, 90) : RGB(99, 198, 187),
          RGB(20, 40, 40), RGB(18, 13, 31));
  DrawBar(dc, 528, 36, 150, 14, player_.xp, player_.xpToNext, RGB(131, 214, 255), RGB(23, 31, 45), RGB(18, 13, 31));

  DrawTextLine(dc, 44, 19, std::string(hero.name) + "  |  " + hero.abilityName, fontSmall_, RGB(245, 238, 216));
  DrawTextLine(dc, 700, 19, std::string("Stage: ") + CurrentStage().name, fontSmall_, RGB(214, 183, 116));

  std::ostringstream info;
  info << "Score " << score_ << "   Lv " << player_.level
       << "   Combo x" << static_cast<int>(comboMultiplier_ * 10.0f) / 10.0f
       << "   Ember " << player_.ember;
  DrawTextLine(dc, 700, 40, info.str(), fontSmall_, hero.accent);

  auto drawChip = [&](int x, int y, const char* label, float cd, COLORREF color) {
    const bool ready = cd <= 0.0f;
    FillRectColor(dc, x, y, 76, 18, ready ? MixColor(color, RGB(14, 11, 25), 0.5f) : RGB(30, 22, 40));
    StrokeRectColor(dc, x, y, 76, 18, ready ? color : RGB(80, 64, 90), 1);
    std::string text = label;
    text += ready ? " rdy" : (std::string(" ") + std::to_string(static_cast<int>(std::ceil(cd))));
    DrawTextLine(dc, x + 8, y + 2, text, fontSmall_, ready ? RGB(245, 238, 216) : RGB(160, 150, 140));
  };
  drawChip(28, 562, "L ability", player_.abilityCooldownLeft, RGB(204, 191, 255));
  drawChip(112, 562, "Sh dash", player_.dashCooldownLeft, RGB(131, 214, 255));
  drawChip(196, 562, "F parry", player_.parryTimer > 0.0f ? 0.0f : 0.01f, RGB(99, 198, 187));
  drawChip(280, 562, "K heavy", player_.heavyCooldownLeft, RGB(255, 224, 138));

  DrawTextLine(dc, 940, 563, "WASD | W jump | J light | K heavy | S drop | F2 autoplay", fontSmall_, RGB(190, 174, 134), TA_RIGHT);

  if (autoplay_.Active()) {
    const float pulse = 0.7f + 0.3f * std::sin(elapsed_ * 4.0f);
    const COLORREF c = MixColor(RGB(255, 224, 138), RGB(255, 255, 255), pulse * 0.3f);
    FillRectColor(dc, kWindowWidth - 150, 86, 130, 22, RGB(30, 24, 12));
    StrokeRectColor(dc, kWindowWidth - 150, 86, 130, 22, RGB(255, 224, 138), 1);
    DrawTextLine(dc, kWindowWidth - 85, 90, "AUTOPLAY ON", fontSmall_, c, TA_CENTER);
  }

  if (bannerTimer_ > 0.0f) {
    FillRectColor(dc, 256, 84, 448, 40, MixColor(RGB(18, 13, 31), hero.accent, 0.1f));
    StrokeRectColor(dc, 256, 84, 448, 40, hero.accent, 1);
    DrawTextLine(dc, 480, 94, bannerText_, fontBody_, RGB(245, 238, 216), TA_CENTER);
  }

  if (player_.hp / std::max(player_.maxHp, 1.0f) < 0.30f && mode_ == GameMode::Playing) {
    const float pulse = 0.35f + 0.15f * std::sin(elapsed_ * 4.0f);
    const COLORREF red = MixColor(RGB(120, 20, 30), RGB(17, 13, 28), 1.0f - pulse);
    FillRectColor(dc, 0, 0, kWindowWidth, 6, red);
    FillRectColor(dc, 0, kWindowHeight - 6, kWindowWidth, 6, red);
    FillRectColor(dc, 0, 0, 6, kWindowHeight, red);
    FillRectColor(dc, kWindowWidth - 6, 0, 6, kWindowHeight, red);
  }
}

void GameApp::RenderLevelUp(HDC dc) {
  const HeroTemplate& hero = HeroData(player_.hero);

  for (int y = 0; y < kWindowHeight; y += 2) {
    FillRectColor(dc, 0, y, kWindowWidth, 1, RGB(10, 8, 18));
  }

  FillRectColor(dc, 38, 78, 884, 486, RGB(18, 13, 31));
  StrokeRectColor(dc, 38, 78, 884, 486, RGB(88, 79, 65), 1);
  FillRectColor(dc, 76, 118, 808, 338, RGB(18, 13, 31));
  StrokeRectColor(dc, 76, 118, 808, 338, hero.accent, 3);
  DrawTextLine(dc, 480, 144, "LEVEL UP", fontTitle_, RGB(245, 238, 216), TA_CENTER);
  DrawTextLine(dc, 480, 180, "Click a card or press 1 / 2 / 3.", fontBody_, RGB(190, 174, 134), TA_CENTER);
  DrawTextLine(dc, 480, 206, "Pending upgrades: " + std::to_string(player_.pendingLevels), fontSmall_, hero.accent, TA_CENTER);

  for (int i = 0; i < static_cast<int>(upgradeCards_.size()); ++i) {
    const UpgradeCard& card = upgradeCards_[i];
    const int x = 126 + i * 248;
    const int y = 236;
    const int w = 200;
    const int h = 164;

    FillRectColor(dc, x + 4, y + 6, w, h, RGB(8, 6, 14));
    FillRectColor(dc, x, y, w, h, RGB(24, 19, 37));
    StrokeRectColor(dc, x, y, w, h, card.accent, 2);
    FillRectColor(dc, x, y, w, 22, MixColor(card.accent, RGB(14, 11, 25), 0.30f));

    FillRectColor(dc, x + 78, y + 50, 44, 44, MixColor(card.accent, RGB(14, 11, 25), 0.55f));
    StrokeRectColor(dc, x + 78, y + 50, 44, 44, card.accent, 1);
    DrawUpgradeIcon(dc, x + 85, y + 56, card.kind, card.accent);

    DrawTextLine(dc, x + w / 2, y + 104, card.title, fontBody_, card.accent, TA_CENTER);
    DrawTextLine(dc, x + w / 2, y + 126, card.body, fontSmall_, RGB(245, 238, 216), TA_CENTER);
    DrawTextLine(dc, x + w / 2, y + 146, std::string("Press ") + std::to_string(i + 1), fontSmall_, RGB(190, 174, 134), TA_CENTER);
  }
}

void GameApp::RenderEndScreen(HDC dc, const char* title, COLORREF accent) {
  for (int y = 0; y < kWindowHeight; y += 2) {
    FillRectColor(dc, 0, y, kWindowWidth, 1, RGB(8, 6, 16));
  }

  FillRectColor(dc, 274, 154, 412, 244, RGB(18, 13, 31));
  StrokeRectColor(dc, 274, 154, 412, 244, accent, 3);
  StrokeCircle(dc, 480, 214, 54, accent, 2);

  DrawTextLine(dc, 480, 182, title, fontTitle_, accent, TA_CENTER);

  std::ostringstream scoreLine;
  scoreLine << "Final score " << score_;
  DrawTextLine(dc, 480, 252, scoreLine.str(), fontBody_, RGB(245, 238, 216), TA_CENTER);

  std::ostringstream progressLine;
  progressLine << "Hero level " << player_.level << "   Best " << bestScore_;
  DrawTextLine(dc, 480, 284, progressLine.str(), fontBody_, RGB(190, 174, 134), TA_CENTER);

  std::ostringstream emberLine;
  emberLine << "Embers gathered " << player_.ember;
  DrawTextLine(dc, 480, 314, emberLine.str(), fontSmall_, RGB(214, 183, 116), TA_CENTER);
  DrawTextLine(dc, 480, 352, "Click anywhere or press Enter to return to the menu.", fontBody_, RGB(255, 207, 150), TA_CENTER);
}

void GameApp::DrawTextLine(HDC dc, int x, int y, const std::string& text, HFONT font, COLORREF color, UINT align) {
  SelectObject(dc, font);
  SetBkMode(dc, TRANSPARENT);
  SetTextAlign(dc, align | TA_TOP);
  SetTextColor(dc, RGB(12, 10, 18));
  TextOutA(dc, x + 2, y + 2, text.c_str(), static_cast<int>(text.size()));
  SetTextColor(dc, color);
  TextOutA(dc, x, y, text.c_str(), static_cast<int>(text.size()));
}

void GameApp::FillRectColor(HDC dc, int x, int y, int w, int h, COLORREF color) {
  if (w <= 0 || h <= 0) return;
  RECT rect = {x, y, x + w, y + h};
  HBRUSH brush = CreateSolidBrush(color);
  FillRect(dc, &rect, brush);
  DeleteObject(brush);
}

void GameApp::StrokeRectColor(HDC dc, int x, int y, int w, int h, COLORREF color, int penWidth) {
  HPEN pen = CreatePen(PS_SOLID, penWidth, color);
  HGDIOBJ oldPen = SelectObject(dc, pen);
  HGDIOBJ oldBrush = SelectObject(dc, GetStockObject(HOLLOW_BRUSH));
  Rectangle(dc, x, y, x + w, y + h);
  SelectObject(dc, oldBrush);
  SelectObject(dc, oldPen);
  DeleteObject(pen);
}

void GameApp::StrokeCircle(HDC dc, int x, int y, int radius, COLORREF color, int penWidth) {
  HPEN pen = CreatePen(PS_SOLID, penWidth, color);
  HGDIOBJ oldPen = SelectObject(dc, pen);
  HGDIOBJ oldBrush = SelectObject(dc, GetStockObject(HOLLOW_BRUSH));
  Ellipse(dc, x - radius, y - radius, x + radius, y + radius);
  SelectObject(dc, oldBrush);
  SelectObject(dc, oldPen);
  DeleteObject(pen);
}

void GameApp::DrawBar(HDC dc, int x, int y, int w, int h, float value, float maxValue, COLORREF fill, COLORREF back, COLORREF border) {
  FillRectColor(dc, x, y, w, h, back);
  const float ratio = maxValue <= 0.0f ? 0.0f : Clamp(value / maxValue, 0.0f, 1.0f);
  const int fillW = static_cast<int>(w * ratio);
  FillRectColor(dc, x, y, fillW, h, fill);
  if (fillW > 2) {
    FillRectColor(dc, x + 1, y + 1, fillW - 2, 1, Lighten(fill, 0.35f));
  }
  StrokeRectColor(dc, x, y, w, h, border, 1);
  for (int i = 1; i < 5; ++i) {
    const int markerX = x + (w / 5) * i;
    FillRectColor(dc, markerX, y + 1, 1, std::max(1, h - 2), MixColor(border, RGB(245, 238, 216), 0.12f));
  }
}

}

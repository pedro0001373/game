#include "GameApp.h"

#include <cstdio>
#include <fstream>

namespace siege {

namespace {
constexpr const char* kWindowClassName = "SamuraiSiegeCppWindow";
}

bool GameApp::Create(HINSTANCE instance) {
  instance_ = instance;

  WNDCLASSA wc = {};
  wc.lpfnWndProc = &GameApp::WindowProc;
  wc.hInstance = instance_;
  wc.lpszClassName = kWindowClassName;
  wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
  wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);

  if (!RegisterClassA(&wc)) {
    return false;
  }

  const DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
  RECT rect = {0, 0, kWindowWidth, kWindowHeight};
  AdjustWindowRect(&rect, style, FALSE);
  const int winW = rect.right - rect.left;
  const int winH = rect.bottom - rect.top;
  const int screenW = GetSystemMetrics(SM_CXSCREEN);
  const int screenH = GetSystemMetrics(SM_CYSCREEN);
  const int winX = std::max(0, (screenW - winW) / 2);
  const int winY = std::max(0, (screenH - winH) / 2);

  hwnd_ = CreateWindowExA(
      0,
      wc.lpszClassName,
      "Samurai Siege - Dungeon",
      style,
      winX,
      winY,
      winW,
      winH,
      nullptr,
      nullptr,
      instance_,
      this);

  if (!hwnd_) {
    return false;
  }

  fontTitle_ = CreateFontA(34, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                           OUT_OUTLINE_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                           FF_DONTCARE, "Palatino Linotype");
  fontBody_ = CreateFontA(19, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                          OUT_OUTLINE_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                          FF_DONTCARE, "Trebuchet MS");
  fontSmall_ = CreateFontA(14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                           OUT_OUTLINE_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                           FF_DONTCARE, "Consolas");

  CreateBackbuffer();
  LoadSave();

  ShowWindow(hwnd_, SW_SHOW);
  UpdateWindow(hwnd_);
  SetForegroundWindow(hwnd_);
  SetFocus(hwnd_);
  windowActive_ = true;
  return true;
}

void GameApp::Cleanup() {
  SaveBestScore();
  if (fontSmall_) DeleteObject(fontSmall_);
  if (fontBody_) DeleteObject(fontBody_);
  if (fontTitle_) DeleteObject(fontTitle_);
  if (backDc_ && oldBackBitmap_) {
    SelectObject(backDc_, oldBackBitmap_);
    oldBackBitmap_ = nullptr;
  }
  if (backBitmap_) DeleteObject(backBitmap_);
  if (backDc_) DeleteDC(backDc_);
  fontSmall_ = nullptr;
  fontBody_ = nullptr;
  fontTitle_ = nullptr;
  backBitmap_ = nullptr;
  backDc_ = nullptr;
}

void GameApp::CreateBackbuffer() {
  if (!hwnd_) return;
  if (backDc_ && oldBackBitmap_) {
    SelectObject(backDc_, oldBackBitmap_);
    oldBackBitmap_ = nullptr;
  }
  if (backBitmap_) { DeleteObject(backBitmap_); backBitmap_ = nullptr; }
  if (backDc_) { DeleteDC(backDc_); backDc_ = nullptr; }

  HDC windowDc = GetDC(hwnd_);
  backDc_ = CreateCompatibleDC(windowDc);
  backBitmap_ = CreateCompatibleBitmap(windowDc, kWindowWidth, kWindowHeight);
  oldBackBitmap_ = SelectObject(backDc_, backBitmap_);
  ReleaseDC(hwnd_, windowDc);
}

void GameApp::LoadSave() {
  std::ifstream file(saveFile_);
  if (file) { file >> bestScore_; }
}

void GameApp::SaveBestScore() {
  std::ofstream file(saveFile_, std::ios::trunc);
  if (file) { file << bestScore_; }
}

void GameApp::PollInput() {
  if (!windowActive_) {
    keys_.fill(false);
    pressedKeys_.fill(false);
    mouseDown_ = false;
    mouseClicked_ = false;
  }
}

bool GameApp::PointInRect(int x, int y, int w, int h) const {
  return mousePos_.x >= x && mousePos_.x <= x + w &&
         mousePos_.y >= y && mousePos_.y <= y + h;
}

void GameApp::Update(float dt) {
  PollInput();
  dt = std::min(dt, 0.033f);
  elapsed_ += dt;

  if (autoplay_.Active()) {
    autoplay_.Step(*this, dt);
  }
  screenShake_ = std::max(0.0f, screenShake_ - dt * 18.0f);
  bannerTimer_ = std::max(0.0f, bannerTimer_ - dt);
  comboTimer_ = std::max(0.0f, comboTimer_ - dt);
  if (comboTimer_ <= 0.0f) {
    comboMultiplier_ = 1.0f;
  }

  switch (mode_) {
    case GameMode::Menu:
      UpdateMenu();
      break;
    case GameMode::Playing:
      UpdateGameplay(dt);
      break;
    case GameMode::LevelUp:
      if (Pressed('1')) PickLevelCard(0);
      if (Pressed('2')) PickLevelCard(1);
      if (Pressed('3')) PickLevelCard(2);
      if (MouseClicked()) {
        for (int i = 0; i < 3; ++i) {
          const int x = 126 + i * 248;
          if (PointInRect(x, 236, 200, 164)) PickLevelCard(i);
        }
      }
      break;
    case GameMode::GameOver:
    case GameMode::Victory:
      if (Pressed(VK_RETURN) || MouseClicked()) {
        stageIndex_ = 0;
        mode_ = GameMode::Menu;
      }
      break;
  }

  pressedKeys_.fill(false);
  mouseClicked_ = false;
}

void GameApp::UpdateMenu() {
  if (Pressed('1')) selectedHero_ = HeroId::Samurai;
  if (Pressed('2')) selectedHero_ = HeroId::Shinobi;
  if (Pressed('3')) selectedHero_ = HeroId::Shrine;
  if (MouseClicked()) {
    const HeroId heroes[3] = {HeroId::Samurai, HeroId::Shinobi, HeroId::Shrine};
    for (int i = 0; i < 3; ++i) {
      const int x = 92 + i * 258;
      if (PointInRect(x, 196, 220, 222)) selectedHero_ = heroes[i];
    }
    if (PointInRect(92, 442, 744, 76)) { StartRun(); return; }
  }
  if (Pressed(VK_RETURN)) StartRun();
}

void GameApp::StartRun() {
  enemies_.clear();
  projectiles_.clear();
  pickups_.clear();
  particles_.clear();
  upgradeCards_.clear();

  GenerateDungeon();

  stageIndex_ = 0;
  stageSpawned_ = 0;
  stageKills_ = 0;
  spawnTimer_ = 1.2f;
  bossSpawned_ = false;
  score_ = 0;
  comboMultiplier_ = 1.0f;
  comboTimer_ = 0.0f;
  bannerText_ = std::string(CurrentStage().name) + " - " + CurrentStage().subtitle;
  bannerTimer_ = 3.0f;
  ResetPlayerFromTemplate(selectedHero_);

  Vec2 floor = FindFloorNear(world_.spawnCol, world_.spawnRow);
  if (IsInsideWall(floor.x - player_.width * 0.5f, floor.y - player_.height, player_.width, player_.height)) {
    for (int c = 2; c < kMapCols - 2 && IsInsideWall(floor.x - player_.width * 0.5f, floor.y - player_.height, player_.width, player_.height); ++c) {
      for (int r = 2; r < kMapRows - 2; ++r) {
        if (world_.At(c, r).kind != TileKind::Empty) continue;
        if (world_.At(c, r - 1).kind == TileKind::Solid) continue;
        if (!world_.IsSolidAt(c, r + 1) && !world_.IsPlatformAt(c, r + 1)) continue;
        const float wx = c * kTileSize + kTileSize * 0.5f;
        const float wy = (r + 1) * kTileSize - 1.0f;
        if (!IsInsideWall(wx - player_.width * 0.5f, wy - player_.height, player_.width, player_.height)) {
          floor = {wx, wy};
          goto spawn_found;
        }
      }
    }
  }
spawn_found:
  player_.pos = floor;
  player_.velocityX = 0.0f;
  player_.velocityY = 0.0f;
  player_.grounded = true;

  cameraX_ = Clamp(player_.pos.x - kWindowWidth * 0.5f, 0.0f, static_cast<float>(kWorldPixelWidth - kWindowWidth));
  cameraY_ = Clamp(player_.pos.y - kWindowHeight * 0.65f, 0.0f, static_cast<float>(kWorldPixelHeight - kWindowHeight));

  mode_ = GameMode::Playing;
}

void GameApp::ResetPlayerFromTemplate(HeroId hero) {
  const HeroTemplate& data = HeroData(hero);
  player_ = {};
  player_.hero = hero;
  player_.facing = {1.0f, 0.0f};
  player_.dashDir = {1.0f, 0.0f};
  player_.width = 24.0f;
  player_.height = 40.0f;
  player_.radius = 18.0f;
  player_.maxHp = data.maxHp;
  player_.hp = data.maxHp;
  player_.maxStamina = data.maxStamina;
  player_.stamina = data.maxStamina;
  player_.staminaRegen = data.staminaRegen;
  player_.moveSpeed = data.moveSpeed;
  player_.attackDamage = data.attackDamage;
  player_.heavyDamage = data.heavyDamage;
  player_.attackRange = data.attackRange;
  player_.attackCooldown = data.attackCooldown;
  player_.heavyCooldown = data.heavyCooldown;
  player_.abilityCooldown = data.abilityCooldown;
  player_.critChance = data.critChance;
}

LRESULT CALLBACK GameApp::WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
  GameApp* app = nullptr;
  if (msg == WM_NCCREATE) {
    auto* create = reinterpret_cast<CREATESTRUCTA*>(lParam);
    app = reinterpret_cast<GameApp*>(create->lpCreateParams);
    SetWindowLongPtrA(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(app));
  } else {
    app = reinterpret_cast<GameApp*>(GetWindowLongPtrA(hwnd, GWLP_USERDATA));
  }

  switch (msg) {
    case WM_ERASEBKGND:
      return 1;
    case WM_ACTIVATE:
      if (app) {
        app->windowActive_ = LOWORD(wParam) != WA_INACTIVE;
        if (app->windowActive_) {
          SetFocus(hwnd);
        } else {
          app->keys_.fill(false);
          app->pressedKeys_.fill(false);
          app->mouseDown_ = false;
          app->mouseClicked_ = false;
        }
      }
      return 0;
    case WM_SETFOCUS:
      if (app) app->windowActive_ = true;
      return 0;
    case WM_KILLFOCUS:
      if (app) {
        app->windowActive_ = false;
        app->keys_.fill(false);
        app->pressedKeys_.fill(false);
        app->mouseDown_ = false;
        app->mouseClicked_ = false;
      }
      return 0;
    case WM_KEYDOWN:
    case WM_SYSKEYDOWN:
      if (app && wParam < 256) {
        if (!app->keys_[static_cast<size_t>(wParam)]) {
          app->pressedKeys_[static_cast<size_t>(wParam)] = true;
        }
        app->keys_[static_cast<size_t>(wParam)] = true;
        if (wParam == VK_F2) {
          app->autoplay_.Toggle();
        }
      }
      return 0;
    case WM_KEYUP:
    case WM_SYSKEYUP:
      if (app && wParam < 256) {
        app->keys_[static_cast<size_t>(wParam)] = false;
      }
      return 0;
    case WM_MOUSEMOVE:
      if (app) {
        app->mousePos_.x = static_cast<short>(LOWORD(lParam));
        app->mousePos_.y = static_cast<short>(HIWORD(lParam));
      }
      return 0;
    case WM_LBUTTONDOWN:
      if (app) {
        SetCapture(hwnd);
        SetFocus(hwnd);
        app->windowActive_ = true;
        app->mousePos_.x = static_cast<short>(LOWORD(lParam));
        app->mousePos_.y = static_cast<short>(HIWORD(lParam));
        if (!app->mouseDown_) app->mouseClicked_ = true;
        app->mouseDown_ = true;
      }
      return 0;
    case WM_LBUTTONUP:
      if (app) {
        ReleaseCapture();
        app->mousePos_.x = static_cast<short>(LOWORD(lParam));
        app->mousePos_.y = static_cast<short>(HIWORD(lParam));
        app->mouseDown_ = false;
      }
      return 0;
    case WM_DESTROY:
      PostQuitMessage(0);
      return 0;
    case WM_SIZE:
      if (app) app->CreateBackbuffer();
      return 0;
    case WM_PAINT: {
      PAINTSTRUCT ps;
      BeginPaint(hwnd, &ps);
      EndPaint(hwnd, &ps);
      return 0;
    }
    default:
      return DefWindowProcA(hwnd, msg, wParam, lParam);
  }
}

int GameApp::Run() {
  MSG msg = {};
  LARGE_INTEGER frequency = {};
  LARGE_INTEGER previous = {};
  QueryPerformanceFrequency(&frequency);
  QueryPerformanceCounter(&previous);

  while (msg.message != WM_QUIT) {
    while (PeekMessageA(&msg, nullptr, 0, 0, PM_REMOVE)) {
      TranslateMessage(&msg);
      DispatchMessageA(&msg);
    }

    LARGE_INTEGER current = {};
    QueryPerformanceCounter(&current);
    const float dt = static_cast<float>(current.QuadPart - previous.QuadPart) /
                     static_cast<float>(frequency.QuadPart);
    previous = current;

    Update(dt);
    Render();

    if (testMode_) {
      testTimer_ += dt;
      if (!testReportEmitted_ && testTimer_ >= testDuration_) {
        EmitTestReport();
        testReportEmitted_ = true;
        PostQuitMessage(0);
      }
    }

    Sleep(1);
  }

  return static_cast<int>(msg.wParam);
}

void GameApp::EnableTestMode(int seconds) {
  testMode_ = true;
  testDuration_ = static_cast<float>(std::max(5, seconds));
  testTimer_ = 0.0f;
  testReportEmitted_ = false;
  testStats_ = {};
  autoplay_.Activate();

  if (AllocConsole()) {
    FILE* out = nullptr;
    FILE* err = nullptr;
    freopen_s(&out, "CONOUT$", "w", stdout);
    freopen_s(&err, "CONOUT$", "w", stderr);
    std::printf("[autoplay-test] running for %d seconds...\n", seconds);
    std::fflush(stdout);
  }
}

void GameApp::EmitTestReport() {
  char buf[512];
  std::snprintf(buf, sizeof(buf),
                "=== SAMURAI SIEGE TEST REPORT ===\n"
                "duration: %.1fs\n"
                "crashed: no\n"
                "runs_completed: %d\n"
                "kills: %d\n"
                "pickups: %d\n"
                "level_ups: %d\n"
                "reached_boss: %s\n"
                "player_died: %s\n",
                testTimer_, testStats_.runs, testStats_.kills,
                testStats_.pickups, testStats_.levelUps,
                testStats_.reachedBoss ? "yes" : "no",
                testStats_.playerDied ? "yes" : "no");

  std::printf("%s", buf);
  std::fflush(stdout);

  std::ofstream report("test_report.txt", std::ios::trunc);
  if (report) report << buf;
}

}

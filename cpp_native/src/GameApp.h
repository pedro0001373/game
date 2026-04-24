#pragma once

#include "AutoplayAgent.h"
#include "GameTypes.h"

#include <array>
#include <string>
#include <vector>

namespace siege {

struct TestStats {
  int kills = 0;
  int pickups = 0;
  int levelUps = 0;
  int runs = 0;
  bool reachedBoss = false;
  bool playerDied = false;
};

class GameApp {
 public:
  GameApp() = default;
  ~GameApp() { Cleanup(); }

  bool Create(HINSTANCE instance);
  int Run();
  void EnableTestMode(int seconds);

  friend class AutoplayAgent;

 private:
  static LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);

  void Cleanup();
  void CreateBackbuffer();
  void LoadSave();
  void SaveBestScore();
  void PollInput();
  bool Down(int vk) const { return keys_[vk]; }
  bool Pressed(int vk) const { return pressedKeys_[vk]; }
  bool MouseClicked() const { return mouseClicked_; }
  bool PointInRect(int x, int y, int w, int h) const;

  void Update(float dt);
  void UpdateMenu();
  void StartRun();
  void ResetPlayerFromTemplate(HeroId hero);

  void UpdateGameplay(float dt);
  void UpdatePlayer(float dt);
  void UpdateEnemies(float dt);
  void UpdateProjectiles(float dt);
  void UpdatePickups(float dt);
  void UpdateParticles(float dt);
  void UpdateSpawner(float dt);
  void UpdateCamera(float dt);
  void UpdateTransitions();
  void FinishRun(GameMode result);

  void GenerateDungeon();
  void CarveRoom(int c0, int r0, int c1, int r1);
  void CarveCorridor(int c0, int r0, int c1, int r1);
  void AddPlatforms();
  void SealBorders();
  bool IsInsideWall(float px, float py, float w, float h) const;
  Vec2 FindFloorNear(int col, int row) const;
  bool MoveAndCollide(Vec2& pos, float& velX, float& velY, float w, float h, bool ignorePlatforms, float dt);

  void SpawnStageEnemy();
  void SpawnEnemy(EnemyKind kind, const Vec2& pos);
  void SpawnBoss();
  void SpawnProjectile(const Vec2& pos, const Vec2& vel, float radius, float damage, bool fromPlayer, bool parryable, COLORREF color);
  void SpawnBurst(const Vec2& pos, COLORREF color, int count, float speedMin, float speedMax);

  void TryStartLightAttack();
  void TryStartHeavyAttack();
  void TryUseAbility();
  void TryDash(float desiredDirX);
  void TryParry();
  void ResolveAttack(AttackKind kind);
  void ResolveSamuraiAbility();
  void ResolveShinobiAbility();
  void ResolveShrineAbility();
  void DamageEnemy(Enemy& enemy, float damage, const Vec2& push, bool allowCrit);
  void DamagePlayer(float damage, const Vec2& pushDir, Enemy* source);
  void OnEnemyKilled(const Enemy& enemy);
  void AwardXp(float xp);
  void QueueLevelUp();
  void GenerateUpgradeCards();
  void ApplyUpgrade(const UpgradeCard& card);
  void PickLevelCard(int index);
  void HandleProjectileVsEnemy(Projectile& projectile, Enemy& enemy);
  Vec2 RandomSpawnPoint();
  EnemyKind PickEnemyForStage();
  const StageDefinition& CurrentStage() const { return kStages[stageIndex_]; }

  int WorldToScreenX(float wx) const { return static_cast<int>(wx - cameraX_); }
  int WorldToScreenY(float wy) const { return static_cast<int>(wy - cameraY_); }

  void Render();
  void RenderMenu(HDC dc);
  void RenderDungeon(HDC dc, int shakeX, int shakeY);
  void RenderWorld(HDC dc, int shakeX, int shakeY);
  void RenderHud(HDC dc);
  void RenderLevelUp(HDC dc);
  void RenderEndScreen(HDC dc, const char* title, COLORREF accent);

  void DrawTextLine(HDC dc, int x, int y, const std::string& text, HFONT font, COLORREF color, UINT align = TA_LEFT);
  void FillRectColor(HDC dc, int x, int y, int w, int h, COLORREF color);
  void StrokeRectColor(HDC dc, int x, int y, int w, int h, COLORREF color, int penWidth = 1);
  void StrokeCircle(HDC dc, int x, int y, int radius, COLORREF color, int penWidth = 1);
  void DrawBar(HDC dc, int x, int y, int w, int h, float value, float maxValue, COLORREF fill, COLORREF back, COLORREF border);

  void EmitTestReport();

  HINSTANCE instance_ = nullptr;
  HWND hwnd_ = nullptr;
  HDC backDc_ = nullptr;
  HBITMAP backBitmap_ = nullptr;
  HGDIOBJ oldBackBitmap_ = nullptr;
  HFONT fontTitle_ = nullptr;
  HFONT fontBody_ = nullptr;
  HFONT fontSmall_ = nullptr;

  std::array<bool, 256> keys_ = {};
  std::array<bool, 256> pressedKeys_ = {};
  POINT mousePos_ = {0, 0};
  bool mouseDown_ = false;
  bool mouseClicked_ = false;
  bool windowActive_ = false;

  Random random_;
  World world_;
  float cameraX_ = 0.0f;
  float cameraY_ = 0.0f;
  GameMode mode_ = GameMode::Menu;
  HeroId selectedHero_ = HeroId::Samurai;
  Player player_ = {};
  std::vector<Enemy> enemies_;
  std::vector<Projectile> projectiles_;
  std::vector<Pickup> pickups_;
  std::vector<Particle> particles_;
  std::vector<UpgradeCard> upgradeCards_;
  int stageIndex_ = 0;
  int stageSpawned_ = 0;
  int stageKills_ = 0;
  bool bossSpawned_ = false;
  float spawnTimer_ = 1.0f;
  float elapsed_ = 0.0f;
  float comboTimer_ = 0.0f;
  float comboMultiplier_ = 1.0f;
  float screenShake_ = 0.0f;
  float bannerTimer_ = 0.0f;
  std::string bannerText_;
  int score_ = 0;
  int bestScore_ = 0;
  std::string saveFile_ = "samurai_siege_save.txt";

  AutoplayAgent autoplay_;
  bool testMode_ = false;
  float testDuration_ = 0.0f;
  float testTimer_ = 0.0f;
  bool testReportEmitted_ = false;
  TestStats testStats_;
};

}

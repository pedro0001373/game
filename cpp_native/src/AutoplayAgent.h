#pragma once

namespace siege {

class GameApp;

class AutoplayAgent {
 public:
  void Toggle();
  void Activate() { active_ = true; }
  void Deactivate() { active_ = false; }
  bool Active() const { return active_; }

  void Step(GameApp& app, float dt);

 private:
  int RndInt(int lo, int hi);

  bool active_ = false;
  float decisionTimer_ = 0.0f;
  float stuckTimer_ = 0.0f;
  float parryCooldown_ = 0.0f;
  float dropTimer_ = 0.0f;
  unsigned int seed_ = 0xC0FFEEu;
};

}

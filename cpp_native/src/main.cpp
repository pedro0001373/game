#include "GameApp.h"

#include <cstdlib>
#include <cstring>

using siege::GameApp;

int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPSTR cmdLine, int) {
  GameApp app;
  if (!app.Create(instance)) {
    MessageBoxA(nullptr, "Failed to create Samurai Siege.", "Error", MB_OK | MB_ICONERROR);
    return 1;
  }

  if (cmdLine && *cmdLine) {
    const char* p = std::strstr(cmdLine, "--test");
    if (p) {
      int seconds = 60;
      p += 6;
      while (*p == ' ' || *p == '=') ++p;
      if (*p) {
        const int parsed = std::atoi(p);
        if (parsed > 0) seconds = parsed;
      }
      app.EnableTestMode(seconds);
    }
  }

  return app.Run();
}

#include "away.h"

#include <chrono>
#include <condition_variable>
#include <mutex>
#include <utility>

#include <SDL3/SDL_events.h>
#include <rex/app/app.h>
#include <rex/platform.h>

namespace condemned::away {
namespace {

std::mutex g_mutex;
std::condition_variable g_back;
bool g_away = false;
std::function<void(bool)> g_set_paused;

void Set(bool away) {
  std::lock_guard lock(g_mutex);
  if (g_away != away) {
    g_away = away;
    if (g_set_paused) {
      g_set_paused(away);
    }
    g_back.notify_all();
  }
}

#if REX_PLATFORM_ANDROID
bool SDLCALL OnEvent(void*, SDL_Event* event) {
  if (event->type == SDL_EVENT_DID_ENTER_BACKGROUND) {
    Set(true);
  } else if (event->type == SDL_EVENT_DID_ENTER_FOREGROUND) {
    Set(false);
  }
  return true;
}
#endif

}  // namespace

rex::ScopeGuard Listen(std::function<void(bool)> set_paused) {
#if REX_PLATFORM_ANDROID
  {
    std::lock_guard lock(g_mutex);
    g_set_paused = std::move(set_paused);
  }
  SDL_AddEventWatch(&OnEvent, nullptr);
  return rex::ScopeGuard([] {
    SDL_RemoveEventWatch(&OnEvent, nullptr);
    Set(false);
    std::lock_guard lock(g_mutex);
    g_set_paused = nullptr;
  });
#else
  static_cast<void>(set_paused);
  return {};
#endif
}

void WaitUntilBack() {
  std::unique_lock lock(g_mutex);
  // Looks again now and then, because the end of the program does not wake it.
  while (g_away && !rex::app::IsShutdownRequested()) {
    g_back.wait_for(lock, std::chrono::milliseconds(200));
  }
}

}  // namespace condemned::away

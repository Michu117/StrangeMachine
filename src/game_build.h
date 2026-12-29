// Makes the game from the player's default.xex, for a package that comes without it.
//
// Such a package has two programs. The setup program is this same code linked with setup_stub.cpp in
// place of the game: it shows the launcher to copy the disc and to run tools/package/build-game.sh.
// The other is the game, which that script leaves in the player's folder. On Windows it is one program,
// which loads the game as a library, see game_module.h.

#pragma once

#include <atomic>
#include <filesystem>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include <rex/types.h>

#include "package.h"

namespace condemned {

// Tells the start script of the package that the game is ready to run.
inline constexpr int kGameReadyExitCode = 76;

// True in the setup program, which cannot run the game.
bool IsSetupProgram();

class GameBuild {
 public:
  enum class State { kIdle, kRunning, kDone, kFailed };

  ~GameBuild() { Stop(); }

  // Starts the work on its own thread. Does nothing while it runs.
  void Start(std::filesystem::path game);

  // Cancels the work and waits for its end.
  void Stop();

  State GetState() const { return state_; }
  f32 GetProgress() const { return progress_; }
  std::string GetError() const;  // In the language of the launcher.

 private:
  bool Run(const std::filesystem::path& game);
  // Whether the disk has room for the work. Fails with a message.
  bool HasSpace(const std::filesystem::path& program);
  void Fail(std::string message);

  std::atomic<State> state_{State::kIdle};
  std::atomic<f32> progress_{0};
#if defined(_WIN32)
  bool Make(const Package& package, const std::filesystem::path& game, const std::filesystem::path& work,
            void* output, void* job);
  void* job_ = nullptr;  // Holds the programs that work. Under mutex_.
#elif defined(__ANDROID__)
  bool Make(const Package& package, const std::filesystem::path& game, const std::filesystem::path& work,
            const std::filesystem::path& log);
  bool RunAll(const std::vector<std::vector<std::string>>& commands, const std::filesystem::path& work,
              const std::filesystem::path& libraries, const std::filesystem::path& log, f32 begin, f32 end);
#else
  std::atomic<int> process_{0};  // The leader of the process group of the script.
#endif
  std::atomic<bool> stopped_{false};
  mutable std::mutex mutex_;
  std::string error_;
  std::thread thread_;
};

}  // namespace condemned

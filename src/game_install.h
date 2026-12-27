// Copies the game out of the player's disc image into the app folder.

#pragma once

#include <atomic>
#include <expected>
#include <filesystem>
#include <mutex>
#include <string>
#include <thread>

#include <rex/types.h>

#include "text.h"

namespace rex::filesystem {
class IContainerImage;
}

namespace condemned {

// True when the folder holds a finished install. It checks the size of default.xex, not its
// contents: an install gets its final name only after every file was checked and copied.
bool IsGameFolder(const std::filesystem::path& folder);

class GameInstall {
 public:
  enum class State { kIdle, kRunning, kDone, kFailed };

  ~GameInstall() { Stop(); }

  // Starts the copy on its own thread. Does nothing while one runs.
  void Start(std::filesystem::path image, std::filesystem::path folder);

  // Cancels the copy, waits for its thread and removes the partial files.
  void Stop();

  State GetState() const { return state_; }
  f32 GetProgress() const;
  std::string GetError() const;  // In the language of the launcher.

 private:
  struct Error {
    Text text;
    std::string first = {};
    std::string second = {};
  };
  using Outcome = std::expected<void, Error>;

  static Outcome CheckExecutable(const rex::filesystem::IContainerImage& image);
  Outcome Install(std::stop_token stop, const std::filesystem::path& image,
                  const std::filesystem::path& folder);

  std::atomic<State> state_{State::kIdle};
  std::atomic<u64> bytes_done_{0};
  std::atomic<u64> bytes_total_{0};
  mutable std::mutex mutex_;
  Error error_{Text::kInternal};
  std::jthread thread_;
};

}  // namespace condemned

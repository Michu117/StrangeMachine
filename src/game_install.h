// Copies the game out of the player's disc image into the app folder.

#pragma once

#include <atomic>
#include <filesystem>
#include <mutex>
#include <string>
#include <thread>

#include <rex/result.h>
#include <rex/types.h>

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
  std::string GetError() const;

 private:
  rex::Result<void> Install(std::stop_token stop, const std::filesystem::path& image,
                            const std::filesystem::path& folder);

  std::atomic<State> state_{State::kIdle};
  std::atomic<u64> bytes_done_{0};
  std::atomic<u64> bytes_total_{0};
  mutable std::mutex mutex_;
  std::string error_;
  std::jthread thread_;
};

}  // namespace condemned

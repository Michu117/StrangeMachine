// Starts other programs on Windows. Text is UTF-8.

#pragma once

#include <filesystem>
#include <string>
#include <vector>

#include <windows.h>

namespace condemned {

// Starts command[0] with the other words as arguments. Returns null on failure. A folder that is not empty
// is its current folder. With an output, the program gets no window and writes there. With a job, it ends
// with the job and leaves the computer usable meanwhile.
HANDLE StartProcess(const std::vector<std::string>& command, const std::filesystem::path& folder,
                    HANDLE output, HANDLE job);

}  // namespace condemned

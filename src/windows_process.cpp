// Starts other programs on Windows. Text is UTF-8.

#include <rex/platform.h>

#if REX_PLATFORM_WIN32

#include "windows_process.h"

#include <rex/string/text.h>

namespace condemned {
namespace {

// The rules of CommandLineToArgvW: a backslash is special only before a quote.
std::wstring Quote(const std::string& word) {
  const std::u16string wide = rex::string::ToUTF16(word);
  std::wstring out = L"\"";
  size_t backslashes = 0;
  for (const char16_t character : wide) {
    if (character == u'\\') {
      ++backslashes;
    } else {
      if (character == u'"') {
        out.append(backslashes + 1, L'\\');
      }
      backslashes = 0;
    }
    out += static_cast<wchar_t>(character);
  }
  out.append(backslashes, L'\\');
  return out + L"\"";
}

}  // namespace

HANDLE StartProcess(const std::vector<std::string>& command, const std::filesystem::path& folder,
                    HANDLE output, HANDLE job) {
  std::wstring line;
  for (const std::string& word : command) {
    line += (line.empty() ? L"" : L" ") + Quote(word);
  }
  STARTUPINFOW start{};
  start.cb = sizeof(start);
  if (output) {
    start.dwFlags = STARTF_USESTDHANDLES;
    start.hStdOutput = output;
    start.hStdError = output;
  }
  DWORD flags = output ? CREATE_NO_WINDOW : 0;
  if (job) {
    flags |= CREATE_SUSPENDED | BELOW_NORMAL_PRIORITY_CLASS;
  }
  PROCESS_INFORMATION process{};
  if (!CreateProcessW(nullptr, line.data(), nullptr, nullptr, output != nullptr, flags, nullptr,
                      folder.empty() ? nullptr : folder.c_str(), &start, &process)) {
    return nullptr;
  }
  if (job) {
    if (AssignProcessToJobObject(job, process.hProcess)) {
      ResumeThread(process.hThread);
    } else {
      TerminateProcess(process.hProcess, 1);
    }
  }
  CloseHandle(process.hThread);
  return process.hProcess;
}

}  // namespace condemned

#endif

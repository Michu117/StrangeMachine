// The operating system, for the log.

#include "system_name.h"

#include <rex/platform.h>

#if REX_PLATFORM_WIN32
#include <format>

#include <windows.h>
#else
#include <sys/utsname.h>
#endif

namespace condemned {

std::string GetSystemName() {
#if REX_PLATFORM_WIN32
  // GetVersionEx reports an old version to programs without a manifest. This one does not.
  using RtlGetVersion = LONG(WINAPI*)(OSVERSIONINFOW*);
  OSVERSIONINFOW version{sizeof(version)};
  const HMODULE module = GetModuleHandleW(L"ntdll.dll");
  const auto get = module ? reinterpret_cast<RtlGetVersion>(
                                reinterpret_cast<void*>(GetProcAddress(module, "RtlGetVersion")))
                          : nullptr;
  if (!get || get(&version) != 0) {
    return "Windows";
  }
  return std::format("Windows {}.{}.{}", version.dwMajorVersion, version.dwMinorVersion,
                     version.dwBuildNumber);
#else
  utsname system{};
  if (uname(&system) != 0) {
    return "unknown system";
  }
  return std::string(system.sysname) + " " + system.release;
#endif
}

}  // namespace condemned

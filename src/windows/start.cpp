// What a Windows player opens. It starts files\strange-machine.exe, and again when
// the setup has made the game.
//
// That program needs the Visual C++ libraries of Microsoft, which we may not include and a new Windows
// does not have. Windows would answer with an error that helps nobody. This program is built with the
// free toolchain and needs nothing: it looks for those libraries and leads to Microsoft's download.

#include <string>

#include <windows.h>
#include <shellapi.h>

namespace {

// The headers that our program is built with. Older libraries can crash with it.
constexpr DWORD kNeededMinor = CONDEMNED_VC_MINOR;
constexpr DWORD kGameReady = 76;  // As in src/game_build.h.
constexpr const wchar_t* kDownload = L"https://aka.ms/vc14/vc_redist.x64.exe";

bool HasLibraries() {
  for (const wchar_t* name : {L"vcruntime140.dll", L"vcruntime140_1.dll", L"msvcp140.dll",
                              L"msvcp140_atomic_wait.dll"}) {
    if (!LoadLibraryExW(name, nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32)) {
      return false;
    }
  }
  // Wine and Proton have libraries of their own, whose version says nothing here.
  if (GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "wine_get_version")) {
    return true;
  }
  DWORD minor = 0;
  DWORD size = sizeof(minor);
  // Without the value, the files are all there is to go by.
  return RegGetValueW(HKEY_LOCAL_MACHINE, L"SOFTWARE\\Microsoft\\VisualStudio\\14.0\\VC\\Runtimes\\x64",
                      L"Minor", RRF_RT_REG_DWORD, nullptr, &minor, &size) != ERROR_SUCCESS ||
         minor >= kNeededMinor;
}

const wchar_t* GetQuestion() {
  switch (PRIMARYLANGID(GetUserDefaultUILanguage())) {
    case LANG_FRENCH:
      return L"Strange Machine a besoin de la dernière version des bibliothèques Visual C++ de Microsoft.\n\n"
             L"Télécharger le programme d'installation de Microsoft ? Installez-les, puis relancez Strange Machine.";
    case LANG_GERMAN:
      return L"Strange Machine benötigt die neueste Version der Visual C++-Bibliotheken von Microsoft.\n\n"
             L"Installationsprogramm von Microsoft herunterladen? Installiere sie und starte Strange Machine dann neu.";
    case LANG_SPANISH:
      return L"Strange Machine necesita la última versión de las bibliotecas Visual C++ de Microsoft.\n\n"
             L"¿Descargar el instalador de Microsoft? Instálalas y vuelve a abrir Strange Machine.";
    case LANG_ITALIAN:
      return L"Strange Machine richiede l'ultima versione delle librerie Visual C++ di Microsoft.\n\n"
             L"Scaricare il programma di installazione di Microsoft? Installale e riapri Strange Machine.";
    default:
      return L"Strange Machine needs the latest Visual C++ libraries from Microsoft.\n\n"
             L"Download Microsoft's installer? Install them, then open Strange Machine again.";
  }
}

// The setup has used the disc image of the first argument: the game must not copy it again.
std::wstring SkipImage(const std::wstring& arguments) {
  if (arguments.empty() || arguments[0] == L'-') {
    return arguments;
  }
  const size_t end = arguments[0] == L'"' ? arguments.find(L'"', 1) : arguments.find(L' ');
  return end == std::wstring::npos ? L"" : arguments.substr(end + 1);
}

}  // namespace

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR arguments, int) {
  if (!HasLibraries()) {
    if (MessageBoxW(nullptr, GetQuestion(), L"Strange Machine", MB_YESNO | MB_ICONINFORMATION) == IDYES) {
      ShellExecuteW(nullptr, L"open", kDownload, nullptr, nullptr, SW_SHOWNORMAL);
    }
    return 1;
  }
  std::wstring program(32768, L'\0');
  program.resize(GetModuleFileNameW(nullptr, program.data(), static_cast<DWORD>(program.size())));
  program.resize(program.rfind(L'\\') + 1);
  program += L"files\\strange-machine.exe";
  std::wstring rest = arguments;
  while (true) {
    std::wstring line = L"\"" + program + L"\" " + rest;
    STARTUPINFOW start{};
    start.cb = sizeof(start);
    PROCESS_INFORMATION process{};
    if (!CreateProcessW(program.c_str(), line.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &start,
                        &process)) {
      MessageBoxW(nullptr, (L"Cannot start " + program + L"\n\nExtract the whole zip file first.").c_str(),
                  L"Strange Machine", MB_ICONERROR);
      return 1;
    }
    CloseHandle(process.hThread);
    AllowSetForegroundWindow(process.dwProcessId);  // Its window may come to the front.
    WaitForSingleObject(process.hProcess, INFINITE);
    DWORD code = 1;
    GetExitCodeProcess(process.hProcess, &code);
    CloseHandle(process.hProcess);
    if (code != kGameReady) {
      return static_cast<int>(code);
    }
    rest = SkipImage(rest);
  }
}

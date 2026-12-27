// The end of StrangeMachine.exe is a tar file, compressed with Zstandard, and a trailer of 32 bytes:
// "STRANGE1", the size of the compressed data (8 bytes, little endian) and the ID of the package (16
// letters). tools/windows/package.sh writes it.

#include "unpack.h"

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <string_view>
#include <thread>
#include <vector>

#include <windows.h>
#include <commctrl.h>
#include <shlobj.h>

#include <zstd.h>

namespace condemned {
namespace {

namespace fs = std::filesystem;

constexpr char kMark[] = "STRANGE1";
constexpr size_t kIdSize = 16;
constexpr size_t kBlock = 512;  // Of a tar file.
constexpr UINT kDone = WM_APP;

struct Trailer {
  char mark[8];
  uint64_t size;
  char id[kIdSize];
};
static_assert(sizeof(Trailer) == 32);

struct Texts {
  const wchar_t* working;
  const wchar_t* failed;
};

const Texts& GetTexts() {
  static const Texts english{L"Unpacking. This happens once for each version.",
                             L"Strange Machine could not unpack its files. It needs 1 GB of free space. "
                             L"If there is enough, download the program again."};
  static const Texts french{L"Décompression. Cela n'arrive qu'une fois par version.",
                            L"Strange Machine n'a pas pu décompresser ses fichiers. Il faut 1 Go d'espace libre. "
                            L"S'il y en a assez, téléchargez à nouveau le programme."};
  static const Texts german{L"Wird entpackt. Das geschieht einmal pro Version.",
                            L"Strange Machine konnte seine Dateien nicht entpacken. Es braucht 1 GB freien "
                            L"Speicherplatz. Ist genug frei, lade das Programm erneut herunter."};
  static const Texts spanish{L"Desempaquetando. Solo ocurre una vez por versión.",
                             L"Strange Machine no pudo desempaquetar sus archivos. Necesita 1 GB libre. "
                             L"Si hay espacio, vuelve a descargar el programa."};
  static const Texts italian{L"Estrazione in corso. Avviene una volta per versione.",
                             L"Strange Machine non è riuscito a estrarre i suoi file. Serve 1 GB di spazio libero. "
                             L"Se c'è spazio, scarica di nuovo il programma."};
  switch (PRIMARYLANGID(GetUserDefaultUILanguage())) {
    case LANG_FRENCH: return french;
    case LANG_GERMAN: return german;
    case LANG_SPANISH: return spanish;
    case LANG_ITALIAN: return italian;
    default: return english;
  }
}

class File {
 public:
  explicit File(HANDLE handle) : handle_(handle) {}
  ~File() { Close(); }
  File(const File&) = delete;
  File& operator=(const File&) = delete;
  bool IsOpen() const { return handle_ != INVALID_HANDLE_VALUE; }
  void Close() {
    if (IsOpen()) {
      CloseHandle(handle_);
      handle_ = INVALID_HANDLE_VALUE;
    }
  }
  void Open(const fs::path& path) {
    Close();
    handle_ = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
  }
  bool Seek(uint64_t position) {
    LARGE_INTEGER to;
    to.QuadPart = static_cast<LONGLONG>(position);
    return SetFilePointerEx(handle_, to, nullptr, FILE_BEGIN);
  }
  bool Read(void* data, size_t size) {
    DWORD done = 0;
    return ReadFile(handle_, data, static_cast<DWORD>(size), &done, nullptr) && done == size;
  }
  bool Write(const void* data, size_t size) {
    DWORD done = 0;
    return WriteFile(handle_, data, static_cast<DWORD>(size), &done, nullptr) && done == size;
  }
  uint64_t GetSize() const {
    LARGE_INTEGER size{};
    GetFileSizeEx(handle_, &size);
    return static_cast<uint64_t>(size.QuadPart);
  }

 private:
  HANDLE handle_;
};

// Writes the files of a tar file that arrives in pieces. package.sh writes the ustar format with only
// files and folders.
class TarWriter {
 public:
  explicit TarWriter(fs::path folder) : folder_(std::move(folder)) {}

  bool Add(const char* data, size_t size) {
    while (size > 0) {
      if (left_ > 0) {  // Inside a file, or in the filling after it.
        const size_t part = static_cast<size_t>(std::min<uint64_t>(left_, size));
        const size_t content = static_cast<size_t>(std::min<uint64_t>(content_, part));
        if (content > 0 && !file_.Write(data, content)) {
          return false;
        }
        content_ -= content;
        left_ -= part;
        if (content_ == 0) {
          file_.Close();
        }
        data += part;
        size -= part;
        continue;
      }
      const size_t part = std::min(kBlock - header_size_, size);
      std::memcpy(header_ + header_size_, data, part);
      header_size_ += part;
      data += part;
      size -= part;
      if (header_size_ == kBlock) {
        header_size_ = 0;
        if (!StartFile()) {
          return false;
        }
      }
    }
    return true;
  }

  bool IsComplete() const { return ended_ && left_ == 0 && header_size_ == 0; }

 private:
  std::string GetField(size_t offset, size_t size) const {
    return std::string(header_ + offset, strnlen(header_ + offset, size));
  }

  bool StartFile() {
    if (header_[0] == '\0') {
      ended_ = true;
      return true;
    }
    std::string name = GetField(0, 100);
    if (const std::string prefix = GetField(345, 155); !prefix.empty()) {
      name = prefix + "/" + name;
    }
    if (ended_ || name.find("..") != std::string::npos || name.find(':') != std::string::npos ||
        name[0] == '/' || name[0] == '\\') {
      return false;
    }
    const fs::path path = folder_ / fs::path(name).make_preferred();
    std::error_code ec;
    if (header_[156] == '5') {
      fs::create_directories(path, ec);
      return !ec;
    }
    if (header_[156] != '0') {
      return false;
    }
    content_ = std::strtoull(GetField(124, 12).c_str(), nullptr, 8);
    left_ = (content_ + kBlock - 1) / kBlock * kBlock;
    file_.Open(path);
    if (!file_.IsOpen()) {
      return false;
    }
    if (content_ == 0) {
      file_.Close();
    }
    return true;
  }

  fs::path folder_;
  File file_{INVALID_HANDLE_VALUE};
  char header_[kBlock];
  size_t header_size_ = 0;
  uint64_t content_ = 0;
  uint64_t left_ = 0;
  bool ended_ = false;
};

struct Work {
  File* program;
  uint64_t start;
  uint64_t size;
  fs::path folder;
  std::atomic<int> percent = 0;
  std::atomic<bool> cancelled = false;
  bool succeeded = false;
};

bool Unpack(Work& work) {
  std::error_code ec;
  fs::create_directories(work.folder, ec);
  if (ec || !work.program->Seek(work.start)) {
    return false;
  }
  ZSTD_DStream* stream = ZSTD_createDStream();
  std::vector<char> in(1 << 20);
  std::vector<char> out(4 << 20);
  TarWriter writer(work.folder);
  size_t state = 1;
  bool ok = stream != nullptr;
  for (uint64_t done = 0; ok && done < work.size;) {
    const size_t part = static_cast<size_t>(std::min<uint64_t>(in.size(), work.size - done));
    ok = !work.cancelled && work.program->Read(in.data(), part);
    ZSTD_inBuffer input{in.data(), part, 0};
    ZSTD_outBuffer output{out.data(), out.size(), 0};
    // A full output buffer can mean that more is waiting although all the input was taken.
    while (ok && (input.pos < input.size || output.pos == output.size)) {
      output.pos = 0;
      state = ZSTD_decompressStream(stream, &output, &input);
      ok = !ZSTD_isError(state) && !work.cancelled && writer.Add(out.data(), output.pos);
      if (state == 0) {
        break;
      }
    }
    done += part;
    work.percent = static_cast<int>(done * 100 / work.size);
  }
  ZSTD_freeDStream(stream);
  return ok && state == 0 && writer.IsComplete();
}

LRESULT CALLBACK HandleMessage(HWND window, UINT message, WPARAM wide, LPARAM narrow) {
  auto* work = reinterpret_cast<Work*>(GetWindowLongPtrW(window, GWLP_USERDATA));
  switch (message) {
    case WM_TIMER:
      SendDlgItemMessageW(window, 1, PBM_SETPOS, static_cast<WPARAM>(work->percent.load()), 0);
      return 0;
    case WM_CLOSE:
      work->cancelled = true;
      return 0;
    case WM_CTLCOLORSTATIC:
      return reinterpret_cast<LRESULT>(GetSysColorBrush(COLOR_WINDOW));
    case kDone:
      PostQuitMessage(0);
      return 0;
    default:
      return DefWindowProcW(window, message, wide, narrow);
  }
}

// Does the work in a thread, behind a small window.
void UnpackWithWindow(Work& work) {
  INITCOMMONCONTROLSEX controls{sizeof(controls), ICC_PROGRESS_CLASS};
  InitCommonControlsEx(&controls);
  HINSTANCE instance = GetModuleHandleW(nullptr);
  WNDCLASSW type{};
  type.lpfnWndProc = HandleMessage;
  type.hInstance = instance;
  type.hIcon = LoadIconW(instance, MAKEINTRESOURCEW(1));
  type.hCursor = LoadCursorW(nullptr, IDC_ARROW);
  type.hbrBackground = GetSysColorBrush(COLOR_WINDOW);
  type.lpszClassName = L"StrangeMachineUnpack";
  RegisterClassW(&type);
  const int dpi = static_cast<int>(GetDpiForSystem());
  const auto scale = [dpi](int size) { return size * dpi / 96; };
  RECT area{0, 0, scale(420), scale(96)};
  const DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU;
  AdjustWindowRect(&area, style, FALSE);
  const int width = area.right - area.left;
  const int height = area.bottom - area.top;
  HWND window = CreateWindowExW(0, type.lpszClassName, L"Strange Machine", style,
                                (GetSystemMetrics(SM_CXSCREEN) - width) / 2, (GetSystemMetrics(SM_CYSCREEN) - height) / 2,
                                width, height, nullptr, nullptr, instance, nullptr);
  SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(&work));
  HWND text = CreateWindowExW(0, L"STATIC", GetTexts().working, WS_CHILD | WS_VISIBLE, scale(20), scale(20), scale(380),
                              scale(20), window, nullptr, instance, nullptr);
  CreateWindowExW(0, PROGRESS_CLASSW, nullptr, WS_CHILD | WS_VISIBLE, scale(20), scale(50), scale(380), scale(20), window,
                  reinterpret_cast<HMENU>(1), instance, nullptr);
  NONCLIENTMETRICSW metrics{};
  metrics.cbSize = sizeof(metrics);
  SystemParametersInfoW(SPI_GETNONCLIENTMETRICS, sizeof(metrics), &metrics, 0);
  HFONT font = CreateFontIndirectW(&metrics.lfMessageFont);
  SendMessageW(text, WM_SETFONT, reinterpret_cast<WPARAM>(font), TRUE);
  ShowWindow(window, SW_SHOWNORMAL);
  SetTimer(window, 1, 100, nullptr);
  std::thread thread([&work, window] {
    work.succeeded = Unpack(work);
    PostMessageW(window, kDone, 0, 0);
  });
  MSG message;
  while (GetMessageW(&message, nullptr, 0, 0) > 0) {
    TranslateMessage(&message);
    DispatchMessageW(&message);
  }
  thread.join();
  DestroyWindow(window);
  DeleteObject(font);
}

fs::path GetPlayerFolder() {  // As in src/package_windows.cpp.
  std::wstring chosen(32768, L'\0');
  chosen.resize(GetEnvironmentVariableW(L"STRANGE_MACHINE_DATA", chosen.data(), static_cast<DWORD>(chosen.size())));
  if (!chosen.empty()) {
    return chosen;
  }
  PWSTR local = nullptr;
  fs::path folder;
  if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &local))) {
    folder = fs::path(local) / "strange-machine";
  }
  CoTaskMemFree(local);
  return folder;
}

// Removes the packages of other versions, and what a stopped unpacking left. Not one that is running.
void RemoveOthers(const fs::path& packages, const fs::path& current) {
  std::error_code ec;
  std::vector<fs::path> others;
  for (const auto& entry : fs::directory_iterator(packages, ec)) {
    if (entry.path() != current && entry.is_directory(ec)) {
      others.push_back(entry.path());
    }
  }
  for (const fs::path& other : others) {
    const fs::path program = other / "files" / "strange-machine.exe";
    if (fs::exists(program, ec)) {
      File file(CreateFileW(program.c_str(), GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, 0, nullptr));
      if (!file.IsOpen()) {
        continue;
      }
    }
    fs::remove_all(other, ec);
  }
}

}  // namespace

std::wstring GetPackageFolder() {
  std::wstring name(32768, L'\0');
  name.resize(GetModuleFileNameW(nullptr, name.data(), static_cast<DWORD>(name.size())));
  File program(CreateFileW(name.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr));
  Trailer trailer{};
  const uint64_t size = program.IsOpen() ? program.GetSize() : 0;
  if (size < sizeof(trailer) || !program.Seek(size - sizeof(trailer)) || !program.Read(&trailer, sizeof(trailer)) ||
      std::memcmp(trailer.mark, kMark, sizeof(trailer.mark)) != 0 || trailer.size > size - sizeof(trailer)) {
    const fs::path folder = fs::path(name).parent_path();
    std::error_code ec;
    if (fs::exists(folder / "files", ec)) {
      return folder.wstring();
    }
    MessageBoxW(nullptr, GetTexts().failed, L"Strange Machine", MB_ICONERROR);  // Not the whole download.
    return {};
  }
  const fs::path packages = GetPlayerFolder() / "package";
  const fs::path folder = packages / std::string(trailer.id, kIdSize);
  std::error_code ec;
  if (fs::exists(folder, ec)) {
    return folder.wstring();
  }
  // A second start waits for the first one.
  HANDLE mutex = CreateMutexW(nullptr, FALSE, L"StrangeMachineUnpack");
  WaitForSingleObject(mutex, INFINITE);
  bool succeeded = fs::exists(folder, ec);
  if (!succeeded) {
    Work work{&program, size - sizeof(trailer) - trailer.size, trailer.size, packages / "new"};
    fs::remove_all(work.folder, ec);
    UnpackWithWindow(work);
    // It gets its name when it is complete. A virus scanner can still be reading it.
    for (int i = 0; work.succeeded && !succeeded && i < 50; ++i) {
      fs::rename(work.folder, folder, ec);
      succeeded = !ec;
      if (!succeeded) {
        Sleep(200);
      }
    }
    if (succeeded) {
      RemoveOthers(packages, folder);
    } else {
      fs::remove_all(work.folder, ec);
      if (!work.cancelled) {
        MessageBoxW(nullptr, GetTexts().failed, L"Strange Machine", MB_ICONERROR);
      }
    }
  }
  ReleaseMutex(mutex);
  CloseHandle(mutex);
  return succeeded ? folder.wstring() : std::wstring();
}

}  // namespace condemned

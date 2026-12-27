// The window shown before the game: installs the disc, changes settings and starts the game.

#include "launcher.h"

#include <algorithm>
#include <array>
#include <string>
#include <utility>

#include <imgui.h>

#include <rex/app/app.h>
#include <rex/string/text.h>

#include "graphics_card.h"
#include "mouse_look.h"

namespace condemned {
namespace {

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wc23-extensions"
constexpr unsigned char kFont[] = {
#embed "fonts/Roboto-Medium.ttf"
};
#pragma clang diagnostic pop

constexpr ImVec4 kBackground{0.035f, 0.035f, 0.04f, 1.0f};
constexpr ImVec4 kPaper{0.80f, 0.76f, 0.66f, 1.0f};
constexpr ImVec4 kMuted{0.52f, 0.50f, 0.45f, 1.0f};
constexpr ImVec4 kControl{0.12f, 0.12f, 0.12f, 1.0f};
constexpr ImVec4 kRed{0.55f, 0.10f, 0.08f, 1.0f};
constexpr ImVec4 kRedBright{0.68f, 0.14f, 0.11f, 1.0f};
constexpr ImVec4 kError{0.92f, 0.42f, 0.36f, 1.0f};

// The languages on the disc, with their XLanguage IDs.
struct Language {
  const char* id;
  const char* name;
};
constexpr std::array<Language, 5> kLanguages = {{
    {"1", "English"},
    {"4", "Fran\u00e7ais"},
    {"3", "Deutsch"},
    {"5", "Espa\u00f1ol"},
    {"6", "Italiano"},
}};

// Keeps a choice of the player. The runtime layer also wins over the command line, and only
// values of that layer and the config file are saved.
template <typename Setting, typename T>
void Choose(Setting& setting, const T& value) {
  static_cast<void>(setting.Set(rex::SettingLayer::kRuntime, value));
}

// Puts the keyboard focus on the item drawn next, until it has it: the first frames of the window
// cannot take it.
class FirstItem {
 public:
  explicit FirstItem(bool& wanted) : wanted_(wanted) {
    if (wanted_) {
      ImGui::SetKeyboardFocusHere();
    }
  }
  ~FirstItem() {
    if (wanted_ && ImGui::IsItemFocused()) {
      ImGui::SetNavCursorVisible(true);
      wanted_ = false;
    }
  }

 private:
  bool& wanted_;
};

}  // namespace

ImFont* Launcher::AddFont(rex::ui::IUISystem& ui) {
  ImFontConfig config;
  config.FontDataOwnedByAtlas = false;
  return ui.GetFonts().AddFontFromMemoryTTF(const_cast<unsigned char*>(kFont), sizeof(kFont),
                                            20.0f, &config);
}

Launcher::Launcher(rex::ui::IUISystem& ui, ImFont* font, LauncherSettings& settings,
                   ControlSettings& controls, std::filesystem::path game_folder)
    : ui_(ui),
      settings_(settings),
      controls_(controls),
      game_folder_(std::move(game_folder)),
      font_(font),
      page_(IsGameFolder(game_folder_) ? Page::kMain : Page::kInstall) {
  // ImGui reads this before it draws a frame, so it stays on while the launcher lives.
  ImGuiIO& io = ui_.GetImGuiIO();
  keyboard_was_on_ = (io.ConfigFlags & ImGuiConfigFlags_NavEnableKeyboard) != 0;
  io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
  io.ConfigNavEscapeClearFocusItem = false;
}

Launcher::~Launcher() {
  if (page_ == Page::kSettings) {
    Save();  // The player closed the window from the settings page.
  }
  ui_.GetImGuiIO().ConfigNavEscapeClearFocusItem = true;
  if (!keyboard_was_on_) {
    ui_.GetImGuiIO().ConfigFlags &= ~ImGuiConfigFlags_NavEnableKeyboard;
  }
}

void Launcher::Save() {
  if (auto saved = rex::app::SaveSettings(); !saved) {
    ui_.ShowMessage(rex::MessageType::kError, "Cannot save the settings", saved.error().message);
  }
}

void Launcher::Install(const std::filesystem::path& image) {
  if (page_ == Page::kInstall) {
    install_.Start(image, game_folder_);
  }
}

void Launcher::ChooseImage() {
  if (choosing_) {
    return;
  }
  choosing_ = true;
  // Not from inside Draw: the dialog waits for the player.
  ui_.PostTask([this] {
    rex::ui::FileDialogConfig config;
    config.title = "Choose your Condemned: Criminal Origins disc image";
    config.filters = {{"Xbox 360 disc image", "iso"}, {"All files", "*"}};
    const auto chosen = ui_.ShowFileDialog(config);
    choosing_ = false;
    if (!chosen) {
      ui_.ShowMessage(rex::MessageType::kError, "Cannot open the file dialog",
                      chosen.error().message +
                          "\n\nYou can also start the program with the path of the disc image.");
    } else if (!chosen->empty() && !chosen->front().empty()) {  // zenity cancels with an empty path.
      Install(chosen->front());
    }
  });
}

bool Launcher::Draw(ImGuiIO& io) {
  if (finished_) {
    return false;
  }
  if (page_ == Page::kInstall && install_.GetState() == GameInstall::State::kDone) {
    page_ = Page::kMain;
    focus_ = true;
  }

  const f32 scale = std::max(std::min(io.DisplaySize.x / 1280.0f, io.DisplaySize.y / 720.0f), 0.5f);
  const f32 width = 640.0f * scale;

  ImGui::PushFont(font_, 23.0f * scale);
  const std::array<std::pair<ImGuiCol, ImVec4>, 16> colors = {{
      {ImGuiCol_WindowBg, kBackground},
      {ImGuiCol_Text, kPaper},
      {ImGuiCol_Button, kControl},
      {ImGuiCol_ButtonHovered, kRed},
      {ImGuiCol_ButtonActive, kRedBright},
      {ImGuiCol_FrameBg, kControl},
      {ImGuiCol_FrameBgHovered, {0.18f, 0.17f, 0.17f, 1.0f}},
      {ImGuiCol_FrameBgActive, {0.22f, 0.20f, 0.20f, 1.0f}},
      {ImGuiCol_PopupBg, {0.08f, 0.08f, 0.08f, 1.0f}},
      {ImGuiCol_Header, kRed},
      {ImGuiCol_HeaderHovered, kRed},
      {ImGuiCol_HeaderActive, kRedBright},
      {ImGuiCol_SliderGrab, kRed},
      {ImGuiCol_SliderGrabActive, kRedBright},
      {ImGuiCol_CheckMark, kRedBright},
      {ImGuiCol_PlotHistogram, kRed},
  }};
  for (const auto& [index, color] : colors) {
    ImGui::PushStyleColor(index, color);
  }
  ImGui::PushStyleColor(ImGuiCol_NavCursor, kPaper);
  ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
  ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
  ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 3.0f * scale);
  ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 0.0f);
  ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(14.0f * scale, 10.0f * scale));
  ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(10.0f * scale, 12.0f * scale));

  ImGui::SetNextWindowPos({0, 0});
  ImGui::SetNextWindowSize(io.DisplaySize);
  ImGui::Begin("Launcher", nullptr,
               ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
                   ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus);
  ImGui::SetCursorPos({(io.DisplaySize.x - width) / 2, io.DisplaySize.y * 0.17f});
  ImGui::BeginGroup();
  ImGui::PushFont(font_, 58.0f * scale);
  ImGui::TextUnformatted("CONDEMNED");
  ImGui::PopFont();
  ImGui::PushStyleColor(ImGuiCol_Text, kMuted);
  ImGui::TextUnformatted("Criminal Origins");
  ImGui::PopStyleColor();
  ImGui::Dummy({width, 22.0f * scale});
  switch (page_) {
    case Page::kInstall: DrawInstall(width); break;
    case Page::kMain: DrawMain(width); break;
    case Page::kSettings: DrawSettings(width); break;
  }
  ImGui::EndGroup();
  ImGui::End();

  ImGui::PopStyleVar(6);
  ImGui::PopStyleColor(static_cast<int>(colors.size()) + 1);
  ImGui::PopFont();
  return true;
}

void Launcher::DrawInstall(f32 width) {
  const f32 wrap = ImGui::GetCursorPosX() + width;
  ImGui::PushTextWrapPos(wrap);
  if (install_.GetState() == GameInstall::State::kRunning) {
    const f32 progress = install_.GetProgress();
    ImGui::TextUnformatted(progress > 0 ? "Copying the game files..." : "Checking the disc...");
    ImGui::ProgressBar(progress, {width, 0});
    ImGui::PopTextWrapPos();
    if (ImGui::Button("Cancel", {width, 0})) {
      install_.Stop();
      focus_ = true;
    }
    return;
  }
  ImGui::TextUnformatted(
      "Choose the disc image (ISO) of your own Xbox 360 copy, USA and Europe version. The game "
      "files are copied once and take about 3.5 GB. The image is not needed after that.");
  if (install_.GetState() == GameInstall::State::kFailed) {
    ImGui::PushStyleColor(ImGuiCol_Text, kError);
    ImGui::TextUnformatted(install_.GetError().c_str());
    ImGui::PopStyleColor();
  }
  ImGui::PopTextWrapPos();
  if (FirstItem first(focus_); ImGui::Button("Choose disc image", {width, 0})) {
    ChooseImage();
  }
  if (ImGui::Button("Quit", {width, 0})) {
    rex::app::RequestShutdown(0);
  }
}

void Launcher::DrawMain(f32 width) {
  if (FirstItem first(focus_); ImGui::Button("Play", {width, 0})) {
    finished_ = true;
  }
  if (ImGui::Button("Settings", {width, 0})) {
    page_ = Page::kSettings;
    focus_ = true;
  }
  if (ImGui::Button("Quit", {width, 0})) {
    rex::app::RequestShutdown(0);
  }
}

void Launcher::DrawSettings(f32 width) {
  const f32 column = width * 0.4f;  // From the left of the group.
  const auto label = [&](const char* text) {
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted(text);
    ImGui::SameLine(column);
    ImGui::SetNextItemWidth(width * 0.6f);
  };

  if (auto found = REX_SETTINGS().Find("kernel.user_language"); found) {
    rex::SettingBase& language = **found;
    const std::string current = language.GetText();
    const char* name = "Other";
    for (const Language& entry : kLanguages) {
      name = current == entry.id ? entry.name : name;
    }
    label("Game language");
    if (ImGui::BeginCombo("##language", name)) {
      for (const Language& entry : kLanguages) {
        if (ImGui::Selectable(entry.name, current == entry.id)) {
          static_cast<void>(language.SetText(rex::SettingLayer::kRuntime, entry.id));
        }
        if (current == entry.id) {
          ImGui::SetItemDefaultFocus();
        }
      }
      ImGui::EndCombo();
    }
  }

  f32 sensitivity = static_cast<f32>(controls_.mouse_sensitivity.Get());
  label("Mouse sensitivity");
  if (ImGui::SliderFloat("##sensitivity", &sensitivity, 0.1f, 5.0f, "%.2f",
                         ImGuiSliderFlags_Logarithmic | ImGuiSliderFlags_AlwaysClamp)) {
    Choose(controls_.mouse_sensitivity, static_cast<f64>(sensitivity));
  }

  const std::string card = settings_.graphics_card.Get();
  const GraphicsCard* used = FindGraphicsCard(card);
  label("Graphics card");
  if (ImGui::BeginCombo("##card", used ? used->name.c_str() : "None found")) {
    for (const GraphicsCard& entry : GetGraphicsCards()) {
      ImGui::PushID(entry.index);
      if (ImGui::Selectable(entry.name.c_str(), &entry == used)) {
        Choose(settings_.graphics_card, entry.name);
      }
      if (&entry == used) {
        ImGui::SetItemDefaultFocus();
      }
      ImGui::PopID();
    }
    ImGui::EndCombo();
  }

  auto& fullscreen = ui_.GetSettings().fullscreen;
  bool full = fullscreen.Get();
  label("Fullscreen");
  if (ImGui::Checkbox("##fullscreen", &full)) {
    Choose(fullscreen, full);
  }

  bool show = settings_.show.Get();
  label("Show this window first");
  if (ImGui::Checkbox("##show", &show)) {
    Choose(settings_.show, show);
  }
  if (!show) {
    ImGui::PushStyleColor(ImGuiCol_Text, kMuted);
    ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + width);
    ImGui::TextUnformatted("The game will start directly. To see this window again, press Escape "
                           "in its main menu and choose Launcher.");
    ImGui::PopTextWrapPos();
    ImGui::PopStyleColor();
  }

  bool back = ImGui::IsKeyPressed(ImGuiKey_Escape, false) && !ImGui::IsAnyItemActive() &&
              !ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopup);
  {
    FirstItem first(focus_);
    back |= ImGui::Button("Back", {width, 0});
  }
  if (back) {
    Save();
    page_ = Page::kMain;
    focus_ = true;
  }
}

}  // namespace condemned

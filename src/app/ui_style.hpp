#pragma once
#include <imgui.h>

namespace viewxr::ui {
struct Metrics {
  static constexpr float menu_height=24;
  static constexpr float toolbar_height=31;
  static constexpr float left_width=214;
  static constexpr float right_width=282;
  static constexpr float bottom_height=175;
  static constexpr float icon_size=16;
  static constexpr float row_height=21;
};

enum class Icon { Play, Stop, Sample, Model, Camera, Grid, Folder, Console, Texture };
struct Fonts { ImFont* regular=nullptr; ImFont* mono=nullptr; };

void apply_style();
Fonts load_fonts();
void draw_icon(ImDrawList* list, ImVec2 position, Icon icon, ImU32 color);
bool icon_button(const char* id, Icon icon, const char* label, ImVec2 size={0,0});
void icon_text(Icon icon, const char* label);
void panel_header(const char* label);
} // namespace viewxr::ui

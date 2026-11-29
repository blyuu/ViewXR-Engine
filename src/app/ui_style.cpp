#include "ui_style.hpp"
#include <filesystem>
#include <string>

namespace viewxr::ui {
namespace {
ImVec4 rgba(int r,int g,int b){return {r/255.0f,g/255.0f,b/255.0f,1};}
}

void apply_style(){
  ImGui::StyleColorsDark();auto& s=ImGui::GetStyle();auto& c=s.Colors;
  s.WindowRounding=0;s.ChildRounding=0;s.FrameRounding=0;s.PopupRounding=0;s.ScrollbarRounding=0;
  s.GrabRounding=0;s.TabRounding=0;s.WindowBorderSize=1;s.ChildBorderSize=0;s.FrameBorderSize=1;
  s.WindowPadding={7,5};s.FramePadding={5,3};s.ItemSpacing={5,3};s.ItemInnerSpacing={5,3};
  s.IndentSpacing=14;s.ScrollbarSize=12;s.GrabMinSize=8;
  c[ImGuiCol_Text]=rgba(214,214,214);c[ImGuiCol_TextDisabled]=rgba(142,142,142);
  c[ImGuiCol_WindowBg]=rgba(45,45,45);c[ImGuiCol_ChildBg]=rgba(45,45,45);
  c[ImGuiCol_PopupBg]=rgba(48,48,48);c[ImGuiCol_Border]=rgba(65,65,65);
  c[ImGuiCol_FrameBg]=rgba(55,55,55);c[ImGuiCol_FrameBgHovered]=rgba(68,68,68);c[ImGuiCol_FrameBgActive]=rgba(72,72,72);
  c[ImGuiCol_TitleBg]=rgba(48,48,48);c[ImGuiCol_TitleBgActive]=rgba(48,48,48);c[ImGuiCol_MenuBarBg]=rgba(48,48,48);
  c[ImGuiCol_Button]=rgba(57,57,57);c[ImGuiCol_ButtonHovered]=rgba(72,72,72);c[ImGuiCol_ButtonActive]=rgba(79,79,79);
  c[ImGuiCol_Header]=rgba(55,55,55);c[ImGuiCol_HeaderHovered]=rgba(70,70,70);c[ImGuiCol_HeaderActive]=rgba(75,75,75);
  c[ImGuiCol_Tab]=rgba(48,48,48);c[ImGuiCol_TabHovered]=rgba(68,68,68);
  c[ImGuiCol_TabSelected]=rgba(57,57,57);c[ImGuiCol_TabDimmed]=rgba(45,45,45);c[ImGuiCol_TabDimmedSelected]=rgba(54,54,54);
  c[ImGuiCol_CheckMark]=rgba(118,156,199);c[ImGuiCol_SliderGrab]=rgba(138,138,138);c[ImGuiCol_SliderGrabActive]=rgba(118,156,199);
  c[ImGuiCol_Separator]=rgba(66,66,66);c[ImGuiCol_ResizeGrip]=rgba(60,60,60);
  c[ImGuiCol_NavHighlight]=rgba(118,156,199);c[ImGuiCol_TextSelectedBg]={0.24f,0.38f,0.56f,0.55f};
  c[ImGuiCol_ScrollbarBg]=rgba(42,42,42);c[ImGuiCol_ScrollbarGrab]=rgba(76,76,76);
  c[ImGuiCol_ScrollbarGrabHovered]=rgba(91,91,91);c[ImGuiCol_ScrollbarGrabActive]=rgba(106,106,106);
}

Fonts load_fonts(){
  Fonts f;auto& io=ImGui::GetIO();
#ifdef _WIN32
  constexpr const char* normal="C:/Windows/Fonts/segoeui.ttf";
  constexpr const char* mono="C:/Windows/Fonts/consola.ttf";
#elif defined(__APPLE__)
  constexpr const char* normal="/System/Library/Fonts/Supplemental/Arial.ttf";
  constexpr const char* mono="/System/Library/Fonts/Menlo.ttc";
#else
  constexpr const char* normal="/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf";
  constexpr const char* mono="/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf";
#endif
  if(std::filesystem::exists(normal))f.regular=io.Fonts->AddFontFromFileTTF(normal,13.0f);
  if(!f.regular)f.regular=io.Fonts->AddFontDefault();
  if(std::filesystem::exists(mono))f.mono=io.Fonts->AddFontFromFileTTF(mono,12.5f);
  if(!f.mono)f.mono=f.regular;
  io.FontDefault=f.regular;return f;
}

void draw_icon(ImDrawList* d,ImVec2 p,Icon icon,ImU32 color){
  const float x=p.x,y=p.y;auto line=[&](float ax,float ay,float bx,float by){d->AddLine({x+ax,y+ay},{x+bx,y+by},color,1.0f);};
  switch(icon){
    case Icon::Play:d->AddTriangleFilled({x+5,y+3},{x+5,y+13},{x+12,y+8},color);break;
    case Icon::Stop:d->AddRectFilled({x+4,y+4},{x+12,y+12},color);break;
    case Icon::Sample:d->AddCircle({x+8,y+8},5,color,12,1);line(8,1,8,4);line(8,12,8,15);line(1,8,4,8);line(12,8,15,8);break;
    case Icon::Model:d->AddRect({x+3,y+4},{x+13,y+12},color,0,1);line(3,4,8,1);line(13,4,8,1);line(8,1,8,9);line(3,12,8,15);line(13,12,8,15);line(8,9,8,15);break;
    case Icon::Camera:d->AddRect({x+2,y+5},{x+11,y+12},color,0,1);line(11,7,15,5);line(15,5,15,12);line(15,12,11,10);break;
    case Icon::Grid:for(int i=3;i<=12;i+=4){line(float(i),2,float(i),14);line(2,float(i),14,float(i));}break;
    case Icon::Folder:d->AddRect({x+2,y+5},{x+14,y+13},color,0,1);line(2,5,5,2);line(5,2,9,2);line(9,2,11,5);break;
    case Icon::Console:d->AddRect({x+2,y+3},{x+14,y+13},color,0,1);line(4,6,7,8);line(7,8,4,10);line(9,10,12,10);break;
    case Icon::Texture:d->AddRect({x+2,y+2},{x+14,y+14},color,0,1);d->AddCircleFilled({x+6,y+6},1,color);line(3,12,8,8);line(8,8,11,11);line(11,11,14,8);break;
  }
}

bool icon_button(const char* id,Icon icon,const char* label,ImVec2 size){
  std::string caption="      ";caption+=label;caption+="##";caption+=id;
  const bool clicked=ImGui::Button(caption.c_str(),size);
  ImVec2 p=ImGui::GetItemRectMin(),q=ImGui::GetItemRectMax();
  draw_icon(ImGui::GetWindowDrawList(),{p.x+4,p.y+(q.y-p.y-Metrics::icon_size)*0.5f},icon,ImGui::GetColorU32(ImGuiCol_Text));
  return clicked;
}
void icon_text(Icon icon,const char* label){
  ImVec2 p=ImGui::GetCursorScreenPos();draw_icon(ImGui::GetWindowDrawList(),p,icon,ImGui::GetColorU32(ImGuiCol_TextDisabled));
  ImGui::Dummy({Metrics::icon_size,Metrics::icon_size});ImGui::SameLine(0,4);ImGui::TextUnformatted(label);
}
void panel_header(const char* label){
  ImGui::TextUnformatted(label);ImGui::Separator();
}
} // namespace viewxr::ui

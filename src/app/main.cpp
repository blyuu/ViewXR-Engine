#include "core.hpp"
#include "ui_style.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>
#include <GLFW/glfw3.h>
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl2.h>
#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <stb_image_write.h>

using viewxr::Vec3;
namespace {
namespace ui=viewxr::ui;
ui::Fonts fonts;
constexpr float pi=3.1415926535f;
constexpr float pane_left=ui::Metrics::left_width,pane_right=ui::Metrics::right_width;
constexpr float pane_top=ui::Metrics::menu_height+ui::Metrics::toolbar_height,pane_bottom=ui::Metrics::bottom_height;
std::filesystem::path path_from_utf8(const char* value){return std::filesystem::path(std::u8string(reinterpret_cast<const char8_t*>(value)));}
struct App {
  viewxr::Mesh mesh=viewxr::Mesh::demo_cube();
  std::vector<viewxr::GazeSample> samples;
  std::vector<std::string> console;
  std::array<char,1024> path{};
  float yaw=0.0f,pitch=0.08f,distance=5.8f,heat_radius=0.55f;
  float gaze_yaw_deg=0.0f,gaze_pitch_deg=0.0f;
  Vec3 target{};
  bool vr_preview=false, wireframe=false, show_grid=true, gaze_overlay=true, texture_enabled=false, console_tab=false;
  GLuint texture=0;
  std::array<char,1024> texture_path{};
  bool dragging=false; double last_x=0,last_y=0;
  double started=0;
  std::string status;
  void log(std::string msg){console.push_back(std::move(msg));if(console.size()>100)console.erase(console.begin());status=console.back();}
  Vec3 eye() const {float cp=std::cos(pitch);return target+Vec3{std::sin(yaw)*cp,std::sin(pitch),std::cos(yaw)*cp}*distance;}
  Vec3 forward() const {return viewxr::normalized(target-eye());}
  viewxr::Ray active_ray() const {
    Vec3 f=forward();
    if(!vr_preview)return {eye(),f};
    return viewxr::make_virtual_gaze_ray(eye(),f,gaze_yaw_deg,gaze_pitch_deg);
  }
  void stamp(){
    auto hit=mesh.intersect(active_ray());
    if(!hit.found){log("No mesh under the active reticle.");return;}
    mesh.stamp(hit.position,heat_radius);
    samples.push_back({glfwGetTime()-started,vr_preview?viewxr::SampleMode::VirtualVR:viewxr::SampleMode::Monitor,hit.position,hit.triangle});
    char message[160];std::snprintf(message,sizeof(message),"Hit %s triangle %zu at (%.3f, %.3f, %.3f)",vr_preview?"Virtual VR":"Monitor",hit.triangle,hit.position.x,hit.position.y,hit.position.z);
    log(message);
  }
};

bool load_texture(App& app,const std::filesystem::path& path){
  int width=0,height=0,channels=0;
  std::ifstream stream(path,std::ios::binary);
  if(!stream){app.log("Texture file cannot be opened.");return false;}
  std::vector<unsigned char> data(std::istreambuf_iterator<char>{stream},{});
  if(data.empty()||data.size()>100'000'000){app.log("Texture file is empty or too large.");return false;}
  stbi_set_flip_vertically_on_load(1);
  unsigned char* pixels=stbi_load_from_memory(data.data(),int(data.size()),&width,&height,&channels,4);
  if(!pixels){const char* reason=stbi_failure_reason();app.log(std::string("Texture load failed: ")+(reason?reason:"unknown decoder error"));return false;}
  if(app.texture)glDeleteTextures(1,&app.texture);
  glGenTextures(1,&app.texture);glBindTexture(GL_TEXTURE_2D,app.texture);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP);
  glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,width,height,0,GL_RGBA,GL_UNSIGNED_BYTE,pixels);
  stbi_image_free(pixels);
  app.texture_enabled=true;
  std::snprintf(app.texture_path.data(),app.texture_path.size(),"%s",path.string().c_str());
  app.log("Loaded UV texture: "+path.filename().string());return true;
}
bool load_model(App& app,const std::filesystem::path& path){
  std::string error;
  if(!app.mesh.load_obj(path,error)){app.log("Model load failed: "+error);return false;}
  app.samples.clear();app.mesh.clear_heat();
  auto texture_path=path;texture_path.replace_extension(".png");
  if(std::filesystem::exists(texture_path)){load_texture(app,texture_path);app.texture_enabled=false;}
  else{app.texture_enabled=false;app.texture_path[0]='\0';app.log("No matching PNG texture; showing shaded mesh.");}
  app.log("Loaded model: "+app.mesh.source);return true;
}

void draw_world(const App& app,int x,int y,int w,int h,int fbw,int fbh){
  if(w<=0||h<=0)return;
  glViewport(x,fbh-y-h,w,h);glEnable(GL_SCISSOR_TEST);glScissor(x,fbh-y-h,w,h);
  glClearColor(0.19f,0.19f,0.19f,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);glEnable(GL_DEPTH_TEST);
  glMatrixMode(GL_PROJECTION);glLoadIdentity();
  float fov=(app.vr_preview?95.0f:60.0f)*pi/180.0f;
  double top=0.08*std::tan(fov/2);double right=top*double(w)/h;
  glFrustum(-right,right,-top,top,0.08,200.0);
  auto e=app.eye(),f=app.forward();Vec3 rightv=viewxr::normalized(viewxr::cross(f,{0,1,0}));Vec3 up=viewxr::cross(rightv,f);
  const GLfloat view[16]={rightv.x,up.x,-f.x,0,rightv.y,up.y,-f.y,0,rightv.z,up.z,-f.z,0,
    -viewxr::dot(rightv,e),-viewxr::dot(up,e),viewxr::dot(f,e),1};
  glMatrixMode(GL_MODELVIEW);glLoadMatrixf(view);
  if(app.show_grid){
    glDisable(GL_DEPTH_TEST);glBegin(GL_LINES);
    for(int i=-10;i<=10;i++){
      float gray=i==0?0.29f:0.245f;glColor3f(gray,gray,gray);
      glVertex3f(float(i),-1.8f,-10);glVertex3f(float(i),-1.8f,10);
      glVertex3f(-10,-1.8f,float(i));glVertex3f(10,-1.8f,float(i));
    }glEnd();glEnable(GL_DEPTH_TEST);
  }
  bool textured=app.texture_enabled&&app.texture!=0&&!app.mesh.texcoords.empty()&&!app.wireframe;
  if(textured){glEnable(GL_TEXTURE_2D);glEnable(GL_ALPHA_TEST);glAlphaFunc(GL_GREATER,0.05f);glBindTexture(GL_TEXTURE_2D,app.texture);glTexEnvi(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE,GL_MODULATE);}
  glPolygonMode(GL_FRONT_AND_BACK,app.wireframe?GL_LINE:GL_FILL);
  glBegin(GL_TRIANGLES);
  for(const auto& t:app.mesh.triangles){
    Vec3 a=app.mesh.vertices[t.a],b=app.mesh.vertices[t.b],c=app.mesh.vertices[t.c];
    Vec3 normal=viewxr::normalized(viewxr::cross(b-a,c-a));
    float light=0.83f+0.17f*std::abs(viewxr::dot(normal,viewxr::normalized({-0.5f,0.9f,0.6f})));
    const int ids[3]={t.a,t.b,t.c},uv_ids[3]={t.ta,t.tb,t.tc};
    for(int k=0;k<3;k++){int id=ids[k];float q=app.mesh.heat[id];
      if(textured&&uv_ids[k]>=0&&uv_ids[k]<int(app.mesh.texcoords.size())){auto uv=app.mesh.texcoords[uv_ids[k]];glTexCoord2f(uv.x,uv.y);}
      if(textured)glColor3f(light,(1.0f-0.72f*q)*light,(1.0f-0.80f*q)*light);
      else glColor3f((0.78f+0.22f*q)*light,(0.78f-0.45f*q)*light,(0.78f-0.55f*q)*light);
      auto v=app.mesh.vertices[id];glVertex3f(v.x,v.y,v.z);
    }
  }glEnd();glPolygonMode(GL_FRONT_AND_BACK,GL_FILL);if(textured){glDisable(GL_ALPHA_TEST);glDisable(GL_TEXTURE_2D);}
  glDisable(GL_DEPTH_TEST);glDisable(GL_SCISSOR_TEST);glViewport(0,0,fbw,fbh);
}
void draw_ui(App& a,GLFWwindow* window,int winw,int winh,float sx,float sy){
  const ImGuiWindowFlags flags=ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoResize|ImGuiWindowFlags_NoCollapse|ImGuiWindowFlags_NoTitleBar;
  ImGui::SetNextWindowPos({0,0});ImGui::SetNextWindowSize({float(winw),ui::Metrics::menu_height});
  ImGui::Begin("Menu",nullptr,flags|ImGuiWindowFlags_MenuBar);
  if(ImGui::BeginMenuBar()){
    if(ImGui::BeginMenu("File")){
      if(ImGui::MenuItem("Load OBJ from path"))load_model(a,path_from_utf8(a.path.data()));
      if(ImGui::MenuItem("Export samples.csv")){std::string e;if(viewxr::export_csv("samples.csv",a.samples,e))a.log("Exported samples.csv.");else a.log(e);}
      ImGui::EndMenu();
    }
    if(ImGui::BeginMenu("View")){
      ImGui::MenuItem("Grid",nullptr,&a.show_grid);ImGui::MenuItem("Wireframe",nullptr,&a.wireframe);
      ImGui::MenuItem("UV texture",nullptr,&a.texture_enabled,a.texture!=0);
      ImGui::MenuItem("Virtual VR simulation",nullptr,&a.vr_preview);
      ImGui::EndMenu();
    }
    if(ImGui::BeginMenu("Sampling")){
      if(ImGui::MenuItem("Record center hit","V"))a.stamp();
      if(ImGui::MenuItem("Clear samples")){a.mesh.clear_heat();a.samples.clear();a.log("Samples cleared.");}
      ImGui::EndMenu();
    }
    ImGui::EndMenuBar();
  }ImGui::End();

  ImGui::SetNextWindowPos({0,ui::Metrics::menu_height});ImGui::SetNextWindowSize({float(winw),ui::Metrics::toolbar_height});
  ImGui::Begin("Toolbar",nullptr,flags);
  ImGui::TextUnformatted("ViewXR Engine");ImGui::SameLine();ImGui::TextDisabled("Prototype");
  ImGui::SameLine(float(winw)*0.40f);
  if(ui::icon_button("mode",a.vr_preview?ui::Icon::Stop:ui::Icon::Play,a.vr_preview?"Stop simulation":"Virtual VR"))a.vr_preview=!a.vr_preview;
  ImGui::SameLine();if(ui::icon_button("sample",ui::Icon::Sample,"Sample"))a.stamp();
  ImGui::SameLine();if(ImGui::Button("Clear")){a.mesh.clear_heat();a.samples.clear();a.log("Samples cleared.");}
  ImGui::SameLine();ImGui::TextDisabled("%s",a.vr_preview?"Virtual HMD active":"Monitor");
  ImGui::SameLine(float(winw)-250);ImGui::TextDisabled("VR device: not connected");ImGui::End();

  ImGui::SetNextWindowPos({0,pane_top});ImGui::SetNextWindowSize({pane_left,float(winh)-pane_top-pane_bottom});
  ImGui::Begin("Hierarchy",nullptr,flags);ui::panel_header("Hierarchy");
  if(ImGui::TreeNodeEx("Scene",ImGuiTreeNodeFlags_DefaultOpen)){
    ui::icon_text(ui::Icon::Camera,"Camera");
    ui::icon_text(ui::Icon::Model,a.mesh.source.c_str());
    if(a.show_grid)ui::icon_text(ui::Icon::Grid,"Grid");
    ImGui::TreePop();
  }ImGui::End();

  ImGui::SetNextWindowPos({float(winw)-pane_right,pane_top});ImGui::SetNextWindowSize({pane_right,float(winh)-pane_top});
  ImGui::Begin("Inspector",nullptr,flags);ui::panel_header("Inspector");
  ui::icon_text(ui::Icon::Model,a.mesh.source.c_str());
  if(ImGui::CollapsingHeader("Camera",ImGuiTreeNodeFlags_DefaultOpen)){
    ImGui::SetNextItemWidth(135);ImGui::SliderFloat("Yaw",&a.yaw,-pi,pi,"%.2f");
    ImGui::SetNextItemWidth(135);ImGui::SliderFloat("Pitch",&a.pitch,-1.4f,1.4f,"%.2f");
    ImGui::SetNextItemWidth(135);ImGui::SliderFloat("Distance",&a.distance,2.5f,15.0f,"%.2f");
  }
  if(ImGui::CollapsingHeader("Mesh",ImGuiTreeNodeFlags_DefaultOpen)){
    ImGui::PushFont(fonts.mono);
    ImGui::Text("vertices  %zu",a.mesh.vertices.size());ImGui::Text("triangles %zu",a.mesh.triangles.size());ImGui::Text("uvs       %zu",a.mesh.texcoords.size());
    ImGui::PopFont();
  }
  if(ImGui::CollapsingHeader("Display",ImGuiTreeNodeFlags_DefaultOpen)){
    ImGui::Checkbox("Wireframe",&a.wireframe);ImGui::SameLine(135);ImGui::Checkbox("Grid",&a.show_grid);
    ImGui::Checkbox("UV texture",&a.texture_enabled);
    ImGui::SetNextItemWidth(-1);ImGui::InputText("##texturepath",a.texture_path.data(),a.texture_path.size());
    if(ui::icon_button("texture",ui::Icon::Texture,"Load PNG"))load_texture(a,path_from_utf8(a.texture_path.data()));
  }
  if(ImGui::CollapsingHeader("Sampling",ImGuiTreeNodeFlags_DefaultOpen)){
    ImGui::TextUnformatted("Ray");ImGui::SameLine(75);ImGui::TextUnformatted(a.vr_preview?"virtual gaze":"camera center");
    ImGui::PushFont(fonts.mono);ImGui::Text("hits  %zu",a.samples.size());ImGui::PopFont();
    auto aim=a.mesh.intersect(a.active_ray());
    ImGui::PushFont(fonts.mono);
    if(aim.found)ImGui::Text("aim   %.3f  %.3f  %.3f",aim.position.x,aim.position.y,aim.position.z);
    else ImGui::TextUnformatted("aim   no mesh hit");
    ImGui::PopFont();
    ImGui::SetNextItemWidth(135);ImGui::SliderFloat("Radius",&a.heat_radius,0.15f,1.5f,"%.2f");
    ImGui::Checkbox("Reticle",&a.gaze_overlay);
    if(ImGui::Button("Export CSV")){std::string e;if(viewxr::export_csv("samples.csv",a.samples,e))a.log("Exported samples.csv.");else a.log(e);}
  }
  if(ImGui::CollapsingHeader("Virtual HMD",ImGuiTreeNodeFlags_DefaultOpen)){
    ImGui::TextDisabled("VR device: not connected");
    ImGui::TextUnformatted(a.vr_preview?"Simulation: active":"Simulation: stopped");
    if(a.vr_preview){
      ImGui::SetNextItemWidth(135);ImGui::SliderFloat("Gaze yaw",&a.gaze_yaw_deg,-15.0f,15.0f,"%.1f deg");
      ImGui::SetNextItemWidth(135);ImGui::SliderFloat("Gaze pitch",&a.gaze_pitch_deg,-15.0f,15.0f,"%.1f deg");
      if(ImGui::Button("Center gaze")){a.gaze_yaw_deg=0;a.gaze_pitch_deg=0;}
    }
  }
  if(ImGui::CollapsingHeader("Mode comparison",ImGuiTreeNodeFlags_DefaultOpen)){
    const viewxr::GazeSample *monitor=nullptr,*virtual_vr=nullptr;
    for(auto it=a.samples.rbegin();it!=a.samples.rend();++it){
      if(it->mode==viewxr::SampleMode::Monitor&&!monitor)monitor=&*it;
      if(it->mode==viewxr::SampleMode::VirtualVR&&!virtual_vr)virtual_vr=&*it;
      if(monitor&&virtual_vr)break;
    }
    ImGui::PushFont(fonts.mono);
    if(monitor)ImGui::Text("Monitor    %.3f %.3f %.3f",monitor->point.x,monitor->point.y,monitor->point.z);
    else ImGui::TextUnformatted("Monitor    no sample");
    if(virtual_vr)ImGui::Text("Virtual VR %.3f %.3f %.3f",virtual_vr->point.x,virtual_vr->point.y,virtual_vr->point.z);
    else ImGui::TextUnformatted("Virtual VR no sample");
    if(auto comparison=viewxr::compare_latest(a.samples)){
      ImGui::Separator();
      ImGui::Text("delta      %.3f %.3f %.3f",comparison->delta.x,comparison->delta.y,comparison->delta.z);
      ImGui::Text("distance   %.3f",comparison->distance);
    }
    ImGui::PopFont();
  }
  ImGui::End();

  float midw=std::max(1.0f,float(winw)-pane_left-pane_right);
  ImGui::SetNextWindowPos({0,float(winh)-pane_bottom});ImGui::SetNextWindowSize({float(winw)-pane_right,pane_bottom});
  ImGui::Begin("ProjectConsole",nullptr,flags);
  if(ui::icon_button("project_tab",ui::Icon::Folder,"Project"))a.console_tab=false;ImGui::SameLine();
  if(ui::icon_button("console_tab",ui::Icon::Console,"Console"))a.console_tab=true;ImGui::Separator();
  if(a.console_tab){ImGui::PushFont(fonts.mono);for(auto it=a.console.rbegin();it!=a.console.rend();++it)ImGui::TextUnformatted(it->c_str());ImGui::PopFont();}
  else{
    ui::icon_text(ui::Icon::Model,a.mesh.source.c_str());
    if(a.texture_path[0]){ImGui::SameLine(260);ui::icon_text(ui::Icon::Texture,std::filesystem::path(a.texture_path.data()).filename().string().c_str());}
    ImGui::SetNextItemWidth(std::max(180.0f,float(winw)-pane_right-118));ImGui::InputText("##modelpath",a.path.data(),a.path.size());ImGui::SameLine();
    if(ImGui::Button("Load OBJ"))load_model(a,path_from_utf8(a.path.data()));
  }ImGui::End();

  ImGui::SetNextWindowPos({pane_left,pane_top});ImGui::SetNextWindowSize({midw,float(winh)-pane_top-pane_bottom});
  ImGui::Begin("Scene",nullptr,flags|ImGuiWindowFlags_NoBackground);
  ImGui::TextUnformatted("Scene");ImGui::SameLine();ImGui::TextDisabled("%s",a.vr_preview?"Virtual VR":"Perspective");
  float gaze_x=0,gaze_y=0;
  if(a.vr_preview){
    float viewport_h=float(winh)-pane_top-pane_bottom;
    float aspect=midw/viewport_h;
    float half_tan=std::tan(95.0f*pi/360.0f);
    gaze_x=std::tan(a.gaze_yaw_deg*pi/180.0f)/half_tan/aspect*midw*0.5f;
    gaze_y=-std::tan(a.gaze_pitch_deg*pi/180.0f)/half_tan*viewport_h*0.5f;
  }
  ImGui::SetCursorPos({midw/2-5+gaze_x,(float(winh)-pane_top-pane_bottom)/2-6+gaze_y});
  if(a.gaze_overlay)ImGui::TextColored({1,0.55f,0.2f,1},"+");
  ImGui::End();
  (void)window;(void)sx;(void)sy;
}
}

int main(int argc,char** argv){
  const bool demo_capture=argc>1&&std::string(argv[1])=="--demo-screenshot";
  const bool monitor_capture=argc>1&&std::string(argv[1])=="--monitor-demo-screenshot";
  const bool vr_capture=argc>1&&std::string(argv[1])=="--vr-demo-screenshot";
  const bool wireframe_capture=argc>1&&std::string(argv[1])=="--wireframe-screenshot";
  const bool capture=demo_capture||monitor_capture||vr_capture||wireframe_capture||(argc>1&&std::string(argv[1])=="--screenshot");
  const char* capture_path=argc>2?argv[2]:"prototype-preview.png";
  if(!glfwInit())return 1;
  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,2);glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,1);
  if(capture)glfwWindowHint(GLFW_VISIBLE,GLFW_FALSE);
  GLFWwindow* window=glfwCreateWindow(1500,900,"ViewXR Engine - Prototype",nullptr,nullptr);
  if(!window){glfwTerminate();return 1;}glfwMakeContextCurrent(window);glfwSwapInterval(1);
  IMGUI_CHECKVERSION();ImGui::CreateContext();ui::apply_style();fonts=ui::load_fonts();
  ImGui_ImplGlfw_InitForOpenGL(window,true);ImGui_ImplOpenGL2_Init();
  App app;app.started=glfwGetTime();
  auto sample=std::filesystem::absolute(argv[0]).parent_path()/"assets"/"sample.obj";
  if(!std::filesystem::exists(sample))sample=std::filesystem::path(VIEWXR_ASSET_DIR)/"sample.obj";
  auto sample_utf8=sample.u8string();
  std::snprintf(app.path.data(),app.path.size(),"%s",reinterpret_cast<const char*>(sample_utf8.c_str()));
  load_model(app,sample);
  if(demo_capture){app.stamp();app.vr_preview=true;app.gaze_yaw_deg=5.0f;app.stamp();}
  if(monitor_capture){app.yaw=0.42f;app.distance=3.4f;app.stamp();}
  if(vr_capture){app.vr_preview=true;app.distance=3.2f;app.gaze_yaw_deg=-4.0f;app.stamp();}
  if(wireframe_capture){app.wireframe=true;app.yaw=0.3f;app.distance=4.8f;}
  glfwSetWindowUserPointer(window,&app);
  glfwSetScrollCallback(window,[](GLFWwindow* w,double,double delta){auto& a=*static_cast<App*>(glfwGetWindowUserPointer(w));a.distance=std::clamp(a.distance-float(delta)*0.45f,2.5f,15.0f);});
  glfwSetDropCallback(window,[](GLFWwindow* w,int count,const char** paths){
    if(count<=0)return;auto& a=*static_cast<App*>(glfwGetWindowUserPointer(w));
    if(load_model(a,path_from_utf8(paths[0])))std::snprintf(a.path.data(),a.path.size(),"%s",paths[0]);
  });
  bool old_space=false,old_v=false;double last_time=glfwGetTime();
  while(!glfwWindowShouldClose(window)){
    glfwPollEvents();int winw,winh,fbw,fbh;glfwGetWindowSize(window,&winw,&winh);glfwGetFramebufferSize(window,&fbw,&fbh);
    if(winw<700||winh<400){glfwWaitEventsTimeout(0.05);continue;}
    double now=glfwGetTime(),dt=std::min(0.1,now-last_time);last_time=now;
    double mx,my;glfwGetCursorPos(window,&mx,&my);
    bool in_scene=mx>pane_left&&mx<winw-pane_right&&my>pane_top&&my<winh-pane_bottom;
    bool right=glfwGetMouseButton(window,GLFW_MOUSE_BUTTON_RIGHT)==GLFW_PRESS;
    if(right&&in_scene){if(app.dragging){app.yaw+=float((mx-app.last_x)*0.006);app.pitch=std::clamp(app.pitch+float((my-app.last_y)*0.006),-1.4f,1.4f);}app.dragging=true;}else app.dragging=false;
    app.last_x=mx;app.last_y=my;
    bool space=glfwGetKey(window,GLFW_KEY_SPACE)==GLFW_PRESS,v=glfwGetKey(window,GLFW_KEY_V)==GLFW_PRESS;
    if(space&&!old_space){app.vr_preview=!app.vr_preview;app.log(app.vr_preview?"VR preview enabled (desktop simulation).":"Monitor mode enabled.");}
    if(v&&!old_v)app.stamp();old_space=space;old_v=v;
    if(in_scene&&!ImGui::GetIO().WantTextInput){Vec3 rightv=viewxr::normalized(viewxr::cross(app.forward(),{0,1,0}));float step=float(dt)*2.0f;
      if(glfwGetKey(window,GLFW_KEY_W)==GLFW_PRESS)app.target=app.target+app.forward()*step;
      if(glfwGetKey(window,GLFW_KEY_S)==GLFW_PRESS)app.target=app.target-app.forward()*step;
      if(glfwGetKey(window,GLFW_KEY_A)==GLFW_PRESS)app.target=app.target-rightv*step;
      if(glfwGetKey(window,GLFW_KEY_D)==GLFW_PRESS)app.target=app.target+rightv*step;
    }
    glViewport(0,0,fbw,fbh);glClearColor(0.13f,0.13f,0.14f,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    float sx=float(fbw)/winw,sy=float(fbh)/winh;
    draw_world(app,int(pane_left*sx),int(pane_top*sy),int((winw-pane_left-pane_right)*sx),int((winh-pane_top-pane_bottom)*sy),fbw,fbh);
    ImGui_ImplOpenGL2_NewFrame();ImGui_ImplGlfw_NewFrame();ImGui::NewFrame();draw_ui(app,window,winw,winh,sx,sy);
    ImGui::Render();ImGui_ImplOpenGL2_RenderDrawData(ImGui::GetDrawData());
    if(capture){
      std::vector<unsigned char> pixels(std::size_t(fbw)*fbh*3),flipped(pixels.size());
      glPixelStorei(GL_PACK_ALIGNMENT,1);glReadPixels(0,0,fbw,fbh,GL_RGB,GL_UNSIGNED_BYTE,pixels.data());
      for(int row=0;row<fbh;row++)std::copy_n(pixels.data()+std::size_t(row)*fbw*3,std::size_t(fbw)*3,flipped.data()+std::size_t(fbh-1-row)*fbw*3);
      if(!stbi_write_png(capture_path,fbw,fbh,3,flipped.data(),fbw*3))std::fprintf(stderr,"Screenshot export failed\n");
      break;
    }
    glfwSwapBuffers(window);
  }
  if(app.texture)glDeleteTextures(1,&app.texture);
  ImGui_ImplOpenGL2_Shutdown();ImGui_ImplGlfw_Shutdown();ImGui::DestroyContext();glfwDestroyWindow(window);glfwTerminate();return 0;
}

#include "core.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
int main(){
  auto require=[](bool ok,const char* message){if(!ok){std::cerr<<message<<'\n';std::exit(1);}};
  auto m=viewxr::Mesh::demo_cube();
  auto hit=m.intersect({{0,0,5},{0,0,-1}});
  require(hit.found,"center ray missed cube");require(hit.distance>3.9f&&hit.distance<4.1f,"wrong ray distance");
  auto virtual_hit=m.intersect(viewxr::make_virtual_gaze_ray({0,0,5},{0,0,-1},10,0));
  require(virtual_hit.found&&virtual_hit.position.x>0.6f&&virtual_hit.position.x<0.8f,"virtual gaze offset did not move hit");
  m.stamp({1,1,1},1.0f);require(m.heat[6]>0.5f,"heat stamp missing");
  m.clear_heat();require(m.heat[6]==0,"heat clear failed");
  auto p=std::filesystem::temp_directory_path()/"viewxr_core_test.obj";
  {std::ofstream out(p);out<<"v 0 0 0\nv 1 0 0\nv 0 1 0\nvt 0 0\nvt 1 0\nvt 0 1\nf 1/1 2/2 3/3\n";}
  std::string error;require(m.load_obj(p,error),"valid OBJ rejected");require(m.triangles.size()==1,"wrong triangle count");
  require(m.texcoords.size()==3&&m.triangles[0].ta==0&&m.triangles[0].tc==2,"UV indices lost");
  std::vector<viewxr::GazeSample> samples{{1,viewxr::SampleMode::Monitor,{1,2,3},0}};
  require(!viewxr::compare_latest(samples),"comparison should require both modes");
  samples.push_back({2,viewxr::SampleMode::VirtualVR,{4,6,3},0});
  auto comparison=viewxr::compare_latest(samples);
  require(comparison&&comparison->distance==5&&comparison->delta.x==3&&comparison->delta.y==4,"sample comparison incorrect");
  auto csv=std::filesystem::temp_directory_path()/"viewxr_samples_test.csv";
  require(viewxr::export_csv(csv,samples,error),"sample CSV export failed");
  {std::ifstream in(csv);std::string content((std::istreambuf_iterator<char>(in)),{});
   require(content.find("Virtual VR")!=std::string::npos&&content.find(",4,6,3")!=std::string::npos,"CSV omitted virtual VR coordinates");}
  std::filesystem::remove(csv);
  std::filesystem::remove(p);
  std::cout<<"ViewXR core tests passed\n";
}

#include "core.hpp"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <limits>
#include <sstream>

namespace viewxr {
Vec3 operator+(Vec3 a, Vec3 b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
Vec3 operator-(Vec3 a, Vec3 b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
Vec3 operator*(Vec3 a,float s){return {a.x*s,a.y*s,a.z*s};}
float dot(Vec3 a,Vec3 b){return a.x*b.x+a.y*b.y+a.z*b.z;}
Vec3 cross(Vec3 a,Vec3 b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
Vec3 normalized(Vec3 a){float n=std::sqrt(dot(a,a));return n>1e-8f?a*(1.0f/n):Vec3{0,0,-1};}
Ray make_virtual_gaze_ray(Vec3 origin,Vec3 head_forward,float yaw_degrees,float pitch_degrees){
  constexpr float radians=3.1415926535f/180.0f;
  Vec3 forward=normalized(head_forward),right=normalized(cross(forward,{0,1,0}));
  Vec3 up=cross(right,forward);
  return {origin,normalized(forward+right*std::tan(yaw_degrees*radians)+up*std::tan(pitch_degrees*radians))};
}

static bool obj_index(const std::string& token, int count, int& out){
  try {
    const int n=std::stoi(token);
    out=n>0?n-1:count+n;
    return n!=0 && out>=0 && out<count;
  } catch(...) { return false; }
}
bool Mesh::load_obj(const std::filesystem::path& path,std::string& error){
  std::ifstream in(path);
  if(!in){error="Cannot open OBJ file";return false;}
  Mesh temp; std::string line; std::size_t line_no=0;
  while(std::getline(in,line)){
    ++line_no; if(line.size()>1'000'000){error="OBJ line is too long";return false;}
    std::istringstream row(line); std::string type; row>>type;
    if(type=="v"){
      Vec3 v; if(!(row>>v.x>>v.y>>v.z)||!std::isfinite(v.x)||!std::isfinite(v.y)||!std::isfinite(v.z)){error="Invalid vertex at line "+std::to_string(line_no);return false;}
      temp.vertices.push_back(v);
      if(temp.vertices.size()>2'000'000){error="Vertex limit exceeded";return false;}
    } else if(type=="vt"){
      Vec2 uv; if(!(row>>uv.x>>uv.y)||!std::isfinite(uv.x)||!std::isfinite(uv.y)){error="Invalid UV at line "+std::to_string(line_no);return false;}
      temp.texcoords.push_back(uv);
      if(temp.texcoords.size()>2'000'000){error="UV limit exceeded";return false;}
    } else if(type=="f"){
      std::vector<int> face,uvs; std::string token;
      while(row>>token){
        if(token[0]=='#')break;
        int i=0,t=-1;auto slash=token.find('/');
        if(!obj_index(token.substr(0,slash),int(temp.vertices.size()),i)){error="Invalid face index at line "+std::to_string(line_no);return false;}
        if(slash!=std::string::npos){auto second=token.find('/',slash+1);auto uv_token=token.substr(slash+1,second==std::string::npos?std::string::npos:second-slash-1);if(!uv_token.empty()&&!obj_index(uv_token,int(temp.texcoords.size()),t)){error="Invalid UV index at line "+std::to_string(line_no);return false;}}
        face.push_back(i);uvs.push_back(t);if(face.size()>1024){error="Face vertex limit exceeded";return false;}
      }
      if(face.size()<3){error="Face has fewer than 3 vertices at line "+std::to_string(line_no);return false;}
      for(std::size_t i=1;i+1<face.size();++i)temp.triangles.push_back({face[0],face[i],face[i+1],uvs[0],uvs[i],uvs[i+1]});
      if(temp.triangles.size()>3'000'000){error="Triangle limit exceeded";return false;}
    }
  }
  if(temp.vertices.empty()||temp.triangles.empty()){error="OBJ has no renderable triangles";return false;}
  Vec3 lo=temp.vertices.front(),hi=lo;
  for(auto v:temp.vertices){lo.x=std::min(lo.x,v.x);lo.y=std::min(lo.y,v.y);lo.z=std::min(lo.z,v.z);hi.x=std::max(hi.x,v.x);hi.y=std::max(hi.y,v.y);hi.z=std::max(hi.z,v.z);}
  Vec3 center=(lo+hi)*0.5f;Vec3 span=hi-lo;float longest=std::max({span.x,span.y,span.z});if(longest<1e-8f){error="OBJ bounds are degenerate";return false;}
  float scale=3.2f/longest;for(auto& v:temp.vertices)v=(v-center)*scale;
  temp.heat.assign(temp.vertices.size(),0.0f);temp.source=path.filename().string();
  *this=std::move(temp);error.clear();return true;
}
Mesh Mesh::demo_cube(){
  Mesh m;m.vertices={{-1,-1,-1},{1,-1,-1},{1,1,-1},{-1,1,-1},{-1,-1,1},{1,-1,1},{1,1,1},{-1,1,1}};
  m.triangles={{0,2,1},{0,3,2},{4,5,6},{4,6,7},{0,1,5},{0,5,4},{1,2,6},{1,6,5},{2,3,7},{2,7,6},{3,0,4},{3,4,7}};
  m.heat.assign(m.vertices.size(),0);m.source="Demo Cube";return m;
}
Hit Mesh::intersect(Ray ray) const{
  Hit best;best.distance=std::numeric_limits<float>::max();
  for(std::size_t i=0;i<triangles.size();++i){
    const auto&t=triangles[i];Vec3 a=vertices[t.a],b=vertices[t.b],c=vertices[t.c];
    Vec3 e1=b-a,e2=c-a,p=cross(ray.direction,e2);float det=dot(e1,p);
    if(std::abs(det)<1e-8f)continue;float inv=1.0f/det;Vec3 s=ray.origin-a;
    float u=dot(s,p)*inv;if(u<0||u>1)continue;Vec3 q=cross(s,e1);
    float v=dot(ray.direction,q)*inv;if(v<0||u+v>1)continue;
    float distance=dot(e2,q)*inv;if(distance>0.001f&&distance<best.distance){best={true,distance,i,ray.origin+ray.direction*distance};}
  }
  return best;
}
void Mesh::stamp(Vec3 point,float radius){
  if(radius<=0)return;
  for(std::size_t i=0;i<vertices.size();++i){float d=std::sqrt(dot(vertices[i]-point,vertices[i]-point));if(d<radius){float w=1.0f-d/radius;heat[i]=std::min(1.0f,heat[i]+w*w*0.85f);}}
}
void Mesh::clear_heat(){std::fill(heat.begin(),heat.end(),0.0f);}
std::optional<SampleComparison> compare_latest(const std::vector<GazeSample>& samples){
  const GazeSample *monitor=nullptr,*virtual_vr=nullptr;
  for(auto it=samples.rbegin();it!=samples.rend();++it){
    if(it->mode==SampleMode::Monitor&&!monitor)monitor=&*it;
    if(it->mode==SampleMode::VirtualVR&&!virtual_vr)virtual_vr=&*it;
    if(monitor&&virtual_vr)break;
  }
  if(!monitor||!virtual_vr)return std::nullopt;
  Vec3 delta=virtual_vr->point-monitor->point;
  return SampleComparison{*monitor,*virtual_vr,delta,std::sqrt(dot(delta,delta))};
}
bool export_csv(const std::filesystem::path& path,const std::vector<GazeSample>& samples,std::string& error){
  std::ofstream out(path,std::ios::binary);if(!out){error="Cannot write CSV file";return false;}
  out<<"seconds,mode,triangle,x,y,z\n";
  for(const auto&s:samples)out<<s.seconds<<','<<(s.mode==SampleMode::Monitor?"Monitor":"Virtual VR")<<','<<s.triangle<<','<<s.point.x<<','<<s.point.y<<','<<s.point.z<<'\n';
  if(!out){error="CSV write failed";return false;}error.clear();return true;
}
} // namespace viewxr

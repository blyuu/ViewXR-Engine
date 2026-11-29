#pragma once
#include <cstddef>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace viewxr {
struct Vec3 { float x=0, y=0, z=0; };
struct Vec2 { float x=0, y=0; };
Vec3 operator+(Vec3 a, Vec3 b);
Vec3 operator-(Vec3 a, Vec3 b);
Vec3 operator*(Vec3 a, float s);
float dot(Vec3 a, Vec3 b);
Vec3 cross(Vec3 a, Vec3 b);
Vec3 normalized(Vec3 a);

struct Triangle { int a=0, b=0, c=0; int ta=-1, tb=-1, tc=-1; };
struct Ray { Vec3 origin, direction; };
Ray make_virtual_gaze_ray(Vec3 origin, Vec3 head_forward, float yaw_degrees, float pitch_degrees);
struct Hit { bool found=false; float distance=0; std::size_t triangle=0; Vec3 position; };
struct Mesh {
  std::vector<Vec3> vertices;
  std::vector<Vec2> texcoords;
  std::vector<Triangle> triangles;
  std::vector<float> heat;
  std::string source;
  bool load_obj(const std::filesystem::path& path, std::string& error);
  static Mesh demo_cube();
  Hit intersect(Ray ray) const;
  void stamp(Vec3 point, float radius=0.45f);
  void clear_heat();
};
enum class SampleMode { Monitor, VirtualVR };
struct GazeSample { double seconds=0; SampleMode mode=SampleMode::Monitor; Vec3 point; std::size_t triangle=0; };
struct SampleComparison { GazeSample monitor, virtual_vr; Vec3 delta; float distance=0; };
std::optional<SampleComparison> compare_latest(const std::vector<GazeSample>& samples);
bool export_csv(const std::filesystem::path& path, const std::vector<GazeSample>& samples, std::string& error);
} // namespace viewxr

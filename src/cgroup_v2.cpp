#include "fairslot/cgroup.hpp"

#include <filesystem>
#include <fstream>

namespace fairslot {
namespace {

void write_file(const std::filesystem::path& path, const std::string& body) {
  std::ofstream out(path);
  out << body;
}

}  // namespace

CgroupFiles setup_cgroup(const CgroupSpec& spec) {
  const std::filesystem::path parent = std::filesystem::path(spec.root) / "fairslot";
  const std::filesystem::path job = parent / spec.job_id;
  std::filesystem::create_directories(job);
  write_file(parent / "cgroup.subtree_control", "+memory +cpu +cpuset\n");
  write_file(job / "memory.max", std::to_string(spec.memory_max) + "\n");
  write_file(job / "cpu.max", std::to_string(spec.cpu_quota) + " " + std::to_string(spec.cpu_period) + "\n");
  write_file(job / "cpuset.cpus", spec.cpuset + "\n");
  write_file(job / "cpuset.mems", "0\n");
  write_file(job / "cgroup.procs", std::to_string(spec.pid) + "\n");
  const std::filesystem::path env = job / "env";
  write_file(env, "CUDA_VISIBLE_DEVICES=" + spec.cuda_visible_devices + "\n");
  return CgroupFiles{job.string(), env.string()};
}

}  // namespace fairslot

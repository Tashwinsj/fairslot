#include "fairslot/cgroup.hpp"
#include "fairslot/mps.hpp"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

namespace {

std::string read_file(const std::filesystem::path& path) {
  std::ifstream in(path);
  std::ostringstream buffer;
  buffer << in.rdbuf();
  return buffer.str();
}

int fail(const std::string& message) {
  std::cerr << message << "\n";
  return 1;
}

}  // namespace

int main() {
  const auto root = std::filesystem::temp_directory_path() / "fairslot-cgroup-test";
  std::filesystem::remove_all(root);
  fairslot::CgroupSpec spec;
  spec.root = root.string();
  spec.job_id = "42";
  spec.memory_max = 1 << 30;
  spec.cpu_quota = 50000;
  spec.cpu_period = 100000;
  spec.cpuset = "0-3";
  spec.pid = 1234;
  spec.cuda_visible_devices = "1";
  const auto files = fairslot::setup_cgroup(spec);
  if (read_file(root / "fairslot" / "cgroup.subtree_control") != "+memory +cpu +cpuset\n") {
    return fail("subtree_control");
  }
  if (read_file(files.job_dir + "/memory.max") != "1073741824\n") {
    return fail("memory.max");
  }
  if (read_file(files.job_dir + "/cpu.max") != "50000 100000\n") {
    return fail("cpu.max");
  }
  if (read_file(files.job_dir + "/cpuset.cpus") != "0-3\n" || read_file(files.job_dir + "/cpuset.mems") != "0\n") {
    return fail("cpuset");
  }
  if (read_file(files.job_dir + "/cgroup.procs") != "1234\n") {
    return fail("cgroup.procs");
  }
  if (read_file(files.env_file) != "CUDA_VISIBLE_DEVICES=1\n") {
    return fail("cuda visible devices");
  }
  std::filesystem::remove_all(root);

  const auto env = fairslot::make_mps_partition(0, 50, "/tmp/nvidia-mps");
  const auto text = fairslot::format_mps_env(env);
  if (env.cuda_visible_devices != "0" || env.active_thread_percentage != "50" ||
      env.pipe_directory != "/tmp/nvidia-mps" ||
      text.find("CUDA_MPS_ACTIVE_THREAD_PERCENTAGE=50\n") == std::string::npos ||
      text.find("CUDA_VISIBLE_DEVICES=0\n") == std::string::npos ||
      text.find("CUDA_MPS_PIPE_DIRECTORY=/tmp/nvidia-mps\n") == std::string::npos) {
    return fail("mps 50% partition:\n" + text);
  }
  std::cout << "isolation tests passed\n";
  return 0;
}

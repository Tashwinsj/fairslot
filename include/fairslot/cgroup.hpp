#pragma once

#include <cstdint>
#include <string>

namespace fairslot {

struct CgroupSpec {
  std::string root;
  std::string job_id;
  std::int64_t memory_max = 0;
  int cpu_quota = 100000;
  int cpu_period = 100000;
  std::string cpuset = "0";
  int pid = 0;
  std::string cuda_visible_devices = "0";
};

struct CgroupFiles {
  std::string job_dir;
  std::string env_file;
};

CgroupFiles setup_cgroup(const CgroupSpec& spec);

}  // namespace fairslot

#pragma once

#include <string>
#include <vector>

namespace fairslot {

struct Job {
  int id = 0;
  std::string name;
  std::string queue = "normal";
  std::string user;
  std::string command;
  int gpus = 1;
  int slots = 1;
  int runtime_sec = 0;
  int submit_sec = 0;
  std::string state = "PENDING";
};

struct Cluster {
  std::vector<int> node_gpus;
  int total_gpus() const;
};

enum class Policy { Fifo, Easy };

struct Assignment {
  int job_id = 0;
  int start = 0;
  int end = 0;
  int gpus = 0;
  std::vector<int> nodes;
};

struct ScheduleStats {
  int makespan = 0;
  double busy_gpu_seconds = 0;
  double occupancy = 0;
};

struct ScheduleResult {
  std::vector<Assignment> assignments;
  ScheduleStats stats;
  bool complete = false;
};

ScheduleResult simulate(const std::vector<Job>& jobs, const Cluster& cluster, Policy policy);
std::vector<Job> load_trace(const std::string& path);

}  // namespace fairslot

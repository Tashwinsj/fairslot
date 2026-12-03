#pragma once

#include "fairslot/scheduler.hpp"

#include <string>
#include <vector>

namespace fairslot {

struct ParsedJob {
  Job job;
  std::string error;
  bool ok = false;
};

bool parse_slurm_time(const std::string& text, int& seconds);
ParsedJob parse_sbatch(const std::vector<std::string>& args);
ParsedJob parse_bsub(const std::vector<std::string>& args);
std::string format_squeue(const std::vector<Job>& jobs);

void append_job(const std::string& path, const Job& job);
std::vector<Job> load_spool(const std::string& path);

}  // namespace fairslot

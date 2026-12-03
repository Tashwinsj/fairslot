#include "fairslot/scheduler.hpp"

#include <fstream>
#include <sstream>
#include <string>
#include <vector>

namespace fairslot {

std::vector<Job> load_trace(const std::string& path) {
  std::ifstream in(path);
  std::vector<Job> jobs;
  std::string line;
  while (std::getline(in, line)) {
    if (line.empty() || line[0] == '#' || line.rfind("id,", 0) == 0) {
      continue;
    }
    std::vector<std::string> fields;
    std::stringstream row(line);
    std::string field;
    while (std::getline(row, field, ',')) {
      fields.push_back(field);
    }
    if (fields.size() < 8) {
      continue;
    }
    Job job;
    job.id = std::stoi(fields[0]);
    job.name = fields[1];
    job.queue = fields[2];
    job.user = fields[3];
    job.gpus = std::stoi(fields[4]);
    job.runtime_sec = std::stoi(fields[5]);
    job.submit_sec = std::stoi(fields[6]);
    job.command = fields[7];
    jobs.push_back(job);
  }
  return jobs;
}

}  // namespace fairslot

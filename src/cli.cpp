#include "fairslot/mps.hpp"
#include "fairslot/parse.hpp"

#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

namespace {

std::string spool_path() {
  if (const char* env = std::getenv("FAIRSLOT_SPOOL")) {
    return env;
  }
  return "fairslot_spool.csv";
}

int next_id(const std::string& path) {
  const auto jobs = fairslot::load_spool(path);
  int id = 0;
  for (const auto& job : jobs) {
    if (job.id > id) {
      id = job.id;
    }
  }
  return id + 1;
}

void usage() {
  std::cerr << "usage: fairslot <sbatch|squeue|bsub|mps-setup> [args]\n";
}

}  // namespace

int main(int argc, char** argv) {
  if (argc < 2) {
    usage();
    return 2;
  }
  const std::string cmd = argv[1];
  const std::vector<std::string> args(argv + 2, argv + argc);
  if (cmd == "sbatch" || cmd == "bsub") {
    fairslot::ParsedJob parsed = cmd == "sbatch" ? fairslot::parse_sbatch(args) : fairslot::parse_bsub(args);
    if (!parsed.ok) {
      std::cerr << parsed.error << "\n";
      return 2;
    }
    const std::string spool = spool_path();
    parsed.job.id = next_id(spool);
    parsed.job.state = "PENDING";
    fairslot::append_job(spool, parsed.job);
    if (cmd == "sbatch") {
      std::cout << "Submitted batch job " << parsed.job.id << "\n";
    } else {
      std::cout << "Job <" << parsed.job.id << "> is submitted to queue <" << parsed.job.queue << ">.\n";
    }
    return 0;
  }
  if (cmd == "squeue") {
    std::cout << fairslot::format_squeue(fairslot::load_spool(spool_path()));
    return 0;
  }
  if (cmd == "mps-setup") {
    int gpu = 0;
    int percent = 100;
    std::string pipe = "/tmp/nvidia-mps";
    for (std::size_t i = 0; i < args.size(); ++i) {
      if (args[i] == "--gpu" && i + 1 < args.size()) {
        gpu = std::stoi(args[++i]);
      } else if (args[i] == "--percent" && i + 1 < args.size()) {
        percent = std::stoi(args[++i]);
      } else if (args[i] == "--pipe" && i + 1 < args.size()) {
        pipe = args[++i];
      } else {
        std::cerr << "unknown mps-setup argument " << args[i] << "\n";
        return 2;
      }
    }
    std::cout << fairslot::format_mps_env(fairslot::make_mps_partition(gpu, percent, pipe));
    return 0;
  }
  usage();
  return 2;
}

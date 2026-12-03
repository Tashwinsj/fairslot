#include "fairslot/parse.hpp"

#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <string>

namespace {

int fail(const std::string& message) {
  std::cerr << message << "\n";
  return 1;
}

}  // namespace

int main() {
  const auto sbatch = fairslot::parse_sbatch(
      {"--gres=gpu:2", "--time=01:00:00", "--job-name=train", "--wrap=python train.py"});
  if (!sbatch.ok || sbatch.job.gpus != 2 || sbatch.job.runtime_sec != 3600 || sbatch.job.name != "train" ||
      sbatch.job.command != "python train.py") {
    return fail("sbatch parse mismatch: " + sbatch.error);
  }
  const auto bsub = fairslot::parse_bsub({"-J", "job", "-q", "normal", "-n", "4", "-gpu", "num=2", "-W", "30", "echo", "hi"});
  if (!bsub.ok || bsub.job.gpus != 2 || bsub.job.slots != 4 || bsub.job.runtime_sec != 1800 ||
      bsub.job.queue != "normal" || bsub.job.name != "job" || bsub.job.command != "echo hi") {
    return fail("bsub parse mismatch: " + bsub.error);
  }

  fairslot::Job queued = sbatch.job;
  queued.id = 7;
  queued.state = "PENDING";
  const std::string text = fairslot::format_squeue({queued});
  if (text.find("JOBID NAME STATE GPUS NODE\n") != 0 || text.find("7 train PENDING 2 -\n") == std::string::npos) {
    return fail("squeue format mismatch:\n" + text);
  }

  const auto spool = std::filesystem::temp_directory_path() / "fairslot-spool-test.csv";
  std::filesystem::remove(spool);
  fairslot::append_job(spool.string(), queued);
  const auto loaded = fairslot::load_spool(spool.string());
  std::filesystem::remove(spool);
  if (loaded.size() != 1 || loaded[0].id != 7 || loaded[0].command != "python train.py") {
    return fail("spool round trip failed");
  }
  std::cout << "cli tests passed\n";
  return 0;
}

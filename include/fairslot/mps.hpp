#pragma once

#include <string>

namespace fairslot {

struct MpsEnv {
  std::string cuda_visible_devices;
  std::string pipe_directory;
  std::string active_thread_percentage;
};

MpsEnv make_mps_partition(int gpu, int percent, const std::string& pipe_dir);
std::string format_mps_env(const MpsEnv& env);

}  // namespace fairslot

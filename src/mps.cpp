#include "fairslot/mps.hpp"

#include <sstream>

namespace fairslot {

MpsEnv make_mps_partition(int gpu, int percent, const std::string& pipe_dir) {
  MpsEnv env;
  env.cuda_visible_devices = std::to_string(gpu);
  env.pipe_directory = pipe_dir;
  env.active_thread_percentage = std::to_string(percent);
  return env;
}

std::string format_mps_env(const MpsEnv& env) {
  std::ostringstream out;
  out << "CUDA_VISIBLE_DEVICES=" << env.cuda_visible_devices << '\n'
      << "CUDA_MPS_PIPE_DIRECTORY=" << env.pipe_directory << '\n'
      << "CUDA_MPS_ACTIVE_THREAD_PERCENTAGE=" << env.active_thread_percentage << '\n';
  return out.str();
}

}  // namespace fairslot

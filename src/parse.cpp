#include "fairslot/parse.hpp"

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <ostream>
#include <sstream>
#include <stdexcept>

namespace fairslot {
namespace {

std::string join_from(const std::vector<std::string>& args, std::size_t begin) {
  std::ostringstream out;
  for (std::size_t i = begin; i < args.size(); ++i) {
    if (i != begin) {
      out << ' ';
    }
    out << args[i];
  }
  return out.str();
}

bool consume_long(const std::vector<std::string>& args, std::size_t& i, const std::string& name, std::string& value) {
  const std::string& arg = args[i];
  if (arg == name) {
    if (i + 1 >= args.size()) {
      return false;
    }
    value = args[++i];
    return true;
  }
  const std::string prefix = name + "=";
  if (arg.rfind(prefix, 0) == 0) {
    value = arg.substr(prefix.size());
    return true;
  }
  return false;
}

int parse_gpu_token(const std::string& text) {
  const std::string key = "num=";
  const auto pos = text.find(key);
  if (pos == std::string::npos) {
    throw std::invalid_argument("gpu");
  }
  return std::stoi(text.substr(pos + key.size()));
}

int parse_gres_value(const std::string& text) {
  const auto pos = text.rfind(':');
  if (pos == std::string::npos) {
    return std::stoi(text);
  }
  return std::stoi(text.substr(pos + 1));
}

void write_job_line(std::ostream& out, const Job& job) {
  out << job.id << ',' << job.name << ',' << job.queue << ',' << job.user << ',' << job.gpus << ','
      << job.runtime_sec << ',' << job.submit_sec << ',' << job.command << '\n';
}

}  // namespace

bool parse_slurm_time(const std::string& text, int& seconds) {
  int day = 0;
  int hour = 0;
  int minute = 0;
  int second = 0;
  if (text.find('-') != std::string::npos) {
    if (std::sscanf(text.c_str(), "%d-%d:%d:%d", &day, &hour, &minute, &second) != 4 &&
        std::sscanf(text.c_str(), "%d-%d:%d", &day, &hour, &minute) != 3 &&
        std::sscanf(text.c_str(), "%d-%d", &day, &hour) != 2) {
      return false;
    }
  } else {
    const auto colons = std::count(text.begin(), text.end(), ':');
    if (colons == 2) {
      if (std::sscanf(text.c_str(), "%d:%d:%d", &hour, &minute, &second) != 3) {
        return false;
      }
    } else if (colons == 1) {
      if (std::sscanf(text.c_str(), "%d:%d", &minute, &second) != 2) {
        return false;
      }
    } else if (colons == 0) {
      if (std::sscanf(text.c_str(), "%d", &minute) != 1) {
        return false;
      }
    } else {
      return false;
    }
  }
  seconds = ((day * 24 + hour) * 60 + minute) * 60 + second;
  return true;
}

ParsedJob parse_sbatch(const std::vector<std::string>& args) {
  ParsedJob parsed;
  parsed.job.gpus = 1;
  std::vector<std::string> positionals;
  try {
    for (std::size_t i = 0; i < args.size(); ++i) {
      std::string value;
      if (consume_long(args, i, "--gres", value) || consume_long(args, i, "--gpus", value)) {
        parsed.job.gpus = parse_gres_value(value);
      } else if (consume_long(args, i, "--time", value)) {
        if (!parse_slurm_time(value, parsed.job.runtime_sec)) {
          parsed.error = "bad --time";
          return parsed;
        }
      } else if (consume_long(args, i, "--job-name", value)) {
        parsed.job.name = value;
      } else if (consume_long(args, i, "--wrap", value)) {
        parsed.job.command = value;
      } else if (consume_long(args, i, "--queue", value)) {
        parsed.job.queue = value;
      } else if (!args[i].empty() && args[i][0] == '-') {
        parsed.error = "unknown flag " + args[i];
        return parsed;
      } else {
        positionals.push_back(args[i]);
      }
    }
  } catch (const std::exception&) {
    parsed.error = "bad sbatch argument";
    return parsed;
  }
  if (parsed.job.command.empty()) {
    parsed.job.command = join_from(positionals, 0);
  }
  if (parsed.job.name.empty()) {
    parsed.job.name = "job";
  }
  if (parsed.job.command.empty() || parsed.job.runtime_sec <= 0 || parsed.job.gpus < 0) {
    parsed.error = "sbatch needs a command, a positive --time, and a GPU count";
    return parsed;
  }
  parsed.ok = true;
  return parsed;
}

ParsedJob parse_bsub(const std::vector<std::string>& args) {
  ParsedJob parsed;
  parsed.job.gpus = 1;
  std::size_t command_at = args.size();
  try {
    for (std::size_t i = 0; i < args.size(); ++i) {
      const std::string& arg = args[i];
      if (arg == "-J" || arg == "-q" || arg == "-n" || arg == "-gpu" || arg == "-W") {
        if (i + 1 >= args.size()) {
          parsed.error = "missing value for " + arg;
          return parsed;
        }
        const std::string value = args[++i];
        if (arg == "-J") {
          parsed.job.name = value;
        } else if (arg == "-q") {
          parsed.job.queue = value;
        } else if (arg == "-n") {
          parsed.job.slots = std::stoi(value);
        } else if (arg == "-gpu") {
          parsed.job.gpus = parse_gpu_token(value);
        } else if (arg == "-W") {
          parsed.job.runtime_sec = std::stoi(value) * 60;
        }
      } else if (arg.rfind("-J", 0) == 0 && arg.size() > 2) {
        parsed.job.name = arg.substr(2);
      } else if (arg.rfind("-q", 0) == 0 && arg.size() > 2) {
        parsed.job.queue = arg.substr(2);
      } else if (arg.rfind("-n", 0) == 0 && arg.size() > 2) {
        parsed.job.slots = std::stoi(arg.substr(2));
      } else if (arg.rfind("-W", 0) == 0 && arg.size() > 2) {
        parsed.job.runtime_sec = std::stoi(arg.substr(2)) * 60;
      } else if (!arg.empty() && arg[0] == '-') {
        parsed.error = "unknown flag " + arg;
        return parsed;
      } else {
        command_at = i;
        break;
      }
    }
  } catch (const std::exception&) {
    parsed.error = "bad bsub argument";
    return parsed;
  }
  parsed.job.command = join_from(args, command_at);
  if (parsed.job.name.empty()) {
    parsed.job.name = "job";
  }
  if (parsed.job.command.empty() || parsed.job.runtime_sec <= 0) {
    parsed.error = "bsub needs a command and -W minutes";
    return parsed;
  }
  parsed.ok = true;
  return parsed;
}

std::string format_squeue(const std::vector<Job>& jobs) {
  std::ostringstream out;
  out << "JOBID NAME STATE GPUS NODE\n";
  for (const Job& job : jobs) {
    out << job.id << ' ' << job.name << ' ' << job.state << ' ' << job.gpus << " -\n";
  }
  return out.str();
}

void append_job(const std::string& path, const Job& job) {
  const bool exists = std::ifstream(path).good();
  std::ofstream out(path, std::ios::app);
  if (!exists) {
    out << "id,name,queue,user,gpus,runtime_sec,submit_sec,command\n";
  }
  write_job_line(out, job);
}

std::vector<Job> load_spool(const std::string& path) { return load_trace(path); }

}  // namespace fairslot

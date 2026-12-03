#include "fairslot/scheduler.hpp"

#include <algorithm>
#include <limits>
#include <vector>

namespace fairslot {
namespace {

struct Live {
  int end = 0;
  std::vector<int> taken;
};

struct Sim {
  std::vector<int> free;
  std::vector<Live> running;
  std::vector<Assignment> out;
};

int sum_of(const std::vector<int>& values) {
  int total = 0;
  for (int value : values) {
    total += value;
  }
  return total;
}

bool try_alloc(Sim& sim, int need, std::vector<int>& taken) {
  const std::vector<int> snapshot = sim.free;
  taken.assign(sim.free.size(), 0);
  int left = need;
  for (std::size_t i = 0; i < sim.free.size() && left > 0; ++i) {
    const int take = std::min(left, sim.free[i]);
    taken[i] = take;
    sim.free[i] -= take;
    left -= take;
  }
  if (left > 0) {
    sim.free = snapshot;
    taken.clear();
    return false;
  }
  return true;
}

void release(Sim& sim, int time) {
  std::vector<Live> keep;
  keep.reserve(sim.running.size());
  for (const Live& live : sim.running) {
    if (live.end <= time) {
      for (std::size_t i = 0; i < live.taken.size(); ++i) {
        sim.free[i] += live.taken[i];
      }
    } else {
      keep.push_back(live);
    }
  }
  sim.running.swap(keep);
}

long long earliest(const Sim& sim, int need, int now) {
  if (sum_of(sim.free) >= need) {
    return now;
  }
  struct Event {
    int time;
    std::vector<int> taken;
  };
  std::vector<Event> events;
  for (const Live& live : sim.running) {
    if (live.end > now) {
      events.push_back(Event{live.end, live.taken});
    }
  }
  std::sort(events.begin(), events.end(),
            [](const Event& a, const Event& b) { return a.time < b.time; });
  std::vector<int> free = sim.free;
  for (std::size_t i = 0; i < events.size();) {
    const int when = events[i].time;
    while (i < events.size() && events[i].time == when) {
      for (std::size_t n = 0; n < events[i].taken.size(); ++n) {
        free[n] += events[i].taken[n];
      }
      ++i;
    }
    if (sum_of(free) >= need) {
      return when;
    }
  }
  return std::numeric_limits<long long>::max();
}

}  // namespace

int Cluster::total_gpus() const {
  int total = 0;
  for (int gpus : node_gpus) {
    total += gpus;
  }
  return total;
}

// Occupancy is busy GPU-seconds over this schedule's own makespan. Both
// policies run the same jobs, so a shared horizon would make the ratio 1.
ScheduleStats summarize(const std::vector<Assignment>& assignments, int gpus) {
  ScheduleStats stats;
  for (const Assignment& assignment : assignments) {
    stats.busy_gpu_seconds += static_cast<double>(assignment.gpus) * static_cast<double>(assignment.end - assignment.start);
    stats.makespan = std::max(stats.makespan, assignment.end);
  }
  if (stats.makespan > 0 && gpus > 0) {
    stats.occupancy = stats.busy_gpu_seconds / (static_cast<double>(stats.makespan) * static_cast<double>(gpus));
  }
  return stats;
}

ScheduleResult simulate(const std::vector<Job>& jobs, const Cluster& cluster, Policy policy) {
  std::vector<int> order(jobs.size());
  for (std::size_t i = 0; i < jobs.size(); ++i) {
    order[i] = static_cast<int>(i);
  }
  std::stable_sort(order.begin(), order.end(), [&](int a, int b) {
    if (jobs[static_cast<std::size_t>(a)].submit_sec != jobs[static_cast<std::size_t>(b)].submit_sec) {
      return jobs[static_cast<std::size_t>(a)].submit_sec < jobs[static_cast<std::size_t>(b)].submit_sec;
    }
    return a < b;
  });
  std::vector<Job> pending;
  pending.reserve(jobs.size());
  for (int index : order) {
    pending.push_back(jobs[static_cast<std::size_t>(index)]);
  }

  Sim sim;
  sim.free = cluster.node_gpus;
  int time = 0;
  for (int guard = 0; guard < 1000000 && (!pending.empty() || !sim.running.empty()); ++guard) {
    release(sim, time);
    std::vector<Job> queue;
    std::vector<Job> future;
    for (const Job& job : pending) {
      if (job.submit_sec <= time) {
        queue.push_back(job);
      } else {
        future.push_back(job);
      }
    }
    std::vector<char> started_job(queue.size(), 0);
    bool started = false;
    auto commit = [&](std::size_t index, std::vector<int> taken) {
      Assignment assignment;
      assignment.job_id = queue[index].id;
      assignment.start = time;
      assignment.end = time + queue[index].runtime_sec;
      assignment.gpus = queue[index].gpus;
      for (std::size_t node = 0; node < taken.size(); ++node) {
        if (taken[node] > 0) {
          assignment.nodes.push_back(static_cast<int>(node));
        }
      }
      sim.out.push_back(assignment);
      sim.running.push_back(Live{assignment.end, std::move(taken)});
      started_job[index] = 1;
      started = true;
    };

    std::size_t anchor = 0;
    for (; anchor < queue.size(); ++anchor) {
      std::vector<int> taken;
      if (!try_alloc(sim, queue[anchor].gpus, taken)) {
        break;
      }
      commit(anchor, std::move(taken));
    }
    // The first job that does not fit is the anchor. Its shadow start is the
    // earliest time it fits. A later job may take idle GPUs only if it finishes
    // by that reservation. FIFO stops at the anchor.
    if (policy == Policy::Easy && anchor < queue.size()) {
      const long long shadow = earliest(sim, queue[anchor].gpus, time);
      for (std::size_t index = anchor + 1; index < queue.size(); ++index) {
        if (static_cast<long long>(time) + queue[index].runtime_sec > shadow) {
          continue;
        }
        std::vector<int> taken;
        if (!try_alloc(sim, queue[index].gpus, taken)) {
          continue;
        }
        commit(index, std::move(taken));
      }
    }

    std::vector<Job> rest;
    for (std::size_t index = 0; index < queue.size(); ++index) {
      if (!started_job[index]) {
        rest.push_back(queue[index]);
      }
    }
    pending = std::move(rest);
    pending.insert(pending.end(), future.begin(), future.end());

    if (!started) {
      int next = std::numeric_limits<int>::max();
      for (const Live& live : sim.running) {
        if (live.end > time) {
          next = std::min(next, live.end);
        }
      }
      for (const Job& job : pending) {
        if (job.submit_sec > time) {
          next = std::min(next, job.submit_sec);
        }
      }
      if (next == std::numeric_limits<int>::max()) {
        break;
      }
      time = next;
    }
  }

  ScheduleResult result;
  result.assignments = std::move(sim.out);
  result.complete = result.assignments.size() == jobs.size();
  result.stats = summarize(result.assignments, cluster.total_gpus());
  return result;
}

}  // namespace fairslot

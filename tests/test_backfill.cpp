#include "fairslot/scheduler.hpp"

#include <cstdlib>
#include <iostream>
#include <set>
#include <string>

namespace {

int fail(const std::string& message) {
  std::cerr << message << "\n";
  return 1;
}

}  // namespace

int main(int argc, char** argv) {
  fairslot::Cluster pair;
  pair.node_gpus = {2};
  std::vector<fairslot::Job> tiny = {
      {1, "a", "normal", "u", "a", 1, 1, 10, 0, "PENDING"},
      {2, "b", "normal", "u", "b", 2, 1, 5, 0, "PENDING"},
      {3, "c", "normal", "u", "c", 1, 1, 4, 0, "PENDING"},
  };
  const auto tiny_fifo = fairslot::simulate(tiny, pair, fairslot::Policy::Fifo);
  const auto tiny_easy = fairslot::simulate(tiny, pair, fairslot::Policy::Easy);
  if (!tiny_fifo.complete || !tiny_easy.complete || tiny_easy.stats.makespan >= tiny_fifo.stats.makespan) {
    return fail("tiny backfill did not shorten the schedule");
  }

  if (argc < 2) {
    return fail("usage: test_backfill traces/jobs_200.csv");
  }
  const auto jobs = fairslot::load_trace(argv[1]);
  if (jobs.size() != 200) {
    return fail("expected 200 jobs, got " + std::to_string(jobs.size()));
  }
  fairslot::Cluster cluster;
  cluster.node_gpus = {2, 2, 2, 2};
  const auto fifo = fairslot::simulate(jobs, cluster, fairslot::Policy::Fifo);
  const auto easy = fairslot::simulate(jobs, cluster, fairslot::Policy::Easy);
  if (!fifo.complete || !easy.complete) {
    return fail("scheduler did not place every job");
  }
  std::set<int> fifo_ids;
  std::set<int> easy_ids;
  for (const auto& assignment : fifo.assignments) {
    fifo_ids.insert(assignment.job_id);
  }
  for (const auto& assignment : easy.assignments) {
    easy_ids.insert(assignment.job_id);
  }
  if (fifo_ids.size() != 200 || easy_ids.size() != 200) {
    return fail("duplicate or missing job ids");
  }
  if (fifo.stats.occupancy <= 0) {
    return fail("fifo occupancy is zero");
  }
  const double gain = (easy.stats.occupancy - fifo.stats.occupancy) / fifo.stats.occupancy;
  std::cout << "fifo_occupancy=" << fifo.stats.occupancy << " easy_occupancy=" << easy.stats.occupancy
            << " gain=" << gain << " fifo_makespan=" << fifo.stats.makespan
            << " easy_makespan=" << easy.stats.makespan << "\n";
  if (gain < 0.20) {
    return fail("EASY backfill gain is below 20%");
  }
  return 0;
}

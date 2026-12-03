# Fairslot

FIFO and EASY backfill for a fixed 200-job trace on four 2-GPU nodes. Job 1 holds 2 GPUs for 1000 seconds. Job 2 wants all 8 GPUs for 100 seconds, so under FIFO it waits until the holder finishes. Jobs 3 through 200 are 1 GPU and 10 seconds. EASY reserves the wide job at the time it would start and fills the idle GPUs with later jobs that finish before that reservation.

```mermaid
flowchart TD
  hold[Job 1 holds 2 GPUs] --> hole[6 GPUs idle]
  wide[Job 2 wants 8 GPUs] --> shadow[Shadow start]
  shorts[198 short jobs] --> hole
  hole --> shadow
```

On this trace the test reports FIFO makespan 1350 and EASY makespan 1100. Occupancy is busy GPU-seconds divided by that schedule's own makespan times 8 GPUs: 0.443 for FIFO, 0.543 for EASY, a gain of 22.7%. The test requires the gain to be at least 20%.

## Submitting a job

`sbatch` takes `--gres=gpu:N`, `--time`, `--job-name`, and `--wrap`. `bsub` takes LSF `-J`, `-q`, `-n`, `-gpu num=`, and `-W` and writes the same job record. `squeue` prints the spool.

```sh
build/fairslot sbatch --gres=gpu:2 --time=01:00:00 --job-name=train --wrap='python train.py'
build/fairslot squeue
build/fairslot bsub -J train -q normal -n 4 -gpu num=2 -W 30 python train.py
build/fairslot mps-setup --gpu 0 --percent 50 --pipe /tmp/nvidia-mps
```

The spool is `FAIRSLOT_SPOOL` or `fairslot_spool.csv`.

`src/cgroup_v2.cpp` creates `fairslot/<jobid>` and writes `cgroup.subtree_control`, `memory.max`, `cpu.max`, `cpuset.cpus`, and `cgroup.procs`. GPU binding is `CUDA_VISIBLE_DEVICES` in the job env file. Tests point the cgroup root at a temporary directory. `src/mps.cpp` emits `CUDA_VISIBLE_DEVICES`, `CUDA_MPS_PIPE_DIRECTORY`, and `CUDA_MPS_ACTIVE_THREAD_PERCENTAGE` for a partition, including a 50% split of one GPU.

## GPU memory check

`ci/gpu_leak_check.py` compares NVML used memory with `ci/baseline.json` and exits non-zero on a leak. `--self-test` feeds fake samples, so the failure path runs without a GPU. With no NVML library, or an empty baseline, the check prints `SKIP` and exits 0. `ci/cupti_capture.sh` runs Nsight or CUPTI when one of them is installed. `ci/bisect_leak.sh` is the `git bisect run` command. `Jenkinsfile` fails the build on a leak and prints the capture and bisect steps.

## Build

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
python3 ci/gpu_leak_check.py --self-test
```

## Layout

- `src/scheduler.cpp` — FIFO and EASY
- `traces/jobs_200.csv` — the 200-job trace
- `tests/test_backfill.cpp` — the 20% occupancy check
- `src/cli.cpp` — `sbatch`, `squeue`, `bsub`
- `src/cgroup_v2.cpp` and `src/mps.cpp` — isolation files
- `ci/gpu_leak_check.py` — NVML baseline check

# Fairslot

A C++ GPU job scheduler with FIFO and EASY backfill, SLURM-style `sbatch`/`squeue`, an LSF `bsub` adapter, cgroup v2 isolation, and CUDA MPS partition files.

## Build and test

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
python3 ci/gpu_leak_check.py --self-test
```

`traces/jobs_200.csv` is a 200-job trace on four 2-GPU nodes. EASY backfill raises GPU occupancy at least 20% over FIFO. Occupancy is busy GPU-seconds divided by makespan times GPU count.

## Commands

```sh
build/fairslot sbatch --gres=gpu:2 --time=01:00:00 --job-name=train --wrap='python train.py'
build/fairslot squeue
build/fairslot bsub -J train -q normal -n 4 -gpu num=2 -W 30 python train.py
build/fairslot mps-setup --gpu 0 --percent 50 --pipe /tmp/nvidia-mps
```

The spool file is `FAIRSLOT_SPOOL` or `fairslot_spool.csv`.

## CI leak check

`ci/gpu_leak_check.py` compares NVML used memory with `ci/baseline.json` and exits non-zero on a leak. Without NVML it prints SKIP. `ci/cupti_capture.sh` records an Nsight/CUPTI trace when the tools are installed. `ci/bisect_leak.sh` is the `git bisect run` command. `Jenkinsfile` fails the build when a leak is detected.

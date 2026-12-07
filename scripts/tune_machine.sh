#!/usr/bin/env bash
# Only prints the tuning commands, run them yourself if you want them

echo "performance governor:"
echo "  sudo cpupower frequency-set -g performance"
echo
echo "turbo off (intel, then amd):"
echo "  echo 1 | sudo tee /sys/devices/system/cpu/intel_pstate/no_turbo"
echo "  echo 0 | sudo tee /sys/devices/system/cpu/cpufreq/boost"
echo
echo "let tsan run on newer kernels:"
echo "  sudo sysctl vm.mmap_rnd_bits=28"

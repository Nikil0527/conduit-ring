#!/usr/bin/env bash
# Prints the machine settings that affect benchmark numbers

read_or_na() { cat "$1" 2>/dev/null || echo "n/a"; }

echo "cpu:       $(grep -m1 'model name' /proc/cpuinfo | cut -d: -f2 | xargs)"
echo "cpus:      $(nproc)"
echo "kernel:    $(uname -r)"
echo "governor:  $(read_or_na /sys/devices/system/cpu/cpu0/cpufreq/scaling_governor)"
if [ -f /sys/devices/system/cpu/intel_pstate/no_turbo ]; then
  echo "no_turbo:  $(read_or_na /sys/devices/system/cpu/intel_pstate/no_turbo)"
else
  echo "boost:     $(read_or_na /sys/devices/system/cpu/cpufreq/boost)"
fi
echo "thp:       $(read_or_na /sys/kernel/mm/transparent_hugepage/enabled)"
echo "isolcpus:  $(grep -o 'isolcpus=[^ ]*' /proc/cmdline || echo none)"
echo "nohz_full: $(grep -o 'nohz_full=[^ ]*' /proc/cmdline || echo none)"
if grep -qw constant_tsc /proc/cpuinfo && grep -qw nonstop_tsc /proc/cpuinfo; then
  echo "tsc:       invariant"
else
  echo "tsc:       not invariant"
fi

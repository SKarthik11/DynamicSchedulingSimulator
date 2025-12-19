#!/bin/bash
# run_all.sh -- builds, runs sweeps for gcc and perl, and plots results

set -euo pipefail

# Set these to your trace filenames in the directory
GCC_TRACE="val_trace_gcc1"    # << change if different
PERL_TRACE="val_trace_perl1"  # << change if different

# build
echo "Building simulator..."
make clean && make

# run sweeps (outputs CSVs)
./run_benchmark.sh "$GCC_TRACE" ipc_gcc_rob512.csv
./run_benchmark.sh "$PERL_TRACE" ipc_perl_rob512.csv

# plot - output PNG filenames:
python3 plot_ipc.py ipc_gcc_rob512.csv gcc_ROB512.png
python3 plot_ipc.py ipc_perl_rob512.csv perl_ROB512.png

echo "All done. PNGs: gcc_ROB512.png, perl_ROB512.png"

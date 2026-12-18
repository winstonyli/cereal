#!/bin/bash
# usage: run.sh BIN file.c
export PATH=$HOME/tools/z3/usr/bin:$PATH CEREAL_PROVE_MEMO=
exec taskset -c 5-7 nice -n 10 "$1" check --target=x86_64-linux-gnu --prove "$2" </dev/null

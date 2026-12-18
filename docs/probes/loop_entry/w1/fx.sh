#!/bin/bash
cd ~/g2r4/x/w1/fx || exit 1
rsync -a --exclude build --exclude cereal --exclude .git --exclude "p" "/mnt/c/Users/Winston Li/Documents/GitHub/cereal/" ./
make -j6 2>&1 | grep -E "error|warning" | head
exit 0

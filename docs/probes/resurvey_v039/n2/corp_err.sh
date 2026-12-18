#!/bin/bash
cd $HOME/g2r4/base || exit 1
xargs -P6 -a $HOME/g2r4/files.txt -I{} sh -c "o=$OUT/\$(echo {} | tr / _).txt; nice -n 10 taskset -c 0-5 timeout 900 $BIN check --target=x86_64-linux-gnu --prove -Isrc {} > \$o 2> \$o.err </dev/null; echo exit=\$? >> \$o"

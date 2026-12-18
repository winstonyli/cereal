# usage: rp.sh probes-basename tree... : run + per-goal diff vs base, summary of full proofs
SP="/mnt/c/Users/WINSTO~1/AppData/Local/Temp/claude/c8c23bbdd4301ba3/730a0456-c7bf-495c-92bf-e4ad997844de/scratchpad/sv_u1"
b=$1; shift
bash $SP/runp.sh $SP/$b.c base "$@"
cd ~/g2r4/x/sv_u/u1/pr
echo "== base summary"; grep -E "^[a-z0-9_]+: ([0-9]+ proved, [0-9]+ not proved|unsupported)" base_$b.txt | sed 's/: assuming.*//'
for t in "$@"; do echo "== $t vs base"; python3 -P $SP/pdiff.py base_$b.txt ${t}_$b.txt </dev/null | sed "s|$SP/||;s|/mnt/c/Users/WINSTO~1/AppData/Local/Temp/claude/c8c23bbdd4301ba3/730a0456-c7bf-495c-92bf-e4ad997844de/scratchpad/sv_u1/||"; echo "full proofs of _bad in $t:"; grep -E "^[a-z0-9_]+_bad: [0-9]+ proved, 0 not proved" ${t}_$b.txt; done

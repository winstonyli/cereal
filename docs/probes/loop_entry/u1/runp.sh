# usage: runp.sh file.c tree... : prover output per tree into pr_<tree>_<file>.txt, summary lines
export PATH=$HOME/tools/z3/usr/bin:$PATH CEREAL_PROVE_MEMO=
SP="/mnt/c/Users/WINSTO~1/AppData/Local/Temp/claude/c8c23bbdd4301ba3/730a0456-c7bf-495c-92bf-e4ad997844de/scratchpad/sv_u1"
f=$1; shift
b=$(basename $f .c)
mkdir -p ~/g2r4/x/sv_u/u1/pr
for t in "$@"; do
  taskset -c 0-5 nice -n 10 ~/g2r4/x/sv_u/u1/$t/cereal check --target=x86_64-linux-gnu --prove $f > ~/g2r4/x/sv_u/u1/pr/${t}_$b.txt 2>&1 </dev/null
done

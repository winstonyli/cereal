export PATH=$HOME/tools/z3/usr/bin:$PATH CEREAL_PROVE_MEMO=
export BIN=$HOME/g2r4/x/sv_z/pk/t2/cereal OUT=$HOME/g2r4/x/sv_z/pk/out_v
flock $HOME/g2r4/r1/corpus.lock bash $HOME/g2r4/r6/s/corprun.sh
echo finished > $HOME/g2r4/x/sv_z/pk/out_v.done

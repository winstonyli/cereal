cd ~/g2r4/x/sv_z/a1/t/src/c
head -4 prove_frame.c | cut -c1-100
sed -i '1d' prove_frame.c
sed -i '1s#^.*return c < 0 || !st\[c\];/\*#/*#' prove_frame.c
head -3 prove_frame.c | cut -c1-100

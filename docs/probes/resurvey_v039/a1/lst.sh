cd ~/g2r4/x/sv_z/a1
awk '{print $1}' zlog_m4.txt | sort -u > fns.txt
wc -l < fns.txt
for f in $(cat fns.txt); do grep -h "^$f: [0-9]* proved, [0-9]* not proved" ~/g2r4/out/le_t1/*.txt | head -1; done > fn_status.txt
awk '{ if ($4 > 0) bad++; else ok++ } END {print "fully proved at base (0 not proved):", ok, " with not-proved goals:", bad}' fn_status.txt
grep -v " 0 not proved" fn_status.txt | head -40

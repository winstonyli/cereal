/^[A-Za-z0-9_]+: / { if ($0 ~ /^[A-Za-z0-9_]+: ([0-9]+ proved|unsupported)/) { n=$1; printf "%s %s\n", n, d; d="" } else d=""; next }
/divisor/ { if ($0 ~ /not proved/) d=d "N"; else d=d "P" }

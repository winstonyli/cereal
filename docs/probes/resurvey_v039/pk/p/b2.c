int lk(int *p) {
#pragma cereal requires $len(p) >= 5
#pragma cereal ensures $len(p + 2) == $len(p) - 2
    return 0; }

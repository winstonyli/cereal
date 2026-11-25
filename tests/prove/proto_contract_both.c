/* One contract per function: on the prototype or on the definition, not both; two prototypes are the same error. */
#pragma cereal requires $len(a) >= 5
int f(int *a);

int f(int *a)
{
#pragma cereal requires $len(a) >= 2
    return a[1];
}

#pragma cereal requires $len(a) >= 5
int g(int *a);
#pragma cereal requires $len(a) >= 2
int g(int *a);

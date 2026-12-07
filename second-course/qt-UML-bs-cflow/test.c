#include <stdio.h>

void validate() { printf("ok\n"); }
void input()    { validate(); }
void calc()     { validate(); }
void output()   { printf("done\n"); }

int main() {
    input();
    calc();
    output();
    return 0;
}

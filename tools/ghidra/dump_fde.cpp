#include "fn_bounds.h"
#include <cstdio>
int main(int argc, char** argv) {
    auto fns = lp::CollectEhFrameRanges(argv[1], 0);
    for (auto& f : fns) printf("%llx %llu\n", (unsigned long long)f.start, (unsigned long long)(f.end - f.start));
    return 0;
}

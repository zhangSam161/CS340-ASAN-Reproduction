/* EXPECT: memcpy-param-overlap
 * SCOPE: extended
 *
 * Overlapping source/destination in memcpy.
 *
 * This is the ONE bug class the paper reports having found in Chromium that our
 * matrix was still missing: "1 memcpy parameter overlap" among the 300+ bugs
 * (Sec. 4.2). It is also the clearest demonstration that ASan is not purely a
 * compile-time instrumentation story: the compiler cannot see this, the
 * intercepted `memcpy` in the run-time library catches it. That maps directly to
 * the paper's discussion of intercepted libc functions (Sec. 3, "it does handle
 * some C library functions such as memset").
 *
 * The offset comes from argv so the call cannot be constant-folded into
 * register moves (which would bypass the interceptor and therefore the check).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char **argv) {
    int off = (argc > 1) ? atoi(argv[1]) : 8;
    char *buf = (char *)malloc(64);
    if (!buf) return 1;
    memset(buf, 'A', 64);
    memcpy(buf + off, buf, 32);      /* ranges [off, off+32) and [0,32) overlap */
    printf("memcpy overlap sample done, first byte %c\n", buf[0]);
    free(buf);
    return 0;
}

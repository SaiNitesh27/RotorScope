#include "rotor.h"
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>

int main(void) {
    static Monitor monitor;
    static Workspace workspace;
    static Reading reading;
    static int16_t samples[N_SAMPLES];
    char token[64];
    int n = 0;
    while (scanf("%63s", token) == 1) {
        char *end;
        errno = 0;
        long value = strtol(token, &end, 10);
        if (errno || *end || end == token || end-token == 63 ||
            value < INT16_MIN || value > INT16_MAX) {
            fprintf(stderr, "Invalid signed 16-bit sample\n");
            return 1;
        }
        samples[n++] = (int16_t)value;
        if (n != N_SAMPLES) continue;
        analyze(&monitor, &workspace, samples, &reading);
        printf("%u,%u,%d,%d", (unsigned)reading.rms_mg,
               (unsigned)reading.peak_hz, reading.alarm, reading.clipped);
        for (int i = 0; i < BINS; i++) printf(",%u", (unsigned)reading.amplitude[i]);
        putchar('\n');
        n = 0;
    }
    if (n || ferror(stdin)) { fprintf(stderr, "Incomplete frame or read error\n"); return 1; }
    return 0;
}

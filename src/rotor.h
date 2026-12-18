#ifndef ROTOR_H
#define ROTOR_H
#include <stdint.h>

#ifndef ROTOR_SAMPLE_HZ
#define ROTOR_SAMPLE_HZ 2048
#endif
enum { N_SAMPLES = 256, SAMPLE_HZ = ROTOR_SAMPLE_HZ, BINS = 129 };
typedef struct {
    int32_t re[N_SAMPLES], im[N_SAMPLES];
} Workspace;

typedef struct {
    uint32_t amplitude[BINS]; /* peak milli-g, including DC and Nyquist */
    uint32_t rms_mg, peak_hz;
    int clipped, alarm;
} Reading;

typedef struct {
    unsigned high, low;
    int alarm;
} Monitor;

/* Pass one complete frame of signed acceleration samples in milli-g.
   Zero-initialize Monitor once. All buffers belong to the caller. */
void analyze(Monitor *m, Workspace *w, const int16_t samples[N_SAMPLES], Reading *out);
#endif

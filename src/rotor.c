#include "rotor.h"
#include "sine.h"

static int32_t sine(unsigned phase) {
    unsigned p = phase & 127u;
    int32_t value = quarter[p <= 64 ? p : 128 - p];
    return (phase & 128u) ? -value : value;
}

static int32_t rounded(int64_t x, int32_t divisor) {
    return (int32_t)((x + (x < 0 ? -divisor/2 : divisor/2)) / divisor);
}

static uint64_t square(int32_t x) {
    return (uint64_t)((int64_t)x * x);
}

static uint32_t isqrt64(uint64_t x) {
    uint64_t root = 0;
    for (uint64_t bit = (uint64_t)1 << 31; bit; bit >>= 1) {
        uint64_t candidate = root | bit;
        if (candidate * candidate <= x) root = candidate;
    }
    return (uint32_t)root;
}

/* Iterative radix-2 FFT. The input is already in bit-reversed order.
   With 16-bit samples and 256 points, 32-bit accumulators have headroom.
   Widen products before multiplying by the Q15 twiddles. */
static void fft(Workspace *w) {
    for (int span = 2; span <= N_SAMPLES; span *= 2) {
        for (int j = 0; j < span/2; j++) {
            unsigned angle = (unsigned)(j * N_SAMPLES / span);
            int64_t c = sine(angle + 64), s = sine(angle);
            for (int a = j; a < N_SAMPLES; a += span) {
                int b = a + span/2;
                int32_t r = rounded(c*w->re[b] + s*w->im[b], 32768);
                int32_t i = rounded(c*w->im[b] - s*w->re[b], 32768);
                w->re[b] = w->re[a] - r;
                w->im[b] = w->im[a] - i;
                w->re[a] += r;
                w->im[a] += i;
            }
        }
    }
}

static void update_alarm(Monitor *m, Reading *out) {
    /* Illustrative thresholds. Reject saturated frames and break streaks. */
    if (!out->clipped && out->rms_mg >= 400) {
        m->low = 0;
        if (m->high < 3) m->high++;
        if (m->high == 3) m->alarm = 1;
    } else if (!out->clipped && out->rms_mg <= 300) {
        m->high = 0;
        if (m->low < 2) m->low++;
        if (m->low == 2) m->alarm = 0;
    } else {
        m->low = m->high = 0;
    }
    out->alarm = m->alarm;
}

void analyze(Monitor *m, Workspace *w, const int16_t x[N_SAMPLES], Reading *out) {
    int32_t sum = 0;
    out->clipped = 0;
    for (int n = 0; n < N_SAMPLES; n++) {
        sum += x[n];
        if (x[n] == INT16_MIN || x[n] == INT16_MAX) out->clipped = 1;
    }
    int32_t mean = rounded(sum, N_SAMPLES);
    uint64_t energy = 0;
    for (unsigned n = 0; n < N_SAMPLES; n++) {
        int32_t v = x[n] - mean;
        energy += square(v);
        unsigned rev = 0;
        for (unsigned b = 0; b < 8; b++) rev = 2*rev + ((n >> b) & 1u);
        /* Periodic Hann: (1 - cos(2*pi*n/N))/2. */
        w->re[rev] = rounded((int64_t)v * (32768 - sine(n + 64)), 65536);
        w->im[rev] = 0;
    }
    out->rms_mg = isqrt64(energy / N_SAMPLES);
    fft(w);
    unsigned peak = 0;
    uint64_t best = 0;
    for (unsigned k = 0; k < BINS; k++) {
        uint64_t power = square(w->re[k]) + square(w->im[k]);
        /* Correct Hann gain, then fold negative frequencies for interior bins. */
        unsigned gain = (k == 0 || k == BINS-1) ? 2 : 4;
        out->amplitude[k] = (isqrt64(power)*gain + N_SAMPLES/2) / N_SAMPLES;
        uint64_t score = power * gain * gain;
        if (k && score > best) { peak = k; best = score; }
    }
    out->peak_hz = (peak * SAMPLE_HZ + N_SAMPLES/2) / N_SAMPLES;
    update_alarm(m, out);
}

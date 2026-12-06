#include "sched.h"

#define MIN_BURST_MS 0.001

void rng_seed(Rng *r, uint64_t seed)
{
    r->s = seed;
}

static uint64_t splitmix64(Rng *r)
{
    uint64_t z = (r->s += 0x9E3779B97F4A7C15ULL);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}

double rng_uniform(Rng *r)
{
    return ((double)(splitmix64(r) >> 11) + 0.5) * (1.0 / 9007199254740992.0);
}

double rng_exp(Rng *r, double rate)
{
    return -log(rng_uniform(r)) / rate;
}

void gen_workload(Process *out, size_t n, double lambda_per_sec, double mean_burst_ms, uint64_t seed)
{
    Rng r;
    rng_seed(&r, seed);
    double rate_per_ms = lambda_per_sec / 1000.0;
    double t = 0;
    for (size_t i = 0; i < n; i++) {
        t += rng_exp(&r, rate_per_ms);
        double burst = rng_exp(&r, 1.0 / mean_burst_ms);
        if (burst < MIN_BURST_MS)
            burst = MIN_BURST_MS;
        out[i] = (Process){
            .pid = (int)i + 1,
            .arrival = t,
            .burst = burst,
            .remaining = burst,
            .start = -1,
            .finish = -1,
            .level = 0,
        };
    }
}

#ifndef PRNG_H
#define PRNG_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    uint32_t s[4];
} prng_state_t;

static inline uint32_t rotl32(const uint32_t x, int k)
{
    return (x << k) | (x >> (32 - k));
}

/* Initialisiert den Zustand sauber aus einem beliebigen 64-Bit-Seed (SplitMix64) */
static inline void prng_seed(prng_state_t *state, uint64_t seed)
{
    for (int i = 0; i < 4; i++)
    {
        seed += 0x9e3779b97f4a7c15ULL;
        uint64_t z = seed;
        z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
        z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
        state->s[i] = (uint32_t)(z ^ (z >> 31));
    }
}

/* Liefert die naechste 32-Bit-Pseudozufallszahl (Xoshiro128++) */
static inline uint32_t prng_next(prng_state_t *state)
{
    const uint32_t result = rotl32(state->s[0] + state->s[3], 7) + state->s[0];
    const uint32_t t = state->s[1] << 9;

    state->s[2] ^= state->s[0];
    state->s[3] ^= state->s[1];
    state->s[1] ^= state->s[2];
    state->s[0] ^= state->s[3];

    state->s[2] ^= t;
    state->s[3] = rotl32(state->s[3], 11);

    return result;
}

#ifdef __cplusplus
}
#endif

#endif /* PRNG_H */

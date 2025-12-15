// fast_prng.h
// this file generates a random number and is used in the main producer_consumer.cpp
// this code is taken from ChatGPT.
#ifndef RANDOM_HPP
#define RANDOM_HPP

#include <cstdint>
#include <array>
#include <chrono>
#include <thread>

// Fast, header-only xoshiro256++ PRNG
// Implementation adapted from public-domain reference by Blackman & Vigna.
// Not cryptographically secure. Good for low-latency simulation, HFT-like workloads, etc.

namespace fast_prng {

static inline uint64_t rotl(const uint64_t x, int k) noexcept {
    return (x << k) | (x >> (64 - k));
}

// splitmix64 for seeding
struct SplitMix64 {
    uint64_t s;
    explicit SplitMix64(uint64_t seed = 0x9E3779B97f4A7C15ULL) noexcept : s(seed) {}
    uint64_t next() noexcept {
        uint64_t z = (s += 0x9E3779B97f4A7C15ULL);
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
        return z ^ (z >> 31);
    }
};

// xoshiro256++ engine
class Xoshiro256pp {
public:
    using result_type = uint64_t;

    Xoshiro256pp() noexcept { seed_from_entropy(); }

    // seed with a 64-bit value (deterministic)
    explicit Xoshiro256pp(uint64_t seed) noexcept {
        SplitMix64 sm(seed);
        for (int i = 0; i < 4; ++i) s[i] = sm.next();
    }

    // non-deterministic seed (clock + thread id)
    void seed_from_entropy() noexcept {
        uint64_t seed = static_cast<uint64_t>(
            std::chrono::high_resolution_clock::now().time_since_epoch().count()
        );
        // mix with thread id
        seed ^= (static_cast<uint64_t>(std::hash<std::thread::id>{}(std::this_thread::get_id())) << 1);
        *this = Xoshiro256pp(seed);
    }

    // core next
    inline uint64_t next_u64() noexcept {
        const uint64_t result = rotl(s[0] + s[3], 23) + s[0];

        const uint64_t t = s[1] << 17;

        s[2] ^= s[0];
        s[3] ^= s[1];
        s[1] ^= s[2];
        s[0] ^= s[3];

        s[2] ^= t;
        s[3] = rotl(s[3], 45);

        return result;
    }

    inline uint32_t next_u32() noexcept {
        return static_cast<uint32_t>(next_u64() >> 32);
    }

    // uniform double in [0,1)
    inline double next_double() noexcept {
        // take top 53 bits and divide
        const uint64_t x = next_u64() >> 11; // 53 bits
        return (x * (1.0 / 9007199254740992.0)); // 2^53
    }

    // convenience: fill buffer of uint64_t quickly
    inline void fill_buffer_u64(uint64_t* dest, size_t n) noexcept {
        for (size_t i = 0; i < n; ++i) dest[i] = next_u64();
    }

private:
    uint64_t s[4]{0x9E3779B97f4A7C15ULL, 0xD1B54A32D192ED03ULL, 0x94D049BB133111EBULL, 0xBF58476D1CE4E5B9ULL};
};

// thread-local instance getter (fast access, no synchronization)
inline Xoshiro256pp& thread_local_engine() noexcept {
    thread_local Xoshiro256pp engine;
    return engine;
}

}

#endif

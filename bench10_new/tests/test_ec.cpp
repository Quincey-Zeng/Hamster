#include "salticidae/isal.h"

#include <algorithm>
#include <array>
#include <cassert>
#include <cstdio>
#include <random>

static void check_kernel(std::mt19937 &rng, int len, int srcs, int dests) {
    std::vector<u8> coefficients(srcs * dests);
    for (auto &value : coefficients)
        value = static_cast<u8>(rng());
    std::vector<u8> tables(32 * coefficients.size());
    ec_init_tables(srcs, dests, coefficients.data(), tables.data());

    std::vector<std::vector<u8>> in(srcs, std::vector<u8>(len + 1));
    std::vector<std::vector<u8>> out(dests, std::vector<u8>(len + 2, 0x5a));
    std::vector<u8 *> src, dest;
    for (auto &fragment : in) {
        for (auto &value : fragment)
            value = static_cast<u8>(rng());
        src.push_back(fragment.data() + 1);
    }
    for (auto &fragment : out)
        dest.push_back(fragment.data() + 1);

    ec_encode_data(len, srcs, dests, tables.data(), src.data(), dest.data());
    for (int row = 0; row < dests; ++row) {
        assert(out[row].front() == 0x5a && out[row].back() == 0x5a);
        for (int i = 0; i < len; ++i) {
            u8 expected = 0;
            for (int col = 0; col < srcs; ++col)
                expected ^= gf_mul(src[col][i], coefficients[row * srcs + col]);
            assert(dest[row][i] == expected);
        }
    }
}

static void check_round_trip(std::mt19937 &rng, int n, int k, int block) {
    std::vector<uint256_t> cmds;
    for (int i = 0; i < block; ++i) {
        std::array<u8, 32> hash;
        for (auto &value : hash)
            value = static_cast<u8>(rng());
        cmds.emplace_back(hash.data());
    }
    const int parity = n - k;
    std::vector<std::vector<uint256_t>> encoded;
    encode(k, parity, cmds, encoded);
    std::vector<u8> indexes(n);
    for (int i = 0; i < n; ++i)
        indexes[i] = i;
    for (int attempt = 0; attempt < 20; ++attempt) {
        std::shuffle(indexes.begin(), indexes.end(), rng);
        auto fragments = encoded;
        for (int i = 0; i < parity; ++i)
            std::fill(fragments[indexes[i]].begin(), fragments[indexes[i]].end(), uint256_t{});
        std::vector<uint256_t> decoded;
        decode(k, parity, parity, block, indexes.data(), fragments, decoded);
        assert(decoded == cmds);
    }
}

int main() {
    std::mt19937 rng(55);
    for (int len : {0, 1, 31, 32, 33, 63, 64, 65, 2144, 12800, 12803}) {
        check_kernel(rng, len, 6, 4);
        check_kernel(rng, len, 11, 9);
    }
    check_round_trip(rng, 10, 6, 400);
    check_round_trip(rng, 10, 6, 2400);
    check_round_trip(rng, 20, 11, 4400);
    std::puts("GF multiplication and erasure recovery passed (10 and 20 replicas)");
}

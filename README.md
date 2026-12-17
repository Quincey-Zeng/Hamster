# Hamster: A Fast Synchronous Byzantine Fault Tolerant Protocol

This project implements **Hamster**, a synchronous BFT consensus protocol that reduces leader broadcast bandwidth via erasure coding. Instead of broadcasting the full block to every replica, the leader encodes transactions using Reed-Solomon codes and sends each replica a unique coded fragment. Any `k` (out of `n`) fragments suffice to reconstruct the original block.

## Key Idea

In standard BFT protocols, the leader broadcasts the full proposal (size `B`) to all `n` replicas, resulting in `O(n·B)` communication. By applying `(k, n)` erasure coding (where `k = n - f`), each replica receives only a `B/k`-sized fragment, reducing leader bandwidth to `O(B)` while maintaining the same fault tolerance.

## Repository Structure

```
Hamster/
├── hamster/                # Hamster implementation
│   ├── src/
│   │   ├── consensus.cpp   # Core consensus logic (propose, vote, commit, blame)
│   │   ├── hotstuff.cpp    # Network handlers, slice assembly, decode
│   │   └── ...
│   ├── include/hotstuff/
│   │   ├── consensus.h     # Protocol state, timers, view change
│   │   ├── entity.h        # Block, ProposalSlice, ProposalSliceStorage
│   │   └── ...
│   ├── salticidae/          # Networking library (with isal.h for erasure coding)
│   ├── secp256k1/           # Cryptographic library (bitcoin-core)
│   └── ...
├── librightstuff/          # Sync HotStuff baseline
└── README.md
```

## Protocol Design

1. **Erasure-coded proposal dissemination**
   - Leader encodes block commands via Cauchy Reed-Solomon (Intel ISA-L)
   - Each replica receives a distinct `ProposalSlice` rather than the full block
   - Replicas relay received slices; upon collecting `k` slices, decode and reconstruct

2. **Data structures**
   - `ProposalSlice` / `ProposalSliceStorage` — manage coded fragments
   - `Block_avaliable` — tracks whether a block has received enough data to commit

3. **Commit timer logic**
   - Commit timer starts only after both voting and receiving the proposal slice for the parent block, ensuring data availability before commit

4. **View-transition timeout**
   - Set to `3Δ` to accommodate the additional relay round

## Dependencies

- CMake ≥ 3.9
- C++17 compiler (g++)
- OpenSSL
- libuv
- libevent 2.1.12+
- Intel ISA-L (for erasure coding)
- secp256k1 (vendored in each component)

## Build

```bash
cd hamster
cmake -DCMAKE_BUILD_TYPE=Release -DBUILD_SHARED=ON -DHOTSTUFF_PROTO_LOG=ON .
make
```

## Local Demo

```bash
# Generate local configuration, then start four replicas
python3 scripts/gen_conf.py --iter 4 --block-size 400
bash scripts/run_demo.sh 0 1 2 3

# In another terminal, start clients
bash scripts/run_demo_client.sh

# Ctrl+C to stop
```

## Deployment inputs

Build the replica and client binaries from the corresponding component. Supply your own node inventory and generate the replica keys with the included key generation tools.

## Acknowledgments

Built upon [libhotstuff](https://github.com/hot-stuff/libhotstuff) by Ted Yin (VMware Research / Cornell).

## License

Apache License 2.0.

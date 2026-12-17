# Hamster: A Fast Synchronous Byzantine Fault Tolerant Protocol

本项目实现了 **Hamster**，一种通过纠删码降低 Leader 广播带宽的同步 BFT 共识协议。Leader 不再向每个副本广播完整区块，而是使用 Reed-Solomon 编码对交易进行编码，向每个副本发送唯一的编码分片。任意 `k`（共 `n` 个）分片即可重建原始区块。

## 核心思想

在标准 BFT 协议中，Leader 将完整提案（大小为 `B`）广播给所有 `n` 个副本，通信开销为 `O(n·B)`。通过应用 `(k, n)` 纠删码（其中 `k = n - f`），每个副本仅接收大小为 `B/k` 的分片，将 Leader 带宽降低至 `O(B)`，同时保持相同的容错能力。

## 仓库结构

```
Hamster/
├── hamster/                # Hamster 实现
│   ├── src/
│   │   ├── consensus.cpp   # 核心共识逻辑（propose、vote、commit、blame）
│   │   ├── hotstuff.cpp    # 网络处理、分片组装、解码
│   │   └── ...
│   ├── include/hotstuff/
│   │   ├── consensus.h     # 协议状态、计时器、视图切换
│   │   ├── entity.h        # Block、ProposalSlice、ProposalSliceStorage
│   │   └── ...
│   ├── salticidae/          # 网络库（含 isal.h 用于纠删码）
│   ├── secp256k1/           # 密码学库（bitcoin-core）
│   └── ...
├── librightstuff/          # Sync HotStuff 基线
└── README.md
```

## 协议设计

1. **纠删码提案分发**
   - Leader 通过 Cauchy Reed-Solomon（Intel ISA-L）对区块命令进行编码
   - 每个副本接收一个独立的 `ProposalSlice`，而非完整区块
   - 副本转发收到的分片；收集到 `k` 个分片后解码重建

2. **数据结构**
   - `ProposalSlice` / `ProposalSliceStorage` — 管理编码分片
   - `Block_avaliable` — 追踪区块是否已收到足够数据可以提交

3. **提交计时器逻辑**
   - 提交计时器仅在投票完成且收到父区块的提案分片之后才启动，确保提交前的数据可用性

4. **视图切换超时**
   - 设为 `3Δ`，以适应额外的转发轮次

## 依赖

- CMake ≥ 3.9
- C++17 编译器（g++）
- OpenSSL
- libuv
- libevent 2.1.12+
- Intel ISA-L（用于纠删码）
- secp256k1（各组件目录均包含源码）

## 构建

```bash
cd hamster
cmake -DCMAKE_BUILD_TYPE=Release -DBUILD_SHARED=ON -DHOTSTUFF_PROTO_LOG=ON .
make
```

## 本地演示

```bash
# 生成本地配置并启动 4 个副本
python3 scripts/gen_conf.py --iter 4 --block-size 400
bash scripts/run_demo.sh 0 1 2 3

# 在另一个终端启动客户端
bash scripts/run_demo_client.sh

# Ctrl+C 停止
```

## AWS 部署

从对应组件构建副本和客户端，准备节点清单，再使用自带工具生成副本密钥。

## 致谢

基于 Ted Yin（VMware Research / Cornell）的 [libhotstuff](https://github.com/hot-stuff/libhotstuff) 构建。

## 许可证

Apache License 2.0。

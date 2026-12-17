/**
 * Copyright 2018 VMware
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#ifndef _HOTSTUFF_ENT_H
#define _HOTSTUFF_ENT_H

#include <vector>
#include <set>
#include <unordered_map>
#include <unordered_set>
#include <string>
#include <cstddef>
#include <ios>

#include "salticidae/netaddr.h"
#include "salticidae/ref.h"
#include "hotstuff/type.h"
#include "hotstuff/util.h"
#include "hotstuff/crypto.h"
#define LOG_INFO HOTSTUFF_LOG_INFO
namespace hotstuff {

enum EntityType {
    ENT_TYPE_CMD = 0x0,
    ENT_TYPE_BLK = 0x1
};

struct ReplicaInfo {
    ReplicaID id;
    salticidae::NetAddr addr;
    pubkey_bt pubkey;

    ReplicaInfo(ReplicaID id,
                const salticidae::NetAddr &addr,
                pubkey_bt &&pubkey):
        id(id), addr(addr), pubkey(std::move(pubkey)) {}

    ReplicaInfo(const ReplicaInfo &other):
        id(other.id), addr(other.addr),
        pubkey(other.pubkey->clone()) {}

    ReplicaInfo(ReplicaInfo &&other):
        id(other.id), addr(other.addr),
        pubkey(std::move(other.pubkey)) {}
};

class ReplicaConfig {
    
    std::unordered_map<ReplicaID, ReplicaInfo> replica_map;
    
    public:
    size_t nreplicas;
    size_t nmajority;
    double delta;

    ReplicaConfig(): nreplicas(0), nmajority(0), delta(0) {}

    void add_replica(ReplicaID rid, const ReplicaInfo &info) {
        replica_map.insert(std::make_pair(rid, info));
        nreplicas++;
    }

    const ReplicaInfo &get_info(ReplicaID rid) const {
        auto it = replica_map.find(rid);
        if (it == replica_map.end())
            throw HotStuffError("rid %s not found",
                    get_hex(rid).c_str());
        return it->second;
    }

    const PubKey &get_pubkey(ReplicaID rid) const {
        return *(get_info(rid).pubkey);
    }

    const salticidae::NetAddr &get_addr(ReplicaID rid) const {
        return get_info(rid).addr;
    }
};

class Block;
class HotStuffCore;

using block_t = salticidae::ArcObj<Block>;

class Command: public Serializable {
    friend HotStuffCore;
    public:
    virtual ~Command() = default;
    virtual const uint256_t &get_hash() const = 0;
    virtual bool verify() const = 0;
    virtual operator std::string () const {
        DataStream s;
        s << "<cmd id=" << get_hex10(get_hash()) << ">";
        return std::move(s);
    }
};

using command_t = ArcObj<Command>;

template<typename Hashable>
inline static std::vector<uint256_t>
get_hashes(const std::vector<Hashable> &plist) {
    std::vector<uint256_t> hashes;
    for (const auto &p: plist)
        hashes.push_back(p->get_hash());
    return std::move(hashes);
}

class Block {
    friend HotStuffCore;
    
    std::vector<uint256_t> parent_hashes;
    std::vector<uint256_t> cmds;
    quorum_cert_bt qc;
    uint256_t qc_ref_hash;
    bytearray_t extra;

    /* the following fields can be derived from above */
    
    uint256_t hash;
    std::vector<block_t> parents;
    block_t qc_ref;
    quorum_cert_bt self_qc;
    uint32_t height;
    bool delivered;
    int8_t decision;

    std::unordered_set<ReplicaID> voted;

    public:
    Block():
        qc(nullptr),
        qc_ref(nullptr),
        self_qc(nullptr), height(0),
        delivered(false), decision(0) {}

    Block(bool delivered, int8_t decision):
        qc(nullptr),
        hash(salticidae::get_hash(*this)),
        qc_ref(nullptr),
        self_qc(nullptr), height(0),
        delivered(delivered), decision(decision) {}

    Block(const std::vector<block_t> &parents,
        const std::vector<uint256_t> &cmds,
        quorum_cert_bt &&qc,
        bytearray_t &&extra,
        uint32_t height,
        const block_t &qc_ref,
        quorum_cert_bt &&self_qc,
        int8_t decision = 0):
            parent_hashes(get_hashes(parents)),
            cmds(cmds),
            qc(std::move(qc)),
            qc_ref_hash(qc_ref ? qc_ref->get_hash() : uint256_t()),
            extra(std::move(extra)),
            hash(salticidae::get_hash(*this)),
            parents(parents),
            qc_ref(qc_ref),
            self_qc(std::move(self_qc)),
            height(height),
            delivered(0),
            decision(decision) {}
    Block(const std::vector<uint256_t> &parents_hashes,
        const std::vector<uint256_t> &cmds,
        quorum_cert_bt &&qc,
        bytearray_t &&extra,
        uint32_t height,
        uint256_t qc_ref_hash,
        quorum_cert_bt &&self_qc,
        int8_t decision = 0):
            parent_hashes(parents_hashes),
            cmds(cmds),
            qc(std::move(qc)),
            qc_ref_hash(qc_ref_hash),
            extra(std::move(extra)),
            hash(salticidae::get_hash(*this)),
            self_qc(std::move(self_qc)), 
            height(height),
            delivered(0), 
            decision(decision) {}
                        
    void serialize(DataStream &s) const;

    void unserialize(DataStream &s, HotStuffCore *hsc);

    const std::vector<uint256_t> &get_cmds() const {
        return cmds;
    }

    const std::vector<block_t> &get_parents() const {
        return parents;
    }

    const std::vector<uint256_t> &get_parent_hashes() const {
        return parent_hashes;
    }

    const uint256_t &get_parent_hash() const{
        return parent_hashes[0];
    }
    const uint256_t &get_hash() const { return hash; }

    bool verify(const ReplicaConfig &config) const;
    promise_t verify(const ReplicaConfig &config, VeriPool &vpool) const;

    int8_t get_decision() const { return decision; }

    bool is_delivered() const { return delivered; }

    uint32_t get_height() const { return height; }

    const quorum_cert_bt &get_qc() const { return qc; }

    const block_t &get_qc_ref() const { return qc_ref; }

    const bytearray_t &get_extra() const { return extra; }

    const uint256_t &get_qc_ref_hash() const { return qc_ref_hash; }

    operator std::string () const {
        DataStream s;
        s << "<block "
          << "id="  << get_hex10(hash) << " "
          <<"cmds=" << get_hex10(cmds[0])<< " "
        //  <<"cmds_size= " << std::to_string(cmds.size())<< " "
          << "height=" << std::to_string(height) << " "
         << "parent=" << get_hex10(parent_hashes[0]) << " "
         //<< "qc_ref_hash="get_hex10(get_qc_ref_hash())<< " "
        // << "qc_ref=" << (qc_ref ? get_hex10(qc_ref->get_hash()) : "null") << ">"
         ;
        return std::move(s);
    }
};

struct BlockHeightCmp {
    bool operator()(const block_t &a, const block_t &b) const {
        return a->get_height() < b->get_height();
    }
};

class EntityStorage {
    
    public:
    std::unordered_map<const uint256_t, block_t> blk_cache;
    std::unordered_map<const uint256_t, command_t> cmd_cache;

    bool is_blk_delivered(const uint256_t &blk_hash) {
        auto it = blk_cache.find(blk_hash);
        if (it == blk_cache.end()) return false;
        return it->second->is_delivered();
    }

    bool is_blk_fetched(const uint256_t &blk_hash) {
        return blk_cache.count(blk_hash);
    }

    block_t add_blk(Block &&_blk, const ReplicaConfig &/*config*/) {
        //if (!_blk.verify(config))
        //{
        //    HOTSTUFF_LOG_WARN("invalid %s", std::string(_blk).c_str());
        //    return nullptr;
        //}
        block_t blk = new Block(std::move(_blk));
        //HOTSTUFF_LOG_INFO("block_t blk0 : %p",blk);
        return blk_cache.insert(std::make_pair(blk->get_hash(), blk)).first->second;
    }

    const block_t &add_blk(const block_t &blk) {
        //HOTSTUFF_LOG_INFO("block_t blk1 : %s",std::string(*blk).c_str());
        //HOTSTUFF_LOG_INFO("in add_blk");
        return blk_cache.insert(std::make_pair(blk->get_hash(), blk)).first->second;
        
    }

    block_t find_blk(const uint256_t &blk_hash) {
        auto it = blk_cache.find(blk_hash);
        return it == blk_cache.end() ? nullptr : it->second;
    }

    bool is_cmd_fetched(const uint256_t &cmd_hash) {
        return cmd_cache.count(cmd_hash);
    }

    const command_t &add_cmd(const command_t &cmd) {
        return cmd_cache.insert(std::make_pair(cmd->get_hash(), cmd)).first->second;
    }

    command_t find_cmd(const uint256_t &cmd_hash) {
        auto it = cmd_cache.find(cmd_hash);
        return it == cmd_cache.end() ? nullptr: it->second;
    }

    size_t get_cmd_cache_size() {
        return cmd_cache.size();
    }
    size_t get_blk_cache_size() {
        return blk_cache.size();
    }

    bool try_release_cmd(const command_t &cmd) {
        if (cmd.get_cnt() == 2) /* only referred by cmd and the storage */
        {
            const auto &cmd_hash = cmd->get_hash();
            cmd_cache.erase(cmd_hash);
            return true;
        }
        return false;
    }

    bool try_release_blk(const block_t &blk) {
        if (blk.get_cnt() == 2) /* only referred by blk and the storage */
        {
            const auto &blk_hash = blk->get_hash();
#ifdef HOTSTUFF_PROTO_LOG
            HOTSTUFF_LOG_INFO("releasing blk %.10s", get_hex(blk_hash).c_str());
#endif
//            for (const auto &cmd: blk->get_cmds())
//                try_release_cmd(cmd);
            blk_cache.erase(blk_hash);
            return true;
        }
#ifdef HOTSTUFF_PROTO_LOG
        else
            HOTSTUFF_LOG_INFO("cannot release (%lu)", blk.get_cnt());
#endif
        return false;
    }
};

class ProposalSlice{
    public:
    uint256_t prophash;
    std::vector<uint256_t> cmds;
    std::vector<ReplicaID> SliceID;
    ProposalSlice(const uint256_t prophash):
            prophash(prophash){}
    ProposalSlice(const uint256_t prophash, const std::vector<uint256_t> &cmds,std::vector<ReplicaID> SliceID):
            cmds(cmds),
            prophash(prophash),
            SliceID(SliceID){}
    uint256_t get_hash(){
        return prophash;
    }
    bool findsliceID(ReplicaID &r){
        for(auto it:SliceID){
            if(it == r)
                return true;
        }
        return false;
    }
    int getSliceSize(){
        return SliceID.size();
    }
    void insert(const std::vector<uint256_t> &cmd, ReplicaID &id){
        for(auto &it: cmd){
            cmds.push_back(it);
        }
        SliceID.push_back(id);
    }

};

using slice_t = salticidae::ArcObj<ProposalSlice>;

class ProposalSliceStorage{
    public:
    std::unordered_map<const uint256_t, slice_t> prop_cache;
    
    //std::unordered_map<const uint256_t, command_t> cmd_cache;
    const slice_t &add_slice(const slice_t &slice) {
        //HOTSTUFF_LOG_INFO("slice_t slice : %p",slice);
        return prop_cache.insert(std::make_pair(slice->get_hash(),slice)).first->second; 
    }
    void try_release_slice(const slice_t &slice) {
        //LOG_INFO("In release slice 0");
        const auto &prop_hash = slice->get_hash();
        //LOG_INFO("In release slice 1");
        //LOG_INFO("In release slice before release, prop_cache size:%d",prop_cache.size());
        prop_cache.erase(prop_hash);
        //LOG_INFO("In release slice 2");
        //LOG_INFO("In release slice after release, prop_cache size:%d",prop_cache.size());
    }
    const slice_t find_slice(const uint256_t &prop_hash) {
        if(prop_cache.size()==0)
        {
            return nullptr;
            //LOG_INFO("in find slice 0");
        }
        auto it = prop_cache.find(prop_hash);
        //LOG_INFO("in find slice 1");
        return it == prop_cache.end() ? nullptr : it->second;
    }
    bool try_insert_proposalslice(uint256_t &prop_hash, ReplicaID &slice_id, std::vector<uint256_t> &cmds){

        auto it = prop_cache.find(prop_hash);
        if(it == prop_cache.end()){
                ;
        }
    }
};
};

class Block_avaliable{
public:
    std::unordered_map<const uint256_t, bool> b_storage;

    void add_block (const uint256_t &prop_hash) {
        //HOTSTUFF_LOG_INFO("slice_t slice : %p",slice);
         b_storage.insert(std::make_pair(prop_hash,false)); 
    }

    void set_block (const uint256_t &prop_hash){
        b_storage.erase(prop_hash);
        b_storage.insert(std::make_pair(prop_hash,true)); 
    }

    bool get_block_state(const uint256_t &prop_hash){
        //LOG_INFO("try to get state of blk ");
        auto it = b_storage.find(prop_hash);

        if(it == b_storage.end())
            return false;
        else 
            return it->second;
    }

};

#endif

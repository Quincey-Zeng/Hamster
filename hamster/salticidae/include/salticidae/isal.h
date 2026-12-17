//
// Created by 之欢 on 2022/8/21.
//
#ifndef _SALTICIDAE_ISAL_H
#define _SALTICIDAE_ISAL_H

#include "salticidae/stream.h"
#include <string.h>		// for memset
#include <cstdlib>
#include <vector>
using salticidae::uint256_t;
typedef unsigned char u8;
// region gff_base gflog_base

void encode_message(int k, int p, int len, u8 * g_tbls, u8 *encode_matrix, u8 **frag_ptrs, u8 ** dest);

void decode_message(int nerrs, int k, int m, u8 * frag_err_list, u8 *g_tbls, u8 *encode_matrix, u8 ** frag_ptrs, u8 **recover_outp);

#define MMAX 255
#define KMAX 255

void gf_gen_cauchy1_matrix(unsigned char *a, int m, int k);
int gf_invert_matrix(unsigned char *in_mat, unsigned char *out_mat, const int n);
unsigned char gf_mul(unsigned char a, unsigned char b);
void ec_init_tables(int k, int rows, unsigned char *a, unsigned char *g_tbls);
void ec_encode_data(int len, int srcs, int dests, unsigned char *v,
                    unsigned char **src, unsigned char **dest);


void encode(int k, int p, std::vector<uint256_t> &cmds, std::vector<std::vector<uint256_t>> &encoded_cmds);
void decode(int k,int p,int nerrs,int original_size,u8* frag_err_list, std::vector<std::vector<uint256_t>> &encoded_cmds,std::vector<uint256_t> &cmds);

#endif
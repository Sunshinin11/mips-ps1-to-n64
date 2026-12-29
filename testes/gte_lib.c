/* gte/ num arquivo so, para o confere_libgte.py. No PS1 e no N64 long tem 32 bits */
#include <stdint.h>
#include <stddef.h>
#define long int
#include "gte64.c"
#include "psyq_gte.c"
void t_mtc(int r, uint32_t v) { gte64_mtc(r, v); } void t_ctc(int r, uint32_t v) { gte64_ctc(r, v); } uint32_t t_mfc(int r) { return gte64_mfc(r); } uint32_t t_cfc(int r) { return gte64_cfc(r); } void t_op(uint32_t op) { g64_exec(op, 1); }

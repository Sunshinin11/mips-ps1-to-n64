/* o minimo da libdragon para rodar o kit no computador (Linux comum ou qemu-mips). So para os testes */
#pragma once
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#define TICKS_PER_SECOND 46875000
#define debugf(...) fprintf(stderr, __VA_ARGS__)
#define assertf(c, ...) do { if (!(c)) { fprintf(stderr, __VA_ARGS__); abort(); } } while (0)
static inline uint64_t falso_ns(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (uint64_t)t.tv_sec * 1000000000 + t.tv_nsec; }
static inline uint32_t get_ticks_ms(void) { return falso_ns() / 1000000; }
static inline uint32_t falso_ticks(void) { return falso_ns() * 3 / 64; }
#define TICKS_READ() falso_ticks()
static FILE *falso_f;
static inline int dfs_open(const char *n) { falso_f = fopen(n, "rb"); return falso_f ? 1 : -1; }
static inline int dfs_read(void *d, int a, int n, int f) { return fread(d, a, n, falso_f) * a; }
static inline int dfs_seek(int f, int o, int m) { return fseek(falso_f, o, m); }
/* tela, so o que psyq_gpu.c chama; nada e desenhado */
typedef struct { int width, height, wrap; } rdpq_textparms_t;
#define WRAP_CHAR 0
#define FONT_BUILTIN_DEBUG_MONO 0
#define RGBA32(r, g, b, a) 0
#define register_VI_handler(f) ((void)(f))
#define rdpq_font_load_builtin(f) NULL
#define rdpq_text_register_font(i, f) ((void)0)
#define rdpq_set_mode_fill(c) ((void)0)
#define rdpq_fill_rectangle(a, b, c, d) ((void)0)
#define rdpq_text_printn(...) ((void)0)

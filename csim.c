/* 
 *csim.c - A cache simulator
 *   * 
 *Name: Hengyi Li
 *Illinois Tech Username: hli153
 *
 *A simple cache simulator for the CS351 lab (based on CS:APP cache lab).
 *
 *Code & comments in English. Please keep header above.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <getopt.h>
#include <unistd.h>
#include <errno.h>
#include "cachelab.h"

typedef unsigned long long ull;

typedef struct {
    int valid;
    ull tag;
    unsigned long long last_used; /* LRU timestamp */
} line_t;

typedef line_t* set_t; /* pointer to an array of E lines */

typedef set_t* cache_t; /* pointer to an array of S sets */

/* Global simulator state */
int s = 0;
int E = 0;
int b = 0;
char* trace_file = NULL;
int verbose = 0;

/* Counters */
int hit_count = 0;
int miss_count = 0;
int eviction_count = 0;

/* Cache structure and LRU time counter */
cache_t cache_sim = NULL;
unsigned long long current_time = 0;

/* Function prototypes */
void init_cache();
void free_cache();
void access_data(ull address);
void usage(const char* prog);
void parse_trace();

/* Initialize cache: allocate S sets each with E lines and zero them */
void init_cache() {
    if (s < 0 || E <= 0 || b < 0) {
        fprintf(stderr, "init_cache: invalid cache parameters\n");
        exit(1);
    }
    unsigned long long S = 1ULL << s;
    cache_sim = (cache_t) malloc(sizeof(set_t) * S);
    if (!cache_sim) {
        perror("malloc");
        exit(1);
    }
    for (unsigned long long i = 0; i < S; i++) {
        cache_sim[i] = (set_t) calloc(E, sizeof(line_t));
        if (!cache_sim[i]) {
            perror("calloc");
            exit(1);
        }
        /* calloc sets valid=0, tag=0, last_used=0 */
    }
}

/* Free allocated cache memory */
void free_cache() {
    if (!cache_sim) return;
    unsigned long long S = 1ULL << s;
    for (unsigned long long i = 0; i < S; i++) {
        free(cache_sim[i]);
    }
    free(cache_sim);
    cache_sim = NULL;
}

/* Simulate accessing one memory address.
 *    Compute set index and tag, then check for hit/miss/eviction using LRU policy.
 *    */
void access_data(ull address) {
    unsigned long long set_index_mask = (1ULL << s) - 1ULL;
    unsigned long long set_index = (address >> b) & set_index_mask;
    ull tag = address >> (s + b);

    set_t set = cache_sim[set_index];

    /* increment global time for LRU */
    current_time++;

    /* 1) check for hit */
    for (int i = 0; i < E; i++) {
        if (set[i].valid && set[i].tag == tag) {
            hit_count++;
            set[i].last_used = current_time;
            return;
        }
    }

    /* 2) miss */
    miss_count++;

    /* 2a) check for empty line (valid == 0) */
    for (int i = 0; i < E; i++) {
        if (!set[i].valid) {
            set[i].valid = 1;
            set[i].tag = tag;
            set[i].last_used = current_time;
            return;
        }
    }

    /* 2b) need to evict LRU line */
    eviction_count++;
    /* find LRU line (smallest last_used) */
    unsigned long long min_time = set[0].last_used;
    int min_idx = 0;
    for (int i = 1; i < E; i++) {
        if (set[i].last_used < min_time) {
            min_time = set[i].last_used;
            min_idx = i;
        }
    }
    /* replace */
    set[min_idx].tag = tag;
    set[min_idx].last_used = current_time;
}

/* Print usage information */
void usage(const char* prog) {
    printf("Usage: %s [-hv] -s <s> -E <E> -b <b> -t <tracefile>\n", prog);
    printf("  -h         Print this help message.\n");
    printf("  -v         Optional verbose flag.\n");
    printf("  -s <s>     Number of set index bits.\n");
    printf("  -E <E>     Number of lines per set (associativity).\n");
    printf("  -b <b>     Number of block offset bits.\n");
    printf("  -t <file>  Trace file.\n");
}

/* Parse the trace file and simulate each memory access */
void parse_trace() {
    FILE* fp = fopen(trace_file, "r");
    if (!fp) {
        fprintf(stderr, "Error opening trace file '%s': %s\n", trace_file, strerror(errno));
        exit(1);
    }
    char buf[256];
    while (fgets(buf, sizeof(buf), fp) != NULL) {
        char op;
        ull address;
        int size;
        /* sscanf with leading space to skip leading whitespace */
        int scanned = sscanf(buf, " %c %llx,%d", &op, &address, &size);
        if (scanned < 1) continue; /* skip malformed lines or empty lines */

        if (op == 'I') {
            continue; /* ignore instruction loads */
        } else if (op == 'L') {
            if (verbose) printf("L %llx,%d ", address, size);
            access_data(address);
            if (verbose) printf("\n");
        } else if (op == 'S') {
            if (verbose) printf("S %llx,%d ", address, size);
            access_data(address);
            if (verbose) printf("\n");
        } else if (op == 'M') {
            if (verbose) printf("M %llx,%d ", address, size);
            /* treat as load followed by store */
            access_data(address);
            access_data(address);
            if (verbose) printf("\n");
        } else {
            /* unknown op - ignore */
            continue;
        }
    }

    fclose(fp);
}

int main(int argc, char* argv[]) {
    char c;
    /* parse options */
    while ((c = getopt(argc, argv, "s:E:b:t:vh")) != -1) {
        switch (c) {
            case 's':
                s = atoi(optarg);
                break;
            case 'E':
                E = atoi(optarg);
                break;
            case 'b':
                b = atoi(optarg);
                break;
            case 't':
                trace_file = optarg;
                break;
            case 'v':
                verbose = 1;
                break;
            case 'h':
            default:
                usage(argv[0]);
                exit(0);
        }
    }

    if (s <= 0 || E <= 0 || b < 0 || trace_file == NULL) {
        usage(argv[0]);
        fprintf(stderr, "Missing required command line argument\n");
        exit(1);
    }

    /* initialize cache */
    init_cache();

    /* parse trace and simulate */
    parse_trace();

    /* free cache */
    free_cache();

    /* print summary as required by the autograder */
    printSummary(hit_count, miss_count, eviction_count);

    return 0;
}


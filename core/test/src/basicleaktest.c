#define _XOPEN_SOURCE 600
#define _ALL_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "metaldio.h"
#include "mem.h"
#include "dbgopts.h"
#include "bpamio.h"
#include "memdir.h"

/*
 * basicleaktest - storage / allocation leak regression test for the BPAM services.
 *
 * Usage: basicleaktest <pdse> <empty-pds> <empty-pdse> [iterations]
 *
 *   <pdse>        existing RECFM=FB LRECL=80 PDSE. The member LEAKMEM is (re)written.
 *   <empty-pds>   existing PDS with no members.
 *   <empty-pdse>  existing PDSE with no members.
 *
 * Each loop repeats an open/close sequence <iterations> times (default 500) and
 * compares the user region allocated below and above 16M (LDALOAL/LDAELOAL) before
 * and after the loop. Leaking the 24-bit block, DECB or DCB of a handle exhausts
 * the region below 16M long before 500 iterations.
 * After the loops every data set is deleted from a child process (drm). That fails
 * if this process still has the data set allocated (a leaked DD).
 */

#define MAX_GROWTH_BELOW (64*1024)
#define MAX_GROWTH_ABOVE (1024*1024)

static unsigned int rd32(unsigned int addr)
{
  return *((volatile unsigned int* PTR32) addr);
}

/* PSAAOLD -> ASCB, ASCBLDA -> LDA; LDALOAL/LDAELOAL: user region allocated below/above 16M */
static void region_usage(unsigned int* below, unsigned int* above)
{
  unsigned int ascb = rd32(0x224);
  unsigned int lda = rd32(ascb + 0x30);
  *below = rd32(lda + 0xE8);
  *above = rd32(lda + 0xF0);
}

static char errbuf[1024];
static DBG_MsgBuffer errb;
static DBG_Opts opts;

static int failures = 0;

struct usage {
  unsigned int below;
  unsigned int above;
};

static void start(struct usage* u)
{
  region_usage(&u->below, &u->above);
}

static void finish(const char* name, const struct usage* u, int iterations, int done, int errors)
{
  struct usage e;
  region_usage(&e.below, &e.above);
  long below = (long) e.below - (long) u->below;
  long above = (long) e.above - (long) u->above;
  int ok = (done == iterations && errors == 0 && below < MAX_GROWTH_BELOW && above < MAX_GROWTH_ABOVE);
  printf("%-24s iterations:%d/%d errors:%d region growth below 16M:%ld above 16M:%ld : %s\n",
         name, done, iterations, errors, below, above, ok ? "PASS" : "FAIL");
  if (!ok) {
    if (errbuf[0]) {
      printf("  last error: %s", errbuf);
    }
    ++failures;
  }
  fflush(stdout);
}

static void loop_read(const char* ds, int n)
{
  struct usage u;
  int i, errors = 0;
  start(&u);
  for (i=0; i<n; ++i) {
    FM_BPAMHandle* bh = open_pds_for_read(ds, &opts);
    if (!bh) {
      break;
    }
    if (close_pds(bh, &opts)) {
      ++errors;
    }
  }
  finish("open_pds_for_read", &u, n, i, errors);
}

static void loop_write(const char* ds, int n)
{
  struct usage u;
  int i, errors = 0;
  char rec[80];
  start(&u);
  for (i=0; i<n; ++i) {
    FM_BPAMHandle* bh = open_pds_for_write(ds, &opts);
    if (!bh) {
      break;
    }
    memset(rec, 0x40, sizeof(rec));
    sprintf(rec, "iteration %d", i);
    if (write_record(bh, sizeof(rec), rec, &opts) < 0 || flush(bh, &opts)) {
      ++errors;
    }
    struct mstat ms = { 0 };
    ms.name = "LEAKMEM";
    ms.ispf_stats = 1;
    ms.ispf_created = ms.ispf_changed = time(NULL);
    ms.ispf_version = 1;
    ms.ispf_current_lines = ms.ispf_initial_lines = 1;
    if (writememdir_entry(bh, &ms, &opts)) {
      ++errors;
    }
    if (close_pds(bh, &opts)) {
      ++errors;
    }
  }
  finish("open_pds_for_write", &u, n, i, errors);
}

static void loop_memdir(const char* name, const char* ds, int expected, int n)
{
  struct usage u;
  int i, errors = 0;
  start(&u);
  for (i=0; i<n; ++i) {
    MEMDIR* md = openmemdir(ds, 0, 0, &opts);
    if (!md) {
      break;
    }
    int count = 0;
    while (readmemdir(md, &opts)) {
      ++count;
    }
    if (count != expected) {
      ++errors;
    }
    closememdir(md, &opts);
  }
  finish(name, &u, n, i, errors);
}

static void check_freed(const char* ds)
{
  char cmd[128];
  snprintf(cmd, sizeof(cmd), "drm '%s' >/dev/null 2>&1", ds);
  int rc = system(cmd);
  printf("%-24s %s : %s\n", "drm (not allocated)", ds, rc ? "FAIL" : "PASS");
  if (rc) {
    ++failures;
  }
}

int main(int argc, char* argv[])
{
  if (argc < 4) {
    fprintf(stderr, "Usage: %s <pdse> <empty-pds> <empty-pdse> [iterations]\n", argv[0]);
    return 4;
  }
  const char* pdse = argv[1];
  const char* epds = argv[2];
  const char* epdse = argv[3];
  int n = (argc > 4) ? atoi(argv[4]) : 500;

  errb.buffer = errbuf;
  errb.size = sizeof(errbuf);
  opts.error_buffer = &errb;

  /* sanity check that the region counters track 24-bit storage */
  struct usage u, e;
  start(&u);
  void* PTR32 p = MALLOC24(1024*1024);
  region_usage(&e.below, &e.above);
  FREE24(p, 1024*1024);
  printf("%-24s 1M below 16M shows as:%ld\n", "region probe", (long) e.below - (long) u.below);

  loop_write(pdse, n);
  loop_read(pdse, n);
  loop_memdir("openmemdir (PDSE)", pdse, 1, n);
  loop_memdir("openmemdir (empty PDS)", epds, 0, n);
  loop_memdir("openmemdir (empty PDSE)", epdse, 0, n);

  check_freed(pdse);
  check_freed(epds);
  check_freed(epdse);

  printf("%s: %d failure(s)\n", failures ? "FAIL" : "PASS", failures);
  return failures ? 8 : 0;
}

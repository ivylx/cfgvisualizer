#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <stdbool.h>
#include <time.h>

const int STR_MAX_SIZE = 1024;

void get_logfile(char *buf, const int buf_size, const char *ext) {
  char exe[STR_MAX_SIZE];
  int ret = readlink("/proc/self/exe", exe, sizeof(exe) - 1);
  if (ret == -1) {
    fprintf(stderr, "Error: Cannot find /proc/self/exe\n");
    exit(1);
  }
  exe[ret] = 0;

  int len = strlen(exe);
  strncpy(buf, exe, len);
  buf[len] = 0;
  for (int i = 0; i <= strlen(ext); ++i) {
    buf[buf_size - (i + 1)] = 0;
  }
  strncat(buf, ext, strlen(ext));
}

void __sanitize__(int divisor, int line, int col) {
  if (divisor == 0) {
    printf("Divide-by-zero detected at line %d and col %d\n", line, col);
    exit(1);
  }
}

void __coverage__(int line, int col) {
  char logfile[STR_MAX_SIZE];
  get_logfile(logfile, sizeof(logfile), ".cov");
  FILE *f = fopen(logfile, "a");
  fprintf(f, "%d,%d\n", line, col);
  fclose(f);
}

void __cbi_branch__(int line, int col, int cond) {
  char logfile[STR_MAX_SIZE];
  get_logfile(logfile, sizeof(logfile), ".cbi.jsonl");
  FILE *f = fopen(logfile, "a");
  fprintf(
      f,
      "{\"kind\": \"branch\", \"line\": %d, \"column\": %d, \"value\": %s}\n",
      line, col, cond ? "true" : "false");
  fclose(f);
}

void __cbi_return__(int line, int col, int rv) {
  char logfile[STR_MAX_SIZE];
  get_logfile(logfile, sizeof(logfile), ".cbi.jsonl");
  FILE *f = fopen(logfile, "a");
  fprintf(
      f,
      "{\"kind\": \"return\", \"line\": %d, \"column\": %d, \"value\": %d}\n",
      line, col, rv);
  fclose(f);
}

void __prof_call_time__(int line, int col, bool begin) {
  char logfile[STR_MAX_SIZE];
  get_logfile(logfile, sizeof(logfile), ".prof.jsonl");
  FILE *f = fopen(logfile, "a");
  fprintf(
      f,
      "{\"kind\": \"call_time\", \"line\": %d, \"column\": %d, \"begin\": %s, \"timestamp\": %f}\n",
      line, col, begin ? "true" : "false", (double)clock() / CLOCKS_PER_SEC * 1000);
  fclose(f);
}

void __prof_bb_time__(const char* fcn_name, const char* bb_name, bool begin) {
  char logfile[STR_MAX_SIZE];
  get_logfile(logfile, sizeof(logfile), ".prof.jsonl");
  FILE *f = fopen(logfile, "a");
  fprintf(
      f,
      "{\"kind\": \"bb_time\", \"parent_function\": \"%s\", \"bb_name\": \"%s\", \"begin\": %s, \"timestamp\": %f}\n",
      fcn_name, bb_name, begin ? "true" : "false", (double)clock() / CLOCKS_PER_SEC * 1000);
  fclose(f);
}

void __prof_malloc__(int line, int col, const char* fcn_name, const char* bb_name, size_t size, void* addr) {
  char logfile[STR_MAX_SIZE];
  get_logfile(logfile, sizeof(logfile), ".prof.jsonl");
  FILE *f = fopen(logfile, "a");
  fprintf(
      f,
      "{\"kind\": \"malloc\", \"line\": %d, \"col\": %d, \"parent_function\": \"%s\", \"parent_bb\": \"%s\", \"size\": %zu, \"address\": \"%p\"}\n",
      line, col, fcn_name, bb_name, size, addr);
  fclose(f);
};

void __prof_calloc__(int line, int col, const char* fcn_name, const char* bb_name, size_t nmemb, size_t size, void* addr) {
  char logfile[STR_MAX_SIZE];
  get_logfile(logfile, sizeof(logfile), ".prof.jsonl");
  FILE *f = fopen(logfile, "a");
  fprintf(
      f,
      "{\"kind\": \"calloc\", \"line\": %d, \"col\": %d, \"parent_function\": \"%s\", \"parent_bb\": \"%s\", \"nmemb\": %zu, \"size\": %zu, \"total_size\": %zu, \"address\": \"%p\"}\n",
      line, col, fcn_name, bb_name, nmemb, size, nmemb * size, addr);
  fclose(f);
};

void __prof_realloc__(int line, int col, const char* fcn_name, const char* bb_name, size_t new_size, void* old_addr, void* new_addr) {
  char logfile[STR_MAX_SIZE];
  get_logfile(logfile, sizeof(logfile), ".prof.jsonl");
  FILE *f = fopen(logfile, "a");
  fprintf(
      f,
      "{\"kind\": \"realloc\", \"line\": %d, \"col\": %d, \"parent_function\": \"%s\", \"parent_bb\": \"%s\", \"new_size\": %zu, \"old_address\": \"%p\", \"new_address\": \"%p\"}\n",
      line, col, fcn_name, bb_name, new_size, old_addr, new_addr);
  fclose(f);
};

void __prof_free__(int line, int col, const char* fcn_name, const char* bb_name, void* addr) {
  char logfile[STR_MAX_SIZE];
  get_logfile(logfile, sizeof(logfile), ".prof.jsonl");
  FILE *f = fopen(logfile, "a");
  fprintf(
      f,
      "{\"kind\": \"free\", \"line\": %d, \"col\": %d, \"parent_function\": \"%s\", \"parent_bb\": \"%s\", \"address\": \"%p\"}\n",
      line, col, fcn_name, bb_name, addr);
  fclose(f);
};

void __prof_strdup__(int line, int col, const char* fcn_name, const char* bb_name, const char* old_str, const char* new_str) {
  char logfile[STR_MAX_SIZE];
  get_logfile(logfile, sizeof(logfile), ".prof.jsonl");
  FILE *f = fopen(logfile, "a");
  fprintf(
      f,
      "{\"kind\": \"strdup\", \"line\": %d, \"col\": %d, \"parent_function\": \"%s\", \"parent_bb\": \"%s\", \"size\": %zu, \"address\": \"%p\"}\n",
      line, col, fcn_name, bb_name, strlen(old_str) + 1, new_str);
  fclose(f);
}

void __prof_strndup__(int line, int col, const char* fcn_name, const char* bb_name, const char* old_str, size_t n, char* new_str) {
  char logfile[STR_MAX_SIZE];
  get_logfile(logfile, sizeof(logfile), ".prof.jsonl");
  FILE *f = fopen(logfile, "a");
  fprintf(
      f,
      "{\"kind\": \"strndup\", \"line\": %d, \"col\": %d, \"parent_function\": \"%s\", \"parent_bb\": \"%s\", \"size\": %zu, \"address\": \"%p\"}\n",
      line, col, fcn_name, bb_name, strnlen(old_str, n), new_str);

  fclose(f);
}

void __prof_asprintf__(int line, int col, const char* fcn_name, const char* bb_name, char* result_ptr) {
  char logfile[STR_MAX_SIZE];
  get_logfile(logfile, sizeof(logfile), ".prof.jsonl");
  FILE *f = fopen(logfile, "a");

  size_t size = result_ptr ? strlen(result_ptr) : 0;
  fprintf(
      f,
      "{\"kind\": \"asprintf\", \"line\": %d, \"col\": %d, \"parent_function\": \"%s\", \"parent_bb\": \"%s\", \"size\": %zu, \"address\": \"%p\"}\n",
      line, col, fcn_name, bb_name, size, result_ptr);
  fclose(f);
}

void __prof_getline__(int line, int col, const char* fcn_name, const char* bb_name, char* old_ptr, char* new_ptr, size_t n) {
  // getline only allocates memory when provided pointer is NULL
  if (old_ptr != NULL && old_ptr == new_ptr) return;

  char logfile[STR_MAX_SIZE];
  get_logfile(logfile, sizeof(logfile), ".prof.jsonl");
  FILE *f = fopen(logfile, "a");
  fprintf(
      f,
      "{\"kind\": \"getline\", \"line\": %d, \"col\": %d, \"parent_function\": \"%s\", \"parent_bb\": \"%s\", \"size\": %zu, \"old_address\": \"%p\", \"new_address\": \"%p\"}\n",
      line, col, fcn_name, bb_name, n, old_ptr, new_ptr);
  fclose(f);
}

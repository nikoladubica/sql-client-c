/* Unit tests for src/grid_copy.c: rows as tab-separated clipboard text (no database). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "grid_copy.h"

static int failures;
#define CHECK(c) do { if (!(c)) { fprintf(stderr, "%s:%d: CHECK(%s) failed\n", \
                                          __FILE__, __LINE__, #c); failures++; } } while (0)
#define EXPECT_STR(got, want) do { \
    const char *g_ = (got), *w_ = (want); \
    if (!g_ || !w_ ? g_ != w_ : strcmp(g_, w_) != 0) { \
        fprintf(stderr, "%s:%d: expected [%s]\n  got [%s]\n", __FILE__, __LINE__, \
                w_ ? w_ : "(null)", g_ ? g_ : "(null)"); \
        failures++; \
    } \
} while (0)

/* A db_set from a NULL-terminated name list and nrows * ncols cells ("\x01" = NULL). */
static db_set make_set(const char *const *names, size_t nrows, const char *const *cells) {
    db_set s = { .has_rows = 1 };
    while (names[s.ncols]) s.ncols++;
    s.names = calloc(s.ncols, sizeof *s.names);
    for (unsigned int c = 0; c < s.ncols; c++) s.names[c] = strdup(names[c]);
    s.nrows = nrows;
    s.cells = calloc(nrows * s.ncols + 1, sizeof *s.cells);
    for (size_t i = 0; i < nrows * s.ncols; i++)
        s.cells[i] = strcmp(cells[i], "\x01") == 0 ? NULL : strdup(cells[i]);
    return s;
}

static void free_set(db_set *s) {
    for (unsigned int c = 0; c < s->ncols; c++) free(s->names[c]);
    for (size_t i = 0; i < s->nrows * s->ncols; i++) free(s->cells[i]);
    free(s->names);
    free(s->cells);
}

#define TSV_IS(want, set, rows, n, headers) do { \
    char *t_ = grid_copy_tsv(set, rows, n, headers); \
    EXPECT_STR(t_, want); \
    free(t_); \
} while (0)

static void test_tsv(void) {
    static const char *const names[] = { "id", "name", "note", NULL };
    static const char *const cells[] = {
        "1", "Ann", "\x01",
        "2", "Bo\tb", "say \"hi\"",
        "3", "two\nlines", "",
    };
    db_set s = make_set(names, 3, cells);

    size_t one[] = { 0 };
    TSV_IS("1\tAnn\tNULL\n", &s, one, 1, 0);
    TSV_IS("id\tname\tnote\n1\tAnn\tNULL\n", &s, one, 1, 1);

    size_t all[] = { 0, 1, 2 };
    TSV_IS("1\tAnn\tNULL\n"
           "2\t\"Bo\tb\"\t\"say \"\"hi\"\"\"\n"
           "3\t\"two\nlines\"\t\n", &s, all, 3, 0);

    size_t order[] = { 2, 0 }; /* rows come out in the order given */
    TSV_IS("3\t\"two\nlines\"\t\n1\tAnn\tNULL\n", &s, order, 2, 0);

    size_t bad[] = { 7, 0 }; /* out of range: skipped */
    TSV_IS("1\tAnn\tNULL\n", &s, bad, 2, 0);

    TSV_IS("", &s, NULL, 0, 0);
    TSV_IS("id\tname\tnote\n", &s, NULL, 0, 1);
    free_set(&s);

    static const char *const qnames[] = { "a\"b", "c\rd", NULL };
    static const char *const qcells[] = { "\"", "\r" };
    db_set q = make_set(qnames, 1, qcells);
    size_t r0[] = { 0 };
    TSV_IS("\"a\"\"b\"\t\"c\rd\"\n\"\"\"\"\t\"\r\"\n", &q, r0, 1, 1);
    free_set(&q);
}

static void test_sort(void) {
    size_t r[] = { 5, 1, 3, 1, 5, 0 };
    size_t n = grid_copy_sort_rows(r, 6);
    CHECK(n == 4);
    CHECK(r[0] == 0 && r[1] == 1 && r[2] == 3 && r[3] == 5);
    size_t one[] = { 9 };
    CHECK(grid_copy_sort_rows(one, 1) == 1 && one[0] == 9);
    CHECK(grid_copy_sort_rows(NULL, 0) == 0);
}

int main(void) {
    test_tsv();
    test_sort();
    if (failures) {
        fprintf(stderr, "grid_copy_test: %d failure(s)\n", failures);
        return 1;
    }
    printf("grid_copy_test: all passed\n");
    return 0;
}

/* Result rows as tab-separated text for the clipboard (see grid_copy.h). */
#include "grid_copy.h"

#include <stdlib.h>
#include <string.h>

typedef struct {
    char *buf;
    size_t len, cap;
    int failed;
} sbuf;

static void put(sbuf *b, const char *s, size_t n) {
    if (b->failed) return;
    if (n > ((size_t)-1) - b->len - 1) { b->failed = 1; return; }
    if (b->len + n + 1 > b->cap) {
        size_t cap = b->cap ? b->cap : 256;
        while (cap < b->len + n + 1) {
            if (cap > ((size_t)-1) / 2) { cap = b->len + n + 1; break; }
            cap *= 2;
        }
        char *nb = realloc(b->buf, cap);
        if (!nb) { b->failed = 1; return; }
        b->buf = nb;
        b->cap = cap;
    }
    memcpy(b->buf + b->len, s, n);
    b->len += n;
    b->buf[b->len] = '\0';
}

static void put_field(sbuf *b, const char *s) {
    if (!s) { put(b, "NULL", 4); return; }
    if (!s[strcspn(s, "\t\r\n\"")]) { put(b, s, strlen(s)); return; }
    put(b, "\"", 1);
    for (const char *q; (q = strchr(s, '"')); s = q + 1) {
        put(b, s, (size_t)(q - s) + 1);
        put(b, "\"", 1);
    }
    put(b, s, strlen(s));
    put(b, "\"", 1);
}

char *grid_copy_tsv(const db_set *s, const size_t *rows, size_t nrows, int headers) {
    sbuf b = { 0 };
    put(&b, "", 0); /* an empty string, not NULL, when there is nothing to copy */
    if (headers) {
        for (unsigned int c = 0; c < s->ncols; c++) {
            if (c) put(&b, "\t", 1);
            put_field(&b, s->names && s->names[c] ? s->names[c] : "");
        }
        put(&b, "\n", 1);
    }
    for (size_t i = 0; i < nrows; i++) {
        if (rows[i] >= s->nrows) continue;
        for (unsigned int c = 0; c < s->ncols; c++) {
            if (c) put(&b, "\t", 1);
            put_field(&b, db_cell(s, rows[i], c));
        }
        put(&b, "\n", 1);
    }
    if (b.failed) { free(b.buf); return NULL; }
    return b.buf;
}

static int cmp_size(const void *a, const void *b) {
    size_t x = *(const size_t *)a, y = *(const size_t *)b;
    return x < y ? -1 : x > y;
}

size_t grid_copy_sort_rows(size_t *rows, size_t n) {
    if (n < 2) return n;
    qsort(rows, n, sizeof *rows, cmp_size);
    size_t k = 1;
    for (size_t i = 1; i < n; i++)
        if (rows[i] != rows[k - 1]) rows[k++] = rows[i];
    return k;
}

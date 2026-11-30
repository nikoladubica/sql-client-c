#ifndef SQLC_GRID_COPY_H
#define SQLC_GRID_COPY_H

/*
 * Rows of a result grid as tab-separated text for the clipboard, the way
 * spreadsheets (Google Sheets, Excel, Numbers) read a paste: one line per
 * row, cells separated by tabs. A cell holding a tab, line break or " is
 * quoted, with " doubled, so it pastes back into one cell. SQL NULL is
 * written as NULL, as the grid shows it.
 */

#include <stddef.h>

#include "db.h"

/* The rows rows[0..nrows-1] of s, in that order (out-of-range indexes are
 * skipped), with a line of column names first when headers is set. Lines end
 * in "\n", the last one too. Returns a malloc'd string, NULL if out of memory. */
char *grid_copy_tsv(const db_set *s, const size_t *rows, size_t nrows, int headers);

/* Sort row indexes ascending and drop duplicates; returns the new count. */
size_t grid_copy_sort_rows(size_t *rows, size_t n);

#endif

/* tables_format.h: the game's own tables (RR_DATA) as a file of rrdata.bin.
 *
 * A build from source compiles them in: tools/liftdata.py writes their values out of the program on the disc as
 * C. A game that is built before the disc is there has them empty (RR_TABLES_DATA). For it liftdata.py --tables
 * writes a recipe of what lies where; the converter follows it with the player's disc (convert/conv_tables.c),
 * laying the tables out as the game's own compiler does, and the game copies them into place when it opens its
 * data (os/tables.c). The game and the converter must be made from one recipe: both carry its mark. */
#ifndef RR_TABLES_FORMAT_H
#define RR_TABLES_FORMAT_H

#include "rr/rr_types.h"

/* n bytes at an address of the program go to an offset. */
typedef struct RrTableCopy {
    uint32_t from, to, size;
} RrTableCopy;

/* A pointer among the tables: what it leads to. */
enum { RR_FIX_TABLE, RR_FIX_FUNCTION, RR_FIX_GLOBAL, RR_FIX_STRING };
typedef struct RrTableFix {
    uint32_t at;                /* where the pointer is, in the image */
    uint32_t kind;
    uint32_t index;             /* of the table, function or global */
    uint32_t offset;            /* in that table, or among the strings */
} RrTableFix;

/* ---- the converter's side ---- */
typedef struct RrTableRecipe {
    uint32_t mark;
    uint32_t image_size, strings_size;
    const RrTableCopy *copies;
    uint32_t copy_count;
    const RrTableCopy *strings;
    uint32_t string_count;
    const RrTableFix *fixes;
    uint32_t fix_count;
} RrTableRecipe;
extern const RrTableRecipe rr_table_recipe;

/* ---- the file, "Native"/"Tables" ---- */
typedef struct RrTables {
    uint32_t mark;
    uint32_t image_size, strings_size, fix_count;
    const uint8_t *image;       /* the tables one after another, their pointers empty */
    const char *strings;
    const RrTableFix *fixes;
} RrTables;

/* ---- the game's side ---- */
typedef struct RrTablePlace {
    void *table;
    uint32_t at, size;          /* in the image */
} RrTablePlace;
typedef struct RrTableCounts {
    uint32_t mark;
    uint32_t tables, functions, globals;
} RrTableCounts;
extern const RrTablePlace rr_table_places[];
extern void *const rr_table_functions[];
extern void *const rr_table_globals[];
extern const RrTableCounts rr_table_counts;

/* Fills the tables from the opened data. Returns 1, or 0 when the data are not this game's. */
int rr_tables_load(void);

#endif

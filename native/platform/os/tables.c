/* tables.c: the game's own tables out of rrdata.bin, for a build that does not have them compiled in. */
#include "os/tables_format.h"

#if defined(RR_TABLES_DATA)

#include "rr/rr_pack.h"

static void *leads_to(const RrTables *t, const RrTableFix *f)
{
    const RrTableCounts *n = &rr_table_counts;
    switch (f->kind) {
    case RR_FIX_TABLE:
        return f->index < n->tables && f->offset < rr_table_places[f->index].size
             ? (uint8_t *)rr_table_places[f->index].table + f->offset : NULL;
    case RR_FIX_FUNCTION: return f->index < n->functions ? rr_table_functions[f->index] : NULL;
    case RR_FIX_GLOBAL:   return f->index < n->globals ? rr_table_globals[f->index] : NULL;
    case RR_FIX_STRING:   return f->offset < t->strings_size ? (void *)(t->strings + f->offset) : NULL;
    default:              return NULL;
    }
}

int rr_tables_load(void)
{
    const RrTables *t = rr_pack_get("Native", "Tables");
    uint32_t k = 0;

    if (!t || t->mark != rr_table_counts.mark)
        return 0;
    for (uint32_t i = 0; i < rr_table_counts.tables; i++) {
        const RrTablePlace *p = &rr_table_places[i];
        if (p->at > t->image_size || p->size > t->image_size - p->at)
            return 0;
        memcpy(p->table, t->image + p->at, p->size);
        for (; k < t->fix_count && t->fixes[k].at < p->at + p->size; k++) {     /* they are in order */
            void *to = leads_to(t, &t->fixes[k]);
            if (!to || t->fixes[k].at < p->at || t->fixes[k].at + sizeof to > p->at + p->size)
                return 0;
            memcpy((uint8_t *)p->table + (t->fixes[k].at - p->at), &to, sizeof to);
        }
    }
    return k == t->fix_count;
}

#else

int rr_tables_load(void) { return 1; }          /* they are compiled in */

#endif

/* conv_tables.c: the game's own tables out of the program on the disc, after the recipe of tools/liftdata.py
 * (os/tables_format.h). A build from source has them compiled into the game and leaves this out. Build time only. */
#include "conv.h"
#include "os/tables_format.h"

#if defined(RR_TABLES_DATA)

void rrc_conv_tables(RrConv *c)
{
    const RrTableRecipe *r = &rr_table_recipe;
    RrTables *t;
    uint8_t *image;
    char *strings;

    rrc_file_begin(c, "Native", "Tables", RR_KIND_RAW);
    t = RRC_NEW(c, RrTables);
    image = rrc_alloc(c, r->image_size, 64);
    strings = rrc_alloc(c, r->strings_size, 1);
    for (uint32_t i = 0; i < r->copy_count; i++)
        memcpy(image + r->copies[i].to, rrc_boot(c, r->copies[i].from), r->copies[i].size);
    for (uint32_t i = 0; i < r->string_count; i++)
        memcpy(strings + r->strings[i].to, rrc_boot(c, r->strings[i].from), r->strings[i].size);
    t->mark = r->mark;
    t->image_size = r->image_size;
    t->strings_size = r->strings_size;
    t->fix_count = r->fix_count;
    RRC_SET(c, t->image, image);
    RRC_SET(c, t->strings, strings);
    RRC_SET(c, t->fixes, rrc_memdup(c, r->fixes, sizeof *r->fixes * r->fix_count, 16));
    rrc_file_end(c, t);
}

#else

void rrc_conv_tables(RrConv *c) { (void)c; }

#endif

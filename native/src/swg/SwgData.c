/* SwgData.c: looking things up in a movie's data. */
#include "swg_int.h"

/* @from 0x15a754
   The converter refuses a file without the tag and the version; what is left to ask is whether the
   file was complete. */
int SwgDataIsValid(const SwgData *d) { return d && (d->flags & SWG_COMPLETE) != 0; }

/* @from 0x15ab74 */
int SwgFindName(const SwgData *d, int list, const char *name)
{
    const SwgNameList *l = &d->lists[list];
    int at = 0, n = l->count;
    while (n > 0) {
        int half = n / 2;
        if (strcmp(l->names[at + half], name) < 0) {
            at += half + 1;
            n -= half + 1;
        } else
            n = half;
    }
    return at < l->count && strcmp(l->names[at], name) == 0 ? at : -1;
}

/* @from 0x15adc0 */
int SwgClipDef_FindFrame(const SwgClipDef *d, int label)
{
    int at = 0, n = d->nlabels;
    while (n > 0) {
        int half = n / 2;
        if (d->labels[at + half].label < label) {
            at += half + 1;
            n -= half + 1;
        } else
            n = half;
    }
    return at < d->nlabels && d->labels[at].label == label ? d->labels[at].frame : -1;
}

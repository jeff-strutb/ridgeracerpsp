/* The course event data (retail 0x0d5d80 to 0x0d6280): the map manager's view of a loaded
   course's event file. Setup turns the file's offsets into pointers; the rest look up the
   course section a position lies in, through a grid of cells and a list of section start
   distances. */

extern "C" {
void *PackEntryData(void *pack, int i) __asm__("_ZN8PackFile12GetEntryDataEi");
}

/* The event file header. Every pointer-like word is an offset from the header. */
struct EventHeader {
    int objects;        /* offset of the object records */
    int nObjects;
    int entries;        /* offset of the cell entries */
    int nEntries;
    int sections;       /* offset of the section table */
    int nSections;
    int m24;
    int m28;
    int m32;
    int m36;
    int m40;
    int m44;
    int m48;
    int names;          /* offset of the object names */
    int groups;         /* offset of the group records */
    int nGroups;
    int m64;
    int m68;
    float cellW;
    float cellD;
    int m80;
    int m84;
    int originX;
    int originZ;
};

/* A bounding sphere of an object. */
struct EventSphere {
    float x, y, z, r;
};

/* One object: its name, its pack data and its bounding spheres (in the file). */
struct EventObject {
    char *name;
    int m4[3];
    void *data;
    int nSpheres;
    EventSphere *spheres;
    int m28[7];
    int loaded;
    int m60;
};

/* One cell entry: the two grid coordinates it covers. */
struct EventEntry {
    int m0;
    int m4;
    int x;
    int z;
};

/* One section: its start distance and its run of cell entries. */
struct EventSection {
    int start;
    int first;
    int count;
    int m12;
};

/* A group: four offsets fixed up into pointers, the last a list of further offsets. */
struct EventGroup {
    int m0;
    int m4;
    int m8;
    int m12;
    int *first;         /* the objects drawn whole */
    int *inner;         /* those drawn inside a type 1 run */
    int *boxed;         /* those drawn sphere by sphere */
    int *list;
};

class CourseEvents {
public:
    void Setup(EventHeader *h, void *pack);
    void f_0d5f70();
    int FindSection(int dist);
    int Locate(int dist, int *out, int start, float x, float z, int def);
    int FindCell(int section, int x, int z);
    int CellX(float x);
    int CellZ(float z);
    float CellToX(int i);
    float CellToZ(int i);
    int MidX();
    int MidZ();

    EventHeader *header;
    EventObject *objects;
    EventEntry *entries;
    char *m12;
    char *m16;
    char *m20;
    char *m24;
    EventSection *sections;
    char *names;
    EventGroup *groups;
    int m40;
    int reverseLength;
};

/* @draft 0x0d5d80 us _ZN12CourseEvents5Setup
   WHAT IT DOES: Takes a loaded event file: points every table at its place in the file,
   names each object (the names are packed one after another), attaches each object's pack
   entry (none without a pack), marks it loaded and fixes up its file pointer; then fixes up
   every group's pointers and offset list.
   HOW: the spheres and the group's first three tables are pointers: their stores do not hold
   back the reads of the header's counts, while the loaded flag, an int, must go out before the
   object count is read again. The sections are set before m12: the header's load for them
   reuses the header's own argument register and so waits for the other loads.
   WAITS: no
   entry: the event file, the pack or 0; exit: nothing */
void CourseEvents::Setup(EventHeader *h, void *pack)
{
    int i;
    char *s;

    header = h;
    objects = (EventObject *)((char *)h + h->objects);
    entries = (EventEntry *)((char *)h + h->entries);
    sections = (EventSection *)((char *)h + h->sections);
    m12 = (char *)h + h->m24;
    m16 = (char *)h + h->m64;
    m20 = (char *)h + h->m32;
    m24 = (char *)h + h->m40;
    s = (char *)h + h->names;
    names = s;
    groups = (EventGroup *)((char *)h + h->groups);
    for (i = 0; i < header->nObjects; i++) {
        objects[i].name = s;
        while (*s)
            s++;
        s++;
        if (pack)
            objects[i].data = PackEntryData(pack, i);
        else
            objects[i].data = 0;
        objects[i].loaded = 1;
        objects[i].spheres = (EventSphere *)((char *)h + (int)objects[i].spheres);
    }
    for (i = 0; i < header->nGroups; i++) {
        EventGroup *g = &groups[i];
        int j;
        g->first = (int *)((char *)h + g->m0);
        g->inner = (int *)((char *)h + g->m4);
        g->boxed = (int *)((char *)h + g->m8);
        g->list = (int *)((char *)h + g->m12);
        for (j = 0; j < header->nEntries; j++)
            g->list[j] = (int)((char *)h + g->list[j]);
    }
}

/* @implements 0x0d5f70 us _ZN12CourseEvents8f_0d5f70
   WHAT IT DOES: Nothing. */
void CourseEvents::f_0d5f70()
{
}

/* @implements 0x0d5f78 us _ZN12CourseEvents11FindSection
   WHAT IT DOES: Returns the last section whose start distance is at or below the given
   distance (measured from the other end when the course runs in reverse), or -1. */
int CourseEvents::FindSection(int dist)
{
    int i;

    if (reverseLength != -1)
        dist = reverseLength - dist - 1;
    for (i = header->nSections - 1; i >= 0; i--) {
        if (dist >= sections[i].start)
            return i;
    }
    return -1;
}

/* @implements 0x0d5fd8 us _ZN12CourseEvents6Locate
   WHAT IT DOES: Finds the section holding the grid cell of (x, z): starts at the section for
   the distance (or the given one), tries every section once, wrapping round, and returns the
   matching cell entry (or the default). The section reached is written to *out. */
int CourseEvents::Locate(int dist, int *out, int start, float x, float z, int def)
{
    int cx = CellX(x);
    int cz = CellZ(z);
    int n = header->nSections;
    int s = FindSection(dist);
    int i;

    if (s >= 0)
        start = s;
    for (i = 0; i < n; i++) {
        int r = FindCell(start, cx, cz);
        if (r >= 0) {
            def = r;
            break;
        }
        start++;
        if (start == n)
            start = 0;
    }
    if (out)
        *out = start;
    return def;
}

/* @implements 0x0d60d4 us _ZN12CourseEvents8FindCell
   WHAT IT DOES: Returns the index of the section's cell entry covering (x, z), or -1. */
int CourseEvents::FindCell(int section, int x, int z)
{
    EventSection *sec = &sections[section];
    int first = sec->first;
    int count = sec->count;
    EventEntry *e = &entries[first];
    int i;

    for (i = 0; i < count; i++, e++) {
        if (e->x == x && e->z == z)
            return first + i;
    }
    return -1;
}

/* @implements 0x0d6138 us _ZN12CourseEvents5CellX
   WHAT IT DOES: The grid column of an x coordinate. */
int CourseEvents::CellX(float x)
{
    return (int)((x - header->cellW * header->originX) / header->cellW);
}

/* @implements 0x0d6164 us _ZN12CourseEvents5CellZ
   WHAT IT DOES: The grid row of a z coordinate. */
int CourseEvents::CellZ(float z)
{
    return (int)((z - header->cellD * header->originZ) / header->cellD);
}

/* @implements 0x0d6190 us _ZN12CourseEvents7CellToX
   WHAT IT DOES: The x coordinate of a grid column's edge. */
float CourseEvents::CellToX(int i)
{
    return ((float)i + (float)header->originX) * header->cellW;
}

/* @implements 0x0d61b4 us _ZN12CourseEvents7CellToZ
   WHAT IT DOES: The z coordinate of a grid row's edge. */
float CourseEvents::CellToZ(int i)
{
    return ((float)i + (float)header->originZ) * header->cellD;
}

/* @implements 0x0d61d8 us _ZN12CourseEvents4MidX
   WHAT IT DOES: The middle of the columns the cell entries cover. */
int CourseEvents::MidX()
{
    int hi = entries[0].x;
    int lo = entries[0].x;
    int i;

    for (i = 1; i < header->nEntries; i++) {
        if (lo > entries[i].x)
            lo = entries[i].x;
        if (hi < entries[i].x)
            hi = entries[i].x;
    }
    return (lo + hi) / 2;
}

/* @implements 0x0d622c us _ZN12CourseEvents4MidZ
   WHAT IT DOES: The middle of the rows the cell entries cover. */
int CourseEvents::MidZ()
{
    int hi = entries[0].z;
    int lo = entries[0].z;
    int i;

    for (i = 1; i < header->nEntries; i++) {
        if (lo > entries[i].z)
            lo = entries[i].z;
        if (hi < entries[i].z)
            hi = entries[i].z;
    }
    return (lo + hi) / 2;
}

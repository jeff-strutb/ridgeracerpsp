/* The course sound emitters (retail 0x0ca584 to 0x0ca814, the object file after the engine
   sound curve): each emitter builds two 128-entry tables per sound of its database record from
   the engine curve (InvertEngineCurve), and frees them again. */

/* A sound of an emitter's database record (96 bytes, after a 16-byte header). */
struct EmitterRec {
    short soundName;   /* the sound name the engine sound code plays (562) */
    char m2[6];
    short a[10];
    short b[10];
    short c[10];
    short d[10];
    char m88[5];
    char flag;
    char m94[2];
};

/* An emitter's database record: the number of sounds, then the sounds. */
struct EmitterData {
    short count;
    char m2[14];
    EmitterRec rec[1];
};

/* The two tables of one sound (52-byte stride in the emitter). */
struct EmitterCurve {
    float *lo;
    float *hi;
    char m8[44];
};

extern "C" {
float InvertEngineCurve(void *ctx, int xi, short *a, short *b);
extern const float kEngineCurveHiDivisor;    /* 127.0 */
extern const float kEngineCurveLoOffset;    /* 0.001 */
}

/* A sound emitter placed on the course (836 bytes). */
struct CEmitter {
    EmitterData *data;
    char m4[44];
    EmitterCurve curve[15];
    char m828[8];

    void BuildCurves(int kind, void *rec);
    void FreeCurves();
};

/* @implements 0x0ca584 us _ZN8CEmitter11BuildCurvesEiPv
   WHAT IT DOES: Takes database record rec: for each of its sounds allocates the two 128-entry
   tables and fills them from the engine curve every 10 units (the first scaled from 0..127,
   the second offset by 0.001), and clears the sound's flag byte. For kind nonzero (the map's
   own emitter) it sets the ten sounds' fixed ids and their 562 setting. */
void CEmitter::BuildCurves(int kind, void *rec)
{
    int e;
    int j;

    data = (EmitterData *)rec;
    for (e = 0; e < data->count; e++) {
        curve[e].hi = new float[128];
        curve[e].lo = new float[128];
        for (j = 0; j < 128; j++) {
            curve[e].hi[j] = InvertEngineCurve(this, j * 10, data->rec[e].c, data->rec[e].d) / kEngineCurveHiDivisor;
            curve[e].lo[j] = InvertEngineCurve(this, j * 10, data->rec[e].a, data->rec[e].b) + kEngineCurveLoOffset;
        }
        data->rec[e].flag = 0;
    }
    if (kind) {
        data->rec[0].soundName = 562;
        data->rec[0].flag = 17;
        data->rec[1].soundName = 562;
        data->rec[1].flag = 18;
        data->rec[2].soundName = 562;
        data->rec[2].flag = 32;
        data->rec[3].soundName = 562;
        data->rec[3].flag = 6;
        data->rec[4].soundName = 562;
        data->rec[4].flag = 6;
        data->rec[5].soundName = 562;
        data->rec[5].flag = 1;
        data->rec[6].soundName = 562;
        data->rec[6].flag = 1;
        data->rec[7].soundName = 562;
        data->rec[7].flag = 11;
        data->rec[8].soundName = 562;
        data->rec[8].flag = 29;
        data->rec[9].soundName = 562;
        data->rec[9].flag = 30;
    }
}

/* @implements 0x0ca77c us _ZN8CEmitter10FreeCurvesEv
   WHAT IT DOES: Frees the two tables of each of the record's sounds. */
void CEmitter::FreeCurves()
{
    int i;

    for (i = 0; i < data->count; i++) {
        if (curve[i].lo)
            delete[] curve[i].lo;
        if (curve[i].hi)
            delete[] curve[i].hi;
    }
}

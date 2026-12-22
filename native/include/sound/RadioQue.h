/* RadioQue.h: what the DJ is going to say (src/sound/RadioQue.cpp, Radio::CQue): up to 32 runs of up
   to 8 scripts, in a ring ordered by importance and age. */
#ifndef RR_SOUND_RADIOQUE_H
#define RR_SOUND_RADIOQUE_H

#include "rr/rr_types.h"
#include "sound/RadioData.h"

/* A script's sound files. */
typedef struct RadioRec {
    int16_t file[4];
} RadioRec;
RR_SIZE32(RadioRec, 8);

typedef struct RadioItem {
    RadioRec rec;
    const RadioEnt *ent;
    const RadioCond *tab;
    int32_t b;
} RadioItem;
RR_SIZE32(RadioItem, 20);

/* A run of scripts said together. */
typedef struct RadioNode {
    RadioItem e[8];
    int32_t wait;               /* frames times 16 before it is dropped */
    int32_t delay;              /* and before it may start */
    uint16_t n;                 /* scripts */
    uint32_t serial;            /* its age */
    struct RadioNode *prev;     /* NULL: the node is free */
    struct RadioNode *next;
} RadioNode;
RR_SIZE32(RadioNode, 184);
RR_OFF32(RadioNode, n, 168);

typedef struct CRadioQue {
    int16_t maxNodes;           /* runs that may wait */
    int32_t queued;
    uint32_t serial;
    RadioNode nodes[32];
    RadioNode staged;           /* the run asked for this frame; n 0: none */
    RadioNode *listHead;
    RadioNode *selected;        /* the run to say now */
} CRadioQue;
RR_SIZE32(CRadioQue, 6092);
RR_OFF32(CRadioQue, staged, 5900);

void CRadioQue_Init(CRadioQue *self);
void CRadioQue_Fini(CRadioQue *self);
void CRadioQue_Update(CRadioQue *self, int stop);
RadioNode *CRadioQue_GetSelected(CRadioQue *self);
const RadioEnt *CRadioQue_GetScript(CRadioQue *self, int i);
int CRadioQue_GetScriptCount(CRadioQue *self);
RadioNode *CRadioQue_GetNode(CRadioQue *self, int node);
const RadioEnt *CRadioQue_GetNodeScript(CRadioQue *self, int node, int i);
int CRadioQue_GetNodeScriptCount(CRadioQue *self, int node);
int CRadioQue_StageRun(CRadioQue *self, const RadioEnt **ents, const RadioRec *recs, uint16_t n, const RadioCond *t, int b);
int CRadioQue_RemoveSelected(CRadioQue *self);
void CRadioQue_Reset(CRadioQue *self);
int CRadioQue_SetMaxNodes(CRadioQue *self, int16_t max);
int CRadioQue_HasStaged(CRadioQue *self);
int CRadioQue_CountDown(CRadioQue *self);
int CRadioQue_SortNodes(CRadioQue *self);
int CRadioQue_SelectReady(CRadioQue *self);
int CRadioQue_Unlink(CRadioQue *self, RadioNode *p);
int CRadioQue_AddStaged(CRadioQue *self);
void CRadioQue_ClearStaged(CRadioQue *self);
int CRadioQue_DropBelow(CRadioQue *self, int8_t pri);

#endif

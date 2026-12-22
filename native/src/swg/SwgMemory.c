/* SwgMemory.c: what a movie keeps apart from its clips: its buttons, item selectors, queued actions and
 * script player; and what a clip keeps: the controllers of its frames, by key. */
#include "swg_int.h"

/* ---- a movie's objects ---- */
SwgMemory *SwgMemory_New(void)
{
    SwgMemory *m = SWG_NEW(SwgMemory);
    m->commands.next = m->commands.prev = &m->commands;
    m->replay = SWG_NEW(Replay);
    return m;
}

/* @from 0x059890 0x059a8c */
void SwgMemory_Delete(SwgMemory *m)
{
    SwgMemoryClearCommands(m);
    SwgHeapFree(m->buttons);
    SwgHeapFree(m->selectors);
    SwgHeapFree(m->replay);
    SwgHeapFree(m);
}

/* @from 0x059cd4
   Makes the buttons and item selectors of a movie anew. */
void SwgMemorySetUpMovie(SwgMemory *m, Movie *owner, const SwgData *file)
{
    m->file = file;
    m->movie = owner;

    SwgHeapFree(m->buttons);
    m->buttons = NULL;
    m->nbuttons = file->nbuttons;
    if (file->nbuttons)
        m->buttons = SwgHeapAlloc((size_t)file->nbuttons * sizeof *m->buttons);
    for (int i = 0; i < file->nbuttons; i++)
        ButtonController_Init(&m->buttons[i], file->items[file->buttons[i]].u.button);

    SwgHeapFree(m->selectors);
    m->selectors = NULL;
    if (file->nselectors)
        m->selectors = SwgHeapAlloc((size_t)file->nselectors * sizeof *m->selectors);
    for (int i = 0; i < file->nselectors; i++)
        ItemSelector_Init(&m->selectors[i], owner, m, file, i, &file->selectors[i]);

    ReplayAttach(m->replay, owner);
}

/* @from 0x05a01c
   Makes a clip, tells the scripts about it unless quiet, and does the actions that wait for it. */
MovieController *SwgMemoryNewMovieController(SwgMemory *m, MovieController *parent, const SwgData *file,
                                             const SwgClipDef *def, int id, int quiet)
{
    MovieController *c = SWG_NEW(MovieController);
    MovieController_Init(c, m->movie, MovieMemory_New(m, def->nkeys), parent, file, def, id);
    if ((m->movie->data->flags & SWG_HAS_SCRIPTS) && !quiet)
        ASContextRegisterClip(m->movie->context, c);
    if (id != -1)
        SwgMemory_RunCommands(m, c);
    return c;
}

/* @from 0x05a258 */
void SwgMemoryDeleteMovieController(SwgMemory *m, MovieController *c)
{
    MovieController_RunSlot(c, SWG_SLOT_UNLOAD);
    MovieMemory *memory = c->memory;
    MovieController_Fini(c);
    if ((m->movie->data->flags & SWG_HAS_SCRIPTS) && c->attachment)
        ASContextUnregisterClip(m->movie->context, c);
    MovieMemory_Delete(memory);
    SwgHeapFree(c);
}

/* @from 0x05a30c */
ButtonController *SwgMemoryGetButtonController(SwgMemory *m, int i)
{
    return i >= 0 && i < m->nbuttons ? &m->buttons[i] : NULL;
}

/* @from 0x05a360 */
ItemSelector *SwgMemoryGetItemSelector(SwgMemory *m, int i) { return &m->selectors[i]; }

/* @from 0x05a3e0 */
Replay *SwgMemoryGetReplayer(SwgMemory *m) { return m->replay; }

/* ---- queued actions ---- */
static void drop_command(MovieCommand *c)
{
    c->prev->next = c->next;
    c->next->prev = c->prev;
    SwgHeapFree(c);
}

/* @from 0x05a378 */
void SwgMemorySubmitCommand(SwgMemory *m, MovieCommand *c)
{
    c->next = &m->commands;
    c->prev = m->commands.prev;
    c->prev->next = c;
    m->commands.prev = c;
}

/* @from 0x059848 */
void SwgMemoryClearCommands(SwgMemory *m)
{
    while (m->commands.next != &m->commands)
        drop_command(m->commands.next);
}

/* @from 0x05a3b0 0x061458 */
void SwgMemoryRemoveCommands(SwgMemory *m, int id)
{
    for (MovieCommand *c = m->commands.next, *next; c != &m->commands; c = next) {
        next = c->next;
        if (c->id == id)
            drop_command(c);
    }
}

/* @from 0x05c698 0x160a30
   Does the actions that wait for a clip, in the order they were queued. Those marked immediate stay for
   the next clip of that name. */
void SwgMemory_RunCommands(SwgMemory *m, MovieController *clip)
{
    for (MovieCommand *c = m->commands.next, *next; c != &m->commands; c = next) {
        if (c->id == clip->id)
            MovieCommand_Execute(c, clip);
        next = c->next;
        if (c->id == clip->id && !c->immediate)
            drop_command(c);
    }
}

/* @from 0x15d59c 0x15d740 0x15d7a4 0x15d808 0x15d86c 0x15d8d0 0x15d934 */
void MovieCommand_Execute(const MovieCommand *c, MovieController *clip)
{
    const float *f = c->arg.f;
    switch (c->action) {
    case SWG_DO_TRANSLATE:      MovieController_Translate(clip, f[0], f[1]); break;
    case SWG_DO_SET_POSITION:   MovieController_SetPosition(clip, f[0], f[1]); break;
    case SWG_DO_ROTATE:         MovieController_Rotate(clip, f[0]); break;
    case SWG_DO_SCALE:          MovieController_Scale(clip, f[0], f[1]); break;
    case SWG_DO_SET_SCALE:      MovieController_SetScale(clip, f[0], f[1]); break;
    case SWG_DO_SET_MATRIX:     MovieController_SetMatrix(clip, &c->arg.matrix); break;
    case SWG_DO_SET_ALPHA:      MovieController_SetAlpha(clip, f[0]); break;
    case SWG_DO_SET_CXFORM:     MovieController_SetCxform(clip, &c->arg.cxform); break;
    case SWG_DO_STOP:           MovieController_Stop(clip); break;
    case SWG_DO_PLAY:           MovieController_Play(clip); break;
    case SWG_DO_GOTO_FRAME:     MovieController_GotoFrame(clip, c->arg.i); break;
    case SWG_DO_NEXT_FRAME:     MovieController_NextFrame(clip); break;
    case SWG_DO_PREV_FRAME:     MovieController_PrevFrame(clip); break;
    case SWG_DO_GOTO_LABEL:     MovieController_GotoLabel(clip, c->arg.i); break;
    case SWG_DO_SET_VISIBLE:    MovieController_SetVisible(clip, c->arg.i); break;
    }
}

/* ---- a clip's controllers ---- */
MovieMemory *MovieMemory_New(SwgMemory *memory, int count)
{
    MovieMemory *m = SWG_NEW(MovieMemory);
    m->memory = memory;
    m->count = count;
    m->current = SwgHeapAlloc((size_t)(count + 1) * sizeof *m->current);
    m->previous = SwgHeapAlloc((size_t)(count + 1) * sizeof *m->previous);
    return m;
}

/* @from 0x0622bc 0x062340 */
void MovieMemory_Delete(MovieMemory *m)
{
    if (!m)
        return;
    SwgHeapFree(m->scripts);
    SwgHeapFree(m->current);
    SwgHeapFree(m->previous);
    SwgHeapFree(m);
}

/* @from 0x0623d0
   This frame's controllers become the last one's. */
void MovieMemory_SwapControllers(MovieMemory *m)
{
    SwgController **old = m->current;
    m->current = m->previous;
    m->previous = old;
    memset(m->current, 0, (size_t)m->count * sizeof *m->current);
}

/* @from 0x062408 */
SwgController *MovieMemory_GetController(const MovieMemory *m, int key) { return m->current[key]; }

/* @from 0x06241c */
SwgController *MovieMemory_GetPreviousController(const MovieMemory *m, int key) { return m->previous[key]; }

/* @from 0x062430 */
void MovieMemory_SetController(MovieMemory *m, int key, SwgController *c) { m->current[key] = c; }

/* @from 0x0624e4 */
void MovieMemory_QueueScript(MovieMemory *m, int script)
{
    SWG_GROW(m->scripts, m->nscripts, m->scriptCapacity, m->nscripts + 1);
    m->scripts[m->nscripts++] = script;
}

/* @from 0x062520 */
void MovieMemory_ClearQueuedScripts(MovieMemory *m) { m->nscripts = 0; }

/* ---- controllers ---- */
MovieController *SwgController_AsClip(SwgController *c)
{
    return c && c->vt->type == SWG_CONTROLLER_CLIP ? (MovieController *)c : NULL;
}

ButtonController *SwgController_AsButton(SwgController *c)
{
    return c && c->vt->type == SWG_CONTROLLER_BUTTON ? (ButtonController *)c : NULL;
}

static void button_fini(SwgController *c) { (void)c; }
const SwgControllerVtbl g_buttonControllerVtbl = { button_fini, SWG_CONTROLLER_BUTTON };

/* @from 0x1607cc 0x160834 */
void ButtonController_Init(ButtonController *self, const SwgButton *shape)
{
    memset(self, 0, sizeof *self);
    self->base.vt = &g_buttonControllerVtbl;
    self->shape = shape;
    self->triggers = shape->triggers;
    self->ntriggers = shape->ntriggers;
    self->state = 1;
}

#include "worker.h"

#include "worker_priority.h"

static void entry(void *arg)
{
	worker *w = arg;
	w->run(w->arg);
	__sync_synchronize();
	w->done = true;
}

static void prepare(worker *w, ThreadFunc run, void *arg)
{
	w->run = run;
	w->arg = arg;
	w->done = false;
	w->stop = false;
	w->abandoned = false;
}

bool worker_start(worker *w, ThreadFunc run, void *arg, size_t stack)
{
	prepare(w, run, arg);
	__sync_synchronize();
	/* Below the decoder, like every worker that can overlap playback. */
	w->thread = threadCreate(entry, w, stack, background_priority(), -2,
	                         false);
	return w->thread != NULL;
}

void worker_run_here(worker *w, ThreadFunc run, void *arg)
{
	prepare(w, run, arg);
	w->thread = NULL;
	entry(w);
}

void worker_join(worker *w)
{
	if (!w->thread)
		return;
	threadJoin(w->thread, U64_MAX);
	threadFree(w->thread);
	w->thread = NULL;
}

bool worker_poll(worker *w)
{
	if (!worker_finished(w))
		return false;
	worker_join(w);
	return true;
}

void worker_abort(worker *w)
{
	w->stop = true;
}

void worker_abandon(worker *w)
{
	w->stop = true;
	w->abandoned = true;
}

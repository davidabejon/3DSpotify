/* One background job on its own thread, shared by every module that has
 * one, so they start, finish and cancel alike:
 *
 *   worker_start    runs the job below the calling thread
 *   worker_poll     once per frame: true once, when it has finished
 *   worker_abort    asks it to stop; the job reads `stop`
 *   worker_abandon  asks it to stop and marks its result as unwanted; the
 *                   caller goes on polling, without waiting for it
 *   worker_join     waits for it (a session or the app going away)
 *
 * A worker runs one job at a time. It must stay at the same address while
 * it runs, and be zeroed only when it does not. The calls are for the
 * thread that started it. */
#ifndef WORKER_H
#define WORKER_H

#include <3ds.h>
#include <3ds/thread.h>

#include <stdbool.h>
#include <stddef.h>

typedef struct {
	Thread thread;
	ThreadFunc run;
	void *arg;
	volatile bool done;       /* the job returned: its writes are visible */
	volatile bool stop;       /* asked to end early */
	bool abandoned;           /* nobody wants the result */
} worker;

/* False when the thread cannot be created; the worker is then idle. */
bool worker_start(worker *w, ThreadFunc run, void *arg, size_t stack);

/* Runs the job on the calling thread instead, for when worker_start failed
 * and the job cannot be skipped. */
void worker_run_here(worker *w, ThreadFunc run, void *arg);

/* Started and not joined yet, finished or not. */
static inline bool worker_running(const worker *w)
{
	return w->thread != NULL;
}

/* The job returned and has not been joined yet. */
static inline bool worker_finished(const worker *w)
{
	if (!w->thread || !w->done)
		return false;
	__sync_synchronize();
	return true;
}

bool worker_poll(worker *w);
void worker_abort(worker *w);
void worker_abandon(worker *w);
void worker_join(worker *w);

#endif

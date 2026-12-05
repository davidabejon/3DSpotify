/* The console's own state for the status bar (docs/STYLES.md 5.22): the
 * clock. Plain values, no ui/ types: main.c puts them in a status_sample
 * (status_logic.h). Main thread only. */
#ifndef SYS3DS_H
#define SYS3DS_H

/* Seconds since 1970 of the console's clock, which holds local time
 * (status_set_clock); -1 when it cannot be read. */
long long sys3ds_clock(void);

#endif

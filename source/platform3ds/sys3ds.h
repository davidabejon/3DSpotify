/* The console's own state for the status bar (docs/STYLES.md 5.22): the
 * clock, the battery and the Wi-Fi's strength. Plain values, no ui/ types: main.c puts them in a
 * status_sample (status_logic.h). Main thread only. */
#ifndef SYS3DS_H
#define SYS3DS_H

#include <stdbool.h>

/* Seconds since 1970 of the console's clock, which holds local time
 * (status_set_clock); -1 when it cannot be read. */
long long sys3ds_clock(void);

/* ptm's battery level (0..5) and whether the charger is plugged in. ptm:u
 * must be open (main.c's ptmuInit); false when it does not answer. */
bool sys3ds_battery(int *level, bool *adapter);

/* The MCU's battery percentage: mcu::HWC is opened once, and may be
 * refused (a .cia whose RSF does not list it). Without it, -1 and the bar
 * shows the level alone. */
bool sys3ds_battery_pct_init(void);
void sys3ds_battery_pct_exit(void);
int sys3ds_battery_pct(void);

/* The Wi-Fi's strength, 0..3, from shared memory: no IPC. It says nothing
 * of a connection; main.c asks AC for that (wifi_down). */
int sys3ds_wifi_bars(void);

#endif

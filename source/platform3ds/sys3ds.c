#include "sys3ds.h"

#include <3ds.h>

#include <time.h>

static bool mcu_ready;

long long sys3ds_clock(void)
{
	time_t now = time(NULL);
	return now == (time_t)-1 ? -1 : (long long)now;
}

bool sys3ds_battery(int *level, bool *adapter)
{
	u8 lvl = 0;
	bool plugged = false;
	if (R_FAILED(PTMU_GetBatteryLevel(&lvl)) ||
	    R_FAILED(PTMU_GetAdapterState(&plugged)))
		return false;
	*level = lvl;
	*adapter = plugged;
	return true;
}

bool sys3ds_battery_pct_init(void)
{
	if (!mcu_ready)
		mcu_ready = R_SUCCEEDED(mcuHwcInit());
	return mcu_ready;
}

void sys3ds_battery_pct_exit(void)
{
	if (mcu_ready)
		mcuHwcExit();
	mcu_ready = false;
}

int sys3ds_wifi_bars(void)
{
	u8 bars = osGetWifiStrength();
	return bars > 3 ? 3 : bars;
}

int sys3ds_battery_pct(void)
{
	u8 pct = 0;
	if (!mcu_ready || R_FAILED(MCUHWC_GetBatteryLevel(&pct)))
		return -1;
	return pct > 100 ? 100 : pct;
}

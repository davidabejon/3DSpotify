/* Status bar, phase 0: what the top screen status bar would read, measured
 * on the console before any of it is written.
 *
 * Once a second it reads and prints, on the bottom screen and in
 * sdmc:/3ds/3DSpotify/probe_status.log:
 *
 *   clock    time(NULL) through gmtime_r: the RTC holds local time and
 *            newlib has no time zone, so this should be the wall clock
 *   ptm      PTMU_GetBatteryLevel (0..5), PTMU_GetBatteryChargeState and
 *            PTMU_GetAdapterState, each with its time in microseconds
 *   mcu      MCUHWC_GetBatteryLevel (0..100) and its time, if mcuHwcInit
 *            works from a .3dsx
 *   wifi     osGetWifiStrength (shared memory), ACU_GetWifiStatus and
 *            ACU_GetStatus with their times
 *   headset  osIsHeadsetConnected
 *
 * The worst time of each call so far is kept and printed every ten lines
 * and on exit. A marks the log (to note "unplugged the charger" and the
 * like), START quits.
 */
#include <3ds.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>

#define LOG_DIR   "sdmc:/3ds/3DSpotify"
#define LOG_PATH  LOG_DIR "/probe_status.log"
#define POLL_MS   1000
#define WORST_EVERY 10

static FILE *logf;

static void say(const char *fmt, ...)
{
	char line[256];
	va_list ap;
	va_start(ap, fmt);
	vsnprintf(line, sizeof(line), fmt, ap);
	va_end(ap);
	fputs(line, stdout);
	if (logf) {
		fputs(line, logf);
		fflush(logf);
	}
}

static u64 now_us(void)
{
	return svcGetSystemTick() / (SYSCLOCK_ARM11 / 1000000ULL);
}

/* The worst time of each call, in microseconds. */
enum { W_PTM_LEVEL, W_PTM_CHARGE, W_PTM_ADAPTER, W_MCU_LEVEL,
       W_ACU_WIFI, W_ACU_STATUS, W_COUNT };
static const char *const W_NAMES[W_COUNT] = {
	"PTMU_GetBatteryLevel", "PTMU_GetBatteryChargeState",
	"PTMU_GetAdapterState", "MCUHWC_GetBatteryLevel",
	"ACU_GetWifiStatus", "ACU_GetStatus",
};
static u32 worst[W_COUNT];

static void note(int which, u32 us)
{
	if (us > worst[which])
		worst[which] = us;
}

static void say_worst(bool ptm, bool mcu, bool ac)
{
	say("-- worst times (us):");
	for (int i = 0; i < W_COUNT; i++) {
		bool on = (i <= W_PTM_ADAPTER) ? ptm : (i == W_MCU_LEVEL) ? mcu : ac;
		if (on)
			say(" %s %lu", W_NAMES[i], (unsigned long)worst[i]);
	}
	say("\n");
}

/* One line: every value, and the time of each call after it. */
static void sample(bool ptm, bool mcu, bool ac)
{
	char clock[16] = "??:??:??";
	time_t t = time(NULL);
	struct tm tm;
	if (gmtime_r(&t, &tm))
		snprintf(clock, sizeof(clock), "%02d:%02d:%02d",
		         tm.tm_hour, tm.tm_min, tm.tm_sec);

	char line[200];
	int n = snprintf(line, sizeof(line), "%s", clock);

	if (ptm) {
		u8 level = 0xFF, charge = 0xFF;
		bool adapter = false;
		u64 t0 = now_us();
		Result r1 = PTMU_GetBatteryLevel(&level);
		u64 t1 = now_us();
		Result r2 = PTMU_GetBatteryChargeState(&charge);
		u64 t2 = now_us();
		Result r3 = PTMU_GetAdapterState(&adapter);
		u64 t3 = now_us();
		note(W_PTM_LEVEL, (u32)(t1 - t0));
		note(W_PTM_CHARGE, (u32)(t2 - t1));
		note(W_PTM_ADAPTER, (u32)(t3 - t2));
		n += snprintf(line + n, sizeof(line) - n,
		              " lvl %d(%lu) chg %d(%lu) ac %d(%lu)",
		              R_SUCCEEDED(r1) ? level : -1, (unsigned long)(t1 - t0),
		              R_SUCCEEDED(r2) ? charge : -1, (unsigned long)(t2 - t1),
		              R_SUCCEEDED(r3) ? adapter : -1, (unsigned long)(t3 - t2));
	}

	if (mcu) {
		u8 pct = 0xFF;
		u64 t0 = now_us();
		Result r = MCUHWC_GetBatteryLevel(&pct);
		u64 t1 = now_us();
		note(W_MCU_LEVEL, (u32)(t1 - t0));
		n += snprintf(line + n, sizeof(line) - n, " pct %d(%lu)",
		              R_SUCCEEDED(r) ? pct : -1, (unsigned long)(t1 - t0));
	}

	n += snprintf(line + n, sizeof(line) - n, " str %u",
	              (unsigned)osGetWifiStrength());

	if (ac) {
		u32 wifi = 0xFF, status = 0xFF;
		u64 t0 = now_us();
		Result r1 = ACU_GetWifiStatus(&wifi);
		u64 t1 = now_us();
		Result r2 = ACU_GetStatus(&status);
		u64 t2 = now_us();
		note(W_ACU_WIFI, (u32)(t1 - t0));
		note(W_ACU_STATUS, (u32)(t2 - t1));
		n += snprintf(line + n, sizeof(line) - n, " wifi %ld(%lu) st %ld(%lu)",
		              R_SUCCEEDED(r1) ? (long)wifi : -1L,
		              (unsigned long)(t1 - t0),
		              R_SUCCEEDED(r2) ? (long)status : -1L,
		              (unsigned long)(t2 - t1));
	}

	snprintf(line + n, sizeof(line) - n, " hp %d\n",
	         osIsHeadsetConnected() ? 1 : 0);
	say("%s", line);
}

int main(void)
{
	gfxInitDefault();
	consoleInit(GFX_BOTTOM, NULL);

	mkdir(LOG_DIR, 0777);
	logf = fopen(LOG_PATH, "a");

	say("probe_status: A marks the log, START quits\n");
	if (!logf)
		say("could not open %s\n", LOG_PATH);

	Result rc = ptmuInit();
	bool ptm = R_SUCCEEDED(rc);
	say("ptmuInit: %s 0x%08lX\n", ptm ? "ok" : "FAILED", (unsigned long)rc);

	rc = mcuHwcInit();
	bool mcu = R_SUCCEEDED(rc);
	say("mcuHwcInit: %s 0x%08lX\n", mcu ? "ok" : "FAILED", (unsigned long)rc);

	rc = acInit();
	bool ac = R_SUCCEEDED(rc);
	say("acInit: %s 0x%08lX\n", ac ? "ok" : "FAILED", (unsigned long)rc);

	say("columns: time, lvl 0..5, chg, ac(adapter), pct 0..100, str 0..3,"
	    " wifi, st, hp; (n) = us\n");

	u64 next = 0;
	int lines = 0, marks = 0;
	while (aptMainLoop()) {
		hidScanInput();
		u32 down = hidKeysDown();
		if (down & KEY_START)
			break;
		if (down & KEY_A)
			say("== mark %d ==\n", ++marks);

		u64 now = now_us();
		if (now >= next) {
			next = now + POLL_MS * 1000ULL;
			sample(ptm, mcu, ac);
			if (++lines % WORST_EVERY == 0)
				say_worst(ptm, mcu, ac);
		}

		gfxFlushBuffers();
		gfxSwapBuffers();
		gspWaitForVBlank();
	}

	say_worst(ptm, mcu, ac);
	if (ac)
		acExit();
	if (mcu)
		mcuHwcExit();
	if (ptm)
		ptmuExit();
	if (logf)
		fclose(logf);
	gfxExit();
	return 0;
}

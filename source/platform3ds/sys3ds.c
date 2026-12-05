#include "sys3ds.h"

#include <time.h>

long long sys3ds_clock(void)
{
	time_t now = time(NULL);
	return now == (time_t)-1 ? -1 : (long long)now;
}

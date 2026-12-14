#include "time2.h"
#include <time.h>

double timespec_to_sec(struct timespec* timspc)
{
	return
		(double)(timspc->tv_sec)+(timspc->tv_nsec/1000000000.0);
}

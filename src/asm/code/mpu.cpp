/*
 * Replaces the Watcom inline assembly (#pragma aux) for Get_CPU_Clock in CODE/MPU.H.
 *
 * Get_CPU_Clock(high)  the Pentium time stamp counter (rdtsc): returns the low 32 bits, stores the high
 *                      32 bits in `high`. Only the benchmark timers (CODE/BENCH.H, PentiumTimerClass) use
 *                      it. There is no portable cycle counter, so the platform's millisecond clock is
 *                      scaled to a nominal 100 MHz CPU (the RISC-V board model): 100000 "cycles" per ms.
 *                      Doubt: benchmark numbers are therefore in nominal, not real, cycles.
 */
#include <stdint.h>
#include "plat/plat.h"

unsigned long Get_CPU_Clock(unsigned long &high);

unsigned long Get_CPU_Clock(unsigned long &high)
{
	uint64_t cycles = (uint64_t)plat::ms() * 100000U;
	high = (unsigned long)(uint32_t)(cycles >> 32);
	return (unsigned long)(uint32_t)cycles;
}

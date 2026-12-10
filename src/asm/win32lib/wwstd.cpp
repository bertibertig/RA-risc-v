/*
 * Out-of-line versions of the ABS / MIN / MAX templates in WIN32LIB/INCLUDE/WWSTD.H.
 *
 * WWSTD.H declares plain functions next to the templates ("int ABS(int); int MIN(int, int); ..."). C++
 * overload resolution prefers those non-template declarations, so GCC calls them; Watcom (#pragma option
 * -Jg) generated them from the templates. They are defined here with the templates' exact semantics:
 *   ABS(a)    (a < 0) ? -a : a
 *   MIN(a, b) (b < a) ? b : a
 *   MAX(a, b) (b > a) ? b : a
 * Only the variants the game calls are defined (ABS(int), MIN/MAX for int and long).
 * Doubt: ABS of the most negative int overflows (as it did on x86, giving the same value back); computed
 * with unsigned arithmetic here to get that x86 result without undefined behaviour.
 */
#include <wwstd.h>

int ABS(int a)
{
	return (a < 0) ? (int)(0U - (unsigned int)a) : a;
}

int MIN(int a, int b)
{
	return (b < a) ? b : a;
}

long MIN(long a, long b)
{
	return (b < a) ? b : a;
}

int MAX(int a, int b)
{
	return (b > a) ? b : a;
}

long MAX(long a, long b)
{
	return (b > a) ? b : a;
}

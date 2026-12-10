/*
 * Replaces CODE/CPUID.ASM (declared extern "C" in CODE/GETCPU.CPP and CODE/STATS.CPP).
 *
 * CPUType                   CPU family found by Detect_MMX_Availability (0 until it runs, as in the asm)
 * VendorID                  CPUID vendor string; stays "Not available" (the asm's initial text)
 * Detect_MMX_Availability() the asm probes EFLAGS and CPUID; here it reports a plain Pentium-class CPU
 *                           without MMX: sets CPUType to 5 and returns 0 (false).
 *
 * The callers declare VendorID as a single "char" and use its address as a string; the asm reserved
 * 19 bytes ("Not available" plus 6 zero bytes). It is defined here as that 19-byte array under the same
 * C name, so the string read through &VendorID is complete.
 * Doubt: the CPU family reported (5) is a choice: the board has no x86 CPU; only statistics (left out of
 * the port) and Get_CPU_Type, which nothing calls, read it.
 */

extern "C" {
char CPUType = 0;
char VendorID[19] = "Not available";
int Detect_MMX_Availability(void);
}

extern "C" int Detect_MMX_Availability(void)
{
	CPUType = 5;
	return 0;
}

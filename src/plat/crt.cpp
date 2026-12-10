/*
 * Watcom / Microsoft C library extras that GCC's libraries do not have (declared in watcom_gcc.h).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

extern "C" {

static char *to_text(unsigned long value, bool negative, char *buf, int radix)
{
	char tmp[40];
	int n = 0;
	if (radix < 2 || radix > 36) radix = 10;
	do {
		int d = (int)(value % radix);
		tmp[n++] = (char)(d < 10 ? '0' + d : 'a' + d - 10);
		value /= radix;
	} while (value);
	char *p = buf;
	if (negative) *p++ = '-';
	while (n) *p++ = tmp[--n];
	*p = 0;
	return buf;
}

char *itoa(int value, char *buf, int radix)
{
	bool neg = radix == 10 && value < 0;
	return to_text(neg ? 0ul - (unsigned long)(long)value : (unsigned long)(unsigned)value, neg, buf, radix);
}
char *ltoa(long value, char *buf, int radix)
{
	bool neg = radix == 10 && value < 0;
	return to_text(neg ? 0ul - (unsigned long)value : (unsigned long)value, neg, buf, radix);
}
char *ultoa(unsigned long value, char *buf, int radix) { return to_text(value, false, buf, radix); }

long filelength(int fd)
{
	struct stat st;
	return fstat(fd, &st) == 0 ? (long)st.st_size : -1;
}

/* "C:\dir\name.ext" <-> parts, Windows rules ('\' or '/' separate folders) */
void _splitpath(const char *path, char *drive, char *dir, char *fname, char *ext)
{
	const char *p = path;
	if (drive) drive[0] = 0;
	if (p[0] && p[1] == ':') {
		if (drive) { drive[0] = p[0]; drive[1] = ':'; drive[2] = 0; }
		p += 2;
	}
	const char *last_slash = nullptr;
	for (const char *q = p; *q; q++)
		if (*q == '\\' || *q == '/') last_slash = q;
	const char *name = last_slash ? last_slash + 1 : p;
	if (dir) {
		size_t n = (size_t)(name - p);
		memcpy(dir, p, n);
		dir[n] = 0;
	}
	const char *dot = strrchr(name, '.');
	if (!dot) dot = name + strlen(name);
	if (fname) {
		memcpy(fname, name, (size_t)(dot - name));
		fname[dot - name] = 0;
	}
	if (ext) strcpy(ext, dot);
}

void _makepath(char *path, const char *drive, const char *dir, const char *fname, const char *ext)
{
	path[0] = 0;
	if (drive && drive[0]) {
		path[0] = drive[0];
		path[1] = ':';
		path[2] = 0;
	}
	if (dir && dir[0]) {
		strcat(path, dir);
		char last = dir[strlen(dir) - 1];
		if (last != '\\' && last != '/') strcat(path, "\\");
	}
	if (fname) strcat(path, fname);
	if (ext && ext[0]) {
		if (ext[0] != '.') strcat(path, ".");
		strcat(path, ext);
	}
}

} // extern "C"

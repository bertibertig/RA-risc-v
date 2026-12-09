/*
 * POSIX functions that newlib does not provide for bare metal, backed by mramfs:
 * directories (opendir/readdir/closedir), current directory, mkdir, utime, access.
 */
#include <dirent.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>

#include "mramfs.h"

DIR *opendir(const char *path) {
	DIR *d = (DIR *)malloc(sizeof(DIR));
	if (!d) return NULL;
	strncpy(d->path, path, sizeof(d->path) - 1);
	d->path[sizeof(d->path) - 1] = 0;
	d->index = 0;
	return d;
}

struct dirent *readdir(DIR *d) {
	const char *n = mramfs_dir_entry(d->path, &d->index);
	if (!n) return NULL;
	strncpy(d->ent.d_name, n, sizeof(d->ent.d_name) - 1);
	d->ent.d_name[sizeof(d->ent.d_name) - 1] = 0;
	return &d->ent;
}

int closedir(DIR *d) {
	free(d);
	return 0;
}

int chdir(const char *path) { return mramfs_chdir(path); }

char *getcwd(char *buf, size_t size) {
	const char *c = mramfs_getcwd();
	if (strlen(c) + 2 > size) {
		errno = ERANGE;
		return NULL;
	}
	buf[0] = '/';
	strcpy(buf + 1, c);
	return buf;
}

/* directories always "exist"; RAM files need no directories */
int mkdir(const char *path, mode_t mode) {
	(void)path;
	(void)mode;
	return 0;
}

#include <utime.h>
int utime(const char *path, const struct utimbuf *times) {
	(void)path;
	(void)times;
	return 0;
}

int access(const char *path, int mode) {
	(void)mode;
	struct stat st;
	return stat(path, &st);
}

int rename(const char *from, const char *to) {
	(void)from;
	(void)to;
	errno = ENOSYS;
	return -1;
}

/* C++ static destructors register with __cxa_atexit(..., &__dso_handle); normally from crtbegin.o,
 * which -nostartfiles leaves out. One module, so any unique address does. */
void *__dso_handle = &__dso_handle;

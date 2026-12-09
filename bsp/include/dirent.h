/*
 * Minimal <dirent.h> for bare metal (newlib has none for this target), backed by mramfs.
 * Only what the ports so far used (Unreal's Core): opendir/readdir/closedir over the files of one directory.
 */
#ifndef BSP_DIRENT_H
#define BSP_DIRENT_H

#ifdef __cplusplus
extern "C" {
#endif

struct dirent {
	char d_name[128];
};

typedef struct {
	char path[128];
	int index;
	struct dirent ent;
} DIR;

DIR *opendir(const char *path);
struct dirent *readdir(DIR *dir);
int closedir(DIR *dir);

#ifdef __cplusplus
}
#endif

#endif

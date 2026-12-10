/*
 * Files: the Win32 and DOS file calls of the game, on top of the C library (POSIX on the host, the
 * semihosting/RAM-disk file layer on the VP).
 *
 * Windows file names are not case-sensitive and use '\' and drive letters; the game data on disk keeps
 * whatever case the installer used (main.mix, REDALERT.MIX, ...). plat_path() turns a game path into a
 * real one: drive letter removed, '\' -> '/', every part matched without regard to case.
 */
#include <windows.h>
#include <dos.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <fnmatch.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <unistd.h>

#include <string>

#include "plat.h"

/* game path -> real path (exposed for the C-library wrappers in crt.cpp) */
std::string plat_path(const char *name)
{
	std::string in(name ? name : "");
	if (in.size() >= 2 && in[1] == ':' && isalpha((unsigned char)in[0])) in.erase(0, 2);
	for (char &c : in)
		if (c == '\\') c = '/';
	std::string out = in[0] == '/' ? "/" : "";
	size_t pos = in[0] == '/' ? 1 : 0;
	while (pos <= in.size()) {
		size_t end = in.find('/', pos);
		if (end == std::string::npos) end = in.size();
		std::string part = in.substr(pos, end - pos);
		pos = end + 1;
		if (part.empty()) continue;
		std::string dir = out.empty() ? "." : out;
		std::string candidate = (out.empty() || out == "/" ? out : out + "/") + part;
		struct stat st;
		if (stat(candidate.c_str(), &st) != 0) {
			if (DIR *d = opendir(dir.c_str())) {
				while (struct dirent *e = readdir(d)) {
					if (!strcasecmp(e->d_name, part.c_str())) {
						candidate = (out.empty() || out == "/" ? out : out + "/") + e->d_name;
						break;
					}
				}
				closedir(d);
			}
		}
		out = candidate;
	}
	return out.empty() ? "." : out;
}

namespace {

DWORD last_error;

inline int fd_of(HANDLE h) { return (int)(intptr_t)h - 1; }
inline HANDLE handle_of(int fd) { return (HANDLE)(intptr_t)(fd + 1); }

/* FILETIME: 100 ns steps since 1601 */
const unsigned long long EPOCH_DIFF = 116444736000000000ULL;
FILETIME to_filetime(time_t t)
{
	unsigned long long v = (unsigned long long)t * 10000000ULL + EPOCH_DIFF;
	FILETIME f;
	f.dwLowDateTime = (DWORD)v;
	f.dwHighDateTime = (DWORD)(v >> 32);
	return f;
}
time_t from_filetime(const FILETIME *f)
{
	unsigned long long v = ((unsigned long long)f->dwHighDateTime << 32) | f->dwLowDateTime;
	return (time_t)((v - EPOCH_DIFF) / 10000000ULL);
}

/* directory search for FindFirstFile and _dos_findfirst */
struct Search {
	DIR *dir;
	std::string folder, pattern;
};

bool next_match(Search *s, std::string &name, struct stat &st)
{
	while (struct dirent *e = readdir(s->dir)) {
		if (fnmatch(s->pattern.c_str(), e->d_name, FNM_CASEFOLD) != 0) continue;
		std::string full = s->folder == "." ? e->d_name : s->folder + "/" + e->d_name;
		if (stat(full.c_str(), &st) != 0) continue;
		name = e->d_name;
		return true;
	}
	return false;
}

Search *start_search(const char *spec)
{
	std::string s(spec);
	for (char &c : s)
		if (c == '\\') c = '/';
	size_t slash = s.rfind('/');
	std::string folder = slash == std::string::npos ? "." : plat_path(s.substr(0, slash).c_str());
	std::string pattern = slash == std::string::npos ? s : s.substr(slash + 1);
	if (pattern.size() >= 2 && pattern[1] == ':') pattern.erase(0, 2);
	if (pattern == "*.*") pattern = "*";
	DIR *d = opendir(folder.c_str());
	if (!d) return nullptr;
	return new Search{d, folder, pattern};
}

void fill_find_data(LPWIN32_FIND_DATA fd, const std::string &name, const struct stat &st)
{
	memset(fd, 0, sizeof(*fd));
	fd->dwFileAttributes = S_ISDIR(st.st_mode) ? FILE_ATTRIBUTE_DIRECTORY : FILE_ATTRIBUTE_NORMAL;
	fd->ftCreationTime = fd->ftLastAccessTime = fd->ftLastWriteTime = to_filetime(st.st_mtime);
	fd->nFileSizeLow = (DWORD)st.st_size;
	snprintf(fd->cFileName, sizeof(fd->cFileName), "%s", name.c_str());
}

void fill_find_t(struct find_t *f, const std::string &name, const struct stat &st)
{
	f->attrib = S_ISDIR(st.st_mode) ? _A_SUBDIR : _A_NORMAL;
	f->size = (unsigned long)st.st_size;
	struct tm t;
	localtime_r(&st.st_mtime, &t);
	f->wr_time = (unsigned short)((t.tm_hour << 11) | (t.tm_min << 5) | (t.tm_sec / 2));
	f->wr_date = (unsigned short)(((t.tm_year - 80) << 9) | ((t.tm_mon + 1) << 5) | t.tm_mday);
	snprintf(f->name, sizeof(f->name), "%s", name.c_str());
	for (char *p = f->name; *p; p++) *p = (char)toupper((unsigned char)*p);   // DOS names are upper case
}

} // namespace

/* ---- Win32 files -------------------------------------------------------------------------------------- */
HANDLE CreateFile(LPCSTR name, DWORD access, DWORD, LPSECURITY_ATTRIBUTES, DWORD creation, DWORD, HANDLE)
{
	std::string path = plat_path(name);
	int flags = (access & GENERIC_WRITE) ? ((access & GENERIC_READ) ? O_RDWR : O_WRONLY) : O_RDONLY;
	switch (creation) {
	case CREATE_ALWAYS: flags |= O_CREAT | O_TRUNC; break;
	case OPEN_ALWAYS: flags |= O_CREAT; break;
	case 1 /* CREATE_NEW */: flags |= O_CREAT | O_EXCL; break;
	case 5 /* TRUNCATE_EXISTING */: flags |= O_TRUNC; break;
	default: break;   // OPEN_EXISTING
	}
	int fd = open(path.c_str(), flags, 0644);
	if (fd < 0) {
		last_error = errno == ENOENT ? 2 /* ERROR_FILE_NOT_FOUND */ : 5 /* ERROR_ACCESS_DENIED */;
		return INVALID_HANDLE_VALUE;
	}
	return handle_of(fd);
}

BOOL ReadFile(HANDLE h, LPVOID buffer, DWORD size, LPDWORD done, LPOVERLAPPED)
{
	ssize_t n = read(fd_of(h), buffer, size);
	if (done) *done = n > 0 ? (DWORD)n : 0;
	return n >= 0;
}

BOOL WriteFile(HANDLE h, LPCVOID buffer, DWORD size, LPDWORD done, LPOVERLAPPED)
{
	ssize_t n = write(fd_of(h), buffer, size);
	if (done) *done = n > 0 ? (DWORD)n : 0;
	return n >= 0;
}

DWORD SetFilePointer(HANDLE h, LONG distance, PLONG, DWORD method)
{
	int whence = method == FILE_END ? SEEK_END : method == FILE_CURRENT ? SEEK_CUR : SEEK_SET;
	off_t pos = lseek(fd_of(h), distance, whence);
	return pos < 0 ? 0xFFFFFFFF : (DWORD)pos;
}

DWORD GetFileSize(HANDLE h, LPDWORD high)
{
	struct stat st;
	if (high) *high = 0;
	return fstat(fd_of(h), &st) == 0 ? (DWORD)st.st_size : 0xFFFFFFFF;
}

BOOL CloseHandle(HANDLE h)
{
	if (h == INVALID_HANDLE_VALUE || h == NULL || fd_of(h) < 0) return FALSE;
	return close(fd_of(h)) == 0;
}

BOOL DeleteFile(LPCSTR name) { return unlink(plat_path(name).c_str()) == 0; }

BOOL GetFileInformationByHandle(HANDLE h, LPBY_HANDLE_FILE_INFORMATION info)
{
	struct stat st;
	if (fstat(fd_of(h), &st) != 0) return FALSE;
	memset(info, 0, sizeof(*info));
	info->dwFileAttributes = FILE_ATTRIBUTE_NORMAL;
	info->ftCreationTime = info->ftLastAccessTime = info->ftLastWriteTime = to_filetime(st.st_mtime);
	info->nFileSizeLow = (DWORD)st.st_size;
	info->nNumberOfLinks = 1;
	return TRUE;
}

BOOL SetFileTime(HANDLE, const FILETIME *, const FILETIME *, const FILETIME *) { return TRUE; }

BOOL FileTimeToDosDateTime(const FILETIME *ft, WORD *date, WORD *time_out)
{
	time_t t = from_filetime(ft);
	struct tm tm;
	gmtime_r(&t, &tm);
	*date = (WORD)(((tm.tm_year - 80) << 9) | ((tm.tm_mon + 1) << 5) | tm.tm_mday);
	*time_out = (WORD)((tm.tm_hour << 11) | (tm.tm_min << 5) | (tm.tm_sec / 2));
	return TRUE;
}

BOOL DosDateTimeToFileTime(WORD date, WORD time_in, LPFILETIME ft)
{
	struct tm tm = {};
	tm.tm_year = (date >> 9) + 80;
	tm.tm_mon = ((date >> 5) & 15) - 1;
	tm.tm_mday = date & 31;
	tm.tm_hour = time_in >> 11;
	tm.tm_min = (time_in >> 5) & 63;
	tm.tm_sec = (time_in & 31) * 2;
	*ft = to_filetime(timegm(&tm));
	return TRUE;
}

HANDLE FindFirstFile(LPCSTR spec, LPWIN32_FIND_DATA fd)
{
	Search *s = start_search(spec);
	if (!s) return INVALID_HANDLE_VALUE;
	std::string name;
	struct stat st;
	if (!next_match(s, name, st)) {
		closedir(s->dir);
		delete s;
		return INVALID_HANDLE_VALUE;
	}
	fill_find_data(fd, name, st);
	return (HANDLE)s;
}

BOOL FindNextFile(HANDLE h, LPWIN32_FIND_DATA fd)
{
	Search *s = (Search *)h;
	std::string name;
	struct stat st;
	if (!next_match(s, name, st)) return FALSE;
	fill_find_data(fd, name, st);
	return TRUE;
}

BOOL FindClose(HANDLE h)
{
	if (h == INVALID_HANDLE_VALUE || !h) return FALSE;
	Search *s = (Search *)h;
	closedir(s->dir);
	delete s;
	return TRUE;
}

/* Drives: everything is on C:, the data folder. There is no CD drive; the game data includes the CD files. */
UINT GetDriveType(LPCSTR root)
{
	char d = root ? (char)toupper((unsigned char)root[0]) : 'C';
	return d == 'C' ? DRIVE_FIXED : 1 /* DRIVE_NO_ROOT_DIR */;
}

BOOL GetVolumeInformation(LPCSTR, LPSTR name, DWORD name_size, LPDWORD serial, LPDWORD max_len, LPDWORD flags, LPSTR fs, DWORD fs_size)
{
	if (name && name_size) snprintf(name, name_size, "RA");
	if (serial) *serial = 0x1996;
	if (max_len) *max_len = 255;
	if (flags) *flags = 0;
	if (fs && fs_size) snprintf(fs, fs_size, "FAT");
	return TRUE;
}

/* ---- DOS calls (Watcom C library) --------------------------------------------------------------------- */
unsigned _dos_findfirst(const char *spec, unsigned, struct find_t *f)
{
	static Search *current;   // the game runs one DOS search at a time
	if (current) {
		closedir(current->dir);
		delete current;
		current = nullptr;
	}
	Search *s = start_search(spec);
	if (!s) return 2;
	std::string name;
	struct stat st;
	if (!next_match(s, name, st)) {
		closedir(s->dir);
		delete s;
		return 18;   // no more files
	}
	current = s;
	memcpy(f->reserved, &current, sizeof(current));
	fill_find_t(f, name, st);
	return 0;
}

unsigned _dos_findnext(struct find_t *f)
{
	Search *s;
	memcpy(&s, f->reserved, sizeof(s));
	std::string name;
	struct stat st;
	if (!s || !next_match(s, name, st)) return 18;
	fill_find_t(f, name, st);
	return 0;
}

unsigned _dos_getdiskfree(unsigned, struct diskfree_t *d)
{
	d->total_clusters = 65535;
	d->avail_clusters = 32768;   // 512 MB free: enough for saved games
	d->sectors_per_cluster = 32;
	d->bytes_per_sector = 512;
	return 0;
}

void _dos_getdrive(unsigned *drive) { *drive = 3; }   // C:
void _dos_setdrive(unsigned, unsigned *count) { if (count) *count = 26; }

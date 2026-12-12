#ifndef __DLFCN_H
#define __DLFCN_H
#pragma lib "/$M/lib/ape/libap.a"

/*
 * Plan 9 has no shared libraries: dlopen always fails, dlsym finds
 * nothing and dladdr knows no names (port/dlfcn.c).
 */
#define RTLD_LAZY	1
#define RTLD_NOW	2
#define RTLD_GLOBAL	0x100
#define RTLD_LOCAL	0
#define RTLD_DEFAULT	((void *)0)
#define RTLD_NEXT	((void *)-1)

typedef struct {
	const char	*dli_fname;
	void		*dli_fbase;
	const char	*dli_sname;
	void		*dli_saddr;
} Dl_info;

#ifdef __cplusplus
extern "C" {
#endif

extern void *dlopen(const char *, int);
extern void *dlsym(void *, const char *);
extern int dlclose(void *);
extern char *dlerror(void);
extern int dladdr(const void *, Dl_info *);

#ifdef __cplusplus
}
#endif

#endif

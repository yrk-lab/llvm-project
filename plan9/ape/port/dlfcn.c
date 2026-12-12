#include <dlfcn.h>

static char *err;

void *
dlopen(const char *file, int mode)
{
	err = "dynamic loading is not supported on Plan 9";
	return 0;
}

void *
dlsym(void *handle, const char *name)
{
	err = "symbol not found";
	return 0;
}

int
dlclose(void *handle)
{
	return 0;
}

char *
dlerror(void)
{
	char *e;

	e = err;
	err = 0;
	return e;
}

int
dladdr(const void *addr, Dl_info *info)
{
	return 0;
}

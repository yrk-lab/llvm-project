/*
 * APE's getenv, and PATH made from rc's $path when nobody has set it, so
 * that programs find others, and themselves, when run from rc.
 */
#include <stdlib.h>
#include <string.h>

extern char **environ;

static char*
lookup(const char *name)
{
	size_t n;
	char **p;

	n = strlen(name);
	for(p = environ; *p != NULL; p++)
		if(strncmp(*p, name, n) == 0 && (*p)[n] == '=')
			return *p + n + 1;
	return NULL;
}

char*
getenv(const char *name)
{
	static char *path;
	char *s, *p;

	s = lookup(name);
	if(s != NULL || strcmp(name, "PATH") != 0)
		return s;
	s = lookup("path");
	if(s == NULL || (s = strdup(s)) == NULL)
		return NULL;
	/* _envsetup has turned the zero bytes between the words into 1 */
	for(p = s; *p != '\0'; p++)
		if(*p == '\1')
			*p = ':';
	if(path != NULL && strcmp(path, s) == 0){
		free(s);
		return path;
	}
	/* the old one may still be in use */
	path = s;
	return path;
}

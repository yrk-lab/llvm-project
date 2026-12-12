/*
 * execl, execle and execlp; replace APE's plan9/execl*.c, which
 * pass &arg0 as the argument vector: that needs the arguments on
 * the stack, in order, as 6c puts them, not in registers.
 */
#include <unistd.h>
#include <string.h>
#include <stdarg.h>
#include <stdlib.h>
#include <errno.h>
#include <sys/limits.h>

extern char **environ;

/* argv from arg0 and the variable arguments up to a null pointer */
static char**
mkargv(const char *arg0, va_list arg, char ***envp)
{
	va_list a;
	int n;
	char **v;

	va_copy(a, arg);
	for(n = 1; arg0 != 0 && va_arg(a, char*) != 0; n++)
		;
	va_end(a);
	v = malloc((n + 1) * sizeof(char*));
	if(v == 0)
		return 0;
	v[0] = (char*)arg0;
	for(n = 1; arg0 != 0 && (v[n] = va_arg(arg, char*)) != 0; n++)
		;
	v[n] = 0;
	if(envp != 0)
		*envp = va_arg(arg, char**);
	return v;
}

int
execl(const char *name, const char *arg0, ...)
{
	va_list arg;
	char **v;
	int r;

	va_start(arg, arg0);
	v = mkargv(arg0, arg, 0);
	va_end(arg);
	if(v == 0)
		return -1;
	r = execve(name, v, environ);
	free(v);
	return r;
}

int
execle(const char *name, const char *arg0, ...)
{
	va_list arg;
	char **v, **env;
	int r;

	va_start(arg, arg0);
	v = mkargv(arg0, arg, &env);
	va_end(arg);
	if(v == 0)
		return -1;
	r = execve(name, v, env);
	free(v);
	return r;
}

/*
 * BUG (as in APE): instead of looking at PATH, just try
 * prepending /bin/ if name fails...
 */
int
execlp(const char *name, const char *arg0, ...)
{
	va_list arg;
	char **v, buf[PATH_MAX];
	int n;

	va_start(arg, arg0);
	v = mkargv(arg0, arg, 0);
	va_end(arg);
	if(v == 0)
		return -1;
	if((n = execve(name, v, environ)) < 0 &&
	   strchr("/.", name[0]) == 0 && strlen(name) < sizeof(buf)-5){
		strcpy(buf, "/bin/");
		strcpy(buf+5, name);
		n = execve(buf, v, environ);
	}
	free(v);
	return n;
}

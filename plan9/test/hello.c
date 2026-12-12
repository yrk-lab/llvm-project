/* The first test: APE's stdio, argv, getenv, exit status. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int
main(int argc, char **argv)
{
	int i;
	char *s;

	printf("hello from clang, %d args:", argc);
	for(i = 0; i < argc; i++)
		printf(" %s", argv[i]);
	printf("\n");
	s = getenv("objtype");
	printf("objtype=%s sizeof(long)=%d sizeof(void*)=%d sizeof(size_t)=%d\n",
		s ? s : "(nil)", (int)sizeof(long), (int)sizeof(void*), (int)sizeof(size_t));
	printf("%g %.3f %lld\n", 1.5e10, 3.14159, 1234567890123LL);
	return strcmp(argv[0], "") == 0;
}

/* a C program linked by c++l: no constructors, main returns nothing */
#include <u.h>
#include <libc.h>

void
main(int argc, char **argv)
{
	print("%d %s\n", argc, argv[1]);
	exits("plain");
}

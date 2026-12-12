/*
 * Emulated thread-local storage (-femulated-tls, the plan9
 * target's default): clang calls __emutls_get_address for each
 * access to a thread_local variable.
 *
 * This version gives every variable one instance for the whole
 * program, which is right for programs with one process, as LLVM
 * built without threads.  Processes that share memory (rfork
 * RFMEM, libthread's procs) share these variables too; a
 * per-process version would keep the table in privalloc(2) space.
 */
#include <stdlib.h>
#include <string.h>

struct __emutls_control {
	size_t size;
	size_t align;
	void *address;		/* compiler-rt keeps an index here */
	void *value;		/* initial value, or 0 for zeros */
};

void*
__emutls_get_address(struct __emutls_control *c)
{
	char *p;
	size_t a;

	if(c->address != 0)
		return c->address;
	a = c->align < sizeof(void*) ? sizeof(void*) : c->align;
	p = malloc(c->size + a);
	if(p == 0)
		abort();
	p = (char*)(((unsigned long long)p + a-1) & ~(unsigned long long)(a-1));
	if(c->value != 0)
		memcpy(p, c->value, c->size);
	else
		memset(p, 0, c->size);
	c->address = p;
	return p;
}

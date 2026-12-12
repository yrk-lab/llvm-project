/*
 * APE's getpid includes "/sys/include/tos.h" by its absolute path,
 * which a cross build cannot find; this is the part of Tos it reads.
 */
#include <sys/types.h>
#include <unistd.h>

typedef struct Tos Tos;
struct Tos {
	struct {
		void	*pp;
		void	*next;
		void	*last;
		void	*first;
		unsigned long	pid;
		unsigned long	what;
	} prof;
	unsigned long long	cyclefreq;
	long long	kcycles;
	long long	pcycles;
	unsigned long	pid;
	unsigned long	clock;
};

extern Tos *_tos;

pid_t
getpid(void)
{
	return _tos->pid;
}

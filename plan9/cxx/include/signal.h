/* ISO C signal.h: Plan 9 has notes; only the names exist here */
#ifndef __CXX_SIGNAL_H
#define __CXX_SIGNAL_H

#define SIGHUP	1
#define SIGQUIT	3
#define SIGPIPE	13
#define SIGALRM	14
#define SIGCHLD	17
#define SIGABRT	6
#define SIGBUS	7
#define SIGFPE	8
#define SIGILL	4
#define SIGINT	2
#define SIGSEGV	11
#define SIGTERM	15
#define SIG_DFL	((void(*)(int))0)
#define SIG_IGN	((void(*)(int))1)
#define SIG_ERR	((void(*)(int))-1)

#ifdef __cplusplus
extern "C" {
#endif
typedef int	sig_atomic_t;
void	(*signal(int, void(*)(int)))(int);
int	raise(int);

/* POSIX, as glibc lays it out on x86-64; a mask blocks nothing here
   (rt/signal.c: sigaction sets the handler, as signal does) */
typedef struct {
	unsigned long long	__val[16];
} sigset_t;
struct sigaction {
	void	(*sa_handler)(int);
	sigset_t	sa_mask;
	int	sa_flags;
	void	(*sa_restorer)(void);
};
#define SA_RESTART	0x10000000
#define SIG_BLOCK	0
#define SIG_UNBLOCK	1
#define SIG_SETMASK	2
int	sigemptyset(sigset_t*);
int	sigfillset(sigset_t*);
int	sigaddset(sigset_t*, int);
int	sigdelset(sigset_t*, int);
int	sigprocmask(int, const sigset_t*, sigset_t*);
int	sigaction(int, const struct sigaction*, struct sigaction*);
#ifdef __cplusplus
}
#endif

#endif

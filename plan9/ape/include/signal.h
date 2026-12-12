#ifndef __SIGNAL_H
#define __SIGNAL_H
#pragma lib "/$M/lib/ape/libap.a"

typedef int sig_atomic_t;

/*
 * We don't give arg types for signal handlers, in spite of ANSI requirement
 * that it be 'int' (the signal number), because some programs need an
 * additional context argument.  So the real type of signal handlers is
 *      void handler(int sig, char *, struct Ureg *)
 * where the char * is the Plan 9 message and Ureg is defined in <ureg.h>
 */
/*
 * In C++ an empty parameter list means none, so there handlers have
 * POSIX's type; they are called the same way.
 */
#ifdef __cplusplus
#define __SIGARGS	int
#else
#define __SIGARGS
#endif
#define SIG_DFL ((void (*)(__SIGARGS))0)
#define SIG_ERR ((void (*)(__SIGARGS))-1)
#define SIG_IGN ((void (*)(__SIGARGS))1)

#define	SIGHUP	1	/* hangup */
#define	SIGINT	2	/* interrupt */
#define	SIGQUIT	3	/* quit */
#define	SIGILL	4	/* illegal instruction (not reset when caught)*/
#define SIGABRT 5	/* used by abort */
#define	SIGFPE	6	/* floating point exception */
#define	SIGKILL	7	/* kill (cannot be caught or ignored) */
#define	SIGSEGV	8	/* segmentation violation */
#define	SIGPIPE	9	/* write on a pipe with no one to read it */
#define	SIGALRM	10	/* alarm clock */
#define	SIGTERM	11	/* software termination signal from kill */
#define	SIGUSR1	12	/* user defined signal 1 */
#define	SIGUSR2	13	/* user defined signal 2 */
#define	SIGBUS	14	/* bus error */

/* The following symbols must be defined, but the signals needn't be supported */
#define SIGCHLD	15	/* child process terminated or stopped */
#define SIGCONT 16	/* continue if stopped */
#define SIGSTOP 17	/* stop */
#define SIGTSTP	18	/* interactive stop */
#define SIGTTIN	19	/* read from ctl tty by member of background */
#define SIGTTOU	20	/* write to ctl tty by member of background */
#define SIGVTALRM 21 /* virtual alarm clock */
#define SIGPROF 22  /* profiling alarm clock */
/* named for POSIX programs; no note maps to them */
#define SIGTRAP	23
#define SIGSYS	24
#define SIGXCPU	25
#define SIGXFSZ	26

#ifdef _BSD_EXTENSION
#define NSIG 27
#endif

#ifdef __cplusplus
extern "C" {
#endif

extern void (*signal(int, void (*)(__SIGARGS)))(__SIGARGS);
extern int raise(int);

#ifdef __cplusplus
}
#endif

#ifdef _POSIX_SOURCE

typedef long sigset_t;

typedef struct {
	int	si_signo;
	int	si_code;
	int	si_errno;
	int	si_pid;
	int	si_uid;
	void	*si_addr;
	int	si_status;
} siginfo_t;

struct sigaction {
	union {
		void	(*sa_handler)(__SIGARGS);
		void	(*sa_sigaction)(int, siginfo_t *, void *);
	};
	sigset_t	sa_mask;
	int		sa_flags;
};
/* values for sa_flags; SA_SIGINFO and SA_RESETHAND are honoured */
#define SA_NOCLDSTOP	1
#define SA_SIGINFO	2
#define SA_RESETHAND	4
#define SA_NODEFER	8
#define SA_ONSTACK	16
#define SA_RESTART	32

/* first argument to sigprocmask */
#define SIG_BLOCK	1
#define SIG_UNBLOCK	2
#define SIG_SETMASK	3

#ifdef __cplusplus
extern "C" {
#endif

#ifdef __TYPES_H
extern int kill(pid_t, int);
#endif
extern int sigemptyset(sigset_t *);
extern int sigfillset(sigset_t *);
extern int sigaddset(sigset_t *, int);
extern int sigdelset(sigset_t *, int);
extern int sigismember(const sigset_t *, int);
extern int sigaction(int, const struct sigaction *, struct sigaction *);
extern int sigprocmask(int, const sigset_t *, sigset_t *);
extern int sigpending(sigset_t *);
extern int sigsuspend(const sigset_t *);

#ifdef __cplusplus
}
#endif

#endif /* _POSIX_SOURCE */

#endif /* __SIGNAL_H */

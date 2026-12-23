/*
 * POSIX threads, as far as libc++ uses them (rt/thread.c): a thread
 * is a Plan 9 process sharing memory (rt/proc.c).  The layouts are
 * rt/thread.c's; __lk holds a libc Lock.
 */
#ifndef __CXX_PTHREAD_H
#define __CXX_PTHREAD_H
#include <time.h>
#include <sched.h>

#define PTHREAD_MUTEX_NORMAL	0
#define PTHREAD_MUTEX_RECURSIVE	1
#define PTHREAD_MUTEX_DEFAULT	0
#define PTHREAD_MUTEX_INITIALIZER	{{0}}
#define PTHREAD_COND_INITIALIZER	{{0}}
#define PTHREAD_ONCE_INIT	{{0}}

#ifdef __cplusplus
extern "C" {
#endif
typedef struct __cxx_thread	*pthread_t;
typedef unsigned int	pthread_key_t;
typedef struct {
	int	__unused;
} pthread_attr_t;
typedef struct {
	int	__unused;
} pthread_condattr_t;
typedef struct {
	int	__kind;
} pthread_mutexattr_t;
typedef struct {
	long	__lk[4];
	long	__sem;		/* the waiters' */
	int	__locked;
	int	__waiters;
	int	__depth;	/* recursive: times taken */
	int	__kind;
	void	*__owner;
} pthread_mutex_t;
typedef struct {
	long	__lk[4];
	void	*__head;	/* the threads waiting, first to wake first */
	void	*__tail;
} pthread_cond_t;
typedef struct {
	long	__lk[4];
	int	__done;
} pthread_once_t;

int	pthread_create(pthread_t*, const pthread_attr_t*, void *(*)(void*), void*);
int	pthread_join(pthread_t, void**);
int	pthread_detach(pthread_t);
pthread_t	pthread_self(void);
int	pthread_equal(pthread_t, pthread_t);
int	pthread_key_create(pthread_key_t*, void (*)(void*));
int	pthread_key_delete(pthread_key_t);
void*	pthread_getspecific(pthread_key_t);
int	pthread_setspecific(pthread_key_t, const void*);
int	pthread_once(pthread_once_t*, void (*)(void));
int	pthread_mutexattr_init(pthread_mutexattr_t*);
int	pthread_mutexattr_destroy(pthread_mutexattr_t*);
int	pthread_mutexattr_settype(pthread_mutexattr_t*, int);
int	pthread_mutex_init(pthread_mutex_t*, const pthread_mutexattr_t*);
int	pthread_mutex_destroy(pthread_mutex_t*);
int	pthread_mutex_lock(pthread_mutex_t*);
int	pthread_mutex_trylock(pthread_mutex_t*);
int	pthread_mutex_unlock(pthread_mutex_t*);
int	pthread_cond_init(pthread_cond_t*, const pthread_condattr_t*);
int	pthread_cond_destroy(pthread_cond_t*);
int	pthread_cond_signal(pthread_cond_t*);
int	pthread_cond_broadcast(pthread_cond_t*);
int	pthread_cond_wait(pthread_cond_t*, pthread_mutex_t*);
int	pthread_cond_timedwait(pthread_cond_t*, pthread_mutex_t*, const struct timespec*);
#ifdef __cplusplus
}
#endif

#endif

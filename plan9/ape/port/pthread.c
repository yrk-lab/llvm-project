/*
 * Single-threaded pthreads for APE (see include/pthread.h).  With one
 * thread a mutex is a counter: locking a held non-recursive mutex
 * would block forever, so it aborts instead; waiting on a condition
 * variable would block forever too.
 */
#include <pthread.h>
#include <errno.h>
#include <stdlib.h>
#include <unistd.h>

int
pthread_create(pthread_t *t, const pthread_attr_t *a, void *(*f)(void *), void *arg)
{
	return EAGAIN;
}

int
pthread_join(pthread_t t, void **r)
{
	return ESRCH;
}

int
pthread_detach(pthread_t t)
{
	return ESRCH;
}

pthread_t
pthread_self(void)
{
	return 1;
}

int
pthread_equal(pthread_t a, pthread_t b)
{
	return a == b;
}

void
pthread_exit(void *r)
{
	exit(0);
}

int
pthread_attr_init(pthread_attr_t *a)
{
	a->kind = 0;
	return 0;
}

int
pthread_attr_destroy(pthread_attr_t *a)
{
	return 0;
}

int
pthread_attr_setdetachstate(pthread_attr_t *a, int s)
{
	return 0;
}

int
pthread_attr_setstacksize(pthread_attr_t *a, size_t n)
{
	return 0;
}

int
pthread_attr_getstacksize(const pthread_attr_t *a, size_t *n)
{
	*n = 256*1024;
	return 0;
}

int
pthread_mutex_init(pthread_mutex_t *m, const pthread_mutexattr_t *a)
{
	m->kind = a ? a->kind : PTHREAD_MUTEX_NORMAL;
	m->count = 0;
	m->owner = 0;
	return 0;
}

int
pthread_mutex_destroy(pthread_mutex_t *m)
{
	return 0;
}

int
pthread_mutex_trylock(pthread_mutex_t *m)
{
	if(m->count > 0 && m->kind != PTHREAD_MUTEX_RECURSIVE)
		return EBUSY;
	m->count++;
	m->owner = 1;
	return 0;
}

int
pthread_mutex_lock(pthread_mutex_t *m)
{
	if(m->count > 0 && m->kind != PTHREAD_MUTEX_RECURSIVE){
		if(m->kind == PTHREAD_MUTEX_ERRORCHECK)
			return EDEADLK;
		abort();	/* would wait forever */
	}
	m->count++;
	m->owner = 1;
	return 0;
}

int
pthread_mutex_unlock(pthread_mutex_t *m)
{
	if(m->count <= 0)
		return EPERM;
	if(--m->count == 0)
		m->owner = 0;
	return 0;
}

int
pthread_mutexattr_init(pthread_mutexattr_t *a)
{
	a->kind = PTHREAD_MUTEX_NORMAL;
	return 0;
}

int
pthread_mutexattr_destroy(pthread_mutexattr_t *a)
{
	return 0;
}

int
pthread_mutexattr_settype(pthread_mutexattr_t *a, int kind)
{
	a->kind = kind;
	return 0;
}

int
pthread_cond_init(pthread_cond_t *c, const pthread_condattr_t *a)
{
	c->waiters = 0;
	return 0;
}

int
pthread_cond_destroy(pthread_cond_t *c)
{
	return 0;
}

int
pthread_cond_wait(pthread_cond_t *c, pthread_mutex_t *m)
{
	abort();	/* nobody could ever signal */
	return 0;
}

int
pthread_cond_timedwait(pthread_cond_t *c, pthread_mutex_t *m, const struct timespec *t)
{
	struct timespec now;
	long long ms;

	clock_gettime(CLOCK_REALTIME, &now);
	ms = (t->tv_sec - now.tv_sec) * 1000LL + (t->tv_nsec - now.tv_nsec) / 1000000;
	if(ms > 0){
		now.tv_sec = ms / 1000;
		now.tv_nsec = (ms % 1000) * 1000000;
		nanosleep(&now, 0);
	}
	return ETIMEDOUT;
}

int
pthread_cond_signal(pthread_cond_t *c)
{
	return 0;
}

int
pthread_cond_broadcast(pthread_cond_t *c)
{
	return 0;
}

int
pthread_rwlock_init(pthread_rwlock_t *l, const pthread_rwlockattr_t *a)
{
	l->rd = l->wr = 0;
	return 0;
}

int
pthread_rwlock_destroy(pthread_rwlock_t *l)
{
	return 0;
}

int
pthread_rwlock_tryrdlock(pthread_rwlock_t *l)
{
	if(l->wr)
		return EBUSY;
	l->rd++;
	return 0;
}

int
pthread_rwlock_rdlock(pthread_rwlock_t *l)
{
	if(l->wr)
		abort();
	l->rd++;
	return 0;
}

int
pthread_rwlock_trywrlock(pthread_rwlock_t *l)
{
	if(l->wr || l->rd)
		return EBUSY;
	l->wr = 1;
	return 0;
}

int
pthread_rwlock_wrlock(pthread_rwlock_t *l)
{
	if(l->wr || l->rd)
		abort();
	l->wr = 1;
	return 0;
}

int
pthread_rwlock_unlock(pthread_rwlock_t *l)
{
	if(l->wr)
		l->wr = 0;
	else if(l->rd)
		l->rd--;
	return 0;
}

int
pthread_once(pthread_once_t *o, void (*f)(void))
{
	if(*o == 0){
		*o = 1;
		f();
	}
	return 0;
}

static struct {
	int used;
	void *value;
	void (*dtor)(void*);
} keys[PTHREAD_KEYS_MAX];

int
pthread_key_create(pthread_key_t *k, void (*dtor)(void *))
{
	int i;

	for(i = 0; i < PTHREAD_KEYS_MAX; i++)
		if(!keys[i].used){
			keys[i].used = 1;
			keys[i].value = 0;
			keys[i].dtor = dtor;
			*k = i;
			return 0;
		}
	return EAGAIN;
}

int
pthread_key_delete(pthread_key_t k)
{
	if(k >= PTHREAD_KEYS_MAX || !keys[k].used)
		return EINVAL;
	keys[k].used = 0;
	return 0;
}

void*
pthread_getspecific(pthread_key_t k)
{
	if(k >= PTHREAD_KEYS_MAX)
		return 0;
	return keys[k].value;
}

int
pthread_setspecific(pthread_key_t k, const void *v)
{
	if(k >= PTHREAD_KEYS_MAX || !keys[k].used)
		return EINVAL;
	keys[k].value = (void*)v;
	return 0;
}

int
sched_yield(void)
{
	return 0;
}

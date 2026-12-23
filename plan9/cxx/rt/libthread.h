/*
 * What a program of libthread's does its own way.  c++l points _cxxlt at
 * libthread.c's table in such a program; in others it is nil.
 */
typedef struct Libthread Libthread;
struct Libthread
{
	void	*(*eh)(void);		/* unwind.c's state of this thread */
	void	*(*self)(void);		/* thread.c's, nil if it isn't a std::thread */
	int	(*start)(void*, void (*)(void*), void*);
	void	(*killkin)(void);	/* the other processes */
	void	(*exitall)(char*);
};

extern Libthread	*_cxxlt;

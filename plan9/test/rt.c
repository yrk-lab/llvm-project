/*
 * The run-time boundary with the kernel, through APE: setjmp,
 * signals (notes), fork and exec, files, malloc, time.
 * Prints "ok name" per check and "FAIL name" otherwise; exits
 * with status "fail" if anything failed.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <setjmp.h>
#include <signal.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <time.h>
#include <sys/wait.h>
#include <sys/stat.h>

static int failed;
static jmp_buf jb;
static sigjmp_buf sjb;
static volatile int nsig;

static void
check(char *name, int ok)
{
	printf("%s %s\n", ok ? "ok" : "FAIL", name);
	if(!ok)
		failed++;
}

static void
deep(int n)
{
	volatile char buf[64];

	buf[0] = n;
	if(n == 0)
		longjmp(jb, 42);
	deep(n-1);
	buf[1] = buf[0];
}

static void
onalarm(int sig)
{
	nsig++;
}

static void
onusr1(int sig)
{
	siglongjmp(sjb, 7);
}

int
main(int argc, char **argv)
{
	volatile int r, kept;
	int fd, st, i;
	pid_t pid;
	char buf[128], *p, *q;
	struct stat sb;
	double d;

	if(argc > 1 && strcmp(argv[1], "child") == 0){
		printf("child says hello\n");
		exit(3);
	}

	kept = 5;
	r = setjmp(jb);
	if(r == 0)
		deep(10);
	check("setjmp/longjmp", r == 42 && kept == 5);

	signal(SIGALRM, onalarm);
	alarm(1);
	sleep(2);
	check("signal from a note (alarm)", nsig == 1);

	signal(SIGUSR1, onusr1);
	r = sigsetjmp(sjb, 1);
	if(r == 0){
		kill(getpid(), SIGUSR1);
		sleep(5);
	}
	check("siglongjmp out of a handler", r == 7);

	fd = open("/tmp/rt.test", O_RDWR|O_CREAT|O_TRUNC, 0644);
	check("open", fd >= 0);
	check("write", write(fd, "0123456789", 10) == 10);
	check("lseek", lseek(fd, 3, SEEK_SET) == 3);
	memset(buf, 0, sizeof buf);
	check("read", read(fd, buf, 4) == 4 && strcmp(buf, "3456") == 0);
	close(fd);
	check("stat", stat("/tmp/rt.test", &sb) == 0 && sb.st_size == 10);
	check("unlink", unlink("/tmp/rt.test") == 0);
	check("errno", open("/tmp/rt.nonexistent", O_RDONLY) < 0 && errno == ENOENT);

	fflush(stdout);
	pid = fork();
	if(pid == 0){
		execl(argv[0], argv[0], "child", (char*)0);
		_exit(1);
	}
	check("fork", pid > 0);
	check("wait", waitpid(pid, &st, 0) == pid);
	check("exit status through exec", WIFEXITED(st) && WEXITSTATUS(st) == 3);

	p = 0;
	for(i = 0; i < 1000; i++){
		q = malloc(1000 + i);
		memset(q, i, 1000 + i);
		*(char**)q = p;
		p = q;
	}
	while(p){
		q = *(char**)p;
		free(p);
		p = q;
	}
	q = malloc(64<<20);
	check("malloc 64 MB", q != 0);
	if(q){
		memset(q, 1, 64<<20);
		free(q);
	}

	check("time", time(0) > 1700000000);
	sprintf(buf, "%.6f %e %d", 1.0/3, 6.02e23, -17);
	check("printf floats", strcmp(buf, "0.333333 6.020000e+23 -17") == 0);
	d = strtod("2.5e-3", &p);
	check("strtod", d == 2.5e-3 && *p == 0);

	if(failed){
		printf("%d failed\n", failed);
		exit(1);
	}
	printf("all ok\n");
	return 0;
}

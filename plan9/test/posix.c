/*
 * What APE's port/ adds for compilers: wide characters (UTF-8),
 * sigaction with SA_SIGINFO, realpath, resource limits, password
 * entries, entropy.  Prints "ok name" per check and "FAIL name"
 * otherwise; exits with status "fail" if anything failed.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <unistd.h>
#include <errno.h>
#include <wchar.h>
#include <wctype.h>
#include <inttypes.h>
#include <pwd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/resource.h>
#include <sys/random.h>

static int failed;
static volatile int infosig;

static void
check(char *name, int ok)
{
	printf("%s %s\n", ok ? "ok" : "FAIL", name);
	if(!ok)
		failed++;
}

static void
onusr1(int sig, siginfo_t *si, void *ctx)
{
	infosig = si->si_signo;
}

int
main(void)
{
	/* "aé€😀": 1, 2, 3 and 4 bytes */
	static const char utf[] = "a\xc3\xa9\xe2\x82\xac\xf0\x9f\x98\x80";
	wchar_t w[16], *end;
	const char *src;
	char buf[64];
	mbstate_t st;
	size_t n;
	struct sigaction sa;
	struct rlimit rl;
	struct passwd pw, *pp;
	unsigned char rnd[32];
	char *rp;
	int i, nz;

	src = utf;
	memset(&st, 0, sizeof st);
	n = mbsrtowcs(w, &src, 16, &st);
	check("mbsrtowcs", n == 4 && src == NULL && w[0] == 'a' && w[1] == 0xE9
		&& w[2] == 0x20AC && w[3] == 0x1F600 && w[4] == 0);
	memset(&st, 0, sizeof st);
	n = mbrtowc(w, utf+3, 1, &st);
	check("mbrtowc partial", n == (size_t)-2);
	n = mbrtowc(w, utf+4, 2, &st);
	check("mbrtowc resume", n == 2 && w[0] == 0x20AC && mbsinit(&st));
	memset(&st, 0, sizeof st);
	check("mbrtowc overlong", mbrtowc(w, "\xc0\x80", 2, &st) == (size_t)-1 && errno == EILSEQ);
	memset(&st, 0, sizeof st);
	check("mbrtowc surrogate", mbrtowc(w, "\xed\xa0\x80", 3, &st) == (size_t)-1);
	w[0] = 'a'; w[1] = 0xE9; w[2] = 0x20AC; w[3] = 0x1F600; w[4] = 0;
	n = wcstombs(buf, w, sizeof buf);
	check("wcstombs", n == 10 && strcmp(buf, utf) == 0);
	check("wcslen", wcslen(w) == 4);
	check("wcscmp", wcscmp(L"abc", L"abd") < 0 && wcscmp(L"\x20AC", L"a") > 0);
	check("wcschr", wcschr(w, 0x20AC) == w+2);
	check("wcsstr", wcsstr(L"hello world", L"wor") != NULL);
	check("wcstol", wcstol(L"  -1234x", &end, 10) == -1234 && *end == 'x');
	check("wcstod", wcstod(L"2.5e3", NULL) == 2500.0);
	swprintf(w, 16, L"%d-%s", 42, "ab");
	check("swprintf", wcscmp(w, L"42-ab") == 0);
	check("swprintf overflow", swprintf(w, 3, L"%d", 12345) < 0);
	check("iswalpha", iswalpha(L'a') && iswalpha(0xE9) && iswalpha(0x416) && !iswalpha(L'1'));
	check("iswspace", iswspace(L' ') && iswspace(0x3000) && !iswspace(L'x'));
	check("towupper", towupper(L'a') == L'A' && towupper(0xE9) == 0xC9 && towupper(0x436) == 0x416);
	check("towlower", towlower(0x3A3) == 0x3C3 && towlower(0x401) == 0x451);
	check("wcwidth", wcwidth(L'a') == 1 && wcwidth(0x4E00) == 2 && wcwidth(0x301) == 0);
	check("iswctype", iswctype(L'7', wctype("digit")) && !iswctype(L'x', wctype("upper")));

	snprintf(buf, sizeof buf, "%" PRId64 " %" PRIxPTR, (int64_t)-5, (uintptr_t)255);
	check("inttypes", strcmp(buf, "-5 ff") == 0);

	memset(&sa, 0, sizeof sa);
	sa.sa_sigaction = onusr1;
	sa.sa_flags = SA_SIGINFO | SA_RESETHAND;
	check("sigaction", sigaction(SIGUSR1, &sa, NULL) == 0);
	raise(SIGUSR1);
	check("SA_SIGINFO", infosig == SIGUSR1);
	sigaction(SIGUSR1, NULL, &sa);
	check("SA_RESETHAND", sa.sa_handler == SIG_DFL);

	rp = realpath("/bin/../bin/./rc", NULL);
	check("realpath", rp != NULL && strcmp(rp, "/bin/rc") == 0);
	free(rp);
	check("realpath missing", realpath("/nonexistent/x", buf) == NULL && errno == ENOENT);
	chdir("/tmp");
	rp = realpath(".", NULL);
	check("realpath cwd", rp != NULL && strcmp(rp, "/tmp") == 0);
	free(rp);

	check("getrlimit", getrlimit(RLIMIT_STACK, &rl) == 0 && rl.rlim_cur == RLIM_INFINITY);
	/* as getpwnam: /adm/users may not list the user */
	pp = getpwnam("adm");
	if(pp != NULL)
		check("getpwnam_r", getpwnam_r("adm", &pw, buf, sizeof buf, &pp) == 0
			&& pp == &pw && strcmp(pw.pw_name, "adm") == 0);
	else
		check("getpwnam_r", getpwnam_r("adm", &pw, buf, sizeof buf, &pp) == 0 && pp == NULL);
	check("getpwnam_r missing", getpwnam_r("no such user", &pw, buf, sizeof buf, &pp) == 0
		&& pp == NULL);

	memset(rnd, 0, sizeof rnd);
	check("getentropy", getentropy(rnd, sizeof rnd) == 0);
	for(i = nz = 0; i < sizeof rnd; i++)
		nz += rnd[i] != 0;
	check("entropy bytes", nz > 16);
	check("sysconf pagesize", sysconf(_SC_PAGESIZE) == 4096);
	check("sysconf nproc", sysconf(_SC_NPROCESSORS_ONLN) >= 1);
	check("strsignal", strsignal(SIGINT) != NULL);
	check("usleep", usleep(1000) == 0);

	if(failed){
		printf("%d failed\n", failed);
		exit(1);
	}
	printf("all ok\n");
	return 0;
}

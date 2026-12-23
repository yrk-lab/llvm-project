/* shared by mix.cc (clang) and mixc.c (6c): the C++ and C sides */
typedef struct Part Part;
struct Part
{
	short	id;
	uint	on : 3;
	uint	kind : 5;
	double	weight;
	struct {
		char	tag;
	} in;
	char	*name;
};

#ifdef __cplusplus
extern "C" {
#endif
Part	mkpart(int, char*, double);
double	total(Part*, int);
void	eachpart(Part*, int, void (*)(Part, void*), void*);
int	partsize(void);
int	cxxadd(int, int);
int	callcxx(int);
#ifdef __cplusplus
}
#endif

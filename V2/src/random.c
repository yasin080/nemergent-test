#include <limits.h>
#include <sys/random.h>
#include <time.h>
#include <unistd.h>
#include "random.h"

_Static_assert(INT_MIN == -2147483647 - 1 && INT_MAX == 2147483647,
	"bits_to_int needs a 32-bit int");

void	random_seed(t_random *random, uint64_t seed)
{
	random->state = seed;
}

uint64_t	random_next(t_random *random)
{
	uint64_t	z;

	random->state += UINT64_C(0x9E3779B97F4A7C15);
	z = random->state;
	z = (z ^ (z >> 30)) * UINT64_C(0xBF58476D1CE4E5B9);
	z = (z ^ (z >> 27)) * UINT64_C(0x94D049BB133111EB);
	return(z ^ (z >> 31));
}

//0 -> INT_MIN, 2^31 -> 0, 2^32 - 1 -> INT_MAX: every int has the same chance
//and it doesn't depend on RAND_MAX
int	bits_to_int(uint32_t bits)
{
	return((int)((int64_t)bits + INT_MIN));
}

//0 is not positive or negative, so it is drawn again
int	random_number(t_random *random)
{
	int	nbr;

	do
		nbr = bits_to_int((uint32_t)(random_next(random) >> 32));
	while(nbr == 0);
	return(nbr);
}

//from the operating system, so two runs in the same second are different
uint64_t	entropy_seed(void)
{
	uint64_t		seed;
	struct timespec	now;

	if(getentropy(&seed, sizeof(seed)) == 0)
		return(seed);
	clock_gettime(CLOCK_REALTIME, &now);
	return(((uint64_t)now.tv_sec * UINT64_C(1000000000) + (uint64_t)now.tv_nsec)
		^ ((uint64_t)getpid() << 32));
}

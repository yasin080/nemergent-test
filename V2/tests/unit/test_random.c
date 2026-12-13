#include <limits.h>
#include <stdint.h>
#include "check.h"
#include "random.h"

static void	test_reference_numbers(void)
{
	//published SplitMix64 output for the seed 1234567
	static const uint64_t	expected[] = {
		UINT64_C(6457827717110365317), UINT64_C(3203168211198807973),
		UINT64_C(9817491932198370423), UINT64_C(4593380528125082431),
		UINT64_C(16408922859458223821)};
	t_random				random;

	random_seed(&random, 1234567);
	for(size_t i = 0; i < sizeof(expected) / sizeof(*expected); i++)
		CHECK(random_next(&random) == expected[i]);
}

static void	test_bits_to_int(void)
{
	CHECK(bits_to_int(0) == INT_MIN);
	CHECK(bits_to_int(UINT32_MAX) == INT_MAX);
	CHECK(bits_to_int(UINT32_C(0x80000000)) == 0);
	CHECK(bits_to_int(UINT32_C(0x7FFFFFFF)) == -1);
	CHECK(bits_to_int(UINT32_C(0x80000001)) == 1);
}

static void	test_zero_is_drawn_again(void)
{
	//SplitMix64 can be inverted, so this seed was computed to make the first
	//number 0x80000000xxxxxxxx, which is 0. The second one is 817527737
	t_random	random;

	random_seed(&random, UINT64_C(0x2FEDF1EFCE1D5545));
	CHECK(bits_to_int((uint32_t)(random_next(&random) >> 32)) == 0);
	random_seed(&random, UINT64_C(0x2FEDF1EFCE1D5545));
	CHECK(random_number(&random) == 817527737);
}

static void	test_same_seed_same_numbers(void)
{
	t_random	a;
	t_random	b;
	t_random	c;
	int			same = 1;
	int			same_other_seed = 1;

	random_seed(&a, 42);
	random_seed(&b, 42);
	random_seed(&c, 43);
	for(int i = 0; i < 1000; i++)
	{
		int	nbr = random_number(&a);

		same &= nbr == random_number(&b);
		same_other_seed &= nbr == random_number(&c);
	}
	CHECK(same);
	CHECK(!same_other_seed);
}

static void	test_distribution(void)
{
	t_random	random;
	long		negatives = 0;
	int			zeros = 0;
	int			min = INT_MAX;
	int			max = INT_MIN;

	random_seed(&random, 2024);
	for(int i = 0; i < 1000000; i++)
	{
		int	nbr = random_number(&random);

		zeros += nbr == 0;
		negatives += nbr < 0;
		min = nbr < min ? nbr : min;
		max = nbr > max ? nbr : max;
	}
	CHECK(zeros == 0);
	//about half negative (the standard deviation is 500)
	CHECK(negatives > 495000 && negatives < 505000);
	//close to both ends of the range
	CHECK(min < INT_MIN + 100000);
	CHECK(max > INT_MAX - 100000);
}

static void	test_entropy_seed(void)
{
	//two equal seeds in a row would happen with probability 2^-64
	CHECK(entropy_seed() != entropy_seed());
}

void	test_random(void)
{
	test_reference_numbers();
	test_bits_to_int();
	test_zero_is_drawn_again();
	test_same_seed_same_numbers();
	test_distribution();
	test_entropy_seed();
}

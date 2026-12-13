#pragma once

#include <stdint.h>

//SplitMix64 generator (Steele, Lea and Flood, 2014). Each thread has its own,
//so getting a random number needs no lock (rand() has a hidden one)
typedef struct s_random
{
	uint64_t	state;
}				t_random;

void		random_seed(t_random *random, uint64_t seed);
uint64_t	random_next(t_random *random);
int			random_number(t_random *random);
int			bits_to_int(uint32_t bits);
uint64_t	entropy_seed(void);

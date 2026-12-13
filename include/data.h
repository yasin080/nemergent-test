#pragma once

#define USAGE "Correct use is: ./number_lists [threads] [numbers_per_thread]"

typedef struct	s_data
{
	long	threads_nbr;
	long	numbers_per_thread;
}				t_data;

void	error_exit(const char *error);
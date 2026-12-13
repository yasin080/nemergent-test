#pragma once

#include <pthread.h>
#include <stddef.h>
#include "list.h"
#include "random.h"

#define USAGE "Usage: ./number_lists <threads> <numbers_per_thread>\n" \
	"  threads             number of threads, from 1 to 2147483647\n" \
	"  numbers_per_thread  random numbers made by each thread, from 1 to 2147483647\n" \
	"  threads * numbers_per_thread can't be bigger than 2147483647\n"

typedef struct s_data	t_data;

typedef struct s_thread
{
	pthread_t	thread_id;
	t_random	random;
	t_data		*data;
}				t_thread;

typedef struct s_data
{
	size_t		threads_nbr;
	size_t		numbers_per_thread;
	t_num_list	negatives;
	t_num_list	positives;
	t_thread	*threads;
}				t_data;

int		data_init(t_data *data);
void	clean(t_data *data);
void	print_error(const char *what, int code);

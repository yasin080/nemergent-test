#pragma once

#include "list.h"
#include <pthread.h>

#define USAGE "Correct use is: ./number_lists [threads] [numbers_per_thread]"

typedef struct	s_data	t_data;

typedef struct 	s_thread
{
	pthread_t	thread_id;
	t_data		*data;
}				t_thread;

typedef struct	s_data
{
	long		threads_nbr;
	long		numbers_per_thread;
	t_num_list	negatives;
	t_num_list	positives;
	t_thread	*threads;
}				t_data;

void	clean(t_data *data);
void	error_exit(const char *error);

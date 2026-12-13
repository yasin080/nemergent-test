#pragma once
#include <pthread.h>

typedef pthread_mutex_t		t_mtx;

typedef struct s_num_list
{
	int		*numbers;
	long	size;
	t_mtx	mutex;
}				t_num_list;

void	list_add(t_num_list *list, int nbr);
void	sort_list(t_num_list *list);
void	print_list(t_num_list *list);

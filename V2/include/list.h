#pragma once

#include <pthread.h>
#include <stddef.h>
#include <stdio.h>

typedef pthread_mutex_t	t_mtx;

//numbers are saved one after the other. Each list has room for all the numbers
//because we dont know how many will be negative; on Linux the memory that is
//never written is not really used
typedef struct s_num_list
{
	int		*numbers;
	size_t	size;
	size_t	capacity;
	t_mtx	mutex;
}				t_num_list;

int		list_init(t_num_list *list, size_t capacity);
void	list_destroy(t_num_list *list);
void	list_add(t_num_list *list, const int *numbers, size_t count);
int		sort_list(t_num_list *list);
int		print_list(FILE *out, const t_num_list *list);

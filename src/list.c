#include <stdio.h>
#include <stdlib.h>
#include "list.h"

void	list_add(t_num_list *list, int nbr)
{
	pthread_mutex_lock(&list->mutex);
	list->numbers[list->size] = nbr;
	list->size++;
	pthread_mutex_unlock(&list->mutex);
}

static int	compare(const void *a, const void *b)
{
	return(*(int *)a - *(int *)b);
}

void	sort_list(t_num_list *list)
{
	if(list->size > 1)
		qsort(list->numbers, list->size, sizeof(int), compare);
}

void	print_list(t_num_list *list)
{
	for(long i = 0; i < list->size; i++)
		printf("[%ld] %d\n", i, list->numbers[i]);
}
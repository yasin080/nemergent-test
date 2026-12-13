#include <stdio.h>
#include "list.h"

void	list_add(t_num_list *list, int nbr)
{
	list->numbers[list->size] = nbr;
	list->size++;
}

void	print_list(t_num_list *list)
{
	for(long i = 0; i < list->size; i++)
		printf("[%ld] %d\n", i, list->numbers[i]);
}

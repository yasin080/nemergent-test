#pragma once

typedef struct s_num_list
{
	int		*numbers;
	long	size;
}				t_num_list;

void	list_add(t_num_list *list, int nbr);
void	print_list(t_num_list *list);

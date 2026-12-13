#include <stdlib.h>
#include "parsing.h"

void	parse_input(t_data *data, char **av)
{
	data->threads_nbr = atoi(av[1]);
	data->numbers_per_thread = atoi(av[2]);
	if(data->threads_nbr <= 0 || data->numbers_per_thread <= 0)
		error_exit("Values must be bigger than 0.\n" USAGE);
}

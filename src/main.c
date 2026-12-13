#include <stdio.h>
#include "parsing.h"

int	main(int ac, char **av)
{
	t_data	data;

	if(ac != 3)
		error_exit("Wrong input, the program needs 2 arguments.\n" USAGE);
	parse_input(&data, av);
	printf("threads: %ld, numbers per thread: %ld\n", data.threads_nbr, data.numbers_per_thread);
	return 0;
}
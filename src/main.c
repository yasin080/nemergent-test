#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "parsing.h"

int	main(int ac, char **av)
{
	t_data	data;
	long	total;
	int		nbr;

	if(ac != 3)
		error_exit("Wrong input, the program needs 2 arguments.\n" USAGE);
	parse_input(&data, av);

	total = data.threads_nbr * data.numbers_per_thread;
	data.negatives.size = 0;
	data.positives.size = 0;
	data.negatives.numbers = malloc(sizeof(int) * total);
	data.positives.numbers = malloc(sizeof(int) * total);

	srand(time(NULL));
	for(long i = 0; i < total; i++)
	{
		nbr = rand();
		//rand() never gives negatives, so half of them are made negative -1 is needed to reach INT_MIN
		if(rand() % 2 == 0)
			nbr = -nbr - 1;
		if(nbr < 0)
			list_add(&data.negatives, nbr);
		else
			list_add(&data.positives, nbr);
	}
	printf("Negative numbers:\n");
	print_list(&data.negatives);
	printf("Positive numbers:\n");
	print_list(&data.positives);
	free(data.negatives.numbers);
	free(data.positives.numbers);
	return 0;
}
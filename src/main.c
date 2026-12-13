#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "parsing.h"
#include "threads.h"

int	main(int ac, char **av)
{
	t_data	data;
	long	total;

	if(ac != 3)
		error_exit("Wrong input, the program needs 2 arguments.\n" USAGE);
	parse_input(&data, av);

	total = data.threads_nbr * data.numbers_per_thread;
	data.negatives.size = 0;
	data.positives.size = 0;
	data.negatives.numbers = malloc(sizeof(int) * total);
	data.positives.numbers = malloc(sizeof(int) * total);
	pthread_mutex_init(&data.negatives.mutex, NULL);
	pthread_mutex_init(&data.positives.mutex, NULL);

	srand(time(NULL));
	start_threads(&data);
	sort_list(&data.negatives);
	sort_list(&data.positives);
	printf("Negative numbers:\n");
	print_list(&data.negatives);
	printf("Positive numbers:\n");
	print_list(&data.positives);
	pthread_mutex_destroy(&data.negatives.mutex);
	pthread_mutex_destroy(&data.positives.mutex);
	free(data.negatives.numbers);
	free(data.positives.numbers);
	free(data.threads);
	return 0;
}
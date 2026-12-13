#include <stdio.h>
#include <stdlib.h>
#include "data.h"

void	error_exit(const char *error)
{
	fprintf(stderr, "Error: %s\n", error);
	exit(EXIT_FAILURE);
}

void	clean(t_data *data)
{
	pthread_mutex_destroy(&data->negatives.mutex);
	pthread_mutex_destroy(&data->positives.mutex);
	free(data->negatives.numbers);
	free(data->positives.numbers);
	free(data->threads);
}

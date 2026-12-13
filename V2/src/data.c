#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "data.h"

//each list gets room for all the numbers. Returns 0 or an error code
int	data_init(t_data *data)
{
	size_t	total = data->threads_nbr * data->numbers_per_thread;
	int		error;

	data->threads = NULL;
	error = list_init(&data->negatives, total);
	if(error != 0)
		return(error);
	error = list_init(&data->positives, total);
	if(error != 0)
		list_destroy(&data->negatives);
	return(error);
}

void	clean(t_data *data)
{
	list_destroy(&data->negatives);
	list_destroy(&data->positives);
	free(data->threads);
	data->threads = NULL;
}

void	print_error(const char *what, int code)
{
	fprintf(stderr, "Error: %s: %s\n", what, strerror(code));
}

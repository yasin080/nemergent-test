#include <stdlib.h>
#include "threads.h"

static int	random_number(void)
{
	int	nbr;

	nbr = rand();
	//rand() never gives negatives, so half of them are made negative -1 is needed to reach INT_MIN
	if(rand() % 2 == 0)
		nbr = -nbr - 1;
	return(nbr);
}

static void	*routine(void *arg)
{
	t_thread	*thread = (t_thread *)arg;
	int			nbr;

	for(long i = 0; i < thread->data->numbers_per_thread; i++)
	{
		nbr = random_number();
		if(nbr < 0)
			list_add(&thread->data->negatives, nbr);
		else
			list_add(&thread->data->positives, nbr);
	}
	return(NULL);
}

void	start_threads(t_data *data)
{
	data->threads = malloc(sizeof(t_thread) * data->threads_nbr);
	for(int i = 0; i < data->threads_nbr; i++)
	{
		data->threads[i].data = data;
		pthread_create(&data->threads[i].thread_id, NULL, routine, &data->threads[i]);
	}
	for(int i = 0; i < data->threads_nbr; i++)
		pthread_join(data->threads[i].thread_id, NULL);
}

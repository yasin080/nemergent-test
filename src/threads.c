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
		//0 is not positive or negative, I change the number of this round.
		if(nbr == 0)
		{
			i--;
			continue;
		}
		if(nbr < 0)
			list_add(&thread->data->negatives, nbr);
		else
			list_add(&thread->data->positives, nbr);
	}
	return(NULL);
}

void	start_threads(t_data *data)
{
	int	created;

	data->threads = malloc(sizeof(t_thread) * data->threads_nbr);
	if(!data->threads)
	{
		clean(data);
		error_exit("Malloc failed for threads");
	}
	for(created = 0; created < data->threads_nbr; created++)
	{
		data->threads[created].data = data;
		if(pthread_create(&data->threads[created].thread_id, NULL, routine,
				&data->threads[created]) != 0)
			break;
	}
	for(int i = 0; i < created; i++)
		pthread_join(data->threads[i].thread_id, NULL);
	if (created != data->threads_nbr)
	{
		clean(data);
		error_exit("Could not create all the threads");
	}
}

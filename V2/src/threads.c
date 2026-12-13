#include <errno.h>
#include <stdlib.h>
#include "threads.h"

//a thread only needs room for its two arrays, not the default 8 MB stack,
//so more threads fit before the system says no
#define THREAD_STACK_SIZE (256 * 1024)

static void	flush(t_num_list *list, const int *numbers, size_t *count)
{
	list_add(list, numbers, *count);
	*count = 0;
}

//each thread keeps its numbers in two small arrays and adds them to the lists
//BATCH_SIZE at a time, so it takes a mutex once every 4096 numbers, not every number
static void	*routine(void *arg)
{
	t_thread	*thread = (t_thread *)arg;
	t_data		*data = thread->data;
	int			negatives[BATCH_SIZE];
	int			positives[BATCH_SIZE];
	size_t		neg_count = 0;
	size_t		pos_count = 0;
	int			nbr;

	for(size_t i = 0; i < data->numbers_per_thread; i++)
	{
		nbr = random_number(&thread->random);
		if(nbr < 0)
		{
			negatives[neg_count++] = nbr;
			if(neg_count == BATCH_SIZE)
				flush(&data->negatives, negatives, &neg_count);
		}
		else
		{
			positives[pos_count++] = nbr;
			if(pos_count == BATCH_SIZE)
				flush(&data->positives, positives, &pos_count);
		}
	}
	flush(&data->negatives, negatives, &neg_count);
	flush(&data->positives, positives, &pos_count);
	return(NULL);
}

//creates all the threads and waits for all of them.
//Returns 0, or an error code with what failed in *failed
int	start_threads(t_data *data, uint64_t seed, const char **failed)
{
	pthread_attr_t	attr;
	t_random		seeder;
	size_t			created;
	int				error;

	*failed = "preparing the threads";
	data->threads = calloc(data->threads_nbr, sizeof(t_thread));
	if(!data->threads)
		return(ENOMEM);
	error = pthread_attr_init(&attr);
	if(error != 0)
		return(error);
	//if this size is refused the default one is used, which also works
	(void)pthread_attr_setstacksize(&attr, THREAD_STACK_SIZE);

	//each thread gets its own generator, with a seed taken from a first one
	random_seed(&seeder, seed);
	for(created = 0; created < data->threads_nbr; created++)
	{
		data->threads[created].data = data;
		random_seed(&data->threads[created].random, random_next(&seeder));
		error = pthread_create(&data->threads[created].thread_id, &attr, routine,
				&data->threads[created]);
		if(error != 0)
			break;
	}
	pthread_attr_destroy(&attr);
	//join after creating all of them, if not they dont run in parallel.
	//If a thread couldn't be created, the ones already running finish first
	for(size_t i = 0; i < created; i++)
		pthread_join(data->threads[i].thread_id, NULL);
	if(created != data->threads_nbr)
	{
		*failed = "creating the threads";
		return(error);
	}
	return(0);
}

#include "check.h"
#include "threads.h"

//runs start_threads and checks that every number ended in the right list
static int	fills_lists(size_t threads, size_t numbers, uint64_t seed)
{
	t_data		data;
	const char	*failed;
	int			ok;

	data.threads_nbr = threads;
	data.numbers_per_thread = numbers;
	if(data_init(&data) != 0)
		return(0);
	ok = start_threads(&data, seed, &failed) == 0;
	ok = ok && data.negatives.size + data.positives.size == threads * numbers;
	for(size_t i = 0; ok && i < data.negatives.size; i++)
		ok = data.negatives.numbers[i] < 0;
	for(size_t i = 0; ok && i < data.positives.size; i++)
		ok = data.positives.numbers[i] > 0;
	clean(&data);
	return(ok);
}

void	test_threads(void)
{
	CHECK(fills_lists(1, 1, 1));
	CHECK(fills_lists(1, 10, 2));
	//more numbers than one batch, and a total that is not a multiple of it
	CHECK(fills_lists(4, BATCH_SIZE * 3 + 17, 3));
	CHECK(fills_lists(64, 1000, 4));
	CHECK(fills_lists(200, 1, 5));
}

#include <errno.h>
#include <limits.h>
#include <pthread.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "check.h"
#include "list.h"

static int	compare_ints(const void *a, const void *b)
{
	int	x = *(const int *)a;
	int	y = *(const int *)b;

	return((x > y) - (x < y));
}

static void	test_add(void)
{
	t_num_list	list;
	const int	first[] = {3, -7, 12};
	const int	second[] = {0, 5};

	CHECK(list_init(&list, 5) == 0);
	list_add(&list, first, 3);
	list_add(&list, second, 0);
	list_add(&list, second, 2);
	CHECK(list.size == 5);
	CHECK(list.numbers[0] == 3 && list.numbers[1] == -7 && list.numbers[2] == 12);
	CHECK(list.numbers[3] == 0 && list.numbers[4] == 5);
	list_destroy(&list);
}

static void	test_impossible_capacity(void)
{
	t_num_list	list;

	//SIZE_MAX ints can't even be counted in bytes: nothing is allocated
	CHECK(list_init(&list, SIZE_MAX) == ENOMEM);
	CHECK(list.numbers == NULL);
}

static void	test_sort_extremes(void)
{
	//a - b would overflow on these and put them in the wrong order
	const int	numbers[] = {INT_MAX, -1, INT_MIN, 5, 0, INT_MIN, -2147483647, 1, INT_MAX, 5};
	const int	expected[] = {INT_MIN, INT_MIN, -2147483647, -1, 0, 1, 5, 5, INT_MAX, INT_MAX};
	t_num_list	list;

	CHECK(list_init(&list, 10) == 0);
	list_add(&list, numbers, 10);
	CHECK(sort_list(&list) == 0);
	CHECK(memcmp(list.numbers, expected, sizeof(expected)) == 0);
	list_destroy(&list);
}

static void	test_sort_small_lists(void)
{
	t_num_list	list;
	const int	one = -9;

	CHECK(list_init(&list, 2) == 0);
	CHECK(sort_list(&list) == 0 && list.size == 0);
	list_add(&list, &one, 1);
	CHECK(sort_list(&list) == 0 && list.numbers[0] == -9);
	list_destroy(&list);
}

//the radix sort must give exactly the same order as qsort
static void	test_sort_same_as_qsort(void)
{
	enum { COUNT = 100000 };
	static int	expected[COUNT];
	t_num_list	list;
	uint64_t	state = UINT64_C(88172645463325252);

	CHECK(list_init(&list, COUNT) == 0);
	for(int i = 0; i < COUNT; i++)
	{
		int	nbr;

		//xorshift64: any 32 bits, with duplicates and both ends of the range
		state ^= state << 13;
		state ^= state >> 7;
		state ^= state << 17;
		nbr = (int)(int32_t)(uint32_t)(state >> 32);
		if(i % 1000 == 0)
			nbr = i % 2000 == 0 ? INT_MIN : INT_MAX;
		expected[i] = nbr;
		list_add(&list, &nbr, 1);
	}
	qsort(expected, COUNT, sizeof(int), compare_ints);
	CHECK(sort_list(&list) == 0);
	CHECK(memcmp(list.numbers, expected, sizeof(expected)) == 0);
	list_destroy(&list);
}

enum { THREADS = 8, PER_THREAD = 20000, GROUP = 128 };

typedef struct s_adder
{
	pthread_t	thread_id;
	t_num_list	*list;
	int			first;
}				t_adder;

//adds first .. first + PER_THREAD - 1, GROUP numbers at a time
static void	*add_range(void *arg)
{
	t_adder	*adder = (t_adder *)arg;
	int		group[GROUP];
	int		next = adder->first;

	for(int done = 0; done < PER_THREAD; done += GROUP)
	{
		int	count = PER_THREAD - done < GROUP ? PER_THREAD - done : GROUP;

		for(int i = 0; i < count; i++)
			group[i] = next++;
		list_add(adder->list, group, (size_t)count);
	}
	return(NULL);
}

static void	test_threads_lose_nothing(void)
{
	t_adder		adders[THREADS];
	t_num_list	list;
	int			all_there = 1;

	CHECK(list_init(&list, THREADS * PER_THREAD) == 0);
	for(int i = 0; i < THREADS; i++)
	{
		adders[i].list = &list;
		adders[i].first = i * PER_THREAD;
		CHECK(pthread_create(&adders[i].thread_id, NULL, add_range, &adders[i]) == 0);
	}
	for(int i = 0; i < THREADS; i++)
		pthread_join(adders[i].thread_id, NULL);
	CHECK(list.size == THREADS * PER_THREAD);
	//after sorting, every number 0 .. THREADS * PER_THREAD - 1 is there once
	CHECK(sort_list(&list) == 0);
	for(size_t i = 0; i < list.size; i++)
		all_there &= list.numbers[i] == (int)i;
	CHECK(all_there);
	list_destroy(&list);
}

//prints the list to a temporary file and compares it with expected
static int	prints_exactly(const t_num_list *list, const char *expected)
{
	char	buffer[256] = {0};
	FILE	*file = tmpfile();
	size_t	len;
	int		ok;

	if(!file)
		return(0);
	ok = print_list(file, list) == 0;
	rewind(file);
	len = fread(buffer, 1, sizeof(buffer) - 1, file);
	fclose(file);
	return(ok && len == strlen(expected) && memcmp(buffer, expected, len) == 0);
}

static void	test_print_format(void)
{
	const int	numbers[] = {INT_MIN, -3, 1, 2, 3, 4, 5, 6, 7, 8, 9, INT_MAX};
	t_num_list	list;

	CHECK(list_init(&list, 12) == 0);
	CHECK(prints_exactly(&list, ""));
	list_add(&list, numbers, 12);
	CHECK(prints_exactly(&list,
		"[0] -2147483648\n[1] -3\n[2] 1\n[3] 2\n[4] 3\n[5] 4\n"
		"[6] 5\n[7] 6\n[8] 7\n[9] 8\n[10] 9\n[11] 2147483647\n"));
	list_destroy(&list);
}

//more lines than one 64 KB block: byte for byte what printf would write
static void	test_print_same_as_printf(void)
{
	enum { COUNT = 50000 };
	t_num_list	list;
	FILE		*ours = tmpfile();
	FILE		*reference = tmpfile();
	int			same = ours != NULL && reference != NULL;

	CHECK(list_init(&list, COUNT) == 0);
	for(int i = 0; i < COUNT; i++)
	{
		int	nbr = (i % 2 == 0 ? -1 : 1) * (i * 42949 + 7);

		list_add(&list, &nbr, 1);
	}
	if(same)
	{
		CHECK(print_list(ours, &list) == 0);
		for(int i = 0; i < COUNT; i++)
			fprintf(reference, "[%d] %d\n", i, list.numbers[i]);
		rewind(ours);
		rewind(reference);
		for(int a = 0, b = 0; same && (a != EOF || b != EOF);)
		{
			a = fgetc(ours);
			b = fgetc(reference);
			same = a == b;
		}
	}
	CHECK(same);
	if(ours)
		fclose(ours);
	if(reference)
		fclose(reference);
	list_destroy(&list);
}

void	test_list(void)
{
	test_add();
	test_impossible_capacity();
	test_sort_extremes();
	test_sort_small_lists();
	test_sort_same_as_qsort();
	test_threads_lose_nothing();
	test_print_format();
	test_print_same_as_printf();
}

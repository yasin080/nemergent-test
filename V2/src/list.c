#include <assert.h>
#include <errno.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "list.h"

#define BLOCK_SIZE (64 * 1024)
#define LINE_SIZE 48

//returns 0 or an error code; if it fails there is nothing to destroy
int	list_init(t_num_list *list, size_t capacity)
{
	int	error;

	list->numbers = NULL;
	list->size = 0;
	list->capacity = capacity;
	if(capacity > SIZE_MAX / sizeof(int))
		return(ENOMEM);
	if(capacity > 0)
	{
		list->numbers = malloc(sizeof(int) * capacity);
		if(!list->numbers)
			return(ENOMEM);
	}
	error = pthread_mutex_init(&list->mutex, NULL);
	if(error != 0)
	{
		free(list->numbers);
		list->numbers = NULL;
	}
	return(error);
}

void	list_destroy(t_num_list *list)
{
	pthread_mutex_destroy(&list->mutex);
	free(list->numbers);
	list->numbers = NULL;
	list->size = 0;
	list->capacity = 0;
}

//adds a group of numbers. The mutex is only held to reserve the positions:
//the copy is done after unlocking, because those positions are only ours
void	list_add(t_num_list *list, const int *numbers, size_t count)
{
	size_t	start;

	if(count == 0)
		return;
	pthread_mutex_lock(&list->mutex);
	start = list->size;
	assert(count <= list->capacity - start);
	list->size += count;
	pthread_mutex_unlock(&list->mutex);
	memcpy(list->numbers + start, numbers, sizeof(int) * count);
}

//flipping the sign bit makes the unsigned order the same as the int order
static uint32_t	sort_key(int nbr)
{
	return((uint32_t)nbr ^ UINT32_C(0x80000000));
}

//radix sort, one byte per pass: 4 passes over the list instead of the
//n * log(n) comparisons of qsort. Returns ENOMEM if there is no memory for the copy
int	sort_list(t_num_list *list)
{
	int	*copy;
	int	*from;
	int	*to;
	int	*swap;

	if(list->size < 2)
		return(0);
	copy = malloc(sizeof(int) * list->size);
	if(!copy)
		return(ENOMEM);
	from = list->numbers;
	to = copy;
	for(unsigned shift = 0; shift < 32; shift += 8)
	{
		size_t	start[256] = {0};
		size_t	offset = 0;

		//count each byte value and turn the counts into start positions
		for(size_t i = 0; i < list->size; i++)
			start[(sort_key(from[i]) >> shift) & 0xFF]++;
		for(size_t byte = 0; byte < 256; byte++)
		{
			size_t	count = start[byte];

			start[byte] = offset;
			offset += count;
		}
		//move every number to its place, keeping the order of the last pass
		for(size_t i = 0; i < list->size; i++)
			to[start[(sort_key(from[i]) >> shift) & 0xFF]++] = from[i];
		swap = from;
		from = to;
		to = swap;
	}
	//4 passes: after the last swap the sorted numbers are back in list->numbers
	free(copy);
	return(0);
}

static char	*put_number(char *end, unsigned long long nbr)
{
	do
	{
		*--end = (char)('0' + nbr % 10);
		nbr /= 10;
	}
	while(nbr != 0);
	return(end);
}

//writes "[i] nbr\n" backwards, ending at line_end, and returns where it starts
static char	*format_line(char *line_end, size_t i, int nbr)
{
	char	*start = line_end;

	*--start = '\n';
	//through long long, so -INT_MIN doesn't overflow
	if(nbr < 0)
	{
		start = put_number(start, (unsigned long long)-(long long)nbr);
		*--start = '-';
	}
	else
		start = put_number(start, (unsigned long long)nbr);
	*--start = ' ';
	*--start = ']';
	start = put_number(start, i);
	*--start = '[';
	return(start);
}

//same lines as printf("[%zu] %d\n"), but joined in blocks of 64 KB, so there
//is one write per block instead of one per line. Returns -1 if writing fails
int	print_list(FILE *out, const t_num_list *list)
{
	char	block[BLOCK_SIZE];
	char	line[LINE_SIZE];
	size_t	used = 0;

	for(size_t i = 0; i < list->size; i++)
	{
		char	*start = format_line(line + LINE_SIZE, i, list->numbers[i]);
		size_t	len = (size_t)(line + LINE_SIZE - start);

		if(used + len > sizeof(block))
		{
			if(fwrite(block, 1, used, out) != used)
				return(-1);
			used = 0;
		}
		memcpy(block + used, start, len);
		used += len;
	}
	if(used > 0 && fwrite(block, 1, used, out) != used)
		return(-1);
	return(0);
}

#include <stdlib.h>
#include <limits.h>
#include "parsing.h"

static long	parse_number(char *str)
{
	char	*end;
	long	nbr;

	nbr = strtol(str, &end, 10);
	//end stops at the first char that is not a digit, so "10abc" is rejected
	if(end == str || *end != '\0')
		error_exit("The input is not a number.\n" USAGE);
	if(nbr <= 0)
		error_exit("Values must be bigger than 0.\n" USAGE);
	if(nbr > INT_MAX)
		error_exit("The value is too big, INT_MAX is the limit.\n" USAGE);
	return(nbr);
}

void	parse_input(t_data *data, char **av)
{
	data->threads_nbr = parse_number(av[1]);
	data->numbers_per_thread = parse_number(av[2]);
	if(data->threads_nbr * data->numbers_per_thread > INT_MAX)
		error_exit("Too many numbers, threads * numbers_per_thread can't be bigger than INT_MAX.\n" USAGE);
}

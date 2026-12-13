#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "parsing.h"

//only digits are accepted: strtoull alone would also take spaces, a sign
//(even "-1") and text after the number
static int	parse_number(const char *str, const char *name, size_t *nbr,
		char *error, size_t error_size)
{
	unsigned long long	value;

	if(str[0] == '\0' || strspn(str, "0123456789") != strlen(str))
	{
		snprintf(error, error_size, "%s is not a number: '%s'", name, str);
		return(-1);
	}
	errno = 0;
	value = strtoull(str, NULL, 10);
	if(errno == ERANGE || value == 0 || value > (unsigned long long)INT_MAX)
	{
		snprintf(error, error_size, "%s must be between 1 and %d: '%s'",
			name, INT_MAX, str);
		return(-1);
	}
	*nbr = (size_t)value;
	return(0);
}

//returns 0, or -1 with the reason written in error
int	parse_input(t_data *data, int ac, char **av, char *error, size_t error_size)
{
	if(ac != 3)
	{
		snprintf(error, error_size, "the program needs 2 arguments");
		return(-1);
	}
	if(parse_number(av[1], "threads", &data->threads_nbr, error, error_size) != 0
		|| parse_number(av[2], "numbers_per_thread", &data->numbers_per_thread,
			error, error_size) != 0)
		return(-1);
	//same as threads * numbers > INT_MAX, but without overflowing
	if(data->numbers_per_thread > (size_t)INT_MAX / data->threads_nbr)
	{
		snprintf(error, error_size,
			"threads * numbers_per_thread can't be bigger than %d", INT_MAX);
		return(-1);
	}
	return(0);
}

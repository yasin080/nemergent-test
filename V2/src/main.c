#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include "parsing.h"
#include "threads.h"

//returns 0, or an error code if stdout can't be written (for example a full disk)
static int	print_lists(t_data *data)
{
	if(printf("Negative numbers:\n") < 0
		|| print_list(stdout, &data->negatives) != 0
		|| printf("Positive numbers:\n") < 0
		|| print_list(stdout, &data->positives) != 0
		|| fflush(stdout) != 0)
		return(errno != 0 ? errno : EIO);
	return(0);
}

int	main(int ac, char **av)
{
	t_data		data;
	char		error[256];
	const char	*failed;
	int			code;

	if(parse_input(&data, ac, av, error, sizeof(error)) != 0)
	{
		fprintf(stderr, "Error: %s\n%s", error, USAGE);
		return(EXIT_FAILURE);
	}
	code = data_init(&data);
	if(code != 0)
	{
		print_error("creating the lists", code);
		return(EXIT_FAILURE);
	}

	code = start_threads(&data, entropy_seed(), &failed);
	if(code == 0)
	{
		failed = "sorting the lists";
		code = sort_list(&data.negatives);
		if(code == 0)
			code = sort_list(&data.positives);
	}
	if(code == 0)
	{
		failed = "writing the lists";
		code = print_lists(&data);
	}
	if(code != 0)
		print_error(failed, code);
	//one place frees everything, whatever happened before
	clean(&data);
	return(code == 0 ? EXIT_SUCCESS : EXIT_FAILURE);
}

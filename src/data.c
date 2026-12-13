#include <stdio.h>
#include <stdlib.h>
#include "data.h"

void	error_exit(const char *error)
{
	fprintf(stderr, "Error: %s\n", error);
	exit(EXIT_FAILURE);
}

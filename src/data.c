#include <stdio.h>
#include <stdlib.h>
#include "data.h"

void	error_exit(const char *error)
{
	printf("Error: %s\n", error);
	exit(EXIT_FAILURE);
}

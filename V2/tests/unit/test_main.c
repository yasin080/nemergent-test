#include <stdio.h>
#include <stdlib.h>
#include "check.h"

unsigned	g_checks;
unsigned	g_failed;

int	main(void)
{
	test_parsing();
	test_random();
	test_list();
	test_threads();
	printf("unit tests: %u checks, %u failed\n", g_checks, g_failed);
	return(g_failed == 0 ? EXIT_SUCCESS : EXIT_FAILURE);
}

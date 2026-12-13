#pragma once

#include <stdio.h>

//minimal test helper: counts the checks and prints every one that fails
extern unsigned	g_checks;
extern unsigned	g_failed;

#define CHECK(condition) \
	do { \
		g_checks++; \
		if(!(condition)) \
		{ \
			g_failed++; \
			fprintf(stderr, "%s:%d: check failed: %s\n", __FILE__, __LINE__, #condition); \
		} \
	} while (0)

void	test_parsing(void);
void	test_random(void);
void	test_list(void);
void	test_threads(void);

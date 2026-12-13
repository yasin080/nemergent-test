#include <stdio.h>
#include <string.h>
#include "check.h"
#include "parsing.h"

static char	g_error[256];

//builds a writable argv like the one main gets and parses it
static int	parse(int ac, const char *const words[], t_data *data)
{
	static char	storage[4][32];
	static char	*av[5];

	for(int i = 0; i < ac; i++)
	{
		snprintf(storage[i], sizeof(storage[i]), "%s", words[i]);
		av[i] = storage[i];
	}
	av[ac] = NULL;
	g_error[0] = '\0';
	return(parse_input(data, ac, av, g_error, sizeof(g_error)));
}

static int	parse_two(const char *threads, const char *numbers, t_data *data)
{
	const char *const	words[] = {"number_lists", threads, numbers};

	return(parse(3, words, data));
}

static void	test_valid(void)
{
	t_data	data;

	CHECK(parse_two("4", "10", &data) == 0);
	CHECK(data.threads_nbr == 4 && data.numbers_per_thread == 10);
	CHECK(parse_two("1", "1", &data) == 0);
	CHECK(parse_two("007", "3", &data) == 0 && data.threads_nbr == 7);
	CHECK(parse_two("2147483647", "1", &data) == 0);
	CHECK(parse_two("1", "2147483647", &data) == 0);
	//65535 * 32768 = 2147450880, just below INT_MAX
	CHECK(parse_two("65535", "32768", &data) == 0);
}

static void	test_wrong_count(void)
{
	const char *const	none[] = {"number_lists"};
	const char *const	one[] = {"number_lists", "4"};
	const char *const	three[] = {"number_lists", "4", "5", "6"};
	t_data				data;

	CHECK(parse(1, none, &data) == -1);
	CHECK(strcmp(g_error, "the program needs 2 arguments") == 0);
	CHECK(parse(2, one, &data) == -1);
	CHECK(parse(4, three, &data) == -1);
}

static void	test_not_a_number(void)
{
	static const char *const	inputs[] = {
		"", "abc", "10abc", "4.5", " 4", "4 ", "+4", "-3", "0x10", "1e3"};
	t_data						data;

	for(size_t i = 0; i < sizeof(inputs) / sizeof(*inputs); i++)
	{
		CHECK(parse_two(inputs[i], "5", &data) == -1);
		CHECK(strstr(g_error, "threads is not a number") != NULL);
		CHECK(parse_two("5", inputs[i], &data) == -1);
		CHECK(strstr(g_error, "numbers_per_thread is not a number") != NULL);
	}
	CHECK(parse_two("10abc", "5", &data) == -1);
	CHECK(strcmp(g_error, "threads is not a number: '10abc'") == 0);
}

static void	test_out_of_range(void)
{
	static const char *const	inputs[] = {
		"0", "000", "2147483648", "4294967296", "99999999999999999999999"};
	t_data						data;

	for(size_t i = 0; i < sizeof(inputs) / sizeof(*inputs); i++)
	{
		CHECK(parse_two(inputs[i], "5", &data) == -1);
		CHECK(strstr(g_error, "threads must be between 1 and 2147483647") != NULL);
		CHECK(parse_two("5", inputs[i], &data) == -1);
	}
}

static void	test_total_too_big(void)
{
	t_data	data;

	CHECK(parse_two("2", "1073741824", &data) == -1);
	CHECK(strstr(g_error, "can't be bigger than 2147483647") != NULL);
	//65536 * 32768 = 2^31, one more than INT_MAX
	CHECK(parse_two("65536", "32768", &data) == -1);
	CHECK(parse_two("2147483647", "2147483647", &data) == -1);
}

void	test_parsing(void)
{
	test_valid();
	test_wrong_count();
	test_not_a_number();
	test_out_of_range();
	test_total_too_big();
}

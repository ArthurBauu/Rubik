#define _POSIX_C_SOURCE 200809L

#include "cli.h"

#include <ctype.h>
#include <errno.h>
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static int	parse_positive_size(const char *argument, size_t *value)
{
	const char	*cursor;
	char		*end;
	uintmax_t	parsed;

	if (argument[0] == '\0')
		return (-1);
	cursor = argument;
	while (*cursor != '\0')
	{
		if (!isdigit((unsigned char)*cursor))
			return (-1);
		cursor++;
	}
	errno = 0;
	parsed = strtoumax(argument, &end, 10);
	if (errno != 0 || *end != '\0' || parsed == 0 || parsed > SIZE_MAX)
		return (-1);
	*value = (size_t)parsed;
	return (0);
}

static int	parse_generator_options(int argc, char **argv,
		size_t *length, size_t *count, int *solve, int *timed, int *stats,
		int *fridrich)
{
	int	length_seen;
	int	count_seen;
	int	solve_seen;
	int	generate_seen;
	int	index;

	*length = 25;
	*count = 1;
	length_seen = 0;
	count_seen = 0;
	solve_seen = 0;
	generate_seen = 0;
	*solve = 0;
	*timed = 0;
	*stats = 0;
	*fridrich = 0;
	index = 1;
	while (index < argc)
	{
		if (strcmp(argv[index], "--generate") == 0 && !generate_seen)
		{
			generate_seen = 1;
			index++;
		}
		else if (strcmp(argv[index], "--solve") == 0 && !solve_seen)
		{
			*solve = 1;
			solve_seen = 1;
			index++;
		}
		else if (strcmp(argv[index], "--timed") == 0 && !*timed)
		{
			*timed = 1;
			index++;
		}
		else if (strcmp(argv[index], "--stats") == 0 && !*stats)
		{
			*stats = 1;
			index++;
		}
		else if (strcmp(argv[index], "--fridrich") == 0 && !*fridrich)
		{
			*fridrich = 1;
			index++;
		}
		else if (strcmp(argv[index], "--length") == 0 && !length_seen
			&& index + 1 < argc
			&& parse_positive_size(argv[index + 1], length) == 0)
		{
			length_seen = 1;
			index += 2;
		}
		else if (strcmp(argv[index], "--count") == 0 && !count_seen
			&& index + 1 < argc
			&& parse_positive_size(argv[index + 1], count) == 0)
		{
			count_seen = 1;
			index += 2;
		}
		else
			return (-1);
	}
	return ((*timed || *stats || *fridrich) && !*solve ? -1 : 0);
}

static int	print_labeled_moves(const char *label, size_t number,
		const t_move_list *moves)
{
	if (fprintf(stdout, "%s %zu: ", label, number) < 0)
		return (-1);
	return (print_moves(moves));
}

static int	run_generator(size_t length, size_t count, int solve, int timed,
		int stats, int fridrich)
{
	t_move_list	scramble;
	t_move_list	solution;
	t_cube		cube;
	size_t		index;
	struct timespec	start;
	struct timespec	end;
	double			elapsed;

	index = 0;
	while (index < count)
	{
		if (generate_scramble(length, &scramble) != 0)
		{
			perror("rubik: cannot generate scramble");
			return (EXIT_FAILURE);
		}
		if (solve)
		{
			if (stats && clock_gettime(CLOCK_MONOTONIC, &start) != 0)
			{
				free_move_list(&scramble);
				perror("rubik: cannot start timer");
				return (EXIT_FAILURE);
			}
			cube_init(&cube);
			if (cube_apply_moves(&cube, &scramble) != 0)
			{
				free_move_list(&scramble);
				fprintf(stderr, "rubik: failed to apply generated mix\n");
				return (EXIT_FAILURE);
			}
			if ((fridrich && solve_cube_fridrich(&cube, &solution) != 0)
				|| (!fridrich && timed && solve_cube_timed(&cube, &solution,
					DEFAULT_PHASE_TIME_MS) != 0)
				|| (!fridrich && !timed && solve_cube(&cube, &solution) != 0))
			{
				free_move_list(&scramble);
				perror("rubik: cannot solve generated mix");
				return (EXIT_FAILURE);
			}
			if (stats && clock_gettime(CLOCK_MONOTONIC, &end) != 0)
			{
				free_move_list(&solution);
				free_move_list(&scramble);
				perror("rubik: cannot read timer");
				return (EXIT_FAILURE);
			}
			if ((index != 0 && fputc('\n', stdout) == EOF)
				|| print_labeled_moves("Mix", index + 1, &scramble) != 0
				|| print_labeled_moves("Solution", index + 1, &solution) != 0)
			{
				free_move_list(&solution);
				free_move_list(&scramble);
				perror("rubik: cannot write generated mix and solution");
				return (EXIT_FAILURE);
			}
			if (stats)
			{
				elapsed = (double)(end.tv_sec - start.tv_sec)
					+ (double)(end.tv_nsec - start.tv_nsec) / 1000000000.0;
				if (fprintf(stdout, "Mouvements: %zu\nTemps: %.6f s\n",
						solution.length, elapsed) < 0)
				{
					free_move_list(&solution);
					free_move_list(&scramble);
					perror("rubik: cannot write statistics");
					return (EXIT_FAILURE);
				}
			}
			free_move_list(&solution);
		}
		else if (print_moves(&scramble) != 0)
		{
			free_move_list(&scramble);
			perror("rubik: cannot write scramble");
			return (EXIT_FAILURE);
		}
		free_move_list(&scramble);
		index++;
	}
	if (fflush(stdout) == EOF)
	{
		perror("rubik: cannot write generated output");
		return (EXIT_FAILURE);
	}
	return (EXIT_SUCCESS);
}

int	cli_generate(int argc, char **argv)
{
	size_t	length;
	size_t	count;
	int		solve;
	int		timed;
	int		stats;
	int		fridrich;

	if (parse_generator_options(argc, argv, &length, &count, &solve,
			&timed, &stats, &fridrich) != 0)
	{
		fprintf(stderr, "usage: %s --generate [--solve] "
			"[--timed] [--stats] [--fridrich] [--length N] [--count N]\n", argv[0]);
		return (EXIT_FAILURE);
	}
	return (run_generator(length, count, solve, timed, stats, fridrich));
}

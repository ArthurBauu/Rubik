#define _POSIX_C_SOURCE 200809L

#include "cli.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static int	parse_solve_options(int argc, char **argv, int start,
		int *stats, int *timed, int *two_by_two, int *fridrich,
		const char **input)
{
	int	index;

	*stats = 0;
	*timed = 0;
	*two_by_two = 0;
	*fridrich = 0;
	index = start;
	while (index < argc - 1)
	{
		if (strcmp(argv[index], "--stats") == 0 && !*stats)
			*stats = 1;
		else if (strcmp(argv[index], "--timed") == 0 && !*timed)
			*timed = 1;
		else if (strcmp(argv[index], "--2x2") == 0 && !*two_by_two)
			*two_by_two = 1;
		else if (strcmp(argv[index], "--fridrich") == 0 && !*fridrich)
			*fridrich = 1;
		else
			return (-1);
		index++;
	}
	if (index != argc - 1 || (*two_by_two && (*timed || *fridrich)))
		return (-1);
	*input = argv[index];
	return (0);
}

int	cli_solve(int argc, char **argv)
{
	t_move_list	mix;
	t_move_list	solution;
	t_cube		cube;
	size_t		error_offset;
	int			stats;
	int			timed;
	int			two_by_two;
	int			fridrich;
	const char	*input;
	struct timespec	start;
	struct timespec	end;
	double			elapsed;

	if (argc < 2 || parse_solve_options(argc, argv, 1, &stats, &timed,
			&two_by_two, &fridrich, &input) != 0)
	{
		fprintf(stderr, "usage: %s [--stats] [--timed] [--fridrich] \"MIX\"\n"
			"       %s [--stats] --2x2 \"MIX\"\n"
			"       %s --generate [--solve] [--timed] [--stats] [--fridrich] "
			"[--length N] [--count N]\n",
			argv[0], argv[0], argv[0]);
		return (EXIT_FAILURE);
	}
	if (stats && clock_gettime(CLOCK_MONOTONIC, &start) != 0)
	{
		perror("rubik: cannot start timer");
		return (EXIT_FAILURE);
	}
	if (parse_moves(input, &mix, &error_offset) != 0)
	{
		if (errno == EINVAL)
			fprintf(stderr, "rubik: invalid mix at byte %zu\n", error_offset);
		else
			perror("rubik: cannot parse mix");
		return (EXIT_FAILURE);
	}
	cube_init(&cube);
	if (cube_apply_moves(&cube, &mix) != 0)
	{
		free_move_list(&mix);
		fprintf(stderr, "rubik: failed to apply mix\n");
		return (EXIT_FAILURE);
	}
	free_move_list(&mix);
	if ((two_by_two && solve_cube_2x2(&cube, &solution) != 0)
		|| (fridrich && solve_cube_fridrich(&cube, &solution) != 0)
		|| (!two_by_two && !fridrich && timed
			&& solve_cube_timed(&cube, &solution, DEFAULT_PHASE_TIME_MS) != 0)
		|| (!two_by_two && !fridrich && !timed
			&& solve_cube(&cube, &solution) != 0))
	{
		if (errno == EINVAL)
			fprintf(stderr, "rubik: invalid cube state\n");
		else
			perror("rubik: cannot solve cube");
		return (EXIT_FAILURE);
	}
	if (stats && clock_gettime(CLOCK_MONOTONIC, &end) != 0)
	{
		free_move_list(&solution);
		perror("rubik: cannot read timer");
		return (EXIT_FAILURE);
	}
	if ((stats && fputs("Solution: ", stdout) == EOF)
		|| print_moves(&solution) != 0)
	{
		free_move_list(&solution);
		perror("rubik: cannot write solution");
		return (EXIT_FAILURE);
	}
	if (stats)
	{
		elapsed = (double)(end.tv_sec - start.tv_sec)
			+ (double)(end.tv_nsec - start.tv_nsec) / 1000000000.0;
		if (fprintf(stdout, "Mouvements: %zu\nTemps: %.6f s\n",
				solution.length, elapsed) < 0 || fflush(stdout) == EOF)
		{
			free_move_list(&solution);
			perror("rubik: cannot write statistics");
			return (EXIT_FAILURE);
		}
	}
	else if (fflush(stdout) == EOF)
	{
		free_move_list(&solution);
		perror("rubik: cannot write solution");
		return (EXIT_FAILURE);
	}
	free_move_list(&solution);
	return (EXIT_SUCCESS);
}

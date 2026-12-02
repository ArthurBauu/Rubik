#include "cli.h"
#include "visual.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int	run_visual(const char *input, int full)
{
	t_move_list	mix;
	t_move_list	solution;
	t_cube		cube;
	size_t		error_offset;
	int			result;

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
		fprintf(stderr, "rubik: failed to apply mix\n");
		free_move_list(&mix);
		return (EXIT_FAILURE);
	}
	if (solve_cube(&cube, &solution) != 0)
	{
		perror("rubik: cannot solve cube");
		free_move_list(&mix);
		return (EXIT_FAILURE);
	}
	result = visual_run(&mix, &solution, full);
	free_move_list(&solution);
	free_move_list(&mix);
	return (result == 0 ? EXIT_SUCCESS : EXIT_FAILURE);
}

int	cli_visual(int argc, char **argv)
{
	if (argc == 3 && strcmp(argv[2], "--full") != 0)
		return (run_visual(argv[2], 0));
	if (argc == 4 && strcmp(argv[2], "--full") == 0)
		return (run_visual(argv[3], 1));
	if (argc == 4 && strcmp(argv[3], "--full") == 0)
		return (run_visual(argv[2], 1));
	fprintf(stderr, "usage: %s --visual [--full] \"MIX\"\n", argv[0]);
	return (EXIT_FAILURE);
}

#include "cli.h"
#include "visual.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int	run_visual(const char *input, int full, int fridrich)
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
	if ((fridrich && solve_cube_fridrich(&cube, &solution) != 0)
		|| (!fridrich && solve_cube(&cube, &solution) != 0))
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
	const char	*input;
	int			full;
	int			fridrich;
	int			index;

	input = NULL;
	full = 0;
	fridrich = 0;
	index = 2;
	while (index < argc)
	{
		if (strcmp(argv[index], "--full") == 0 && !full)
			full = 1;
		else if (strcmp(argv[index], "--fridrich") == 0 && !fridrich)
			fridrich = 1;
		else if (strncmp(argv[index], "--", 2) != 0 && input == NULL)
			input = argv[index];
		else
			break ;
		index++;
	}
	if (index == argc && input != NULL)
		return (run_visual(input, full, fridrich));
	fprintf(stderr, "usage: %s --visual [--full] [--fridrich] \"MIX\"\n",
		argv[0]);
	return (EXIT_FAILURE);
}

#include "cli.h"
#include "visual.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

static t_move_list	g_expected;
static int			g_expected_full;
static int			g_visual_calls;

int	visual_run(const t_move_list *mix, const t_move_list *solution, int full)
{
	t_cube	cube;
	size_t	i;

	g_visual_calls++;
	assert(full == g_expected_full);
	assert(solution->length == g_expected.length);
	i = 0;
	while (i < solution->length)
	{
		assert(solution->items[i].face == g_expected.items[i].face);
		assert(solution->items[i].turns == g_expected.items[i].turns);
		i++;
	}
	cube_init(&cube);
	assert(cube_apply_moves(&cube, mix) == 0);
	assert(cube_apply_moves(&cube, solution) == 0);
	assert(cube_is_solved(&cube));
	return (0);
}

int	main(void)
{
	char		*standard[] = {"rubik-visual", "--visual", "F R U2 B' L' D'"};
	char		*standard_full[] = {"rubik-visual", "--visual", "--full",
		"F R U2 B' L' D'"};
	char		*fridrich[] = {"rubik-visual", "--visual", "--fridrich",
		"F R U2 B' L' D'"};
	char		*full[] = {"rubik-visual", "--visual", "F R U2 B' L' D'",
		"--full", "--fridrich"};
	char		*duplicate[] = {"rubik-visual", "--visual", "--fridrich",
		"--fridrich", "F"};
	char		*missing[] = {"rubik-visual", "--visual", "--fridrich"};
	char		*unknown[] = {"rubik-visual", "--visual", "--stats", "F"};
	t_move_list	mix;
	t_cube		cube;
	size_t		standard_length;

	assert(parse_moves(standard[2], &mix, NULL) == 0);
	cube_init(&cube);
	assert(cube_apply_moves(&cube, &mix) == 0);
	assert(solve_cube(&cube, &g_expected) == 0);
	standard_length = g_expected.length;
	assert(cli_visual(3, standard) == EXIT_SUCCESS);
	g_expected_full = 1;
	assert(cli_visual(4, standard_full) == EXIT_SUCCESS);
	g_expected_full = 0;
	free_move_list(&g_expected);
	assert(solve_cube_fridrich(&cube, &g_expected) == 0);
	assert(g_expected.length != standard_length);
	assert(cli_visual(4, fridrich) == EXIT_SUCCESS);
	g_expected_full = 1;
	assert(cli_visual(5, full) == EXIT_SUCCESS);
	assert(cli_visual(5, duplicate) == EXIT_FAILURE);
	assert(cli_visual(3, missing) == EXIT_FAILURE);
	assert(cli_visual(4, unknown) == EXIT_FAILURE);
	assert(g_visual_calls == 4);
	free_move_list(&g_expected);
	free_move_list(&mix);
	puts("visual cli tests: ok");
	return (0);
}

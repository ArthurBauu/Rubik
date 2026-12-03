#include "rubik.h"

#include <errno.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define MOVES 18
#define PIECE_STATES 24
#define PAIRS 576
#define CROSS_STATES 331776
#define PAIR_STATES 331776
#define OLL_STATES 1296
#define PLL_STATES 65536
#define MAX_DEPTH 30

typedef struct s_macro
{
	t_move_list	forward;
	t_move_list	inverse;
}	t_macro;

typedef struct s_search
{
	int	path[MAX_DEPTH];
	int	length;
	int	slots;
}	t_search;

static uint8_t	g_edge_move[24][MOVES];
static uint8_t	g_corner_move[24][MOVES];
static uint16_t	g_pair_move[PAIRS][MOVES];
static uint8_t	g_cross[CROSS_STATES];
static uint8_t	g_pair[4][PAIRS];
static uint8_t	g_pair_pair[6][PAIR_STATES];
static uint8_t	g_oll[OLL_STATES];
static uint8_t	g_pll[PLL_STATES];
static t_macro	g_macros[7];
static int		g_tables_state;

static const char	*g_algorithms[7] = {
	"U", "U'", "U2",
	"R U R' U R U2 R'",
	"F R U R' U' F'",
	"R U R' U' R' F R2 U' R' U' R U R' F'",
	"R U' R U R U R U' R' U' R2"
};

static void	init_cubies(t_cubie_cube *cube)
{
	size_t	i;

	memset(cube, 0, sizeof(*cube));
	i = 0;
	while (i < 8)
	{
		cube->corners[i] = (unsigned char)i;
		i++;
	}
	i = 0;
	while (i < 12)
	{
		cube->edges[i] = (unsigned char)i;
		i++;
	}
}

static unsigned int	cross_move(unsigned int coordinate, int move)
{
	unsigned int	result;
	unsigned int	factor;
	int				i;

	result = 0;
	factor = 1;
	i = 0;
	while (i++ < 4)
	{
		result += g_edge_move[coordinate % 24][move] * factor;
		coordinate /= 24;
		factor *= 24;
	}
	return (result);
}

static unsigned int	cross_coordinate(const t_cubie_cube *cube)
{
	unsigned int	result;
	unsigned int	factor;
	int				piece;
	int				position;

	result = 0;
	factor = 1;
	piece = 4;
	while (piece < 8)
	{
		position = 0;
		while (cube->edges[position] != piece)
			position++;
		result += (position * 2 + cube->edge_orientation[position]) * factor;
		factor *= 24;
		piece++;
	}
	return (result);
}

static unsigned int	pair_coordinate(const t_cubie_cube *cube, int slot)
{
	int	corner;
	int	edge;

	corner = 0;
	while (cube->corners[corner] != slot + 4)
		corner++;
	edge = 0;
	while (cube->edges[edge] != slot + 8)
		edge++;
	return ((corner * 3 + cube->corner_orientation[corner]) * 24
		+ edge * 2 + cube->edge_orientation[edge]);
}

static int	build_piece_moves(void)
{
	t_cubie_cube	cube;
	t_move			move;
	int				id;
	int				position;
	int				orientation;
	int				source;

	id = 0;
	while (id < MOVES)
	{
		init_cubies(&cube);
		move.face = (t_face)(id / 3);
		move.turns = (unsigned char)(id % 3 + 1);
		if (cubie_apply_move(&cube, move) != 0)
			return (-1);
		position = 0;
		while (position < 12)
		{
			source = cube.edges[position];
			orientation = 0;
			while (orientation < 2)
			{
				g_edge_move[source * 2 + orientation][id] = (unsigned char)
					(position * 2 + (orientation ^ cube.edge_orientation[position]));
				orientation++;
			}
			position++;
		}
		position = 0;
		while (position < 8)
		{
			source = cube.corners[position];
			orientation = 0;
			while (orientation < 3)
			{
				g_corner_move[source * 3 + orientation][id] = (unsigned char)
					(position * 3 + (orientation
						+ cube.corner_orientation[position]) % 3);
				orientation++;
			}
			position++;
		}
		id++;
	}
	position = 0;
	while (position < PAIRS)
	{
		id = 0;
		while (id < MOVES)
		{
			g_pair_move[position][id] = (uint16_t)
				(g_corner_move[position / 24][id] * 24
					+ g_edge_move[position % 24][id]);
			id++;
		}
		position++;
	}
	return (0);
}

static void	build_distance(uint8_t *distance, unsigned int size,
		unsigned int goal, int kind, unsigned int *queue)
{
	unsigned int	head;
	unsigned int	tail;
	unsigned int	state;
	unsigned int	next;
	int				move;

	memset(distance, 255, size);
	distance[goal] = 0;
	queue[0] = goal;
	head = 0;
	tail = 1;
	while (head < tail)
	{
		state = queue[head++];
		move = 0;
		while (move < MOVES)
		{
			if (kind == 0)
				next = cross_move(state, move);
			else if (kind == 1)
				next = g_pair_move[state][move];
			else
				next = g_pair_move[state / PAIRS][move] * PAIRS
					+ g_pair_move[state % PAIRS][move];
			if (distance[next] == 255)
			{
				distance[next] = distance[state] + 1;
				queue[tail++] = next;
			}
			move++;
		}
	}
}

static int	pair_index(int first, int second)
{
	return (first * (7 - first) / 2 + second - first - 1);
}

static int	build_f2l_tables(void)
{
	t_cubie_cube	solved;
	unsigned int	*queue;
	unsigned int	goals[4];
	int				i;
	int				j;

	queue = malloc(CROSS_STATES * sizeof(*queue));
	if (queue == NULL)
		return (-1);
	init_cubies(&solved);
	build_distance(g_cross, CROSS_STATES, cross_coordinate(&solved), 0, queue);
	i = 0;
	while (i < 4)
	{
		goals[i] = pair_coordinate(&solved, i);
		build_distance(g_pair[i], PAIRS, goals[i], 1, queue);
		i++;
	}
	i = 0;
	while (i < 4)
	{
		j = i + 1;
		while (j < 4)
		{
			build_distance(g_pair_pair[pair_index(i, j)], PAIR_STATES,
				goals[i] * PAIRS + goals[j], 2, queue);
			j++;
		}
		i++;
	}
	free(queue);
	return (0);
}

static int	apply_macro(t_cubie_cube *cube, const t_move_list *moves)
{
	size_t	i;

	i = 0;
	while (i < moves->length)
		if (cubie_apply_move(cube, moves->items[i++]) != 0)
			return (-1);
	return (0);
}

static unsigned int	oll_coordinate(const t_cubie_cube *cube)
{
	unsigned int	corners;
	unsigned int	edges;
	int				i;

	corners = 0;
	edges = 0;
	i = 0;
	while (i < 4)
	{
		corners = corners * 3 + cube->corner_orientation[i];
		edges = edges * 2 + cube->edge_orientation[i];
		i++;
	}
	return (corners * 16 + edges);
}

static unsigned int	pll_coordinate(const t_cubie_cube *cube)
{
	unsigned int	corners;
	unsigned int	edges;
	int				i;

	corners = 0;
	edges = 0;
	i = 0;
	while (i < 4)
	{
		corners = corners * 4 + cube->corners[i];
		edges = edges * 4 + cube->edges[i];
		i++;
	}
	return (corners * 256 + edges);
}

static void	decode_last_layer(t_cubie_cube *cube, unsigned int state, int pll)
{
	unsigned int	corners;
	unsigned int	edges;
	int				i;

	init_cubies(cube);
	corners = state / (pll ? 256 : 16);
	edges = state % (pll ? 256 : 16);
	i = 3;
	while (i >= 0)
	{
		if (pll)
		{
			cube->corners[i] = (unsigned char)(corners % 4);
			cube->edges[i] = (unsigned char)(edges % 4);
			corners /= 4;
			edges /= 4;
		}
		else
		{
			cube->corner_orientation[i] = (unsigned char)(corners % 3);
			cube->edge_orientation[i] = (unsigned char)(edges % 2);
			corners /= 3;
			edges /= 2;
		}
		i--;
	}
}

static int	build_last_layer(int pll, unsigned int *queue)
{
	t_cubie_cube	cube;
	uint8_t			*table;
	unsigned int	state;
	unsigned int	next;
	unsigned int	head;
	unsigned int	tail;
	int				i;

	table = pll ? g_pll : g_oll;
	memset(table, 255, pll ? PLL_STATES : OLL_STATES);
	init_cubies(&cube);
	state = pll ? pll_coordinate(&cube) : oll_coordinate(&cube);
	table[state] = 0;
	queue[0] = state;
	head = 0;
	tail = 1;
	while (head < tail)
	{
		state = queue[head++];
		i = 0;
		while (i < 7)
		{
			if ((!pll && i >= 5) || (pll && i >= 3 && i < 5))
			{
				i++;
				continue ;
			}
			decode_last_layer(&cube, state, pll);
			if (apply_macro(&cube, &g_macros[i].inverse) != 0)
				return (-1);
			next = pll ? pll_coordinate(&cube) : oll_coordinate(&cube);
			if (table[next] == 255)
			{
				table[next] = (uint8_t)(i + 1);
				queue[tail++] = next;
			}
			i++;
		}
	}
	if (tail != (unsigned int)(pll ? 288 : 216))
	{
		errno = EDOM;
		return (-1);
	}
	return (0);
}

static int	build_tables(void)
{
	unsigned int	*queue;
	size_t			j;
	int				i;
	int				result;

	if (g_tables_state != 0)
		return (0);
	i = 0;
	while (i < 7)
	{
		if (parse_moves(g_algorithms[i], &g_macros[i].forward, NULL) != 0)
			break ;
		g_macros[i].inverse.length = g_macros[i].forward.length;
		g_macros[i].inverse.items = malloc(g_macros[i].inverse.length
				* sizeof(t_move));
		if (g_macros[i].inverse.items == NULL)
			break ;
		j = 0;
		while (j < g_macros[i].inverse.length)
		{
			g_macros[i].inverse.items[j] = g_macros[i].forward.items[
				g_macros[i].forward.length - j - 1];
			g_macros[i].inverse.items[j].turns = 4
				- g_macros[i].inverse.items[j].turns;
			j++;
		}
		i++;
	}
	result = -1;
	if (i == 7 && build_piece_moves() == 0 && build_f2l_tables() == 0)
	{
		queue = malloc(PLL_STATES * sizeof(*queue));
		if (queue != NULL)
		{
			result = build_last_layer(0, queue);
			if (result == 0)
				result = build_last_layer(1, queue);
			free(queue);
		}
	}
	if (result != 0)
	{
		i = 0;
		while (i < 7)
		{
			free_move_list(&g_macros[i].forward);
			free_move_list(&g_macros[i].inverse);
			i++;
		}
		return (-1);
	}
	g_tables_state = 1;
	return (0);
}

static int	append_move(t_move_list *solution, t_move move)
{
	t_move	*items;
	int		turns;

	if (solution->length && solution->items[solution->length - 1].face == move.face)
	{
		turns = (solution->items[solution->length - 1].turns + move.turns) % 4;
		if (turns == 0)
			solution->length--;
		else
			solution->items[solution->length - 1].turns = (unsigned char)turns;
		return (0);
	}
	items = realloc(solution->items, (solution->length + 1) * sizeof(*items));
	if (items == NULL)
		return (-1);
	solution->items = items;
	solution->items[solution->length++] = move;
	return (0);
}

static int	f2l_search(t_search *search, unsigned int cross,
		const unsigned int *pairs, int depth, int previous)
{
	unsigned int	next_pairs[4];
	int				i;
	int				j;
	int				move;
	int				face;

	if (g_cross[cross] > depth)
		return (0);
	i = 0;
	while (i < search->slots)
	{
		if (g_pair[i][pairs[i]] > depth)
			return (0);
		j = i + 1;
		while (j < search->slots)
		{
			if (g_pair_pair[pair_index(i, j)][pairs[i] * PAIRS + pairs[j]]
				> depth)
				return (0);
			j++;
		}
		i++;
	}
	if (depth == 0)
		return (1);
	move = 0;
	while (move < MOVES)
	{
		face = move / 3;
		if (face != previous && !(previous >= 0 && face % 3 == previous % 3
				&& face < previous))
		{
			i = 0;
			while (i < search->slots)
			{
				next_pairs[i] = g_pair_move[pairs[i]][move];
				i++;
			}
			search->path[search->length++] = move;
			if (f2l_search(search, cross_move(cross, move), next_pairs,
					depth - 1, face))
				return (1);
			search->length--;
		}
		move++;
	}
	return (0);
}

static int	apply_solution_move(t_cubie_cube *cube, t_move_list *solution, int id)
{
	t_move	move;

	move.face = (t_face)(id / 3);
	move.turns = (unsigned char)(id % 3 + 1);
	if (cubie_apply_move(cube, move) != 0)
		return (-1);
	return (append_move(solution, move));
}

static int	solve_first_layers(t_cubie_cube *cube, t_move_list *solution)
{
	t_search		search;
	unsigned int	cross;
	unsigned int	pairs[4];
	int				depth;
	int				move;
	int				i;

	cross = cross_coordinate(cube);
	while (g_cross[cross] != 0)
	{
		move = 0;
		while (move < MOVES && g_cross[cross_move(cross, move)] != g_cross[cross] - 1)
			move++;
		if (move == MOVES)
		{
			errno = EDOM;
			return (-1);
		}
		if (apply_solution_move(cube, solution, move) != 0)
			return (-1);
		cross = cross_coordinate(cube);
	}
	search.slots = 1;
	while (search.slots <= 4)
	{
		i = 0;
		while (i < search.slots)
		{
			pairs[i] = pair_coordinate(cube, i);
			i++;
		}
		depth = 0;
		search.length = 0;
		while (depth <= MAX_DEPTH && !f2l_search(&search, cross, pairs, depth, -1))
			depth++;
		if (depth > MAX_DEPTH)
		{
			errno = ENOENT;
			return (-1);
		}
		i = 0;
		while (i < search.length)
			if (apply_solution_move(cube, solution, search.path[i++]) != 0)
				return (-1);
		cross = cross_coordinate(cube);
		search.slots++;
	}
	return (0);
}

static int	solve_last_layer(t_cubie_cube *cube, t_move_list *solution, int pll)
{
	unsigned int	state;
	int				action;
	size_t			i;

	while (1)
	{
		state = pll ? pll_coordinate(cube) : oll_coordinate(cube);
		action = pll ? g_pll[state] : g_oll[state];
		if (action == 0)
			return (0);
		if (action == 255)
		{
			errno = EDOM;
			return (-1);
		}
		i = 0;
		while (i < g_macros[action - 1].forward.length)
		{
			t_move move = g_macros[action - 1].forward.items[i++];
			if (cubie_apply_move(cube, move) != 0 || append_move(solution, move) != 0)
				return (-1);
		}
	}
}

int	solve_cube_fridrich(const t_cube *cube, t_move_list *solution)
{
	t_cubie_cube	cubies;

	if (cube == NULL || solution == NULL)
	{
		errno = EINVAL;
		return (-1);
	}
	solution->items = NULL;
	solution->length = 0;
	if (cube_to_cubie(cube, &cubies) != 0)
	{
		errno = EINVAL;
		return (-1);
	}
	if (cubie_is_solved(&cubies))
		return (0);
	if (build_tables() != 0 || solve_first_layers(&cubies, solution) != 0
		|| solve_last_layer(&cubies, solution, 0) != 0
		|| solve_last_layer(&cubies, solution, 1) != 0)
	{
		free_move_list(solution);
		return (-1);
	}
	if (!cubie_is_solved(&cubies))
	{
		free_move_list(solution);
		errno = EDOM;
		return (-1);
	}
	return (0);
}

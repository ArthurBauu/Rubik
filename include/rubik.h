#ifndef RUBIK_H
#define RUBIK_H

#include <stddef.h>

#define DEFAULT_PHASE_TIME_MS 1500

typedef enum e_face
{
	FACE_U,
	FACE_R,
	FACE_F,
	FACE_D,
	FACE_L,
	FACE_B
}	t_face;

typedef struct s_move
{
	t_face		face;
	unsigned char	turns;
}	t_move;

typedef struct s_move_list
{
	t_move	*items;
	size_t	length;
}	t_move_list;

typedef struct s_cube
{
	char	stickers[54];
}	t_cube;

typedef struct s_vector
{
	int	x;
	int	y;
	int	z;
}	t_vector;

/*
** Je represente ici le cube avec ses pieces plutot qu'avec ses autocollants.
** Dans chaque tableau, l'indice i est une position fixe, pas une piece.
** Les positions et les pieces utilisent la meme numerotation (src/cubie.c) :
** U = haut, R = droite, F = avant, D = bas, L = gauche, B = arriere.
** Dans stickers[54], je range les faces dans cet ordre : U, R, F, D, L, B.
** Chaque face occupe 9 cases : U 0-8, R 9-17, F 18-26, D 27-35,
** L 36-44 et B 45-53.
**
** Coins  : 0 URF, 1 UFL, 2 ULB, 3 UBR, 4 DFR, 5 DLF, 6 DBL, 7 DRB.
** Aretes : 0 UR, 1 UF, 2 UL, 3 UB, 4 DR, 5 DF, 6 DL, 7 DB,
**          8 FR, 9 FL, 10 BL, 11 BR.
**
** corners[i] et edges[i] me disent quelle piece se trouve a la position i.
** Exemple : corners[0] == 4 -> le coin DFR est a la position URF.
** Sur un cube resolu, chaque piece est a sa place : corners[i] == i
** et edges[i] == i.
**
** Pour l'orientation, je garde l'ordre des lettres de chaque position.
** Pour un coin, corner_orientation[i] indique ou regarde son autocollant
** U ou D : indice 0, 1 ou 2 dans l'ordre des faces de la position.
** Exemple a la position URF : s'il regarde U -> 0, R -> 1, F -> 2.
**
** Pour une arete, je regarde si la premiere couleur de la piece pointe
** vers la premiere face de la position : si oui, c'est 0, sinon 1.
** Exemple : avec UF en position DR, si U regarde D -> 0 ; si U regarde R
** -> 1. Je garde cette convention meme pour une arete centrale qui se
** retrouve temporairement hors de la tranche centrale.
**
** A retenir : une orientation 0 ne veut pas dire que la piece est a sa
** place. Par contre, sur un cube resolu, toutes les orientations valent 0.

** Calcul pour faire une rotation du cube : (x, y, z) → (y, -x, z) 
** (a expliquer au correcteur avec le cube physique)
*/
typedef struct s_cubie_cube
{
	unsigned char	corners[8];
	unsigned char	corner_orientation[8];
	unsigned char	edges[12];
	unsigned char	edge_orientation[12];
}	t_cubie_cube;

int		parse_moves(const char *input, t_move_list *moves,
			size_t *error_offset);
void	free_move_list(t_move_list *moves);
int		generate_scramble(size_t length, t_move_list *scramble);

void	cube_init(t_cube *cube);
void	cube_facelet_geometry(size_t index, t_vector *position,
			t_vector *normal);
int		cube_apply_move(t_cube *cube, t_move move);
int		cube_apply_moves(t_cube *cube, const t_move_list *moves);
int		cube_is_solved(const t_cube *cube);
int		cube_to_cubie(const t_cube *cube, t_cubie_cube *cubies);
int		cubie_apply_move(t_cubie_cube *cube, t_move move);
int		cubie_is_solved(const t_cubie_cube *cube);
int		solve_cube(const t_cube *cube, t_move_list *solution);
int		solve_cube_fridrich(const t_cube *cube, t_move_list *solution);
int		solve_cube_timed(const t_cube *cube, t_move_list *solution,
		unsigned int milliseconds);
int	solve_cube_2x2(const t_cube *cube, t_move_list *solution);
#endif

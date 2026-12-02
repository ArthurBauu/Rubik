#ifndef CLI_H
#define CLI_H

#include "rubik.h"

int		print_moves(const t_move_list *moves);
int		cli_generate(int argc, char **argv);
int		cli_solve(int argc, char **argv);
int		cli_visual(int argc, char **argv);

#endif

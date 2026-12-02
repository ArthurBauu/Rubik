#include "cli.h"

#include <stdio.h>

int	print_moves(const t_move_list *moves)
{
	static const char	face_letters[] = "URFDLB";
	size_t				index;

	index = 0;
	while (index < moves->length)
	{
		if (index != 0 && fputc(' ', stdout) == EOF)
			return (-1);
		if (fputc(face_letters[moves->items[index].face], stdout) == EOF)
			return (-1);
		if (moves->items[index].turns == 2 && fputc('2', stdout) == EOF)
			return (-1);
		if (moves->items[index].turns == 3 && fputc('\'', stdout) == EOF)
			return (-1);
		index++;
	}
	if (fputc('\n', stdout) == EOF)
		return (-1);
	return (0);
}


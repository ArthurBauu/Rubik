#include "cli.h"

#include <string.h>

int	main(int argc, char **argv)
{
	int	index;

#ifdef WITH_VISUAL
	if (argc >= 2 && strcmp(argv[1], "--visual") == 0)
		return (cli_visual(argc, argv));
#endif
	index = 1;
	while (index < argc)
	{
		if (strcmp(argv[index], "--generate") == 0)
			return (cli_generate(argc, argv));
		index++;
	}
	return (cli_solve(argc, argv));
}

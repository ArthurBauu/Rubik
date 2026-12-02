#include "cli.h"

#include <string.h>

int	main(int argc, char **argv)
{
#ifdef WITH_VISUAL
	if (argc >= 2 && strcmp(argv[1], "--visual") == 0)
		return (cli_visual(argc, argv));
#endif
	if (argc >= 2 && strcmp(argv[1], "--generate") == 0)
		return (cli_generate(argc, argv));
	return (cli_solve(argc, argv));
}

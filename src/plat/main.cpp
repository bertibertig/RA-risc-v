/*
 * Program start: the C entry point main() sets up the platform, changes to the game data folder and
 * calls the game's own Windows entry point, WinMain (CODE/STARTUP.CPP), with the rest of the command
 * line, as Windows would.
 */
#include <windows.h>
#include <string.h>
#include <strings.h>
#include <unistd.h>

#include <string>

#include "plat.h"

int PASCAL WinMain(HINSTANCE instance, HINSTANCE previous, char *command_line, int command_show);

int main(int argc, char **argv)
{
	plat::init(argc, argv);
	if (chdir(plat::data_dir()) != 0) {
		plat::log("cannot open the game data folder '%s'", plat::data_dir());
		return 1;
	}
	// "-CD<path>" is the game's own switch for running without the CD (INIT.CPP: "all files are to be
	// considered local"). The data folder holds the CD files, so it is the default.
	std::string command_line;
	bool cd_given = false;
	for (int i = 1; i < argc; i++) {
		if (i > 1) command_line += ' ';
		command_line += argv[i];
		if (!strncasecmp(argv[i], "-CD", 3)) cd_given = true;
	}
	if (!cd_given) command_line += command_line.empty() ? "-CD." : " -CD.";
	static struct HINSTANCE__ instance_object;
	int code = WinMain(&instance_object, NULL, &command_line[0], SW_SHOW);
	plat::quit(code);
}

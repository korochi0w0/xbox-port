#ifndef NET_MINECRAFT_WORLD_LEVEL__Commands_H__
#define NET_MINECRAFT_WORLD_LEVEL__Commands_H__
#include <string>
class Level;
class Player;

/** What command blocks understand: a small part of Java's commands. */
namespace Commands {
	/// Runs one line at a place. How often it worked (0 is not at all), and in `said` what it has to say
	int run(Level* level, float x, float y, float z, const std::string& line, std::string& said);
	/// Structure blocks: a box of blocks as a file of the world
	bool saveStructure(Level* level, const std::string& name, int x, int y, int z, int w, int h, int d);
	bool loadStructure(Level* level, const std::string& name, int x, int y, int z);
}
#endif

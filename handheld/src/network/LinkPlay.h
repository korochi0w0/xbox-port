#ifndef NETWORK__LinkPlay_H__
#define NETWORK__LinkPlay_H__
#include <string>
#include <vector>

class Minecraft;
class Level;
class Entity;
class Player;
class LevelChunk;
class Tile;

/**
 * System Link: up to four consoles in one world over the local network.
 *
 * The host's world is the real one. A guest has a copy of the land around him (Level::guest) in which
 * nothing happens by itself: creatures there are puppets that the host moves. The guest himself is played
 * by his own console, with all the rules the host's player has: what he does to his copy (blocks, things
 * dropped, what lies in a chest) is sent over and done to the real one, and what the world does to him
 * (blows, things picked up) comes back. Only what needs a creature to answer - hitting it, feeding it,
 * throwing something at it - is done by the host in his name.
 *
 * isClientSide is only true in a guest's copy while the copy itself is ticked, never while the player acts.
 */
namespace Link {
	enum { PORT = 19132, BEACON_PORT = 19133, GUESTS = 3 };

	bool hosting();
	bool isGuest();
	int guests();
	/// "2 / 4" and the like, for the screens
	std::vector<std::string> names();

	// ---- finding and joining games
	struct Game { unsigned address; std::string name; int players; float heard; };
	void look(Minecraft* mc);      // starts to listen; safe to call again and again
	void stopLooking();
	const std::vector<Game>& games();
	void join(Minecraft* mc, unsigned address);
	/// What is going on, for people: "Joining...", "The game is full."
	const std::string& news();
	/// Set once when the game broke off
	bool lost(std::string& why);

	// ---- the game's side
	void host(Minecraft* mc);
	void close();
	void pump(Minecraft* mc);      // every frame
	void tick(Minecraft* mc);      // after the level
	void levelReady(Minecraft* mc);
	void levelGone();
	/// While a guest's world is being fetched: how far along in percent, 100 when it is time to go in
	int landed();
	int myId();
	int difficulty();
	bool mine(Entity* e);

	// ---- told by the level, wherever Level::linked is set
	void tile(Level* level, int x, int y, int z);
	bool sound(Level* level, const std::string& name, float x, float y, float z, float volume, float pitch); // false: not to be heard here
	void levelEvent(Level* level, int type, int x, int y, int z, int data);
	void tileEvent(Level* level, int x, int y, int z, int b0, int b1);
	void entityEvent(Level* level, Entity* e, int event);
	void boom(Level* level, float x, float y, float z, float r, bool fire);
	void bolt(Level* level, float x, float y, float z);
	/// A guest made a thing: it goes to the host instead of into the copy
	bool made(Entity* e);
	void hurtThem(Entity* e, int dmg);
	void effect(Player* p, int id, int ticks, int level);
	void broke(Level* level, int x, int y, int z, int tile, int data);

	// ---- a guest's hands; true if the host does it
	bool attack(Entity* e);
	bool interact(Player* p, Entity* e, bool& done);
	bool use(Player* p, int item);
	bool release(Player* p);
	void touched(int x, int y, int z);
	void swung();
}
#endif

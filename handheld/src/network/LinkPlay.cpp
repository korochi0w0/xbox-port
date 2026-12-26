#include "LinkPlay.h"
#include "Wire.h"
#include "../client/Minecraft.h"
#include "../client/gamemode/GameMode.h"
#include "../client/player/LocalPlayer.h"
#include "../client/gui/Screen.h"
#include "../client/sound/SoundEngine.h"
#include "../nbt/CompoundTag.h"
#include "../nbt/ListTag.h"
#include "../nbt/NbtIo.h"
#include "../util/RakDataIO.h"
#include "../util/Mth.h"
#include "../platform/time.h"
#include "../platform/CThread.h"
#include "../world/Difficulty.h"
#include "../world/entity/EntityFactory.h"
#include "../world/entity/EntityEvent.h"
#include "../world/entity/MobFactory.h"
#include "../world/entity/PathfinderMob.h"
#include "../world/entity/Vehicles.h"
#include "../world/entity/MoreThings.h"
#include "../world/entity/item/ItemEntity.h"
#include "../world/entity/player/Player.h"
#include "../world/entity/player/Inventory.h"
#include "../world/entity/projectile/Arrow.h"
#include "../world/entity/projectile/Throwable.h"
#include "../world/item/Item.h"
#include "../world/item/ItemInstance.h"
#include "../world/item/enchantment/Enchant.h"
#include "../world/level/Explosion.h"
#include "../world/level/Level.h"
#include "../world/level/MapStore.h"
#include "../world/level/chunk/ChunkCache.h"
#include "../world/level/chunk/LevelChunk.h"
#include "../world/level/dimension/Dimension.h"
#include "../world/level/storage/LevelStorage.h"
#include "../world/level/tile/LevelEvent.h"
#include "../world/level/tile/Tile.h"
#include "../world/level/tile/entity/TileEntity.h"
#include <map>
#include <set>
#include <cstring>

extern void packRuns(const unsigned char* src, int n, std::vector<unsigned char>& out);
extern bool unpackRuns(const unsigned char* src, int n, unsigned char* out, int size);

namespace Link {

enum { VERSION = 16, SLOTS = 45, WORN = 6 }; // the number of the build that last changed what is said below
enum Say {
	// both ways
	CELLS = 1, BOX, SOUND, LEVEL_EVENT, TILE_EVENT, EVENT, BROKE, SLOT, BYE, DETAILS,
	// a guest's
	HELLO = 32, READY, POSE, THING, ATTACK, TOUCH, USE, SHOOT, HURT_THEM, BOOM, ME, WATCH,
	// the host's
	START = 64, NO, CHUNK, ADD, MOVES, GONE, PLAYER, PLAYER_POSE, PLAYER_GONE, WEAR, HURT, EFFECT, XP, PUSH, TELEPORT, RIDE, WAKE, INFO, TEXT, BOOM_SEEN, BOLT
};

// ---------------------------------------------------------------- bytes

struct Out {
	std::string b;
	explicit Out(int kind) { b.append(4, 0); u8(kind); }
	Out& u8(int v) { b += (char)v; return *this; }
	Out& u16(int v) { b.append((const char*)&v, 2); return *this; }
	Out& i32(int v) { b.append((const char*)&v, 4); return *this; }
	Out& f(float v) { b.append((const char*)&v, 4); return *this; }
	Out& turn(float deg) { return u8((int)floorf(deg * 256 / 360 + 0.5f) & 255); }
	Out& s(const std::string& v) { const int n = Mth::Min((int)v.size(), 65535); u16(n); b.append(v.data(), n); return *this; }
	Out& raw(const void* p, int n) { i32(n); b.append((const char*)p, n); return *this; }
	Out& tag(CompoundTag* t) { RakNet::BitStream bs; RakDataOutput dos(bs); NbtIo::write(t, &dos); return raw(bs.GetData(), bs.GetNumberOfBytesUsed()); }
	Out& item(const ItemInstance* it) {
		if (!it || it->isNull() || it->count <= 0) return u16(0);
		u16(it->id).u8(it->count).i32(it->getAuxValue()).u8(it->repairCost);
		int n = 0;
		while (n < ItemInstance::MAX_ENCHANTS && it->enchantLevel(n)) ++n;
		u8(n);
		for (int i = 0; i < n; ++i) u8(it->enchantKind(i)).u8(it->enchantLevel(i));
		return s(it->given()).s(it->note());
	}
	const std::string& done() { const int n = b.size() - 4; memcpy(&b[0], &n, 4); return b; }
};

struct In {
	const char *p, *end;
	bool bad;
	In(const char* p, int n): p(p), end(p + n), bad(false) {}
	bool has(int n) { if (n < 0 || end - p < n) { bad = true; p = end; return false; } return true; }
	int u8() { return has(1) ? (unsigned char)*p++ : 0; }
	int u16() { unsigned short v = 0; if (has(2)) { memcpy(&v, p, 2); p += 2; } return v; }
	int i32() { int v = 0; if (has(4)) { memcpy(&v, p, 4); p += 4; } return v; }
	float f() { float v = 0; if (has(4)) { memcpy(&v, p, 4); p += 4; } return v == v ? v : 0; }
	float turn() { return (signed char)u8() * 360 / 256.0f; }
	std::string s() { const int n = u16(); if (!has(n)) return ""; std::string v(p, n); p += n; return v; }
	const char* raw(int& n) { n = i32(); if (!has(n)) { n = 0; return p; } const char* at = p; p += n; return at; }
	CompoundTag* tag() {
		int n; const char* d = raw(n);
		if (n <= 0) return NULL;
		RakNet::BitStream bs((unsigned char*)d, n, false);
		RakDataInput dis(bs);
		return NbtIo::read(&dis);
	}
	ItemInstance item() {
		ItemInstance it;
		const int id = u16();
		if (!id) { it.setNull(); return it; }
		const int count = u8(), aux = i32(), cost = u8();
		if (id >= Item::MAX_ITEMS || !Item::items[id]) bad = true; else it = ItemInstance(id, count, aux);
		it.repairCost = (unsigned char)cost;
		for (int n = u8(); n > 0; --n) { const int k = u8(), l = u8(); if (!bad) it.setEnchant(k, l); }
		const std::string given = s(), note = s();
		if (!given.empty()) it.setGiven(given);
		if (!note.empty()) it.setNote(note);
		return it;
	}
};

static void drop(CompoundTag* t) { if (t) { t->deleteChildren(); delete t; } }
static unsigned hashOf(const std::string& s) { unsigned h = 2166136261u; for (size_t i = 0; i < s.size(); ++i) h = (h ^ (unsigned char)s[i]) * 16777619u; return h; }
static bool same(const ItemInstance* a, const ItemInstance* b) {
	const bool na = !a || a->isNull() || a->count <= 0, nb = !b || b->isNull() || b->count <= 0;
	if (na || nb) return na == nb;
	return a->id == b->id && a->count == b->count && a->getAuxValue() == b->getAuxValue() && a->name == b->name && a->text == b->text && a->repairCost == b->repairCost && a->sameEnchants(*b);
}
static int cellKey(int x, int y, int z) { return x << 17 | z << 7 | y; } // the world is 864 wide
static int chunkKey(int x, int z) { return x << 8 | z; }

// ---------------------------------------------------------------- players that are elsewhere

struct Pose {
	enum { SNEAK = 1, SPRINT = 2, GROUND = 4, USING = 8, GLIDE = 16, SLEEP = 32, INSTABUILD = 64, SAFE = 128, FLY = 256, FIRE = 512, UNSEEN = 1024, MAYFLY = 2048 };
	float x, y, z, yr, xr; // y: the feet
	int flags, health, vehicle, swings, bx, by, bz;
	void write(Out& o) const { o.f(x).f(y).f(z).f(yr).f(xr).u16(flags).u8(health).i32(vehicle).u8(swings); if (flags & SLEEP) o.u16(bx).u8(by).u16(bz); }
	void read(In& i) { x = i.f(); y = i.f(); z = i.f(); yr = i.f(); xr = i.f(); flags = i.u16(); health = i.u8(); vehicle = i.i32(); swings = i.u8(); bx = by = bz = 0; if (flags & SLEEP) { bx = i.u16(); by = i.u8(); bz = i.u16(); } }
};
static int s_swings = 0;

struct Peer;
class Avatar: public Player {
public:
	Avatar(Level* level, Peer* peer): Player(level, false), peer(peer), skin(0), started(false), sneaking(false) { memset(&pose, 0, sizeof(pose)); pose.health = 20; heightOffset = 1.62f; px = py = pz = 0; }
	Peer* peer;       // whose console plays him: only at the host
	Pose pose;
	float px, py, pz; // where he was put last: anywhere else, something in the world has moved him
	int skin;
	bool started, sneaking;

	std::string getTexture() { return std::string("mob/skins/") + Options::SKINS[Mth::clamp(skin, 0, Options::SKIN_COUNT - 1)].file + ".png"; }
	bool isSneaking() { return sneaking; }
	bool isPushable() { return false; }
	bool hurt(Entity* source, int dmg);
	void aiStep() {}
	void take(Entity*, int) {}
	void openContainer(ChestTileEntity*) {}
	void displayClientMessage(const std::string& s);

	void put(const Pose& p) {
		const int swung = pose.swings;
		pose = p;
		if (!started) { started = true; moveTo(p.x, p.y, p.z, p.yr, p.xr); px = x; py = y; pz = z; }
		else if (swung != p.swings) swing();
	}
	void sleep();
	void tick();
	void shoot(int ticks) {
		ItemInstance* it = inventory->getSelected();
		if (!it || it->isNull()) return;
		aimDirection = getViewVector(1);
		const ItemInstance keep = *it;
		useItem = *it; useItemDuration = it->getUseDuration() - ticks;
		releaseUsingItem();
		if (abilities.instabuild) inventory->setItem(Inventory::MAX_SELECTION_SIZE + inventory->selected, (ItemInstance*)&keep);
	}
};

struct Known { float x, y, z; signed char yr, xr; unsigned hash; int look, target; bool fire, ground; };

struct Peer {
	Peer(int s): socket(s), at(0), state(CALLED), avatar(NULL), tele(0), teleSeen(0), rideSaid(0), rideTaken(false), away(0), seq(0), entity(0), watchFor(0), wokenAt(0) { heard = getTimeS(); memset(held, 0, sizeof(held)); }
	int socket;
	std::string in, out;
	size_t at;
	float heard;
	enum { CALLED, WAITING, LOADING, PLAYING, DEAD } state; // WAITING: known, but the host has no world open right now
	std::string name;
	int skin, entity;
	Avatar* avatar;
	int held[CHUNK_SLOTS * CHUNK_SLOTS]; // which chunk he has in each place, + 1
	std::map<int, int> sent;             // blocks he set himself this tick
	std::map<int, Known> known;
	ItemInstance slots[SLOTS + 5];
	int tele, teleSeen, rideSaid;
	bool rideTaken;
	int away, seq, wokenAt;
	std::vector<int> watching; int watchFor;

	void say(Out& o) { if (state != DEAD && socket >= 0) out += o.done(); }
	bool has(int xc, int zc) const { return held[(xc & (CHUNK_SLOTS - 1)) + (zc & (CHUNK_SLOTS - 1)) * CHUNK_SLOTS] == chunkKey(xc, zc) + 1; }
	bool sees(float x, float z, float r) const { return avatar && Mth::abs(avatar->pose.x - x) < r && Mth::abs(avatar->pose.z - z) < r; }

	/// Moves bytes; false when the other side is gone
	bool flow() {
		static char buf[16384];
		for (int turns = 0; turns < 8; ++turns) {
			const int n = Wire::receive(socket, buf, sizeof(buf));
			if (n < 0) { if (in.size() < 4) return false; break; } // what it said last is still to be heard
			if (n == 0) break;
			in.append(buf, n); heard = getTimeS();
		}
		while (at < out.size()) {
			const int n = Wire::send(socket, out.data() + at, Mth::Min((int)(out.size() - at), 16384));
			if (n < 0) return false;
			if (n == 0) break;
			at += n;
		}
		if (at == out.size()) { out.clear(); at = 0; }
		else if (at > 65536) { out.erase(0, at); at = 0; }
		return out.size() < 8 * 1024 * 1024; // he takes nothing in any more
	}
	int waiting() const { return out.size() - at; }
	/// The next whole message; keep it until take()
	bool next(In& i) {
		if (in.size() < 4) return false;
		int n; memcpy(&n, in.data(), 4);
		if (n <= 0 || n > 4 * 1024 * 1024) { state = DEAD; return false; }
		if ((int)in.size() - 4 < n) return false;
		i = In(in.data() + 4, n);
		return true;
	}
	void take() { int n; memcpy(&n, in.data(), 4); in.erase(0, n + 4); }
};

// ---------------------------------------------------------------- what this console knows

static enum { ALONE, HOST, GUEST } s_mode = ALONE;
static Minecraft* s_mc;
static Level* s_level;
static int s_listen = -1, s_horn = -1, s_ear = -1;
static std::vector<Peer*> s_peers; // the guests, or at a guest just the host
static Peer* s_from;               // whose message is being done
static bool s_adding;              // and brings something into a guest's copy
static bool s_net;                 // what happens now came over the wire
static std::vector<int> s_cells; static std::set<int> s_cellSet;
static std::map<int, unsigned> s_boxes; // what the chests and the like looked like when last told
static std::vector<Game> s_games;
static std::string s_news, s_lost;
static float s_beacon, s_rang;
static unsigned s_calling;
static bool s_ringing, s_host2;    // s_host2: wants to host as soon as the network is up
static int s_ticks;
// a guest's
static int s_myId, s_wantChunks, s_difficulty = 2, s_seq, s_rideWanted;
static float s_startedAt, s_startX, s_startY, s_startZ;
static int s_teleSeen;
static std::string s_start;        // a world to go to, kept until this one can be left
static std::vector<Entity*> s_ghosts, s_dead;
static std::vector<int> s_watch; static int s_watchFor, s_watchEntity; static unsigned s_entityHash;
static std::map<int, int> s_edits; // when a box was last changed here: older news about it is no news
static ItemInstance s_slots[SLOTS + 5];
static ItemInstance s_worn[WORN];
static std::map<int, std::vector<ItemInstance> > s_wornBy; // at the host

struct Net { bool was; Net(): was(s_net) { s_net = true; } ~Net() { s_net = was; } };

static void toAll(Out& o, Peer* but = NULL, float x = 0, float z = 0, float r = 0) {
	for (unsigned i = 0; i < s_peers.size(); ++i) {
		Peer* p = s_peers[i];
		if (p == but || (s_mode == HOST && p->state != Peer::PLAYING)) continue;
		if (r > 0 && s_mode == HOST && !p->sees(x, z, r)) continue;
		p->say(o);
	}
}

bool hosting() { return s_mode == HOST; }
bool isGuest() { return s_mode == GUEST; }
int guests() { int n = 0; if (s_mode == HOST) for (unsigned i = 0; i < s_peers.size(); ++i) n += s_peers[i]->state != Peer::CALLED && s_peers[i]->state != Peer::DEAD; return n; }
const std::string& news() { return s_news; }
const std::vector<Game>& games() { return s_games; }
int myId() { return s_myId; }
int difficulty() { return s_difficulty; }
bool lost(std::string& why) { if (s_lost.empty()) return false; why = s_lost; s_lost.clear(); return true; }
bool mine(Entity* e) {
	if (!s_mc || !s_mc->player) return false;
	return e == s_mc->player || (e->entityId == s_mc->player->vehicleId && !e->isEntityType(EntityTypes::IdMinecart)); // carts run on their own; he only sits in them
}
std::vector<std::string> names() {
	std::vector<std::string> n;
	if (s_level) for (unsigned i = 0; i < s_level->players.size(); ++i) n.push_back(s_level->players[i]->name);
	return n;
}

static void forgetWorld() {
	s_cells.clear(); s_cellSet.clear(); s_boxes.clear(); s_wornBy.clear();
	for (unsigned i = 0; i < s_ghosts.size(); ++i) delete s_ghosts[i];
	for (unsigned i = 0; i < s_dead.size(); ++i) delete s_dead[i];
	s_ghosts.clear(); s_dead.clear(); s_watch.clear(); s_watchFor = s_watchEntity = 0; s_edits.clear(); s_rideWanted = 0;
	s_level = NULL;
}

// ---------------------------------------------------------------- finding games

void look(Minecraft* mc) {
	s_mc = mc;
	Wire::start();
	if (s_ear < 0 && Wire::state() == Wire::READY) s_ear = Wire::horn(BEACON_PORT);
}
void stopLooking() { Wire::close(s_ear); s_ear = -1; s_games.clear(); }

static void listenForGames() {
	if (s_ear < 0) return;
	char b[128]; unsigned from; int n;
	while ((n = Wire::hear(s_ear, b, sizeof(b), from)) > 0) {
		if (n < 8 || memcmp(b, "MCXB", 4) || (unsigned char)b[4] != VERSION) continue;
		const std::string name(b + 6, n - 6);
		unsigned i = 0;
		while (i < s_games.size() && s_games[i].address != from && s_games[i].name != name) ++i;
		if (i == s_games.size()) s_games.push_back(Game());
		Game& g = s_games[i];
		g.address = from; g.name = name; g.players = b[5]; g.heard = getTimeS();
	}
	for (unsigned i = 0; i < s_games.size(); ) if (getTimeS() - s_games[i].heard > 5) s_games.erase(s_games.begin() + i); else ++i;
}

static void shout() {
	if (s_horn < 0 || getTimeS() - s_beacon < 1 || !s_level) return;
	s_beacon = getTimeS();
	std::string b = "MCXB";
	b += (char)VERSION; b += (char)(guests() + 1); b += s_mc->user->name + " - " + s_level->getLevelData()->getLevelName();
	Wire::shout(s_horn, BEACON_PORT, b.data(), Mth::Min((int)b.size(), 120));
}

void join(Minecraft* mc, unsigned address) {
	close();
	s_mc = mc; s_calling = address; s_lost.clear(); s_news = "Joining the game...";
	const int s = Wire::call(address, PORT);
	if (s < 0) { s_news = "Could not reach that console."; return; }
	s_mode = GUEST;
	s_peers.push_back(new Peer(s));
	s_ringing = true; s_rang = getTimeS(); s_seq = 0;
}

void host(Minecraft* mc) {
	close();
	s_mc = mc;
	if (!mc->options.online) return;
	Wire::start();
	s_mode = HOST; s_host2 = true;
	if (mc->level && mc->player && mc->mayLeaveLevel()) levelReady(mc); // opened while playing
}

static void openDoor() {
	if (Wire::state() != Wire::READY) return;
	s_host2 = false;
	s_listen = Wire::listen(PORT); s_horn = Wire::horn(0);
	if (s_listen < 0) LOGE("System Link: no socket\n");
}

/// The guests must hear a goodbye: gives it a moment to get out
static void flush(Peer* p, float most) { const float t = getTimeS(); while (p->waiting() > 0 && getTimeS() - t < most) { if (!p->flow()) break; CThread::sleep(5); } }

static void leaveAvatar(Peer* p) {
	Avatar* a = p->avatar;
	p->avatar = NULL;
	if (!a || !s_level) return;
	Net n;
	Out o(PLAYER_GONE); o.i32(a->entityId); toAll(o, p);
	if (a->vehicleId) a->stopRiding();
	a->peer = NULL;
	a->reallyRemoveIfPlayer = true;
	s_level->removeEntity(a);
	s_wornBy.erase(a->entityId);
}

static void tellMe() { // a guest's own things, for the host to keep
	if (!s_level || !s_mc->player || s_mc->player->health <= 0) return;
	CompoundTag t;
	s_mc->player->saveWithoutId(&t);
	Out o(ME); o.tag(&t);
	t.deleteChildren();
	s_peers[0]->say(o);
}

void close() {
	if (s_mode == GUEST && !s_peers.empty() && !s_ringing) { tellMe(); Out o(BYE); s_peers[0]->say(o); flush(s_peers[0], 1); }
	if (s_mode == HOST) for (unsigned i = 0; i < s_peers.size(); ++i) { Out o(BYE); s_peers[i]->say(o); flush(s_peers[i], 0.5f); leaveAvatar(s_peers[i]); }
	for (unsigned i = 0; i < s_peers.size(); ++i) { Wire::close(s_peers[i]->socket); delete s_peers[i]; }
	s_peers.clear();
	Wire::close(s_listen); Wire::close(s_horn);
	s_listen = s_horn = -1;
	if (s_level) s_level->linked = false;
	s_mode = ALONE; s_ringing = s_host2 = false; s_start.clear(); s_from = NULL; s_net = false;
	forgetWorld();
}

static void breakOff(const std::string& why) {
	const bool inWorld = s_level != NULL || s_mc->level != NULL;
	for (unsigned i = 0; i < s_peers.size(); ++i) { Wire::close(s_peers[i]->socket); s_peers[i]->socket = -1; s_peers[i]->state = Peer::DEAD; }
	s_ringing = false;
	s_news = why;
	if (inWorld) s_lost = why; else close();
	s_news = why;
}

// ---------------------------------------------------------------- blocks

void tile(Level* level, int x, int y, int z) {
	if (level != s_level || (level->guest && (s_net || level->isClientSide))) return;
	if (s_mode == HOST) {
		bool any = false;
		for (unsigned i = 0; i < s_peers.size() && !any; ++i) any = s_peers[i]->has(x >> 4, z >> 4);
		if (!any) return;
	}
	const int k = cellKey(x, y, z);
	if (s_cellSet.insert(k).second) s_cells.push_back(k);
}

static void writeBox(Out& o, TileEntity* te, int seq) { CompoundTag t; te->save(&t); o.u16(seq).tag(&t); t.deleteChildren(); }
static unsigned boxHash(TileEntity* te) { Out o(0); writeBox(o, te, 0); return hashOf(o.b); }
static TileEntity* boxAt(int k) { const int x = k >> 17, y = k & 127, z = k >> 7 & 1023; return s_level->hasChunk(x >> 4, z >> 4) && Tile::isEntityTile[s_level->getTile(x, y, z)] ? s_level->getTileEntity(x, y, z) : NULL; }

static void sendCells() {
	if (s_cells.empty()) return;
	std::vector<int> cells; cells.swap(s_cells); s_cellSet.clear();
	for (unsigned i = 0; i < s_peers.size(); ++i) {
		Peer* p = s_peers[i];
		if (s_mode == HOST && p->state != Peer::PLAYING && p->state != Peer::LOADING) continue;
		Out o(CELLS);
		o.u16(0);
		int n = 0;
		for (unsigned k = 0; k < cells.size(); ++k) {
			const int c = cells[k], x = c >> 17, y = c & 127, z = c >> 7 & 1023;
			if (s_mode == HOST && !p->has(x >> 4, z >> 4)) continue;
			const int id = s_level->getTile(x, y, z), data = s_level->getData(x, y, z);
			if (s_mode == HOST) { std::map<int, int>::iterator it = p->sent.find(c); if (it != p->sent.end() && it->second == (id << 4 | data)) continue; }
			o.u16(x).u8(y).u16(z).u8(id).u8(data);
			if (++n == 60000) break;
		}
		p->sent.clear();
		if (!n) continue;
		memcpy(&o.b[5], &n, 2);
		p->say(o);
	}
	if (s_mode == GUEST) for (unsigned k = 0; k < cells.size(); ++k) if (boxAt(cells[k])) { // something with an inside was put down
		s_watch.push_back(cells[k]); s_watchFor = Mth::Max(s_watchFor, 40);
	}
}

static void takeCells(In& in) {
	const int n = in.u16();
	std::vector<int> k;
	LevelChunk::quiet = false;
	for (int i = 0; i < n && !in.bad; ++i) {
		const int x = in.u16(), y = in.u8(), z = in.u16(), id = in.u8(), data = in.u8();
		if (in.bad || y > 127 || x >= LEVEL_WIDTH || z >= LEVEL_DEPTH || !s_level->hasChunk(x >> 4, z >> 4) || (id && !Tile::tiles[id])) continue;
		if (s_from && s_mode == HOST) s_from->sent[cellKey(x, y, z)] = id << 4 | (data & 15);
		if (s_level->getTile(x, y, z) == id) { if (!s_level->setDataNoUpdate(x, y, z, data)) continue; }
		else s_level->setTileAndDataNoUpdate(x, y, z, id, data);
		if (s_mode == HOST && id && s_level->getTile(x, y, z) == id && s_level->getData(x, y, z) != data && !Tile::isEntityTile[id]) s_level->setDataNoUpdate(x, y, z, data);
		k.push_back(cellKey(x, y, z));
	}
	s_from = NULL;
	for (unsigned i = 0; i < k.size(); ++i) {
		const int x = k[i] >> 17, y = k[i] & 127, z = k[i] >> 7 & 1023;
		s_level->sendTileUpdated(x, y, z);
		if (s_mode == HOST) s_level->updateNeighborsAt(x, y, z, s_level->getTile(x, y, z));
	}
}

static void takeBox(CompoundTag* t) {
	const int x = t->getInt("x"), y = t->getInt("y"), z = t->getInt("z");
	if (y < 0 || y > 127 || !s_level->hasChunk(x >> 4, z >> 4) || !Tile::isEntityTile[s_level->getTile(x, y, z)]) return;
	TileEntity* te = s_level->getTileEntity(x, y, z);
	if (te) te->load(t);
	else if ((te = TileEntity::loadStatic(t))) s_level->setTileEntity(x, y, z, te);
	if (!te) return;
	if (s_mode == HOST) { te->setChanged(); }
	else s_boxes[cellKey(x, y, z)] = boxHash(te);
	s_level->setTilesDirty(x, y, z, x, y, z);
}

/// Looks into a few chests, furnaces and so on each tick, and more often into the ones that somebody has open
static void sendBoxes() {
	const TileEntityList& all = s_level->tileEntities;
	std::vector<TileEntity*> now;
	for (unsigned i = s_ticks % 20; i < all.size(); i += 20) if (!all[i]->isRemoved()) now.push_back(all[i]);
	for (unsigned i = 0; i < s_peers.size(); ++i) if (s_peers[i]->watchFor > 0) {
		--s_peers[i]->watchFor;
		if (s_ticks & 1) for (unsigned k = 0; k < s_peers[i]->watching.size(); ++k) if (TileEntity* te = boxAt(s_peers[i]->watching[k])) now.push_back(te);
	}
	for (unsigned i = 0; i < now.size(); ++i) {
		TileEntity* te = now[i];
		bool any = false;
		for (unsigned k = 0; k < s_peers.size() && !any; ++k) any = s_peers[k]->state == Peer::PLAYING && s_peers[k]->has(te->x >> 4, te->z >> 4);
		if (!any || !te->shouldSave()) continue;
		const unsigned h = boxHash(te);
		std::map<int, unsigned>::iterator it = s_boxes.find(cellKey(te->x, te->y, te->z));
		if (it != s_boxes.end() && it->second == h) continue;
		s_boxes[cellKey(te->x, te->y, te->z)] = h;
		for (unsigned k = 0; k < s_peers.size(); ++k) if (s_peers[k]->state == Peer::PLAYING && s_peers[k]->has(te->x >> 4, te->z >> 4)) { Out o(BOX); writeBox(o, te, s_peers[k]->seq); s_peers[k]->say(o); }
	}
}

// ---------------------------------------------------------------- chunks

static void sendChunk(Peer* p, LevelChunk* c) {
	static std::vector<unsigned char> b;
	static unsigned char flat[CHUNK_BLOCK_COUNT];
	b.clear();
	c->getBlockSections().copyOut(flat); packRuns(flat, CHUNK_BLOCK_COUNT, b);
	c->data.copyOut(flat);               packRuns(flat, CHUNK_BLOCK_COUNT / 2, b);
	c->skyLight.copyOut(flat);           packRuns(flat, CHUNK_BLOCK_COUNT / 2, b);
	c->blockLight.copyOut(flat);         packRuns(flat, CHUNK_BLOCK_COUNT / 2, b);
	packRuns(c->biomes, CHUNK_COLUMNS, b);
	Out o(CHUNK);
	o.u16(c->x).u16(c->z).raw(&b[0], b.size());
	std::vector<TileEntity*> boxes;
	for (unsigned i = 0; i < s_level->tileEntities.size(); ++i) { TileEntity* te = s_level->tileEntities[i]; if (te->x >> 4 == c->x && te->z >> 4 == c->z && !te->isRemoved() && te->shouldSave()) boxes.push_back(te); }
	o.u16(boxes.size());
	for (unsigned i = 0; i < boxes.size(); ++i) writeBox(o, boxes[i], p->seq);
	p->say(o);
	p->held[(c->x & (CHUNK_SLOTS - 1)) + (c->z & (CHUNK_SLOTS - 1)) * CHUNK_SLOTS] = chunkKey(c->x, c->z) + 1;
}

static void sendChunks(Peer* p) {
	if (p->waiting() > 48 * 1024) return;
	const int xc = Mth::floor(p->avatar->pose.x / 16), zc = Mth::floor(p->avatar->pose.z / 16), r = ChunkCache::STREAM_RADIUS;
	ChunkCache* cache = (ChunkCache*)s_level->getChunkSource();
	for (int turn = 0; turn < 2; ++turn) {
		int best = 1 << 30; LevelChunk* c = NULL;
		for (int x = xc - r; x <= xc + r; ++x) for (int z = zc - r; z <= zc + r; ++z) {
			const int d = (x - xc) * (x - xc) + (z - zc) * (z - zc);
			if (d >= best || !ChunkCache::fits(x, z) || p->has(x, z)) continue;
			LevelChunk* k = cache->peek(x, z);
			if (k && (k->terrainPopulated || x == CHUNK_CACHE_WIDTH - 1 || z == CHUNK_CACHE_WIDTH - 1 || p->state == Peer::PLAYING)) { best = d; c = k; }
		}
		if (!c) return;
		sendChunk(p, c);
	}
}

static void takeChunk(In& in) {
	const int x = in.u16(), z = in.u16();
	int n; const unsigned char* d = (const unsigned char*)in.raw(n);
	static unsigned char flat[CHUNK_BLOCK_COUNT * 5 / 2 + CHUNK_COLUMNS];
	if (in.bad || !unpackRuns(d, n, flat, sizeof(flat))) { in.bad = true; return; }
	unsigned char* blocks = new unsigned char[CHUNK_BLOCK_COUNT];
	const unsigned char* p = flat;
	memcpy(blocks, p, CHUNK_BLOCK_COUNT); p += CHUNK_BLOCK_COUNT;
	LevelChunk* c = new LevelChunk(s_level, blocks, x, z);
	c->data.copyIn(p); p += CHUNK_BLOCK_COUNT / 2;
	c->skyLight.copyIn(p); p += CHUNK_BLOCK_COUNT / 2;
	c->blockLight.copyIn(p); p += CHUNK_BLOCK_COUNT / 2;
	memcpy(c->biomes, p, CHUNK_COLUMNS);
	c->seal();
	c->recalcHeightmapOnly();
	c->terrainPopulated = true;
	((ChunkCache*)s_level->getChunkSource())->put(c);
	for (int k = in.u16(); k > 0 && !in.bad; --k) { in.u16(); if (CompoundTag* t = in.tag()) { takeBox(t); drop(t); } }
}

// ---------------------------------------------------------------- creatures and things

struct Aim: public PathfinderMob { static int* of(Entity* e) { return &(((PathfinderMob*)e)->*(&Aim::attackTargetId)); } };
struct Flung: public Throwable { static int* of(Entity* e) { return &(((Throwable*)e)->*(&Flung::ownerId)); } };
static bool thrown(int t) { return t == EntityTypes::IdSnowball || t == EntityTypes::IdThrownEgg || t == EntityTypes::IdEnderPearl || t == EntityTypes::IdPotion || t == EntityTypes::IdXpBottle || t == EntityTypes::IdFishingHook; }
static int* ownerOf(Entity* e) { const int t = e->getEntityTypeId(); return t == EntityTypes::IdArrow ? &((Arrow*)e)->ownerId : thrown(t) ? Flung::of(e) : NULL; }
static int* targetOf(Entity* e) { const int t = e->getEntityTypeId(); return e->isMob() && !e->isPlayer() && t != MobTypes::EnderDragon ? Aim::of(e) : NULL; }

/// All that can be told about it, leaving out what changes by itself
static void look(Out& o, Entity* e, bool whole) {
	CompoundTag t;
	if (whole) e->save(&t); else e->details(&t);
	if (e->isMob()) { t.putShort("HurtTime", 0); t.putShort("DeathTime", 0); t.putShort("AttackTime", 0); for (unsigned i = 0; i < ((Mob*)e)->effectList.size(); ++i) t.putInt("FxT" + std::string(1, (char)('A' + i)), 30000); }
	if (e->isItemEntity() || e->isEntityType(EntityTypes::IdExperienceOrb)) t.putShort("Age", 0);
	o.tag(&t);
	t.deleteChildren();
	RakNet::BitStream bs; RakDataOutput dos(bs);
	if (SynchedEntityData* d = e->getEntityData()) d->packAll(&dos);
	o.raw(bs.GetData(), bs.GetNumberOfBytesUsed());
}

static void takeSynched(In& in, Entity* e) {
	int n; const char* d = in.raw(n);
	SynchedEntityData* data = e ? e->getEntityData() : NULL;
	if (!data || n <= 0) return;
	RakNet::BitStream bs((unsigned char*)d, n, false);
	RakDataInput dis(bs);
	SynchedEntityData::DataList items = SynchedEntityData::unpack(&dis);
	data->assignValues(&items);
	for (unsigned i = 0; i < items.size(); ++i) delete items[i];
}

static void sendEntities(Peer* p) {
	// what is new or gone, a quarter of it each tick
	const EntityList& all = s_level->entities;
	for (unsigned i = s_ticks & 3; i < all.size(); i += 4) {
		Entity* e = all[i];
		if (e->isPlayer() || e->removed || p->known.count(e->entityId) || !p->sees(e->x, e->z, e->isEntityType(MobTypes::EnderDragon) ? 200 : 64)) continue;
		Out o(ADD);
		int* owner = ownerOf(e);
		o.i32(e->entityId).i32(owner ? *owner : 0);
		look(o, e, true);
		p->say(o);
		Known k = { e->x, e->y, e->z, 0, 0, 0, s_ticks, 0, false, e->onGround };
		Out h(0); look(h, e, false); k.hash = hashOf(h.b);
		p->known[e->entityId] = k;
	}
	Out m(MOVES);
	bool any = false;
	for (std::map<int, Known>::iterator it = p->known.begin(); it != p->known.end(); ) {
		Entity* e = s_level->getEntity(it->first);
		if (!e || e->removed || !p->sees(e->x, e->z, e->isEntityType(MobTypes::EnderDragon) ? 220 : 80)) { Out o(GONE); o.i32(it->first); p->say(o); p->known.erase(it++); continue; }
		Known& k = it->second;
		if ((s_ticks + it->first) % 20 == 0 && s_ticks != k.look) {
			Out o(DETAILS); o.i32(e->entityId);
			Out h(0); look(h, e, false);
			k.look = s_ticks;
			const unsigned was = k.hash; k.hash = hashOf(h.b);
			if (was != k.hash) { o.b.append(h.b, 5, std::string::npos); p->say(o); }
		}
		if ((s_ticks & 1) == 0 && !(p->avatar->vehicleId == e->entityId)) {
			const signed char yr = (signed char)(int)floorf(e->yRot * 256 / 360 + 0.5f), xr = (signed char)(int)floorf(e->xRot * 256 / 360 + 0.5f);
			const int* target = targetOf(e);
			const int want = target ? *target : 0;
			const bool fire = e->onFire > 0;
			if (Mth::abs(e->x - k.x) > 0.02f || Mth::abs(e->y - k.y) > 0.02f || Mth::abs(e->z - k.z) > 0.02f || yr != k.yr || xr != k.xr || want != k.target || fire != k.fire || e->onGround != k.ground) {
				k.x = e->x; k.y = e->y; k.z = e->z; k.yr = yr; k.xr = xr; k.target = want; k.fire = fire; k.ground = e->onGround;
				any = true;
				m.i32(e->entityId).f(e->x).f(e->isMob() ? e->y - e->heightOffset : e->y).f(e->z).u8(yr).u8(xr).u8((fire ? 1 : 0) | (e->onGround ? 2 : 0) | (e->isMob() ? 0 : 4) | (want ? 8 : 0));
				if (!e->isMob()) m.f(e->xd).f(e->yd).f(e->zd);
				if (want) m.i32(want);
			}
		}
		++it;
	}
	if (any) { m.i32(0); p->say(m); }
}

static void takeMoves(In& in) {
	while (!in.bad) {
		const int id = in.i32();
		if (!id) break;
		const float x = in.f(), y = in.f(), z = in.f(), yr = in.turn(), xr = in.turn();
		const int bits = in.u8();
		float v[3] = { 0, 0, 0 };
		if (bits & 4) { v[0] = in.f(); v[1] = in.f(); v[2] = in.f(); }
		const int target = bits & 8 ? in.i32() : 0;
		Entity* e = s_level->getEntity(id);
		if (!e || e->isPlayer() || (s_mc->player && s_mc->player->vehicleId == id)) continue;
		e->onGround = (bits & 2) != 0;
		e->onFire = bits & 1 ? 40 : 0;
		e->lerpTo(x, y, z, yr, xr, 3);
		e->xd = v[0]; e->yd = v[1]; e->zd = v[2];
		if (int* t = targetOf(e)) *t = target;
	}
}

static void takeAdd(In& in) {
	const int id = in.i32(), owner = in.i32();
	CompoundTag* t = in.tag();
	Entity* e = t ? EntityFactory::loadEntity(t, s_level) : NULL;
	drop(t);
	takeSynched(in, e);
	if (!e) return;
	e->entityId = id;
	if (int* o = ownerOf(e)) *o = owner;
	s_adding = true; s_level->addEntity(e); s_adding = false;
}

static void setDetails(Entity* e, CompoundTag* t) {
	Mob* m = e->isMob() ? (Mob*)e : NULL;
	const float x = e->x, y = e->y, z = e->z;
	const int hurt = m ? m->hurtTime : 0, death = m ? m->deathTime : 0;
	e->setDetails(t);
	if (m) { m->hurtTime = hurt; m->deathTime = death; }
	if (s_mc->player && s_mc->player->vehicleId == e->entityId) e->setRider(s_mc->player->entityId);
	e->setPos(x, y, z);
}

// ---------------------------------------------------------------- players

static void write(Pose& p, Player* q) {
	p.x = q->x; p.y = q->bb.y0; p.z = q->z; p.yr = q->yRot; p.xr = q->xRot;
	p.flags = (q->isSneaking() ? Pose::SNEAK : 0) | (q->sprinting ? Pose::SPRINT : 0) | (q->onGround ? Pose::GROUND : 0) | (q->isUsingItem() ? Pose::USING : 0) | (q->gliding ? Pose::GLIDE : 0) | (q->isSleeping() ? Pose::SLEEP : 0)
		| (q->abilities.instabuild ? Pose::INSTABUILD : 0) | (q->abilities.invulnerable ? Pose::SAFE : 0) | (q->abilities.flying ? Pose::FLY : 0) | (q->abilities.mayfly ? Pose::MAYFLY : 0) | (q->onFire > 0 ? Pose::FIRE : 0) | (q->effect(MobEffect::INVISIBLE) ? Pose::UNSEEN : 0);
	p.health = Mth::clamp(q->health, 0, 255); p.vehicle = q->vehicleId; p.swings = s_swings & 255;
	p.bx = q->bedPosition.x; p.by = q->bedPosition.y; p.bz = q->bedPosition.z;
}
static const ItemInstance* worn(Player* p, int i) { return i == 0 ? p->inventory->getSelected() : i == 5 ? p->offHand() : p->getArmor(i - 1); }

bool Avatar::hurt(Entity* source, int dmg) {
	if (!peer || abilities.invulnerable || health <= 0) return false;
	Out o(HURT);
	o.i32(source ? source->entityId : 0).f(source ? source->x : x).f(source ? source->z : z).i32(dmg).u8(hurtKind).u8(bypassArmor);
	peer->say(o);
	return true;
}
void Avatar::displayClientMessage(const std::string& s) { if (peer) { Out o(TEXT); o.s(s); peer->say(o); } }

void Avatar::sleep() {
	const bool want = (pose.flags & Pose::SLEEP) != 0;
	if (want == isSleeping()) return;
	if (!want) { Player::stopSleepInBed(false, true, true); return; }
	if (!peer) { Player::startSleepInBed(pose.bx, pose.by, pose.bz); return; }
	if (s_ticks < peer->wokenAt) return; // told to get up, and hasn't heard yet
	if (Player::startSleepInBed(pose.bx, pose.by, pose.bz) != BedSleepingResult::OK) { Out o(WAKE); peer->say(o); peer->wokenAt = s_ticks + 40; }
}

void Avatar::tick() {
	++tickCount;
	oAttackAnim = attackAnim; oTilt = tilt; animStepO = animStep; walkDistO = walkDist; oBob = bob;
	xo = x; yo = y; zo = z; yBodyRotO = yBodyRot; yRotO = yRot; xRotO = xRot;
	if (hurtTime > 0) --hurtTime;
	if (attackTime > 0) --attackTime;
	if (invulnerableTime > 0) --invulnerableTime;
	if (takeXpDelay > 0) --takeXpDelay;
	health = pose.health;
	if (health <= 0) deathTime = Mth::Min(deathTime + 1, 20); else deathTime = 0;
	for (unsigned i = 0; i < effectList.size(); ++i) if (--effectList[i].ticks <= 0) effectList.erase(effectList.begin() + i--);

	if (peer) { // what the world has done to him goes to him
		if (!vehicleId && !isSleeping() && (Mth::abs(x - px) > 0.01f || Mth::abs(y - py) > 0.01f || Mth::abs(z - pz) > 0.01f)) { Out o(TELEPORT); o.i32(++peer->tele).f(x).f(y - heightOffset).f(z); peer->say(o); px = x; py = y; pz = z; }
		if (Mth::abs(xd) + Mth::abs(yd) + Mth::abs(zd) > 0.001f || (onFire > 0 && !(pose.flags & Pose::FIRE))) { Out o(PUSH); o.f(xd).f(yd).f(zd).u16(Mth::Max(0, onFire)); peer->say(o); }
		if (xpTotal || xpLevel) { Out o(XP); o.i32(xpTotal); peer->say(o); xpTotal = xpLevel = 0; xpProgress = 0; }
	}
	xd = yd = zd = 0; fallDistance = 0;
	onFire = pose.flags & Pose::FIRE ? 20 : 0;
	onGround = (pose.flags & Pose::GROUND) != 0;
	sneaking = (pose.flags & Pose::SNEAK) != 0; sprinting = (pose.flags & Pose::SPRINT) != 0; gliding = (pose.flags & Pose::GLIDE) != 0;
	abilities.instabuild = (pose.flags & Pose::INSTABUILD) != 0; abilities.invulnerable = (pose.flags & Pose::SAFE) != 0; abilities.flying = (pose.flags & Pose::FLY) != 0;
	invisible = (pose.flags & Pose::UNSEEN) != 0;

	sleep();
	if (isSleeping()) { sleepCounter = Mth::Min((int)sleepCounter + 1, (int)SLEEP_DURATION); px = x; py = y; pz = z; return; }

	Entity* seat = vehicleId ? level->getEntity(vehicleId) : NULL;
	yRot = pose.yr; xRot = pose.xr;
	if (seat && peer) {
		if (!seat->isEntityType(EntityTypes::IdMinecart) && pose.vehicle == vehicleId) { // he steers it on his own console
			const float feet = seat->bb.y0 - seat->y;
			seat->setPos(pose.x, pose.y - feet, pose.z); seat->xd = seat->yd = seat->zd = 0;
			seat->yRot = pose.yr;
		}
		sitOn(seat);
	} else if (seat) sitOn(seat);
	else if (!peer || peer->tele == peer->teleSeen) setPos(pose.x, pose.y + heightOffset, pose.z);
	if (seat) { px = x; py = y; pz = z; }
	else if (!peer || peer->tele == peer->teleSeen) { px = x; py = y; pz = z; }

	updateAttackAnim();
	updateWalkAnim();
	const float dx = x - xo, dz = z - zo, far_ = Mth::sqrt(dx * dx + dz * dz);
	bob += ((onGround && health > 0 ? Mth::Min(far_, 0.1f) : 0) - bob) * 0.4f;
	walkDist += far_ * 0.6f;
	oRun = run; run += ((far_ > 0.05f && onGround ? 1 : 0) - run) * 0.3f;
	float to = far_ > 0.05f ? Mth::atan2(dz, dx) * Mth::RADDEG - 90 : yBodyRot;
	if (attackAnim > 0) to = yRot;
	#define WRAP(v) { while (v < -180) v += 360; while (v >= 180) v -= 360; }
	float d = to - yBodyRot; WRAP(d);
	yBodyRot += d * 0.3f;
	float head = yRot - yBodyRot; WRAP(head);
	head = Mth::clamp(head, -75.0f, 75.0f);
	yBodyRot = yRot - head;
	if (head * head > 2500) yBodyRot += head * 0.2f;
	d = yRot - yRotO; WRAP(d); yRotO = yRot - d;
	d = yBodyRot - yBodyRotO; WRAP(d); yBodyRotO = yBodyRot - d;
	#undef WRAP

	const bool use = (pose.flags & Pose::USING) != 0;
	ItemInstance* it = inventory->getSelected();
	if (use && !isUsingItem() && it && !it->isNull()) { useItem = *it; useItemDuration = it->getUseDuration(); }
	else if (!use && isUsingItem()) { useItem.setNull(); useItemDuration = 0; }
	else if (use && useItemDuration > 1) --useItemDuration;

	if (peer && health > 0) { // things on the ground
		EntityList near = level->getEntities(this, bb.grow(1, 0, 1));
		for (unsigned i = 0; i < near.size(); ++i) if (!near[i]->removed) near[i]->playerTouch(this);
	}
}

static Player* playerOf(int id) { for (unsigned i = 0; i < s_level->players.size(); ++i) if (s_level->players[i]->entityId == id) return s_level->players[i]; return NULL; }

static void sayPlayer(Out& o, Player* q) {
	Pose p; write(p, q);
	int skin = s_mc->options.skin;
	for (unsigned i = 0; i < s_peers.size(); ++i) if (s_peers[i]->avatar == q) { p = s_peers[i]->avatar->pose; skin = s_peers[i]->skin; }
	o.i32(q->entityId).s(q->name).u8(skin);
	p.write(o);
}

static void sendPlayers() {
	for (unsigned i = 0; i < s_level->players.size(); ++i) {
		Player* q = s_level->players[i];
		Peer* his = NULL;
		for (unsigned k = 0; k < s_peers.size(); ++k) if (s_peers[k]->avatar == q) his = s_peers[k];
		if (his && his->state != Peer::PLAYING) continue;
		if (!his && q != s_mc->player) continue;
		Pose p;
		if (his) p = his->avatar->pose; else write(p, q);
		p.vehicle = q->vehicleId;
		Out o(PLAYER_POSE); o.i32(q->entityId); p.write(o);
		toAll(o, his);
		std::vector<ItemInstance>& w = s_wornBy[q->entityId];
		if (w.empty()) { w.resize(WORN); for (int k = 0; k < WORN; ++k) w[k].setNull(); }
		for (int k = 0; k < WORN; ++k) {
			const ItemInstance* it = worn(q, k);
			if (same(it, &w[k])) continue;
			if (it) w[k] = *it; else w[k].setNull();
			Out e(WEAR); e.i32(q->entityId).u8(k).item(it);
			toAll(e, his);
		}
	}
}

/// Both sides keep the other's idea of what a guest carries; whoever changes something says so
static ItemInstance* slotOf(Player* p, int i) { return i < SLOTS ? (i < Inventory::MAX_SELECTION_SIZE ? NULL : p->inventory->getItem(i)) : i < SLOTS + 4 ? p->getArmor(i - SLOTS) : p->offHand(); }
static void sendSlots(Peer* to, Player* p, ItemInstance* seen) {
	for (int i = Inventory::MAX_SELECTION_SIZE; i < SLOTS + 5; ++i) {
		const ItemInstance* it = slotOf(p, i);
		if (same(it, &seen[i])) continue;
		if (it) seen[i] = *it; else seen[i].setNull();
		Out o(SLOT); o.u8(i).item(it);
		to->say(o);
	}
}
static void takeSlot(In& in, Player* p, ItemInstance* seen) {
	const int i = in.u8();
	ItemInstance it = in.item();
	if (in.bad || i < Inventory::MAX_SELECTION_SIZE || i >= SLOTS + 5) return;
	seen[i] = it;
	if (i < SLOTS) { if (it.isNull()) p->inventory->clearSlot(i); else p->inventory->setItem(i, &it); }
	else if (i < SLOTS + 4) p->setArmor(i - SLOTS, it.isNull() ? NULL : &it);
	else p->setOffHand(it);
}

// ---------------------------------------------------------------- guests coming in

static std::string guestFile(const std::string& name) {
	std::string f;
	for (unsigned i = 0; i < name.size() && f.size() < 24; ++i) f += isalnum((unsigned char)name[i]) ? name[i] : '-';
	return s_level->getLevelStorage()->folder() + "/guest_" + f + ".dat";
}
static CompoundTag* loadGuest(const std::string& name) {
	FILE* f = fopen(guestFile(name).c_str(), "rb");
	if (!f) return NULL;
	std::string b; char buf[1024]; int n;
	while ((n = fread(buf, 1, sizeof(buf), f)) > 0) b.append(buf, n);
	fclose(f);
	RakNet::BitStream bs((unsigned char*)b.data(), b.size(), false);
	RakDataInput dis(bs);
	return b.size() > 4 ? NbtIo::read(&dis) : NULL;
}
static void keepGuest(const std::string& name, const char* d, int n) {
	FILE* f = fopen(guestFile(name).c_str(), "wb");
	if (!f) return;
	fwrite(d, 1, n, f);
	fclose(f);
}

/// Sends him the world as it is where he goes in
static void startGuest(Peer* p, bool travelling) {
	Player* me = s_mc->player;
	float x = me->x, y = me->bb.y0, z = me->z;
	CompoundTag* own = travelling ? NULL : loadGuest(p->name);
	if (own && own->getInt("Dimension") == s_level->dimension->id && own->contains("Pos", Tag::TAG_List)) {
		ListTag* pos = own->getList("Pos");
		const float px = pos->getFloat(0), pz = pos->getFloat(2);
		if (s_level->hasChunk(Mth::floor(px) >> 4, Mth::floor(pz) >> 4) && ChunkCache::fits(Mth::floor(px) >> 4, Mth::floor(pz) >> 4)) { x = px; y = pos->getFloat(1) - 1.62f; z = pz; }
	}
	Avatar* a = new Avatar(s_level, p);
	a->name = p->name; a->skin = p->skin; a->dimension = s_level->dimension->id;
	Pose q; memset(&q, 0, sizeof(q)); q.x = x; q.y = y; q.z = z; q.health = 20;
	a->put(q);
	p->avatar = a; p->entity = a->entityId; p->tele = p->teleSeen = p->rideSaid = 0; p->rideTaken = false;
	p->known.clear(); p->sent.clear(); memset(p->held, 0, sizeof(p->held));
	for (int i = 0; i < SLOTS + 5; ++i) p->slots[i].setNull();
	CompoundTag* world = s_level->getLevelData()->createTag();
	if (own) { world->putCompound("Player", own); }
	Out o(START);
	o.u8(travelling).u8(s_level->dimension->id).i32(a->entityId).f(x).f(y).f(z).tag(world);
	drop(world);
	p->state = Peer::LOADING;
	p->say(o);
}

static void greet(Peer* p, In& in) {
	const int version = in.u8();
	std::string name = in.s();
	p->skin = in.u8();
	const char* no = version != VERSION ? "That console has a different version of the game." : guests() >= GUESTS ? "The game is full." : NULL;
	if (no || in.bad) { Out o(NO); o.s(no ? no : "The two consoles don't understand each other."); p->say(o); flush(p, 0.3f); p->state = Peer::DEAD; return; }
	if (name.empty()) name = "Player";
	for (int n = 2; ; ++n) {
		bool taken = name == s_mc->user->name;
		for (unsigned i = 0; i < s_peers.size(); ++i) taken = taken || (s_peers[i] != p && s_peers[i]->name == name);
		if (!taken) break;
		char s[8]; sprintf(s, " %d", n);
		name = name.substr(0, name.rfind(' ') == std::string::npos || n == 2 ? name.size() : name.rfind(' ')) + s;
	}
	p->name = name;
	p->state = Peer::WAITING;
}

static void tell(const std::string& s, Peer* but = NULL) { s_mc->gui.displayClientMessage(s); Out o(TEXT); o.s(s); toAll(o, but); }

static void letIn(Peer* p) {
	Avatar* a = p->avatar;
	p->state = Peer::PLAYING;
	{ Net n; s_level->addEntity(a); }
	for (unsigned i = 0; i < s_level->players.size(); ++i) {
		Player* q = s_level->players[i];
		if (q == a || (q != s_mc->player && !((Avatar*)q)->peer)) continue;
		Out o(PLAYER); sayPlayer(o, q); p->say(o);
		for (int k = 0; k < WORN; ++k) if (const ItemInstance* it = worn(q, k)) if (!it->isNull()) { Out w(WEAR); w.i32(q->entityId).u8(k).item(it); p->say(w); }
	}
	Out o(PLAYER); sayPlayer(o, a); toAll(o, p);
	tell(p->name + " joined the game", NULL);
}

static void moveMe(float x, float y, float z);

void levelReady(Minecraft* mc) {
	s_mc = mc;
	s_level = mc->level;
	if (s_mode == HOST) {
		s_level->linked = true;
		for (unsigned i = 0; i < s_peers.size(); ++i) if (s_peers[i]->state == Peer::WAITING) startGuest(s_peers[i], s_peers[i]->entity != 0);
	} else if (s_mode == GUEST) {
		s_level->linked = true;
		Player* p = mc->player;
		moveMe(s_startX, s_startY, s_startZ);
		p->blockPortal();
		for (int i = 0; i < SLOTS + 5; ++i) s_slots[i].setNull();
		Out o(READY); s_peers[0]->say(o);
		sendSlots(s_peers[0], p, s_slots);
		s_news.clear();
	}
}

void levelGone() {
	if (s_mode != HOST) return;
	for (unsigned i = 0; i < s_peers.size(); ++i) {
		Peer* p = s_peers[i];
		if (p->state == Peer::LOADING && p->avatar) delete p->avatar; // not in the level yet
		p->avatar = NULL;
		if (p->state == Peer::LOADING || p->state == Peer::PLAYING) p->state = Peer::WAITING;
	}
	forgetWorld();
}

// ---------------------------------------------------------------- a guest's world

class GuestStorage: public LevelStorage {
public:
	GuestStorage(CompoundTag* t): data(t) {}
	LevelData* prepareLevel(Level*) { return &data; }
	ChunkStorage* createChunkStorage(Dimension*) { return NULL; }
	void saveLevelData(LevelData&, std::vector<Player*>*) {}
	void closeAll() {}
	LevelData data;
};

class GuestLevel: public Level {
public:
	GuestLevel(LevelStorage* s, const std::string& name, const LevelSettings& settings, Dimension* dim): Level(s, name, settings, SharedConstants::GeneratorVersion, dim) {
		guest = linked = true;
		((ChunkCache*)getChunkSource())->remote = true;
	}
};

static void enter() {
	In in(s_start.data(), s_start.size());
	in.u8();
	const bool travelling = in.u8() != 0;
	const int dim = in.u8();
	s_myId = in.i32();
	const float x = in.f(), y = in.f(), z = in.f();
	CompoundTag* world = in.tag();
	s_start.clear();
	if (!world) { breakOff("The world did not arrive in one piece."); return; }
	CompoundTag* me = NULL;
	if (travelling && s_mc->player) { me = new CompoundTag(); s_mc->player->saveWithoutId(me); }
	else if (world->contains("Player", Tag::TAG_Compound)) me = (CompoundTag*)world->getCompound("Player")->copy();
	const bool known = me != NULL;
	if (!me) { // first time here: what a new player has
		me = new CompoundTag();
	}
	forgetWorld();
	s_mc->dropLevel();
	if (known) {
		ListTag* pos = new ListTag();
		pos->add(new FloatTag("", x)); pos->add(new FloatTag("", y + 1.62f)); pos->add(new FloatTag("", z));
		me->put("Pos", pos);
		me->putInt("Dimension", dim);
		me->putBoolean("Sleeping", false);
		if (me->getShort("Health") <= 0) me->putShort("Health", 20);
		world->putCompound("Player", me);
	}
	GuestStorage* storage = new GuestStorage(world);
	if (!known) storage->data.setLoadedPlayerTag(NULL);
	const std::string name = storage->data.getLevelName();
	const LevelSettings settings(storage->data.getSeed(), storage->data.getGameType(), storage->data.getRules());
	drop(world);
	if (!known) delete me;
	Dimension* d = dim == Dimension::NORMAL ? Dimension::getNew(Dimension::NORMAL_DAYCYCLE) : Dimension::getNew(dim);
	s_level = new GuestLevel(storage, name, settings, d);
	s_level->getLevelData()->setSpawn((int)x, (int)y, (int)z);
	s_startX = x; s_startY = y; s_startZ = z; s_teleSeen = 0;
	s_wantChunks = chunkKey(Mth::floor(x) >> 4, Mth::floor(z) >> 4);
	s_startedAt = getTimeS();
	s_mc->takeLevel(s_level);
}

int landed() {
	if (!s_level || s_peers.empty() || s_peers[0]->state == Peer::DEAD || getTimeS() - s_startedAt > 30) return 100;
	ChunkCache* c = (ChunkCache*)s_level->getChunkSource();
	int have = 0, all = 0;
	for (int x = -3; x <= 3; ++x) for (int z = -3; z <= 3; ++z) {
		const int xc = (s_wantChunks >> 8) + x, zc = (s_wantChunks & 255) + z;
		if (!ChunkCache::fits(xc, zc)) continue;
		++all; have += c->peek(xc, zc) != NULL;
	}
	return have * 100 / Mth::Max(1, all);
}

static void moveMe(float x, float y, float z) {
	Player* p = s_mc->player;
	if (p->vehicleId) p->stopRiding();
	p->setPos(x, y + p->heightOffset, z);
	p->xo = p->xOld = p->x; p->yo = p->yOld = p->y; p->zo = p->zOld = p->z;
	p->xd = p->yd = p->zd = 0; p->fallDistance = 0;
}
// ---------------------------------------------------------------- messages

/// What both sides do the same way
static bool common(int kind, In& in, Player* who, ItemInstance* seen) {
	switch (kind) {
	case CELLS: takeCells(in); return true;
	case SLOT: if (who) takeSlot(in, who, seen); return true;
	case SOUND: {
		const std::string n = in.s(); const float x = in.f(), y = in.f(), z = in.f(), v = in.f(), p = in.f();
		if (!in.bad) s_level->playSound(x, y, z, n, v, p);
		return true; }
	case LEVEL_EVENT: { const int t = in.i32(), x = in.i32(), y = in.i32(), z = in.i32(), d = in.i32(); if (!in.bad) s_level->levelEvent(NULL, t, x, y, z, d); return true; }
	case TILE_EVENT: { const int x = in.i32(), y = in.i32(), z = in.i32(), a = in.i32(), b = in.i32(); if (!in.bad && s_level->hasChunk(x >> 4, z >> 4)) s_level->tileEvent(x, y, z, a, b); return true; }
	case BROKE: { // splinters, and the sound of it
		const int x = in.i32(), y = in.i32(), z = in.i32(), id = in.u8(), data = in.u8();
		if (in.bad || !Tile::tiles[id]) return true;
		if (s_mode == HOST) { Out o(BROKE); o.i32(x).i32(y).i32(z).u8(id).u8(data); toAll(o, s_from, (float)x, (float)z, 40); }
		for (unsigned i = 0; i < s_level->players.size(); ++i) if (s_level->players[i] == s_mc->player && s_mc->player->distanceToSqr(x + 0.5f, y + 0.5f, z + 0.5f) < 1600) s_mc->breakSeen(x, y, z, id, data);
		return true; }
	default: return false;
	}
}

static void asHost(Peer* p, int kind, In& in) {
	if (kind == HELLO && p->state == Peer::CALLED) { greet(p, in); if (p->state == Peer::WAITING && s_level) startGuest(p, false); return; }
	if (kind == BYE) { p->state = Peer::DEAD; return; }
	if (kind == ME) { int n; const char* d = in.raw(n); if (s_level && n > 0) keepGuest(p->name, d, n); return; }
	Avatar* a = p->avatar;
	if (!s_level || !a) return;
	if (kind == READY && p->state == Peer::LOADING) { letIn(p); return; }
	if (p->state != Peer::PLAYING) return;
	if (common(kind, in, a, p->slots)) return;
	if (kind != EVENT) s_from = NULL; // what comes of the rest is news to him too
	switch (kind) {
	case POSE: {
		Pose q; q.read(in);
		const int slot = in.u8(), seen = in.i32();
		if (in.bad) break;
		p->teleSeen = seen;
		a->inventory->selected = Mth::clamp(slot, 0, Inventory::MAX_SELECTION_SIZE - 1);
		if (p->rideTaken && a->vehicleId && q.vehicle != a->vehicleId) { a->stopRiding(); p->rideSaid = 0; p->rideTaken = false; a->px = a->x; a->py = a->y; a->pz = a->z; }
		else if (a->vehicleId && q.vehicle == a->vehicleId) p->rideTaken = true;
		a->put(q);
		break; }
	case BOX: { p->seq = in.u16(); if (CompoundTag* t = in.tag()) { takeBox(t); drop(t); } break; }
	case WATCH: { p->watching.clear(); for (int n = in.u8(); n > 0; --n) p->watching.push_back(in.i32()); p->watchFor = 60; break; }
	case THING: {
		const int owner = in.i32(), wait = in.u8(); const float xd = in.f(), yd = in.f(), zd = in.f();
		CompoundTag* t = in.tag();
		Entity* e = t ? EntityFactory::loadEntity(t, s_level) : NULL;
		drop(t);
		if (!e) break;
		e->xd = xd; e->yd = yd; e->zd = zd;
		if (e->isItemEntity()) ((ItemEntity*)e)->throwTime = wait;
		if (int* o = ownerOf(e)) *o = owner;
		s_level->addEntity(e);
		break; }
	case DETAILS: { const int id = in.i32(); CompoundTag* t = in.tag(); Entity* e = s_level->getEntity(id); if (t && e && !e->isPlayer()) setDetails(e, t); drop(t); break; }
	case ATTACK: if (Entity* e = s_level->getEntity(in.i32())) { a->aimDirection = a->getViewVector(1); if (e != a) a->attack(e); } break;
	case TOUCH: if (Entity* e = s_level->getEntity(in.i32())) if (e != a) a->interact(e); break;
	case USE: {
		ItemInstance* it = a->inventory->getSelected();
		if (!it || it->isNull()) break;
		a->aimDirection = a->getViewVector(1);
		ItemInstance keep = *it;
		it->use(s_level, a);
		if (a->abilities.instabuild) a->inventory->setItem(Inventory::MAX_SELECTION_SIZE + a->inventory->selected, &keep);
		else if (it->count <= 0) a->inventory->clearSlot(a->inventory->selected);
		break; }
	case SHOOT: a->shoot(in.i32()); break;
	case HURT_THEM: { const int id = in.i32(), dmg = in.i32(); Entity* e = s_level->getEntity(id); if (e && e != a) e->hurt(a, dmg); break; }
	case BOOM: { const float x = in.f(), y = in.f(), z = in.f(), r = in.f(); const bool fire = in.u8() != 0; if (!in.bad && r <= 8) s_level->explode(NULL, x, y, z, r, fire); break; }
	case EVENT: { const int e = in.u8(); a->handleEntityEvent((char)e); Out o(EVENT); o.i32(a->entityId).u8(e); toAll(o, p); break; }
	default: break;
	}
}

static void asGuest(int kind, In& in) {
	if (kind == NO) { breakOff(in.s()); return; }
	if (kind == BYE) { breakOff("The host has left the game."); return; }
	if (!s_level) return;
	if (kind == CHUNK) { takeChunk(in); return; }
	Player* me = s_mc->player;
	const bool going = me && s_mc->level == s_level && s_mc->isLevelGenerated();
	if (kind == CELLS) { takeCells(in); return; }
	if (!going) return;
	if (common(kind, in, me, s_slots)) return;
	switch (kind) {
	case BOX: {
		const int seq = in.u16();
		CompoundTag* t = in.tag();
		if (!t) break;
		std::map<int, int>::iterator it = s_edits.find(cellKey(t->getInt("x"), t->getInt("y"), t->getInt("z")));
		if (it == s_edits.end() || (short)(seq - it->second) >= 0) takeBox(t);
		drop(t);
		break; }
	case ADD: takeAdd(in); break;
	case MOVES: takeMoves(in); break;
	case GONE: if (Entity* e = s_level->getEntity(in.i32())) if (!e->isPlayer() && !(e->isMob() && ((Mob*)e)->health <= 0)) { if (me->vehicleId == e->entityId) me->stopRiding(); s_level->removeEntity(e); } break;
	case DETAILS: { const int id = in.i32(); CompoundTag* t = in.tag(); Entity* e = s_level->getEntity(id); if (t && e && !e->isPlayer() && !(id == s_watchEntity && s_watchFor > 0)) { setDetails(e, t); takeSynched(in, e); } drop(t); break; }
	case EVENT: { const int id = in.i32(), v = in.u8(); if (Entity* e = s_level->getEntity(id)) if (e != me) e->handleEntityEvent((char)v); break; }
	case PLAYER: {
		const int id = in.i32(); const std::string name = in.s(); const int skin = in.u8();
		Pose p; p.read(in);
		if (in.bad || id == s_myId) break;
		Avatar* a = new Avatar(s_level, NULL);
		a->entityId = id; a->name = name; a->skin = skin;
		a->put(p);
		s_adding = true; s_level->addEntity(a); s_adding = false;
		break; }
	case PLAYER_POSE: {
		const int id = in.i32(); Pose p; p.read(in);
		Player* q = playerOf(id);
		if (in.bad || !q || q == me) break;
		((Avatar*)q)->put(p);
		q->vehicleId = p.vehicle;
		break; }
	case PLAYER_GONE: { Player* q = playerOf(in.i32()); if (q && q != me) { q->reallyRemoveIfPlayer = true; s_level->removeEntity(q); } break; }
	case WEAR: {
		const int id = in.i32(), slot = in.u8(); ItemInstance it = in.item();
		Player* q = playerOf(id);
		if (in.bad || !q || q == me) break;
		if (slot == 0) { q->inventory->selected = 0; if (it.isNull()) q->inventory->clearSlot(Inventory::MAX_SELECTION_SIZE); else q->inventory->setItem(Inventory::MAX_SELECTION_SIZE, &it); }
		else if (slot < 5) q->setArmor(slot - 1, it.isNull() ? NULL : &it);
		else q->setOffHand(it);
		break; }
	case HURT: {
		const int id = in.i32(); in.f(); in.f(); const int dmg = in.i32(), how = in.u8(); const bool through = in.u8() != 0;
		if (in.bad) break;
		Entity* e = id ? s_level->getEntity(id) : NULL;
		s_net = false; // this happens to him, not to the copy
		Mob::hurtKind = how; me->bypassArmor = through;
		me->hurt(e, dmg);
		Mob::hurtKind = Mob::HURT_PLAIN; me->bypassArmor = false;
		s_net = true;
		break; }
	case EFFECT: { const int id = in.u8(), ticks = in.i32(), l = in.u8(); if (!in.bad && !me->abilities.invulnerable) me->addEffect(id, ticks, l); break; }
	case XP: { s_net = false; me->giveExperience(in.i32()); s_net = true; break; }
	case PUSH: { const float x = in.f(), y = in.f(), z = in.f(); const int fire = in.u16(); if (me->abilities.flying) break; me->xd += x; me->yd += y; me->zd += z; if (fire > me->onFire && !me->abilities.invulnerable) me->onFire = fire; break; }
	case TELEPORT: { s_teleSeen = in.i32(); const float x = in.f(), y = in.f(), z = in.f(); if (!in.bad) moveMe(x, y, z); break; }
	case RIDE: s_rideWanted = in.i32(); if (!s_rideWanted && me->vehicleId) me->stopRiding(); break;
	case WAKE: if (me->isSleeping()) me->stopSleepInBed(false, false, true); break;
	case TEXT: s_mc->gui.displayClientMessage(in.s()); break;
	case BOOM_SEEN: { const float x = in.f(), y = in.f(), z = in.f(), r = in.f(); if (in.bad) break; s_net = false; s_level->isClientSide = true; { Explosion e(s_level, NULL, x, y, z, r); e.finalizeExplosion(); } s_level->isClientSide = false; s_net = true; break; }
	case BOLT: { const float x = in.f(), y = in.f(), z = in.f(); Weather::Bolt& b = s_level->weather.bolts[s_ticks & 3]; b.x = x; b.y = y; b.z = z; b.seed = s_ticks; b.life = 8; s_level->weather.flash = 3; break; }
	case INFO: {
		LevelData* d = s_level->getLevelData();
		d->setTime(in.i32()); const int day = in.i32(); d->setDayTime(day);
		d->weather.rainTime = in.i32(); d->weather.thunderTime = in.i32();
		const int w = in.u8(); d->weather.raining = (w & 1) != 0; d->weather.thundering = (w & 2) != 0;
		s_difficulty = in.u8(); const int rules = in.i32();
		for (int i = 0; i < 24; ++i) d->setRule(i, (rules >> i & 1) != 0);
		break; }
	default: break;
	}
}

static void fall(Peer* p) { // he is gone
	Wire::close(p->socket);
	p->socket = -1;
	p->state = Peer::DEAD;
	if (p->avatar && s_level) {
		const bool in = playerOf(p->avatar->entityId) == p->avatar;
		if (in) { leaveAvatar(p); tell(p->name + " left the game"); }
		else { delete p->avatar; p->avatar = NULL; }
	}
}

void pump(Minecraft* mc) {
	listenForGames();
	if (s_mode == ALONE) return;
	const float now = getTimeS();
	if (s_mode == HOST) {
		if (s_host2) { openDoor(); return; }
		shout();
		for (int s; s_listen >= 0 && (s = Wire::accept(s_listen)) >= 0; ) s_peers.push_back(new Peer(s));
		for (unsigned i = 0; i < s_peers.size(); ++i) {
			Peer* p = s_peers[i];
			bool good = p->state != Peer::DEAD && p->flow() && now - p->heard < (p->state == Peer::CALLED ? 5 : 20);
			// a world that is being made is not to be touched
			if (good && !mc->isMakingLevel()) {
				In in(NULL, 0);
				while (p->state != Peer::DEAD && p->next(in)) { s_from = p; { Net n; asHost(p, in.u8(), in); } s_from = NULL; p->take(); }
				good = p->state != Peer::DEAD;
			}
			if (good) continue;
			fall(p);
			s_peers.erase(s_peers.begin() + i--);
			delete p;
		}
		return;
	}
	if (s_peers.empty() || s_peers[0]->state == Peer::DEAD) return;
	Peer* p = s_peers[0];
	if (s_ringing) {
		const int r = Wire::through(p->socket);
		if (r < 0 || (r == 0 && now - s_rang > 6)) { breakOff("Could not reach that console."); return; }
		if (!r) return;
		s_ringing = false; p->state = Peer::PLAYING; p->heard = now;
		Out o(HELLO); o.u8(VERSION).s(mc->user->name).u8(mc->options.skin);
		p->say(o);
	}
	if (!p->flow()) { breakOff("The connection to the host was lost."); return; }
	if (now - p->heard > 20 && s_start.empty()) { breakOff("The host does not answer any more."); return; }
	if (!s_start.empty()) { if (mc->mayLeaveLevel()) enter(); return; }
	In in(NULL, 0);
	while (s_mode == GUEST && !s_peers.empty() && p->state != Peer::DEAD && p->next(in)) {
		if (*in.p == START) { s_start.assign(in.p, in.end - in.p); p->take(); if (mc->mayLeaveLevel()) enter(); return; }
		Net n;
		const int kind = in.u8();
		asGuest(kind, in);
		if (s_peers.empty() || p->state == Peer::DEAD) return;
		p->take();
	}
}

// ---------------------------------------------------------------- every tick

static void hostTick() {
	for (unsigned i = 0; i < s_peers.size(); ++i) {
		Peer* p = s_peers[i];
		if (!p->avatar || (p->state != Peer::LOADING && p->state != Peer::PLAYING)) continue;
		sendChunks(p);
	}
	sendCells();
	if (!guests()) return;
	sendBoxes();
	sendPlayers();
	for (unsigned i = 0; i < s_peers.size(); ++i) {
		Peer* p = s_peers[i];
		if (p->state != Peer::PLAYING) continue;
		sendEntities(p);
		sendSlots(p, p->avatar, p->slots);
		Avatar* a = p->avatar;
		if (a->vehicleId != p->rideSaid) { p->rideSaid = a->vehicleId; p->rideTaken = false; Out o(RIDE); o.i32(a->vehicleId); p->say(o); }
		if ((a->pose.flags & Pose::SLEEP) && !a->isSleeping() && s_ticks >= p->wokenAt) { Out o(WAKE); p->say(o); p->wokenAt = s_ticks + 40; }
		// out of the land this console has in memory
		if (!s_level->hasChunk(Mth::floor(a->pose.x) >> 4, Mth::floor(a->pose.z) >> 4)) {
			if (++p->away > 40 && s_mc->player && s_mc->player->health > 0) {
				p->away = 0;
				Player* me = s_mc->player;
				if (a->vehicleId) a->stopRiding();
				a->setPos(me->x, me->bb.y0 + a->heightOffset, me->z);
				Out o(TEXT); o.s("You were too far away from the host."); p->say(o);
			}
		} else p->away = 0;
		if (s_ticks % 20 == 0) {
			LevelData* d = s_level->getLevelData();
			int rules = 0;
			for (int k = 0; k < 24; ++k) rules |= d->rule(k) << k;
			Out o(INFO); o.i32(d->getTime()).i32(d->getDayTime()).i32(d->weather.rainTime).i32(d->weather.thunderTime).u8((d->weather.raining ? 1 : 0) | (d->weather.thundering ? 2 : 0)).u8(s_level->difficulty).i32(rules);
			p->say(o);
		}
	}
}

static bool hasBox(int id) { return id == 23 || id == 54 || id == 146 || id == 158 || id == 154 || (id >= 219 && id <= 234); }

static void sendWatched() {
	if (s_watchFor <= 0) return;
	if (s_mc->screen) s_watchFor = 10; // as long as it is open, and a moment longer
	--s_watchFor;
	Peer* p = s_peers[0];
	std::set<int> done;
	for (unsigned i = 0; i < s_watch.size(); ++i) {
		if (!done.insert(s_watch[i]).second) continue;
		TileEntity* te = boxAt(s_watch[i]);
		if (!te) continue;
		const unsigned h = boxHash(te);
		std::map<int, unsigned>::iterator it = s_boxes.find(s_watch[i]);
		if (it != s_boxes.end() && it->second == h) continue;
		s_boxes[s_watch[i]] = h;
		s_seq = (s_seq + 1) & 0xffff;
		s_edits[s_watch[i]] = s_seq;
		Out o(BOX); writeBox(o, te, s_seq); p->say(o);
	}
	if (s_watchEntity) if (Entity* e = s_level->getEntity(s_watchEntity)) {
		Out h(0); CompoundTag t; e->details(&t); h.tag(&t); t.deleteChildren();
		const unsigned now = hashOf(h.b);
		if (now != s_entityHash) { if (s_entityHash) { Out o(DETAILS); o.i32(e->entityId); o.b.append(h.b, 5, std::string::npos); p->say(o); } s_entityHash = now; }
	}
	if (s_ticks % 20 == 0) { Out o(WATCH); o.u8(done.size()); for (std::set<int>::iterator it = done.begin(); it != done.end(); ++it) o.i32(*it); p->say(o); }
	if (s_watchFor <= 0) { s_watch.clear(); s_watchEntity = 0; }
}

static void sendMade() {
	for (unsigned i = 0; i < s_ghosts.size(); ++i) {
		Entity* e = s_ghosts[i];
		CompoundTag t;
		if (!e->removed && e->save(&t)) {
			int* owner = ownerOf(e);
			Out o(THING); o.i32(owner ? *owner : 0).u8(e->isItemEntity() ? ((ItemEntity*)e)->throwTime : 0).f(e->xd).f(e->yd).f(e->zd).tag(&t);
			s_peers[0]->say(o);
		}
		t.deleteChildren();
		s_dead.push_back(e);
	}
	s_ghosts.clear();
}

static void guestTick() {
	Peer* p = s_peers[0];
	Player* me = s_mc->player;
	for (unsigned i = 0; i < s_dead.size(); ++i) delete s_dead[i];
	s_dead.clear();
	if (p->state == Peer::DEAD || !me) return;
	if (s_rideWanted) if (Entity* e = s_level->getEntity(s_rideWanted)) { me->startRiding(e); e->setRider(me->entityId); s_rideWanted = 0; }
	sendCells();
	sendMade();
	sendWatched();
	sendSlots(p, me, s_slots);
	Out o(POSE);
	Pose q; write(q, me);
	Entity* seat = me->vehicleId ? s_level->getEntity(me->vehicleId) : NULL;
	if (seat && !seat->isEntityType(EntityTypes::IdMinecart)) { q.x = seat->x; q.y = seat->bb.y0; q.z = seat->z; if (!seat->isMob()) q.yr = seat->yRot; }
	q.write(o);
	o.u8(me->inventory->selected).i32(s_teleSeen);
	p->say(o);
	if (s_ticks % 600 == 599) tellMe();
}

void tick(Minecraft* mc) {
	if (s_mode == ALONE || !s_level || mc->level != s_level) return;
	++s_ticks;
	if (s_mode == HOST) hostTick(); else if (!s_peers.empty()) guestTick();
	for (unsigned i = 0; i < s_peers.size(); ++i) if (s_peers[i]->state != Peer::DEAD && !s_ringing) s_peers[i]->flow(); // at once, not a frame later
}

// ---------------------------------------------------------------- told by the game

bool sound(Level* level, const std::string& name, float x, float y, float z, float volume, float pitch) {
	if (level != s_level) return true;
	if (s_mode == GUEST && !s_net && level->isClientSide) return false; // puppets are heard through the host
	if (s_mode == GUEST && s_net) return true;
	if (s_mode == HOST && !guests()) return true;
	Out o(SOUND); o.s(name).f(x).f(y).f(z).f(volume).f(pitch);
	toAll(o, s_from && s_net ? s_from : NULL, x, z, 16 * Mth::clamp(volume, 1.0f, 12.0f) + 16);
	return true;
}
void levelEvent(Level* level, int type, int x, int y, int z, int data) {
	if (level != s_level || (s_mode == GUEST && (s_net || level->isClientSide)) || type == LevelEvent::ALL_PLAYERS_SLEEPING) return;
	Out o(LEVEL_EVENT); o.i32(type).i32(x).i32(y).i32(z).i32(data);
	toAll(o, s_from, (float)x, (float)z, 80);
}
void tileEvent(Level* level, int x, int y, int z, int b0, int b1) {
	if (level != s_level || (s_mode == GUEST && (s_net || level->isClientSide))) return;
	if (s_mode == GUEST) sendCells();
	Out o(TILE_EVENT); o.i32(x).i32(y).i32(z).i32(b0).i32(b1);
	toAll(o, s_from, (float)x, (float)z, 80);
}
void entityEvent(Level* level, Entity* e, int event) {
	if (level != s_level) return;
	if (s_mode == GUEST) { if (e == s_mc->player && !level->isClientSide) { Out o(EVENT); o.u8(event); toAll(o); } return; }
	Out o(EVENT); o.i32(e->entityId).u8(event);
	toAll(o);
}
void boom(Level* level, float x, float y, float z, float r, bool fire) {
	if (level != s_level) return;
	if (s_mode == GUEST) { if (level->isClientSide) return; sendCells(); Out o(BOOM); o.f(x).f(y).f(z).f(r).u8(fire); toAll(o); return; }
	Out o(BOOM_SEEN); o.f(x).f(y).f(z).f(r); toAll(o, NULL, x, z, 80);
}
void bolt(Level* level, float x, float y, float z) { if (level == s_level && s_mode == HOST) { Out o(BOLT); o.f(x).f(y).f(z); toAll(o); } }

bool made(Entity* e) {
	if (s_adding || mine(e) || (s_mc && e == s_mc->player)) return false;
	(s_level && !s_level->isClientSide && !s_net ? s_ghosts : s_dead).push_back(e);
	return true;
}
void hurtThem(Entity* e, int dmg) { if (s_net || !s_level || s_level->isClientSide || s_peers.empty()) return; Out o(HURT_THEM); o.i32(e->entityId).i32(dmg); toAll(o); }
void effect(Player* p, int id, int ticks, int level) {
	if (s_mode != HOST) return;
	for (unsigned i = 0; i < s_peers.size(); ++i) if (s_peers[i]->avatar == p) { Out o(EFFECT); o.u8(id).i32(ticks).u8(level); s_peers[i]->say(o); }
}
void broke(Level* level, int x, int y, int z, int tile, int data) {
	if (level != s_level || s_mode == ALONE) return;
	Out o(BROKE); o.i32(x).i32(y).i32(z).u8(tile).u8(data);
	toAll(o, NULL, (float)x, (float)z, 40);
}

// ---------------------------------------------------------------- a guest's hands

static void before() { sendCells(); sendSlots(s_peers[0], s_mc->player, s_slots); Out o(POSE); Pose q; write(q, s_mc->player); if (s_mc->player->vehicleId) return; q.write(o); o.u8(s_mc->player->inventory->selected).i32(s_teleSeen); s_peers[0]->say(o); }

bool attack(Entity* e) {
	if (s_mode != GUEST || s_peers.empty()) return false;
	before();
	Out o(ATTACK); o.i32(e->entityId); toAll(o);
	return true;
}
bool interact(Player* p, Entity* e, bool& done) {
	if (s_mode != GUEST || s_peers.empty()) return false;
	const int t = e->getEntityTypeId();
	const ItemInstance* it = p->inventory->getSelected();
	const int held = it && !it->isNull() ? it->id : 0;
	const bool trade = t == MobTypes::Villager && held != 420 && held != 421, box = t == EntityTypes::IdMinecart && (((Minecart*)e)->box || ((Minecart*)e)->load == Minecart::COMMANDS);
	if (trade || box) { // these open something: that is for him to look into, and for the host to be told
		s_watchEntity = e->entityId; s_entityHash = 0; s_watchFor = 10;
		return false;
	}
	before();
	Out o(TOUCH); o.i32(e->entityId); toAll(o);
	const bool own = held == 442 || held == 261 || (it && held && (it->getUseAnimation() == UseAnim::eat || it->getUseAnimation() == UseAnim::drink));
	done = !(own && e->isMob());
	return true;
}
bool use(Player* p, int item) {
	if (s_mode != GUEST || s_peers.empty()) return false;
	switch (item) { case 332: case 344: case 346: case 368: case 381: case 384: case 401: case 438: case 441: break; default: return false; }
	before();
	Out o(USE); toAll(o);
	return true;
}
bool release(Player* p) {
	if (s_mode != GUEST || s_peers.empty() || p->getUseItem()->id != 261) return false;
	before();
	Out o(SHOOT); o.i32(p->getTicksUsingItem()); toAll(o);
	return true;
}
void swung() { ++s_swings; }
void touched(int x, int y, int z) {
	if (s_mode != GUEST) return;
	static const signed char D[5][2] = { { 0, 0 }, { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
	s_watch.clear();
	for (int i = 0; i < 5; ++i) if (i == 0 || hasBox(s_level->getTile(x + D[i][0], y, z + D[i][1]))) s_watch.push_back(cellKey(x + D[i][0], y, z + D[i][1]));
	for (unsigned i = 0; i < s_watch.size(); ++i) if (TileEntity* te = boxAt(s_watch[i])) if (!s_boxes.count(s_watch[i])) s_boxes[s_watch[i]] = boxHash(te);
	s_watchFor = 20;
	Out o(WATCH); o.u8(s_watch.size()); for (unsigned i = 0; i < s_watch.size(); ++i) o.i32(s_watch[i]); toAll(o);
}

}

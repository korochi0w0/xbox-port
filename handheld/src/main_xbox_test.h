#include "client/particle/ParticleEngine.h"
#include "network/LinkPlay.h"
#include "network/Wire.h"
#include "client/gamemode/GameMode.h"
#include "world/level/levelgen/Structures.h"
#include "world/level/biome/BiomeSource.h"
#include "world/level/tile/entity/TileEntity.h"
#include "client/gui/console/Tutorial.h"
// PC test build only: drive the game from a text pipe (MC_SCRIPT), one command
// per line, so the port can be checked automatically.
#include "client/renderer/TerrainMesher.h"
#include "client/renderer/TileRenderer.h"
#include "world/level/chunk/LevelChunk.h"
#include <cmath>
#include <fcntl.h>
#include <unistd.h>
#include "world/level/Level.h"
#include "world/Facing.h"
#include "world/level/tile/Tile.h"
#include "world/item/ItemInstance.h"
#include "world/item/enchantment/Enchant.h"
#include "world/level/tile/JavaTiles.h"
#include "world/entity/ExperienceOrb.h"
#include <map>
#include "world/item/JavaItems.h"
#include "world/entity/Vehicles.h"
#include "world/entity/MoreThings.h"
#include "world/level/Commands.h"
#include "world/level/dimension/Dimension.h"
#include "world/entity/animal/Pig.h"
#include "world/level/tile/BedTile.h"
#include "world/level/tile/entity/JavaTileEntity.h"
#include "world/level/tile/entity/TileEntity.h"
#include "world/level/tile/entity/ChestTileEntity.h"
#include "world/entity/item/ItemEntity.h"
#include "world/entity/player/Inventory.h"
#include "world/entity/MobFactory.h"
#include "world/level/levelgen/StructureBuilder.h"
#include "client/renderer/Chunk.h"
#include "world/level/chunk/ChunkCache.h"
#include "world/level/biome/Biome.h"
#include "world/level/biome/BiomeSource.h"
#include "client/renderer/LevelRenderer.h"
#include "world/item/crafting/Recipes.h"
#include <malloc.h>

static std::string t_shot;
static int t_releaseIn = 0;

static void testBeforeSwap() {
	if (t_shot.empty()) return;
	std::vector<unsigned char> px(WIDTH * HEIGHT * 3);
	glPixelStorei(GL_PACK_ALIGNMENT, 1);
	glReadPixels(0, 0, WIDTH, HEIGHT, GL_RGB, GL_UNSIGNED_BYTE, &px[0]);
	FILE* f = fopen(t_shot.c_str(), "wb");
	fprintf(f, "P6\n%d %d\n255\n", WIDTH, HEIGHT);
	for (int y = HEIGHT - 1; y >= 0; --y) fwrite(&px[y * WIDTH * 3], 1, WIDTH * 3, f);
	fclose(f);
	printf("#shot %s\n", t_shot.c_str());
	fflush(stdout);
	t_shot.clear();
}

void testGameCommand(NinecraftApp* app, const char* line); // main_xbox_test game commands

static void testBeforeInput(NinecraftApp* app) {
	static int fd = -2;
	static std::string buf;
	if (fd == -2) fd = getenv("MC_SCRIPT") ? open(getenv("MC_SCRIPT"), O_RDONLY | O_NONBLOCK) : -1;
	if (t_releaseIn > 0 && --t_releaseIn == 0) g_pad.now = 0;
	if (fd < 0) return;
	char tmp[512];
	int n = read(fd, tmp, sizeof(tmp));
	if (n > 0) buf.append(tmp, n);
	size_t nl;
	while ((nl = buf.find('\n')) != std::string::npos) {
		std::string line = buf.substr(0, nl);
		buf.erase(0, nl + 1);
		char a[128] = "";
		float x = 0, y = 0, z = 0; int i = 0;
		if (sscanf(line.c_str(), "shot %127s", a) == 1) t_shot = a;
		else if (sscanf(line.c_str(), "cur %f %f", &x, &y) == 2) { s_curX = x; s_curY = y; Mouse::feed(0,0,x,y,0,0); Multitouch::feed(0,0,x,y,0); }
		else if (sscanf(line.c_str(), "tap %d %d", &i, &n) == 2) { g_pad.now |= 1u << i; t_releaseIn = n; }
		else if (sscanf(line.c_str(), "hold %d", &i) == 1) g_pad.now |= 1u << i;
		else if (line == "release") { g_pad = XboxPad(); }
		else if (sscanf(line.c_str(), "stick %f %f", &x, &y) == 2) { g_pad.lx = x; g_pad.ly = y; }
		else if (app->player && sscanf(line.c_str(), "tp %f %f %f", &x, &y, &z) == 3) { app->player->setPos(x, y, z); app->player->xo=app->player->xOld=x; app->player->yo=app->player->yOld=app->player->y; app->player->zo=app->player->zOld=z; app->player->xd=app->player->yd=app->player->zd=0; app->player->fallDistance=0; }
		else if (app->player && sscanf(line.c_str(), "rot %f %f", &x, &y) == 2) { app->player->yRot = app->player->yRotO = x; app->player->xRot = app->player->xRotO = y; }
		else if (app->player && line == "pos") printf("#pos %.2f %.2f %.2f hp %d onGround %d\n", app->player->x, app->player->y, app->player->z, app->player->health, app->player->onGround);
		else if (sscanf(line.c_str(), "join %127s", a) == 1) Link::join(app, Wire::addressOf(a));
		else if (sscanf(line.c_str(), "name %127s", a) == 1) app->user->name = a;
		else if (line == "news") printf("#news '%s' games %d\n", Link::news().c_str(), (int)Link::games().size());
		else if (line == "quit") exit(0);
		else if (app->player == NULL && line == "mem") testGameCommand(app, "mem");
		else if (app->level) testGameCommand(app, line.c_str());
		fflush(stdout);
	}
}

void testGameCommand(NinecraftApp* app, const char* line) {
	if (!app->player) return;
	int x, y, z, id, d = 0, c = 1, aux = 0;
	Level* l = app->level;
	if (sscanf(line, "set %d %d %d %d %d", &x, &y, &z, &id, &d) >= 4) l->setTileAndData(x, y, z, id, d);
	else if (sscanf(line, "get %d %d %d", &x, &y, &z) == 3) printf("#tile %d:%d\n", l->getTile(x, y, z), l->getData(x, y, z));
	else if (sscanf(line, "top %d %d", &x, &z) == 2) printf("#top %d\n", l->getHeightmap(x, z));
	else if (sscanf(line, "give %d %d %d", &id, &c, &d) >= 1) { app->player->inventory->add(new ItemInstance(id, c, d)); }
	else if (sscanf(line, "hit %d %d", &id, &d) == 2) { app->player->sprinting = d; for (unsigned i = 0; i < l->entities.size(); ++i) { Entity* e = l->entities[i]; if (e->isEntityType(id)) { app->player->attack(e); printf("#swing v %.2f %.2f %.2f sprint %d\n", e->xd, e->yd, e->zd, app->player->sprinting); break; } } }
	// a wall of every new block and kind facing the player, and one of each item in the bag
	else if (sscanf(line, "wall %d %d %d", &x, &y, &z) == 3) {
		std::vector<ItemInstance> all;
		JavaTiles::creative(all);
		int n = 0;
		for (int fx = -3; fx < 52; ++fx) for (int fz = -8; fz < 28; ++fz) l->setTileNoUpdate(x + fx, y - 1, z + fz, fz < 26 && fx > -2 && fx < 50 ? 2 : 3);
		for (unsigned i = 0; i < all.size(); ++i) {
			if (all[i].id >= 256) continue;
			const int px = x + n % 24 * 2, pz = z + n / 24 * 3;
			++n;
			l->setTileAndData(px, y, pz, all[i].id, all[i].id == JavaId::ANVIL ? all[i].getAuxValue() * 4 : all[i].getAuxValue());
			if (all[i].id == JavaId::DOUBLE_PLANT) l->setTileAndData(px, y + 1, pz, JavaId::DOUBLE_PLANT, 8);
		}
		printf("#wall %d blocks\n", n);
	}
	else if (sscanf(line, "zoo %d %d %d %d %d", &x, &y, &z, &d, &id) == 5) { // id creatures from the d-th on, in rows of six
		JavaMob::frozen = Tutorial::off = true;
		app->options.difficulty = l->difficulty = 2;
		app->player->invulnerableTime = 100;
		for (int fx = -3; fx < 20; ++fx) for (int fz = -8; fz < 12; ++fz) l->setTileNoUpdate(x + fx, y - 1, z + fz, 2);
		l->setTilesDirty(x - 3, y - 1, z - 8, x + 20, y, z + 12);
		for (int i = 0; i < id && d + i < MobKind::count(); ++i) {
			Mob* m = MobFactory::CreateMob(MobKind::LIST[d + i].id, l);
			m->moveTo(x + 0.5f + i % 6 * 2.5f, (float)y, z + 0.5f + i / 6 * 3.5f, 180, 0);
			m->yBodyRot = m->yBodyRotO = m->yRotO = 180;
			if (m->isEntityType(MobTypes::Slime)) ((JavaMob*)m)->setCubeSize(2);
			l->addEntity(m);
		}
		printf("#zoo\n");
	}
	else if (sscanf(line, "box %d %d %d", &x, &y, &z) == 3) {
		TileEntity* t = l->getTileEntity(x, y, z);
		Container* b = t ? dynamic_cast<Container*>(t) : NULL;
		printf("#box %d:", l->getTile(x, y, z));
		for (int i = 0; b && i < b->getContainerSize(); ++i) { ItemInstance* it = b->getItem(i); if (it && !it->isNull()) printf(" %d=%d:%dx%d", i, it->id, it->getAuxValue(), it->count); }
		printf(b ? "\n" : " none\n");
	}
	else if (sscanf(line, "rain %d %d", &x, &y) == 2) { WeatherData& w = l->getLevelData()->weather; w.raining = x; w.thundering = y; w.rainTime = w.thunderTime = 100000; printf("#rain %.2f %.2f biome %s\n", l->weather.rain(1), l->weather.thunder(1), l->getBiome((int)app->player->x, (int)app->player->z)->name.c_str()); }
	else if (sscanf(line, "bolt %d", &x) == 1) l->weather.strike(l, app->player->x, l->getHeightmap((int)app->player->x, (int)app->player->z + x), app->player->z + x);
	else if (!strcmp(line, "reel")) { // waits for a bite, then pulls
		for (unsigned i = 0; i < l->entities.size(); ++i) if (l->entities[i]->isEntityType(EntityTypes::IdFishingHook)) { FishingHook* h = (FishingHook*)l->entities[i]; printf("#hook %.1f %.1f %.1f float %d wait %d bite %d\n", h->x, h->y, h->z, h->floating, h->wait, h->bite); if (h->floating && !h->bite && h->wait > 5) h->wait = 5; if (h->bite > 0) { ItemInstance* it = app->player->inventory->getSelected(); it->use(l, app->player); printf("#reeled\n"); } }
	}
	else if (sscanf(line, "fill %d %d %d %d %d %d %d", &x, &y, &z, &d, &id, &c, &aux) == 7) {
		Container* b = dynamic_cast<Container*>(l->getTileEntity(x, y, z));
		ItemInstance q(id, c, aux);
		if (b) b->setItem(d, &q); else printf("#fill nothing there\n");
	}
	else if (sscanf(line, "feed %d", &id) == 1) { // the held item, once on every creature of a kind
		EntityList es = l->getEntities(app->player, app->player->bb.grow(12, 8, 12));
		for (unsigned i = 0; i < es.size(); ++i) if (es[i]->isEntityType(id)) { app->player->interact(es[i]); printf("#feed baby %d\n", ((Mob*)es[i])->isBaby()); }
	}
	else if (sscanf(line, "slot %d", &x) == 1) app->player->inventory->selected = x;
	else if (sscanf(line, "track %d %d %d", &x, &y, &z) == 3) { // a loop with a hump and driven rails, and a cart on it
		for (int i = -1; i < 13; ++i) for (int k = -1; k < 9; ++k) { l->setTileNoUpdate(x + i, y - 1, z + k, 1); for (int j = 0; j < 5; ++j) l->setTileNoUpdate(x + i, y + j, z + k, 0); }
		for (int i = 0; i < 12; ++i) for (int k = 0; k < 8; ++k) {
			if (i && k && i < 11 && k < 7) continue;
			int up = 0, s = k == 0 || k == 7 ? 1 : 0, t = 66;
			if (k == 0 && i == 3) s = 2; if (k == 0 && i == 7) s = 3;
			if (k == 0 && i > 3 && i < 7) { up = 1; l->setTileNoUpdate(x + i, y, z, 1); }
			if (!i && !k) s = 6; if (i == 11 && !k) s = 7; if (i == 11 && k == 7) s = 8; if (!i && k == 7) s = 9;
			if (k == 7 && (i == 5 || i == 6)) { t = 27; s = 9; l->setTileNoUpdate(x + i, y - 1, z + k, 152); }
			l->setTileAndDataNoUpdate(x + i, y + up, z + k, t, s);
		}
		Minecart* m = new Minecart(l); m->moveTo(x + 5.5f, y + 0.1f, z + 7.5f, 0, 0); m->xd = 0.1f; l->addEntity(m);
		app->player->moveTo(x + 5.5f, y + 2.0f, z + 5.5f, 0, 30);
	}
	else if (!strcmp(line, "carts")) for (unsigned i = 0; i < l->entities.size(); ++i) { Entity* e = l->entities[i]; if (e->isEntityType(96) && e->distanceToSqr(app->player) < 400) printf("#cart %.2f %.2f %.2f v %.3f  me %.2f %.2f %.2f\n", e->x, e->y, e->z, sqrtf(e->xd * e->xd + e->zd * e->zd), app->player->x, app->player->y, app->player->z); }
	else if (sscanf(line, "show %d %d %d", &x, &y, &z) == 3) { // one of each new thing, set up
		for (int i = -1; i < 14; ++i) for (int k = -4; k < 6; ++k) { l->setTileNoUpdate(x + i, y - 1, z + k, 2); for (int j = 0; j < 5; ++j) l->setTileNoUpdate(x + i, y + j, z + k, 0); }
		for (int i = -1; i < 14; ++i) for (int j = 0; j < 4; ++j) l->setTile(x + i, y + j, z + 5, 5);
		for (int c = 0; c < 6; ++c) { l->setTileAndData(x + c, y, z + 2, BedTile::tileOf(c * 3), 0); l->setTileAndData(x + c, y, z + 3, BedTile::tileOf(c * 3), 8); }
		for (int c = 0; c < 4; ++c) { l->setTileAndData(x + 7 + c, y, z + 3, 176, 8 + c); if (JavaTileEntity* e = JavaBoxes::java(l, x + 7 + c, y, z + 3)) { e->v[0] = c * 4; static const char* P[] = { "", "ce5f", "N1", "iei0" }; e->words = ItemInstance::wordsId(P[c]); } }
		l->setTileAndData(x + 12, y + 1, z + 4, 177, 2); if (JavaTileEntity* e = JavaBoxes::java(l, x + 12, y + 1, z + 4)) { e->v[0] = 11; e->words = ItemInstance::wordsId("d4"); }
		for (int c = 0; c < 4; ++c) { ItemFrame* f = new ItemFrame(l, x + c * 2, y + 2, z + 5, 2); static const short I[] = { 276, 3, 0, 260 }; if (I[c]) f->item = ItemInstance(I[c], 1, 0); f->turn = c; l->addEntity(f); }
		ArmorStand* s = new ArmorStand(l); s->moveTo(x + 7.5f, (float)y, z + 1.5f, 180, 0); s->gear[0] = ItemInstance(306, 1, 0); s->gear[1] = ItemInstance(311, 1, 0); s->gear[3] = ItemInstance(301, 1, 0); l->addEntity(s);
		s = new ArmorStand(l); s->moveTo(x + 9.5f, (float)y, z + 1.5f, 160, 0); l->addEntity(s);
		static const short T[] = { 137, 210, 211, 239, 198 }; for (int c = 0; c < 5; ++c) l->setTileAndData(x + c, y, z, T[c], 2);
		l->setTile(x + 11, y, z + 1, 85); LeashKnot* k = LeashKnot::at(l, x + 11, y, z + 1);
		Mob* m = MobFactory::CreateMob(12, l); m->moveTo(x + 12.5f, (float)y, z - 1.0f, 90, 0); ((Pig*)m)->saddle = true; m->leash = k->entityId; m->tagName = ItemInstance::wordsId("Porkins"); l->addEntity(m);
		l->setTileAndData(x + 6, y + 1, z + 4, 131, 2); l->setTile(x + 6, y + 1, z + 3, 132); l->setTile(x + 6, y + 1, z + 2, 132);
	}
	else if (sscanf(line, "left %d %d %d", &id, &c, &d) == 3) app->player->setOffHand(ItemInstance(id, c, d));
	else if (sscanf(line, "worn %d %d", &x, &id) == 2) { ItemInstance it(id, 1, 0); app->player->setArmor(x, id ? &it : NULL); }
	else if (!strncmp(line, "do ", 3)) { std::string said; const int n = Commands::run(l, app->player->x, app->player->bb.y0, app->player->z, line + 3, said); printf("#do %d %s\n", n, said.c_str()); }
	else if (sscanf(line, "word %d %d %d %n", &x, &y, &z, &d) >= 3) { const char* text = line + d; if (JavaTileEntity* e = JavaBoxes::java(l, x, y, z)) e->words = ItemInstance::wordsId(text); }
	else if (!strcmp(line, "me")) printf("#me %.2f %.2f %.2f v %.3f %.3f %.3f glide %d hp %d food %d dim %d wear %d off %d creative %d\n", app->player->x, app->player->y, app->player->z, app->player->xd, app->player->yd, app->player->zd, app->player->gliding, app->player->health, app->player->foodData.getFoodLevel(), l->dimension->id, app->player->getArmor(1) ? app->player->getArmor(1)->getAuxValue() : -1, app->player->offHand() ? app->player->offHand()->id : 0, app->player->abilities.instabuild);
	else if (!strncmp(line, "online ", 7)) { app->options.online = line[7] == '1'; app->hostMultiplayer(); printf("#online %d\n", app->options.online); }
	else if (!strcmp(line, "link")) { printf("#link host %d guest %d with %d, news '%s'\n", Link::hosting(), Link::isGuest(), Link::guests(), Link::news().c_str()); for (unsigned i = 0; i < l->players.size(); ++i) { Player* q = l->players[i]; const ItemInstance* h = q->inventory->getSelected(); printf("#player %s id %d at %.2f %.2f %.2f hp %d holds %d rides %d sleeps %d\n", q->name.c_str(), q->entityId, q->x, q->bb.y0, q->z, q->health, h && !h->isNull() ? h->id : 0, q->vehicleId, q->isSleeping()); } }
	else if (sscanf(line, "gm dig %d %d %d", &x, &y, &z) == 3) printf("#dig %d\n", app->gameMode->destroyBlock(x, y, z, 1));
	else if (sscanf(line, "gm on %d %d %d %d", &x, &y, &z, &d) == 4) printf("#on %d\n", app->gameMode->useItemOn(app->player, l, app->player->inventory->getSelected(), x, y, z, d, Vec3(x + 0.5f, y + 0.7f, z + 0.5f)));
	else if (!strcmp(line, "gm air")) { app->player->aimDirection = app->player->getViewVector(1); app->gameMode->useItem(app->player, l, app->player->inventory->getSelected()); }
	else if (!strcmp(line, "gm let")) { app->player->aimDirection = app->player->getViewVector(1); app->gameMode->releaseUsingItem(app->player); }
	else if (sscanf(line, "gm hit %d", &id) == 1 || sscanf(line, "gm touch %d", &aux) == 1) { if (aux) id = aux; Entity* best = NULL; for (unsigned i = 0; i < l->entities.size(); ++i) { Entity* e = l->entities[i]; if (e != app->player && (id == -1 ? e->isPlayer() : e->isEntityType(id)) && (!best || e->distanceToSqr(app->player) < best->distanceToSqr(app->player))) best = e; }
		if (best) { if (aux) printf("#touch %d\n", app->gameMode->interact(app->player, best)); else app->gameMode->attack(app->player, best); printf("#it is %d at %.1f %.1f %.1f hp %d\n", best->entityId, best->x, best->y, best->z, best->isMob() ? ((Mob*)best)->health : 0); } else printf("#none\n"); }
	else if (sscanf(line, "who %d", &id) == 1) for (unsigned i = 0; i < l->entities.size(); ++i) { Entity* e = l->entities[i]; if (e->isEntityType(id) && e->distanceToSqr(app->player) < 900) printf("#who %d at %.2f %.2f %.2f hp %d hurt %d fire %d\n", e->entityId, e->x, e->y, e->z, e->isMob() ? ((Mob*)e)->health : 0, e->isMob() ? ((Mob*)e)->hurtTime : 0, e->onFire); }
	else if (!strncmp(line, "echo ", 5)) printf("# --- %s\n", line + 5);
	else if (!strcmp(line, "respawn")) app->player->respawn();
	else if (!strcmp(line, "leave")) app->leaveGame();
	else if (!strcmp(line, "bag")) { printf("#bag"); for (int i = 9; i < 45; ++i) { ItemInstance* it = app->player->inventory->getItem(i); if (it && !it->isNull()) printf(" %d=%d:%dx%d", i, it->id, it->getAuxValue(), it->count); } printf("\n"); }
	else if (!strcmp(line, "hush")) Tutorial::off = true;
	else if (!strcmp(line, "gui anvil")) { l->setTile((int)app->player->x, (int)app->player->y - 2, (int)app->player->z, 145); app->setScreen(new ConsoleAnvilScreen((int)app->player->x, (int)app->player->y - 2, (int)app->player->z)); }
	else if (!strcmp(line, "gui creative")) app->setScreen(new ConsoleCreativeScreen());
	else if (sscanf(line, "gui trade %d %d", &x, &y) == 2) { JavaMob* m = (JavaMob*)MobFactory::CreateMob(28, l); m->moveTo(app->player->x + 2, app->player->y, app->player->z, 0, 0); m->variant = x; m->trades = y; l->addEntity(m); app->setScreen(new ConsoleTradeScreen(m->entityId)); }
	else if (!strcmp(line, "near")) {
		EntityList& es = l->getEntities(app->player, app->player->bb.grow(8, 5, 8));
		for (unsigned i = 0; i < es.size(); ++i) printf("#near type %d at %.1f %.1f %.1f fire %d\n", es[i]->getEntityTypeId(), es[i]->x, es[i]->y, es[i]->z, es[i]->onFire);
	}
	else if (!strcmp(line, "touch")) { // the closest thing that isn't an item
		EntityList& es = l->getEntities(app->player, app->player->bb.grow(8, 5, 8));
		Entity* e = NULL;
		for (unsigned i = 0; i < es.size(); ++i) if (!es[i]->isItemEntity() && (!e || es[i]->distanceToSqr(app->player) < e->distanceToSqr(app->player))) e = es[i];
		if (e) { app->player->interact(e); printf("#touch type %d riding %d\n", e->getEntityTypeId(), app->player->vehicleId); }
	}
	else if (!strcmp(line, "villages")) { Random r(1); Structures s(l, r); int cx, cz; for (int i = 0; i < 54; ++i) for (int k = 0; k < 54; ++k) if (s.villageAt(i, k, cx, cz) && cx == i && cz == k) printf("#village at %d %d\n", i * 16 + 16, k * 16 + 16); }
	else if (!strcmp(line, "fly")) { app->player->abilities.mayfly = app->player->abilities.flying = app->player->abilities.invulnerable = true; }
	else if (!strcmp(line, "under")) {
		const int px = (int)app->player->x, pz = (int)app->player->z; int air = 0, all = 0, seen = 0;
		for (int i = px - 48; i < px + 48; ++i) for (int k = pz - 48; k < pz + 48; ++k) for (int j = 11; j < 56; ++j) {
			if (!l->hasChunkAt(i, j, k)) continue;
			const int t = l->getTile(i, j, k); ++all; air += t == 0;
			if ((t == 52 || t == 54) && seen++ < 14) printf("#%s at %d %d %d\n", t == 52 ? "spawner" : "chest", i, j, k);
		}
		printf("#under %.1f%% air, %d finds\n", air * 100.0f / all, seen);
	}
	else if (!strcmp(line, "items")) { std::map<int, int> n; for (unsigned i = 0; i < l->getAllEntities().size(); ++i) if (l->getAllEntities()[i]->isItemEntity()) n[((ItemEntity*)l->getAllEntities()[i])->item.id]++; printf("#items"); for (unsigned i = 0, k = 0; i < l->getAllEntities().size() && k < 8; ++i) { Entity* e = l->getAllEntities()[i]; if (e->isItemEntity()) { ++k; printf(" [%d,%d,%d on %d in %d]", (int)e->x, (int)e->y, (int)e->z, l->getTile((int)e->x, (int)e->y - 1, (int)e->z), l->getTile((int)e->x, (int)e->y, (int)e->z)); } } for (std::map<int, int>::iterator i = n.begin(); i != n.end(); ++i) printf(" %d:%d", i->first, i->second); printf("\n"); }
	else if (!strcmp(line, "thaw")) JavaMob::frozen = false;
	else if (!strcmp(line, "kill")) { for (unsigned i = 0; i < l->getAllEntities().size(); ++i) { Entity* e = l->getAllEntities()[i]; if (!e->isPlayer()) e->remove(); } }
	else if (sscanf(line, "xp %d", &x) == 1) { app->player->giveExperience(x); printf("#xp level %d total %d bar %.2f\n", app->player->xpLevel, app->player->xpTotal, app->player->xpProgress); }
	else if (sscanf(line, "orbs %d", &x) == 1) ExperienceOrb::spawn(l, app->player->x + 3, app->player->y, app->player->z, x);
	else if (sscanf(line, "magic %d %d", &x, &y) == 2) { ItemInstance* it = app->player->inventory->getSelected(); if (it) it->setEnchant(x, y); }
	else if (!strcmp(line, "held")) {
		ItemInstance* it = app->player->inventory->getSelected();
		if (it && !it->isNull()) {
			printf("#held %d:%d x%d %s", it->id, it->getAuxValue(), it->count, it->getName().c_str());
			for (int i = 0; i < 8; ++i) if (it->enchantKind(i)) printf(" [%s]", Enchant::name(it->enchantKind(i), it->enchantLevel(i)).c_str());
			printf("\n");
		}
	}
	// what the table offers over many tries
	else if (sscanf(line, "table %d %d", &x, &y) == 2) {
		ItemInstance it(x, 1, 0);
		std::map<std::string, int> seen;
		int lo = 99, hi = 0;
		for (int s = 0; s < 3000; ++s) {
			Random r(s * 7919), q(s * 7919 + 2);
			const int c = Enchant::cost(r, 2, y, it);
			lo = Mth::Min(lo, c); hi = Mth::Max(hi, c);
			const Enchant::List e = Enchant::choose(q, it, c);
			for (unsigned i = 0; i < e.size(); ++i) seen[Enchant::name(e[i].kind, e[i].level)]++;
		}
		printf("#table %s cost %d-%d:", it.getName().c_str(), lo, hi);
		for (std::map<std::string, int>::iterator i = seen.begin(); i != seen.end(); ++i) printf(" %s=%d", i->first.c_str(), i->second);
		printf("\n");
	}
	// average drops and points of a block over 400 goes: id data, enchantment, level
	else if (sscanf(line, "harvest %d %d %d %d", &x, &y, &z, &id) == 4) {
		ItemInstance tool(Item::pickAxe_emerald);
		if (z) tool.setEnchant(z, id);
		std::map<std::string, int> got;
		int points = 0;
		for (int i = 0; i < 400; ++i) {
			const size_t from = l->entities.size();
			JavaItems::harvest(l, app->player, tool, x, y, (int)app->player->x, 100, (int)app->player->z);
			for (size_t e = from; e < l->entities.size(); ++e) {
				if (l->entities[e]->isItemEntity()) { const ItemInstance& q = ((ItemEntity*)l->entities[e])->item; got[q.getName()] += q.count; }
				else if (l->entities[e]->isEntityType(EntityTypes::IdExperienceOrb)) points += ((ExperienceOrb*)l->entities[e])->value;
				l->entities[e]->remove();
			}
		}
		printf("#harvest %d:%d %s", x, y, z ? Enchant::name(z, id).c_str() : "plain");
		for (std::map<std::string, int>::iterator i = got.begin(); i != got.end(); ++i) printf(" %s %.2f", i->first.c_str(), i->second / 400.0f);
		printf(" xp %.2f\n", points / 400.0f);
	}
	// what 20 damage of a kind does through diamond armour with an enchantment
	else if (sscanf(line, "shield %d %d %d", &x, &y, &z) == 3) {
		Player* p = app->player;
		for (int i = 0; i < 4; ++i) { ItemInstance a(310 + i, 1, 0); if (x) a.setEnchant(x, y); p->setArmor(i, &a); }
		long sum = 0;
		for (int i = 0; i < 500; ++i) { p->health = 1000; p->invulnerableTime = 0; Mob::hurtKind = z; ((Mob*)p)->Mob::hurt(NULL, 20); Mob::hurtKind = 0; sum += 1000 - p->health; for (int k = 0; k < 4; ++k) p->getArmor(k)->setAuxValue(0); }
		p->health = 20;
		printf("#shield %s kind %d: %.2f\n", x ? Enchant::name(x, y).c_str() : "none", z, sum / 500.0f);
	}
	else if (sscanf(line, "dig %d", &x) == 1) printf("#dig %d speed %.1f progress %.4f\n", x, app->player->getDestroySpeed(Tile::tiles[x]), Tile::tiles[x]->getDestroyProgress(app->player));
	// how long a tool lasts
	else if (!strcmp(line, "wear")) { ItemInstance q = *app->player->inventory->getSelected(); int n = 0; while (q.count > 0 && n < 100000) { q.hurt(1); ++n; } printf("#wear %d uses of %d\n", n, q.getMaxDamage()); }
	// "near a": hit the nearest mob with what is held, "near i": use it on the mob
	else if (!strcmp(line, "near a") || !strcmp(line, "near i")) {
		Mob* m = NULL;
		for (unsigned i = 0; i < l->entities.size(); ++i) {
			Entity* e = l->entities[i];
			if (e->isMob() && !e->isPlayer() && e->isAlive() && (!m || e->distanceToSqr(app->player) < m->distanceToSqr(app->player))) m = (Mob*)e;
		}
		if (m) { m->invulnerableTime = 0; const int was = m->health; if (line[5] == 'a') app->player->attack(m); else app->player->interact(m); printf("#near type %d health %d -> %d fire %d\n", m->getEntityTypeId(), was, m->health, m->onFire); }
	}
	else if (sscanf(line, "put %d %d %d %d", &x, &y, &z, &d) == 4) { ItemInstance* it = app->player->inventory->getSelected(); const int was = it->id; const bool ok = it->useOn(app->player, l, x, y, z, d, 0.5f, 0.7f, 0.5f); printf("#put %d %s, %d left\n", was, ok ? "yes" : "no", it->count); }
	else if (!strcmp(line, "eat")) {
		ItemInstance* it = app->player->inventory->getSelected();
		ItemInstance q = it->useTimeDepleted(l, app->player);
		*it = q;
		Player::Effects& f = app->player->effects;
		printf("#eat now %d x%d, food %d gold %d regen %d hunger %d poison %d\n", q.id, q.count, app->player->foodData.getFoodLevel(), f.absorption, app->player->effectTicks(MobEffect::REGENERATION), app->player->effectTicks(MobEffect::HUNGER), app->player->effectTicks(MobEffect::POISON));
	}
	else if (!strcmp(line, "right")) { ItemInstance* it = app->player->inventory->getSelected(); it->use(l, app->player); printf("#right held %d x%d\n", it->id, it->count); }
	else if (sscanf(line, "at %d %d %d", &x, &y, &z) == 3) printf("#at %d:%d\n", l->getTile(x, y, z), l->getData(x, y, z));
	else if (!strcmp(line, "recipes")) {
		const RecipeList& r = Recipes::getInstance()->getRecipes();
		for (unsigned i = 0; i < r.size(); ++i) { ItemInstance q = r[i]->getResultItem(); printf("#r %d:%d x%d cat %d sz %d %s\n", q.id, q.getAuxValue(), q.count, q.getItem()->category, r[i]->getCraftingSize(), q.getName().c_str()); }
	}
	else if (!strcmp(line, "missing")) { printf("#missing"); for (int i = 1; i < 512; ++i) if (!Item::items[i]) printf(" %d", i); printf("\n"); }
	else if (sscanf(line, "wield %d %d %d", &id, &d, &c) == 3) { ItemInstance it(id, d, c); app->player->inventory->setItem(9, &it); app->player->inventory->selected = 0; }
	else if (!strcmp(line, "wettrees")) { // trunks that start in or beside water
		std::map<std::string, int> wet; int trees = 0;
		for (int i = (int)app->player->x - 110; i < app->player->x + 110; ++i) for (int k = (int)app->player->z - 110; k < app->player->z + 110; ++k) for (int j = 40; j < 110; ++j) {
			if (!l->hasChunkAt(i, j, k)) break;
			const int t = l->getTile(i, j, k), u = l->getTile(i, j - 1, k);
			if ((t != 17 && t != 162) || (u != 2 && u != 3 && u != 12 && u != 82)) continue;
			++trees; int w = 0;
			for (int f = 2; f < 6; ++f) w += l->getMaterial(i + Facing::STEP_X[f], j, k + Facing::STEP_Z[f])->isLiquid();
			if (w) { char s[80]; sprintf(s, "%s on %d", l->getBiome(i, k)->name.c_str(), u); if (!wet[s]++) printf("#wet at %d %d %d\n", i, j, k); }
		}
		printf("#trees %d", trees); for (std::map<std::string, int>::iterator i = wet.begin(); i != wet.end(); ++i) printf(" [%s: %d]", i->first.c_str(), i->second); printf("\n");
	}
	else if (!strcmp(line, "icons")) { for (int i = 1; i < 256; ++i) if (Item::items[i] && Tile::tiles[i]) for (int a = 0; a < (Item::items[i]->isStackedByData() ? 16 : 1); ++a) { ItemInstance q(i, 1, a); printf("#icon %d %d %d %s\n", i, a, TileRenderer::isSolidItem(i), q.getName().c_str()); } }
	else if (!strcmp(line, "bare")) { for (int i = 9; i < 45; ++i) app->player->inventory->clearSlot(i); }
	else if (!strcmp(line, "inv")) {
		printf("#inv");
		for (int i = 9; i < 45; ++i) { ItemInstance* it = app->player->inventory->getItem(i); if (it && !it->isNull()) printf(" %d=%dx%d", i, it->id, it->count); }
		for (int i = 0; i < 4; ++i) { ItemInstance* it = app->player->getArmor(i); if (it && !it->isNull()) printf(" a%d=%d", i, it->id); }
		printf("\n");
	}
	else if (sscanf(line, "open3 %d", &x) == 1) app->player->startCrafting(0, 0, 0, 1);
	else if (sscanf(line, "use %d %d %d", &x, &y, &z) == 3) Tile::tiles[l->getTile(x, y, z)]->use(l, x, y, z, app->player);
	else if (sscanf(line, "food %d", &x) == 1) app->player->foodData.setFoodLevel(x);
	else if (!strcmp(line, "stat")) printf("#stat hp %d food %d sat %.1f sprint %d screen %d\n", app->player->health, app->player->foodData.getFoodLevel(), app->player->foodData.getSaturation(), app->player->sprinting, app->screen != NULL);
	else if (sscanf(line, "photo %d", &x) == 1) app->options.hideGui = x != 0;
	else if (!strcmp(line, "chests")) { printf("#rules %x\n", [l] { int r = 0; for (int i = 0; i < 16; ++i) r |= l->rule(i) << i; return r; }()); for (unsigned i = 0; i < l->tileEntities.size(); ++i) if (l->tileEntities[i]->type == TileEntityType::Chest) printf("#chest %p %d at %d %d %d, spawn %d %d %d\n", l->tileEntities[i], l->tileEntities[i]->isRemoved(), l->tileEntities[i]->x, l->tileEntities[i]->y, l->tileEntities[i]->z, l->getLevelData()->getXSpawn(), l->getLevelData()->getYSpawn(), l->getLevelData()->getZSpawn()); const Uint32 t0 = SDL_GetTicks(); const int v0 = BiomeSource::variety(77, 0); printf("#variety %d %d %d in %u ms\n", v0, BiomeSource::variety(77, 1), BiomeSource::variety(77, 2), SDL_GetTicks() - t0); }
	else if (!strncmp(line, "worth ", 6)) for (int k = 0; k < 3; ++k) for (int i = 0; i < 12; ++i) { int w = 0; const int v = BiomeSource::variety(atoi(line + 6) + i * 7919, k, &w); printf("%s%d/%02d%s", i ? " " : "#worth ", v, w, i == 11 ? "\n" : ""); }
	else if (!strcmp(line, "clock")) printf("#clock %ld day %ld tod %.3f dark %d rain %.2f thunder %.2f\n", l->getTime(), l->getLevelData()->getDayTime(), l->getTimeOfDay(1), l->skyDarken, l->weather.raining() ? 1.f : 0.f, 0.f);
	else if (sscanf(line, "time %d", &x) == 1) l->setTime(x);
	else if (sscanf(line, "hp %d", &x) == 1) app->player->health = x;
	else if (sscanf(line, "dim %d", &x) == 1) app->requestDimension(x);
	else if (sscanf(line, "mob %d %d", &id, &d) >= 1) {
		Mob* m = MobFactory::CreateMob(id, l);
		const float a = app->player->yRot * 3.14159f / 180, r = d ? d : 5;
		m->moveTo(app->player->x - sinf(a) * r, app->player->y - 1.6f, app->player->z + cosf(a) * r, app->player->yRot + 180, 0);
		l->addEntity(m);
	}
	else if (!strcmp(line, "ents")) {
		std::map<int, int> n;
		for (unsigned i = 0; i < l->entities.size(); ++i) n[l->entities[i]->getEntityTypeId()]++;
		printf("#ents");
		for (std::map<int, int>::iterator it = n.begin(); it != n.end(); ++it) printf(" %d:%d", it->first, it->second);
		printf(" dim %d\n", l->dimension->id);
	}
	else if (sscanf(line, "hurt %d %d", &id, &d) == 2) {
		for (unsigned i = 0; i < l->entities.size(); ++i) { Entity* e = l->entities[i]; if (e->isEntityType(id)) { if (d >= 0) e->hurt(app->player, d); printf("#hp %d\n", e->isMob() ? ((Mob*)e)->health : 0); } }
	}
	else if (sscanf(line, "goto %d", &id) == 1) {
		for (unsigned i = 0; i < l->entities.size(); ++i) { Entity* e = l->entities[i]; if (e->isEntityType(id)) { printf("#at %.1f %.1f %.1f\n", e->x, e->y, e->z); break; } }
	}
	else if (!strcmp(line, "room")) { Pos r = StructureBuilder::getPortalRoom(l); printf("#room %d %d %d\n", r.x, r.y, r.z); }
	else if (sscanf(line, "open %d", &id) == 1) {
		// go to the first floor with clear space around it, scanning from column id
		for (int c = id; c < 256 * 256; ++c) {
			const int ox = c * 7 % 240 + 8, oz = c / 34 * 5 % 240 + 8;
			for (y = 34; y < 110; ++y) {
				if (l->getTile(ox, y - 1, oz) == 0 || l->getMaterial(ox, y - 1, oz)->isLiquid()) continue;
				bool clear = true;
				for (x = -4; x <= 4 && clear; ++x) for (z = -1; z <= 10 && clear; ++z) for (int h = 0; h < 6 && clear; ++h) clear = l->getTile(ox + x, y + h, oz + z) == 0;
				if (clear) { app->player->moveTo(ox + 0.5f, y + 1.7f, oz + 0.5f, 0, 0); printf("#open %d: %d %d %d\n", c, ox, y, oz); return; }
			}
		}
	}
	else if (!strncmp(line, "find ", 5)) {
		id = atoi(line + 5); int n = 0;
		for (x = 0; x < 256; ++x) for (z = 0; z < 256; ++z) for (y = 0; y < 128; ++y) if (l->getTile(x, y, z) == id) { if (n++ == 0) printf("#found %d %d %d\n", x, y, z); }
		printf("#count %d\n", n);
	}
	else if (sscanf(line, "near %d %d", &id, &d) == 2) { for (unsigned i = 0; i < l->entities.size(); ++i) { Entity* e = l->entities[i]; if (e->isEntityType(id)) { const float a = e->yRot * 3.14159f / 180; app->player->abilities.flying = true; app->player->moveTo(e->x - sinf(a) * d, e->y + 3, e->z + cosf(a) * d, e->yRot + 180, 5); break; } } }
	else if (!strcmp(line, "bmap")) {
		FILE* f = fopen("biomes.ppm", "wb"); const int n = LEVEL_WIDTH / 4; int count[256] = { 0 };
		fprintf(f, "P6\n%d %d\n255\n", n, n);
		for (z = 0; z < n; ++z) for (x = 0; x < n; ++x) { id = l->getBiomeSource()->getCoarse(x, z); count[id]++; fputc(id, f); fputc(id, f); fputc(id, f); }
		fclose(f);
		printf("#biomes"); for (id = 0; id < Biome::COUNT; ++id) if (count[id]) printf(" %s:%d", Biome::get(id)->name.c_str(), count[id] * 1000 / (n * n)); printf("\n");
	}
	else if (sscanf(line, "gob %d", &id) == 1) {
		// to the inside of the nearest area of that biome
		int best = 1 << 30, bx = -1, bz = 0, n = LEVEL_WIDTH / 4;
		for (z = 2; z < n - 2; ++z) for (x = 2; x < n - 2; ++x) {
			bool in = true; for (int i = -2; i <= 2 && in; i += 2) for (int k = -2; k <= 2 && in; k += 2) in = l->getBiomeSource()->getCoarse(x + i, z + k) == id;
			const int q = abs(x - n / 2) + abs(z - n / 2);
			if (in && q < best) { best = q; bx = x * 4; bz = z * 4; }
		}
		if (bx >= 0) { app->player->setPos(bx, 100, bz); app->player->abilities.flying = true; app->player->xd = app->player->yd = app->player->zd = 0; printf("#%s at %d %d\n", Biome::get(id)->name.c_str(), bx, bz); }
		else printf("#no %s\n", Biome::get(id)->name.c_str());
	}
	else if (sscanf(line, "up %d", &id) == 1) { y = l->getHeightmap((int)app->player->x, (int)app->player->z); app->player->setPos(app->player->x, y + id, app->player->z); }
	else if (!strcmp(line, "remesh")) app->levelRenderer->allChanged();
	else if (!strcmp(line, "draws")) { printf("#draws quads %d skipped %d; cells %d (%d KB of %d KB reserved)\n", TerrainMesher::quadsDrawn, TerrainMesher::quadsSkipped, SectionPool::cellsUsed(), SectionPool::cellsUsed() * 2, SectionPool::bytesReserved() / 1024); TerrainMesher::quadsDrawn = TerrainMesher::quadsSkipped = 0; }
	else if (!strcmp(line, "selftest")) {
		// packed storage against a flat array
		unsigned char* flat = new unsigned char[32768]; unsigned char* out = new unsigned char[32768]; int bad = 0;
		Random r(7);
		for (int kinds = 1; kinds <= 200; kinds = kinds * 3 + 1) {
			BlockSections* b = new BlockSections(); NibbleSections* n = new NibbleSections();
			for (int i = 0; i < 32768; ++i) flat[i] = r.nextInt(kinds);
			b->copyIn(flat);
			for (int k = 0; k < 60000; ++k) { const int at = r.nextInt(32768), v = r.nextInt(kinds + 5); flat[at] = v; b->set(at, v); }
			for (int i = 0; i < 32768; ++i) bad += b->get(i) != flat[i];
			b->copyOut(out); bad += memcmp(out, flat, 32768) != 0;
			for (int i = 0; i < 32768; ++i) { flat[i] = kinds == 1 ? 9 : r.nextInt(16); n->set(i, flat[i]); }
			n->compact();
			for (int i = 0; i < 32768; ++i) bad += n->get(i) != flat[i];
			n->copyOut(out); for (int i = 0; i < 32768; ++i) bad += ((out[i >> 1] >> (i & 1) * 4) & 15) != flat[i];
			NibbleSections m; m.copyIn(out); for (int i = 0; i < 32768; ++i) bad += m.get(i) != flat[i];
			delete b; delete n;
		}
		delete[] flat; delete[] out;
		printf("#selftest storage: %d wrong\n", bad);
		// collision against asking every block
		int cubes = 0, diff = 0;
		for (int k = 0; k < 20000; ++k) {
			const float bx = app->player->x + (r.nextFloat() - .5f) * 90, by = r.nextFloat() * 100, bz = app->player->z + (r.nextFloat() - .5f) * 90;
			const AABB box(bx, by, bz, bx + r.nextFloat() * 2, by + r.nextFloat() * 2, bz + r.nextFloat() * 2);
			std::vector<AABB> want;
			for (int x = Mth::floor(box.x0); x < Mth::floor(box.x1 + 1); ++x) for (int z = Mth::floor(box.z0); z < Mth::floor(box.z1 + 1); ++z) if (l->hasChunkAt(x, 64, z))
				for (int y = Mth::floor(box.y0) - 1; y < Mth::floor(box.y1 + 1); ++y) { Tile* t = Tile::tiles[l->getTile(x, y, z)]; if (t) t->addAABBs(l, x, y, z, &box, want); }
			const std::vector<AABB>& got = l->getCubes(app->player, box);
			cubes += want.size();
			if (got.size() != want.size()) ++diff; else for (unsigned i = 0; i < got.size(); ++i) if (memcmp(&got[i], &want[i], sizeof(float) * 6)) { ++diff; break; }
		}
		printf("#selftest collision: %d boxes, %d of 20000 differ\n", cubes, diff);
		double worst = 0; for (int i = -200000; i < 200000; ++i) { const float a = i * .001f; worst = std::max(worst, fabs(Mth::sin(a) - ::sin((double)a))); worst = std::max(worst, fabs(Mth::cos(a) - ::cos((double)a))); }
		printf("#selftest sine: worst error %g\n", worst);
		// a chunk's kept light and blocks survive the save format: compare after reload with "sum"
	}
	else if (sscanf(line, "facings %d", &x) == 1) TerrainMesher::cullFacings = x != 0;
	else if (!strcmp(line, "sum")) { unsigned h = 0; const int xc = (int)app->player->x >> 4, zc = (int)app->player->z >> 4; for (x = -2; x <= 2; ++x) for (z = -2; z <= 2; ++z) { LevelChunk* c = l->getChunkSource()->peek(xc + x, zc + z); if (c) for (y = 0; y < 128; ++y) for (int i = 0; i < 256; ++i) h = h * 31 + c->getTile(i & 15, y, i >> 4) * 16 + c->getData(i & 15, y, i >> 4); } printf("#sum %08x\n", h); }
	else if (!strcmp(line, "texuse")) {
		bool used[256] = { false };
		for (id = 1; id < 256; ++id) if (Tile::tiles[id]) for (int f = 0; f < 6; ++f) for (d = 0; d < 16; ++d) used[Tile::tiles[id]->getTexture(f, d) & 255] = true;
		printf("#free"); for (id = 0; id < 256; ++id) if (!used[id]) printf(" %d", id); printf("\n");
		printf("#ids"); for (id = 1; id < 256; ++id) if (!Tile::tiles[id]) printf(" %d", id); printf("\n");
	}
	else if (!strcmp(line, "stream")) {
		ChunkCache::Stats& s = ChunkCache::stats(); int have = 0;
		for (x = 0; x < CHUNK_CACHE_WIDTH; ++x) for (z = 0; z < CHUNK_CACHE_WIDTH; ++z) have += l->getChunkSource()->peek(x, z) != NULL;
		printf("#stream ticks %d; %d fetched, mean %.2f ms, worst %.2f ms; %d in memory, lights %d, entities %d, at chunk %d %d\n", l->getTicksWaiting(), s.n, s.n ? s.sum * 1000 / s.n : 0, s.worst * 1000, have, l->getLightsToUpdate(), (int)l->entities.size(), (int)app->player->x >> 4, (int)app->player->z >> 4);
	}
	else if (!strcmp(line, "useon")) printf("#hit type %d at %d %d %d f%d\n", app->hitResult.type, app->hitResult.x, app->hitResult.y, app->hitResult.z, app->hitResult.f);
	else if (!strcmp(line, "mem")) {
		extern long g_heapNow, g_heapPeak, g_heapCount;
		int vb = 0, vn = 0, tex = 0;
		for (int b = 1; b < 60000; ++b) if (glIsBuffer(b)) { GLint n = 0; glBindBuffer(GL_ARRAY_BUFFER, b); glGetBufferParameteriv(GL_ARRAY_BUFFER, 0x8764, &n); vb += n; if (n) ++vn; }
		for (int b = 1; b < 2000; ++b) if (glIsTexture(b)) { GLint w = 0, h = 0; glBindTexture(GL_TEXTURE_2D, b); glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, 0x1000, &w); glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, 0x1001, &h); tex += w * h * 4; }
		printf("#mem heap %ld KB peak %ld KB in %ld blocks; vertices %d KB in %d; textures %d KB; terrain %d KB range %d\n", g_heapNow / 1024, g_heapPeak / 1024, g_heapCount, vb / 1024, vn, tex / 1024, Chunk::meshBytes / 1024, LevelRenderer::xboxRange);
		g_heapPeak = g_heapNow;
	}
	else if (!strncmp(line, "puff ", 5)) { // puff name count data [speed]: in front of the player
		char name[40] = ""; int n = 1, d = 0; float sp = 0;
		sscanf(line, "puff %39s %d %i %f", name, &n, &d, &sp);
		Player* p = app->player; const float a = p->yRot * Mth::DEGRAD;
		app->level->addParticles(name, n, p->x - Mth::sin(a) * 2.5f, p->y - 0.2f, p->z + Mth::cos(a) * 2.5f, 0.3f, 0.2f, 0.3f, sp, d);
	}
	else if (!strncmp(line, "parts", 5)) printf("#parts %s\n", app->particleEngine->countParticles().c_str());
	else printf("#? %s\n", line);
}

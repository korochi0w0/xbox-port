#ifndef NET_MINECRAFT_CLIENT_RENDERER_ENTITY__MoreRenderers_H__
#define NET_MINECRAFT_CLIENT_RENDERER_ENTITY__MoreRenderers_H__
#include "EntityRenderer.h"
#include "../TileRenderer.h"
#include <string>
class Player;
class Mob;
class Level;
class HumanoidModel;

/** Item frames, armor stands, the knots of leads and rockets. */
class MoreRenderer: public EntityRenderer
{
public:
	MoreRenderer();
	void render(Entity* e, float x, float y, float z, float rot, float a);
private:
	void frame(class ItemFrame* f, float br);
	void stand(class ArmorStand* s, float a);
	HumanoidModel* big, * small;
};

/** Models that more than one renderer needs. All of them stand as Java draws them: y down, a block is 16. */
namespace MoreRenderers {
	void shield();
	/// The wings on somebody's back
	void elytra(Player* player, float a);
	/// Cloth and pole; swing is in radians
	void banner(int color, const std::string& patterns, bool pole, float swing);
	/// Upright on a menu
	void guiBanner(float x, float y, float scale, int color, const std::string& patterns);
	/// From the creature to whatever holds its lead
	void rope(Mob* mob, float x, float y, float z, float a);
	/// The map's picture on a square from 0,0 to 128,128, with its players
	void map(Level* level, int id, Player* viewer);
	/// Which file an armor's picture is in
	const std::string& armorPicture(int modelIndex, bool legs);
	void reset();
}
#endif

#include "entity/MoreRenderers.h"
#include "ItemInHandRenderer.h"

#include "gles.h"
#include "../../world/level/tile/JavaTiles.h"
#include "Tesselator.h"
#include "entity/EntityRenderDispatcher.h"
#include "entity/EntityRenderer.h"
#include "entity/MobRenderer.h"
#include "../Minecraft.h"
#include "../player/LocalPlayer.h"
#include "../../world/entity/player/Player.h"
#include "../../world/item/Item.h"
#include "../../world/level/material/Material.h"
#include "../../world/level/tile/Tile.h"
#include "../../world/level/Level.h"
#include "../../util/Mth.h"
#include "../../world/entity/player/Inventory.h"

#include "../../platform/time.h"
#include "Textures.h"
#include "../../world/item/UseAnim.h"
#include "../../world/item/BowItem.h"
#include "../../world/level/tile/LeafTile.h"
#include "entity/HumanoidMobRenderer.h"

//static StopwatchHandler handler;

ItemInHandRenderer::ItemInHandRenderer( Minecraft* mc )
:	mc(mc),
	lastSlot(-1),
	height(0),
	oHeight(0),
	useCount(0),
	//selectedItem(NULL),
	item(0, 1, 0)
{
	GLuint ids[MaxNumRenderObjects];
	glGenBuffers2(MaxNumRenderObjects, ids);

	for (int i = 0; i < MaxNumRenderObjects; ++i) {
		renderObjects[i].key = renderObjects[i].used = 0;
		renderObjects[i].chunk.vboId = ids[i];
		//LOGI("IDS: %d\n", ids[i]);
	}

	//LOGI("SizeOf :%d (256 * %d)\n", sizeof(renderObjects), sizeof(RenderCall));
}

void ItemInHandRenderer::tick()
{
	oHeight = height;
	item.id = 0;

	ItemInstance* itemInHand = mc->player->inventory->getSelected();
	if (itemInHand && itemInHand->count > 0) {
		item = *itemInHand;
	}

	float max = 0.4f;
	float tHeight = 1;//matches ? 1 : 0;
	float dd = tHeight - height;
	if (dd < -max) dd = -max;
	if (dd > max) dd = max;

	height += dd;
}

void ItemInHandRenderer::renderItem(Mob* mob,  ItemInstance* item )
{
	//Stopwatch& w = handler.get("item:" + Tile::tiles[item->id]->getDescriptionId());
	//w.start();

	const bool solid = TileRenderer::isSolidItem(item->id);
	int itemIcon = item->getIcon();
	if(mob != NULL) {
		itemIcon = mob->getItemInHandIcon(item, 0);
	}
	// Meshes are kept by what they look like; the one unused for longest makes room
	const int key = solid ? 0x40000 | item->id << 8 | (item->getAuxValue() & 255) : (item->id < 256 ? 0x10000 : 0x20000) | itemIcon;
	int slot = 0;
	for (int i = 0; i < MaxNumRenderObjects; ++i) {
		if (renderObjects[i].key == key) { slot = i; break; }
		if (renderObjects[i].used < renderObjects[slot].used) slot = i;
	}
	RenderCall& renderObject = renderObjects[slot];
	renderObject.used = ++useCount;

	if (renderObject.key != key) {
		renderObject.key = key;
		if (solid) {
			Tesselator& t = Tesselator::instance;
			t.beginOverride();

			int renderedItemId = item->id;
			if (renderedItemId == ((Tile*)Tile::leaves)->id)
				renderedItemId = ((Tile*)Tile::leaves_carried)->id;
			if (renderedItemId == Tile::grass->id)
				renderedItemId = Tile::grass_carried->id;
			tileRenderer.renderTile(Tile::tiles[renderedItemId], item->getAuxValue());
			renderObject.chunk = t.endOverride(renderObject.chunk.vboId);

			renderObject.texture = "terrain.png";
			renderObject.isFlat = false;
		} else {
			renderObject.isFlat = true;

			if (item->id < 256 && item->id != JavaId::HOPPER) {
				renderObject.texture = "terrain.png";
				//mc->textures->loadAndBindTexture("terrain.png");
			} else {
				renderObject.texture = "gui/items.png";
				//mc->textures->loadAndBindTexture("gui/items.png");
			}
			// glDisable2(GL_LIGHTING);
			Tesselator& t = Tesselator::instance;
			t.beginOverride();
			t.color(0xff, 0xff, 0xff);
			const int up = itemIcon & 15;
			const int vp = itemIcon >> 4;
			float u0 = (up * 16 + 0.01f) / 256.0f;
			float u1 = (up * 16 + 15.99f) / 256.0f;
			float v0 = (vp * 16 + 0.01f) / 1024.0f;
			float v1 = (vp * 16 + 15.99f) / 1024.0f;

			float r = 1.0f;
			float dd = 1 / 16.0f;

			t.vertexUV(0, 0, 0, u0, v1);
			t.vertexUV(r, 0, 0, u1, v1);
			t.vertexUV(r, 1, 0, u1, v0);
			t.vertexUV(0, 1, 0, u0, v0);

			t.vertexUV(0, 1, 0 - dd, u0, v0);
			t.vertexUV(r, 1, 0 - dd, u1, v0);
			t.vertexUV(r, 0, 0 - dd, u1, v1);
			t.vertexUV(0, 0, 0 - dd, u0, v1);

			for (int i = 0; i < 16; i++) {
				float p = i / 16.0f;
				float uu = u0 + (u1 - u0) * p + 0.5f / 256.0f;
				float xx = r * p;
				t.vertexUV(xx, 0, 0 - dd, uu, v1);
				t.vertexUV(xx, 0, 0, uu, v1);
				t.vertexUV(xx, 1, 0, uu, v0);
				t.vertexUV(xx, 1, 0 - dd, uu, v0);
			}
			for (int i = 0; i < 16; i++) {
				float p = i / 16.0f;
				float uu = u0 + (u1 - u0) * p + 0.5f / 256.0f;
				float xx = r * p + 1 / 16.0f;
				t.vertexUV(xx, 1, 0 - dd, uu, v0);
				t.vertexUV(xx, 1, 0, uu, v0);
				t.vertexUV(xx, 0, 0, uu, v1);
				t.vertexUV(xx, 0, 0 - dd, uu, v1);
			}
			for (int i = 0; i < 16; i++) {
				float p = i / 16.0f;
				float vv = v1 + (v0 - v1) * p - 0.5f / 1024.0f;
				float yy = r * p + 1 / 16.0f;
				t.vertexUV(0, yy, 0, u0, vv);
				t.vertexUV(r, yy, 0, u1, vv);
				t.vertexUV(r, yy, 0 - dd, u1, vv);
				t.vertexUV(0, yy, 0 - dd, u0, vv);
			}
			for (int i = 0; i < 16; i++) {
				float p = i / 16.0f;
				float vv = v1 + (v0 - v1) * p - 0.5f / 1024.0f;
				float yy = r * p;
				t.vertexUV(r, yy, 0, u1, vv);
				t.vertexUV(0, yy, 0, u0, vv);
				t.vertexUV(0, yy, 0 - dd, u0, vv);
				t.vertexUV(r, yy, 0 - dd, u1, vv);
			}
			renderObject.chunk = t.endOverride(renderObject.chunk.vboId);
		}
	}

	{
		mc->textures->loadAndBindTexture(renderObject.texture);

		const int tint = item->id < 256 ? TileRenderer::itemTint(item->id, item->getAuxValue()) : 0xffffff;
		float c[4];
		if (tint != 0xffffff) { glGetFloatv(GL_CURRENT_COLOR, c); glColor4f2(c[0] * (tint >> 16 & 255) / 255, c[1] * (tint >> 8 & 255) / 255, c[2] * (tint & 255) / 255, c[3]); }
		drawArrayVT_NoState(renderObject.chunk.vboId, renderObject.chunk.vertexCount);
		if (tint != 0xffffff) glColor4f2(c[0], c[1], c[2], c[3]);
		if (item->shines())
			renderGlint(renderObject.chunk);
	}
	//w.stop();
	//handler.printEvery(100);
}

/// The "display" part of the item models of Java Edition 1.12.2
void ItemInHandRenderer::renderHeld( Mob* mob, ItemInstance* item, View view )
{
	const bool first = view <= FIRST_LEFT;
	const int id = item->id;
	const float side = view == FIRST_LEFT || view == THIRD_LEFT ? -1.0f : 1.0f, P = 1 / 16.0f;
	glPushMatrix2();
	if (id == 442) { // from held at the side to held in front
		static float raised[2] = { 0, 0 };
		const bool up = mob && mob->isPlayer() && ((Player*)mob)->blocking() && (((Player*)mob)->isUsingItem() == (side > 0));
		float& k = raised[side < 0];
		k += ((up ? 1.0f : 0.0f) - k) * 0.3f;
		#define MIX(a, b) ((a) + ((b) - (a)) * k)
		if (first) {
			if (side > 0) glTranslatef2(MIX(-10, -15) * P, MIX(2, 5) * P, MIX(-10, -11) * P);
			else glTranslatef2(MIX(-10, -5) * P, MIX(0, 5) * P, MIX(-10, -11) * P);
			glRotatef2(180 * side, 0, 1, 0);
			glRotatef2(MIX(5, -5) * side, 0, 0, 1);
			glScalef2(1.25f, 1.25f, 1.25f);
		} else {
			if (side > 0) glTranslatef2(MIX(10.51f, 3.51f) * P, MIX(6, 11) * P, MIX(-4, -2) * P);
			else glTranslatef2(MIX(-10.51f, -13.51f) * P, MIX(6, 3) * P, MIX(12, 5) * P);
			glRotatef2(MIX(0, 45), 1, 0, 0);
			glRotatef2(MIX(90, 135) * side, 0, 1, 0);
		}
		#undef MIX
		glTranslatef2(-0.5f, -0.5f, -0.5f);
		glScalef2(1, -1, -1);
		MoreRenderers::shield();
		glPopMatrix2();
		return;
	}
	if (TileRenderer::isSolidItem(id)) {
		const int shape = Tile::tiles[id]->getRenderShape();
		const bool thin = id == JavaId::CARPET || id == JavaId::STONE_PLATE || id == JavaId::WOOD_PLATE || id == JavaId::GOLD_PLATE || id == JavaId::IRON_PLATE || id == Tile::topSnow->id || id == Tile::trapdoor->id || id == JavaId::IRON_TRAPDOOR || id == JavaId::DAYLIGHT;
		// what has a front shows it, on the left; blocks here look south where Java's look north
		const bool faces = id == 54 || id == 146 || id == 130 || id == 61 || id == 62 || id == 86 || id == 91;
		const bool own = TileRenderer::itemModel(id, item->getAuxValue()) >= 0; // Java's model looks the way Java's does
		float turn = 45;
		if (first && (faces || id == 23 || id == 158)) turn = 135;
		if (!own) turn += shape == Tile::SHAPE_STAIRS ? -90 : 180;
		if (side < 0 && !faces) turn += 180;
		if (first) {
			if (thin) glTranslatef2(0, 4.2f * P, 0);
			glRotatef2(turn, 0, 1, 0);
			glScalef2(0.4f, 0.4f, 0.4f);
		} else {
			glTranslatef2(0, 2.5f * P, 0);
			glRotatef2(75, 1, 0, 0);
			glRotatef2(turn, 0, 1, 0);
			glScalef2(0.375f, 0.375f, 0.375f);
		}
	} else {
		const Item* it = Item::items[id];
		if (first) {
			if (it->isMirroredArt()) { glTranslatef2(0, 1.6f * P, 0.8f * P); glRotatef2(90 * side, 0, 1, 0); }
			else { glTranslatef2(1.13f * P * side, 3.2f * P, 1.13f * P); glRotatef2(-90 * side, 0, 1, 0); }
			glRotatef2(25 * side, 0, 0, 1);
			glScalef2(0.68f, 0.68f, 0.68f);
		} else if (id == Item::bow->id) {
			glTranslatef2(-1 * P * side, -2 * P, 2.5f * P);
			glRotatef2(-80, 1, 0, 0);
			glRotatef2(side > 0 ? 260.0f : -280.0f, 0, 1, 0);
			glRotatef2(-40 * side, 0, 0, 1);
			glScalef2(0.9f, 0.9f, 0.9f);
		} else if (it->isHandEquipped() || it->isMirroredArt()) {
			const bool rod = it->isMirroredArt();
			glTranslatef2(0, 4 * P, (rod ? 2.5f : 0.5f) * P);
			glRotatef2((rod ? 90 : -90) * side, 0, 1, 0);
			glRotatef2(55 * side, 0, 0, 1);
			glScalef2(0.85f, 0.85f, 0.85f);
		} else {
			glTranslatef2(0, 3 * P, 1 * P);
			glScalef2(0.55f, 0.55f, 0.55f);
		}
		glTranslatef2(-0.5f, -0.5f, 0.5f * P);
	}
	renderItem(mob, item);
	glPopMatrix2();
}

/// The shimmer: the same shape twice more in purple, added to what is there
void ItemInHandRenderer::renderGlint( const RenderChunk& chunk )
{
	const float now = fmodf(getTimeS(), 4000.0f);
	mc->textures->loadAndBindTexture("misc/glint.png");
	glDepthFunc(GL_EQUAL);
	glDepthMask(GL_FALSE);
	glDisable2(GL_ALPHA_TEST);
	glEnable2(GL_BLEND);
	glBlendFunc2(GL_SRC_COLOR, GL_ONE);
	glColor4f2(0.5f * 0.76f, 0.25f * 0.76f, 0.8f * 0.76f, 1);
	for (int i = 0; i < 2; ++i) {
		glMatrixMode(GL_TEXTURE);
		glPushMatrix2();
		glTranslatef2(i ? -fmodf(now / 4.873f, 1.0f) : fmodf(now / 3, 1.0f), 0, 0);
		glRotatef2(i ? 10.0f : -50.0f, 0, 0, 1);
		glScalef2(4, 8, 1);
		glMatrixMode(GL_MODELVIEW);
		drawArrayVT_NoState(chunk.vboId, chunk.vertexCount);
		glMatrixMode(GL_TEXTURE);
		glPopMatrix2();
		glMatrixMode(GL_MODELVIEW);
	}
	glColor4f2(1, 1, 1, 1);
	glBlendFunc2(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glDisable2(GL_BLEND);
	glEnable2(GL_ALPHA_TEST);
	glDepthMask(GL_TRUE);
	glDepthFunc(GL_LEQUAL);
}

void ItemInHandRenderer::render( float a )
{
	//return;

	//Stopwatch& w = handler.get("render");
	//w.start();

	float h = oHeight + (height - oHeight) * a;
	Player* player = mc->player;
	// if (selectedTile==NULL) return;

	glPushMatrix2();
	glRotatef2(player->xRotO + (player->xRot - player->xRotO) * a, 1, 0, 0);
	glRotatef2(player->yRotO + (player->yRot - player->yRotO) * a, 0, 1, 0);
	glPopMatrix2();

	float br = mc->level->getBrightness(Mth::floor(player->x), Mth::floor(player->y), Mth::floor(player->z));

	ItemInstance* item;// = selectedItem;
	//if (player.fishing != NULL) {
	//    item = /*new*/ ItemInstance(Item.stick);
	//}

	if (this->item.id > 0)
		item = &this->item;
	else
		item = NULL;

	renderOffHand(a, br);
	if (item != NULL && item->id == 358) { // held up in front, lower the further he looks away from it
		glPushMatrix2();
		const float pitch = player->xRotO + (player->xRot - player->xRotO) * a, up = Mth::clamp((pitch + 10) / 55, 0.0f, 1.0f);
		glTranslatef2(0, -0.5f + up * 0.52f - (1 - h) * 0.8f, -0.78f);
		glRotatef2(-50 + up * 50, 1, 0, 0);
		glScalef2(0.005f, -0.005f, -0.005f);
		glTranslatef2(-64, -64, 0);
		glColor4f2(br, br, br, 1);
		MoreRenderers::map(mc->level, item->getAuxValue(), player);
		glPopMatrix2();
		return;
	}
	if (item != NULL) {
		glColor4f2(br, br, br, 1);
		bool isUsing = player->getUseItemDuration() > 0;
		bool isBow = item->id == Item::bow->id;
		bool noSwingAnimation = isUsing && (isBow || (item->getUseAnimation() != UseAnim::none));
		const float swing = noSwingAnimation ? 0 : player->getAttackAnim(a);
		const float sqrtSwing = Mth::sqrt(swing);
		const float swing3 = Mth::sin(swing * swing * Mth::PI);
		const float swing1 = Mth::sin(swing * Mth::PI);
		const float swing2 = Mth::sin(sqrtSwing * Mth::PI);
		glPushMatrix2();
		const UseAnim::UseAnimation anim = isUsing ? item->getUseAnimation() : UseAnim::none;
		const float left = player->getUseItemDuration() - a + 1;
		// where Java Edition holds it, a little further in: this picture is less wide and has more below
		const bool button = item->id == JavaId::STONE_BUTTON || item->id == JavaId::WOOD_BUTTON;
		const bool shield = item->id == 442;
		const float X = shield ? 0.56f : TileRenderer::isSolidItem(item->id) ? 0.5f : 0.43f, Y = (button ? -0.32f : shield ? -0.52f : -0.45f) - (1 - h) * 0.6f, Z = -0.72f;
		if (anim == UseAnim::eat || anim == UseAnim::drink) {
			const float part = left / item->getUseDuration();
			if (part < 0.8f) glTranslatef2(0, Mth::abs(Mth::cos(left / 4 * Mth::PI) * 0.1f), 0);
			float p3 = part * part * part; p3 *= p3 * p3; p3 *= p3 * p3; // to the 27th
			const float k = 1 - p3;
			glTranslatef2(k * 0.5f, -k * 0.5f, 0);
			glRotatef2(k * 90, 0, 1, 0);
			glRotatef2(k * 10, 1, 0, 0);
			glRotatef2(k * 30, 0, 0, 1);
			glTranslatef2(X, Y, Z);
		} else if (anim == UseAnim::bow) {
			glTranslatef2(X - 0.2785682f, Y + 0.18344387f, Z + 0.15731531f);
			glRotatef2(-13.935f, 1, 0, 0);
			glRotatef2(35.3f, 0, 1, 0);
			glRotatef2(-9.785f, 0, 0, 1);
			const float held = item->getUseDuration() - left;
			float pow = held / BowItem::MAX_DRAW_DURATION;
			pow = Mth::Min((pow * pow + pow * 2) / 3, 1.0f);
			if (pow > 0.1f) glTranslatef2(0, Mth::sin((held - 0.1f) * 1.3f) * (pow - 0.1f) * 0.004f, 0);
			glTranslatef2(0, 0, pow * 0.04f);
			glScalef2(1, 1, 1 + pow * 0.2f);
			glRotatef2(-45, 0, 1, 0);
		} else {
			glTranslatef2(-swing2 * 0.4f, (float) Mth::sin(sqrtSwing * Mth::PI * 2) * 0.2f, -swing1 * 0.2f);
			glTranslatef2(X, Y, Z);
			glRotatef2(45 - swing3 * 20, 0, 1, 0);
			glRotatef2(-swing2 * 20, 0, 0, 1);
			glRotatef2(-swing2 * 80, 1, 0, 0);
			glRotatef2(-45, 0, 1, 0);
		}
		glEnableClientState2(GL_VERTEX_ARRAY);
		glEnableClientState2(GL_TEXTURE_COORD_ARRAY);
		renderHeld(player, item, FIRST);
		glDisableClientState2(GL_VERTEX_ARRAY);
		glDisableClientState2(GL_TEXTURE_COORD_ARRAY);
		glPopMatrix2();
	} else {
		glColor4f2(br, br, br, 1);

		glPushMatrix2();
		float d = 0.8f;
		const float swing = player->getAttackAnim(a);
		const float sqrtSwing = Mth::sqrt(swing);
		const float swing3 = Mth::sin(swing * swing * Mth::PI);
		const float swing1 = Mth::sin(swing * Mth::PI);
		const float swing2 = Mth::sin(sqrtSwing * Mth::PI);

		glTranslatef2(-swing2 * 0.3f, (float) Mth::sin(Mth::sqrt(swing) * Mth::PI * 2) * 0.4f, -swing1 * 0.4f);
		glTranslatef2(0.8f * d, -0.75f * d - (1 - h) * 0.6f, -0.9f * d);

		glRotatef2(45, 0, 1, 0);
		//glEnable2(GL_RESCALE_NORMAL);
		glRotatef2(swing2 * 70, 0, 1, 0);
		glRotatef2(-swing3 * 20, 0, 0, 1);
		// glRotatef2(-swing2 * 80, 1, 0, 0);

		mc->textures->loadAndBindTexture(mc->options.skinFile());
		glTranslatef2(-1.0f, +3.6f, +3.5f);
		glRotatef2(120, 0, 0, 1);
		glRotatef2(180 + 20, 1, 0, 0);
		glRotatef2(-90 - 45, 0, 1, 0);
		glScalef2(1.5f / 24.0f * 16, 1.5f / 24.0f * 16, 1.5f / 24.0f * 16);
		glTranslatef2(5.6f, 0, 0);

		EntityRenderer* er = EntityRenderDispatcher::getInstance()->getRenderer(mc->player);
		HumanoidMobRenderer* playerRenderer = (HumanoidMobRenderer*) er;
		float ss = 1;
		glScalef2(ss, ss, ss);
		playerRenderer->renderHand();
		glPopMatrix2();
	}
	//glDisable2(GL_RESCALE_NORMAL);
	//Lighting.turnOff();
	//w.stop();
}

/// What the left hand holds, on the left; a shield comes up while he sneaks
void ItemInHandRenderer::renderOffHand( float a, float br )
{
	Player* p = mc->player;
	ItemInstance* off = p->offHand();
	if (!off || !Item::items[off->id]) return;
	glPushMatrix2();
	glColor4f2(br, br, br, 1);
	{
		glTranslatef2(off->id == 442 ? -0.56f : TileRenderer::isSolidItem(off->id) ? -0.5f : -0.43f, off->id == 442 ? -0.52f : -0.45f, -0.72f);
		renderHeld(p, off, FIRST_LEFT);
	}
	glPopMatrix2();
}

void ItemInHandRenderer::renderScreenEffect( float a )
{
	glDisable2(GL_ALPHA_TEST);
	if (mc->player->isOnFire()) {
		mc->textures->loadAndBindTexture("terrain.png");
		renderFire(a);
	}

	if (mc->player->isInWall()) // Inside a tile
	{
		int x = Mth::floor(mc->player->x);
		int y = Mth::floor(mc->player->y);
		int z = Mth::floor(mc->player->z);

		mc->textures->loadAndBindTexture("terrain.png");
		int tile = mc->level->getTile(x, y, z);
		if (Tile::tiles[tile] != NULL) {
			renderTex(a, Tile::tiles[tile]->getTexture(2));
		}
	}

	//     if (mc->player->isUnderLiquid(Material::water)) {
	//mc->textures->loadAndBindTexture("misc/water.png");
	//         renderWater(a);
	//     }
	glEnable2(GL_ALPHA_TEST);
}

void ItemInHandRenderer::itemPlaced()
{
	height = 0;
}

void ItemInHandRenderer::itemUsed()
{
	height = 0;
}

void ItemInHandRenderer::renderTex( float a, int tex )
{
	Tesselator& t = Tesselator::instance;

	float br;// = mc->player->getBrightness(a);
	br = 0.1f;
	glColor4f2(br, br, br, 0.5f);

	glPushMatrix2();

	float x0 = -1;
	float x1 = +1;
	float y0 = -1;
	float y1 = +1;
	float z0 = -0.5f;

	float u0 = (tex % 16) / 16.0f;
	float u1 = u0 + 15.99f / 256.0f;
	float v0 = (tex / 16) / 64.0f;
	float v1 = v0 + 15.99f / 1024.0f;

	t.begin();
	t.vertexUV(x0, y0, z0, u1, v1);
	t.vertexUV(x1, y0, z0, u0, v1);
	t.vertexUV(x1, y1, z0, u0, v0);
	t.vertexUV(x0, y1, z0, u1, v0);
	//t.end();
	t.draw();
	glPopMatrix2();

	glColor4f2(1, 1, 1, 1);
}

void ItemInHandRenderer::renderWater( float a )
{
	Tesselator& t = Tesselator::instance;

	float br = mc->player->getBrightness(a);
	glColor4f2(br, br, br, 0.5f);
	glEnable2(GL_BLEND);
	glBlendFunc2(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

	glPushMatrix2();

	float size = 4;

	float x0 = -1;
	float x1 = +1;
	float y0 = -1;
	float y1 = +1;
	float z0 = -0.5f;

	float uo = -mc->player->yRot / 64.0f;
	float vo = +mc->player->xRot / 64.0f;

	t.begin();
	t.vertexUV(x0, y0, z0, size + uo, size + vo);
	t.vertexUV(x1, y0, z0, 0 + uo, size + vo);
	t.vertexUV(x1, y1, z0, 0 + uo, 0 + vo);
	t.vertexUV(x0, y1, z0, size + uo, 0 + vo);
	//t.end();
	t.draw();
	glPopMatrix2();

	glColor4f2(1, 1, 1, 1);
	glDisable2(GL_BLEND);
}

void ItemInHandRenderer::renderFire( float a )
{
	Tesselator& t = Tesselator::instance;
	glColor4f2(1, 1, 1, 0.9f);
	glEnable2(GL_BLEND);
	glBlendFunc2(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

	float size = 1;
	for (int i = 0; i < 2; i++) {
		glPushMatrix2();
		int tex = ((Tile*)Tile::fire)->tex + i * 16;
		int xt = (tex & 0xf) << 4;
		int yt = (tex >> 4) << 4;

		float u0 = (xt) / 256.0f;
		float u1 = (xt + 15.99f) / 256.0f;
		float v0 = (yt) / 1024.0f;
		float v1 = (yt + 15.99f) / 1024.0f;

		float x0 = (0 - size) / 2;
		float x1 = x0 + size;
		float y0 = 0 - size / 2;
		float y1 = y0 + size;
		float z0 = -0.5f;
		glTranslatef2(-(i * 2 - 1) * 0.24f, -0.3f, 0);
		glRotatef2((i * 2 - 1) * 10.f, 0, 1, 0);

		t.begin();
		t.vertexUV(x0, y0, z0, u1, v1);
		t.vertexUV(x1, y0, z0, u0, v1);
		t.vertexUV(x1, y1, z0, u0, v0);
		t.vertexUV(x0, y1, z0, u1, v0);
		//t.end();
		t.draw();
		glPopMatrix2();
	}
	glColor4f2(1, 1, 1, 1);
	glDisable2(GL_BLEND);
}

void ItemInHandRenderer::onGraphicsReset()
{
	GLuint ids[MaxNumRenderObjects];
	glGenBuffers2(MaxNumRenderObjects, ids);

	for (int i = 0; i < MaxNumRenderObjects; ++i) {
		renderObjects[i].key = renderObjects[i].used = 0;
		renderObjects[i].chunk.vboId = ids[i];
	}
}

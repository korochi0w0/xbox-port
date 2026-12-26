#ifndef JAVA_TILE_RENDERER_H__
#define JAVA_TILE_RENDERER_H__
#include "TileEntityRenderer.h"
#include "../entity/JavaMobRenderers.h"
#include "../entity/MoreRenderers.h"
#include "../../../platform/time.h"
#include "../../../world/entity/MobFactory.h"
#include "../../../world/level/tile/entity/JavaTileEntity.h"

/** Heads, the creature turning in a spawner, and a beacon's beam. */
class JavaTileRenderer: public TileEntityRenderer
{
public:
	JavaTileRenderer(): small(NULL), big(NULL), box(NULL) {}
	~JavaTileRenderer() { delete small; delete big; delete box; }
	void render(TileEntity* te, float x, float y, float z, float a) {
		JavaTileEntity* e = (JavaTileEntity*)te;
		if (e->block == JavaId::SKULL) skull(e, x, y, z);
		else if (e->block == JavaId::SHULKER_BOX) shulker(e, x, y, z, a);
		else if (e->block == JavaId::SPAWNER) cage(e, x, y, z, a);
		else if (e->block == JavaId::BANNER || e->block == JavaId::WALL_BANNER) flag(e, x, y, z, a);
		else if (e->block == JavaId::BEACON && e->v[0]) beam(e, x, y, z, a);
	}
	void onGraphicsReset() { if (small) small->onGraphicsReset(); if (big) big->onGraphicsReset(); if (box) box->onGraphicsReset(); }
private:
	struct Head: public bqf {
		Head(int h) { s = 64; t = h; box = new brs(this, 0, 0); box->m_a(-4.0f, -8.0f, -4.0f, 8, 8, 8, 0.0f); if (h == 64) { hat = new brs(this, 32, 0); hat->m_a(-4.0f, -8.0f, -4.0f, 8, 8, 8, 0.25f); } else hat = NULL; }
		brs* box, * hat;
	};
	struct Box: public bqf {
		Box() { s = 64; t = 64; base = new brs(this, 0, 28); base->m_a(-8.0f, -8.0f, -8.0f, 16, 8, 16, 0.0f); base->m_a(0.0f, 24.0f, 0.0f); lid = new brs(this, 0, 0); lid->m_a(-8.0f, -16.0f, -8.0f, 16, 12, 16, 0.0f); }
		brs *base, *lid;
	};
	/// The lid goes up half a block and three quarters round, as in Java
	void shulker(JavaTileEntity* e, float x, float y, float z, float a) {
		static const char* const C[16] = { "white", "orange", "magenta", "light_blue", "yellow", "lime", "pink", "gray", "silver", "cyan", "purple", "blue", "brown", "green", "red", "black" };
		if (!box) box = new Box();
		const float open = e->oOpenness + (e->openness - e->oOpenness) * a;
		glPushMatrix2();
		glDisable2(GL_CULL_FACE);
		bindTexture(std::string("mob/java/shulker/shulker_") + C[e->level->getData(e->x, e->y, e->z) & 15] + ".png");
		glTranslatef2(x + 0.5f, y + 1.5f, z + 0.5f);
		glScalef2(1, -1, -1);
		glTranslatef2(0, 1, 0);
		glScalef2(0.9995f, 0.9995f, 0.9995f);
		glTranslatef2(0, -1, 0);
		switch (e->face()) {
			case 0: glTranslatef2(0, 2, 0); glRotatef2(180, 1, 0, 0); break;
			case 2: glTranslatef2(0, 1, 1); glRotatef2(90, 1, 0, 0); glRotatef2(180, 0, 0, 1); break;
			case 3: glTranslatef2(0, 1, -1); glRotatef2(90, 1, 0, 0); break;
			case 4: glTranslatef2(-1, 1, 0); glRotatef2(90, 1, 0, 0); glRotatef2(-90, 0, 0, 1); break;
			case 5: glTranslatef2(1, 1, 0); glRotatef2(90, 1, 0, 0); glRotatef2(90, 0, 0, 1); break;
		}
		box->base->m_a(1 / 16.0f);
		box->lid->m_a(0.0f, 24.0f - open * 8, 0.0f);
		box->lid->g = open * 270 * Mth::DEGRAD;
		box->lid->m_a(1 / 16.0f);
		glEnable2(GL_CULL_FACE);
		glPopMatrix2();
	}
	void skull(JavaTileEntity* e, float x, float y, float z) {
		static const char* const T[] = { "skeleton/skeleton", "skeleton/wither_skeleton", "zombie/zombie", "steve", "creeper/creeper" };
		const int kind = e->v[0] < 5 && e->v[0] >= 0 ? e->v[0] : 0, face = e->level->getData(e->x, e->y, e->z) & 7;
		const bool tall = kind == 2 || kind == 3;
		if (!small) { small = new Head(32); big = new Head(64); }
		Head* h = tall ? big : small;
		float turn = e->v[1] * 22.5f;
		glPushMatrix2();
		glDisable2(GL_CULL_FACE);
		switch (face) {
			case 2: glTranslatef2(x + 0.5f, y + 0.25f, z + 0.74f); turn = 0; break;
			case 3: glTranslatef2(x + 0.5f, y + 0.25f, z + 0.26f); turn = 180; break;
			case 4: glTranslatef2(x + 0.74f, y + 0.25f, z + 0.5f); turn = 270; break;
			case 5: glTranslatef2(x + 0.26f, y + 0.25f, z + 0.5f); turn = 90; break;
			default: glTranslatef2(x + 0.5f, y, z + 0.5f);
		}
		glScalef2(-1, -1, 1);
		bindTexture(std::string("mob/java/") + T[kind] + ".png");
		h->box->g = turn * Mth::DEGRAD;
		h->box->m_a(1 / 16.0f);
		if (h->hat) { h->hat->g = h->box->g; h->hat->m_a(1 / 16.0f); }
		glEnable2(GL_CULL_FACE);
		glPopMatrix2();
	}
	void flag(JavaTileEntity* e, float x, float y, float z, float a) {
		static const float WAY[6] = { 0, 0, 180, 0, 90, -90 };
		const bool stands = e->block == JavaId::BANNER;
		const int data = e->level->getData(e->x, e->y, e->z);
		glPushMatrix2();
		glTranslatef2(x + 0.5f, y + 0.5f, z + 0.5f);
		glRotatef2(stands ? -data * 22.5f : WAY[data > 5 ? 0 : data], 0, 1, 0);
		if (!stands) glTranslatef2(0, -1 / 6.0f, -0.4375f);
		glScalef2(2 / 3.0f, -2 / 3.0f, -2 / 3.0f);
		const float wave = (e->x * 7 + e->y * 9 + e->z * 13) * 0.01f + getTimeS() * 0.2f;
		MoreRenderers::banner(e->v[0] & 15, ItemInstance::words(e->words), stands, (-0.0125f + 0.01f * Mth::cos((wave - (int)wave) * Mth::PI * 2)) * Mth::PI);
		glPopMatrix2();
	}
	void cage(JavaTileEntity* e, float x, float y, float z, float a) {
		Mob* m = MobFactory::getStaticTestMob(e->v[0], e->level);
		if (!m) return;
		const float s = 0.53125f / Mth::Max(1.0f, Mth::Max(m->bbWidth, m->bbHeight));
		m->setPos(e->x + 0.5f, (float)e->y, e->z + 0.5f);
		m->xOld = m->x; m->yOld = m->y; m->zOld = m->z;
		m->yRot = m->yRotO = m->yBodyRot = m->yBodyRotO = m->xRot = m->xRotO = 0;
		glPushMatrix2();
		glTranslatef2(x + 0.5f, y + 0.4f, z + 0.5f);
		glRotatef2((e->oSpin + (e->spin - e->oSpin) * a) * 10, 0, 1, 0);
		glTranslatef2(0, -0.2f, 0);
		glRotatef2(-30, 1, 0, 0);
		glScalef2(s, s, s);
		EntityRenderDispatcher::getInstance()->render(m, 0, m->heightOffset, 0, 0, a);
		glPopMatrix2();
	}
	void beam(JavaTileEntity* e, float x, float y, float z, float a) {
		bindTexture("mob/java/beacon_beam.png");
		glDisable2(GL_CULL_FACE);
		glPushMatrix2();
		glTranslatef2(x + 0.5f, y, z + 0.5f);
		glRotatef2((e->spin + a) * 2.25f, 0, 1, 0);
		const float v = -(e->spin + a) * 0.1f - Mth::floor(-(e->spin + a) * 0.1f), high = 128.0f - e->y, w = 0.2f;
		Tesselator& t = Tesselator::instance;
		t.begin();
		t.color(255, 255, 255, 255);
		for (int i = 0; i < 4; ++i) {
			const float x0 = (i == 0 || i == 3) ? -w : w, z0 = i < 2 ? -w : w, x1 = i < 2 ? w : -w, z1 = (i == 1 || i == 2) ? w : -w;
			for (float h = 0; h < high; h += 32) {
				const float h1 = Mth::Min(high, h + 32);
				t.vertexUV(x0, h, z0, 0, v); t.vertexUV(x1, h, z1, 1, v); t.vertexUV(x1, h1, z1, 1, v + (h1 - h) * 0.5f); t.vertexUV(x0, h1, z0, 0, v + (h1 - h) * 0.5f);
			}
		}
		t.draw();
		glPopMatrix2();
		glEnable2(GL_CULL_FACE);
	}
	Head* small, * big;
	Box* box;
};
#endif

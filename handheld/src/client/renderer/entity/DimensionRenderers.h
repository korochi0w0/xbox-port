#ifndef NET_MINECRAFT_CLIENT_RENDERER_ENTITY__DimensionRenderers_H__
#define NET_MINECRAFT_CLIENT_RENDERER_ENTITY__DimensionRenderers_H__

#include "MobRenderer.h"
#include "EntityRenderDispatcher.h"
#include "../Tesselator.h"
#include "../../model/DimensionModels.h"
#include "../../../world/level/Level.h"

class GhastRenderer: public MobRenderer
{
public:
	GhastRenderer(): MobRenderer(new GhastModel(), 0.5f) {}
protected:
	void scale(Mob* mob, float a) {
		// swells as it gets ready to fire
		const float c = Mth::Max(0, ((Ghast*)mob)->charge) / 20.0f;
		const float wide = 4.0f * (1 + c * 0.12f), high = 4.0f * (1 - c * 0.06f);
		// the model is anchored 24 units up; scale about the feet instead
		glScalef2(wide, high, wide);
		glTranslatef2(0, 1.1f, 0);
	}
};

class BlazeRenderer: public MobRenderer
{
public:
	BlazeRenderer(): MobRenderer(new BlazeModel(), 0.5f) {}
};

class MagmaCubeRenderer: public MobRenderer
{
public:
	MagmaCubeRenderer(): MobRenderer(cube = new MagmaCubeModel(), 0.25f) {}
protected:
	void scale(Mob* mob, float a) {
		MagmaCube* m = (MagmaCube*)mob;
		const float s = m->oSquish + (m->squish - m->oSquish) * a;
		cube->squish = s;
		const float k = 1 / (s * 0.5f + 1);
		glScalef2(k * m->size, 1 / k * m->size, k * m->size);
	}
private:
	MagmaCubeModel* cube;
};

/** Draws a mob, then its eyes again at full brightness. */
class GlowingEyesRenderer: public MobRenderer
{
public:
	GlowingEyesRenderer(Model* model, float shadow, const char* eyes): MobRenderer(model, shadow), eyes(eyes) {}
protected:
	int prepareArmor(Mob* mob, int layer, float a) {
		if (layer != 0) return -1;
		bindTexture(eyes);
		glEnable2(GL_BLEND);
		glBlendFunc2(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
		glColor4f2(1, 1, 1, 1);
		return 1;
	}
private:
	std::string eyes;
};

class EndermanRenderer: public GlowingEyesRenderer
{
public:
	EndermanRenderer(): GlowingEyesRenderer(m = new EndermanModel(), 0.5f, "mob/enderman_eyes.png") { setArmor(m); }
protected:
	void scale(Mob* mob, float a) { m->angry = ((Enderman*)mob)->isAngry(); }
	void setupPosition(Entity* mob, float x, float y, float z) {
		if (((Enderman*)mob)->isAngry()) { x += (Mth::random() - 0.5f) * 0.05f; z += (Mth::random() - 0.5f) * 0.05f; }
		MobRenderer::setupPosition(mob, x, y, z);
	}
private:
	EndermanModel* m;
};

class EnderDragonRenderer: public GlowingEyesRenderer
{
public:
	EnderDragonRenderer(): GlowingEyesRenderer(m = new EnderDragonModel(), 1, "mob/dragon_eyes.png") { setArmor(m); }
	void render(Entity* e, float x, float y, float z, float rot, float a) {
		EnderDragon* d = (EnderDragon*)e;
		Entity* crystal = d->crystalId ? d->level->getEntity(d->crystalId) : NULL;
		if (crystal) beam(x, y + 2, z, x + crystal->x - d->x, y + crystal->y + 1.2f - d->y, z + crystal->z - d->z);
		GlowingEyesRenderer::render(e, x, y, z, rot, a);
	}
protected:
	float getFlipDegrees(Mob* mob) { return 0; }
	void scale(Mob* mob, float a) {
		glTranslatef2(0, -0.6f, 0);
		glRotatef2(mob->xRotO + (mob->xRot - mob->xRotO) * a, 1, 0, 0);
	}
private:
	void beam(float x0, float y0, float z0, float x1, float y1, float z1) {
		glDisable2(GL_TEXTURE_2D);
		glDisable2(GL_CULL_FACE);
		glEnable2(GL_BLEND);
		glBlendFunc2(GL_SRC_ALPHA, GL_ONE);
		Tesselator& t = Tesselator::instance;
		t.begin();
		for (int i = 0; i < 2; ++i) {
			const float w = 0.18f, dx = i ? w : 0, dy = i ? 0 : w;
			t.color(255, 120, 240, 40);
			t.vertex(x0 - dx, y0 - dy, z0);
			t.vertex(x0 + dx, y0 + dy, z0);
			t.color(255, 190, 250, 200);
			t.vertex(x1 + dx, y1 + dy, z1);
			t.vertex(x1 - dx, y1 - dy, z1);
		}
		t.draw();
		glDisable2(GL_BLEND);
		glEnable2(GL_CULL_FACE);
		glEnable2(GL_TEXTURE_2D);
	}
	EnderDragonModel* m;
};

class EnderCrystalRenderer: public EntityRenderer
{
public:
	EnderCrystalRenderer(): glass(0, 0), core(32, 0), base(0, 16) {
		glass.addBox(-4, -4, -4, 8, 8, 8, 0);
		core.addBox(-4, -4, -4, 8, 8, 8, 0);
		base.addBox(-6, 0, -6, 12, 4, 12, 0);
	}
	void render(Entity* e, float x, float y, float z, float rot, float a) {
		const float time = ((EnderCrystal*)e)->time + a, s = 1 / 16.0f;
		const float lift = 0.3f + (Mth::sin(time * 0.1f) + 1) * 0.15f;
		glPushMatrix2();
		glTranslatef2(x, y, z);
		glScalef2(1.6f, 1.6f, 1.6f);
		glColor4f2(1, 1, 1, 1);
		glDisable2(GL_CULL_FACE);
		bindTexture("mob/endercrystal.png");
		base.render(s);
		glTranslatef2(0, 0.55f + lift, 0);
		glRotatef2(time * 3, 0, 1, 0);
		glRotatef2(55, 0.7071f, 0, 0.7071f);
		glass.render(s);
		glRotatef2(time * 2, 0, 1, 0);
		glScalef2(0.85f, 0.85f, 0.85f);
		glass.render(s);
		glRotatef2(time * 2, 1, 0, 0);
		glScalef2(0.85f, 0.85f, 0.85f);
		core.render(s);
		glEnable2(GL_CULL_FACE);
		glPopMatrix2();
	}
	void onGraphicsReset() { glass.onGraphicsReset(); core.onGraphicsReset(); base.onGraphicsReset(); }
private:
	ModelPart glass, core, base;
};

#endif

#ifndef CLIENT_RENDERER_ENTITY__ExperienceRenderers_H__
#define CLIENT_RENDERER_ENTITY__ExperienceRenderers_H__
#include "EntityRenderer.h"
#include "EntityRenderDispatcher.h"
#include "../Tesselator.h"
#include "../gles.h"
#include "../tileentity/TileEntityRenderer.h"
#include "../../model/Model.h"
#include "../../model/geom/ModelPart.h"
#include "../../../world/entity/ExperienceOrb.h"
#include "../../../world/level/tile/entity/EnchantTableEntity.h"
#include "../../../util/Mth.h"

class ExperienceOrbRenderer: public EntityRenderer
{
public:
	void render(Entity* e, float x, float y, float z, float rot, float a) {
		ExperienceOrb* orb = (ExperienceOrb*)e;
		const int n = orb->icon();
		const float u = (n % 4) * 0.25f, v = (n / 4) * 0.25f, c = (orb->age + a) / 2;
		bindTexture("item/xporb.png");
		glPushMatrix2();
		glTranslatef2(x, y + 0.1f, z);
		glRotatef2(180 - entityRenderDispatcher->playerRotY, 0, 1, 0);
		glRotatef2(-entityRenderDispatcher->playerRotX, 1, 0, 0);
		glScalef2(0.3f, 0.3f, 0.3f);
		glColor4f2((Mth::sin(c) + 1) * 0.5f, 1, (Mth::sin(c + 4.1887903f) + 1) * 0.1f, 1);
		Tesselator& t = Tesselator::instance;
		t.begin();
		t.vertexUV(-0.5f, -0.25f, 0, u, v + 0.25f);
		t.vertexUV(0.5f, -0.25f, 0, u + 0.25f, v + 0.25f);
		t.vertexUV(0.5f, 0.75f, 0, u + 0.25f, v);
		t.vertexUV(-0.5f, 0.75f, 0, u, v);
		t.draw();
		glColor4f2(1, 1, 1, 1);
		glPopMatrix2();
	}
};

/// Covers, pages and spine, as in Java's ModelBook
class BookModel: public Model
{
public:
	BookModel(): coverR(0, 0), coverL(16, 0), pagesR(0, 10), pagesL(12, 10), leaf1(24, 10), leaf2(24, 10), spine(12, 0) {
		ModelPart* all[7] = { &coverR, &coverL, &pagesR, &pagesL, &leaf1, &leaf2, &spine };
		for (int i = 0; i < 7; ++i) { all[i]->setModel(this); all[i]->setTexSize(64, 32); }
		coverR.addBox(-6, -5, 0, 6, 10, 0); coverL.addBox(0, -5, 0, 6, 10, 0);
		pagesR.addBox(0, -4, -0.99f, 5, 8, 1); pagesL.addBox(0, -4, -0.01f, 5, 8, 1);
		leaf1.addBox(0, -4, 0, 5, 8, 0); leaf2.addBox(0, -4, 0, 5, 8, 0);
		spine.addBox(-1, -5, 0, 2, 10, 0);
		coverR.z = -1; coverL.z = 1;
		spine.yRot = Mth::PI / 2;
	}
	void draw(float time, float page1, float page2, float open) {
		const float f = (Mth::sin(time * 0.02f) * 0.1f + 1.25f) * open;
		coverR.yRot = Mth::PI + f; coverL.yRot = -f;
		pagesR.yRot = f; pagesL.yRot = -f;
		leaf1.yRot = f - f * 2 * page1; leaf2.yRot = f - f * 2 * page2;
		pagesR.x = pagesL.x = leaf1.x = leaf2.x = Mth::sin(f);
		const float s = 1 / 16.0f;
		coverR.render(s); coverL.render(s); spine.render(s); pagesR.render(s); pagesL.render(s); leaf1.render(s); leaf2.render(s);
	}
private:
	ModelPart coverR, coverL, pagesR, pagesL, leaf1, leaf2, spine;
};

class EnchantTableRenderer: public TileEntityRenderer
{
public:
	void render(TileEntity* e, float x, float y, float z, float a) {
		EnchantTableEntity* t = (EnchantTableEntity*)e;
		const float time = t->time + a;
		float turn = t->rot - t->oRot;
		while (turn >= Mth::PI) turn -= Mth::PI * 2;
		while (turn < -Mth::PI) turn += Mth::PI * 2;
		glPushMatrix2();
		glTranslatef2(x + 0.5f, y + 0.75f + 0.1f + Mth::sin(time * 0.1f) * 0.01f, z + 0.5f);
		glRotatef2(-(t->oRot + turn * a) * Mth::RADDEG, 0, 1, 0);
		glRotatef2(80, 0, 0, 1);
		bindTexture("item/book.png");
		glDisable2(GL_CULL_FACE);
		const float flip = time * 0.02f; // the pages turn over by themselves
		model.draw(time, page(flip + 0.25f), page(flip + 0.75f), t->oOpen + (t->open - t->oOpen) * a);
		glEnable2(GL_CULL_FACE);
		glPopMatrix2();
	}
private:
	static float page(float f) { return Mth::clamp((f - Mth::floor(f)) * 1.6f - 0.3f, 0.0f, 1.0f); }
	BookModel model;
};
#endif

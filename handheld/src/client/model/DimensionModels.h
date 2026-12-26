#ifndef NET_MINECRAFT_CLIENT_MODEL__DimensionModels_H__
#define NET_MINECRAFT_CLIENT_MODEL__DimensionModels_H__

#include "Model.h"
#include "geom/ModelPart.h"
#include "../../util/Mth.h"
#include "../../util/Random.h"
#include "../../world/entity/monster/DimensionMobs.h"
#include "../../world/entity/boss/EnderDragon.h"
#include "../renderer/gles.h"

static const float MODEL_RAD = 3.14159265f / 180;

class GhastModel: public Model
{
public:
	ModelPart body, legs[9];
	GhastModel(): body(0, 0) {
		body.setModel(this);
		body.addBox(-8, -8, -8, 16, 16, 16, 0);
		body.setPos(0, 8, 0);
		Random r(1660);
		for (int i = 0; i < 9; ++i) {
			legs[i].setModel(this);
			legs[i].addBox(-1, 0, -1, 2, 8 + r.nextInt(7), 2, 0);
			legs[i].setPos((i % 3 - 1) * 5.0f + (i / 3 == 1 ? 1.5f : 0), 15, (i / 3 - 1) * 5.0f);
		}
	}
	void render(Entity* e, float time, float r, float bob, float yRot, float xRot, float scale) {
		for (int i = 0; i < 9; ++i) legs[i].xRot = 0.2f * Mth::sin(bob * 0.3f + i) + 0.4f;
		body.render(scale);
		for (int i = 0; i < 9; ++i) legs[i].render(scale);
	}
	void onGraphicsReset() { body.onGraphicsReset(); for (int i = 0; i < 9; ++i) legs[i].onGraphicsReset(); }
};

class BlazeModel: public Model
{
public:
	ModelPart head, rods[12];
	BlazeModel(): head(0, 0) {
		head.setModel(this);
		head.addBox(-4, -4, -4, 8, 8, 8, 0);
		for (int i = 0; i < 12; ++i) {
			rods[i].setModel(this);
			rods[i].texOffs(0, 16);
			rods[i].addBox(-1, 0, -1, 2, 8, 2, 0);
		}
	}
	void render(Entity* e, float time, float r, float bob, float yRot, float xRot, float scale) {
		// three rings of four, turning at different speeds
		static const float radius[3] = { 9, 7, 5 }, height[3] = { -2, 4, 11 }, speed[3] = { -0.18f, 0.12f, -0.09f };
		for (int i = 0; i < 12; ++i) {
			const int ring = i / 4;
			const float a = bob * speed[ring] + (i & 3) * Mth::PI / 2 + ring * 0.5f;
			rods[i].setPos(Mth::cos(a) * radius[ring], height[ring] + Mth::cos((i + bob) * 0.25f), Mth::sin(a) * radius[ring]);
		}
		head.yRot = yRot * MODEL_RAD;
		head.xRot = xRot * MODEL_RAD;
		head.render(scale);
		for (int i = 0; i < 12; ++i) rods[i].render(scale);
	}
	void onGraphicsReset() { head.onGraphicsReset(); for (int i = 0; i < 12; ++i) rods[i].onGraphicsReset(); }
};

class MagmaCubeModel: public Model
{
public:
	ModelPart slices[8], core;
	float squish;
	MagmaCubeModel(): core(0, 16), squish(0) {
		core.setModel(this);
		core.addBox(-2, 18, -2, 4, 4, 4, 0);
		for (int i = 0; i < 8; ++i) {
			slices[i].setModel(this);
			slices[i].texOffs(i == 2 || i == 3 ? 24 : 0, i == 2 ? 10 : i == 3 ? 19 : i);
			slices[i].addBox(-4, 16.0f + i, -4, 8, 1, 8, 0);
		}
	}
	void render(Entity* e, float time, float r, float bob, float yRot, float xRot, float scale) {
		// comes apart like a concertina as it jumps
		const float s = squish > 0 ? squish : 0;
		core.render(scale);
		for (int i = 0; i < 8; ++i) {
			slices[i].y = -(4 - i) * s * 1.7f;
			slices[i].render(scale);
		}
	}
	void onGraphicsReset() { core.onGraphicsReset(); for (int i = 0; i < 8; ++i) slices[i].onGraphicsReset(); }
};

class EndermanModel: public Model
{
public:
	ModelPart head, jaw, body, arm0, arm1, leg0, leg1;
	bool angry;
	EndermanModel(): head(0, 0), jaw(0, 16), body(32, 16), arm0(56, 0), arm1(56, 0), leg0(56, 0), leg1(56, 0), angry(false) {
		ModelPart* parts[7] = { &head, &jaw, &body, &arm0, &arm1, &leg0, &leg1 };
		for (int i = 0; i < 7; ++i) parts[i]->setModel(this);
		head.addBox(-4, -8, -4, 8, 8, 8, 0);
		jaw.addBox(-4, -8, -4, 8, 8, 8, -0.5f);
		body.addBox(-4, 0, -2, 8, 12, 4, 0);
		arm0.addBox(-1, -2, -1, 2, 30, 2, 0);
		arm1.addBox(-1, -2, -1, 2, 30, 2, 0);
		leg0.addBox(-1, 0, -1, 2, 30, 2, 0);
		leg1.addBox(-1, 0, -1, 2, 30, 2, 0);
		// feet at 24, like every other model here
		body.setPos(0, -18, 0);
		arm0.setPos(-5, -16, 0);
		arm1.setPos(5, -16, 0);
		leg0.setPos(-2, -6, 0);
		leg1.setPos(2, -6, 0);
	}
	void render(Entity* e, float time, float r, float bob, float yRot, float xRot, float scale) {
		head.setPos(0, angry ? -22.0f : -18.0f, 0);
		jaw.setPos(0, -18, 0);
		head.yRot = jaw.yRot = yRot * MODEL_RAD;
		head.xRot = jaw.xRot = xRot * MODEL_RAD;
		const float swing = Mth::cos(time * 0.6662f) * 0.5f * r;
		leg0.xRot = swing; leg1.xRot = -swing;
		arm0.xRot = -swing; arm1.xRot = swing;
		arm0.zRot = 0.05f + Mth::cos(bob * 0.09f) * 0.04f;
		arm1.zRot = -arm0.zRot;
		if (attackTime > 0) arm0.xRot = arm1.xRot = -Mth::sin(attackTime * Mth::PI) * 1.4f;
		head.render(scale);
		if (angry) jaw.render(scale);
		body.render(scale);
		arm0.render(scale); arm1.render(scale);
		leg0.render(scale); leg1.render(scale);
	}
	void onGraphicsReset() {
		ModelPart* parts[7] = { &head, &jaw, &body, &arm0, &arm1, &leg0, &leg1 };
		for (int i = 0; i < 7; ++i) parts[i]->onGraphicsReset();
	}
};

/// The parts and sheet layout of the Java Edition dragon, 256x256
class EnderDragonModel: public Model
{
public:
	enum { LEFT, RIGHT };
	ModelPart body, head, jaw, neck, wing, wingTip, frontLeg, frontTip, frontFoot, rearLeg, rearTip, rearFoot;
	EnderDragonModel(): alpha(0) {
		ModelPart* p[NUM]; list(p);
		for (int i = 0; i < NUM; ++i) { p[i]->setModel(this); p[i]->setTexSize(256, 256); }
		add(body, 0, 0, -12, 0, -16, 24, 24, 64);
		for (int i = 0; i < 3; ++i) add(body, 220, 53, -1, -6, -10 + i * 20.0f, 2, 6, 12);
		body.setPos(0, 4, 8);
		add(head, 176, 44, -6, -1, -24, 12, 5, 16);
		add(head, 112, 30, -8, -8, -10, 16, 16, 16);
		head.mirror = true;
		add(head, 0, 0, -5, -12, -4, 2, 4, 6);
		add(head, 112, 0, -5, -3, -22, 2, 2, 4);
		head.mirror = false;
		add(head, 0, 0, 3, -12, -4, 2, 4, 6);
		add(head, 112, 0, 3, -3, -22, 2, 2, 4);
		add(jaw, 176, 65, -6, 0, -16, 12, 4, 16);
		jaw.setPos(0, 4, -8);
		add(neck, 192, 104, -5, -5, -5, 10, 10, 10);
		add(neck, 48, 0, -1, -9, -3, 2, 4, 6);
		add(wing, 112, 88, -56, -4, -4, 56, 8, 8);
		add(wing, -56, 88, -56, 0, 2, 56, 0, 56);
		wing.setPos(-12, 5, 2);
		add(wingTip, 112, 136, -56, -2, -2, 56, 4, 4);
		add(wingTip, -56, 144, -56, 0, 2, 56, 0, 56);
		wingTip.setPos(-56, 0, 0);
		add(frontLeg, 112, 104, -4, -4, -4, 8, 24, 8);   frontLeg.setPos(-12, 20, 2);
		add(frontTip, 226, 138, -3, -1, -3, 6, 24, 6);   frontTip.setPos(0, 20, -1);
		add(frontFoot, 144, 104, -4, 0, -12, 8, 4, 16);  frontFoot.setPos(0, 23, 0);
		add(rearLeg, 0, 0, -8, -4, -8, 16, 32, 16);      rearLeg.setPos(-16, 16, 42);
		add(rearTip, 196, 0, -6, -2, 0, 12, 32, 12);     rearTip.setPos(0, 32, -4);
		add(rearFoot, 112, 0, -9, 0, -20, 18, 6, 24);    rearFoot.setPos(0, 31, 4);
	}
	void render(Entity* e, float time, float r, float bob, float yRot, float xRot, float scale) {
		EnderDragon* d = (EnderDragon*)e;
		const float flap = (d->oFlap + (d->flap - d->oFlap) * alpha) * Mth::PI * 2;
		const float wave = bob * 0.12f;

		body.render(scale);

		// neck, curving up into the head
		float y = 20, z = -12;
		for (int i = 0; i < 5; ++i) {
			link(Mth::sin(wave + i * 0.5f) * 2, y, z, -0.25f + i * 0.1f, scale);
			z -= 9.4f; y -= 1.6f - i * 0.5f;
		}
		glPushMatrix2();
		glTranslatef2(Mth::sin(wave + 2.6f) * 2 * scale, y * scale, (z - 2) * scale);
		glRotatef2(6, 1, 0, 0);
		head.render(scale);
		jaw.xRot = 0.1f + (Mth::sin(flap) + 1) * 0.12f;
		jaw.render(scale);
		glPopMatrix2();

		y = 10; z = 60;
		for (int i = 0; i < 12; ++i) {
			link(Mth::sin(wave * 1.3f - i * 0.45f) * i, y + Mth::cos(wave - i * 0.3f) * i * 0.4f, z, 0, scale);
			z += 10;
		}

		// the right half is the left one seen in a mirror
		for (int side = 0; side < 2; ++side) {
			glPushMatrix2();
			if (side == RIGHT) { glScalef2(-1, 1, 1); glCullFace(GL_FRONT); }

			glPushMatrix2();
			at(wing, scale);
			glRotatef2(-14 + Mth::cos(flap) * 11, 1, 0, 0);
			glRotatef2(14, 0, 1, 0);
			glRotatef2((Mth::sin(flap) + 0.125f) * 46, 0, 0, 1);
			drawAtOrigin(wing, scale);
			at(wingTip, scale);
			glRotatef2(-(Mth::sin(flap + 2) + 0.5f) * 43, 0, 0, 1);
			drawAtOrigin(wingTip, scale);
			glPopMatrix2();

			leg(frontLeg, frontTip, frontFoot, 74, -29, 43, scale);
			leg(rearLeg, rearTip, rearFoot, 57, 29, 43, scale);
			glPopMatrix2();
		}
		glCullFace(GL_BACK);
	}
	void prepareMobModel(Mob* mob, float time, float r, float a) { alpha = a; }
	void onGraphicsReset() { ModelPart* p[NUM]; list(p); for (int i = 0; i < NUM; ++i) p[i]->onGraphicsReset(); }
private:
	static const int NUM = 12;
	float alpha;

	void list(ModelPart** p) {
		ModelPart* all[NUM] = { &body, &head, &jaw, &neck, &wing, &wingTip, &frontLeg, &frontTip, &frontFoot, &rearLeg, &rearTip, &rearFoot };
		for (int i = 0; i < NUM; ++i) p[i] = all[i];
	}
	static void add(ModelPart& p, int u, int v, float x, float y, float z, int w, int h, int d) {
		p.texOffs(u, v);
		p.addBox(x, y, z, w, h, d, 0);
	}
	static void at(const ModelPart& p, float s) { glTranslatef2(p.x * s, p.y * s, p.z * s); }
	static void drawAtOrigin(ModelPart& p, float s) {
		const float x = p.x, y = p.y, z = p.z;
		p.setPos(0, 0, 0); p.render(s); p.setPos(x, y, z);
	}
	void leg(ModelPart& upper, ModelPart& lower, ModelPart& foot, float a, float b, float c, float s) {
		glPushMatrix2();
		at(upper, s); glRotatef2(a, 1, 0, 0); drawAtOrigin(upper, s);
		at(lower, s); glRotatef2(b, 1, 0, 0); drawAtOrigin(lower, s);
		at(foot, s);  glRotatef2(c, 1, 0, 0); drawAtOrigin(foot, s);
		glPopMatrix2();
	}
	void link(float x, float y, float z, float xr, float scale) { neck.setPos(x, y, z); neck.xRot = xr; neck.render(scale); }
};

#endif

#ifndef NET_MINECRAFT_CLIENT_RENDERER_ENTITY__JavaMobRenderers_H__
#define NET_MINECRAFT_CLIENT_RENDERER_ENTITY__JavaMobRenderers_H__

#include "MobRenderer.h"
#include "HumanoidMobRenderer.h"
#include "EntityRenderDispatcher.h"
#include "ItemSpriteRenderer.h"
#include "../TileRenderer.h"
#include "../ItemInHandRenderer.h"
#include "../Tesselator.h"
#include "../../model/ModelInclude.h"
#include "../../model/SpiderModel.h"
#include "../../model/JavaModels.h"
#include "../../../world/item/JavaItems.h"
#include "../../../world/entity/projectile/ThrownPotion.h"
#include "../../../world/entity/projectile/Fireball.h"
#include "../../../world/entity/Vehicles.h"
#include "../../../world/level/tile/JavaTiles.h"

/// A head on its own: the wither's shots
class SkullModel: public bqf {
public:
	SkullModel() { s = 64; t = 64; head = new brs(this, 0, 35); head->m_a(-4.0f, -8.0f, -4.0f, 8, 8, 8, 0.0f); }
	void m_a(Entity*, float, float, float, float yRot, float xRot, float scale) { head->g = yRot * Mth::DEGRAD; head->f = xRot * Mth::DEGRAD; head->m_a(scale); }
	brs* head;
};

/** One Java model; made when first seen, so that nothing is spent on creatures that never turn up. */
class JavaMobRenderer: public MobRenderer
{
	typedef MobTypes M;
public:
	JavaMobRenderer(int type): MobRenderer(make(type), MobKind::get(type)->shadow), type(type), extra(NULL) {
		if (type == M::Slime) { extra = new bqy(0); setArmor(extra); }
		if (type == M::Stray) { extra = biped(0.25f, false); setArmor(extra); }
		if (type == M::Wolf || type == M::Horse || type == M::CaveSpider) setArmor(model);
	}
	~JavaMobRenderer() { delete extra; }

	void render(Entity* e, float x, float y, float z, float rot, float a) {
		JavaMob* m = (JavaMob*)e;
		if (m->effect(MobEffect::INVISIBLE)) return;
		if (type == M::Shulker) shadowRadius = 0;
		if (type == M::Slime) shadowRadius = 0.25f * m->cube;
		pose(m);
		MobRenderer::render(e, x, y, z, rot, a);
		if (m->beam > 0) beam(m, x, y, z, a);
	}
protected:
	static bpx* biped(float grow, bool thin) {
		bpx* b = new bpx(grow, 0, 64, 32);
		if (!thin) return b;
		// a skeleton's arms and legs
		b->h = new brs(b, 40, 16); b->h->m_a(-1.0f, -2.0f, -1.0f, 2, 12, 2, grow); b->h->m_a(-5.0f, 2.0f, 0.0f);
		b->i = new brs(b, 40, 16); b->i->i = true; b->i->m_a(-1.0f, -2.0f, -1.0f, 2, 12, 2, grow); b->i->m_a(5.0f, 2.0f, 0.0f);
		b->j = new brs(b, 0, 16); b->j->m_a(-1.0f, 0.0f, -1.0f, 2, 12, 2, grow); b->j->m_a(-2.0f, 12.0f, 0.0f);
		b->k = new brs(b, 0, 16); b->k->i = true; b->k->m_a(-1.0f, 0.0f, -1.0f, 2, 12, 2, grow); b->k->m_a(2.0f, 12.0f, 0.0f);
		return b;
	}
	static Model* make(int t) {
		switch (t) {
			case M::Squid: return new brb();
			case M::Wolf: return new brkWolf();
			case M::Ocelot: return new bqg();
			case M::Rabbit: return new bqn();
			case M::Horse: case M::Donkey: case M::Mule: case M::SkeletonHorse: case M::ZombieHorse: return new bpv();
			case M::Llama: return new bqc(0);
			case M::Parrot: return new bqh();
			case M::PolarBear: return new bqk();
			case M::Mooshroom: return new CowModel();
			case M::Bat: return new bpg();
			case M::Villager: return new brg(0);
			case M::IronGolem: return new brf();
			case M::SnowMan: return new bqz();
			case M::Slime: return new bqy(16);
			case M::CaveSpider: return new SpiderModel();
			case M::Silverfish: return new bqu();
			case M::Endermite: return new bpr();
			case M::Witch: return new bri(0);
			case M::Guardian: case M::ElderGuardian: return new bpu();
			case M::Stray: case M::WitherSkeleton: return biped(0, true);
			case M::ZombieVillager: return new brh();
			case M::Vindicator: case M::Evoker: case M::Illusioner: return new bpy(0, 0, 64, 64);
			case M::Vex: return new bre();
			case M::Shulker: return new bqs();
			case M::Wither: return new brj(0);
		}
		return new bpx(0, 0, 64, 64); // husk and giant
	}
	bool isBiped() const { return type == M::Husk || type == M::Giant || type == M::Stray || type == M::WitherSkeleton || type == M::ZombieVillager; }

	void pose(JavaMob* m) {
		if (!isBiped()) return;
		const bool bow = type == M::Stray;
		((bpx*)model)->pose = bow ? 2 : 1;
		if (extra) ((bpx*)extra)->pose = bow ? 2 : 1;
	}

	void scale(Mob* mob, float a) {
		JavaMob* m = (JavaMob*)mob;
		float s = 1;
		switch (type) {
			case M::Squid: glTranslatef2(0, 0.4f, 0); break;
			case M::CaveSpider: s = 0.7f; break;
			case M::Husk: s = 1.0625f; break;
			case M::WitherSkeleton: s = 1.2f; break;
			case M::Giant: s = 6; break;
			case M::ElderGuardian: s = 2.35f; break;
			case M::Villager: s = m->isBaby() ? 0.46875f : 0.9375f; break;
			case M::Witch: case M::Vindicator: case M::Evoker: case M::Illusioner: s = 0.9375f; break;
			case M::Ocelot: s = m->isTame() ? 0.8f : 1; break;
			case M::Donkey: s = 0.87f; break;
			case M::Mule: s = 0.92f; break;
			case M::PolarBear: s = 1.2f; break;
			case M::Vex: s = 0.4f; break;
			case M::Bat: s = 0.35f; glTranslatef2(0, m->resting() ? -0.1f : -0.1f + Mth::cos((m->tickCount + a) * 0.3f) * 0.1f, 0); break;
			case M::Wither: s = m->spawning() > 0 ? 2 - m->spawning() / 220.0f * 0.5f : 2; break;
			case M::Slime: {
				const float sq = (m->oSquish + (m->squish - m->oSquish) * a) / (m->cube * 0.5f + 1), k = 1 / (sq + 1);
				glScalef2(k * m->cube * 0.999f, 1 / k * m->cube * 0.999f, k * m->cube * 0.999f);
				return;
			}
		}
		if (s != 1) glScalef2(s, s, s);
	}
	float getBob(Mob* mob, float a) {
		JavaMob* m = (JavaMob*)mob;
		if (type == M::Squid) return (Mth::sin(m->tail(a) * 1.5f) + 1) * 0.35f; // how far its arms are spread
		if (type == M::Wolf) return m->isTame() ? (0.55f - (20 - m->health) * 0.02f) * Mth::PI : m->angry() ? 1.5393804f : 0.62831855f;
		if (type == M::Parrot) return m->flying() ? (Mth::sin((m->tickCount + a) * 1.4f) + 1) : 0;
		return MobRenderer::getBob(mob, a);
	}
	float getFlipDegrees(Mob*) { return type == M::CaveSpider || type == M::Silverfish || type == M::Endermite ? 180.0f : 90.0f; }

	int prepareArmor(Mob* mob, int layer, float a) {
		JavaMob* m = (JavaMob*)mob;
		if (layer == 1 && type == M::Horse && m->barding) {
			static const char* const T[] = { "iron", "gold", "diamond" };
			bindTexture(std::string("mob/java/horse/horse_armor_") + T[(m->barding - 1) % 3] + ".png");
			return 1;
		}
		if (layer) return -1;
		if (type == M::Slime) { bindTexture(m->getTexture()); glEnable2(GL_BLEND); glBlendFunc2(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); return 1; }
		if (type == M::Stray) { bindTexture("mob/java/skeleton/stray_overlay.png"); return 1; }
		if (type == M::Wolf && m->isTame()) { bindTexture("mob/java/wolf/wolf_collar.png"); const float b = m->getBrightness(a); glColor4f2(0.7f * b, 0.15f * b, 0.13f * b, 1); return 1; }
		if (type == M::Horse && m->variant / 7 % 5) {
			static const char* const T[] = { "", "white", "whitefield", "whitedots", "blackdots" };
			bindTexture(std::string("mob/java/horse/horse_markings_") + T[m->variant / 7 % 5] + ".png");
			glEnable2(GL_BLEND); glBlendFunc2(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
			return 1;
		}
		if (type == M::CaveSpider) { bindTexture("mob/java/spider_eyes.png"); glEnable2(GL_BLEND); glBlendFunc2(GL_ONE, GL_ONE); glColor4f2(1, 1, 1, 1); return 1; }
		return -1;
	}

	void additionalRendering(Mob* mob, float a) {
		JavaMob* m = (JavaMob*)mob;
		const float br = m->getBrightness(a);
		glColor4f2(br, br, br, 1);
		if (type == M::Mooshroom && !m->isBaby()) {
			bindTexture("terrain.png");
			glEnable2(GL_CULL_FACE);
			for (int i = 0; i < 3; ++i) {
				glPushMatrix2();
				if (i == 0) { glTranslatef2(0.2f, -0.35f, 0.5f); glRotatef2(42, 0, 1, 0); }
				else if (i == 1) { glTranslatef2(0.3f, -0.35f, -0.1f); glRotatef2(84, 0, 1, 0); }
				else { ((CowModel*)model)->head.translateTo(1 / 16.0f); glTranslatef2(0, -0.7f, -0.2f); glRotatef2(12, 0, 1, 0); }
				glScalef2(1, -1, 1);
				glTranslatef2(-0.5f, i == 2 ? -0.5f : -0.5f, -0.5f);
				tiles.renderTile(Tile::mushroom2, 0);
				glPopMatrix2();
			}
			glDisable2(GL_CULL_FACE);
			return;
		}
		if (type == M::SnowMan && !m->resting()) {
			bindTexture("terrain.png");
			glPushMatrix2();
			((bqz*)model)->c->m_c(1 / 16.0f);
			glTranslatef2(0, -0.34375f, 0);
			glRotatef2(180, 0, 1, 0);
			glScalef2(0.625f, -0.625f, -0.625f);
			tiles.renderTile(Tile::tiles[JavaId::PUMPKIN], 0);
			glPopMatrix2();
			return;
		}
		ItemInstance* item = m->getCarriedItem();
		if (!item || !Item::items[item->id]) return;
		glPushMatrix2();
		if (isBiped()) ((bpx*)model)->h->m_c(1 / 16.0f);
		else ((bpy*)model)->h->m_c(1 / 16.0f);
		glRotatef2(-90, 1, 0, 0);
		glRotatef2(180, 0, 1, 0);
		glTranslatef2(1 / 16.0f, 0.125f, -0.625f);
		entityRenderDispatcher->itemInHandRenderer->renderHeld(m, item, ItemInHandRenderer::THIRD);
		glPopMatrix2();
	}

	void beam(JavaMob* m, float x, float y, float z, float a) {
		Entity* t = m->target();
		if (!t) return;
		const float ex = x + (t->xOld + (t->x - t->xOld) * a) - (m->xOld + (m->x - m->xOld) * a);
		const float ey = y + (t->yOld + (t->y - t->yOld) * a) - t->heightOffset + t->bbHeight * 0.5f - (m->yOld + (m->y - m->yOld) * a);
		const float ez = z + (t->zOld + (t->z - t->zOld) * a) - (m->zOld + (m->z - m->zOld) * a), k = Mth::Min(1.0f, m->beam / 80.0f);
		bindTexture("mob/java/guardian_beam.png");
		glDisable2(GL_CULL_FACE);
		Tesselator& q = Tesselator::instance;
		const float y0 = y + m->bbHeight * 0.5f, v = (m->tickCount + a) * 0.1f - Mth::floor((m->tickCount + a) * 0.1f), w = 0.1f;
		q.begin();
		q.color((int)(64 + 191 * k), (int)(32 + 159 * k), (int)(128 - 64 * k), 255);
		for (int i = 0; i < 2; ++i) {
			const float dx = i ? w : 0, dy = i ? 0 : w;
			q.vertexUV(x - dx, y0 - dy, z, 0, v); q.vertexUV(x + dx, y0 + dy, z, 0.5f, v);
			q.vertexUV(ex + dx, ey + dy, ez, 0.5f, v + 1); q.vertexUV(ex - dx, ey - dy, ez, 0, v + 1);
		}
		q.draw();
		glEnable2(GL_CULL_FACE);
	}
private:
	int type;
	Model* extra;
	TileRenderer tiles;
};

class JavaMobRenderers: public EntityRenderer
{
public:
	JavaMobRenderers() { memset(made, 0, sizeof(made)); }
	~JavaMobRenderers() { for (int i = 0; i < 64; ++i) delete made[i]; }
	void render(Entity* e, float x, float y, float z, float rot, float a) {
		JavaMobRenderer*& r = made[e->getEntityTypeId() & 63];
		if (!r) { r = new JavaMobRenderer(e->getEntityTypeId()); r->init(entityRenderDispatcher); }
		r->render(e, x, y, z, rot, a);
		shadowRadius = 0;
	}
	void onGraphicsReset() { for (int i = 0; i < 64; ++i) if (made[i]) made[i]->onGraphicsReset(); }
private:
	JavaMobRenderer* made[64];
};

/** Things that are one Java model and nothing else. */
class JavaThingRenderer: public EntityRenderer
{
public:
	JavaThingRenderer(int kind): kind(kind), model(NULL) {}
	~JavaThingRenderer() { delete model; }
	void render(Entity* e, float x, float y, float z, float rot, float a) {
		if (!model) model = kind == ER_FANGS_RENDERER ? (Model*)new bps() : kind == ER_SHULKERBULLET_RENDERER ? (Model*)new bqr() : kind == ER_SKULLSHOT_RENDERER ? (Model*)new SkullModel()
			: kind == ER_BOAT_RENDERER ? (Model*)new bpj() : (Model*)new bqe();
		const float s = 1 / 16.0f, time = e->tickCount + a;
		glPushMatrix2();
		glDisable2(GL_CULL_FACE);
		switch (kind) {
			case ER_FANGS_RENDERER: {
				const float bite = ((EvokerFangs*)e)->bite(a);
				if (bite <= 0) break;
				glTranslatef2(x, y, z);
				glRotatef2(90 - e->yRot, 0, 1, 0);
				glScalef2(-2, -2, 2);
				glTranslatef2(0, -0.626f, 0);
				bindTexture("mob/java/illager/fangs.png");
				((bqf*)model)->m_a(e, bite, 0, 0, e->yRot, e->xRot, s);
				break;
			}
			case ER_SHULKERBULLET_RENDERER:
				glTranslatef2(x, y + 0.15f, z);
				glRotatef2(Mth::sin(time * 0.1f) * 180, 0, 1, 0);
				glRotatef2(Mth::cos(time * 0.1f) * 180, 1, 0, 0);
				glScalef2(-0.5f, -0.5f, 0.5f);
				bindTexture("mob/java/shulker/spark.png");
				((bqf*)model)->m_a(e, 0, 0, 0, e->yRot, e->xRot, s);
				break;
			case ER_SKULLSHOT_RENDERER:
				glTranslatef2(x, y, z);
				glScalef2(-1, -1, 1);
				bindTexture("mob/java/wither/wither.png");
				((bqf*)model)->m_a(e, 0, 0, 0, Mth::atan2(e->xd, e->zd) * Mth::RADDEG, 0, s);
				break;
			case ER_BOAT_RENDERER: {
				Boat* b = (Boat*)e;
				static const char* const W[] = { "oak", "spruce", "birch", "jungle", "acacia", "darkoak" };
				glTranslatef2(x, y + 0.375f, z);
				glRotatef2(180 - rot, 0, 1, 0);
				if (b->hurtTicks > 0) glRotatef2(Mth::sin((float)b->hurtTicks) * b->hurtTicks * 0.6f, 1, 0, 0);
				bindTexture(std::string("mob/java/boat/boat_") + W[b->wood % 6] + ".png");
				glScalef2(-1, -1, 1);
				((bqf*)model)->m_a(e, a, 0, -0.1f, 0, 0, s);
				break;
			}
			case ER_MINECART_RENDERER: {
				Minecart* c = (Minecart*)e;
				glTranslatef2(x, y + 0.375f, z);
				glRotatef2(180 - rot, 0, 1, 0);
				glRotatef2(-(e->xRotO + (e->xRot - e->xRotO) * a), 0, 0, 1);
				if (c->hurtTicks > 0) glRotatef2(Mth::sin((float)c->hurtTicks) * c->hurtTicks * 0.6f, 1, 0, 0);
				static const int LOAD[] = { 0, 54, 61, 46, 154, 137 };
				if (c->load && Tile::tiles[LOAD[c->load]]) {
					bindTexture("terrain.png");
					glPushMatrix2();
					glEnable2(GL_CULL_FACE);
					glScalef2(0.75f, 0.75f, 0.75f);
					glTranslatef2(0, 0.125f, 0);
					glRotatef2(90, 0, 1, 0);
					tiles.renderTile(Tile::tiles[LOAD[c->load]], c->load == 2 ? 3 : 0);
					glDisable2(GL_CULL_FACE);
					glPopMatrix2();
				}
				bindTexture("mob/java/minecart.png");
				glScalef2(-1, -1, 1);
				((bqf*)model)->m_a(e, 0, 0, -0.1f, 0, 0, s);
				break;
			}
		}
		glEnable2(GL_CULL_FACE);
		glPopMatrix2();
	}
	void onGraphicsReset() { if (model) model->onGraphicsReset(); }
private:
	int kind;
	Model* model;
	TileRenderer tiles;
};

class NoRenderer: public EntityRenderer { public: void render(Entity*, float, float, float, float, float) {} };

class PotionRenderer: public ItemSpriteRenderer
{
public:
	PotionRenderer(): ItemSpriteRenderer(0) {}
	void render(Entity* e, float x, float y, float z, float rot, float a) {
		ThrownPotion* p = (ThrownPotion*)e;
		icon = JavaItems::potionIcon(p->lingers ? 2 : 1, p->potion);
		ItemSpriteRenderer::render(e, x, y, z, rot, a);
	}
};

/** The bobber and its line back to the rod. */
class HookRenderer: public EntityRenderer
{
public:
	void render(Entity* e, float x, float y, float z, float rot, float a) {
		FishingHook* h = (FishingHook*)e;
		glPushMatrix2();
		glTranslatef2(x, y, z);
		glScalef2(0.5f, 0.5f, 0.5f);
		bindTexture("particles.png");
		glRotatef2(180 - entityRenderDispatcher->playerRotY, 0, 1, 0);
		glRotatef2(-entityRenderDispatcher->playerRotX, 1, 0, 0);
		Tesselator& t = Tesselator::instance;
		const float u0 = 8 / 128.0f, u1 = 16 / 128.0f, v0 = 16 / 128.0f, v1 = 24 / 128.0f;
		t.begin();
		t.vertexUV(-0.5f, -0.5f, 0, u0, v1); t.vertexUV(0.5f, -0.5f, 0, u1, v1); t.vertexUV(0.5f, 0.5f, 0, u1, v0); t.vertexUV(-0.5f, 0.5f, 0, u0, v0);
		t.draw();
		glPopMatrix2();
		Entity* p = h->owner();
		if (!p) return;
		const float yr = (p->yRotO + (p->yRot - p->yRotO) * a) * Mth::DEGRAD, xr = (p->xRotO + (p->xRot - p->xRotO) * a) * Mth::DEGRAD, s = Mth::sin(yr), c = Mth::cos(yr);
		const float side = p->isPlayer() && !entityRenderDispatcher->options->thirdPersonView ? 0.49f : 0.36f; // the tip of the rod in the picture
		const float tx = x + p->xOld + (p->x - p->xOld) * a - (e->xOld + (e->x - e->xOld) * a) - c * side - s * Mth::cos(xr) * 0.8f;
		const float ty = y + p->yOld + (p->y - p->yOld) * a - (e->yOld + (e->y - e->yOld) * a) - Mth::sin(xr) * 0.8f + 0.05f;
		const float tz = z + p->zOld + (p->z - p->zOld) * a - (e->zOld + (e->z - e->zOld) * a) - s * side + c * Mth::cos(xr) * 0.8f;
		glDisable2(GL_TEXTURE_2D);
		glDisable2(GL_CULL_FACE);
		t.begin();
		t.color(0, 0, 0, 255);
		for (int i = 0; i < 8; ++i) {
			const float k0 = i / 8.0f, k1 = (i + 1) / 8.0f, w = 0.006f;
			#define AT(k, up) t.vertex(x + (tx - x) * (k), y + (ty - y) * ((k) * (k) + (k)) * 0.5f + 0.12f * (1 - (k)) + (up), z + (tz - z) * (k))
			AT(k0, -w); AT(k1, -w); AT(k1, w); AT(k0, w);
			#undef AT
		}
		t.draw();
		glEnable2(GL_CULL_FACE);
		glEnable2(GL_TEXTURE_2D);
	}
};
#endif

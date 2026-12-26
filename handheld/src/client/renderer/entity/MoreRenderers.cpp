#include "MoreRenderers.h"
#include "EntityRenderDispatcher.h"
#include "../ItemInHandRenderer.h"
#include "../Tesselator.h"
#include "../Textures.h"
#include "../gles.h"
#include "../../model/HumanoidModel.h"
#include "../../model/JavaModelKit.h"
#include "../../../platform/time.h"
#include "../../../world/entity/MoreThings.h"
#include "../../../world/entity/player/Player.h"
#include "../../../world/item/ArmorItem.h"
#include "../../../world/item/JavaItems.h"
#include "../../../world/level/Level.h"
#include "../../../world/level/MapStore.h"
#include "../../../world/level/dimension/Dimension.h"
#include "../../../world/level/tile/JavaTiles.h"

static const float S = 1 / 16.0f;
static void bind(const std::string& name) { EntityRenderDispatcher::getInstance()->textures->loadAndBindTexture(name); }

namespace {
struct ShieldModel: public bqf {
	ShieldModel() { s = 64; t = 64; plate = new brs(this, 0, 0); plate->m_a(-6.0f, -11.0f, -2.0f, 12, 22, 1, 0.0f); grip = new brs(this, 26, 0); grip->m_a(-1.0f, -3.0f, -1.0f, 2, 6, 6, 0.0f); }
	brs* plate, * grip;
};
struct WingModel: public bqf {
	WingModel() { s = 64; t = 32; left = new brs(this, 22, 0); left->m_a(-10.0f, 0.0f, 0.0f, 10, 20, 2, 1.0f); right = new brs(this, 22, 0); right->i = true; right->m_a(0.0f, 0.0f, 0.0f, 10, 20, 2, 1.0f); }
	brs* left, * right;
};
struct BannerModel: public bqf {
	BannerModel() { s = 64; t = 64; cloth = new brs(this, 0, 0); cloth->m_a(-10.0f, 0.0f, -2.0f, 20, 40, 1, 0.0f); pole = new brs(this, 44, 0); pole->m_a(-1.0f, -30.0f, -1.0f, 2, 42, 2, 0.0f); bar = new brs(this, 0, 42); bar->m_a(-10.0f, -32.0f, -1.0f, 20, 2, 2, 0.0f); cloth->d = -32; }
	brs* cloth, * pole, * bar;
};
struct KnotModel: public bqf { KnotModel() { s = 32; t = 32; knot = new brs(this, 0, 0); knot->m_a(-3.0f, -6.0f, -3.0f, 6, 8, 6, 0.0f); } brs* knot; };
struct StandModel: public bqf {
	brs* all[8];
	StandModel() {
		s = 64; t = 64;
		static const signed char B[8][11] = { // place on the sheet, box, point it hangs from
			{ 0, 0, -1, -7, -1, 2, 7, 2, 0, 0, 0 }, { 0, 26, -6, 0, -1, 12, 3, 3, 0, 0, 0 }, { 8, 0, -1, 0, -1, 2, 11, 2, -2, 12, 0 }, { 40, 16, -1, 0, -1, 2, 11, 2, 2, 12, 0 },
			{ 16, 0, -3, 3, -1, 2, 7, 2, 0, 0, 0 }, { 48, 16, 1, 3, -1, 2, 7, 2, 0, 0, 0 }, { 0, 48, -4, 10, -1, 8, 2, 2, 0, 0, 0 }, { 0, 32, -6, 11, -6, 12, 1, 12, 0, 12, 0 } };
		for (int i = 0; i < 8; ++i) {
			const signed char* b = B[i];
			all[i] = new brs(this, b[0], b[1]);
			if (i == 3) all[i]->i = true;
			all[i]->m_a((float)b[2], (float)b[3], i == 1 ? -1.5f : (float)b[4], b[5], b[6], b[7], 0.0f);
			all[i]->m_a((float)b[8], (float)b[9], (float)b[10]);
		}
	}
};
ShieldModel* s_shield; WingModel* s_wings; BannerModel* s_banner; KnotModel* s_knot; StandModel* s_stand;
GLuint s_map; int s_mapId = -1, s_mapVersion = -1;
}

void MoreRenderers::reset() {
	delete s_shield; delete s_wings; delete s_banner; delete s_knot; delete s_stand;
	s_shield = NULL; s_wings = NULL; s_banner = NULL; s_knot = NULL; s_stand = NULL;
	s_mapId = -1;
}

const std::string& MoreRenderers::armorPicture(int index, bool legs) {
	static const std::string FILES[10] = { "armor/cloth_1.png", "armor/cloth_2.png", "armor/chain_1.png", "armor/chain_2.png", "armor/iron_1.png", "armor/iron_2.png", "armor/diamond_1.png", "armor/diamond_2.png", "armor/gold_1.png", "armor/gold_2.png" };
	return FILES[Mth::clamp(index, 0, 4) * 2 + legs];
}

void MoreRenderers::shield() {
	if (!s_shield) s_shield = new ShieldModel();
	bind("mob/java/shield.png");
	glDisable2(GL_CULL_FACE);
	s_shield->plate->m_a(S); s_shield->grip->m_a(S);
	glEnable2(GL_CULL_FACE);
}

void MoreRenderers::elytra(Player* p, float a) {
	if (!s_wings) s_wings = new WingModel();
	float turn = 0.2617994f, spread = -0.2617994f, down = 0, out = 0;
	if (p->gliding) {
		float k = 1;
		if (p->yd < 0) { const float len = Mth::sqrt(p->xd * p->xd + p->yd * p->yd + p->zd * p->zd); const float fall = len > 0 ? -p->yd / len : 0; k = 1 - fall * Mth::sqrt(fall); }
		turn = k * 0.34906584f + (1 - k) * turn; spread = k * -1.5707964f + (1 - k) * spread;
	} else if (p->isSneaking()) { turn = 0.6981317f; spread = -0.7853982f; down = 3; out = 0.08726646f; }
	bind("mob/java/elytra.png");
	glPushMatrix2();
	glTranslatef2(0, 0, 0.125f);
	s_wings->left->m_a(5.0f, down, 0.0f); s_wings->left->f = turn; s_wings->left->h = spread; s_wings->left->g = out;
	s_wings->right->m_a(-5.0f, down, 0.0f); s_wings->right->f = turn; s_wings->right->h = -spread; s_wings->right->g = -out;
	s_wings->left->m_a(S); s_wings->right->m_a(S);
	glPopMatrix2();
}

void MoreRenderers::banner(int color, const std::string& patterns, bool pole, float swing) {
	if (!s_banner) s_banner = new BannerModel();
	glDisable2(GL_CULL_FACE);
	bind("mob/java/banner/pole.png");
	if (pole) s_banner->pole->m_a(S);
	s_banner->bar->m_a(S);
	s_banner->cloth->f = swing;
	for (int i = -2; i + 1 < (int)patterns.size() && i < 12; i += 2) {
		const int c = JavaItems::dye(i < 0 ? color : JavaItems::patternColor(patterns[i + 1]));
		bind(std::string("mob/java/banner/") + (i < 0 ? "base" : JavaItems::patternFile(patterns[i])) + ".png");
		if (i >= 0) { glEnable2(GL_BLEND); glBlendFunc2(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); glDepthFunc(GL_LEQUAL); }
		glColor4f2((c >> 16 & 255) / 255.0f, (c >> 8 & 255) / 255.0f, (c & 255) / 255.0f, 1);
		s_banner->cloth->m_a(S);
	}
	glDisable2(GL_BLEND);
	glColor4f2(1, 1, 1, 1);
	glEnable2(GL_CULL_FACE);
}

void MoreRenderers::guiBanner(float x, float y, float scale, int color, const std::string& patterns) {
	glEnable2(GL_DEPTH_TEST);
	glPushMatrix2();
	glTranslatef2(x, y + 32 * scale, -40);
	glScalef2(scale * 16, scale * 16, -scale); // flat, so that nothing leaves the near and far planes
	banner(color, patterns, true, 0);
	glPopMatrix2();
	glColor4f2(1, 1, 1, 1);
}

void MoreRenderers::rope(Mob* mob, float x, float y, float z, float a) {
	Entity* h = mob->level->getEntity(mob->leash);
	if (!h) return;
	#define AT(e, v) (e->v##Old + (e->v - e->v##Old) * a)
	float tx = x + AT(h, x) - AT(mob, x), ty = y + (AT(h, y) - h->heightOffset) - AT(mob, y) + mob->heightOffset - mob->heightOffset, tz = z + AT(h, z) - AT(mob, z);
	#undef AT
	const float y0 = y - mob->heightOffset + mob->bbHeight * 0.7f;
	if (h->isPlayer()) { const float r = (h->yRotO + (h->yRot - h->yRotO) * a) * Mth::DEGRAD; tx += -Mth::cos(r) * 0.4f - Mth::sin(r) * 0.3f; tz += -Mth::sin(r) * 0.4f + Mth::cos(r) * 0.3f; ty += 1.0f; } else ty += 0.2f;
	glDisable2(GL_TEXTURE_2D);
	glDisable2(GL_CULL_FACE);
	Tesselator& t = Tesselator::instance;
	const float w = 0.025f; const int N = 16;
	t.begin();
	for (int i = 0; i < N; ++i) {
		const float k0 = i / (float)N, k1 = (i + 1) / (float)N;
		if (i & 1) t.color(0x59, 0x46, 0x33); else t.color(0x80, 0x66, 0x4C);
		#define P(k, dx, dy, dz) t.vertex(x + (tx - x) * (k) + (dx), y0 + (ty - y0) * ((k) * (k) + (k)) * 0.5f + (dy), z + (tz - z) * (k) + (dz))
		P(k0, 0, -w, 0); P(k1, 0, -w, 0); P(k1, 0, w, 0); P(k0, 0, w, 0);
		P(k0, -w, 0, -w); P(k1, -w, 0, -w); P(k1, w, 0, w); P(k0, w, 0, w);
		#undef P
	}
	t.draw();
	glEnable2(GL_CULL_FACE);
	glEnable2(GL_TEXTURE_2D);
}

void MoreRenderers::map(Level* level, int id, Player* viewer) {
	Tesselator& t = Tesselator::instance;
	#define QUAD(x0, y0, x1, y1, zz) { t.begin(); t.color(0xff, 0xff, 0xff); t.vertexUV(x0, y1, zz, 0, 1); t.vertexUV(x1, y1, zz, 1, 1); t.vertexUV(x1, y0, zz, 1, 0); t.vertexUV(x0, y0, zz, 0, 0); t.draw(); }
	glDisable2(GL_CULL_FACE);
	bind("item/map_background.png");
	QUAD(-7.0f, -7.0f, 135.0f, 135.0f, 0.0f)
	MapData* m = MapStore::get(level, id);
	if (!m) { glEnable2(GL_CULL_FACE); return; }
	if (!s_map) glGenTextures(1, &s_map);
	EntityRenderDispatcher::getInstance()->textures->bind(s_map);
	static float looked = 0;
	const float now = getTimeS();
	if (s_mapId != m->id || (s_mapVersion != m->version && (now - looked > 0.5f || now < looked))) {
		static unsigned* px = new unsigned[MapData::SIZE * MapData::SIZE];
		for (int i = 0; i < MapData::SIZE * MapData::SIZE; ++i) {
			const unsigned v = m->px[i];
			px[i] = v ? 0xff000000 | (v & 31) * 255 / 31 << 16 | (v >> 5 & 63) * 255 / 63 << 8 | (v >> 11) * 255 / 31 : 0;
		}
		static bool made = false;
		if (!made) {
			glTexParameteri2(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
			glTexParameteri2(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
			glTexImage2D2(GL_TEXTURE_2D, 0, GL_RGBA, MapData::SIZE, MapData::SIZE, 0, GL_RGBA, GL_UNSIGNED_BYTE, px);
			made = true;
		} else glTexSubImage2D2(GL_TEXTURE_2D, 0, 0, 0, MapData::SIZE, MapData::SIZE, GL_RGBA, GL_UNSIGNED_BYTE, px);
		s_mapId = m->id; s_mapVersion = m->version; looked = now;
	}
	glEnable2(GL_ALPHA_TEST);
	QUAD(0.0f, 0.0f, 128.0f, 128.0f, -0.02f)
	#undef QUAD
	if (viewer && m->dimension == level->dimension->id) { // where he is, and which way he looks
		const float px = (viewer->x - m->x) / MapData::SCALE, pz = (viewer->z - m->z) / MapData::SCALE;
		const bool out = px < 0 || pz < 0 || px > 128 || pz > 128;
		glPushMatrix2();
		glTranslatef2(Mth::clamp(px, 1.0f, 127.0f), Mth::clamp(pz, 1.0f, 127.0f), -0.04f);
		glRotatef2(viewer->yRot + 180, 0, 0, 1);
		glDisable2(GL_TEXTURE_2D);
		const float k = out ? 2.0f : 4.0f;
		t.begin();
		t.color(0, 0, 0); t.vertex(0, -k - 1, 0); t.vertex(k * 0.7f + 1, k + 0.7f, 0); t.vertex(0, k * 0.5f + 0.7f, 0); t.vertex(-k * 0.7f - 1, k + 0.7f, 0);
		t.color(0xff, 0xff, 0xff); t.vertex(0, -k, -0.02f); t.vertex(k * 0.7f, k, -0.02f); t.vertex(0, k * 0.5f, -0.02f); t.vertex(-k * 0.7f, k, -0.02f);
		t.draw();
		glEnable2(GL_TEXTURE_2D);
		glPopMatrix2();
	}
	glEnable2(GL_CULL_FACE);
}

//
// the entities
//
MoreRenderer::MoreRenderer(): big(NULL), small(NULL) {}

static void slab(float x0, float y0, float z0, float x1, float y1, float z1, int tex) {
	Tesselator& t = Tesselator::instance;
	const float bu = (tex & 15) / 16.0f, bv = (tex >> 4) / 64.0f;
	#define V(x, y, z, a, b) t.vertexUV(x, y, z, bu + (0.5f + (a)) / 16 * 0.998f, bv + (0.5f - (b)) / 64 * 0.998f)
	t.color(0xff, 0xff, 0xff);
	V(x0, y0, z0, x0, y0); V(x0, y1, z0, x0, y1); V(x1, y1, z0, x1, y1); V(x1, y0, z0, x1, y0);
	V(x0, y0, z1, x0, y0); V(x1, y0, z1, x1, y0); V(x1, y1, z1, x1, y1); V(x0, y1, z1, x0, y1);
	t.color(0xb0, 0xb0, 0xb0);
	V(x0, y0, z0, z0, y0); V(x0, y0, z1, z1, y0); V(x0, y1, z1, z1, y1); V(x0, y1, z0, z0, y1);
	V(x1, y0, z0, z0, y0); V(x1, y1, z0, z0, y1); V(x1, y1, z1, z1, y1); V(x1, y0, z1, z1, y0);
	V(x0, y0, z0, x0, z0); V(x1, y0, z0, x1, z0); V(x1, y0, z1, x1, z1); V(x0, y0, z1, x0, z1);
	V(x0, y1, z0, x0, z0); V(x0, y1, z1, x0, z1); V(x1, y1, z1, x1, z1); V(x1, y1, z0, x1, z0);
	#undef V
}

void MoreRenderer::frame(ItemFrame* f, float br) {
	const bool isMap = !f->item.isNull() && f->item.id == 358;
	Tesselator& t = Tesselator::instance;
	glDisable2(GL_CULL_FACE);
	glTranslatef2(0, 0, 0.03125f); // its back on the wall
	if (!isMap) {
		bindTexture("terrain.png");
		const float r = 0.375f, q = 0.3125f, d = 0.0625f;
		t.begin();
		slab(-q, -q, -0.03125f, q, q, 0, JavaTex::T_itemframe_background);
		slab(-r, -r, -d, r, -q, 0, JavaTex::T_planks_birch); slab(-r, q, -d, r, r, 0, JavaTex::T_planks_birch);
		slab(-r, -q, -d, -q, q, 0, JavaTex::T_planks_birch); slab(q, -q, -d, r, q, 0, JavaTex::T_planks_birch);
		t.draw();
	}
	if (f->item.isNull()) { glEnable2(GL_CULL_FACE); return; }
	glTranslatef2(0, 0, isMap ? -0.02f : -0.06f);
	glRotatef2(f->turn * (isMap ? 90.0f : 45.0f), 0, 0, 1);
	if (isMap) {
		glScalef2(-1 / 128.0f, -1 / 128.0f, 1);
		glTranslatef2(-64, -64, 0);
		MoreRenderers::map(f->level, f->item.getAuxValue(), NULL);
	} else {
		glScalef2(0.5f, 0.5f, 0.5f);
		glEnable2(GL_CULL_FACE);
		const bool solid = TileRenderer::isSolidItem(f->item.id);
		if (solid) { glScalef2(0.75f, 0.75f, 0.75f); glRotatef2(180, 0, 1, 0); }
		else { glRotatef2(180, 0, 1, 0); glTranslatef2(-0.5f, -0.5f, 0.03f); }
		entityRenderDispatcher->itemInHandRenderer->renderItem(NULL, &f->item);
	}
	glEnable2(GL_CULL_FACE);
}

void MoreRenderer::stand(ArmorStand* s, float a) {
	if (!s_stand) s_stand = new StandModel();
	glDisable2(GL_CULL_FACE);
	const float hit = s->tickCount - s->hitAt + a;
	glRotatef2(180 - s->yRot, 0, 1, 0);
	if (hit < 5) glRotatef2(Mth::sin(hit / 1.5f * Mth::PI) * 3, 0, 1, 0);
	glScalef2(-1, -1, 1);
	glTranslatef2(0, -24 * S - 0.125f / 16, 0);
	bindTexture("mob/java/armorstand.png");
	for (int i = 0; i < 8; ++i) s_stand->all[i]->m_a(S);
	if (!big) { big = new HumanoidModel(1.0f); small = new HumanoidModel(0.5f); }
	for (int i = 0; i < 4; ++i) {
		ItemInstance& it = s->gear[i];
		if (it.isNull()) continue;
		if (ItemInstance::isArmorItem(&it)) {
			HumanoidModel* m = i == 2 ? small : big;
			bindTexture(MoreRenderers::armorPicture(((ArmorItem*)it.getItem())->modelIndex, i == 2));
			m->head.visible = i == 0; m->body.visible = i == 1 || i == 2; m->arm0.visible = m->arm1.visible = i == 1; m->leg0.visible = m->leg1.visible = i >= 2;
			m->render(NULL, 0, 0, 0, 0, 0, S);
		} else if (i == 0) { // a head or a pumpkin
			glPushMatrix2();
			glTranslatef2(0, -0.25f, 0);
			glScalef2(0.625f, -0.625f, -0.625f);
			glEnable2(GL_CULL_FACE);
			entityRenderDispatcher->itemInHandRenderer->renderItem(NULL, &it);
			glDisable2(GL_CULL_FACE);
			glPopMatrix2();
		}
	}
	glEnable2(GL_CULL_FACE);
}

void MoreRenderer::render(Entity* e, float x, float y, float z, float rot, float a) {
	const float br = e->getBrightness(a);
	glColor4f2(br, br, br, 1);
	glPushMatrix2();
	glTranslatef2(x, y, z);
	switch (e->getEntityTypeId()) {
		case EntityTypes::IdItemFrame: glRotatef2(rot, 0, 1, 0); frame((ItemFrame*)e, br); break;
		case EntityTypes::IdArmorStand: stand((ArmorStand*)e, a); break;
		case EntityTypes::IdLeashKnot:
			if (!s_knot) s_knot = new KnotModel();
			glDisable2(GL_CULL_FACE);
			glTranslatef2(0, 0.25f, 0);
			glScalef2(-1, -1, 1);
			bindTexture("mob/java/lead_knot.png");
			s_knot->knot->m_a(S);
			glEnable2(GL_CULL_FACE);
			break;
		case EntityTypes::IdFirework: {
			static ItemInstance rocket(401, 1, 1);
			glScalef2(0.5f, 0.5f, 0.5f);
			glRotatef2(-entityRenderDispatcher->playerRotY, 0, 1, 0);
			glRotatef2(entityRenderDispatcher->playerRotX, 1, 0, 0);
			glTranslatef2(-0.5f, 0, 0);
			entityRenderDispatcher->itemInHandRenderer->renderItem(NULL, &rocket);
		}
	}
	glPopMatrix2();
	glColor4f2(1, 1, 1, 1);
}

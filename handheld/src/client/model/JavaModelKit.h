#ifndef NET_MINECRAFT_CLIENT_MODEL__JavaModelKit_H__
#define NET_MINECRAFT_CLIENT_MODEL__JavaModelKit_H__
/**
 * What JavaModels.h stands on. That file is Java 1.12.2's own model classes, turned into C++ by a
 * script, and still has Java's short names: brs is a ModelRenderer, bqf a ModelBase, bus the GL
 * calls, rk MathHelper. The shapes and movements are therefore the real ones.
 */
#include "Model.h"
#include "geom/ModelPart.h"
#include "../renderer/gles.h"
#include "../../util/Mth.h"
#include "../../world/entity/JavaMobs.h"
#include "../../world/entity/Vehicles.h"
#include <map>
#include <string>

struct rk {
	static float m_a(float v) { return Mth::sin(v); }
	static float m_b(float v) { return Mth::cos(v); }
	static float m_c(float v) { return Mth::sqrt(v); }
	static float m_e(float v) { return Mth::abs(v); }
	static float m_a(float v, float lo, float hi) { return Mth::clamp(v, lo, hi); }
	static float m_b(float from, float to, float a) { return a < 0 ? from : a > 1 ? to : from + (to - from) * a; }
	static int m_d(float v) { return Mth::floor(v); }
};
struct bus {
	static void m_G() { glPushMatrix2(); }
	static void m_H() { glPopMatrix2(); }
	static void m_b(float x, float y, float z) { glScalef2(x, y, z); }
	static void m_c(float x, float y, float z) { glTranslatef2(x, y, z); }
	static void m_b(float a, float x, float y, float z) { glRotatef2(a, x, y, z); }
	static void m_m() { glEnable2(GL_BLEND); glBlendFunc2(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); }
	static void m_a(bool r, bool g, bool b, bool a) { glColorMask(r, g, b, a); }
	static void m_l() { glDisable2(GL_BLEND); }
};

class bqf;
class brs {
public:
	float a, b, c, d, e, f, g, h; // sheet size, place, turn
	bool i, j, k;                 // mirrored, shown, gone
	float o, p, q;                // moved by this much on top
	std::vector<brs*> m;
	brs(bqf* owner, int u = 0, int v = 0);
	brs(bqf* owner, const char* name);
	brs* m_a(const char* box, float x, float y, float z, int w, int h, int d);
	bqf* owner;
	std::string name;
	brs* m_a(int u, int v) { part.texOffs(u, v); return this; }
	brs* m_b(int w, int h) { a = (float)w; b = (float)h; part.setTexSize(w, h); return this; }
	brs* m_a(float x, float y, float z, int w, int h, int d) { m_a(x, y, z, w, h, d, 0.0f); return this; }
	brs* m_a(float x, float y, float z, int w, int h, int d, bool mirror) { const bool was = i; i = mirror; m_a(x, y, z, w, h, d, 0.0f); i = was; return this; }
	void m_a(float x, float y, float z, int w, int h, int d, float grow) { part.mirror = i; part.addBox(x, y, z, w, h, d, grow); }
	void m_a(float x, float y, float z) { c = x; d = y; e = z; }
	void m_a(brs* child) { m.push_back(child); }
	void m_a(float s) { if (hidden()) return; glPushMatrix2(); at(s); turn(); draw(s); glPopMatrix2(); }
	/// The same with the turns in another order: tails and heads that wave about
	void m_b(float s) {
		if (hidden()) return;
		glPushMatrix2();
		glTranslatef2(c * s, d * s, e * s);
		if (g) glRotatef2(g * Mth::RADDEG, 0, 1, 0);
		if (f) glRotatef2(f * Mth::RADDEG, 1, 0, 0);
		if (h) glRotatef2(h * Mth::RADDEG, 0, 0, 1);
		draw(s);
		glPopMatrix2();
	}
	void m_c(float s) { if (hidden()) return; at(s); turn(); }
	ModelPart part;
private:
	bool hidden() const { return k || !j; }
	void at(float s) { glTranslatef2((o + c * s), (p + d * s), (q + e * s)); }
	void turn() { if (h) glRotatef2(h * Mth::RADDEG, 0, 0, 1); if (g) glRotatef2(g * Mth::RADDEG, 0, 1, 0); if (f) glRotatef2(f * Mth::RADDEG, 1, 0, 0); }
	void draw(float s) { if (!part.cubes.empty()) part.render(s); for (unsigned n = 0; n < m.size(); ++n) m[n]->m_a(s); }
};

/// A Java model that the mob renderer can use like any other
class bqf: public Model {
public:
	float o;           // how far into a blow
	bool p, q;         // riding, young
	std::vector<brs*> r;
	int s, t;          // sheet size
	bqf(): o(0), p(false), q(false), s(64), t(32) {}
	virtual ~bqf() { for (unsigned n = 0; n < r.size(); ++n) delete r[n]; }
	std::map<std::string, std::pair<int, int> > offsets; // boxes whose place on the sheet goes by name
	void m_a(const char* name, int u, int v) { offsets[name] = std::make_pair(u, v); }
	virtual void m_b(Entity*, float, float, float, float, float, float) {}
	virtual void m_a(Entity*, float, float, float, float, float, float) {}
	virtual void m_a(float, float, float, float, float, float, Entity*) {}
	virtual void m_a(JavaMob*, float, float, float) {}
	static void m_a(brs* from, brs* to) { to->f = from->f; to->g = from->g; to->h = from->h; to->c = from->c; to->d = from->d; to->e = from->e; }

	void prepareMobModel(Mob* mob, float time, float r, float a) { o = attackTime; q = young; p = riding; m_a((JavaMob*)mob, time, r, a); }
	void render(Entity* e, float time, float r, float bob, float yRot, float xRot, float scale) { m_a(e, time, r, bob, yRot, xRot, scale); }
	void onGraphicsReset() { for (unsigned n = 0; n < r.size(); ++n) r[n]->part.onGraphicsReset(); }
};
inline brs::brs(bqf* owner, int u, int v): a((float)owner->s), b((float)owner->t), c(0), d(0), e(0), f(0), g(0), h(0), i(false), j(true), k(false), o(0), p(0), q(0), owner(owner), part(u, v) {
	part.setModel(owner);
	part.setTexSize(owner->s, owner->t);
	owner->r.push_back(this);
}
inline brs::brs(bqf* owner, const char* name): a((float)owner->s), b((float)owner->t), c(0), d(0), e(0), f(0), g(0), h(0), i(false), j(true), k(false), o(0), p(0), q(0), owner(owner), name(name), part(0, 0) {
	part.setModel(owner);
	part.setTexSize(owner->s, owner->t);
	owner->r.push_back(this);
}
inline brs* brs::m_a(const char* box, float x, float y, float z, int w, int h, int d) {
	const std::pair<int, int> at = owner->offsets[name + "." + box];
	m_a(at.first, at.second);
	return m_a(x, y, z, w, h, d);
}
#endif

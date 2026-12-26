#include "JavaParticle.h"
#include "../../world/level/tile/LiquidTile.h"

static const char* const NAMES[JavaParticle::KINDS] = { "heart", "angryVillager", "note", "portal", "enchantmenttable", "raindrop", "splash", "wake", "suspended", "townaura", "happyVillager", "magicCrit", "damageIndicator",
	"spell", "instantSpell", "mobSpell", "mobSpellAmbient", "witchMagic", "dripWater", "dripLava", "cloud", "snowshovel", "fallingdust", "dragonbreath", "endRod", "totem", "spit", "spark", "flash" };

int JavaParticle::find(const std::string& name) {
	for (int i = 0; i < KINDS; ++i) if (name == NAMES[i]) return i;
	return -1;
}

static bool potion(int k) { return k >= JavaParticle::SPELL && k <= JavaParticle::WITCH; }
/// What Java hands to the common constructor, which turns it into a small random push
static float shove(int k, float v) { return potion(k) ? 0.5f - Mth::random() : k == JavaParticle::TOWNAURA || k == JavaParticle::HAPPY || k == JavaParticle::SNOWSHOVEL ? v : 0; }
static float life(float n) { return n / (Mth::random() * 0.8f + 0.2f); }

JavaParticle::JavaParticle(Level* level, Kind kind, float x_, float y_, float z_, float xa, float ya, float za, int data)
:	super(level, x_, y_, z_, shove(kind, xa), potion(kind) ? ya : shove(kind, ya), shove(kind, za)),
	kind(kind), sheet(0), frames(false), grows(false), spreads(false), landed(false), drag(0.96f), lift(0), alpha(1), sx(x_), sy(y_), sz(z_), roll(0), spin(0), data(data)
{
	Random& r = sharedRandom;
	switch (kind) {
	case HEART: case ANGRY:
		xd *= 0.01f; yd = yd * 0.01f + 0.1f; zd *= 0.01f;
		if (kind == ANGRY) setPos(x, y + 0.5f, z);
		size *= 1.5f; lifetime = 16; tex = kind == HEART ? 80 : 81; grows = spreads = true; drag = 0.86f;
		break;
	case NOTE:
		xd *= 0.01f; yd = yd * 0.01f + 0.2f; zd *= 0.01f;
		rCol = Mth::sin(xa * 6.2832f) * 0.65f + 0.35f; gCol = Mth::sin((xa + 1 / 3.0f) * 6.2832f) * 0.65f + 0.35f; bCol = Mth::sin((xa + 2 / 3.0f) * 6.2832f) * 0.65f + 0.35f;
		size *= 1.5f; lifetime = 6; tex = 64; grows = spreads = true; drag = 0.66f;
		break;
	case PORTAL: case ENCHANT: {
		xd = xa; yd = ya; zd = za;
		const float c = r.nextFloat() * 0.6f + 0.4f;
		if (kind == PORTAL) { rCol = c * 0.9f; gCol = c * 0.3f; bCol = c; size = r.nextFloat() * 0.2f + 0.5f; lifetime = r.nextInt(10) + 40; tex = r.nextInt(8); }
		else { rCol = gCol = c * 0.9f; bCol = c; size = r.nextFloat() * 0.5f + 0.2f; lifetime = r.nextInt(10) + 30; tex = 225 + r.nextInt(26); setPos(x + xa, y + ya, z + za); }
		noPhysics = true;
		break; }
	case RAIN: case SPLASH:
		xd *= 0.3f; yd = Mth::random() * 0.2f + 0.1f; zd *= 0.3f;
		setSize(0.01f, 0.01f);
		tex = 19 + r.nextInt(4) + (kind == SPLASH); lift = kind == SPLASH ? -0.04f : -0.06f; lifetime = (int)life(8); drag = 0.98f;
		if (kind == SPLASH && ya == 0 && (xa != 0 || za != 0)) { xd = xa; yd = 0.1f; zd = za; }
		break;
	case WAKE:
		xd = xa; yd = ya; zd = za; setSize(0.01f, 0.01f); tex = 19; lifetime = (int)life(8); drag = 0.98f; noPhysics = true;
		break;
	case SUSPENDED:
		xd = yd = zd = 0; rCol = gCol = 0.4f; bCol = 0.7f; size *= r.nextFloat() * 0.6f + 0.2f; lifetime = (int)life(16); noPhysics = true;
		setPos(x, y - 0.125f, z);
		break;
	case TOWNAURA: case HAPPY:
		if (kind == HAPPY) tex = 82; else grey(r.nextFloat() * 0.1f + 0.2f);
		size *= r.nextFloat() * 0.6f + 0.5f; xd *= 0.02f; yd *= 0.02f; zd *= 0.02f; lifetime = (int)life(20); drag = 0.99f; noPhysics = true;
		break;
	case MAGICCRIT: case DAMAGE: {
		if (kind == DAMAGE) ya += 1;
		xd = xd * 0.1f + xa * 0.4f; yd = yd * 0.1f + ya * 0.4f; zd = zd * 0.1f + za * 0.4f;
		const float c = Mth::random() * 0.3f + 0.6f;
		if (kind == DAMAGE) grey(c); else { rCol = c * 0.3f; gCol = c * 0.8f; bCol = c; }
		size *= 0.75f; grows = true; drag = 0.7f; lift = -0.02f;
		lifetime = kind == DAMAGE ? 20 : (int)(6 / (Mth::random() * 0.8f + 0.6f)); tex = kind == DAMAGE ? 67 : 66;
		break; }
	case SPELL: case INSTANT: case MOBSPELL: case AMBIENT: case WITCH:
		yd *= 0.2f;
		if (xa == 0 && za == 0) { xd *= 0.1f; zd *= 0.1f; }
		size *= 0.75f; lifetime = (int)life(8); frames = spreads = true; lift = 0.004f; sheet = kind == INSTANT || kind == WITCH ? 144 : 128; noPhysics = true;
		if (kind == WITCH) { rCol = bCol = r.nextFloat() * 0.5f + 0.35f; gCol = 0; }
		else if (data || kind == MOBSPELL || kind == AMBIENT) {
			color(data);
			if (kind <= INSTANT) { // out of a broken bottle: the harder, the further
				const float c = 0.75f + r.nextFloat() * 0.25f, power = (data >> 24 & 127) / 16.0f;
				rCol *= c; gCol *= c; bCol *= c;
				xd *= power; zd *= power; yd = (yd - 0.1f) * power + 0.1f;
			}
		}
		if (kind == AMBIENT) alpha = 0.15f;
		break;
	case DRIPWATER: case DRIPLAVA:
		xd = yd = zd = 0; setSize(0.01f, 0.01f); tex = 113; lifetime = (int)life(64); lift = -0.06f; drag = 0.98f;
		break;
	case CLOUD:
		xd = xd * 0.1f + xa; yd = yd * 0.1f + ya; zd = zd * 0.1f + za; grey(1 - Mth::random() * 0.3f);
		size *= 1.875f; lifetime = (int)((int)(8 / (Mth::random() * 0.8f + 0.3f)) * 2.5f); frames = grows = true;
		break;
	case SNOWSHOVEL:
		xd = xd * 0.1f + xa; yd = yd * 0.1f + ya; zd = zd * 0.1f + za; grey(1 - Mth::random() * 0.3f);
		size *= 0.75f; lifetime = (int)life(8); frames = grows = true; lift = -0.03f; drag = 0.99f;
		break;
	case FALLINGDUST:
		xd = yd = zd = 0; color(data); size *= 0.675f; lifetime = (int)(life(32) * 0.9f); frames = grows = true; drag = 1;
		spin = (Mth::random() - 0.5f) * 0.1f; roll = Mth::random() * 6.2832f;
		break;
	case DRAGONBREATH:
		xd = xa; yd = ya; zd = za; rCol = 0.7176f + r.nextFloat() * 0.1569f; gCol = 0; bCol = 0.8235f + r.nextFloat() * 0.153f;
		size *= 0.75f; lifetime = (int)(20 / (r.nextFloat() * 0.8f + 0.2f)); grows = spreads = true; tex = 5;
		break;
	case ENDROD: case TOTEM: case SPARK:
		xd = xa; yd = ya; zd = za; size *= 0.75f; frames = true; sheet = kind == SPARK ? 160 : 176; noPhysics = kind != TOTEM;
		lifetime = (kind == SPARK ? 48 : 60) + r.nextInt(12);
		lift = kind == SPARK ? -0.004f : kind == TOTEM ? -0.05f : -0.0005f; drag = kind == TOTEM ? 0.6f : 0.91f;
		if (kind == SPARK) color(data);
		else if (kind == TOTEM) { const bool gold = r.nextInt(4) == 0; rCol = (gold ? 0.6f : 0.1f) + r.nextFloat() * 0.2f; gCol = (gold ? 0.6f : 0.4f) + r.nextFloat() * 0.3f; bCol = r.nextFloat() * 0.2f; }
		break;
	case SPIT:
		xd = xa + (Mth::random() * 2 - 1) * 0.05f; yd = ya + (Mth::random() * 2 - 1) * 0.05f; zd = za + (Mth::random() * 2 - 1) * 0.05f;
		grey(r.nextFloat() * 0.3f + 0.7f); size = r.nextFloat() * r.nextFloat() * 6 + 1; lifetime = (int)(16 / (r.nextFloat() * 0.8f + 0.2f)) + 2; frames = true; lift = -0.02f; drag = 0.9f;
		break;
	case FLASH: default:
		xd = yd = zd = 0; lifetime = 4; color(data); noPhysics = true;
		break;
	}
	if (frames) tex = sheet + 7;
	if (lifetime < 1) lifetime = 1;
	oSize = size;
	xo = x; yo = y; zo = z;
}

bool JavaParticle::wetPlace() const { return level->getMaterial(Mth::floor(x), Mth::floor(y), Mth::floor(z)) == Material::water; }

/// Below the top of the water or the block that it is in
bool JavaParticle::sunk(bool drip) const {
	const int bx = Mth::floor(x), by = Mth::floor(y), bz = Mth::floor(z), t = level->getTile(bx, by, bz);
	if (!t) return false;
	const Material* m = Tile::tiles[t]->material;
	if (m->isLiquid()) return y < by + 1 - LiquidTile::getHeight(level->getData(bx, by, bz));
	return m->isSolid() && y < by + (drip ? 1 : Tile::tiles[t]->yy1);
}

void JavaParticle::tick() {
	xo = x; yo = y; zo = z;
	if (age++ >= lifetime) { remove(); return; }
	const float at = (float)age / lifetime;
	switch (kind) {
	case PORTAL: { // falls in on the point it was made at
		const float out = 1 - (-at + at * at * 2);
		setPos(sx + xd * out, sy + yd * out + (1 - at), sz + zd * out);
		if (age == 1) { xo = x; yo = y; zo = z; }
		return; }
	case ENCHANT: { // flies from the shelf to the book
		const float down = at * at * at * at, out = 1 - at;
		setPos(sx + xd * out, sy + yd * out - down * 1.2f, sz + zd * out);
		return; }
	case FLASH: return;
	case WAKE: tex = 19 + (60 - lifetime + age) % 4; if (tex < 19) tex += 4; break;
	case SUSPENDED: if (!wetPlace()) { remove(); return; } break;
	case MAGICCRIT: case DAMAGE: gCol *= 0.96f; bCol *= 0.9f; break;
	case DRIPWATER: case DRIPLAVA: {
		const int left = 40 - age;
		if (kind == DRIPWATER) { rCol = 0.2f; gCol = 0.3f; bCol = 1; }
		else { const int n = Mth::Min(age, 40); rCol = 1; gCol = 16.0f / (n + 16); bCol = 4.0f / (n + 8); }
		yd += lift;
		if (left > 0) { yd *= 0.02f; tex = 113; } else tex = 112;
		move(xd, yd, zd);
		yd *= drag;
		if (onGround) {
			if (kind == DRIPWATER) { remove(); level->addParticle(PARTICLETYPE(splash), x, y, z, 0, 0, 0); return; }
			tex = 114;
		}
		if (sunk(true)) remove();
		return; }
	case FALLINGDUST:
		roll += Mth::PI * spin * 2; if (onGround) roll = 0;
		tex = sheet + 7 - age * 8 / (lifetime + 1);
		move(xd, yd, zd);
		yd = Mth::Max(yd - 0.003f, -0.14f);
		return;
	case DRAGONBREATH:
		tex = 3 * age / (lifetime + 1) + 5;
		if (onGround) { yd = 0; landed = true; }
		if (landed) yd += 0.002f;
		move(xd, yd, zd);
		if (y == yo) { xd *= 1.1f; zd *= 1.1f; }
		xd *= drag; zd *= drag; if (landed) yd *= drag;
		return;
	case ENDROD: case TOTEM: case SPARK:
		if (age > lifetime / 2) {
			alpha = 1 - (float)(age - lifetime / 2) / lifetime;
			if (kind == ENDROD) { rCol += (0.949f - rCol) * 0.2f; gCol += (0.871f - gCol) * 0.2f; bCol += (0.788f - bCol) * 0.2f; }
		}
		break;
	default: break;
	}
	if (frames) tex = sheet + 7 - age * 8 / (lifetime + 1);
	yd += lift;
	move(xd, yd, zd);
	if (spreads && y == yo) { xd *= 1.1f; zd *= 1.1f; }
	xd *= drag; yd *= drag; zd *= drag;
	if (onGround) {
		xd *= 0.7f; zd *= 0.7f;
		if ((kind == RAIN || kind == SPLASH) && Mth::random() < 0.5f) remove();
	}
	if ((kind == RAIN || kind == SPLASH) && sunk(false)) remove();
}

float JavaParticle::getBrightness(float a) {
	if (kind >= ENDROD && kind != SPIT) return 1;
	if (kind == DRIPLAVA) return 1;
	const float b = super::getBrightness(a);
	if (kind != PORTAL && kind != ENCHANT) return b;
	const float at = (float)age / lifetime;
	return Mth::Min(1.0f, b + at * at * at * at);
}

void JavaParticle::render(Tesselator& t, float a, float xa, float ya, float za, float xa2, float za2) {
	if (kind == SPARK && (data & 1 << 25) && !(age < lifetime / 3 || (age + lifetime) / 3 % 2 == 0)) return; // twinkles
	float u0 = (tex % 16) / 16.0f, v0 = (tex / 16) / 16.0f, wide = 0.0624375f, al = alpha;
	size = oSize;
	if (grows) size *= Mth::clamp((age + a) / lifetime * 32, 0.0f, 1.0f);
	if (kind == PORTAL) { const float k = 1 - (age + a) / lifetime; size *= 1 - k * k; }
	if (kind == FLASH) {
		const float k = (age + a - 1) * 0.25f;
		size = 71 * Mth::sin(k * Mth::PI); al = 0.6f - k * 0.5f; u0 = 0.25f; v0 = 0.125f; wide = 0.25f;
		if (size <= 0 || al <= 0) return;
	}
	const float s = 0.1f * size, px = xo + (x - xo) * a - xOff, py = yo + (y - yo) * a - yOff, pz = zo + (z - zo) * a - zOff, br = getBrightness(a);
	t.color(Mth::Min(1.0f, rCol * br), Mth::Min(1.0f, gCol * br), Mth::Min(1.0f, bCol * br), al);
	const float c = (roll ? Mth::cos(roll) : 1) * s, n = (roll ? Mth::sin(roll) : 0) * s;
	static const signed char P[4][2] = { { -1, -1 }, { -1, 1 }, { 1, 1 }, { 1, -1 } };
	for (int i = 0; i < 4; ++i) {
		const float right = P[i][0] * c - P[i][1] * n, up = P[i][0] * n + P[i][1] * c;
		t.vertexUV(px + xa * right + xa2 * up, py + ya * up, pz + za * right + za2 * up, P[i][0] < 0 ? u0 + wide : u0, P[i][1] < 0 ? v0 + wide : v0);
	}
}

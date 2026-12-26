#include "SkyRenderer.h"
#include "gles.h"
#include "Tesselator.h"
#include "Textures.h"
#include "../../world/level/Level.h"
#include "../../world/level/biome/Biome.h"
#include "../../world/level/tile/Tile.h"
#include "../../world/level/dimension/Dimension.h"
#include "../../world/entity/Mob.h"
#include "../../util/Mth.h"
#include "../../util/Random.h"
#include <cmath>

enum { NONE, RAIN, SNOW };

SkyRenderer::SkyRenderer(): stars(0), starVertices(0), ticks(0), at(0), dripTime(0), drip(0), roofsOf(0) {
	for (int i = 0; i < 32; ++i) for (int j = 0; j < 32; ++j) {
		const float x = j - 16.0f, z = i - 16.0f, d = sqrtf(x * x + z * z);
		side[i << 5 | j][0] = d > 0 ? -z / d : 0;
		side[i << 5 | j][1] = d > 0 ? x / d : 0;
	}
	for (int i = 0; i < W * W; ++i) { roofs[i].x = roofs[i].z = -9999; roofs[i].y = 0; roofs[i].kind = NONE; }
}

void SkyRenderer::makeStars() {
	Random r(10842);
	Tesselator& t = Tesselator::instance;
	t.begin();
	for (int i = 0, n = 0; i < 1500 && n < 600; ++i) {
		float x = r.nextFloat() * 2 - 1, y = r.nextFloat() * 2 - 1, z = r.nextFloat() * 2 - 1;
		const float size = 0.15f + r.nextFloat() * 0.1f, d = x * x + y * y + z * z;
		if (d >= 1 || d <= 0.01f) continue;
		const float k = 1 / sqrtf(d);
		++n;
		x *= k; y *= k; z *= k;
		const float turn = atan2f(x, z), st = sinf(turn), ct = cosf(turn), tilt = atan2f(sqrtf(x * x + z * z), y), si = sinf(tilt), ci = cosf(tilt);
		const float roll = r.nextFloat() * 6.2831853f, sr = sinf(roll), cr = cosf(roll);
		for (int c = 0; c < 4; ++c) {
			const float u = ((c & 2) - 1) * size, v = (((c + 1) & 2) - 1) * size;
			const float a = u * cr - v * sr, b = v * cr + u * sr, up = a * si, in = -a * ci;
			t.vertex(x * 100 + in * st - b * ct, y * 100 + up, z * 100 + b * st + in * ct);
		}
	}
	if (!stars) { GLuint id; glGenBuffers2(1, &id); stars = id; }
	starVertices = t.end(true, stars).vertexCount;
}

void SkyRenderer::sky(Level* level, Textures* textures, float a) {
	Tesselator& t = Tesselator::instance;
	const float td = level->getTimeOfDay(a), sun = td * 2 * Mth::PI, cs = cosf(sun);
	const float clear = 1 - level->weather.rain(a);
	glDisable2(GL_FOG);
	glDisable2(GL_ALPHA_TEST);
	glDisable2(GL_CULL_FACE);
	glEnable2(GL_BLEND);
	glDisable2(GL_TEXTURE_2D);
	if (cs >= -0.4f && cs <= 0.4f) { // the glow of a sunrise or a sunset
		const float k = cs / 0.4f * 0.5f + 0.5f;
		float al = 1 - (1 - sinf(k * Mth::PI)) * 0.99f;
		al *= al * clear;
		const float cr = k * 0.3f + 0.7f, cg = k * k * 0.7f + 0.2f, cb = 0.2f;
		glShadeModel2(GL_SMOOTH);
		glBlendFunc2(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
		glPushMatrix2();
		glRotatef2(90, 1, 0, 0);
		glRotatef2(sinf(sun) < 0 ? 180.0f : 0.0f, 0, 0, 1);
		glRotatef2(90, 0, 0, 1);
		t.begin();
		for (int i = 0; i < 16; i += 2) { // a fan of quads around the middle
			t.color(cr, cg, cb, al);
			t.vertex(0, 100, 0);
			t.color(cr, cg, cb, 0.0f);
			for (int j = 0; j < 3; ++j) {
				const float w = (i + j) * 6.2831853f / 16;
				t.vertex(sinf(w) * 120, cosf(w) * 120, -cosf(w) * 40 * al);
			}
		}
		t.draw();
		glPopMatrix2();
		glShadeModel2(GL_FLAT);
	}
	glBlendFunc2(GL_SRC_ALPHA, GL_ONE);
	glPushMatrix2();
	glRotatef2(-90, 0, 1, 0);
	glRotatef2(td * 360, 1, 0, 0);
	glEnable2(GL_TEXTURE_2D);
	if (clear > 0) {
		float s = 30;
		textures->loadAndBindTexture("environment/sun.png");
		t.begin();
		t.color(1.0f, 1.0f, 1.0f, clear);
		t.vertexUV(-s, 100, -s, 0, 0);
		t.vertexUV(s, 100, -s, 1, 0);
		t.vertexUV(s, 100, s, 1, 1);
		t.vertexUV(-s, 100, s, 0, 1);
		t.draw();
		s = 20;
		const int phase = (int)(level->getLevelData()->getDayTime() / Level::TICKS_PER_DAY % 8);
		const float u0 = (phase % 4) / 4.0f, v0 = (phase / 4) / 2.0f, u1 = u0 + 0.25f, v1 = v0 + 0.5f;
		textures->loadAndBindTexture("environment/moon_phases.png");
		t.begin();
		t.color(1.0f, 1.0f, 1.0f, clear);
		t.vertexUV(-s, -100, s, u1, v1);
		t.vertexUV(s, -100, s, u0, v1);
		t.vertexUV(s, -100, -s, u0, v0);
		t.vertexUV(-s, -100, -s, u1, v0);
		t.draw();
	}
	const float shine = level->getStarBrightness(a) * clear;
	if (shine > 0) {
		glDisable2(GL_TEXTURE_2D);
		if (!starVertices) makeStars();
		glColor4f2(shine, shine, shine, shine);
		drawArrayVT(stars, starVertices);
		glEnable2(GL_TEXTURE_2D);
	}
	glPopMatrix2();
	glColor4f2(1, 1, 1, 1);
	glBlendFunc2(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glDisable2(GL_BLEND);
	glEnable2(GL_CULL_FACE);
	glEnable2(GL_ALPHA_TEST);
	glEnable2(GL_FOG);
}

void SkyRenderer::endSky(Textures* textures) {
	Tesselator& t = Tesselator::instance;
	glDisable2(GL_FOG);
	glDisable2(GL_ALPHA_TEST);
	glDisable2(GL_CULL_FACE);
	glDisable2(GL_BLEND);
	glEnable2(GL_TEXTURE_2D);
	textures->loadAndBindTexture("environment/end_sky.png");
	for (int i = 0; i < 6; ++i) {
		glPushMatrix2();
		if (i == 1) glRotatef2(90, 1, 0, 0);
		if (i == 2) glRotatef2(-90, 1, 0, 0);
		if (i == 3) glRotatef2(180, 1, 0, 0);
		if (i == 4) glRotatef2(90, 0, 0, 1);
		if (i == 5) glRotatef2(-90, 0, 0, 1);
		t.begin();
		t.color(40, 40, 40);
		t.vertexUV(-100, -100, -100, 0, 0);
		t.vertexUV(-100, -100, 100, 0, 16);
		t.vertexUV(100, -100, 100, 16, 16);
		t.vertexUV(100, -100, -100, 16, 0);
		t.draw();
		glPopMatrix2();
	}
	glColor4f2(1, 1, 1, 1);
	glEnable2(GL_CULL_FACE);
	glEnable2(GL_ALPHA_TEST);
	glEnable2(GL_FOG);
}

/// Drops on the ground, their sound, and a few columns looked at again
void SkyRenderer::tick(Level* level, Mob* camera) {
	++ticks;
	if (level != roofsOf) { roofsOf = level; for (int i = 0; i < W * W; ++i) roofs[i].x = -9999; }
	const float rain = level->weather.rain(1);
	if (rain <= 0 || !camera) return;
	const int px = Mth::floor(camera->x), py = Mth::floor(camera->y), pz = Mth::floor(camera->z);
	for (int n = 0, looked = 0; n < W * W && looked < 16; ++n) {
		at = (at + 1) % (W * W);
		const int x = px - R + at % W, z = pz - R + at / W;
		if (!level->hasChunkAt(x, 64, z)) continue;
		Column& c = roofs[(x % W + W) % W + (z % W + W) % W * W];
		if (c.x == x && c.z == z && n < W * W - 8) { if ((ticks + at) & 15) continue; }
		++looked;
		const Biome* b = level->getBiome(x, z);
		c.x = x; c.z = z;
		c.y = (signed char)Mth::Min(127, Weather::roof(level, x, z));
		c.kind = b->rain <= 0 ? NONE : b->getTemperature(c.y) >= 0.15f ? RAIN : SNOW;
	}
	Random& r = level->random;
	float sx = 0, sy = 0, sz = 0;
	int heard = 0;
	for (int i = 0; i < (int)(10 * rain * rain); ++i) {
		const Column& c = roofs[r.nextInt(W * W)];
		if (c.kind != RAIN || c.y > py + 10 || c.y < py - 10 || abs(c.x - px) > R || abs(c.z - pz) > R) continue;
		const float x = c.x + r.nextFloat(), z = c.z + r.nextFloat();
		level->addParticle(PARTICLETYPE(raindrop), x, c.y + 0.1f, z, 0, 0, 0);
		if (r.nextInt(++heard) == 0) { sx = x; sy = c.y; sz = z; }
	}
	if (heard && r.nextInt(3) < dripTime++) {
		dripTime = 0;
		if (sy > camera->y + 1 && level->getHeightmap(px, pz) > py) level->playSound(sx, sy, sz, "weather.rain.above", 0.1f, 0.5f);
		else level->playSound(sx, sy, sz, "weather.rain", 0.2f, 1);
	}
}

void SkyRenderer::weather(Level* level, Textures* textures, Mob* camera, float a) {
	const float ex = camera->xOld + (camera->x - camera->xOld) * a, ey = camera->yOld + (camera->y - camera->yOld) * a, ez = camera->zOld + (camera->z - camera->zOld) * a;
	Tesselator& t = Tesselator::instance;
	const float rain = level->weather.rain(a);
	if (rain > 0 && level == roofsOf) {
		const int px = Mth::floor(ex), py = Mth::floor(ey), pz = Mth::floor(ez);
		glDisable2(GL_CULL_FACE);
		glEnable2(GL_BLEND);
		glBlendFunc2(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
		glEnable2(GL_TEXTURE_2D);
		t.offset(-ex, -ey, -ez);
		for (int kind = RAIN; kind <= SNOW; ++kind) {
			bool open = false;
			for (int i = 0; i < W * W; ++i) {
				const Column& c = roofs[i];
				if (c.kind != kind || abs(c.x - px) > R || abs(c.z - pz) > R) continue;
				const int y0 = Mth::Max(py - R, (int)c.y), y1 = Mth::Max(py + R, (int)c.y);
				if (y0 == y1) continue;
				if (!open) { open = true; textures->loadAndBindTexture(kind == RAIN ? "environment/rain.png" : "environment/snow.png"); t.begin(); }
				const int n = c.x * c.x * 3121 + c.x * 45238971 + c.z * c.z * 418711 + c.z * 13761;
				Random r((c.x * c.x * 3121 + c.x * 45238971) ^ (c.z * c.z * 418711 + c.z * 13761));
				const float dx = c.x + 0.5f - ex, dz = c.z + 0.5f - ez, d = (dx * dx + dz * dz) / (R * R);
				const float* s = side[((c.z - pz + 16) & 31) << 5 | ((c.x - px + 16) & 31)];
				const float wx = s[0] * 0.5f, wz = s[1] * 0.5f;
				float u = 0, v, al;
				if (kind == RAIN) {
					v = -(((ticks + n) & 31) + a) / 32 * (3 + r.nextFloat());
					v -= floorf(v / 16) * 16;
					al = ((1 - d) * 0.5f + 0.5f) * rain;
				} else {
					const float time = ticks % 24000 + a;
					u = r.nextFloat() + time * 0.01f * (r.nextFloat() - 0.5f);
					v = r.nextFloat() + time * 0.001f * (r.nextFloat() - 0.5f) - ((ticks & 511) + a) / 512;
					al = ((1 - d) * 0.3f + 0.5f) * rain;
				}
				if (al <= 0) continue;
				const float br = level->getBrightness(c.x, Mth::clamp(Mth::Max((int)c.y, py), 0, 127), c.z);
				t.color(br, br, br, al);
				t.vertexUV(c.x + 0.5f - wx, (float)y1, c.z + 0.5f - wz, u, y0 * 0.25f + v);
				t.vertexUV(c.x + 0.5f + wx, (float)y1, c.z + 0.5f + wz, u + 1, y0 * 0.25f + v);
				t.vertexUV(c.x + 0.5f + wx, (float)y0, c.z + 0.5f + wz, u + 1, y1 * 0.25f + v);
				t.vertexUV(c.x + 0.5f - wx, (float)y0, c.z + 0.5f - wz, u, y1 * 0.25f + v);
			}
			if (open) t.draw();
		}
		t.offset(0, 0, 0);
		glEnable2(GL_CULL_FACE);
		glDisable2(GL_BLEND);
	}
	for (int b = 0; b < Weather::BOLTS; ++b) {
		const Weather::Bolt& bolt = level->weather.bolts[b];
		if (bolt.life <= 0) continue;
		glDisable2(GL_TEXTURE_2D);
		glDisable2(GL_CULL_FACE);
		glDisable2(GL_FOG);
		glEnable2(GL_BLEND);
		glBlendFunc2(GL_SRC_ALPHA, GL_ONE);
		float bx[8], bz[8], d0 = 0, d1 = 0;
		Random walk(bolt.seed);
		for (int i = 7; i >= 0; --i) { bx[i] = d0; bz[i] = d1; d0 += walk.nextInt(11) - 5; d1 += walk.nextInt(11) - 5; }
		t.offset(bolt.x - ex, bolt.y - ey, bolt.z - ez);
		t.begin();
		t.color(0.45f, 0.45f, 0.5f, 0.3f);
		for (int i = 0; i < 4; ++i) {
			Random r(bolt.seed);
			for (int j = 0; j < 3; ++j) {
				const int from = 7 - j, to = j ? from - 2 : 0;
				float x = bx[from] - d0, z = bz[from] - d1;
				for (int k = from; k >= to; --k) {
					const float x0 = x, z0 = z;
					x += j ? r.nextInt(31) - 15 : r.nextInt(11) - 5;
					z += j ? r.nextInt(31) - 15 : r.nextInt(11) - 5;
					float top = 0.1f + i * 0.2f, low = top;
					if (j == 0) { top *= k * 0.1f + 1; low *= (k - 1) * 0.1f + 1; }
					static const int CX[] = { -1, 1, 1, -1, -1 }, CZ[] = { -1, -1, 1, 1, -1 };
					for (int c = 0; c < 4; ++c) {
						t.vertex(x + CX[c] * low, k * 16.0f, z + CZ[c] * low);
						t.vertex(x0 + CX[c] * top, (k + 1) * 16.0f, z0 + CZ[c] * top);
						t.vertex(x0 + CX[c + 1] * top, (k + 1) * 16.0f, z0 + CZ[c + 1] * top);
						t.vertex(x + CX[c + 1] * low, k * 16.0f, z + CZ[c + 1] * low);
					}
				}
			}
		}
		t.draw();
		t.offset(0, 0, 0);
		glBlendFunc2(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
		glDisable2(GL_BLEND);
		glEnable2(GL_CULL_FACE);
		glEnable2(GL_TEXTURE_2D);
	}
	glColor4f2(1, 1, 1, 1);
}

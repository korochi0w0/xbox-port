#include "Caves.h"
#include "../tile/Tile.h"
#include "../../../util/Mth.h"

enum { RANGE = 7 }; // chunks around; Java looks 8 away, which hardly ever matters

void Caves::carve(int xc_, int zc_, unsigned char* blocks_) {
	xc = xc_; zc = zc_; blocks = blocks_;
	Random r(seed);
	const long sx = r.nextInt() | 1, sz = r.nextInt() | 1;
	for (int x = xc - RANGE; x <= xc + RANGE; ++x)
		for (int z = zc - RANGE; z <= zc + RANGE; ++z) {
			r.setSeed((x * sx) ^ (z * sz) ^ seed);
			int n = r.nextInt(r.nextInt(r.nextInt(15) + 1) + 1);
			if (r.nextInt(7) != 0) n = 0;
			for (int i = 0; i < n; ++i) {
				Way w = { (double)(x * 16 + r.nextInt(16)), (double)r.nextInt(r.nextInt(120) + 8), (double)(z * 16 + r.nextInt(16)), 0, 0, 0, 0, 0, 1 };
				int ways = 1;
				if (r.nextInt(4) == 0) { // a room, and more ways out of it
					Way room = w;
					room.thick = 1 + r.nextFloat() * 6; room.step = -1; room.steps = -1; room.flat = 0.5;
					tunnel(r.nextInt(), room);
					ways += r.nextInt(4);
				}
				for (int k = 0; k < ways; ++k) {
					w.yaw = r.nextFloat() * Mth::PI * 2;
					w.pitch = (r.nextFloat() - 0.5f) * 2 / 8;
					w.thick = r.nextFloat() * 2 + r.nextFloat();
					if (r.nextInt(10) == 0) w.thick *= r.nextFloat() * r.nextFloat() * 3 + 1;
					tunnel(r.nextInt(), w);
				}
			}
			// and one chunk in fifty starts a ravine
			r.setSeed((x * sx) ^ (z * sz) ^ seed ^ 0x5DEECE6L);
			if (r.nextInt(50) == 0) {
				Way w = { (double)(x * 16 + r.nextInt(16)), (double)(r.nextInt(r.nextInt(40) + 8) + 20), (double)(z * 16 + r.nextInt(16)), 0, 0, 0, 0, 0, 3 };
				w.yaw = r.nextFloat() * Mth::PI * 2;
				w.pitch = (r.nextFloat() - 0.5f) * 2 / 8;
				w.thick = (r.nextFloat() * 2 + r.nextFloat()) * 2;
				ravine(r.nextInt(), w);
			}
		}
}

/// Whether what is left of it can still reach this chunk
bool Caves::passes(const Way& w, int step, int steps, float margin) const {
	const double dx = w.x - (xc * 16 + 8), dz = w.z - (zc * 16 + 8), left = steps - step, far_ = margin + 2 + 16;
	return dx * dx + dz * dz - left * left <= far_ * far_;
}

void Caves::tunnel(long s, Way w) {
	Random r(s);
	float turn = 0, tilt = 0;
	if (w.steps <= 0) { const int far_ = RANGE * 16 - 16; w.steps = far_ - r.nextInt(far_ / 4); }
	const bool room = w.step == -1;
	if (room) w.step = w.steps / 2;
	const int fork = r.nextInt(w.steps / 2) + w.steps / 4;
	const bool steep = r.nextInt(6) == 0;
	for (; w.step < w.steps; ++w.step) {
		const double rad = 1.5 + Mth::sin(w.step * Mth::PI / w.steps) * w.thick, high = rad * w.flat;
		const float c = Mth::cos(w.pitch);
		w.x += Mth::cos(w.yaw) * c; w.y += Mth::sin(w.pitch); w.z += Mth::sin(w.yaw) * c;
		w.pitch = w.pitch * (steep ? 0.92f : 0.7f) + tilt * 0.1f;
		w.yaw += turn * 0.1f;
		tilt *= 0.9f; turn *= 0.75f;
		tilt += (r.nextFloat() - r.nextFloat()) * r.nextFloat() * 2;
		turn += (r.nextFloat() - r.nextFloat()) * r.nextFloat() * 4;
		if (!room && w.step == fork && w.thick > 1) {
			for (int k = -1; k < 2; k += 2) {
				Way b = w;
				const long bs = r.nextInt();
				b.thick = r.nextFloat() * 0.5f + 0.5f; b.yaw = w.yaw + k * Mth::PI / 2; b.pitch = w.pitch / 3; b.flat = 1;
				tunnel(bs, b);
			}
			return;
		}
		if (!room && r.nextInt(4) == 0) continue;
		if (!passes(w, w.step, w.steps, w.thick)) return;
		cut(w.x, w.y, w.z, rad, high, NULL);
		if (room) break;
	}
}

void Caves::ravine(long s, Way w) {
	Random r(s);
	const int far_ = RANGE * 16 - 16;
	w.steps = far_ - r.nextInt(far_ / 4);
	float wide[128], f = 1, turn = 0, tilt = 0;
	for (int i = 0; i < 128; ++i) { if (i == 0 || r.nextInt(3) == 0) f = 1 + r.nextFloat() * r.nextFloat(); wide[i] = f * f; }
	for (w.step = 0; w.step < w.steps; ++w.step) {
		double rad = 1.5 + Mth::sin(w.step * Mth::PI / w.steps) * w.thick, high = rad * w.flat;
		rad *= r.nextFloat() * 0.25 + 0.75; high *= r.nextFloat() * 0.25 + 0.75;
		const float c = Mth::cos(w.pitch);
		w.x += Mth::cos(w.yaw) * c; w.y += Mth::sin(w.pitch); w.z += Mth::sin(w.yaw) * c;
		w.pitch = w.pitch * 0.7f + tilt * 0.05f;
		w.yaw += turn * 0.05f;
		tilt *= 0.8f; turn *= 0.5f;
		tilt += (r.nextFloat() - r.nextFloat()) * r.nextFloat() * 2;
		turn += (r.nextFloat() - r.nextFloat()) * r.nextFloat() * 4;
		if (r.nextInt(4) == 0) continue;
		if (!passes(w, w.step, w.steps, w.thick)) return;
		cut(w.x, w.y, w.z, rad, high, wide);
	}
}

void Caves::cut(double x, double y, double z, double r, double h, const float* wide) {
	const int bx = xc * 16, bz = zc * 16;
	if (x < bx - 8 - r * 2 || z < bz - 8 - r * 2 || x > bx + 24 + r * 2 || z > bz + 24 + r * 2) return;
	const int x0 = Mth::Max(0, Mth::floor((float)(x - r)) - bx - 1), x1 = Mth::Min(16, Mth::floor((float)(x + r)) - bx + 1);
	const int y0 = Mth::Max(1, Mth::floor((float)(y - h)) - 1), y1 = Mth::Min(120, Mth::floor((float)(y + h)) + 1);
	const int z0 = Mth::Max(0, Mth::floor((float)(z - r)) - bz - 1), z1 = Mth::Min(16, Mth::floor((float)(z + r)) - bz + 1);
	if (x0 >= x1 || z0 >= z1 || y0 >= y1) return;
	const int still = Tile::calmWater->id, flowing = Tile::water->id;
	// never into water: the walls of the box are enough to tell
	for (int i = x0; i < x1; ++i) for (int k = z0; k < z1; ++k)
		for (int j = Mth::Min(126, y1 + 1); j >= y0 - 1; --j) {
			const int t = blocks[i << 11 | k << 7 | j];
			if (t == still || t == flowing) return;
			if (j != y0 - 1 && i != x0 && i != x1 - 1 && k != z0 && k != z1 - 1) j = y0;
		}
	const int rock = Tile::rock->id, dirt = Tile::dirt->id, grass = ((Tile*)Tile::grass)->id, mycel = Tile::mycelium->id;
	for (int i = x0; i < x1; ++i) {
		const float dx = (float)((i + bx + 0.5 - x) / r);
		for (int k = z0; k < z1; ++k) {
			const float dz = (float)((k + bz + 0.5 - z) / r);
			if (dx * dx + dz * dz >= 1) continue;
			bool turf = false;
			unsigned char* column = blocks + (i << 11 | k << 7);
			for (int j = y1; j > y0; --j) {
				const float dy = (float)((j - 1 + 0.5 - y) / h);
				if (wide ? (dx * dx + dz * dz) * wide[j - 1] + dy * dy / 6 >= 1 : dy <= -0.7f || dx * dx + dy * dy + dz * dz >= 1) continue;
				const int t = column[j], over = j < 127 ? column[j + 1] : 0;
				if (t == grass || t == mycel) turf = true;
				const bool soft = t == Tile::sand->id || t == Tile::gravel->id;
				if (!(t == rock || t == dirt || t == grass || t == mycel || t == Tile::hardenedClay->id || t == Tile::stainedClay->id || t == Tile::sandStone->id || t == Tile::topSnow->id
					|| (soft && over != still && over != flowing))) continue;
				if (j - 1 < 10) column[j] = Tile::calmLava->id;
				else {
					column[j] = 0;
					if (over == Tile::sand->id) column[j + 1] = Tile::sandStone->id;
					if (turf && column[j - 1] == dirt) column[j - 1] = grass;
				}
			}
		}
	}
}

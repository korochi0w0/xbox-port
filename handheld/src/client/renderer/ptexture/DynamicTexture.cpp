#include "DynamicTexture.h"

#include <cstring>
#include "../Textures.h"
#include "../../../AppPlatform.h"
#include "../../../world/level/tile/Tile.h"
#include "../../../util/Mth.h"

//
// DynamicTexture
//
DynamicTexture::DynamicTexture(int tex_)
:   tex(tex_),
	replicate(1), size(16), fresh(true)
{
	memset(pixels, 0, 16*16*4);
}

void DynamicTexture::bindTexture(Textures* tex) {
	tex->loadAndBindTexture("terrain.png");
}

//
// WaterTexture
// I was thinking of adding something simple (a simple frame copy from a
// "still water image sequence") every n:th tick for calm water, and shifting
// the rows of a texture for the running water. I might do that, but I got
// impressed over the java code, so I will try that first.. and I suspect they
// wont mix very good.
/*
WaterTexture::WaterTexture()
:   super(Tile::water->tex),
	_tick(0),
	_frame(0)
{
}

void WaterTexture::tick() {
}
*/

WaterTexture::WaterTexture()
:   super(Tile::water->tex),
	_tick(0),
	_frame(0)
{
	current = new float[16*16];
	next = new float[16*16];
	heat = new float[16*16];
	heata = new float[16*16];

	for (int i = 0; i < 256; ++i) {
		current[i] = 0;
		next[i] = 0;
		heat[i] = 0;
		heata[i] = 0;
	}
}

WaterTexture::~WaterTexture() {
	delete[] current;
	delete[] next;
	delete[] heat;
	delete[] heata;
}

void WaterTexture::tick()
{
	for (int x = 0; x < 16; x++)
		for (int y = 0; y < 16; y++) {
			float pow = 0;
			for (int xx = x - 1; xx <= x + 1; xx++) {
				int xi = (xx) & 15;
				int yi = (y) & 15;
				pow += current[xi + yi * 16];
			}
			next[x + y * 16] = pow / 3.3f + heat[x + y * 16] * 0.8f;
		}

	for (int x = 0; x < 16; x++)
		for (int y = 0; y < 16; y++) {
			heat[x + y * 16] += heata[x + y * 16] * 0.05f;

			if (heat[x + y * 16] < 0) heat[x + y * 16] = 0;
			heata[x + y * 16] -= 0.1f;
			if (Mth::random() < 0.05f) {
				heata[x + y * 16] = 0.5f;
			}
		}

	float* tmp = next;
	next = current;
	current = tmp;

	for (int i = 0; i < 256; i++) {
		float pow = current[i];
		if (pow > 1) pow = 1;
		if (pow < 0) pow = 0;

		float pp = pow * pow;

		int r = (int) (32 + pp * 32);
		int g = (int) (50 + pp * 64);
		int b = (int) (255);
		int a = (int) (146 + pp * 50);

		//if (anaglyph3d) {
		//	int rr = (r * 30 + g * 59 + b * 11) / 100;
		//	int gg = (r * 30 + g * 70) / (100);
		//	int bb = (r * 30 + b * 70) / (100);

		//	r = rr;
		//	g = gg;
		//	b = bb;
		//}

		pixels[i * 4 + 0] = r;
		pixels[i * 4 + 1] = g;
		pixels[i * 4 + 2] = b;
		pixels[i * 4 + 3] = a;
	}
}

//
// WaterSideTexture
//
WaterSideTexture::WaterSideTexture()
:   super(Tile::water->tex + 1),
	_tick(0),
	_frame(0),
	_tickCount(0)
{
	replicate = 2;

	current = new float[16*16];
	next = new float[16*16];
	heat = new float[16*16];
	heata = new float[16*16];

	for (int i = 0; i < 256; ++i) {
		current[i] = 0;
		next[i] = 0;
		heat[i] = 0;
		heata[i] = 0;
	}
}

WaterSideTexture::~WaterSideTexture() {
	delete[] current;
	delete[] next;
	delete[] heat;
	delete[] heata;
}

void WaterSideTexture::tick() {
	++_tickCount;
	for (int x = 0; x < 16; x++)
		for (int y = 0; y < 16; y++) {
			float pow = 0;
			for (int xx = y - 2; xx <= y; xx++) {
				int xi = (x) & 15;
				int yi = (xx) & 15;
				pow += current[xi + yi * 16];
			}
			next[x + y * 16] = pow / 3.2f + heat[x + y * 16] * 0.8f;
		}

	for (int x = 0; x < 16; x++)
		for (int y = 0; y < 16; y++) {
			heat[x + y * 16] += heata[x + y * 16] * 0.05f;

			if (heat[x + y * 16] < 0) heat[x + y * 16] = 0;
			heata[x + y * 16] -= 0.3f;
			if (Mth::random() < 0.2) {
				heata[x + y * 16] = 0.5f;
			}
		}
	float* tmp = next;
	next = current;
	current = tmp;

	for (int i = 0; i < 256; i++) {
		float pow = current[(i - _tickCount * 16) & 255];
		if (pow > 1) pow = 1;
		if (pow < 0) pow = 0;

		float pp = pow * pow;

		int r = (int) (32 + pp * 32);
		int g = (int) (50 + pp * 64);
		int b = (int) (255);
		int a = (int) (146 + pp * 50);

		//if (anaglyph3d) {
		//	int rr = (r * 30 + g * 59 + b * 11) / 100;
		//	int gg = (r * 30 + g * 70) / (100);
		//	int bb = (r * 30 + b * 70) / (100);

		//	r = rr;
		//	g = gg;
		//	b = bb;
		//}

		pixels[i * 4 + 0] = r;
		pixels[i * 4 + 1] = g;
		pixels[i * 4 + 2] = b;
		pixels[i * 4 + 3] = a;
	}
}

//
// FireTexture
//
FireTexture::FireTexture(AppPlatform* platform, int which)
:	DynamicTexture(31 + which * 16), frames(NULL), which(which), at(which * 9)
{
	TextureData d = platform->loadTexture("misc/fire.png", true);
	if (!d.data) return;
	frames = new unsigned char[32 * 1024];
	for (int y = 0; y < 512; ++y) memcpy(frames + y * 64, d.data + (y * 32 + which * 16) * 4, 64);
	delete[] d.data;
}

void FireTexture::tick() {
	at = (at + 1) & 63;
	fresh = !(at & 1);
	if (frames) memcpy(pixels, frames + (at >> 1) * 1024, 1024);
}

//
// StripTexture
//
static const struct { int x, size, frames, ticks; } STRIPS[StripTexture::KINDS] = { { 0, 16, 32, 1 }, { 16, 16, 20, 2 }, { 32, 16, 3, 8 }, { 48, 16, 5, 5 }, { 64, 32, 16, 3 } };

StripTexture::StripTexture(const TextureData& sheet, Kind kind, int slot)
:	DynamicTexture(slot), frames(NULL), shown(pixels), kind(kind), count(STRIPS[kind].frames), time(-1)
{
	size = STRIPS[kind].size;
	const int row = size * 4, rows = size * count;
	if (!sheet.data || sheet.w < STRIPS[kind].x + size || sheet.h < rows) return;
	frames = new unsigned char[row * rows];
	for (int y = 0; y < rows; ++y) memcpy(frames + y * row, sheet.data + (y * sheet.w + STRIPS[kind].x) * 4, row);
}

void StripTexture::tick() {
	fresh = false;
	if (!frames) return;
	const int ticks = STRIPS[kind].ticks, bytes = size * size * 4;
	++time;
	if (kind == MAGMA) { // glides from one picture to the next
		if (time % 2) return;
		const int from = time / ticks % count, to = (from + 1) % count, part = time % ticks;
		const unsigned char* a = frames + from * bytes, * b = frames + to * bytes;
		for (int i = 0; i < bytes; ++i) pixels[i] = (unsigned char)((a[i] * (ticks - part) + b[i] * part) / ticks);
		fresh = true;
		return;
	}
	if (time % ticks) return;
	int f = time / ticks;
	if (kind == LAVA) { f %= 38; if (f > 19) f = 38 - f; } // there and back
	else f %= count;
	shown = frames + f * bytes;
	fresh = true;
}

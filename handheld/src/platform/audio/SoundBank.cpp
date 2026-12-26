#include "SoundBank.h"
#include "../log.h"
#include "../../util/Mth.h"
#include <cstring>

bool SoundBank::open(const char* name) {
	fp = fopen(name, "rb");
	if (!fp) { LOGE("No sound bank: %s\n", name); return false; }
	char magic[4];
	int n[3];
	if (fread(magic, 1, 4, fp) != 4 || memcmp(magic, "XSB3", 4) || fread(n, 4, 3, fp) != 3) { fclose(fp); fp = NULL; return false; }
	struct Raw { char name[48]; int first, count; } raw;
	for (int i = 0; i < n[0]; ++i) {
		fread(&raw, sizeof(raw), 1, fp);
		Event e = { raw.first, raw.count };
		events[raw.name] = e;
	}
	refs.resize(n[1]);
	fread(&refs[0], sizeof(Ref), n[1], fp);
	files.resize(n[2]);
	for (int i = 0; i < n[2]; ++i) {
		int v[3];
		fread(v, 4, 3, fp);
		SoundFile f = { v[0], v[1], v[2], NULL, 0, false };
		files[i] = f;
	}
	return true;
}

const SoundBank::Ref* SoundBank::pick(const std::string& name) const {
	std::map<std::string, Event>::const_iterator it = events.find(name);
	if (it == events.end()) return NULL;
	return &refs[it->second.first + Mth::random(it->second.count)];
}

bool SoundBank::read(SoundFile& f, unsigned char* to) {
	if (!fp || fseek(fp, f.offset, SEEK_SET) != 0) return false;
	const size_t bytes = (f.frames + 1) / 2;
	return fread(to, 1, bytes, fp) == bytes;
}

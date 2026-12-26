#include "Sound.h"

#if defined(XBOX)

// Sounds live in one bank on disc instead of ~6 MB of arrays in the executable
#include "../../platform/log.h"
#include <cstring>

SoundDesc SA_cloth1;
SoundDesc SA_cloth2;
SoundDesc SA_cloth3;
SoundDesc SA_cloth4;
SoundDesc SA_grass1;
SoundDesc SA_grass2;
SoundDesc SA_grass3;
SoundDesc SA_grass4;
SoundDesc SA_gravel1;
SoundDesc SA_gravel2;
SoundDesc SA_gravel3;
SoundDesc SA_gravel4;
SoundDesc SA_sand1;
SoundDesc SA_sand2;
SoundDesc SA_sand3;
SoundDesc SA_sand4;
SoundDesc SA_stone1;
SoundDesc SA_stone2;
SoundDesc SA_stone3;
SoundDesc SA_stone4;
SoundDesc SA_wood1;
SoundDesc SA_wood2;
SoundDesc SA_wood3;
SoundDesc SA_wood4;
SoundDesc SA_click;
SoundDesc SA_explode;
SoundDesc SA_splash;
SoundDesc SA_door_open;
SoundDesc SA_door_close;
SoundDesc SA_pop;
SoundDesc SA_hurt;
SoundDesc SA_glass1;
SoundDesc SA_glass2;
SoundDesc SA_glass3;
SoundDesc SA_sheep1;
SoundDesc SA_sheep2;
SoundDesc SA_sheep3;
SoundDesc SA_pig1;
SoundDesc SA_pig2;
SoundDesc SA_pig3;
SoundDesc SA_pigdeath;
SoundDesc SA_chicken2;
SoundDesc SA_chicken3;
SoundDesc SA_chickenhurt1;
SoundDesc SA_chickenhurt2;
SoundDesc SA_cow1;
SoundDesc SA_cow2;
SoundDesc SA_cow3;
SoundDesc SA_cow4;
SoundDesc SA_cowhurt1;
SoundDesc SA_cowhurt2;
SoundDesc SA_cowhurt3;
SoundDesc SA_zombie1;
SoundDesc SA_zombie2;
SoundDesc SA_zombie3;
SoundDesc SA_zpig1;
SoundDesc SA_zpig2;
SoundDesc SA_zpig3;
SoundDesc SA_zpig4;
SoundDesc SA_zpigangry1;
SoundDesc SA_zpigangry2;
SoundDesc SA_zpigangry3;
SoundDesc SA_zpigangry4;
SoundDesc SA_zpigdeath;
SoundDesc SA_zpighurt1;
SoundDesc SA_zpighurt2;
SoundDesc SA_zombiedeath;
SoundDesc SA_zombiehurt1;
SoundDesc SA_zombiehurt2;
SoundDesc SA_bow;
SoundDesc SA_bowhit1;
SoundDesc SA_bowhit2;
SoundDesc SA_bowhit3;
SoundDesc SA_bowhit4;
SoundDesc SA_fallbig1;
SoundDesc SA_fallbig2;
SoundDesc SA_fallsmall;
SoundDesc SA_skeleton1;
SoundDesc SA_skeleton2;
SoundDesc SA_skeleton3;
SoundDesc SA_skeletondeath;
SoundDesc SA_skeletonhurt1;
SoundDesc SA_skeletonhurt2;
SoundDesc SA_skeletonhurt3;
SoundDesc SA_skeletonhurt4;
SoundDesc SA_spider1;
SoundDesc SA_spider2;
SoundDesc SA_spider3;
SoundDesc SA_spider4;
SoundDesc SA_spiderdeath;
SoundDesc SA_creeper1;
SoundDesc SA_creeper2;
SoundDesc SA_creeper3;
SoundDesc SA_creeper4;
SoundDesc SA_creeperdeath;
SoundDesc SA_eat1;
SoundDesc SA_eat2;
SoundDesc SA_eat3;
SoundDesc SA_fuse;
SoundDesc SA_pop2;
SoundDesc SA_orb;
SoundDesc SA_levelup;
SoundDesc SA_anvil;
SoundDesc SA_enchant;
SoundDesc SA_fizz;
SoundDesc SA_ghast;
SoundDesc SA_ghasthurt;
SoundDesc SA_fireball;
SoundDesc SA_blaze;
SoundDesc SA_blazehurt;
SoundDesc SA_magmacube;
SoundDesc SA_enderman;
SoundDesc SA_endermanhurt;
SoundDesc SA_dragon;
SoundDesc SA_dragonhurt;
SoundDesc SA_dragonwing;

static const struct { const char* name; SoundDesc* desc; } SOUND_TABLE[] = {
	{ "orb", &SA_orb },
	{ "levelup", &SA_levelup },
	{ "anvil", &SA_anvil },
	{ "enchant", &SA_enchant },
	{ "fizz", &SA_fizz },
	{ "ghast", &SA_ghast },
	{ "ghasthurt", &SA_ghasthurt },
	{ "fireball", &SA_fireball },
	{ "blaze", &SA_blaze },
	{ "blazehurt", &SA_blazehurt },
	{ "magmacube", &SA_magmacube },
	{ "enderman", &SA_enderman },
	{ "endermanhurt", &SA_endermanhurt },
	{ "dragon", &SA_dragon },
	{ "dragonhurt", &SA_dragonhurt },
	{ "dragonwing", &SA_dragonwing },
	{ "cloth1", &SA_cloth1 },
	{ "cloth2", &SA_cloth2 },
	{ "cloth3", &SA_cloth3 },
	{ "cloth4", &SA_cloth4 },
	{ "grass1", &SA_grass1 },
	{ "grass2", &SA_grass2 },
	{ "grass3", &SA_grass3 },
	{ "grass4", &SA_grass4 },
	{ "gravel1", &SA_gravel1 },
	{ "gravel2", &SA_gravel2 },
	{ "gravel3", &SA_gravel3 },
	{ "gravel4", &SA_gravel4 },
	{ "sand1", &SA_sand1 },
	{ "sand2", &SA_sand2 },
	{ "sand3", &SA_sand3 },
	{ "sand4", &SA_sand4 },
	{ "stone1", &SA_stone1 },
	{ "stone2", &SA_stone2 },
	{ "stone3", &SA_stone3 },
	{ "stone4", &SA_stone4 },
	{ "wood1", &SA_wood1 },
	{ "wood2", &SA_wood2 },
	{ "wood3", &SA_wood3 },
	{ "wood4", &SA_wood4 },
	{ "click", &SA_click },
	{ "explode", &SA_explode },
	{ "splash", &SA_splash },
	{ "door_open", &SA_door_open },
	{ "door_close", &SA_door_close },
	{ "pop", &SA_pop },
	{ "hurt", &SA_hurt },
	{ "glass1", &SA_glass1 },
	{ "glass2", &SA_glass2 },
	{ "glass3", &SA_glass3 },
	{ "sheep1", &SA_sheep1 },
	{ "sheep2", &SA_sheep2 },
	{ "sheep3", &SA_sheep3 },
	{ "pig1", &SA_pig1 },
	{ "pig2", &SA_pig2 },
	{ "pig3", &SA_pig3 },
	{ "pigdeath", &SA_pigdeath },
	{ "chicken2", &SA_chicken2 },
	{ "chicken3", &SA_chicken3 },
	{ "chickenhurt1", &SA_chickenhurt1 },
	{ "chickenhurt2", &SA_chickenhurt2 },
	{ "cow1", &SA_cow1 },
	{ "cow2", &SA_cow2 },
	{ "cow3", &SA_cow3 },
	{ "cow4", &SA_cow4 },
	{ "cowhurt1", &SA_cowhurt1 },
	{ "cowhurt2", &SA_cowhurt2 },
	{ "cowhurt3", &SA_cowhurt3 },
	{ "zombie1", &SA_zombie1 },
	{ "zombie2", &SA_zombie2 },
	{ "zombie3", &SA_zombie3 },
	{ "zpig1", &SA_zpig1 },
	{ "zpig2", &SA_zpig2 },
	{ "zpig3", &SA_zpig3 },
	{ "zpig4", &SA_zpig4 },
	{ "zpigangry1", &SA_zpigangry1 },
	{ "zpigangry2", &SA_zpigangry2 },
	{ "zpigangry3", &SA_zpigangry3 },
	{ "zpigangry4", &SA_zpigangry4 },
	{ "zpigdeath", &SA_zpigdeath },
	{ "zpighurt1", &SA_zpighurt1 },
	{ "zpighurt2", &SA_zpighurt2 },
	{ "zombiedeath", &SA_zombiedeath },
	{ "zombiehurt1", &SA_zombiehurt1 },
	{ "zombiehurt2", &SA_zombiehurt2 },
	{ "bow", &SA_bow },
	{ "bowhit1", &SA_bowhit1 },
	{ "bowhit2", &SA_bowhit2 },
	{ "bowhit3", &SA_bowhit3 },
	{ "bowhit4", &SA_bowhit4 },
	{ "fallbig1", &SA_fallbig1 },
	{ "fallbig2", &SA_fallbig2 },
	{ "fallsmall", &SA_fallsmall },
	{ "skeleton1", &SA_skeleton1 },
	{ "skeleton2", &SA_skeleton2 },
	{ "skeleton3", &SA_skeleton3 },
	{ "skeletondeath", &SA_skeletondeath },
	{ "skeletonhurt1", &SA_skeletonhurt1 },
	{ "skeletonhurt2", &SA_skeletonhurt2 },
	{ "skeletonhurt3", &SA_skeletonhurt3 },
	{ "skeletonhurt4", &SA_skeletonhurt4 },
	{ "spider1", &SA_spider1 },
	{ "spider2", &SA_spider2 },
	{ "spider3", &SA_spider3 },
	{ "spider4", &SA_spider4 },
	{ "spiderdeath", &SA_spiderdeath },
	{ "creeper1", &SA_creeper1 },
	{ "creeper2", &SA_creeper2 },
	{ "creeper3", &SA_creeper3 },
	{ "creeper4", &SA_creeper4 },
	{ "creeperdeath", &SA_creeperdeath },
	{ "eat1", &SA_eat1 },
	{ "eat2", &SA_eat2 },
	{ "eat3", &SA_eat3 },
	{ "fuse", &SA_fuse },
	{ "pop2", &SA_pop2 },
};

void loadSoundBank(const char* filename) {
	static char* samples = NULL;
	if (samples) return;
	FILE* fp = fopen(filename, "rb");
	if (!fp) { LOGE("No sound bank: %s\n", filename); return; }

	struct Entry { char name[24]; int rate, frames, offset; };
	char magic[4];
	int count = 0;
	fread(magic, 1, 4, fp);
	fread(&count, 4, 1, fp);
	if (memcmp(magic, "XSB2", 4) != 0 || count <= 0 || count > 1024) { fclose(fp); return; }
	Entry* entries = new Entry[count];
	fread(entries, sizeof(Entry), count, fp);
	int bytes = 0;
	for (int i = 0; i < count; ++i) {
		const int end = entries[i].offset + (entries[i].frames + 1) / 2; // 4-bit ADPCM
		if (end > bytes) bytes = end;
	}
	samples = new char[bytes];
	if (fread(samples, 1, bytes, fp) == (size_t)bytes)
		for (int i = 0; i < count; ++i)
			for (unsigned j = 0; j < sizeof(SOUND_TABLE) / sizeof(SOUND_TABLE[0]); ++j)
				if (!strncmp(entries[i].name, SOUND_TABLE[j].name, sizeof(entries[i].name)))
					*SOUND_TABLE[j].desc = SoundDesc(samples + entries[i].offset, entries[i].frames * 2, 1, 2, entries[i].rate);
	delete[] entries;
	fclose(fp);
}

#elif !defined(PRE_ANDROID23) && !defined(__APPLE__) && !defined(RPI)

#include "data/cloth1.pcm"
#include "data/cloth2.pcm"
#include "data/cloth3.pcm"
#include "data/cloth4.pcm"
#include "data/grass1.pcm"
#include "data/grass2.pcm"
#include "data/grass3.pcm"
#include "data/grass4.pcm"
#include "data/gravel1.pcm"
#include "data/gravel2.pcm"
#include "data/gravel3.pcm"
#include "data/gravel4.pcm"
#include "data/sand1.pcm"
#include "data/sand2.pcm"
#include "data/sand3.pcm"
#include "data/sand4.pcm"
#include "data/stone1.pcm"
#include "data/stone2.pcm"
#include "data/stone3.pcm"
#include "data/stone4.pcm"
#include "data/wood1.pcm"
#include "data/wood2.pcm"
#include "data/wood3.pcm"
#include "data/wood4.pcm"

#include "data/click.pcm"
#include "data/explode.pcm"
#include "data/splash.pcm"
#include "data/pop.pcm"
#include "data/pop2.pcm"
#include "data/hurt.pcm"
#include "data/door_open.pcm"
#include "data/door_close.pcm"
#include "data/glass1.pcm"
#include "data/glass2.pcm"
#include "data/glass3.pcm"

#include "data/sheep1.pcm"
#include "data/sheep2.pcm"
#include "data/sheep3.pcm"

#include "data/pig1.pcm"
#include "data/pig2.pcm"
#include "data/pig3.pcm"
#include "data/pigdeath.pcm"

//#include "data/chicken1.pcm"
#include "data/chicken2.pcm"
#include "data/chicken3.pcm"
#include "data/chickenhurt1.pcm"
#include "data/chickenhurt2.pcm"

#include "data/cow1.pcm"
#include "data/cow2.pcm"
#include "data/cow3.pcm"
#include "data/cow4.pcm"
#include "data/cowhurt1.pcm"
#include "data/cowhurt2.pcm"
#include "data/cowhurt3.pcm"

#include "data/zombie1.pcm"
#include "data/zombie2.pcm"
#include "data/zombie3.pcm"
#include "data/zombiedeath.pcm"
#include "data/zombiehurt1.pcm"
#include "data/zombiehurt2.pcm"

#include "data/zpig1.pcm"
#include "data/zpig2.pcm"
#include "data/zpig3.pcm"
#include "data/zpig4.pcm"
#include "data/zpigangry1.pcm"
#include "data/zpigangry2.pcm"
#include "data/zpigangry3.pcm"
#include "data/zpigangry4.pcm"
#include "data/zpigdeath.pcm"
#include "data/zpighurt1.pcm"
#include "data/zpighurt2.pcm"

#include "data/bow.pcm"
#include "data/bowhit1.pcm"
#include "data/bowhit2.pcm"
#include "data/bowhit3.pcm"
#include "data/bowhit4.pcm"
#include "data/fallbig1.pcm"
#include "data/fallbig2.pcm"
#include "data/fallsmall.pcm"
#include "data/skeleton1.pcm"
#include "data/skeleton2.pcm"
#include "data/skeleton3.pcm"
#include "data/skeletondeath.pcm"
#include "data/skeletonhurt1.pcm"
#include "data/skeletonhurt2.pcm"
#include "data/skeletonhurt3.pcm"
#include "data/skeletonhurt4.pcm"
#include "data/spider1.pcm"
#include "data/spider2.pcm"
#include "data/spider3.pcm"
#include "data/spider4.pcm"
#include "data/spiderdeath.pcm"

#include "data/creeper1.pcm"
#include "data/creeper2.pcm"
#include "data/creeper3.pcm"
#include "data/creeper4.pcm"
#include "data/creeperdeath.pcm"
#include "data/eat1.pcm"
#include "data/eat2.pcm"
#include "data/eat3.pcm"
#include "data/fuse.pcm"

SoundDesc SA_cloth1((char*)PCM_cloth1);
SoundDesc SA_cloth2((char*)PCM_cloth2);
SoundDesc SA_cloth3((char*)PCM_cloth3);
SoundDesc SA_cloth4((char*)PCM_cloth4);
SoundDesc SA_grass1((char*)PCM_grass1);
SoundDesc SA_grass2((char*)PCM_grass2);
SoundDesc SA_grass3((char*)PCM_grass3);
SoundDesc SA_grass4((char*)PCM_grass4);
SoundDesc SA_gravel1((char*)PCM_gravel1);
SoundDesc SA_gravel2((char*)PCM_gravel2);
SoundDesc SA_gravel3((char*)PCM_gravel3);
SoundDesc SA_gravel4((char*)PCM_gravel4);
SoundDesc SA_sand1((char*)PCM_sand1);
SoundDesc SA_sand2((char*)PCM_sand2);
SoundDesc SA_sand3((char*)PCM_sand3);
SoundDesc SA_sand4((char*)PCM_sand4);
SoundDesc SA_stone1((char*)PCM_stone1);
SoundDesc SA_stone2((char*)PCM_stone2);
SoundDesc SA_stone3((char*)PCM_stone3);
SoundDesc SA_stone4((char*)PCM_stone4);
SoundDesc SA_wood1((char*)PCM_wood1);
SoundDesc SA_wood2((char*)PCM_wood2);
SoundDesc SA_wood3((char*)PCM_wood3);
SoundDesc SA_wood4((char*)PCM_wood4);

SoundDesc SA_click((char*)PCM_click);
SoundDesc SA_explode((char*)PCM_explode);
SoundDesc SA_splash((char*)PCM_splash);

SoundDesc SA_door_open((char*)PCM_door_open);
SoundDesc SA_door_close((char*)PCM_door_close);
SoundDesc SA_pop((char*)PCM_pop);
SoundDesc SA_hurt((char*)PCM_hurt);
SoundDesc SA_glass1((char*)PCM_glass1);
SoundDesc SA_glass2((char*)PCM_glass2);
SoundDesc SA_glass3((char*)PCM_glass3);

SoundDesc SA_sheep1((char*)PCM_sheep1);
SoundDesc SA_sheep2((char*)PCM_sheep2);
SoundDesc SA_sheep3((char*)PCM_sheep3);
SoundDesc SA_pig1((char*)PCM_pig1);
SoundDesc SA_pig2((char*)PCM_pig2);
SoundDesc SA_pig3((char*)PCM_pig3);
SoundDesc SA_pigdeath((char*)PCM_pigdeath);

//SoundDesc SA_chicken1((char*)PCM_chicken1);
SoundDesc SA_chicken2((char*)PCM_chicken2);
SoundDesc SA_chicken3((char*)PCM_chicken3);
SoundDesc SA_chickenhurt1((char*)PCM_chickenhurt1);
SoundDesc SA_chickenhurt2((char*)PCM_chickenhurt2);
SoundDesc SA_cow1((char*)PCM_cow1);
SoundDesc SA_cow2((char*)PCM_cow2);
SoundDesc SA_cow3((char*)PCM_cow3);
SoundDesc SA_cow4((char*)PCM_cow4);
SoundDesc SA_cowhurt1((char*)PCM_cowhurt1);
SoundDesc SA_cowhurt2((char*)PCM_cowhurt2);
SoundDesc SA_cowhurt3((char*)PCM_cowhurt3);

SoundDesc SA_zombie1((char*)PCM_zombie1);
SoundDesc SA_zombie2((char*)PCM_zombie2);
SoundDesc SA_zombie3((char*)PCM_zombie3);

SoundDesc SA_zpig1((char*)PCM_zpig1);
SoundDesc SA_zpig2((char*)PCM_zpig2);
SoundDesc SA_zpig3((char*)PCM_zpig3);
SoundDesc SA_zpig4((char*)PCM_zpig4);
SoundDesc SA_zpigangry1((char*)PCM_zpigangry1);
SoundDesc SA_zpigangry2((char*)PCM_zpigangry2);
SoundDesc SA_zpigangry3((char*)PCM_zpigangry3);
SoundDesc SA_zpigangry4((char*)PCM_zpigangry4);
SoundDesc SA_zpigdeath((char*)PCM_zpigdeath);
SoundDesc SA_zpighurt1((char*)PCM_zpighurt1);
SoundDesc SA_zpighurt2((char*)PCM_zpighurt2);

SoundDesc SA_zombiedeath((char*)PCM_zombiedeath);
SoundDesc SA_zombiehurt1((char*)PCM_zombiehurt1);
SoundDesc SA_zombiehurt2((char*)PCM_zombiehurt2);

SoundDesc SA_bow((char*)PCM_bow);
SoundDesc SA_bowhit1((char*)PCM_bowhit1);
SoundDesc SA_bowhit2((char*)PCM_bowhit2);
SoundDesc SA_bowhit3((char*)PCM_bowhit3);
SoundDesc SA_bowhit4((char*)PCM_bowhit4);
SoundDesc SA_fallbig1((char*)PCM_fallbig1);
SoundDesc SA_fallbig2((char*)PCM_fallbig2);
SoundDesc SA_fallsmall((char*)PCM_fallsmall);
SoundDesc SA_skeleton1((char*)PCM_skeleton1);
SoundDesc SA_skeleton2((char*)PCM_skeleton2);
SoundDesc SA_skeleton3((char*)PCM_skeleton3);
SoundDesc SA_skeletondeath((char*)PCM_skeletondeath);
SoundDesc SA_skeletonhurt1((char*)PCM_skeletonhurt1);
SoundDesc SA_skeletonhurt2((char*)PCM_skeletonhurt2);
SoundDesc SA_skeletonhurt3((char*)PCM_skeletonhurt3);
SoundDesc SA_skeletonhurt4((char*)PCM_skeletonhurt4);
SoundDesc SA_spider1((char*)PCM_spider1);
SoundDesc SA_spider2((char*)PCM_spider2);
SoundDesc SA_spider3((char*)PCM_spider3);
SoundDesc SA_spider4((char*)PCM_spider4);
SoundDesc SA_spiderdeath((char*)PCM_spiderdeath);

SoundDesc SA_creeper1((char*)PCM_creeper1);
SoundDesc SA_creeper2((char*)PCM_creeper2);
SoundDesc SA_creeper3((char*)PCM_creeper3);
SoundDesc SA_creeper4((char*)PCM_creeper4);
SoundDesc SA_creeperdeath((char*)PCM_creeperdeath);
SoundDesc SA_eat1((char*)PCM_eat1);
SoundDesc SA_eat2((char*)PCM_eat2);
SoundDesc SA_eat3((char*)PCM_eat3);
SoundDesc SA_fuse((char*)PCM_fuse);

#endif /*!PRE_ANDROID23 && !__APPLE__*/

#include "SoundSystemXbox.h"
#include "../../client/sound/Sound.h"
#include "../log.h"
#include "../CThread.h"
#include <SDL.h>
#include <cstdlib>
#include <cmath>
#include <cstring>

SoundSystemXbox::SoundSystemXbox() : _device(0), _rate(48000), _angle(0), bytesUsed(0), thread(NULL),
	musicFp(NULL), musicPlaying(0), musicVolume(256), musicGain(256), musicLeft(0)
{
	memset(_voices, 0, sizeof(_voices));
	memset(&music, 0, sizeof(music));
	musicBlock[0] = musicBlock[1] = NULL;
	musicReady[0] = musicReady[1] = musicOn = musicChange = musicFade = false;
	if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) { LOGE("No audio: %s\n", SDL_GetError()); return; }
	SDL_AudioSpec want, have;
	SDL_zero(want);
	want.freq = 48000; // AC97 native rate
	want.format = AUDIO_S16LSB;
	want.channels = 2;
	want.samples = 1024;
	want.callback = callback;
	want.userdata = this;
	_device = SDL_OpenAudioDevice(NULL, 0, &want, &have, 0);
	if (!_device) { LOGE("No audio device: %s\n", SDL_GetError()); return; }
	_rate = have.freq;
	if (bank.open("data/sound/sounds.bin")) thread = new CThread(threadMain, this);
	SDL_PauseAudioDevice(_device, 0);
}

SoundSystemXbox::~SoundSystemXbox() { if (_device) SDL_CloseAudioDevice(_device); }

void SoundSystemXbox::enable(bool status) { if (_device) SDL_PauseAudioDevice(_device, status ? 0 : 1); }

void SoundSystemXbox::play(const std::string& event, float x, float y, float z, float volume, float pitch)
{
	const SoundBank::Ref* ref = bank.pick(event);
	if (!ref) { LOGI("Couldn't find a sound with id: %s\n", event.c_str()); return; }
	volume *= ref->volume / 100.0f;
	pitch *= ref->pitch / 100.0f;
	if (!_device || volume <= 0) return;
	pitch = pitch < 0.25f ? 0.25f : pitch > 4 ? 4 : pitch;

	float pan = 0;
	const float dist = sqrtf(x*x + z*z);
	if (dist > 0.5f) {
		const float a = _angle * 3.14159265f / 180.0f;
		pan = -(x * cosf(a) + z * sinf(a)) / dist * 0.7f;
	}
	SoundFile& f = bank.files[ref->file];
	Voice v;
	memset(&v, 0, sizeof(v));
	v.file   = &f;
	v.frames = f.frames;
	v.step   = (unsigned)(4096.0f * pitch * f.rate / _rate);
	v.left   = (int)(256 * volume * (pan > 0 ? 1 - pan : 1));
	v.right  = (int)(256 * volume * (pan < 0 ? 1 + pan : 1));

	SDL_LockAudioDevice(_device);
	f.lastUse = SDL_GetTicks();
	if (f.data) start(v);
	else if (requests.size() < 24) {
		Request r = { v, SDL_GetTicks() };
		requests.push_back(r);
	}
	SDL_UnlockAudioDevice(_device);
}

/// With the device locked
void SoundSystemXbox::start(const Voice& ready)
{
	int slot = 0;
	unsigned most = 0;
	for (int i = 0; i < NUM_VOICES; ++i) {
		if (!_voices[i].data) { slot = i; break; }
		if (_voices[i].pos >= most) { most = _voices[i].pos; slot = i; } // steal the oldest
	}
	_voices[slot] = ready;
	_voices[slot].data = ready.file->data;
}

//
// The audio thread reads from the disc, so that nothing else has to wait for it
//
void* SoundSystemXbox::threadMain(void* self)
{
	for (;;) {
		((SoundSystemXbox*)self)->serve();
		CThread::sleep(10);
	}
	return NULL;
}

void SoundSystemXbox::makeRoom(int bytes)
{
	while (bytesUsed + bytes > BUDGET) {
		SDL_LockAudioDevice(_device);
		SoundFile* oldest = NULL;
		for (unsigned i = 0; i < bank.files.size(); ++i) {
			SoundFile& f = bank.files[i];
			if (!f.data || (oldest && f.lastUse >= oldest->lastUse)) continue;
			bool busy = false;
			for (int v = 0; v < NUM_VOICES; ++v) busy |= _voices[v].data && _voices[v].file == &f;
			if (!busy) oldest = &f;
		}
		unsigned char* gone = NULL;
		if (oldest) { gone = oldest->data; oldest->data = NULL; bytesUsed -= (oldest->frames + 1) / 2; }
		SDL_UnlockAudioDevice(_device);
		if (!gone) return;
		free(gone);
	}
}

void SoundSystemXbox::serve()
{
	feedMusic();
	SDL_LockAudioDevice(_device);
	const bool any = !requests.empty();
	Request r;
	if (any) { r = requests.front(); requests.erase(requests.begin()); }
	SDL_UnlockAudioDevice(_device);
	if (!any) return;
	SoundFile& f = *r.voice.file;
	if (!f.data) {
		const int bytes = (f.frames + 1) / 2;
		makeRoom(bytes);
		unsigned char* d = (unsigned char*)malloc(bytes + 4);
		if (!d) return;
		if (!bank.read(f, d)) { free(d); return; }
		SDL_LockAudioDevice(_device);
		f.data = d;
		bytesUsed += bytes;
		SDL_UnlockAudioDevice(_device);
	}
	SDL_LockAudioDevice(_device);
	if (SDL_GetTicks() - r.time < 500) start(r.voice); // later than that it would only confuse
	SDL_UnlockAudioDevice(_device);
}

void SoundSystemXbox::playMusic(const std::string& name, float volume)
{
	if (!_device) return;
	SDL_LockAudioDevice(_device);
	musicWanted = name;
	musicVolume = (int)(volume * 256);
	musicChange = true;
	musicOn = !name.empty();
	SDL_UnlockAudioDevice(_device);
}

void SoundSystemXbox::feedMusic()
{
	if (musicChange) {
		SDL_LockAudioDevice(_device);
		musicChange = musicReady[0] = musicReady[1] = musicFade = false;
		music.data = NULL;
		musicFile = musicWanted;
		SDL_UnlockAudioDevice(_device);
		if (musicFp) { fclose(musicFp); musicFp = NULL; }
		if (musicFile.empty()) return;
		musicFp = fopen(("data/sound/music/" + musicFile + ".adp").c_str(), "rb");
		int head[2] = { 0, 0 };
		if (!musicFp || fread(head, 4, 2, musicFp) != 2) { LOGI("No music: %s\n", musicFile.c_str()); musicOn = false; return; }
		musicLeft = head[1];
		for (int i = 0; i < 2; ++i) if (!musicBlock[i]) musicBlock[i] = (unsigned char*)malloc(MUSIC_BLOCK + 4);
		memset(&music, 0, sizeof(music));
		music.step = (unsigned)(4096.0f * head[0] / _rate);
		musicPlaying = 0;
		musicGain = 256;
	}
	if (!musicFp) return;
	for (int k = 0; k < 2; ++k) {
		const int i = (musicPlaying + k) & 1;
		if (musicReady[i] || musicLeft <= 0) continue;
		const int got = (int)fread(musicBlock[i], 1, MUSIC_BLOCK, musicFp) * 2;
		musicFrames[i] = got < musicLeft ? got : musicLeft;
		musicLeft = got ? musicLeft - musicFrames[i] : 0;
		if (!got) continue;
		SDL_LockAudioDevice(_device);
		musicReady[i] = true;
		if (!music.data && i == musicPlaying) { music.data = musicBlock[i]; music.frames = musicFrames[i]; }
		SDL_UnlockAudioDevice(_device);
	}
}

void SoundSystemXbox::callback(void* self, unsigned char* stream, int bytes)
{
	short* out = (short*)stream;
	int frames = bytes / 4;
	while (frames > 0) {
		const int n = frames > 1024 ? 1024 : frames;
		((SoundSystemXbox*)self)->mix(out, n);
		out += n * 2;
		frames -= n;
	}
}

static const short STEPS[89] = {
	7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,
	230,253,279,307,337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552,1707,1878,2066,2272,2499,
	2749,3024,3327,3660,4026,4428,4871,5358,5894,6484,7132,7845,8630,9493,10442,11487,12635,13899,15289,16818,18500,
	20350,22385,24623,27086,29794,32767 };

void SoundSystemXbox::Voice::next()
{
	static const signed char adjust[8] = { -1, -1, -1, -1, 2, 4, 6, 8 };
	const int code = (data[decoded >> 1] >> ((decoded & 1) * 4)) & 15, st = STEPS[index];
	++decoded;
	int diff = st >> 3;
	if (code & 4) diff += st;
	if (code & 2) diff += st >> 1;
	if (code & 1) diff += st >> 2;
	s0 = s1;
	s1 += code & 8 ? -diff : diff;
	s1 = s1 > 32767 ? 32767 : s1 < -32768 ? -32768 : s1;
	index += adjust[code & 7];
	index = index < 0 ? 0 : index > 88 ? 88 : index;
}

void SoundSystemXbox::mix(short* out, int frames)
{
	memset(_mixBuffer, 0, frames * 2 * sizeof(int));
	for (int i = 0; i < NUM_VOICES; ++i) {
		Voice& v = _voices[i];
		if (!v.data) continue;
		int* m = _mixBuffer;
		for (int f = 0; f < frames; ++f, m += 2) {
			const unsigned idx = v.pos >> 12;
			if (idx + 1 >= v.frames) { v.data = 0; break; }
			while (v.decoded < idx + 2) v.next();
			const int s = v.s0 + (((v.s1 - v.s0) * (int)(v.pos & 4095)) >> 12);
			m[0] += (s * v.left) >> 8;
			m[1] += (s * v.right) >> 8;
			v.pos += v.step;
		}
	}
	if (music.data) {
		int* m = _mixBuffer;
		for (int f = 0; f < frames; ++f, m += 2) {
			// the decoder carries on from one block into the next
			while (music.data && music.decoded < (music.pos >> 12) + 2) {
				if (music.decoded >= music.frames) {
					musicReady[musicPlaying] = false;
					musicPlaying ^= 1;
					music.pos -= music.decoded << 12;
					music.decoded = 0;
					music.data = musicReady[musicPlaying] ? musicBlock[musicPlaying] : NULL;
					music.frames = musicFrames[musicPlaying];
					if (!music.data) { music.pos = 0; if (musicLeft <= 0) musicOn = false; break; }
				}
				music.next();
				if ((int)music.pos < 0) break;
			}
			if (!music.data) break;
			if (musicFade && (f & 63) == 0 && musicGain > 0) --musicGain;
			if (musicGain <= 0) { musicOn = false; music.data = NULL; musicLeft = 0; break; }
			const int s = (music.s0 + (((music.s1 - music.s0) * (int)(music.pos & 4095)) >> 12)) * musicVolume >> 8;
			m[0] += s * musicGain >> 8;
			m[1] += s * musicGain >> 8;
			music.pos += music.step;
		}
	}
	for (int i = 0; i < frames * 2; ++i) {
		int s = _mixBuffer[i];
		out[i] = (short)(s > 32767 ? 32767 : s < -32768 ? -32768 : s);
	}
}

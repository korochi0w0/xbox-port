#ifndef SoundSystemXbox_H__
#define SoundSystemXbox_H__

#include "SoundSystem.h"
#include "SoundBank.h"
class CThread;

/** Small software mixer feeding an SDL audio device. */
class SoundSystemXbox: public SoundSystem
{
public:
	SoundSystemXbox();
	~SoundSystemXbox();

	virtual bool isAvailable() { return _device != 0; }
	virtual void enable(bool status);
	virtual void setListenerAngle(float deg) { _angle = deg; }
	/// x,y,z are relative to the listener; distance is already in the volume
	virtual void playAt(const SoundDesc& desc, float x, float y, float z, float volume, float pitch) {}
	/// An event of the bank. A recording that isn't in memory starts once the audio thread has read it
	void play(const std::string& event, float x, float y, float z, float volume, float pitch);

	/// Streams a file of data/sound/music; an empty name stops it. radius > 0: a jukebox at that place
	void playMusic(const std::string& name, float volume);
	bool isMusicPlaying() const { return musicOn; }
	const std::string& musicName() const { return musicFile; }
	void setMusicVolume(float volume) { musicVolume = (int)(volume * 256); }
	void fadeMusic() { musicFade = true; }

private:
	/// data is IMA ADPCM, low nibble first; s0 and s1 are the samples around pos
	struct Voice {
		SoundFile* file;
		const unsigned char* data;
		unsigned frames, pos, step, decoded;
		int left, right, s0, s1, index;
		void next();
	};
	static const int NUM_VOICES = 16;

	static void callback(void* self, unsigned char* stream, int bytes);
	void mix(short* out, int frames);
	void start(const Voice& v);
	static void* threadMain(void* self);
	void serve();
	void feedMusic();
	void makeRoom(int bytes);

	static const int BUDGET = 3 * 1024 * 1024, MUSIC_BLOCK = 48 * 1024;
	struct Request { Voice voice; unsigned time; };
	SoundBank bank;
	std::vector<Request> requests;
	int bytesUsed;
	CThread* thread;

	// two blocks: one plays while the other is read
	std::string musicFile, musicWanted;
	FILE* musicFp;
	unsigned char* musicBlock[2];
	int musicFrames[2], musicPlaying, musicVolume, musicGain, musicLeft;
	volatile bool musicReady[2], musicOn, musicChange, musicFade;
	Voice music;

	Voice _voices[NUM_VOICES];
	int _mixBuffer[2048];
	unsigned _device;
	int _rate;
	float _angle;
};

#endif

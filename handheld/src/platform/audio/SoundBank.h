#ifndef SoundBank_H__
#define SoundBank_H__
#include <string>
#include <vector>
#include <map>
#include <cstdio>

/// One recording in sounds.bin; its samples are only in memory while it is being used
struct SoundFile { int offset, frames, rate; unsigned char* data; unsigned lastUse; bool wanted; };

/** The index of data/sound/sounds.bin, made by project/xbox/tools_import_sounds.py. */
class SoundBank
{
public:
	struct Ref { unsigned short file; unsigned char volume, pitch; };
	bool open(const char* path);
	const Ref* pick(const std::string& event) const;
	bool has(const std::string& event) const { return events.find(event) != events.end(); }
	/// Reads the samples; slow, only for the audio thread
	bool read(SoundFile& f, unsigned char* to);
	std::vector<SoundFile> files;
private:
	struct Event { int first, count; };
	std::map<std::string, Event> events;
	std::vector<Ref> refs;
	std::string path;
	FILE* fp;
};
#endif

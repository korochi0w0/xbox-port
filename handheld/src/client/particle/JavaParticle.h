#ifndef NET_MINECRAFT_CLIENT_PARTICLE__JavaParticle_H__
#define NET_MINECRAFT_CLIENT_PARTICLE__JavaParticle_H__
#include "Particle.h"

/** The particles of Java 1.12.2 that this version never had, with Java's own numbers and its own sheet.
 *  One class: they differ in a few numbers, and in how they fade and move. */
class JavaParticle: public Particle
{
	typedef Particle super;
public:
	enum Kind { HEART, ANGRY, NOTE, PORTAL, ENCHANT, RAIN, SPLASH, WAKE, SUSPENDED, TOWNAURA, HAPPY, MAGICCRIT, DAMAGE,
		SPELL, INSTANT, MOBSPELL, AMBIENT, WITCH, DRIPWATER, DRIPLAVA, CLOUD, SNOWSHOVEL, FALLINGDUST, DRAGONBREATH, ENDROD, TOTEM, SPIT, SPARK, FLASH, KINDS };
	static int find(const std::string& name);

	/// data is a colour for those that take one (MOBSPELL, AMBIENT, FALLINGDUST, SPARK, FLASH; SPELL and INSTANT if not 0)
	JavaParticle(Level* level, Kind kind, float x, float y, float z, float xa, float ya, float za, int data);
	void tick();
	void render(Tesselator& t, float a, float xa, float ya, float za, float xa2, float za2);
	float getBrightness(float a);
private:
	void color(int c) { rCol = (c >> 16 & 255) / 255.0f; gCol = (c >> 8 & 255) / 255.0f; bCol = (c & 255) / 255.0f; }
	void grey(float c) { rCol = gCol = bCol = c; }
	bool wetPlace() const;
	bool sunk(bool drip) const;

	Kind kind;
	short sheet;     ///< with `frames`: the first of eight pictures, played backwards
	bool frames, grows, spreads, landed;
	float oSize, drag, lift, alpha;
	float sx, sy, sz, roll, spin;
	int data;
};
#endif

#include "OtherDimensions.h"
#include "../Level.h"
#include "../levelgen/NetherLevelSource.h"
#include "../levelgen/EndLevelSource.h"

static void liftedRamp(float* ramp, float ambient) {
	for (int i = 0; i <= 15; ++i) {
		const float v = 1 - i / 15.0f;
		ramp[i] = (1 - v) / (v * 3 + 1) * (1 - ambient) + ambient;
	}
}

NetherDimension::NetherDimension() {
	id = NETHER;
	foggy = true;
	ultraWarm = true;
	hasCeiling = true;
	updateLightRamp(); // the base constructor can only reach its own
}

void NetherDimension::updateLightRamp() { liftedRamp(brightnessRamp, 0.5f); }

ChunkSource* NetherDimension::createRandomLevelSource() {
	return new NetherLevelSource(level, level->getSeed());
}

EndDimension::EndDimension() {
	id = END;
	updateLightRamp();
}

void EndDimension::updateLightRamp() { liftedRamp(brightnessRamp, 0.5f); }

ChunkSource* EndDimension::createRandomLevelSource() {
	return new EndLevelSource(level, level->getSeed());
}

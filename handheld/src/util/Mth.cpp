#include "Mth.h"
#include "Random.h"
#include <cmath>
#include <vector>

#include "../Performance.h"

static Random _rand;

namespace Mth
{
	const float PI = 3.1415926535897932384626433832795028841971f; // exactly!
	const float TWO_PI = 2.0f * PI; // exactly!
	const float DEGRAD = PI / 180.0f;
	const float RADDEG = 180.0f / PI;

	float sinTable[1025];

	void initMth() {
		for (int i = 0; i <= 1024; ++i)
			sinTable[i] = (float)::sin(i * (2 * 3.14159265358979323846 / 1024));
	}

#if !defined(__SSE__)
	float sqrt(float x) { return (float)::sqrt(x); }
#endif

	static __inline float fastInvSqrt(float x) {
		float xhalf = 0.5f*x;
		int i = *(int*)&x;
		i = 0x5f3759df - (i>>1);
		x = *(float*)&i;
		x = x*(1.5f - xhalf*x*x);
		return x;
	}
	float invSqrt(float x) {
		//Stopwatch& w = Performance::watches.get("invSqrt");
		//w.start();
		float ret = fastInvSqrt(x);//1.0f / sqrt(x);
		//w.stop();
		return ret;
	}

	float atan(float x) {
		//Performance::watches.get("atan").start();
		float ret = ::atan(x);
		//Performance::watches.get("atan").stop();
		return ret;
	}

	float atan2(float dy, float dx) {
		//Performance::watches.get("atan2").start();
		float ret = ::atan2(dy, dx);
		//Performance::watches.get("atan2").stop();
		return ret;
	}

	float random(){
		return _rand.nextFloat();
	}
	int random(int n){
		return _rand.nextInt(n);
	}

    int intFloorDiv(int a, int b) {
        if (a < 0) return -((-a - 1) / b) - 1;
        return a / b;
    }

	float absDecrease(float value, float with, float min) {
		if (value > 0) return Max(min, value - with);
		return Min(value + with, -min);
	}
	//float absIncrease(float value, float with, float max);

    float absMax(float a, float b) {
        if (a < 0) a = -a;
        if (b < 0) b = -b;
        return a > b ? a : b;
    }

	float absMaxSigned(float a, float b) {
		return abs(a) > abs(b)? a : b;
	}
};

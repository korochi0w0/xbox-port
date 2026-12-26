#ifndef MTH_H__
#define MTH_H__

#include <vector>
#include <set>
#include <algorithm>
#if defined(__SSE__)
	#include <xmmintrin.h>
#endif

namespace Mth {

	extern const float PI;
	extern const float TWO_PI;
	extern const float RADDEG;
	extern const float DEGRAD;

	void initMth();

	// Small enough to disappear into the loops that use them
	inline float abs(float a) { return a >= 0 ? a : -a; }
	inline int   abs(int a)   { return a >= 0 ? a : -a; }
	inline float Min(float a, float b) { return a <= b ? a : b; }
	inline float Max(float a, float b) { return a >= b ? a : b; }
	inline int   Min(int a, int b) { return a <= b ? a : b; }
	inline int   Max(int a, int b) { return a >= b ? a : b; }
	inline int   clamp(int v, int low, int high) { return v > high ? high : v > low ? v : low; }
	inline float clamp(float v, float low, float high) { return v > high ? high : v > low ? v : low; }
	inline float lerp(float src, float dst, float alpha) { return src + (dst - src) * alpha; }
	inline int   lerp(int src, int dst, float alpha) { return src + (int)((dst - src) * alpha); }

#if defined(__SSE__)
	// The Pentium III does these in its SSE unit: no x87 rounding mode switches
	inline int   toInt(float x) { return _mm_cvttss_si32(_mm_set_ss(x)); }
	inline float sqrt(float x)  { return _mm_cvtss_f32(_mm_sqrt_ss(_mm_set_ss(x))); }
#else
	inline int   toInt(float x) { return (int)x; }
	float sqrt(float x);
#endif
	inline int floor(float v) { const int i = toInt(v); return i - (v < i); }
	float invSqrt(float x);

	/// One turn in 1024 steps, 4 KB. The game's table was 256 KB, twice the console's
	/// whole L2 cache; the blend makes this one the more exact of the two.
	extern float sinTable[1025];
	inline float turn(float t) { // t in steps
		const int i = floor(t);
		const float* s = sinTable + (i & 1023);
		return s[0] + (s[1] - s[0]) * (t - i);
	}
	inline float sin(float x) { return turn(x * (1024 / 6.283185307f)); }
	inline float cos(float x) { return turn(x * (1024 / 6.283185307f) + 256); }

	float atan(float x);
	float atan2(float dy, float dx);

	float random();
	int random(int n);

	///@param value The original signed value
	///@param with  The (possibly signed) value to "abs-decrease" <value> with
	///@param min   The minimum value
	float absDecrease(float value, float with, float min);
	//float absIncrease(float value, float with, float max);

	float absMax(float a, float b);
	float absMaxSigned(float a, float b);

	int intFloorDiv(int a, int b);
};

namespace Util
{
	template <class T>
	int removeAll(std::vector<T>& superset, const std::vector<T>& toRemove) {
		int subSize = (int)toRemove.size();
		int removed = 0;

		for (int i = 0; i < subSize; ++i) {
			T elem = toRemove[i];
			int size = (int)superset.size();
			for (int j = 0; j < size; ++j) {
				if (elem == superset[j]) {
					superset.erase( superset.begin() + j, superset.begin() + j + 1);
					++removed;
					break;
				}
			}
		}
		return removed;
	}

	template <class T>
	bool remove(std::vector<T>& list, const T& instance) {
		typename std::vector<T>::iterator it = std::find(list.begin(), list.end(), instance);
		if (it == list.end())
			return false;

		list.erase(it);
		return true;
	}

	// Could perhaps do a template<template ..>
	template <class T>
	bool remove(std::set<T>& list, const T& instance) {
		typename std::set<T>::iterator it = std::find(list.begin(), list.end(), instance);
		if (it == list.end())
			return false;

		list.erase(it);
		return true;
	}
};

#endif // MTH_H__

// Stress test for the VSOP87 / Mars satellite static caches.
//
// Two threads query different bodies at different JDEs.  Before the per-body
// cache change both threads shared one cache slot and could read each other's
// intermediate elements.  After the change the cache is indexed by body, so
// the two threads no longer interfere (same-body concurrency is still not
// guaranteed, see the code comment in vsop87.c).
#include "vsop87.h"
#include "marssat.h"

#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <thread>

namespace
{
const double JDE_A = 2451545.0;          // 2000-01-01 12:00 TT
const double JDE_B = 2451545.0 + 1234.5; // ~2003-05-20
int g_iterations = 20000;

bool closeEnough(const double a[3], const double b[3])
{
	const double dx = a[0] - b[0];
	const double dy = a[1] - b[1];
	const double dz = a[2] - b[2];
	return std::sqrt(dx * dx + dy * dy + dz * dz) < 1e-9;
}

void runVsopThread(int body, double jd, const double expected[3], std::atomic<int>& bad)
{
	double xyz[3];
	for (int i = 0; i < g_iterations; ++i)
	{
		GetVsop87Coor(jd, body, xyz);
		if (!closeEnough(xyz, expected))
			++bad;
	}
}

void runMarsSatThread(int body, double jd, const double expected[3], std::atomic<int>& bad)
{
	double xyz[3];
	for (int i = 0; i < g_iterations; ++i)
	{
		GetMarsSatCoor(jd, body, xyz);
		if (!closeEnough(xyz, expected))
			++bad;
	}
}
}

int main()
{
	if (const char* env = std::getenv("STRESS_ITERATIONS"))
	{
		const int value = std::atoi(env);
		if (value > 0)
			g_iterations = value;
	}

	double mercA[3], marsB[3];
	double phobosA[3], deimosB[3];

	GetVsop87Coor(JDE_A, VSOP87_MERCURY, mercA);
	GetVsop87Coor(JDE_B, VSOP87_MARS, marsB);
	GetMarsSatCoor(JDE_A, MARS_SAT_PHOBOS, phobosA);
	GetMarsSatCoor(JDE_B, MARS_SAT_DEIMOS, deimosB);

	std::atomic<int> badVsop(0);
	std::atomic<int> badMarsSat(0);

	std::thread t1(runVsopThread, VSOP87_MERCURY, JDE_A, mercA, std::ref(badVsop));
	std::thread t2(runVsopThread, VSOP87_MARS, JDE_B, marsB, std::ref(badVsop));
	std::thread t3(runMarsSatThread, MARS_SAT_PHOBOS, JDE_A, phobosA, std::ref(badMarsSat));
	std::thread t4(runMarsSatThread, MARS_SAT_DEIMOS, JDE_B, deimosB, std::ref(badMarsSat));

	t1.join();
	t2.join();
	t3.join();
	t4.join();

	std::printf("VSOP87 mismatches: %d / %d\n", badVsop.load(), g_iterations * 2);
	std::printf("MarsSat mismatches: %d / %d\n", badMarsSat.load(), g_iterations * 2);
	return (badVsop.load() == 0 && badMarsSat.load() == 0) ? 0 : 1;
}

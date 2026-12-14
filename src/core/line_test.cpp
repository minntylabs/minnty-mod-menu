#include "core/line_test.h"

Obstacle first_in_way(const Vector3 &from, const Vector3 &to, int kinds, Entity ignored)
{
	constexpr int kUsualOptions = 7, kTestDone = 2;
	const int test = native::START_EXPENSIVE_SYNCHRONOUS_SHAPE_TEST_LOS_PROBE(from.x, from.y, from.z, to.x, to.y, to.z, kinds, ignored, kUsualOptions);
	Obstacle result;
	int hit = 0;
	const int state = native::GET_SHAPE_TEST_RESULT_INCLUDING_MATERIAL(test, &hit, &result.where, &result.facing, &result.material, &result.entity);
	result.found = state == kTestDone && hit;
	return result;
}

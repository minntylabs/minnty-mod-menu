#include "core/camera.h"

#include "core/vectors.h"

Vector3 camera_direction()
{
	constexpr float kRadiansPerDegree = 3.14159265f / 180.0f;
	const Vector3 turned = native::GET_FINAL_RENDERED_CAM_ROT() * kRadiansPerDegree;
	const float level = std::cos(turned.x);
	return make_vector(-std::sin(turned.z) * level, std::cos(turned.z) * level, std::sin(turned.x));
}

#ifndef CLOTH_COMMON_GLSL
#define CLOTH_COMMON_GLSL

bool makeGrabCenter(vec3 rayOrigin, vec3 rayDirection, vec3 planeOrigin, vec3 planeNormal,
                    float depth, out vec3 outCenter)
{
	outCenter = vec3(0.0);

	float denominator = dot(rayDirection, planeNormal);
	if (denominator < 1e-4) {
		return false;
	}

	float t = (depth - dot(rayOrigin - planeOrigin, planeNormal)) / denominator;
	if (t <= 0.0) {
		return false;
	}

	outCenter = rayOrigin + rayDirection * t;
	return true;
}

float makeGrabWeight(float distance, float radius)
{
	if (radius <= 0.0 || distance >= radius) {
		return 0.0;
	}
	float s = 1.0 - (distance * distance) / (radius * radius);
	return s * s;
}

#endif

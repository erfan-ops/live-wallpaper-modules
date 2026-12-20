#include "rendering.hpp"

#include <Windows.h>
#include <gl/GL.h>
#include <cmath>

#include <types.hpp>

void filledCircle(const float centerX, const float centerY, const float radius, const float r, const float g, const float b, const float a, const int nSegments) {
	const float nSegments_f = (float)nSegments;

	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glEnable(GL_LINE_SMOOTH);
	glHint(GL_LINE_SMOOTH_HINT, GL_NICEST);

	glColor4f(r, g, b, a);
	glBegin(GL_TRIANGLE_FAN);
	glVertex2f(centerX, centerY);
	for (int i = 0; i <= nSegments; i++) {
		float theta = TAU_F * (float)i / nSegments_f;
		float x = radius * std::cosf(theta);
		float y = radius * std::sinf(theta);
		glColor4f(r, g, b, 0.0f);
		glVertex2f(x + centerX, y + centerY);
	}
	glEnd();
}

#include "rendering.hpp"

#include <Windows.h>
#include <gl/GL.h>

void renderTesseract(float tesseract2D[32], unsigned int indices[], const int indexCount, float lineWidth, Color tColor) {
	glEnable(GL_LINE_SMOOTH);
	glHint(GL_LINE_SMOOTH_HINT, GL_NICEST);
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glLineWidth(lineWidth); // Adjust line width as needed
	glColor4f(tColor[0], tColor[1], tColor[2], tColor[3]); // Adjust color as needed

	glBegin(GL_LINES);
	for (int i = 0; i < indexCount; i += 2) {
		unsigned int idx1 = indices[i];
		unsigned int idx2 = indices[i + 1];

		glVertex2f(tesseract2D[idx1 * 2], tesseract2D[idx1 * 2 + 1]); // First vertex
		glVertex2f(tesseract2D[idx2 * 2], tesseract2D[idx2 * 2 + 1]); // Second vertex
	}
	glEnd();
}

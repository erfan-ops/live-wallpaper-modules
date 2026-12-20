#pragma once

void rotatePointND(const float* point, int dimensions, const float* angles, float* rotatedPoint);

void rotateTesseractVertices(const float* tesseractVertices, int vertexCount, int dimensions, const float* angles, float* rotatedVertices);

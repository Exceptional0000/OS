#include "contracts.h"
#include "cosine.h"

float cos_derivative(float a, float dx)
{
    return (float)((cosine((double)a + dx) - cosine((double)a - dx)) / (2.0 * dx));
}

float area(float a, float b)
{
    return a * b / 2;
}

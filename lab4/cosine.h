#ifndef COSINE_H
#define COSINE_H
// Приводим аргумент к [-pi/2, pi/2] с учётом знака косинуса.
// Внутри интервала достаточно членов ряда до x^20 включительно.
static double cosine(double x)
{
    const double pi = 3.14159265358979323846;
    int turns = (int)(x / (2 * pi));
    x -= turns * (2 * pi);
    if (x < 0) x = -x;
    if (x > pi) x = 2 * pi - x;
    int sign = 1;
    if (x > pi / 2) {
        sign = -1;
        x = pi - x;
    }
    double sum = 1, term = 1;
    for (int i = 2; i <= 20; i += 2) {
        term *= -x * x / (i * (i - 1));
        sum += term;
    }
    return sign * sum;
}
#endif

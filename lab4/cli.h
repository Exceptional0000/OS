#ifndef CLI_H
#define CLI_H
typedef float (*Function)(float, float);
typedef struct {
    Function derivative;
    Function area;
} Functions;

int run(Functions *api, int (*toggle)(Functions *));
void error_text(const char *text);
#endif

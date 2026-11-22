#include "contracts.h"
#include "cli.h"

int main(void)
{
    Functions api = {cos_derivative, area};
    return run(&api, 0);
}

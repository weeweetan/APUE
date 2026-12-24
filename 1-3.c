//
// Created by 11135 on 2020/11/17.
//
#include "ourhdr.h"

int main(void)
{
    int c;

    while ((c = getc(stdin)) != EOF)
        if (putc(c, stdout) == EOF)
            err_sys("output error");

    if (ferror(stdin))
        err_sys("input error");
    if (fflush(stdout) == EOF)
        err_sys("output error");
    exit(0);
}

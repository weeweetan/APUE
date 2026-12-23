//
// Created by 11135 on 2020/11/21.
//
#include "ourhdr.h"

int main(void)
{
    char buf[MAXLINE];
    while (fgets(buf, MAXLINE, stdin) != NULL)
        if (fputs(buf, stdout) == EOF)
            err_sys("output error");
    if (ferror(stdin))
        err_sys("input error");
    if (fflush(stdout) == EOF)
        err_sys("output error");
    exit(0);
}

#include<stdlib.h>
#include<stdio.h>
#include"core/time.h"
#include"core/file.h"
#include"core/logger.h"
// Main function meant for testing. Main should be client defined.

int main()
{
    mint_time_init();
    mint_logger_init();

    mint_logger_shutdown();
    return 0;
}

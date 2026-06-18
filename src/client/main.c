#include<stdlib.h>
#include<stdio.h>
#include"core/time.h"
#include"core/file.h"
// Main function meant for testing. Main should be client defined.

int main()
{
    mint_time_init();

    printf("Current engine tine: %llu\n", mint_now());
    Mint_Date_Time date = time_to_date(time_now_wall());
    printf("Current real world time\n\tEpoch: %llu\n\tDate: [%d:%d:%d]: %d:%d:%d", time_now(), date.year, date.month, date.day, date.hour, date.minute, date.second);

    char* buffer = malloc(4096*2*2);
    Mint_File_Handle main = file_open("src/client/main.c", READ);
    if (!main.valid)
    {
        printf("\nCouldnt find main prob path issues.\n");
        return -1;
    }
    file_read(main, buffer, 10000);
    printf("Main.c:\n%s\n", buffer);
    return 0;
}

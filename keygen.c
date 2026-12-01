#include <stdio.h>
#include <stdlib.h>
#include <time.h>


int main(int argc, char *argv[]) {
    if (argc < 2 || argc > 2)
    {
        perror("ERROR not enough arguments");
    }
    
    const char charset[] =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZ ";
    const int charset_size = 27;

    srand((unsigned)time(NULL));  
    int STRLENGTH = strtol(argv[1], NULL, 10);
    char str[STRLENGTH+1];  

    for (int i = 0; i < STRLENGTH; i++) {
        str[i] = charset[rand() % charset_size];
    }
    str[STRLENGTH] = '\0';

    printf("%s\n", str);

    return 0;
}
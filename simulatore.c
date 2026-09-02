#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NUM_SIMULAZIONI 1000

int main(void)
{
    int vittorieDivisore = 0;
    int vittorieSommatori = 0;

    char buffer[256];

    for (int i = 0; i < NUM_SIMULAZIONI; i++) {

        FILE *fp = popen("./threads", "r");

        if (fp == NULL) {
            perror("Errore popen");
            return 1;
        }

        int vinto = 0;

        while (fgets(buffer, sizeof(buffer), fp) != NULL) {

            if (strstr(buffer, "WIN=1") != NULL) {
                vinto = 1;
            }
        }

        pclose(fp);

        if (vinto) {
            vittorieDivisore++;
        } else {
            vittorieSommatori++;
        }

        if ((i + 1) % 1000 == 0) {
            printf("Simulazioni: %d/%d\n",
                   i + 1,
                   NUM_SIMULAZIONI);
        }
    }

    printf("\n============================\n");
    printf("RISULTATI\n");
    printf("============================\n");

    printf("Simulazioni       : %d\n", NUM_SIMULAZIONI);
    printf("Vittorie divisore : %d\n", vittorieDivisore);
    printf("Vittorie sommatori: %d\n", vittorieSommatori);

    printf("\nPercentuale divisore : %.4f%%\n",
           (double)vittorieDivisore /
           NUM_SIMULAZIONI * 100.0);

    printf("Percentuale sommatori: %.4f%%\n",
           (double)vittorieSommatori /
           NUM_SIMULAZIONI * 100.0);

    return 0;
}
#include <stdio.h>
#include <string.h>
int main(void) {
    FILE *f = fopen("src/main.c", "r");
    if (!f) { printf("FAIL registry: cannot open src/main.c\n"); return 1; }
    char line[512], names[100][32];
    int entries = 0, count_ok = 0, in_games = 0, unique = 1;
    while (fgets(line, sizeof line, f)) {
        if (strstr(line, "static const Game *games[]")) { in_games = 1; continue; }
        if (in_games && strstr(line, "};")) in_games = 0;
        if (in_games) {
            const char *p = line;
            while ((p = strstr(p, "&GAME_")) != NULL) {
                p += 6;
                int n = 0;
                while ((*p >= 'A' && *p <= 'Z') || (*p >= '0' && *p <= '9') || *p == '_') {
                    if (n < 31) names[entries][n++] = *p;
                    p++;
                }
                names[entries][n] = 0;
                for (int i = 0; i < entries; i++)
                    if (!strcmp(names[i], names[entries])) unique = 0;
                entries++;
            }
        }
        if (strstr(line, "static const int game_count = 100;")) count_ok = 1;
    }
    fclose(f);
    if (entries != 100 || !count_ok || !unique) {
        printf("FAIL registry: %d entries, count_ok=%d unique=%d\n", entries, count_ok, unique);
        return 1;
    }
    printf("PASS registry: 100 unique games registered\n");
    return 0;
}

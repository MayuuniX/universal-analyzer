#ifndef SETTINGS_H
#define SETTINGS_H

typedef struct {
    int theme;      /* 0..4 */
    int language;   /* 0=en, 1=zu, 2=zh, 3=pt */
    int maximized;
    int experimental_ai;
    char last_root[4096];
} Settings;

void settings_defaults(Settings *s);
int  settings_load(Settings *s);
int  settings_save(const Settings *s);

#endif

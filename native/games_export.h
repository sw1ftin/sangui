#ifndef SANGUI_GAMES_EXPORT_H
#define SANGUI_GAMES_EXPORT_H
/* Generated Lua only: never load or reload a compositor configuration. */
enum games_export_state {GAMES_UNMANAGED=-1,GAMES_ABSENT=0,GAMES_DISABLED=1,GAMES_ENABLED=2};
int games_export_status(const char *root);
int games_export_write(const char *root,int expected,int enabled);
#endif

#ifndef SANGUI_UPDATE_HELPER_H
#define SANGUI_UPDATE_HELPER_H
/* Returns a sealed copy of the exact reviewed script, or -1. */
int update_helper_fd(const char *path,const char *expected);
/* Open and verify the installed executable as a regular, user-owned ELF FD. */
int update_executable_fd(const char *path,const char *expected);
int update_executable_verify_fd(int fd,const char *expected);
#endif

#ifndef SANGUI_NIGHT_GAMMA_H
#define SANGUI_NIGHT_GAMMA_H
#include <stdint.h>
#include <wayland-client.h>
struct night_gamma;
struct night_gamma *night_gamma_new(void);
void night_gamma_free(struct night_gamma*);
void night_gamma_bind(struct night_gamma*,struct wl_registry*,uint32_t,uint32_t);
void night_gamma_unbind(struct night_gamma*,uint32_t);
void night_gamma_output_add(struct night_gamma*,struct wl_output*);
void night_gamma_output_remove(struct night_gamma*,struct wl_output*);
int night_gamma_configure(struct night_gamma*,int);
int night_gamma_status(const struct night_gamma*);
uint32_t night_gamma_revision(const struct night_gamma*);
void night_gamma_counts(const struct night_gamma*,int32_t*,uint64_t);
#endif

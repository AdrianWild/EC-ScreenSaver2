/* Phosphor Saver - shared renderer. Needs a current OpenGL 2.1 (compatibility)
   context with framebuffer objects. One ph_t per GL context. */
#ifndef PHOSPHOR_H
#define PHOSPHOR_H
#ifdef __cplusplus
extern "C" {
#endif
typedef struct ph ph_t;

/* Windows only: resolve GL 2.x entry points once a context is current. Returns 0 on failure. */
int ph_gl_load(void);

/* seed: any number (same seed = same run). ordered: 1 plays the fixed authored order.
   fill: 1 crops to fill the screen instead of letterboxing the 2.40:1 picture. */
ph_t *ph_create(unsigned seed, int ordered, int fill);
void ph_resize(ph_t *p, int width_px, int height_px);
/* T = seconds since start. Draws into the currently bound framebuffer. Returns 1 if a new
   frame was drawn (swap buffers), 0 if the picture has not changed since the last call. */
int ph_draw(ph_t *p, double T, int force);
const char *ph_error(const ph_t *p);   /* "" when all shaders compiled */
void ph_destroy(ph_t *p);
#ifdef __cplusplus
}
#endif
#endif

/* GPU-side graphics symbols for the effect/image harnesses: there is no graphics device in a fuzz
 * container, so every resource creation fails the way it does when no device exists. */
#include <stddef.h>
#include "graphics/graphics.h"

const char *gs_preprocessor_name(void)
{
	return "_OPENGL";
}
gs_shader_t *gs_vertexshader_create(const char *shader, const char *file, char **error_string)
{
	(void)shader; (void)file;
	if (error_string)
		*error_string = NULL;
	return NULL;
}
gs_shader_t *gs_pixelshader_create(const char *shader, const char *file, char **error_string)
{
	(void)shader; (void)file;
	if (error_string)
		*error_string = NULL;
	return NULL;
}
void gs_shader_destroy(gs_shader_t *shader) { (void)shader; }
gs_sparam_t *gs_shader_get_param_by_name(gs_shader_t *shader, const char *name)
{
	(void)shader; (void)name;
	return NULL;
}
uint8_t *gs_create_texture_file_data3(const char *file, enum gs_image_alpha_mode alpha_mode,
				      enum gs_color_format *format, uint32_t *cx, uint32_t *cy,
				      enum gs_color_space *space)
{
	(void)file; (void)alpha_mode; (void)format; (void)cx; (void)cy; (void)space;
	return NULL;
}
void gs_texture_destroy(gs_texture_t *tex) { (void)tex; }
gs_texture_t *gs_texture_create(uint32_t width, uint32_t height, enum gs_color_format color_format,
				uint32_t levels, const uint8_t **data, uint32_t flags)
{
	(void)width; (void)height; (void)color_format; (void)levels; (void)data; (void)flags;
	return NULL;
}
void gs_texture_set_image(gs_texture_t *tex, const uint8_t *data, uint32_t linesize, bool invert)
{
	(void)tex; (void)data; (void)linesize; (void)invert;
}
/* effect.c lookup used by ep_compile_pass_shaderparams, which runs only after a shader was created
 * (never, here). */
gs_eparam_t *gs_effect_get_param_by_name(const gs_effect_t *effect, const char *name)
{
	(void)effect; (void)name;
	return NULL;
}

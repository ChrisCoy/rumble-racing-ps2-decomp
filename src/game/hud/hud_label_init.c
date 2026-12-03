#include "ps2types.h"
#include "game/hud.h"

extern char *strcpy(char *dest, const char *src);

/* Initializes a HUD visual descriptor as a text label (kind = 0). */
void hud_label_init(HudVisualDesc *desc, const char *text, u32 style)
{
    desc->kind = 0;
    strcpy(desc->u.label.text, text);
    desc->u.label.style = style;
}

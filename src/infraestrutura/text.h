#ifndef TEXTBOX 
#define TEXTBOX

#include <stdio.h>
#include <stdbool.h>
#include <allegro5/allegro.h>
#include <allegro5/allegro_font.h>
#include <allegro5/allegro_primitives.h>

typedef struct {
   float x, y, w, h;
   ALLEGRO_USTR *text;
   int cursor;      /* byte offset into text */
   int scroll;      /* byte offset of first visible character */
   int max_chars;   /* 0 = unlimited */
   bool focused;
   /* cores (textbox_init coloca o padrão escuro; pode trocar depois) */
   ALLEGRO_COLOR bg, fg, borda, borda_foco;
   float espessura_borda;
} TextBox;

void textbox_init(TextBox *tb, float x, float y, float w, float h, int max_chars);
void textbox_draw(const TextBox *tb, const ALLEGRO_FONT *font, bool cursor_visible);
void textbox_destroy(TextBox *tb);
bool point_in(const TextBox *tb, float px, float py);
void textbox_click(TextBox *tb, const ALLEGRO_FONT *font, float mx);
bool textbox_key_char(TextBox *tb, const ALLEGRO_FONT *font, const ALLEGRO_KEYBOARD_EVENT *ev);


#endif // !TEXTBOX 

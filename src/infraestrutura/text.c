#include <stdio.h>
#include <stdbool.h>
#include <allegro5/allegro.h>
#include <allegro5/allegro_font.h>
#include <allegro5/allegro_primitives.h>
#include "text.h"


void textbox_init(TextBox *tb, float x, float y, float w, float h, int max_chars){
   tb->x = x; tb->y = y; tb->w = w; tb->h = h;
   tb->text = al_ustr_new("");
   tb->cursor = 0;
   tb->scroll = 0;
   tb->max_chars = max_chars;
   tb->focused = false;
   tb->bg = al_map_rgba(0, 0, 0, 100);   // cor da caixa em si
   tb->fg = al_map_rgb(235, 235, 235);   // cor do texto dentro da caixa
   tb->borda = al_map_rgb(100, 100, 110);
   tb->borda_foco = al_map_rgb(120, 170, 255);
   tb->espessura_borda = 1;
}

void textbox_destroy(TextBox *tb){
   al_ustr_free(tb->text);
}

/* Pixel width of text between two byte offsets. */
static int span_width(const ALLEGRO_FONT *font, const ALLEGRO_USTR *s, int start, int end)
{
   ALLEGRO_USTR_INFO info;
   const ALLEGRO_USTR *ref = al_ref_ustr(&info, s, start, end);
   return al_get_ustr_width(font, ref);
}

/* Keep the cursor inside the visible area of the box. */
static void textbox_scroll(TextBox *tb, const ALLEGRO_FONT *font)
{
   const int pad = 4;
   const int inner = (int)tb->w - 2 * pad;

   if (tb->cursor < tb->scroll)
      tb->scroll = tb->cursor;

   while (span_width(font, tb->text, tb->scroll, tb->cursor) > inner - 2)
      al_ustr_next(tb->text, &tb->scroll);
}

bool point_in(const TextBox *tb, float px, float py){
   return px >= tb->x && px < tb->x + tb->w && py >= tb->y && py < tb->y + tb->h;
}

/* Place the cursor at the character nearest to mouse x. */
void textbox_click(TextBox *tb, const ALLEGRO_FONT *font, float mx){
   int pos = tb->scroll;
   int best = pos;
   float rel = mx - (tb->x + 4);

   for (;;) {
      int w = span_width(font, tb->text, tb->scroll, pos);
      best = pos;
      int next = pos;
      if (!al_ustr_next(tb->text, &next))
         break;
      int wn = span_width(font, tb->text, tb->scroll, next);
      if (rel < (w + wn) / 2.0f)
         break;
      pos = next;
   }
   tb->cursor = best;
}

/* Returns true when Enter was pressed. */
bool textbox_key_char(TextBox *tb, const ALLEGRO_FONT *font, const ALLEGRO_KEYBOARD_EVENT *ev){
   bool submitted = false;

   switch (ev->keycode) {
      case ALLEGRO_KEY_LEFT:
         al_ustr_prev(tb->text, &tb->cursor);
         break;
      case ALLEGRO_KEY_RIGHT:
         al_ustr_next(tb->text, &tb->cursor);
         break;
      case ALLEGRO_KEY_HOME:
         tb->cursor = 0;
         break;
      case ALLEGRO_KEY_END:
         tb->cursor = al_ustr_size(tb->text);
         break;
      case ALLEGRO_KEY_DELETE:
         al_ustr_remove_chr(tb->text, tb->cursor);
         break;
      case ALLEGRO_KEY_BACKSPACE:
         if (al_ustr_prev(tb->text, &tb->cursor))
            al_ustr_remove_chr(tb->text, tb->cursor);
         break;
      case ALLEGRO_KEY_ENTER:
      case ALLEGRO_KEY_PAD_ENTER:
         submitted = true;
         break;
      default:
         /* Ctrl+letter combos arrive as control codes (< 32), so they are skipped */
         if (ev->unichar >= 32 && ev->unichar != 127 &&
             (tb->max_chars == 0 || (int)al_ustr_length(tb->text) < tb->max_chars)) {
            tb->cursor += al_ustr_insert_chr(tb->text, tb->cursor, ev->unichar);
         }
         break;
   }

   textbox_scroll(tb, font);
   return submitted;
}

void textbox_draw(const TextBox *tb, const ALLEGRO_FONT *font, bool cursor_visible){
   const int pad = 4;
   ALLEGRO_COLOR bg = tb->bg;
   ALLEGRO_COLOR border = tb->focused ? tb->borda_foco : tb->borda;
   ALLEGRO_COLOR fg = tb->fg;
   float e = tb->espessura_borda;

   al_draw_filled_rounded_rectangle(tb->x, tb->y, tb->x + tb->w, tb->y + tb->h,15,15, bg);
   al_draw_rounded_rectangle(tb->x + e / 2, tb->y + e / 2, tb->x + tb->w - e / 2, tb->y + tb->h - e / 2,15,15, border, e);

   /* Clip so long text doesn't spill outside the box. */
   int cx, cy, cw, ch;
   al_get_clipping_rectangle(&cx, &cy, &cw, &ch);
   al_set_clipping_rectangle(tb->x + e, tb->y + e, tb->w - 2 * e, tb->h - 2 * e);

   float ty = tb->y + (tb->h - al_get_font_line_height(font)) / 2;
   ALLEGRO_USTR_INFO info;
   const ALLEGRO_USTR *visible = al_ref_ustr(&info, tb->text, tb->scroll, al_ustr_size(tb->text));
   al_draw_ustr(font, fg, tb->x + pad, ty, 0, visible);

   if (tb->focused && cursor_visible) {
      float x = tb->x + pad + span_width(font, tb->text, tb->scroll, tb->cursor);
      al_draw_line(x + 0.5f, ty, x + 0.5f, ty + al_get_font_line_height(font), fg, 1);
   }

   al_set_clipping_rectangle(cx, cy, cw, ch);
}

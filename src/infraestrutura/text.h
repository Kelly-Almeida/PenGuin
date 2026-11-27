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
} TextBox;

static void textbox_init(TextBox *tb, float x, float y, float w, float h, int max_chars);

static void textbox_destroy(TextBox *tb);

static int span_width(const ALLEGRO_FONT *font, const ALLEGRO_USTR *s, int start, int end);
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

static bool point_in(const TextBox *tb, float px, float py)
{
   return px >= tb->x && px < tb->x + tb->w && py >= tb->y && py < tb->y + tb->h;
}

/* Place the cursor at the character nearest to mouse x. */
static void textbox_click(TextBox *tb, const ALLEGRO_FONT *font, float mx)
{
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
static bool textbox_key_char(TextBox *tb, const ALLEGRO_FONT *font, const ALLEGRO_KEYBOARD_EVENT *ev)
{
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

static void textbox_draw(const TextBox *tb, const ALLEGRO_FONT *font, bool cursor_visible)
{
   const int pad = 4;
   ALLEGRO_COLOR bg = al_map_rgb(30, 30, 40);
   ALLEGRO_COLOR border = tb->focused ? al_map_rgb(120, 170, 255) : al_map_rgb(100, 100, 110);
   ALLEGRO_COLOR fg = al_map_rgb(235, 235, 235);

   al_draw_filled_rectangle(tb->x, tb->y, tb->x + tb->w, tb->y + tb->h, bg);
   al_draw_rectangle(tb->x + 0.5f, tb->y + 0.5f, tb->x + tb->w - 0.5f, tb->y + tb->h - 0.5f, border, 1);

   /* Clip so long text doesn't spill outside the box. */
   int cx, cy, cw, ch;
   al_get_clipping_rectangle(&cx, &cy, &cw, &ch);
   al_set_clipping_rectangle(tb->x + 1, tb->y + 1, tb->w - 2, tb->h - 2);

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

int main(void)
{
   if (!al_init()) { fprintf(stderr, "al_init failed\n"); return 1; }
   al_install_keyboard();
   al_install_mouse();
   al_init_font_addon();
   al_init_primitives_addon();

   ALLEGRO_DISPLAY *display = al_create_display(640, 240);
   if (!display) { fprintf(stderr, "could not create display\n"); return 1; }
   al_set_window_title(display, "Text box");

   ALLEGRO_FONT *font = al_create_builtin_font();
   ALLEGRO_TIMER *blink = al_create_timer(0.5);
   ALLEGRO_EVENT_QUEUE *queue = al_create_event_queue();
   al_register_event_source(queue, al_get_display_event_source(display));
   al_register_event_source(queue, al_get_keyboard_event_source());
   al_register_event_source(queue, al_get_mouse_event_source());
   al_register_event_source(queue, al_get_timer_event_source(blink));
   al_start_timer(blink);

   TextBox box;
   textbox_init(&box, 40, 60, 560, 28, 0);
   box.focused = true;

   ALLEGRO_USTR *last_submitted = al_ustr_new("");
   bool redraw = true;
   bool cursor_visible = true;
   bool running = true;

   while (running) {
      ALLEGRO_EVENT ev;
      al_wait_for_event(queue, &ev);

      switch (ev.type) {
         case ALLEGRO_EVENT_DISPLAY_CLOSE:
            running = false;
            break;

         case ALLEGRO_EVENT_TIMER:
            cursor_visible = !cursor_visible;
            redraw = true;
            break;

         case ALLEGRO_EVENT_MOUSE_BUTTON_DOWN:
            box.focused = point_in(&box, ev.mouse.x, ev.mouse.y);
            if (box.focused)
               textbox_click(&box, font, ev.mouse.x);
            cursor_visible = true;
            redraw = true;
            break;

         case ALLEGRO_EVENT_KEY_CHAR:
            if (ev.keyboard.keycode == ALLEGRO_KEY_ESCAPE) {
               running = false;
               break;
            }
            if (ev.keyboard.keycode == ALLEGRO_KEY_TAB) {
               box.focused = !box.focused;
            }
            else if (box.focused && textbox_key_char(&box, font, &ev.keyboard)) {
               al_ustr_assign(last_submitted, box.text);
               printf("Submitted: %s\n", al_cstr(box.text));
               al_ustr_truncate(box.text, 0);
               box.cursor = box.scroll = 0;
            }
            /* restart blink so the cursor is visible while typing */
            cursor_visible = true;
            al_set_timer_count(blink, 0);
            redraw = true;
            break;
      }

      if (redraw && al_is_event_queue_empty(queue)) {
         redraw = false;
         al_clear_to_color(al_map_rgb(55, 55, 65));
         al_draw_text(font, al_map_rgb(200, 200, 200), 40, 40, 0,
                      "Type something (Enter = submit, Tab = toggle focus, Esc = quit):");
         textbox_draw(&box, font, cursor_visible);
         al_draw_text(font, al_map_rgb(200, 200, 200), 40, 120, 0, "Last submitted:");
         al_draw_ustr(font, al_map_rgb(140, 220, 140), 40, 136, 0, last_submitted);
         al_flip_display();
      }
   }

   al_ustr_free(last_submitted);
   textbox_destroy(&box);
   al_destroy_font(font);
   al_destroy_timer(blink);
   al_destroy_event_queue(queue);
   al_destroy_display(display);
   return 0;
}

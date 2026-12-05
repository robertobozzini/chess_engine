#ifndef BUTTONS_H
#define BUTTONS_H

#include "main.h"
#include <string>
// #include "menu_main.h"
// #include "buttons_specifics.h"

extern int fontsize;
extern Font uiFont;
extern Color textcolor, hover_textcolor, color, hover_color;
extern float brightness_factor;

struct Button {
    Vector2 position;
    Vector2 size;
    std::string text;
    int fontsize;
    Font uiFont;
    bool hovered = false;
    bool state = 0;
    void (*on_click)(void);

    void button_event_handler(void);
    void button_drawer(void);
    void init(Vector2 pos, Vector2 sz, std::string txt, int fontsize, Font uiFont, void (*click_handler)(void) = nullptr);
};


void buttons_init(void);
void buttons_event_handler(void);
void buttons_draw(void);

extern Font board_font;
extern Font text_font;

extern Button take_back_button;
extern Button restart_button;
extern Button lobby_button;
void game_buttons_init(void);
void game_buttons_handler(void);

#endif
#ifndef WINDOW_H
#define WINDOW_H

//window.h處理視窗的各種行為：關閉、移動、聚焦
#include <X11/Xlib.h>
#include "etawm.h"
extern XColor focus_border_color,exact,unfocus_border_color;
void focus_win_func(Window w);
void close_window(Window w);
void full_screen(Window w);
void unfull_screen(Window w);
void toggle_full_screen(Window w);
#endif

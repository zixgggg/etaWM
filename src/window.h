#ifndef WINDOW_H
#define WINDOW_H

//window.h處理視窗的各種行為：關閉、移動、聚焦
#include <X11/Xlib.h>
#include "etawm.h"
extern XColor focus_border_color,exact,unfocus_border_color;
extern int mc_origin_x;//滑鼠原本的xy
extern int mc_origin_y;
extern int win_origin_x;//視窗原本的xy
extern int win_origin_y;
extern int border_width;
extern unsigned int win_origin_width;//視窗原本的寬高，XGetGeometry裡面的width_return,height_return等都是unsigned int
extern unsigned int win_origin_height;
extern unsigned int button_for_move;
extern unsigned int button_for_resize;
void focus_win_func(Window w);
void close_window(Window w);
void full_screen(Window w);
void unfull_screen(Window w);
void toggle_full_screen(Window w);
void move_resize_window(Window w,int moved_x,int moved_y,unsigned int b);
#endif

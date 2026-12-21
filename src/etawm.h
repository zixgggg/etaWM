//各種共用的變數或函式
#ifndef ETAWM_H
#define ETAWM_H

#include <X11/Xlib.h>
#include <stdbool.h>
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define MAX_WIN_AMOUNT 256//xorg預設最多可以跟256的客戶端連線
extern Display * dpy;
extern const int BORDER_WIDTH;
extern const int MIN_WIN_WIDTH;
extern const int MIN_WIN_HEIGHT;
typedef struct
{
	Window window_id;
	bool full_screen_status;
	int origin_x;
	int origin_y;
	unsigned int origin_width;
	unsigned int origin_height;
	int workspace;
}Window_data;
Window_data * find_window_data(Window w);
extern Window_data window_list[MAX_WIN_AMOUNT];
extern Window focused_win;
extern Window root;
#endif

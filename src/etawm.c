#include <X11/Xlib.h>
#include <stdbool.h>
#include "etawm.h"
#define MAX_WIN_AMOUNT 256//xorg預設最多可以跟256的客戶端連線
const int BORDER_WIDTH=3;
const int MIN_WIN_WIDTH=50;//最小視窗寬高常數（最小可設定為1）
const int MIN_WIN_HEIGHT=50;
Display * dpy;
Window_data window_list[MAX_WIN_AMOUNT]={0};
Window focused_win=None;//目前聚焦視窗
Window root=None;
Window_data * find_window_data(Window w){//宣告一個函式，他會回傳該視窗的陣列元素的記憶體位置，那個記憶體位置裝的資料形態是Window_data
	for(int i=0;i<MAX_WIN_AMOUNT;i++){//尋找該視窗
		if(window_list[i].window_id==w){
			return &window_list[i];
		}
	}
	return NULL;//如果沒找到視窗
}

#include "window.h"
#include "atom.h"
#include "etawm.h"
XColor focus_border_color,exact,unfocus_border_color;
int mc_origin_x;//滑鼠原本的xy
int mc_origin_y;
int win_origin_x;//視窗原本的xy
int win_origin_y;
int border_width=3;
unsigned int win_origin_width;//視窗原本的寬高，XGetGeometry裡面的width_return,height_return等都是unsigned int
unsigned int win_origin_height;
unsigned int button_for_move=1;
unsigned int button_for_resize=3;
void focus_win_func(Window w){
	if(w==None||w==DefaultRootWindow(dpy)||w==focused_win){
		return;
	}
	XSetInputFocus(dpy,w,RevertToParent,CurrentTime);
	XRaiseWindow(dpy,w);
	XSetWindowBorder(dpy,w,focus_border_color.pixel);
	XSetWindowBorderWidth(dpy,w,border_width);
	if(focused_win!=None && focused_win!=w){
		XSetWindowBorder(dpy,focused_win,unfocus_border_color.pixel);
	}
	focused_win=w;
	XChangeProperty(dpy,DefaultRootWindow(dpy),net_active_window,XA_WINDOW,32,PropModeReplace,(unsigned char *)&w,1);
}
void close_window(Window w){
	XEvent e={0};
	e.xclient.type=ClientMessage;
	e.xclient.window=w;
	e.xclient.message_type=wm_protocols;
	e.xclient.format=32;
	e.xclient.data.l[0]=wm_delete_window;
	e.xclient.data.l[1]=CurrentTime;
	XSendEvent(dpy,w,False,NoEventMask,&e);
}
void full_screen(Window w){
	Window_data	*data=find_window_data(w);//data是指標
	Window root_return;
	unsigned int border_width_return;
	unsigned int depth_return;
	XGetGeometry(dpy,w,&root_return,//儲存全螢幕前的視窗位子、大小等等
				 &data->origin_x,//data->相當於是(*data).
				 &data->origin_y,
				 &data->origin_width,
				 &data->origin_height,
				 &border_width_return,
				 &depth_return
				 );
	XSetWindowBorderWidth(dpy,w,0);
	XMoveResizeWindow(dpy,w,0,0, DisplayWidth(dpy,DefaultScreen(dpy)), DisplayHeight(dpy,DefaultScreen(dpy)));
	data->full_screen_status=true;
	XChangeProperty(dpy, w, net_wm_state,
	                XA_ATOM, 32, PropModeReplace, (unsigned char *)&net_wm_state_fullscreen, 1);

}
void unfull_screen(Window w){
	Window_data	*data=find_window_data(w);//data是指標
	XMoveResizeWindow(dpy,w,data->origin_x,data->origin_y, data->origin_width,data->origin_height);
	XSetWindowBorderWidth(dpy,w,border_width);
	data->full_screen_status=false;
	XChangeProperty(dpy,
					w,//被改屬性的目標視窗
					net_wm_state,//要改什麼屬性
	                XA_ATOM,//傳入的資料是什麼型別
	                32,//每個元素用幾個bit儲存，大部分是32，字串是8
	                PropModeReplace,//寫入模式，PropModeReplace覆蓋整個屬性、PropModeAppend在最後面加入、PropModePrepend在最前面加入
	                (unsigned char *)NULL,//要寫入的資料指標，(unsigned char *)只是強制轉型讓編譯器不報警告
	                0//資料裡有幾個元素
	                );
	
}
void toggle_full_screen(Window w){
	Window_data	*data=find_window_data(w);//data是指標
	if(data==NULL){
		return;
	}
	if(data->full_screen_status==false){
		full_screen(w);
	}
	else{//如果這個視窗現在是全螢幕
		unfull_screen(w);
	}
}
void move_resize_window(Window w,int moved_x,int moved_y,unsigned int b){
	int move_x=moved_x-mc_origin_x;//滑鼠了xy移動多少
	int move_y=moved_y-mc_origin_y;
	Window_data*data=find_window_data(w);
	if (data == NULL) {//如果視窗不在window_list，像是dock，它不能被移動和調大小
	    return;
	}
	if(b==button_for_move&&data->full_screen_status==false){
		XMoveWindow(dpy,w,win_origin_x+move_x,win_origin_y+move_y);
	}
	else if(b==button_for_resize&&data->full_screen_status==false){
		XResizeWindow(
			dpy,
			w,
			MAX((int)win_origin_width+move_x,MIN_WIN_WIDTH),//視窗原本的位置+滑鼠移動了多少（也就是要移動多少），unsigned int強制轉型成(int) 因為win_origin_width跟win_origin_height是unsigned int，跟int計算會溢位
			MAX((int)win_origin_height+move_y,MIN_WIN_HEIGHT)
		);
	}
}
/*
void move_window(Window w,int moved_x,int moved_y,unsigned int button){
	int move_x=moved_x-mc_origin_x;//滑鼠了xy移動多少
	int move_y=moved_y-mc_origin_y;
	Window_data*data=find_window_data(w);
	if (data == NULL) {//如果視窗不在window_list，像是dock，它不能被移動和調大小
	    return;
	}
	if(button==button_for_move&&data->full_screen_status==false){
		XMoveWindow(dpy,w,win_origin_x+move_x,win_origin_y+move_y);
	}
}
void resize_window(Window w,int moved_x,int moved_y,unsigned int button){
	int move_x=moved_x-mc_origin_x;//滑鼠了xy移動多少
	int move_y=moved_y-mc_origin_y;
	Window_data*data=find_window_data(w);
	if (data == NULL) {//如果視窗不在window_list，像是dock，它不能被移動和調大小
	    return;
	}
	if(button==button_for_resize&&data->full_screen_status==false){
		XMoveWindow(dpy,w,win_origin_x+move_x,win_origin_y+move_y);
	}
}
*/

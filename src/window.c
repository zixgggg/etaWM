#include "window.h"
#include "atom.h"
XColor focus_border_color,exact,unfocus_border_color;
void focus_win_func(Window w){
	if(w==None||w==DefaultRootWindow(dpy)||w==focused_win){
		return;
	}
	XSetInputFocus(dpy,w,RevertToParent,CurrentTime);
	XRaiseWindow(dpy,w);
	XSetWindowBorder(dpy,w,focus_border_color.pixel);
	XSetWindowBorderWidth(dpy,w,BORDER_WIDTH);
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
	XSetWindowBorderWidth(dpy,w,BORDER_WIDTH);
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

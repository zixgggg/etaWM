#include <stdio.h>
#include <string.h>
#include <X11/Xlib.h>
#include <X11/Xatom.h>
#include <X11/cursorfont.h>
#include <X11/Xutil.h>
#include "atom.h"
#include <stdbool.h>
#include <ini.h>
/*
need to install libx11-dev,libinih-dev
libx11-dev header at /usr/include/X11/Xlib.h
install libx11-doc can see libx11-dev man page
API reference:https://tronche.com/gui/x/xlib/function-index.html
event structures:https://tronche.com/gui/x/xlib/events/structures.html
ICCCM:https://tronche.com/gui/x/icccm/
EWMH:https://specifications.freedesktop.org/wm/latest/index.html
*/

#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define MAX_WIN_AMOUNT 256//xorg預設最多可以跟256的客戶端連線
Display * dpy;
const int BORDER_WIDTH=3;
const char *name_of_WM = "etaWM";
const int MIN_WIN_WIDTH=50;//最小視窗寬高常數（最小可設定為1）
const int MIN_WIN_HEIGHT=50;
const int WORKSPACE_AMOUNT=10;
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
Window_data window_list[MAX_WIN_AMOUNT]={0};
XColor focus_border_color,exact,unfocus_border_color;
Window focused_win=None;//目前聚焦視窗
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
Window_data * find_window_data(Window w){//宣告一個函式，他會回傳該視窗的陣列元素的記憶體位置，那個記憶體位置裝的資料形態是Window_data
	for(int i=0;i<MAX_WIN_AMOUNT;i++){//尋找該視窗
		if(window_list[i].window_id==w){
			return &window_list[i];
		}
	}
	return NULL;//如果沒找到視窗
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
/*
int error(Display *dpy, XErrorEvent *e){//忽略錯誤讓wm繼續執行
	(void)dpy;  // 告訴編譯器「我知道沒用到，這是故意的」
	(void)e;    // e 也沒用到，一起加
	return 0;
};
*/
int current_workspace=1;//預設工作區是1
void switch_workspace(int new){
	if(new==current_workspace){//如果要切換的工作區和當前工作區一樣就什麼都不做
		return;
	}
	Window_data*data=find_window_data(focused_win);
	focused_win=DefaultRootWindow(dpy);
	/*
	workspace沒有做"如果當前工作區沒有視窗的就不聚焦的上一個視窗"的功能，比如當前工作區1把最後一個視窗放到2，
	照我目前的程式他只是隱藏該視窗，所以我按下關掉視窗的快捷鍵應該會把他關掉，因為我沒有處理視窗被隱藏時焦點移除，但我試過後沒有被關掉，
	我問AI原因是因為被隱藏的視窗不能擁有輸入焦點，所以會回到XSetInputFocus的第三個參數revert_to，我傳入RevertToParent，所以在當前工作區沒視窗時最上面的父級就是根視窗，
	這裡要把我手動管理的focused_win設成根視窗，不然它還裝著已隱藏的視窗ID。
	*/

	for(int i=0;i<MAX_WIN_AMOUNT;i++){
		if(window_list[i].window_id==0){//如果陣列跑到最後，因為沒有視窗就是0
			break;
		}
		else if(window_list[i].workspace==new){//如果視窗在這個工作區就顯示
			XMapWindow(dpy,window_list[i].window_id);
			if(data != NULL&&data->workspace==new){//如果目前聚集的視窗在這個工作區就不聚集到其他視窗
				continue;
			}
			else{//如果目前聚集的視窗不在這個工作區就聚集到其他在這個工作區的視窗
				focus_win_func(window_list[i].window_id);
			}
		}
		else{
			XUnmapWindow(dpy,window_list[i].window_id);//如果視窗不在這個工作區就隱藏
		}
	}
	current_workspace=new;//把當前工作區更新成切換的工作區
	XChangeProperty(//更新ewmh當前桌面
		dpy, DefaultRootWindow(dpy), net_current_desktop,XA_CARDINAL, 32, PropModeReplace, (unsigned char *)&current_workspace, 1
	);
}
void switch_window_workspace(Window w,int new){
	Window_data*data=find_window_data(w);
	if(data==NULL){//避免空指針
		return;
	}
	if(data->workspace!=new){//如果視窗不在要切換的的工作區
		data->workspace=new;
		XUnmapWindow(dpy,data->window_id);
		focused_win=DefaultRootWindow(dpy);
		for(int i=0;i<MAX_WIN_AMOUNT;i++){
			if(window_list[i].workspace==current_workspace){//聚集還在當前工作區的視窗
				focus_win_func(window_list[i].window_id);
				break;
			}
		}
	}
}
int main(){
	dpy=XOpenDisplay(NULL);
	//XSetErrorHandler(error);
	Window root=DefaultRootWindow(dpy);
	init_atoms(dpy);
	Window check = XCreateSimpleWindow(dpy,root, 0, 0, 1, 1, 0, 0, 0);
//	XUnmapWindow(dpy,check);
	XChangeProperty(dpy, root, net_supporting_wm_check,
	                XA_WINDOW, 32, PropModeReplace, (unsigned char *)&check, 1);
	XChangeProperty(dpy, check, net_supporting_wm_check,
	                XA_WINDOW, 32, PropModeReplace, (unsigned char *)&check, 1);
	XChangeProperty(dpy, check, net_wm_name,
	                utf8_string, 8, PropModeReplace, (unsigned char *)name_of_WM, strlen(name_of_WM));
	XChangeProperty(dpy, root, net_number_of_desktops,
	                XA_CARDINAL, 32, PropModeReplace, (unsigned char *)&WORKSPACE_AMOUNT, 1);
	XChangeProperty(dpy, root, net_current_desktop,
	                XA_CARDINAL, 32, PropModeReplace, (unsigned char *)&current_workspace, 1);
	Cursor cursor=XCreateFontCursor(dpy,XC_left_ptr);
	XDefineCursor(dpy,DefaultRootWindow(dpy),cursor);
	KeyCode q_code=XKeysymToKeycode(dpy, XStringToKeysym("q"));
	KeyCode f_code=XKeysymToKeycode(dpy, XStringToKeysym("f"));
	KeyCode code_1=XKeysymToKeycode(dpy, XStringToKeysym("1"));
	KeyCode code_2=XKeysymToKeycode(dpy, XStringToKeysym("2"));
	KeyCode code_3=XKeysymToKeycode(dpy, XStringToKeysym("3"));
	KeyCode code_4=XKeysymToKeycode(dpy, XStringToKeysym("4"));
	KeyCode code_5=XKeysymToKeycode(dpy, XStringToKeysym("5"));
	KeyCode code_6=XKeysymToKeycode(dpy, XStringToKeysym("6"));
	KeyCode code_7=XKeysymToKeycode(dpy, XStringToKeysym("7"));
	KeyCode code_8=XKeysymToKeycode(dpy, XStringToKeysym("8"));
	KeyCode code_9=XKeysymToKeycode(dpy, XStringToKeysym("9"));
	KeyCode code_0=XKeysymToKeycode(dpy, XStringToKeysym("0"));
	int ignore_key[4]={Mod2Mask,LockMask,Mod2Mask|LockMask,0};
	for(int i=0;i<4;i++){
		XGrabKey(dpy,q_code,Mod4Mask|ignore_key[i],DefaultRootWindow(dpy),True,GrabModeAsync,GrabModeAsync);
	    XGrabButton(dpy, 1, Mod4Mask|ignore_key[i], DefaultRootWindow(dpy), True,
	            	ButtonPressMask|ButtonReleaseMask|PointerMotionMask, GrabModeAsync, GrabModeAsync, None, None);
	    XGrabButton(dpy, 3, Mod4Mask|ignore_key[i], DefaultRootWindow(dpy), True,
	            	ButtonPressMask|ButtonReleaseMask|PointerMotionMask, GrabModeAsync, GrabModeAsync, None, None);
		XGrabKey(dpy,f_code,Mod4Mask|ignore_key[i],DefaultRootWindow(dpy),True,GrabModeAsync,GrabModeAsync);
		XGrabKey(dpy,code_1,Mod4Mask|ignore_key[i],DefaultRootWindow(dpy),True,GrabModeAsync,GrabModeAsync);
		XGrabKey(dpy,code_2,Mod4Mask|ignore_key[i],DefaultRootWindow(dpy),True,GrabModeAsync,GrabModeAsync);
		XGrabKey(dpy,code_3,Mod4Mask|ignore_key[i],DefaultRootWindow(dpy),True,GrabModeAsync,GrabModeAsync);
		XGrabKey(dpy,code_4,Mod4Mask|ignore_key[i],DefaultRootWindow(dpy),True,GrabModeAsync,GrabModeAsync);
		XGrabKey(dpy,code_5,Mod4Mask|ignore_key[i],DefaultRootWindow(dpy),True,GrabModeAsync,GrabModeAsync);
		XGrabKey(dpy,code_6,Mod4Mask|ignore_key[i],DefaultRootWindow(dpy),True,GrabModeAsync,GrabModeAsync);
		XGrabKey(dpy,code_7,Mod4Mask|ignore_key[i],DefaultRootWindow(dpy),True,GrabModeAsync,GrabModeAsync);
		XGrabKey(dpy,code_8,Mod4Mask|ignore_key[i],DefaultRootWindow(dpy),True,GrabModeAsync,GrabModeAsync);
		XGrabKey(dpy,code_9,Mod4Mask|ignore_key[i],DefaultRootWindow(dpy),True,GrabModeAsync,GrabModeAsync);
		XGrabKey(dpy,code_0,Mod4Mask|ignore_key[i],DefaultRootWindow(dpy),True,GrabModeAsync,GrabModeAsync);
		XGrabKey(dpy,code_1,Mod4Mask|ShiftMask|ignore_key[i],DefaultRootWindow(dpy),True,GrabModeAsync,GrabModeAsync);
		XGrabKey(dpy,code_2,Mod4Mask|ShiftMask|ignore_key[i],DefaultRootWindow(dpy),True,GrabModeAsync,GrabModeAsync);
		XGrabKey(dpy,code_3,Mod4Mask|ShiftMask|ignore_key[i],DefaultRootWindow(dpy),True,GrabModeAsync,GrabModeAsync);
		XGrabKey(dpy,code_4,Mod4Mask|ShiftMask|ignore_key[i],DefaultRootWindow(dpy),True,GrabModeAsync,GrabModeAsync);
		XGrabKey(dpy,code_5,Mod4Mask|ShiftMask|ignore_key[i],DefaultRootWindow(dpy),True,GrabModeAsync,GrabModeAsync);
		XGrabKey(dpy,code_6,Mod4Mask|ShiftMask|ignore_key[i],DefaultRootWindow(dpy),True,GrabModeAsync,GrabModeAsync);
		XGrabKey(dpy,code_7,Mod4Mask|ShiftMask|ignore_key[i],DefaultRootWindow(dpy),True,GrabModeAsync,GrabModeAsync);
		XGrabKey(dpy,code_8,Mod4Mask|ShiftMask|ignore_key[i],DefaultRootWindow(dpy),True,GrabModeAsync,GrabModeAsync);
		XGrabKey(dpy,code_9,Mod4Mask|ShiftMask|ignore_key[i],DefaultRootWindow(dpy),True,GrabModeAsync,GrabModeAsync);
		XGrabKey(dpy,code_0,Mod4Mask|ShiftMask|ignore_key[i],DefaultRootWindow(dpy),True,GrabModeAsync,GrabModeAsync);
    }
//	XChangePointerControl(dpy,True,True,5,1,4);
	XSelectInput(dpy,DefaultRootWindow(dpy),SubstructureRedirectMask|SubstructureNotifyMask|EnterWindowMask);//監聽事件
	int mc_origin_x;//滑鼠原本的xy
	int mc_origin_y;
	int win_origin_x;//視窗原本的xy
	int win_origin_y;
	unsigned int win_origin_width;//視窗原本的寬高，XGetGeometry裡面的width_return,height_return等都是unsigned int
	unsigned int win_origin_height;
	unsigned int border,depth;
	XButtonEvent start;
	start.subwindow=None;
	XAllocNamedColor(dpy,DefaultColormap(dpy,DefaultScreen(dpy)),"blue",&focus_border_color,&exact);//color_name at /usr/share/X11/rgb.txt,or you can see https://en.wikipedia.org/wiki/X11_color_names
	XAllocNamedColor(dpy,DefaultColormap(dpy,DefaultScreen(dpy)),"red",&unfocus_border_color,&exact);
	XEvent ev;
	for(;;){
		XNextEvent(dpy,&ev);
		if(ev.type==MapRequest){
			Window w=ev.xmaprequest.window;
			Atom actual_type_return;
			int actual_format_return;
			unsigned long nitems_return;
			unsigned long bytes_after_return;
			unsigned char *prop_return;
			XGetWindowProperty(//前 6 個：輸入參數（告訴 X Server 你要查什麼）
				dpy,
				w,//要查詢哪個視窗
				net_wm_window_type,//要讀取視窗的哪個屬性。
				0,//從第幾個 32-bit 資料開始讀，通常填0（從頭開始讀）
				32,//最多要讀幾個 32-bit長度的資料，讀取幾個 Atom 填 32 就很夠用了
				false,//讀完之後要不要順便把這個屬性從視窗上刪除？一般讀取都填 False
				XA_ATOM,//你期望讀到的資料型別（例如XA_ATOM、XA_WINDOW；如果不知道型別可以填AnyPropertyType）
				//後 5 個：回傳參數（準備好變數，傳 & 讓 Xlib把結果填進來）
				&actual_type_return,//Xlib會告訴你這個屬性實際上是什麼型別（例如XA_ATOM；如果屬性不存在會回傳 None）
				&actual_format_return,//actual_format_return：資料實際的位元寬度（8、16或 32；不存在會回傳 0）
				&nitems_return,//實際讀到了幾個元素（用這個當 for迴圈的上限）
				&bytes_after_return,//如果 long_length設太小沒讀完，這裡會告訴你後面還剩多少 bytes沒讀到（通常用不到，但一定要傳變數進去）
				&prop_return//最重要的結果指標！Xlib會自動配置一塊記憶體把讀到的資料放進去，再把記憶體位址存進你的 unsigned char *prop_return 裡
			);
			if(prop_return!=NULL&&*(Atom*)prop_return==net_wm_window_type_dock){//看該視窗是不是dock，如果是就顯示但不聚焦不加進window_list
				XMapWindow(dpy,w);
			}
			else{//如果不是就顯示且聚焦和加進window_list
				XSelectInput(dpy,w, EnterWindowMask);
				XMapWindow(dpy,w);
				//XSetInputFocus(dpy,ev.xfocus.window,RevertToParent,CurrentTime);
				focus_win_func(w);
				for(int i=0;i<MAX_WIN_AMOUNT;i++){
		            if(window_list[i].window_id==w){//確保視窗不重複
	                    break;
		            }
		            else if(window_list[i].window_id==0){
	                    window_list[i].window_id=w;//把視窗id放進陣列
	                    XChangeProperty(dpy,root,net_client_list,XA_WINDOW,32,PropModeAppend,(unsigned char *)&w,1);//用PropModeAppend模式把視窗ID加到屬性陣列最後面
	                    break;
		            }
	            }
	            Window_data*data=find_window_data(w);
	            data->workspace=current_workspace;
			}
			if(prop_return!=NULL){
				XFree(prop_return);//用完後要XFree(prop_return); 釋放記憶體
			}
		}
		else if(ev.type==ConfigureRequest){
			XWindowChanges wc;
			wc.x            = ev.xconfigurerequest.x;
		    wc.y            = ev.xconfigurerequest.y;
		    wc.width        = ev.xconfigurerequest.width;
		    wc.height       = ev.xconfigurerequest.height;
		    wc.border_width = BORDER_WIDTH;// 強制使用定義的邊框
		    wc.sibling      = ev.xconfigurerequest.above;
		    wc.stack_mode   = ev.xconfigurerequest.detail;
			XConfigureWindow(dpy,
							 ev.xconfigurerequest.window,
							 ev.xconfigurerequest.value_mask,
							 &wc
			);
		}
		else if(ev.type==KeyPress){
			/*
			if(ev.xkey==q_code){
				XInternAtom(dpy,"WM_DELETE_WINDOW",False);
				
			}
			*/
			if(ev.xkey.keycode==q_code){
				//XKillClient(dpy,ev.xkey.subwindow);
				Window focus = None;
				int revert;
				XGetInputFocus(dpy, &focus, &revert);
				if (focus != None && focus != DefaultRootWindow(dpy)) {
					//XKillClient(dpy, focus);
					close_window(focus);
				}
			}
			else if(ev.xkey.keycode==f_code){
				if(focused_win==None){
					continue;
				}
				else{
					toggle_full_screen(focused_win);
				}
			}
			else if(ev.xkey.keycode==code_1){
				if(ev.xkey.state & ShiftMask){
					switch_window_workspace(focused_win,1);
				}else{
					switch_workspace(1);
				}
			}
			else if(ev.xkey.keycode==code_2){
				if(ev.xkey.state & ShiftMask){
					switch_window_workspace(focused_win,2);
				}else{
					switch_workspace(2);
				}
			}
			else if(ev.xkey.keycode==code_3){
				if(ev.xkey.state & ShiftMask){
					switch_window_workspace(focused_win,3);
				}else{
					switch_workspace(3);
				}
			}
			else if(ev.xkey.keycode==code_4){
				if(ev.xkey.state & ShiftMask){
					switch_window_workspace(focused_win,4);
				}else{
					switch_workspace(4);
				}
			}
			else if(ev.xkey.keycode==code_5){
				if(ev.xkey.state & ShiftMask){
					switch_window_workspace(focused_win,5);
				}else{
					switch_workspace(5);
				}
			}
			else if(ev.xkey.keycode==code_6){
				if(ev.xkey.state & ShiftMask){
					switch_window_workspace(focused_win,6);
				}else{
					switch_workspace(6);
				}
			}
			else if(ev.xkey.keycode==code_7){
				if(ev.xkey.state & ShiftMask){
					switch_window_workspace(focused_win,7);
				}else{
					switch_workspace(7);
				}
			}
			else if(ev.xkey.keycode==code_8){
				if(ev.xkey.state & ShiftMask){
					switch_window_workspace(focused_win,8);
				}else{
					switch_workspace(8);
				}
			}
			else if(ev.xkey.keycode==code_9){
				if(ev.xkey.state & ShiftMask){
					switch_window_workspace(focused_win,9);
				}else{
					switch_workspace(9);
				}
			}
			else if(ev.xkey.keycode==code_0){
				if(ev.xkey.state & ShiftMask){
					switch_window_workspace(focused_win,0);
				}else{
					switch_workspace(0);
				}
			}
		}
		else if(ev.type==ButtonPress && ev.xbutton.subwindow!=None){
			start=ev.xbutton;
			XGetGeometry(dpy,ev.xbutton.subwindow,&root,&win_origin_x,&win_origin_y,&win_origin_width,&win_origin_height,&border,&depth);
			mc_origin_x=ev.xbutton.x_root;
			mc_origin_y=ev.xbutton.y_root;
		}
		else if(ev.type==MotionNotify && start.subwindow!=None){
			int moved_x=ev.xmotion.x_root;//滑鼠移動後的xy
			int moved_y=ev.xmotion.y_root;

			int move_x=moved_x-mc_origin_x;//滑鼠了xy移動多少
			int move_y=moved_y-mc_origin_y;
			Window_data*data=find_window_data(start.subwindow);
			if (data == NULL) {//如果視窗不在window_list，像是dock，它不能被移動和調大小
			    continue;
			}
			if(start.button==1&&data->full_screen_status==false){
				XMoveWindow(dpy,start.subwindow,win_origin_x+move_x,win_origin_y+move_y);
			}
			else if(start.button==3&&data->full_screen_status==false){
				XResizeWindow(dpy,start.subwindow,
					MAX((int)win_origin_width+move_x,MIN_WIN_WIDTH),//視窗原本的位置+滑鼠移動了多少（也就是要移動多少），unsigned int強制轉型成(int) 因為win_origin_width跟win_origin_height是unsigned int，跟int計算會溢位
					MAX((int)win_origin_height+move_y,MIN_WIN_HEIGHT)
				);
			}
		}
		else if(ev.type==ButtonRelease && ev.xbutton.subwindow!=None){
			start.subwindow=None;
		}
		
		else if(ev.type==EnterNotify && ev.xcrossing.window!=None){
			Window focus_win=ev.xcrossing.window;
			if(focus_win==DefaultRootWindow(dpy)){
				continue;
			}
			focus_win_func(focus_win);

			
		}
		else if (ev.type == DestroyNotify) {
			Window destroy_win=ev.xdestroywindow.window;
			int destroy_win_index=-1;
;
			for(int i=0;i<MAX_WIN_AMOUNT;i++){
				if(window_list[i].window_id==destroy_win){
					destroy_win_index=i;
					break;
				}
			}
			if(destroy_win_index!=-1){
				for(int i=destroy_win_index;i<MAX_WIN_AMOUNT-1;i++){//把關掉的視窗ID移出陣列，從關掉的視窗ID那格索引開始把後面的元素覆蓋前面的，因為最後一個元素後面沒元素覆蓋它，所以i<MAX_WIN_AMOUNT-1跑到倒數第二個就好。
					window_list[i]=window_list[i+1];
				}
				window_list[MAX_WIN_AMOUNT-1].window_id=0;//覆蓋最後一個元素
				
				int window_amount=0;//記錄在window_list裡面的視窗數量
				Window net_client_list_for_XChangeProperty[MAX_WIN_AMOUNT]={0};//因為window_list現在是Window_data形態，而_NET_CLIENT_LIST只接受Window；所以要另外建立純 Window ID 陣列再傳入XChangeProperty。
				for(int i=0;i<MAX_WIN_AMOUNT;i++){
					if(window_list[i].window_id!=0){
						window_amount=window_amount+1;
						net_client_list_for_XChangeProperty[i]=window_list[i].window_id;
					}
				}
				
				XChangeProperty(dpy,root,net_client_list,XA_WINDOW,32,PropModeReplace,(unsigned char *)net_client_list_for_XChangeProperty,window_amount);//視窗關掉時更新root的_NET_CLIENT_LIST
			}
			if(destroy_win==focused_win){//如果關掉的視窗是當前聚焦的視窗
				focused_win=None;
				if(destroy_win_index-1>=0){//如果下一個要聚焦的視窗有上一個元素
					focus_win_func(window_list[destroy_win_index-1].window_id);
				}
				else{//不是destroy_win_index-1>=0就是0，也就是關掉的視窗是陣列的第一個元素，因為前面有把關掉的視窗ID移出陣列並遞補，所以就聚焦遞補上來第一個索引的元素。
					if(window_list[destroy_win_index].window_id!=0){//如果第一個元素不是0（空的索引）的話，聚焦剛剛遞補的元素，也就是從第二個遞補到第一個的元素
						focus_win_func(window_list[destroy_win_index].window_id);
					}
					else{
						continue;
					}
				}
			}
		}
		else if(ev.type==ClientMessage){
			Atom message_type=ev.xclient.message_type;
			Window w=ev.xclient.window;
			if(message_type==net_close_window){
				close_window(w);
			}
			else if(message_type==net_active_window){
				focus_win_func(w);
			}
			else if(message_type==net_wm_state){
				
				if((Atom)ev.xclient.data.l[1]==net_wm_state_fullscreen||(Atom)ev.xclient.data.l[2]==net_wm_state_fullscreen){//https://specifications.freedesktop.org/wm/latest/ar01s05.html#id-1.6.8
					/*
					ewmh icccm is shit,they are trouble to implementation 
					ICCCM 是 1989 年的產物，規格書寫得又長又模糊，充滿各種歷史包袱。
					EWMH 則是後來為了補洞硬疊上去的規範，兩邊還要互相配合，
					處理Atom、XChangeProperty、ClientMessage的data.l[]等等這些應該是實作WM最麻煩的部分，
					最大的問題是文檔我都看不懂，如果我能看懂或有現成的EWMH/ICCCM庫的話或許沒這麼麻煩，所以這裡實作EWMH、ICCCM幾乎都是靠AI
					*/
					int action=ev.xclient.data.l[0];
					if(action==1){
						full_screen(w);
					}
					else if(action == 0){
	                	unfull_screen(w);
	    			}
	    			else if(action == 2){
	                    toggle_full_screen(w);
	    			}
				}
			}
		}
		XFlush(dpy);
	}
	return 0;
}

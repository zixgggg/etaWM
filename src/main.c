#include <stdio.h>
#include <string.h>
#include <X11/Xlib.h>
#include <X11/Xatom.h>
#include <X11/cursorfont.h>
#include <X11/Xutil.h>
#include "atom.h"
#include "etawm.h"
#include "workspace.h"
#include "window.h"
//#include <stdbool.h>
#include <stdlib.h>
#include <ctype.h>
//#include <ini.h>
/*
need to install libx11-dev,libinih-dev
libx11-dev header at /usr/include/X11/Xlib.h
install libx11-doc can see libx11-dev man page
API reference:https://tronche.com/gui/x/xlib/function-index.html
event structures:https://tronche.com/gui/x/xlib/events/structures.html
clientMessage events:https://tronche.com/gui/x/xlib/events/client-communication/client-message.html
ICCCM:https://tronche.com/gui/x/icccm/
EWMH:https://specifications.freedesktop.org/wm/latest/index.html
*/
/*
int error(Display *dpy, XErrorEvent *e){//忽略錯誤讓wm繼續執行
	(void)dpy;  // 告訴編譯器「我知道沒用到，這是故意的」
	(void)e;    // e 也沒用到，一起加
	return 0;
};
*/
int main(int argc,char*argv[]){
	char *focus_border_color_name="gray32";
	char *unfocus_border_color_name="gray";
	dpy=XOpenDisplay(NULL);
	if(dpy==NULL){
		printf("can not connent to X server,do it start?\n");
		return 1;
	}
	root=DefaultRootWindow(dpy);
	init_intern_atoms(dpy);
	//ai make this part start
    Atom actual_type;
    int actual_format;
    unsigned long nitems, bytes_after;
    unsigned char *prop_return = NULL;
    //ai make this part end
	for(int i=1;i<argc;i++){//argv[0]是程式本身的名稱
		if(strcmp(argv[i],"--current-workspace")==0||strcmp(argv[i],"--cws")==0){
			//ai make this print current_workspace part start
	        XGetWindowProperty(dpy, root,net_current_desktop, 0, 1, False,XA_CARDINAL,&actual_type, &actual_format, &nitems,&bytes_after, &prop_return);
	        if (prop_return != NULL && nitems > 0) {
	            printf("%lu\n", *(unsigned long *)prop_return);
	            XFree(prop_return);
	        }
	        //ai make this print current_workspace part end
	        else{
	        	printf("%s","is etawm not start?\n");
	        }
	        XCloseDisplay(dpy);
	        return 0;
		}
		else if(i+1<argc&&strcmp(argv[i],"--focus-border-color")==0){//i+1<argc檢查參數後是否有值
			focus_border_color_name=argv[i+1];
		}
		else if(i+1<argc&&strcmp(argv[i],"--unfocus-border-color")==0){//i+1<argc檢查參數後是否有值
			unfocus_border_color_name=argv[i+1];
		}
		else if(i+1<argc&&strcmp(argv[i],"--border-width")==0){//i+1<argc檢查參數後是否有值
			border_width=atoi(argv[i+1]);
		}
		else if(strcmp(argv[i],"--std-c-version")==0 || strcmp(argv[i],"--c-std")==0){//看gcc用哪個c標準編譯
			//ai make __STDC_VERSION__ start
			#ifdef __STDC_VERSION__
			    printf("__STDC_VERSION__ = %ld\n", __STDC_VERSION__);
			#else
			    printf("C89/C90 (no __STDC_VERSION__)\n");
			#endif
			//ai make __STDC_VERSION__ end
			return 0;
		}
		else if(strcmp(argv[i],"--current-window")==0||strcmp(argv[i],"--cwin")==0){
	        XGetWindowProperty(dpy, root, net_active_window, 0, 1, False,XA_WINDOW,&actual_type, &actual_format, &nitems,&bytes_after, &prop_return);
	        if (prop_return != NULL && nitems > 0) {
	        	char*cwin_name;
	        	Window cwin = *(Window *)prop_return;//ai write this line pointer
	        	XFetchName(dpy, cwin, &cwin_name);
	            printf("%s\n", cwin_name);
	            XFree(prop_return);
	        }
	        else{
	        	printf("%s","is etawm not start?\n");
	        }
	        XCloseDisplay(dpy);
	        return 0;
		}
		else if(strcmp(argv[i],"--kill-window")==0||strcmp(argv[i],"-k")==0){
	        XGetWindowProperty(dpy, root, net_active_window, 0, 1, False,XA_WINDOW,&actual_type, &actual_format, &nitems,&bytes_after, &prop_return);
        	Window cwin = *(Window *)prop_return;
	        if (prop_return != NULL && nitems > 0) {
	        	if(cwin!=None){
					close_window(cwin);
	        	}
			}
			else{
	        	printf("%s","is etawm not start?\n");
	        }
	        XCloseDisplay(dpy);
	        return 0;
		}
		else if(i+1<argc&&strcmp(argv[i],"--bind-move-button")==0){//button should be 1(left) or 3(right)
			button_for_move=atoi(argv[i+1]);//其實可以寫(unsigned int)*argv[i+1]-'0'，用*把argv[i+1]的記憶體位置解參考，然後轉成unsigned int變成字元的ASCII，再減0的ASCII就是數字了
		}
		else if(i+1<argc&&strcmp(argv[i],"--bind-resize-button")==0){//button should be 1(left) or 3(right)
			button_for_resize=atoi(argv[i+1]);
		}
		else if(strcmp(argv[i],"--toggle-full-screen")==0||strcmp(argv[i],"-f")==0){
			XGetWindowProperty(dpy, root, net_active_window, 0, 1, False,XA_WINDOW,&actual_type, &actual_format, &nitems,&bytes_after, &prop_return);
			if (prop_return != NULL && nitems > 0) {
        		Window cwin = *(Window *)prop_return;
        		XFree(prop_return);
				//clientMessage events:https://tronche.com/gui/x/xlib/events/client-communication/client-message.html
				XEvent e={0};
				e.xclient.type=ClientMessage;
				//ai跟我說serial,send_event,display不用填
				e.xclient.window=cwin;
				e.xclient.message_type=net_wm_state;
				e.xclient.format=32;//8,16,32分別代表data用哪個陣列，b[],s[],l[]
				e.xclient.data.l[0]=2;//net_wm_state data要填的值：https://specifications.freedesktop.org/wm/latest/ar01s05.html#id-1.6.8
				e.xclient.data.l[1]=net_wm_state_fullscreen;
				/*
				message_type = _NET_WM_STATE
				format = 32
				data.l[0] = the action, as listed below如下所示的操作
				data.l[1] = first property to alter要修改的第一個屬性
				data.l[2] = second property to alter要修改的第二個屬性
				data.l[3] = source indication來源指示
				*/
    			XSendEvent(dpy, root, False, SubstructureRedirectMask | SubstructureNotifyMask, &e);
    			XFlush(dpy);
    			XCloseDisplay(dpy);
	        }
			else{
	        	printf("%s","is etawm not start?\n");
			}
			return 0;
		}
		else if(i+1<argc&&strcmp(argv[i],"--switch-workspace")==0){
			if(strlen(argv[i+1])==1&&*argv[i+1]>='0'&&*argv[i+1]<='9'){
			/*
			判斷參數是不是0~9，strlen(argv[i+1])==1判斷是否個位數，
			因為如果使用者輸入 "10"、"99" 甚至 "1abc"：它們的第 1 個字元都是 '1' 或 '9'，
			符合 >= '0' && <= '9'。結果就會通過檢查，然後 atoi("10") 算出 10（超出 0~9 範圍）。
			*/
				//clientMessage events:https://tronche.com/gui/x/xlib/events/client-communication/client-message.html
				XEvent e={0};
				e.xclient.type=ClientMessage;
				//ai跟我說serial,send_event,display不用填
				e.xclient.window=root;
				e.xclient.message_type=net_current_desktop;
				e.xclient.format=32;//8,16,32分別代表data用哪個陣列，b[],s[],l[]
				e.xclient.data.l[0]=atoi(argv[i+1]);//net_current_desktop data要填的值：https://specifications.freedesktop.org/wm/latest/ar01s03.html#id-1.4.8
				e.xclient.data.l[1]=CurrentTime;
				/*
				_NET_CURRENT_DESKTOP
				  message_type = _NET_CURRENT_DESKTOP 
				  format = 32
				  data.l[0] = new_index
				  data.l[1] = timestamp
				  other data.l[] elements = 0
				*/
    			XSendEvent(dpy, root, False, SubstructureRedirectMask | SubstructureNotifyMask, &e);
    			XFlush(dpy);
    			XCloseDisplay(dpy);
			}
			else{
				printf("workspace only 0~9\n");
			}
	        return 0;
		}
		else if(i+1<argc&&strcmp(argv[i],"--switch-window-workspace")==0){
			if(strlen(argv[i+1])==1&&*argv[i+1]>='0'&&*argv[i+1]<='9'){
				XGetWindowProperty(dpy, root, net_active_window, 0, 1, False,XA_WINDOW,&actual_type, &actual_format, &nitems,&bytes_after, &prop_return);
				if (prop_return != NULL && nitems > 0) {
	        		Window cwin = *(Window *)prop_return;
	        		XFree(prop_return);
	        		if(cwin!=None){
						//clientMessage events:https://tronche.com/gui/x/xlib/events/client-communication/client-message.html
						XEvent e={0};
						e.xclient.type=ClientMessage;
						//ai跟我說serial,send_event,display不用填，X server會填
						e.xclient.window=cwin;
						e.xclient.message_type=net_wm_desktop;
						e.xclient.format=32;//8,16,32分別代表data用哪個陣列，b[],s[],l[]
						e.xclient.data.l[0]=atoi(argv[i+1]);//net_current_desktop data要填的值：https://specifications.freedesktop.org/wm/latest/ar01s03.html#id-1.4.8
						/*
						_NET_WM_DESKTOP
						  window  = the respective client window
						  message_type = _NET_WM_DESKTOP
						  format = 32
						  data.l[0] = new_desktop
						  data.l[1] = source indication
						  other data.l[] elements = 0
						*/
		    			XSendEvent(dpy, root, False, SubstructureRedirectMask | SubstructureNotifyMask, &e);
		    			XFlush(dpy);
		    			XCloseDisplay(dpy);
	        		}
	    		}
			}
			else{
				printf("workspace only 0~9\n");
			}
	        return 0;
		}
	}
	//XSetErrorHandler(error);
	//init_atoms(dpy);
	init_change_property(dpy);
	Cursor cursor=XCreateFontCursor(dpy,XC_left_ptr);
	XDefineCursor(dpy,DefaultRootWindow(dpy),cursor);
	/*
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
    */
	int ignore_key[4]={Mod2Mask,LockMask,Mod2Mask|LockMask,0};
	for(int i=0;i<4;i++){
		//XGrabKey(dpy,q_code,Mod4Mask|ignore_key[i],DefaultRootWindow(dpy),True,GrabModeAsync,GrabModeAsync);
	    XGrabButton(dpy, 1, Mod4Mask|ignore_key[i], DefaultRootWindow(dpy), True,
	            	ButtonPressMask|ButtonReleaseMask|PointerMotionMask, GrabModeAsync, GrabModeAsync, None, None);
	    XGrabButton(dpy, 3, Mod4Mask|ignore_key[i], DefaultRootWindow(dpy), True,
	            	ButtonPressMask|ButtonReleaseMask|PointerMotionMask, GrabModeAsync, GrabModeAsync, None, None);
		/*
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
		*/
    }
//	XChangePointerControl(dpy,True,True,5,1,4);
	XSelectInput(dpy,DefaultRootWindow(dpy),SubstructureRedirectMask|SubstructureNotifyMask|EnterWindowMask);//監聽事件

	unsigned int border,depth;
	XButtonEvent start;
	start.subwindow=None;
	XAllocNamedColor(dpy,DefaultColormap(dpy,DefaultScreen(dpy)),focus_border_color_name,&focus_border_color,&exact);//color_name at /usr/share/X11/rgb.txt,or you can see https://en.wikipedia.org/wiki/X11_color_names
	XAllocNamedColor(dpy,DefaultColormap(dpy,DefaultScreen(dpy)),unfocus_border_color_name,&unfocus_border_color,&exact);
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

			/*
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
					switch_window_workspace(focused_win,0);
				}else{
					switch_workspace(0);
				}
			}
			else if(ev.xkey.keycode==code_2){
				if(ev.xkey.state & ShiftMask){
					switch_window_workspace(focused_win,1);
				}else{
					switch_workspace(1);
				}
			}
			else if(ev.xkey.keycode==code_3){
				if(ev.xkey.state & ShiftMask){
					switch_window_workspace(focused_win,2);
				}else{
					switch_workspace(2);
				}
			}
			else if(ev.xkey.keycode==code_4){
				if(ev.xkey.state & ShiftMask){
					switch_window_workspace(focused_win,3);
				}else{
					switch_workspace(3);
				}
			}
			else if(ev.xkey.keycode==code_5){
				if(ev.xkey.state & ShiftMask){
					switch_window_workspace(focused_win,4);
				}else{
					switch_workspace(4);
				}
			}
			else if(ev.xkey.keycode==code_6){
				if(ev.xkey.state & ShiftMask){
					switch_window_workspace(focused_win,5);
				}else{
					switch_workspace(5);
				}
			}
			else if(ev.xkey.keycode==code_7){
				if(ev.xkey.state & ShiftMask){
					switch_window_workspace(focused_win,6);
				}else{
					switch_workspace(6);
				}
			}
			else if(ev.xkey.keycode==code_8){
				if(ev.xkey.state & ShiftMask){
					switch_window_workspace(focused_win,7);
				}else{
					switch_workspace(7);
				}
			}
			else if(ev.xkey.keycode==code_9){
				if(ev.xkey.state & ShiftMask){
					switch_window_workspace(focused_win,8);
				}else{
					switch_workspace(8);
				}
			}
			else if(ev.xkey.keycode==code_0){
				if(ev.xkey.state & ShiftMask){
					switch_window_workspace(focused_win,9);
				}else{
					switch_workspace(9);
				}
			}
		*/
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
		/*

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
			*/
			move_resize_window(start.subwindow,moved_x,moved_y,start.button);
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
			else if(message_type==net_current_desktop){
				switch_workspace(ev.xclient.data.l[0]);
			}
			else if(message_type==net_wm_desktop){
				switch_window_workspace(w,ev.xclient.data.l[0]);
			}
		}
		XFlush(dpy);
	}
	return 0;
}

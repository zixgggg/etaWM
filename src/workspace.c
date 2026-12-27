#include "window.h"
#include "workspace.h"
#include "atom.h"
int current_workspace=0;//預設工作區是0，ewmh規定工作區要從0~_NET_NUMBER_OF_DESKTOPS-1，也就是0~WORKSPACE_AMOUNT-1。https://specifications.freedesktop.org/wm/latest/ar01s03.html#id-1.4.8
const int WORKSPACE_AMOUNT=10;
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
	if(data->workspace!=new){//如果視窗不在要切換的工作區
		data->workspace=new;
		XUnmapWindow(dpy,data->window_id);
		//focused_win=DefaultRootWindow(dpy);
		Window next_focus=None;
		for(int i=0;i<MAX_WIN_AMOUNT;i++){
			if(window_list[i].workspace==current_workspace){//聚集還在當前工作區的視窗
		//ai start
				next_focus=window_list[i].window_id;
				break;
			}
		}
		if(next_focus!=None){//如果在當前工作區有找到視窗
			focus_win_func(next_focus);
		}
		else{//如果在當前工作區沒有找到視窗就把焦點設成None
			focused_win=None;
			XChangeProperty(
				dpy, root, net_active_window,XA_WINDOW, 32, PropModeReplace,(unsigned char *)&focused_win, 1
			);
		}
		//ai end
	}
}

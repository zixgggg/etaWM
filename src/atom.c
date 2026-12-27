//#include <X11/Xlib.h>
//#include <X11/Xatom.h>
//every atoms declare at /usr/include/X11/Xatom.h
#include "atom.h"
#include "workspace.h"
#include <string.h>
Atom net_active_window;
Atom wm_delete_window;
Atom wm_protocols;
Atom net_client_list;
Atom net_supporting_wm_check;
Atom net_wm_name;
Atom utf8_string;
Atom net_close_window;
Atom net_supported;
Atom net_wm_state;
Atom net_wm_state_fullscreen;
Atom net_wm_window_type;
Atom net_wm_window_type_dock;
Atom net_number_of_desktops;
Atom net_current_desktop;
Atom net_wm_desktop;
const char *name_of_WM = "etaWM";
Window check=None;
void init_intern_atoms(Display * dpy){
	net_active_window		= XInternAtom(dpy, "_NET_ACTIVE_WINDOW",False);//最後一個參數是false代表如果這個原子不存在就創一個
	wm_delete_window		= XInternAtom(dpy, "WM_DELETE_WINDOW", False);//WM_DELETE_WINDOW是ICCCM規定 請程式自己優雅關閉
	wm_protocols			= XInternAtom(dpy, "WM_PROTOCOLS", False);
	net_client_list		 	= XInternAtom(dpy, "_NET_CLIENT_LIST",False);
	net_supporting_wm_check = XInternAtom(dpy, "_NET_SUPPORTING_WM_CHECK", False);
	net_wm_name             = XInternAtom(dpy, "_NET_WM_NAME", False);
	utf8_string             = XInternAtom(dpy, "UTF8_STRING", False);
	net_close_window		= XInternAtom(dpy, "_NET_CLOSE_WINDOW",False);//_NET_CLOSE_WINDOW是EWMH規定 請WM去關某個視窗
	net_supported			= XInternAtom(dpy, "_NET_SUPPORTED",False);
	net_wm_state			= XInternAtom(dpy, "_NET_WM_STATE",False);
	net_wm_state_fullscreen	= XInternAtom(dpy, "_NET_WM_STATE_FULLSCREEN",False);
	net_wm_window_type		= XInternAtom(dpy, "_NET_WM_WINDOW_TYPE",False);
	net_wm_window_type_dock	= XInternAtom(dpy, "_NET_WM_WINDOW_TYPE_DOCK",False);
	net_number_of_desktops	= XInternAtom(dpy, "_NET_NUMBER_OF_DESKTOPS",False);
	net_current_desktop		= XInternAtom(dpy, "_NET_CURRENT_DESKTOP",False);
	net_wm_desktop			= XInternAtom(dpy, "_NET_WM_DESKTOP",False);
}

void init_change_property(Display * dpy){
	Atom net_supported_list[]={
		net_active_window,
		net_client_list,
		net_supporting_wm_check,
		net_wm_name,
		net_close_window,
		net_supported,
		net_wm_state,
		net_wm_state_fullscreen,
		net_number_of_desktops,
		net_current_desktop,
		net_wm_desktop
	};
	Window check = XCreateSimpleWindow(dpy,root, 0, 0, 1, 1, 0, 0, 0);
	int net_supported_list_size=sizeof(net_supported_list)/sizeof(net_supported_list[0]);
	XChangeProperty(
		dpy,DefaultRootWindow(dpy),net_supported,XA_ATOM,32,PropModeReplace,(unsigned char *)net_supported_list,net_supported_list_size
	);
	XChangeProperty(
		dpy, root, net_supporting_wm_check,XA_WINDOW, 32, PropModeReplace, (unsigned char *)&check, 1
	);
	XChangeProperty(
		dpy, check, net_supporting_wm_check,XA_WINDOW, 32, PropModeReplace, (unsigned char *)&check, 1
	);
	XChangeProperty(
		dpy, check, net_wm_name,utf8_string, 8, PropModeReplace, (unsigned char *)name_of_WM, strlen(name_of_WM)
	);
	XChangeProperty(
		dpy, root, net_number_of_desktops,XA_CARDINAL, 32, PropModeReplace, (unsigned char *)&WORKSPACE_AMOUNT, 1
	);
	XChangeProperty(
		dpy, root, net_current_desktop,XA_CARDINAL, 32, PropModeReplace, (unsigned char *)&current_workspace, 1
	);
	XChangeProperty(
		dpy, root, net_wm_desktop,XA_CARDINAL, 32, PropModeReplace, (unsigned char *)&current_workspace, 1
	);
}

#ifndef ATOM_H
#define ATOM_H
#include <X11/Xlib.h>
#include <X11/Xatom.h>
extern const char *name_of_WM;
extern Window check;
void init_intern_atoms(Display * dpy);//函式預設宣告就是extern
void init_change_property(Display * dpy);
extern Atom net_active_window;
extern Atom wm_delete_window;
extern Atom wm_protocols;
extern Atom net_client_list;
extern Atom net_supporting_wm_check;
extern Atom net_wm_name;
extern Atom utf8_string;
extern Atom net_close_window;
extern Atom net_supported;
extern Atom net_wm_state;
extern Atom net_wm_state_fullscreen;
extern Atom net_wm_window_type;
extern Atom net_wm_window_type_dock;
extern Atom net_number_of_desktops;
extern Atom net_current_desktop;
extern Atom net_wm_desktop;
#endif

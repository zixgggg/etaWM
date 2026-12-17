#ifndef WORKSPACE_H
#define WORKSPACE_H

#include "etawm.h"
extern int current_workspace;
extern const int WORKSPACE_AMOUNT;

void switch_workspace(int new);
void switch_window_workspace(Window w,int new);
#endif

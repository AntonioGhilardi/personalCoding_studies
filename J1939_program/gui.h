// Arquivo: gui.h
#ifndef GUI_H
#define GUI_H

#include <gtk/gtk.h>

enum {
    COL_SPN,
    COL_FMI,
    COL_STATUS,
    N_COLUMNS 
};

void activate(GtkApplication *app, gpointer user_data);
int run_gui(GtkApplication *app, int argc, char **argv);

#endif // GUI_H
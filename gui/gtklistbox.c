/* gtklistbox.c */
#include <gtk/gtk.h>
 
void quit(GtkWidget *window, gpointer data)
{
    g_application_quit(G_APPLICATION(data));
}
 
static void on_row_selected(GtkListBox *box, GtkListBoxRow *row, gpointer data)
{
    if (row != NULL) {
        GtkWidget *label = gtk_list_box_row_get_child(row);
        g_print("선택됨: %s\n", gtk_label_get_text(GTK_LABEL(label)));
    }
}
 
static void activate(GtkApplication *app, gpointer data)
{
    GtkWidget *window;
    int i;
 
    window = gtk_application_window_new(app);
    gtk_window_set_title(GTK_WINDOW(window), "리스트박스");
    gtk_window_set_default_size(GTK_WINDOW(window), 300, 200);
    g_signal_connect(window, "destroy", G_CALLBACK(quit), app);
 
    GtkWidget *listbox = gtk_list_box_new();
    gtk_list_box_set_selection_mode(GTK_LIST_BOX(listbox), GTK_SELECTION_SINGLE);
    g_signal_connect(listbox, "row-selected", G_CALLBACK(on_row_selected), NULL);
    for (i = 0; i < 100; i++) {
        char buf[32];
        g_snprintf(buf, sizeof(buf), "아이템 #%d", i);
        gtk_list_box_append(GTK_LIST_BOX(listbox), gtk_label_new(buf));
    }
    GtkWidget *scrolled_win = gtk_scrolled_window_new();
    gtk_widget_set_hexpand(scrolled_win, TRUE);
    gtk_widget_set_vexpand(scrolled_win, TRUE);
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(scrolled_win), listbox);
    gtk_window_set_child(GTK_WINDOW(window), scrolled_win);
    gtk_window_present(GTK_WINDOW(window));
}
 
int main(int argc, char *argv[])
{
    GtkApplication *app = gtk_application_new("com.example.gtklistbox", G_APPLICATION_DEFAULT_FLAGS);
    g_signal_connect(app, "activate", G_CALLBACK(activate), NULL);
    int status = g_application_run(G_APPLICATION(app), argc, argv);
    g_object_unref(app);
    return status;
}

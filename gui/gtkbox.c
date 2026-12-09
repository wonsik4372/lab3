/* gtkbox.c */
#include <gtk/gtk.h>
 
void quit(GtkWidget *window, gpointer data)
{
    g_application_quit(G_APPLICATION(data));
}
 
static void activate(GtkApplication *app, gpointer data)
{
    GtkWidget *window;
    GtkWidget *label1, *label2, *label3;
    GtkWidget *hbox, *vbox;
 
    window = gtk_application_window_new(app);
    gtk_window_set_title(GTK_WINDOW(window), "The Window Title");
    gtk_window_set_default_size(GTK_WINDOW(window), 300, 200);
    /* 윈도우를 닫을 때 "destroy" 시그널이 발생함 */
    g_signal_connect(window, "destroy", G_CALLBACK(quit), app);
 
    label1 = gtk_label_new("라벨 1");
    label2 = gtk_label_new("라벨 2");
    label3 = gtk_label_new("라벨 3");
    hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 5);
    vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
 
    gtk_widget_set_hexpand(label1, TRUE);
    gtk_box_append(GTK_BOX(hbox), label1);      /* hbox = [라벨1 | 라벨2] */
    gtk_widget_set_hexpand(label2, TRUE);
    gtk_box_append(GTK_BOX(hbox), label2);
    gtk_widget_set_vexpand(hbox, TRUE);
    gtk_box_append(GTK_BOX(vbox), hbox);        /* vbox = [hbox / 라벨3] */
    gtk_widget_set_vexpand(label3, TRUE);
    gtk_box_append(GTK_BOX(vbox), label3);
 
    gtk_window_set_child(GTK_WINDOW(window), vbox);
    gtk_window_present(GTK_WINDOW(window));
}
 
int main(int argc, char *argv[])
{
    GtkApplication *app = gtk_application_new("com.example.gtkbox", G_APPLICATION_DEFAULT_FLAGS);
    g_signal_connect(app, "activate", G_CALLBACK(activate), NULL);
    int status = g_application_run(G_APPLICATION(app), argc, argv);
    g_object_unref(app);
    return status;
}

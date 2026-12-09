/* signalcb.c
 * 변경: %s 에 넘기는 data 를 (char *) 로 변환 */
#include <gtk/gtk.h>
#include <stdio.h>
 
static int count = 0;
 
/* callback: clicked 시그널이 발생하면 호출됨 */
void button_clicked(GtkWidget *widget, gpointer data)
{
    printf("%s pressed %d time(s)\n", (char *)data, ++count);
    fflush(stdout);
}
 
static void activate(GtkApplication *app, gpointer data)
{
    GtkWidget *window, *button;
 
    window = gtk_application_window_new(app);
    gtk_window_set_title(GTK_WINDOW(window), "W");
    gtk_window_set_default_size(GTK_WINDOW(window), 200, 200);
    button = gtk_button_new_with_label("Hello World");
    /* 네 번째 인자 "Button" 이 콜백의 data 로 전달됨 */
    g_signal_connect(button, "clicked", G_CALLBACK(button_clicked), "Button");
    gtk_window_set_child(GTK_WINDOW(window), button);
    gtk_window_present(GTK_WINDOW(window));
}
 
int main(int argc, char *argv[])
{
    GtkApplication *app = gtk_application_new("org.gtk.signalcb", G_APPLICATION_DEFAULT_FLAGS);
    g_signal_connect(app, "activate", G_CALLBACK(activate), NULL);
    int status = g_application_run(G_APPLICATION(app), argc, argv);
    g_object_unref(app);
    return status;
}

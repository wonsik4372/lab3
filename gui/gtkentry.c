/* gtkentry.c */
#include <gtk/gtk.h>
#include <stdio.h>
#include <string.h>
 
const char *password = "hidden";
 
void quit(GtkWidget *window, gpointer data)
{
    g_application_quit(G_APPLICATION(data));
}
 
void input_completed(GtkWidget *entry, gpointer data)
{
    const char *text = gtk_editable_get_text(GTK_EDITABLE(entry));
    if (strcmp(text, password) == 0)
        gtk_label_set_text(GTK_LABEL((GtkWidget *)data), "로긴이 허용됩니다!\n");
    else
        gtk_label_set_text(GTK_LABEL((GtkWidget *)data), "입력 오류입니다!\n");
}
 
static void activate(GtkApplication *app, gpointer data)
{
    GtkWidget *window, *user_label, *passwd_label, *user_entry, *passwd_entry;
    GtkWidget *message_label, *user_hbox, *passwd_hbox, *vbox;
 
    window = gtk_application_window_new(app);
    gtk_window_set_title(GTK_WINDOW(window), "사용자 입력창");
    gtk_window_set_default_size(GTK_WINDOW(window), 200, 150);
    g_signal_connect(window, "destroy", G_CALLBACK(quit), app);
 
    user_label = gtk_label_new("사용자:");
    passwd_label = gtk_label_new("패스워드:");
    user_entry = gtk_entry_new();
    passwd_entry = gtk_entry_new();
    gtk_entry_set_visibility(GTK_ENTRY(passwd_entry), FALSE);     /* 입력 문자를 * 로 표시 */
    message_label = gtk_label_new("이름과 패스워드를 입력하세요.");
    g_signal_connect(passwd_entry, "activate", G_CALLBACK(input_completed), message_label);
 
    user_hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 5);
    passwd_hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 5);
    vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
 
    gtk_widget_set_hexpand(user_label, TRUE);
    gtk_box_append(GTK_BOX(user_hbox), user_label);
    gtk_widget_set_hexpand(user_entry, TRUE);
    gtk_box_append(GTK_BOX(user_hbox), user_entry);
    gtk_widget_set_hexpand(passwd_label, TRUE);
    gtk_box_append(GTK_BOX(passwd_hbox), passwd_label);
    gtk_widget_set_hexpand(passwd_entry, TRUE);
    gtk_box_append(GTK_BOX(passwd_hbox), passwd_entry);
    gtk_box_append(GTK_BOX(vbox), user_hbox);
    gtk_box_append(GTK_BOX(vbox), passwd_hbox);
    gtk_box_append(GTK_BOX(vbox), message_label);
 
    gtk_window_set_child(GTK_WINDOW(window), vbox);
    gtk_window_present(GTK_WINDOW(window));
}
 
int main(int argc, char *argv[])
{
    GtkApplication *app = gtk_application_new("com.example.gtkentry", G_APPLICATION_DEFAULT_FLAGS);
    g_signal_connect(app, "activate", G_CALLBACK(activate), NULL);
    int status = g_application_run(G_APPLICATION(app), argc, argv);
    g_object_unref(app);
    return status;
}

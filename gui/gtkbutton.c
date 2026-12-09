/* gtkbutton.c */
#include <gtk/gtk.h>
#include <stdio.h>
 
GtkWidget *checkbutton, *togglebutton, *radiobutton1, *radiobutton2, *switch1, *switch2;
 
void quit(GtkWidget *window, gpointer data)
{
    g_application_quit(G_APPLICATION(data));
}
 
void add_widget_with_label(GtkBox *box, const gchar *caption, GtkWidget *widget)
{
    GtkWidget *label = gtk_label_new(caption);
    GtkWidget *hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 4);
    gtk_box_append(GTK_BOX(hbox), label);
    gtk_widget_set_hexpand(label, TRUE);
    gtk_box_append(GTK_BOX(hbox), widget);
    gtk_widget_set_hexpand(widget, TRUE);
    gtk_box_append(box, hbox);
}
 
void print_active(char *name, GtkWidget *button)
{
    gboolean active;
    if (GTK_IS_SWITCH(button))
        active = gtk_switch_get_active(GTK_SWITCH(button));
    else if (GTK_IS_TOGGLE_BUTTON(button))
        active = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(button));
    else
        active = gtk_check_button_get_active(GTK_CHECK_BUTTON(button));
    printf("%s 는 현재 %s 상태입니다.\n", name, active ? "활성" : "비활성");
}
 
void button_clicked(GtkWidget *button, gpointer data)
{
    print_active("체크버튼", checkbutton);
    print_active("토글버튼", togglebutton);
    print_active("라디오버튼1", radiobutton1);
    print_active("라디오버튼2", radiobutton2);
    print_active("스위치1", switch1);
    print_active("스위치2", switch2);
    printf("\n");
    fflush(stdout);
}
 
static void activate(GtkApplication *app, gpointer data)
{
    GtkWidget *window, *button, *vbox;
 
    window = gtk_application_window_new(app);
    gtk_window_set_title(GTK_WINDOW(window), "버튼즈");
    gtk_window_set_default_size(GTK_WINDOW(window), 200, 200);
    g_signal_connect(window, "destroy", G_CALLBACK(quit), app);
 
    button = gtk_button_new_with_label("OK");
    checkbutton = gtk_check_button_new();
    togglebutton = gtk_toggle_button_new_with_label("토글");
    radiobutton1 = gtk_check_button_new_with_label("A");
    radiobutton2 = gtk_check_button_new_with_label("B");
    /* 같은 그룹 -> 둘 중 하나만 선택 (라디오버튼) */
    gtk_check_button_set_group(GTK_CHECK_BUTTON(radiobutton2), GTK_CHECK_BUTTON(radiobutton1));
    switch1 = gtk_switch_new();
    switch2 = gtk_switch_new();
    /* 두 스위치의 active 속성을 양방향으로 묶음 */
    g_object_bind_property(switch1, "active", switch2, "active", G_BINDING_BIDIRECTIONAL);
 
    vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
    add_widget_with_label(GTK_BOX(vbox), "체크버튼:", checkbutton);
    add_widget_with_label(GTK_BOX(vbox), "토글버튼:", togglebutton);
    add_widget_with_label(GTK_BOX(vbox), "라디오버튼 1:", radiobutton1);
    add_widget_with_label(GTK_BOX(vbox), "라디오버튼 2:", radiobutton2);
    add_widget_with_label(GTK_BOX(vbox), "스위치 1:", switch1);
    add_widget_with_label(GTK_BOX(vbox), "스위치 2:", switch2);
    add_widget_with_label(GTK_BOX(vbox), "버튼:", button);
    g_signal_connect(button, "clicked", G_CALLBACK(button_clicked), NULL);
 
    gtk_window_set_child(GTK_WINDOW(window), vbox);
    gtk_window_present(GTK_WINDOW(window));
}
 
int main(int argc, char *argv[])
{
    GtkApplication *app = gtk_application_new("com.example.gtkbutton", G_APPLICATION_DEFAULT_FLAGS);
    g_signal_connect(app, "activate", G_CALLBACK(activate), NULL);
    int status = g_application_run(G_APPLICATION(app), argc, argv);
    g_object_unref(app);
    return status;
}

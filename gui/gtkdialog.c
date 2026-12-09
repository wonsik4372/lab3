/* gtkdialog.c */
#include <gtk/gtk.h>
 
static GtkWidget *result_label;
 
void quit(GtkWidget *window, gpointer data)
{
    g_application_quit(G_APPLICATION(data));
}
 
/* 대화상자에서 버튼을 누르면 비동기로 호출되는 콜백 */
static void on_alert_response(GObject *src_obj, GAsyncResult *res, gpointer data)
{
    GtkAlertDialog *dialog = GTK_ALERT_DIALOG(src_obj);
    GError *error = NULL;
    int button_index = gtk_alert_dialog_choose_finish(dialog, res, &error);
 
    if (error != NULL) {
        if (g_error_matches(error, GTK_DIALOG_ERROR, GTK_DIALOG_ERROR_DISMISSED))
            gtk_label_set_text(GTK_LABEL(result_label), "선택하지 않았습니다.");
        else
            g_printerr("대화상자 오류: %s\n", error->message);
        g_clear_error(&error);
        return;
    }
    if (button_index == 0)
        gtk_label_set_text(GTK_LABEL(result_label), "네, 안녕히 주무세요.");
    else if (button_index == 1)
        gtk_label_set_text(GTK_LABEL(result_label), "일찍 주무세요.");
}
 
static void show_sleep_alert(GtkWindow *parent)
{
    GtkAlertDialog *dialog = gtk_alert_dialog_new("이제 그만 주무시겠습니까?");
    const char *buttons[] = { "예", "아니오", NULL };
    gtk_alert_dialog_set_buttons(dialog, buttons);
    gtk_alert_dialog_set_default_button(dialog, 0);
    gtk_alert_dialog_set_cancel_button(dialog, -1);     /* ESC -> DISMISSED 오류로 처리 */
    gtk_alert_dialog_choose(dialog, parent, NULL, on_alert_response, NULL);
    g_object_unref(dialog);
}
 
static void on_button_clicked(GtkButton *button, gpointer user_data)
{
    show_sleep_alert(GTK_WINDOW(user_data));
}
 
static void activate(GtkApplication *app, gpointer data)
{
    GtkWidget *window = gtk_application_window_new(app);
    gtk_window_set_title(GTK_WINDOW(window), "대화상자");
    gtk_window_set_default_size(GTK_WINDOW(window), 260, 120);
    g_signal_connect(window, "destroy", G_CALLBACK(quit), app);
 
    GtkWidget *vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 20);
    gtk_widget_set_valign(vbox, GTK_ALIGN_CENTER);
    gtk_widget_set_halign(vbox, GTK_ALIGN_CENTER);
    result_label = gtk_label_new("대기 중...");
    gtk_box_append(GTK_BOX(vbox), result_label);
    GtkWidget *ask_button = gtk_button_new_with_label("다시 물어보기");
    g_signal_connect(ask_button, "clicked", G_CALLBACK(on_button_clicked), window);
    gtk_box_append(GTK_BOX(vbox), ask_button);
 
    gtk_window_set_child(GTK_WINDOW(window), vbox);
    gtk_window_present(GTK_WINDOW(window));
    show_sleep_alert(GTK_WINDOW(window));
}
 
int main(int argc, char *argv[])
{
    GtkApplication *app = gtk_application_new("com.example.gtkdialog", G_APPLICATION_DEFAULT_FLAGS);
    g_signal_connect(app, "activate", G_CALLBACK(activate), NULL);
    int status = g_application_run(G_APPLICATION(app), argc, argv);
    g_object_unref(app);
    return status;
}

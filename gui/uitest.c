/* uitest.c */
#include <gtk/gtk.h>
 
typedef struct _Data Data;
struct _Data {
    GtkWidget *window;
    GtkWidget *button;
    GtkWidget *label;
};
 
void on_button1_clicked(GtkButton *button, gpointer user_data)
{
    gtk_label_set_text(GTK_LABEL(user_data), "버튼이 클릭됨!");
}
 
static void quit_activated(GSimpleAction *action, GVariant *param, gpointer app)
{
    g_application_quit(G_APPLICATION(app));
}
 
static void activate(GtkApplication *app, gpointer user_data)
{
    GtkBuilder *builder;
    GError *error = NULL;
    Data *data;
 
    /* GtkBuilderCScope 생성 및 콜백함수 심볼 등록: UI 의 handler 문자열 -> C 함수 */
    GtkBuilderScope *scope = gtk_builder_cscope_new();
    gtk_builder_cscope_add_callback_symbol(GTK_BUILDER_CSCOPE(scope), "on_button1_clicked",
                                           G_CALLBACK(on_button1_clicked));
    /* 빌더 생성 및 UI 파일 열기 */
    builder = gtk_builder_new();
    gtk_builder_set_scope(builder, scope);
    if (!gtk_builder_add_from_file(builder, "app.ui", &error)) {
        g_print("UI 파일을 읽을 때 오류 발생!\n");
        g_print("메시지: %s\n", error->message);
        g_clear_error(&error);
        g_object_unref(scope);
        g_object_unref(builder);
        return;
    }
    GSimpleAction *qa = g_simple_action_new("quit", NULL);
    g_signal_connect(qa, "activate", G_CALLBACK(quit_activated), app);
    g_action_map_add_action(G_ACTION_MAP(app), G_ACTION(qa));
 
    data = g_new(Data, 1);
    data->window = GTK_WIDGET(gtk_builder_get_object(builder, "window1"));
    data->button = GTK_WIDGET(gtk_builder_get_object(builder, "button1"));
    data->label  = GTK_WIDGET(gtk_builder_get_object(builder, "label1"));
    gtk_window_set_application(GTK_WINDOW(data->window), app);
    gtk_window_present(GTK_WINDOW(data->window));
 
    g_object_unref(qa);
    g_object_unref(scope);
    g_object_unref(builder);
    g_free(data);
}
 
int main(int argc, char *argv[])
{
    GtkApplication *app = gtk_application_new("com.example.uitest", G_APPLICATION_DEFAULT_FLAGS);
    g_signal_connect(app, "activate", G_CALLBACK(activate), NULL);
    int status = g_application_run(G_APPLICATION(app), argc, argv);
    g_object_unref(app);
    return status;
}

/* gtklistview.c */
#include <gtk/gtk.h>
 
void quit(GtkWidget *window, gpointer data)
{
    g_application_quit(G_APPLICATION(data));
}
 
/* setup: 행 위젯(라벨)을 처음 만들 때 */
static void on_factory_setup(GtkSignalListItemFactory *factory, GtkListItem *list_item, gpointer data)
{
    gtk_list_item_set_child(list_item, gtk_label_new(NULL));
}
 
/* bind: 화면에 보이게 된 행에 모델 데이터를 연결할 때 (위젯은 재사용됨) */
static void on_factory_bind(GtkSignalListItemFactory *factory, GtkListItem *list_item, gpointer data)
{
    GtkWidget *label = gtk_list_item_get_child(list_item);
    GtkStringObject *str_object = GTK_STRING_OBJECT(gtk_list_item_get_item(list_item));
    gtk_label_set_text(GTK_LABEL(label), gtk_string_object_get_string(str_object));
}
 
static void on_selection_changed(GtkSelectionModel *model, guint position, guint n_items, gpointer data)
{
    GtkStringObject *selected = GTK_STRING_OBJECT(
        gtk_single_selection_get_selected_item(GTK_SINGLE_SELECTION(model)));
    if (selected != NULL)
        g_print("선택됨: %s\n", gtk_string_object_get_string(selected));
}
 
static void activate(GtkApplication *app, gpointer data)
{
    GtkWidget *window = gtk_application_window_new(app);
    gtk_window_set_title(GTK_WINDOW(window), "리스트뷰");
    gtk_window_set_default_size(GTK_WINDOW(window), 300, 200);
    g_signal_connect(window, "destroy", G_CALLBACK(quit), app);
 
    GtkStringList *model = gtk_string_list_new(NULL);
    for (int i = 0; i < 100; i++) {
        char buf[32];
        g_snprintf(buf, sizeof(buf), "아이템 #%d", i);
        gtk_string_list_append(model, buf);
    }
    GtkSingleSelection *selection_model = gtk_single_selection_new(G_LIST_MODEL(model));
    g_signal_connect(selection_model, "selection-changed", G_CALLBACK(on_selection_changed), NULL);
 
    GtkListItemFactory *factory = gtk_signal_list_item_factory_new();
    g_signal_connect(factory, "setup", G_CALLBACK(on_factory_setup), NULL);
    g_signal_connect(factory, "bind", G_CALLBACK(on_factory_bind), NULL);
    GtkWidget *listview = gtk_list_view_new(GTK_SELECTION_MODEL(selection_model), factory);
 
    GtkWidget *scrolled_win = gtk_scrolled_window_new();
    gtk_widget_set_hexpand(scrolled_win, TRUE);
    gtk_widget_set_vexpand(scrolled_win, TRUE);
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(scrolled_win), listview);
    gtk_window_set_child(GTK_WINDOW(window), scrolled_win);
    gtk_window_present(GTK_WINDOW(window));
}
 
int main(int argc, char *argv[])
{
    GtkApplication *app = gtk_application_new("com.example.gtklistview", G_APPLICATION_DEFAULT_FLAGS);
    g_signal_connect(app, "activate", G_CALLBACK(activate), NULL);
    int status = g_application_run(G_APPLICATION(app), argc, argv);
    g_object_unref(app);
    return status;
}

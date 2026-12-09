/* gtktextview.c */
#include <gtk/gtk.h>
 
typedef struct {
    GtkWidget *entry, *textview;
} Widgets;
 
/* GtkEntry 로부터 GtkTextView 로 텍스트 삽입 */
static void insert_text(GtkButton *button, Widgets *w)
{
    GtkTextBuffer *buffer;
    GtkTextMark *mark;
    GtkTextIter iter;
    const gchar *text;
 
    buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(w->textview));
    text = gtk_editable_get_text(GTK_EDITABLE(w->entry));
    mark = gtk_text_buffer_get_insert(buffer);              /* 커서 위치 마크 */
    gtk_text_buffer_get_iter_at_mark(buffer, &iter, mark);
    /* 버퍼에 텍스트가 있으면 뉴라인 삽입 */
    if (gtk_text_buffer_get_char_count(buffer))
        gtk_text_buffer_insert(buffer, &iter, "\n", 1);
    gtk_text_buffer_insert(buffer, &iter, text, -1);
    mark = gtk_text_buffer_get_insert(buffer);
    gtk_text_view_scroll_mark_onscreen(GTK_TEXT_VIEW(w->textview), mark);
}
 
static void activate(GtkApplication *app, gpointer data)
{
    GtkWidget *window, *scrolled_win, *hbox, *vbox, *insert;
    Widgets *w = g_new(Widgets, 1);
 
    window = gtk_application_window_new(app);
    gtk_window_set_title(GTK_WINDOW(window), "텍스트뷰");
    gtk_widget_set_size_request(window, -1, 200);
 
    w->textview = gtk_text_view_new();
    w->entry = gtk_entry_new();
    insert = gtk_button_new_with_label("Insert Text");
    /* w 는 버튼이 파괴될 때 g_free 로 해제됨 */
    g_signal_connect_data(insert, "clicked", G_CALLBACK(insert_text), (gpointer)w,
                          (GClosureNotify)g_free, 0);
 
    scrolled_win = gtk_scrolled_window_new();
    gtk_widget_set_hexpand(scrolled_win, TRUE);
    gtk_widget_set_vexpand(scrolled_win, TRUE);
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(scrolled_win), w->textview);
 
    hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 5);
    gtk_box_append(GTK_BOX(hbox), w->entry);
    gtk_box_append(GTK_BOX(hbox), insert);
    vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
    gtk_box_append(GTK_BOX(vbox), scrolled_win);
    gtk_box_append(GTK_BOX(vbox), hbox);
 
    gtk_window_set_child(GTK_WINDOW(window), vbox);
    gtk_window_present(GTK_WINDOW(window));
}
 
int main(int argc, char *argv[])
{
    GtkApplication *app = gtk_application_new("com.example.gtktextview", G_APPLICATION_DEFAULT_FLAGS);
    g_signal_connect(app, "activate", G_CALLBACK(activate), NULL);
    int status = g_application_run(G_APPLICATION(app), argc, argv);
    g_object_unref(app);
    return status;
}

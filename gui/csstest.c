/* csstest.c */
#include <gtk/gtk.h>
#include <stdio.h>
 
void destroy(GtkWidget *window, gpointer data)
{
    g_application_quit(G_APPLICATION(data));
}
 
/* startup 시그널에서 한 번 호출: style.css 를 읽어 기본 디스플레이에 등록 */
void load_css(void)
{
    GtkCssProvider *provider = gtk_css_provider_new();
    gtk_css_provider_load_from_path(provider, "style.css");
    gtk_style_context_add_provider_for_display(gdk_display_get_default(),
                                               GTK_STYLE_PROVIDER(provider),
                                               GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
    g_object_unref(provider);
}
 
static void activate(GtkApplication *app, gpointer data)
{
    GtkWidget *window, *vbox, *button, *entry;
 
    window = gtk_application_window_new(app);
    gtk_window_set_title(GTK_WINDOW(window), "Gtk CSS");
    gtk_window_set_default_size(GTK_WINDOW(window), 200, 70);
    vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_widget_set_halign(vbox, GTK_ALIGN_CENTER);
    gtk_widget_set_valign(vbox, GTK_ALIGN_CENTER);
 
    button = gtk_button_new_with_label("CSS Button");
    gtk_widget_add_css_class(button, "button1");            /* CSS 선택자 button.button1 */
    g_signal_connect(button, "clicked", G_CALLBACK(destroy), app);
    entry = gtk_entry_new();
    gtk_widget_add_css_class(entry, "entry1");              /* CSS 선택자 entry.entry1 */
    gtk_entry_set_placeholder_text(GTK_ENTRY(entry), "텍스트를 입력하세요");
 
    gtk_box_append(GTK_BOX(vbox), button);
    gtk_box_append(GTK_BOX(vbox), entry);
    gtk_window_set_child(GTK_WINDOW(window), vbox);
    gtk_window_present(GTK_WINDOW(window));
}
 
int main(int argc, char *argv[])
{
    GtkApplication *app = gtk_application_new("com.example.csstest", G_APPLICATION_DEFAULT_FLAGS);
    g_signal_connect(app, "startup", G_CALLBACK(load_css), NULL);
    g_signal_connect(app, "activate", G_CALLBACK(activate), NULL);
    int status = g_application_run(G_APPLICATION(app), argc, argv);
    g_object_unref(app);
    return status;
}

/* gtkmenu.c */
#include <gtk/gtk.h>
#include <stdio.h>
 
static GtkWidget *status_label;
 
static void on_new_project_activate(GSimpleAction *action, GVariant *parameter, gpointer data)
{
    gtk_label_set_text(GTK_LABEL(status_label), "새로운 프로젝트 생성!");
}
 
static void on_file_open_finish(GObject *src_object, GAsyncResult *res, gpointer data)
{
    GtkFileDialog *dialog = GTK_FILE_DIALOG(src_object);
    GError *error = NULL;
    GFile *file = gtk_file_dialog_open_finish(dialog, res, &error);
 
    if (file != NULL) {
        char *path = g_file_get_path(file);
        char *msg = g_strdup_printf("선택된 파일: %s", path);
        gtk_label_set_text(GTK_LABEL(status_label), msg);
        g_free(msg);
        g_free(path);
        g_object_unref(file);
    } else {
        gtk_label_set_text(GTK_LABEL(status_label), "파일 선택이 취소되었습니다.");
        if (!g_error_matches(error, GTK_DIALOG_ERROR, GTK_DIALOG_ERROR_DISMISSED))
            g_printerr("파일 열기 오류: %s\n", error->message);
        g_clear_error(&error);
    }
}
 
static void on_open_activate(GSimpleAction *action, GVariant *parameter, gpointer data)
{
    GtkFileDialog *dialog = gtk_file_dialog_new();
    gtk_file_dialog_set_title(dialog, "파일 열기");
    gtk_file_dialog_open(dialog, GTK_WINDOW(data), NULL, on_file_open_finish, NULL);
    g_object_unref(dialog);
}
 
static void on_quit_activate(GSimpleAction *action, GVariant *parameter, gpointer data)
{
    g_application_quit(G_APPLICATION(data));
}
 
static void on_copy_activate(GSimpleAction *action, GVariant *parameter, gpointer data)
{
    gtk_label_set_text(GTK_LABEL(status_label), "복사 기능이 실행되었습니다.");
}
 
static void on_pref_activate(GSimpleAction *action, GVariant *parameter, gpointer data)
{
    gtk_label_set_text(GTK_LABEL(status_label), "설정창 열기가 실행되었습니다.");
}
 
static void add_action(GtkWidget *window, const char *name, GCallback cb, gpointer data)
{
    GSimpleAction *a = g_simple_action_new(name, NULL);
    g_signal_connect(a, "activate", cb, data);
    g_action_map_add_action(G_ACTION_MAP(window), G_ACTION(a));   /* "win.<name>" 으로 접근 */
    g_object_unref(a);
}
 
static void activate(GtkApplication *app, gpointer data)
{
    GtkWidget *window = gtk_application_window_new(app);
    gtk_window_set_title(GTK_WINDOW(window), "Gtk 메뉴");
    gtk_window_set_default_size(GTK_WINDOW(window), 300, 200);
 
    /* 액션 등록 (메뉴 항목 클릭 시 실행 동작 정의) */
    add_action(window, "project", G_CALLBACK(on_new_project_activate), NULL);
    add_action(window, "open", G_CALLBACK(on_open_activate), window);
    add_action(window, "quit", G_CALLBACK(on_quit_activate), app);
    add_action(window, "copy", G_CALLBACK(on_copy_activate), NULL);
    add_action(window, "preferences", G_CALLBACK(on_pref_activate), NULL);
    const char *open_accels[] = { "<Control>o", NULL };
    const char *quit_accels[] = { "<Control>q", NULL };
    gtk_application_set_accels_for_action(app, "win.open", open_accels);
    gtk_application_set_accels_for_action(app, "win.quit", quit_accels);
 
    /* 메뉴 모델: 파일(New > 프로젝트, 열기, 종료), 편집(복사) */
    GMenu *menubar_model = g_menu_new();
    GMenu *file_menu = g_menu_new();
    GMenu *new_submenu = g_menu_new();
    g_menu_append(new_submenu, "프로젝트", "win.project");
    g_menu_append_submenu(file_menu, "New", G_MENU_MODEL(new_submenu));
    g_menu_append(file_menu, "열기", "win.open");
    g_menu_append(file_menu, "종료", "win.quit");
    g_menu_append_submenu(menubar_model, "파일", G_MENU_MODEL(file_menu));
    GMenu *edit_menu = g_menu_new();
    g_menu_append(edit_menu, "복사", "win.copy");
    g_menu_append_submenu(menubar_model, "편집", G_MENU_MODEL(edit_menu));
 
    GtkWidget *vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    GtkWidget *menubar = gtk_popover_menu_bar_new_from_model(G_MENU_MODEL(menubar_model));
    gtk_widget_set_hexpand(menubar, TRUE);
    status_label = gtk_label_new("초기화면");
    gtk_widget_set_vexpand(status_label, TRUE);
    gtk_box_append(GTK_BOX(vbox), menubar);
    gtk_box_append(GTK_BOX(vbox), status_label);
 
    /* 우측 설정 메뉴 버튼(GtkMenuButton) + 헤더바 */
    GMenu *settings_menu_model = g_menu_new();
    g_menu_append(settings_menu_model, "환경 설정", "win.preferences");
    GtkWidget *menu_button = gtk_menu_button_new();
    gtk_menu_button_set_icon_name(GTK_MENU_BUTTON(menu_button), "emblem-system-symbolic");
    gtk_menu_button_set_menu_model(GTK_MENU_BUTTON(menu_button), G_MENU_MODEL(settings_menu_model));
    GtkWidget *headerbar = gtk_header_bar_new();
    gtk_header_bar_pack_end(GTK_HEADER_BAR(headerbar), menu_button);
    gtk_window_set_titlebar(GTK_WINDOW(window), headerbar);
 
    gtk_window_set_child(GTK_WINDOW(window), vbox);
    gtk_window_present(GTK_WINDOW(window));
}
 
int main(int argc, char *argv[])
{
    GtkApplication *app = gtk_application_new("com.example.gtkmenu", G_APPLICATION_DEFAULT_FLAGS);
    g_signal_connect(app, "activate", G_CALLBACK(activate), NULL);
    int status = g_application_run(G_APPLICATION(app), argc, argv);
    g_object_unref(app);
    return status;
}

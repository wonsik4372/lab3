/* editor.c */
#include <gtk/gtk.h>
 
typedef enum { AFTER_NONE, AFTER_NEW, AFTER_OPEN, AFTER_QUIT } After;
 
typedef struct {
    GtkApplication *app;
    GtkWidget *window, *view, *status;
    GtkTextBuffer *buffer;
    GFile *file;                    /* 현재 파일 (NULL = 제목 없음) */
    After after_save;               /* 저장 확인 후 이어서 할 동작 */
} Editor;
 
static void do_open_dialog(Editor *ed);
static void do_save_as(Editor *ed, After after);
 
/* ---------- 상태 표시 ---------- */
static void update_title(Editor *ed)
{
    char *name = ed->file ? g_file_get_basename(ed->file) : g_strdup("제목 없음");
    gboolean mod = gtk_text_buffer_get_modified(ed->buffer);
    char *title = g_strdup_printf("%s%s - 편집기", mod ? "*" : "", name);
    gtk_window_set_title(GTK_WINDOW(ed->window), title);
    g_free(title);
    g_free(name);
}
 
static void update_status(Editor *ed)
{
    GtkTextIter it;
    gtk_text_buffer_get_iter_at_mark(ed->buffer, &it, gtk_text_buffer_get_insert(ed->buffer));
    char *path = ed->file ? g_file_get_path(ed->file) : g_strdup("(저장되지 않음)");
    char *msg = g_strdup_printf("줄 %d, 칸 %d   |   %d줄 %d자   |   %s%s",
                                gtk_text_iter_get_line(&it) + 1, gtk_text_iter_get_line_offset(&it) + 1,
                                gtk_text_buffer_get_line_count(ed->buffer),
                                gtk_text_buffer_get_char_count(ed->buffer), path,
                                gtk_text_buffer_get_modified(ed->buffer) ? "  [수정됨]" : "");
    gtk_label_set_text(GTK_LABEL(ed->status), msg);
    g_free(msg);
    g_free(path);
}
 
static void on_modified_changed(GtkTextBuffer *b, Editor *ed) { update_title(ed); update_status(ed); }
static void on_cursor_moved(GObject *o, GParamSpec *p, Editor *ed) { update_status(ed); }
static void on_changed(GtkTextBuffer *b, Editor *ed) { update_status(ed); }
 
static void set_file(Editor *ed, GFile *file)
{
    GFile *old = ed->file;                      /* file == ed->file 일 수 있으므로 */
    ed->file = file ? g_object_ref(file) : NULL; /* 먼저 ref 한 뒤 이전 것을 unref */
    if (old) g_object_unref(old);
    gtk_text_buffer_set_modified(ed->buffer, FALSE);
    update_title(ed);
    update_status(ed);
}
 
static void show_error(Editor *ed, const char *what, GError *error)
{
    GtkAlertDialog *d = gtk_alert_dialog_new("%s", what);
    gtk_alert_dialog_set_detail(d, error->message);
    gtk_alert_dialog_show(d, GTK_WINDOW(ed->window));
    g_object_unref(d);
}
 
/* ---------- 파일 읽기/쓰기 ---------- */
static void load_file(Editor *ed, GFile *file)
{
    char *contents;
    gsize len;
    GError *error = NULL;
 
    if (!g_file_load_contents(file, NULL, &contents, &len, NULL, &error)) {
        show_error(ed, "파일을 열 수 없습니다", error);
        g_error_free(error);
        return;
    }
    if (!g_utf8_validate(contents, len, NULL)) {        /* 텍스트 버퍼는 UTF-8 만 허용 */
        GError *e = g_error_new_literal(G_IO_ERROR, G_IO_ERROR_INVALID_DATA, "UTF-8 텍스트 파일이 아닙니다");
        show_error(ed, "파일을 열 수 없습니다", e);
        g_error_free(e);
        g_free(contents);
        return;
    }
    gtk_text_buffer_begin_irreversible_action(ed->buffer);  /* 열기 자체는 실행 취소 대상 아님 */
    gtk_text_buffer_set_text(ed->buffer, contents, len);
    gtk_text_buffer_end_irreversible_action(ed->buffer);
    GtkTextIter start;
    gtk_text_buffer_get_start_iter(ed->buffer, &start);
    gtk_text_buffer_place_cursor(ed->buffer, &start);
    g_free(contents);
    set_file(ed, file);
}
 
static gboolean save_to(Editor *ed, GFile *file)
{
    GtkTextIter s, e;
    GError *error = NULL;
    gtk_text_buffer_get_bounds(ed->buffer, &s, &e);
    char *text = gtk_text_buffer_get_text(ed->buffer, &s, &e, FALSE);
    gboolean ok = g_file_replace_contents(file, text, strlen(text), NULL, FALSE,
                                          G_FILE_CREATE_NONE, NULL, NULL, &error);
    g_free(text);
    if (!ok) {
        show_error(ed, "파일을 저장할 수 없습니다", error);
        g_error_free(error);
        return FALSE;
    }
    set_file(ed, file);
    return TRUE;
}
 
/* 저장 확인/저장이 끝난 뒤 이어서 할 동작 */
static void continue_after(Editor *ed, After after)
{
    switch (after) {
    case AFTER_NEW:
        gtk_text_buffer_begin_irreversible_action(ed->buffer);
        gtk_text_buffer_set_text(ed->buffer, "", 0);
        gtk_text_buffer_end_irreversible_action(ed->buffer);
        set_file(ed, NULL);
        break;
    case AFTER_OPEN: do_open_dialog(ed); break;
    case AFTER_QUIT: gtk_window_destroy(GTK_WINDOW(ed->window)); break;
    default: break;
    }
}
 
static void do_save(Editor *ed, After after)
{
    if (ed->file == NULL) { do_save_as(ed, after); return; }
    if (save_to(ed, ed->file))
        continue_after(ed, after);
}
 
/* ---------- 비동기 파일 대화상자 ---------- */
static void on_open_finish(GObject *src, GAsyncResult *res, gpointer data)
{
    Editor *ed = data;
    GError *error = NULL;
    GFile *file = gtk_file_dialog_open_finish(GTK_FILE_DIALOG(src), res, &error);
    if (file) {
        load_file(ed, file);
        g_object_unref(file);
    } else {
        g_clear_error(&error);      /* 취소 */
    }
}
 
static void do_open_dialog(Editor *ed)
{
    GtkFileDialog *d = gtk_file_dialog_new();
    gtk_file_dialog_set_title(d, "파일 열기");
    gtk_file_dialog_open(d, GTK_WINDOW(ed->window), NULL, on_open_finish, ed);
    g_object_unref(d);
}
 
static void on_save_finish(GObject *src, GAsyncResult *res, gpointer data)
{
    Editor *ed = data;
    GError *error = NULL;
    GFile *file = gtk_file_dialog_save_finish(GTK_FILE_DIALOG(src), res, &error);
    After after = ed->after_save;
    ed->after_save = AFTER_NONE;
    if (file) {
        if (save_to(ed, file))
            continue_after(ed, after);
        g_object_unref(file);
    } else {
        g_clear_error(&error);
    }
}
 
static void do_save_as(Editor *ed, After after)
{
    GtkFileDialog *d = gtk_file_dialog_new();
    gtk_file_dialog_set_title(d, "다른 이름으로 저장");
    if (ed->file)
        gtk_file_dialog_set_initial_file(d, ed->file);
    else
        gtk_file_dialog_set_initial_name(d, "untitled.txt");
    ed->after_save = after;
    gtk_file_dialog_save(d, GTK_WINDOW(ed->window), NULL, on_save_finish, ed);
    g_object_unref(d);
}
 
/* ---------- 저장하지 않은 변경 확인 (gtkdialog.c 패턴) ---------- */
typedef struct { Editor *ed; After after; } Pending;
 
static void on_confirm_finish(GObject *src, GAsyncResult *res, gpointer data)
{
    Pending *p = data;
    GError *error = NULL;
    int btn = gtk_alert_dialog_choose_finish(GTK_ALERT_DIALOG(src), res, &error);
    if (error) { g_clear_error(&error); btn = 2; }      /* ESC = 취소 */
    if (btn == 0)      do_save(p->ed, p->after);        /* 저장 */
    else if (btn == 1) continue_after(p->ed, p->after); /* 저장 안 함 */
    g_free(p);                                          /* 2 = 취소 */
}
 
static void maybe_save_then(Editor *ed, After after)
{
    if (!gtk_text_buffer_get_modified(ed->buffer)) {
        continue_after(ed, after);
        return;
    }
    char *name = ed->file ? g_file_get_basename(ed->file) : g_strdup("제목 없음");
    GtkAlertDialog *d = gtk_alert_dialog_new("'%s' 의 변경 내용을 저장할까요?", name);
    const char *buttons[] = { "저장", "저장 안 함", "취소", NULL };
    gtk_alert_dialog_set_detail(d, "저장하지 않으면 변경 내용이 사라집니다.");
    gtk_alert_dialog_set_buttons(d, buttons);
    gtk_alert_dialog_set_default_button(d, 0);
    gtk_alert_dialog_set_cancel_button(d, 2);
    Pending *p = g_new(Pending, 1);
    p->ed = ed;
    p->after = after;
    gtk_alert_dialog_choose(d, GTK_WINDOW(ed->window), NULL, on_confirm_finish, p);
    g_object_unref(d);
    g_free(name);
}
 
/* 창 닫기 버튼: TRUE 를 반환하면 닫기를 막고 확인 대화상자를 띄움 */
static gboolean on_close_request(GtkWindow *w, Editor *ed)
{
    if (!gtk_text_buffer_get_modified(ed->buffer))
        return FALSE;
    maybe_save_then(ed, AFTER_QUIT);
    return TRUE;
}
 
/* ---------- 액션 콜백 ---------- */
#define ED(d) ((Editor *)(d))
static void act_new(GSimpleAction *a, GVariant *p, gpointer d)    { maybe_save_then(ED(d), AFTER_NEW); }
static void act_open(GSimpleAction *a, GVariant *p, gpointer d)   { maybe_save_then(ED(d), AFTER_OPEN); }
static void act_save(GSimpleAction *a, GVariant *p, gpointer d)   { do_save(ED(d), AFTER_NONE); }
static void act_saveas(GSimpleAction *a, GVariant *p, gpointer d) { do_save_as(ED(d), AFTER_NONE); }
static void act_quit(GSimpleAction *a, GVariant *p, gpointer d)   { maybe_save_then(ED(d), AFTER_QUIT); }
static void act_undo(GSimpleAction *a, GVariant *p, gpointer d)   { gtk_text_buffer_undo(ED(d)->buffer); }
static void act_redo(GSimpleAction *a, GVariant *p, gpointer d)   { gtk_text_buffer_redo(ED(d)->buffer); }
static void act_cut(GSimpleAction *a, GVariant *p, gpointer d)
{
    gtk_text_buffer_cut_clipboard(ED(d)->buffer, gtk_widget_get_clipboard(ED(d)->view), TRUE);
}
static void act_copy(GSimpleAction *a, GVariant *p, gpointer d)
{
    gtk_text_buffer_copy_clipboard(ED(d)->buffer, gtk_widget_get_clipboard(ED(d)->view));
}
static void act_paste(GSimpleAction *a, GVariant *p, gpointer d)
{
    gtk_text_buffer_paste_clipboard(ED(d)->buffer, gtk_widget_get_clipboard(ED(d)->view), NULL, TRUE);
}
static void act_selall(GSimpleAction *a, GVariant *p, gpointer d)
{
    GtkTextIter s, e;
    gtk_text_buffer_get_bounds(ED(d)->buffer, &s, &e);
    gtk_text_buffer_select_range(ED(d)->buffer, &s, &e);
}
 
static GtkWidget *build_menubar(void)
{
    GMenu *bar = g_menu_new(), *file = g_menu_new(), *edit = g_menu_new();
    GMenu *f1 = g_menu_new(), *f2 = g_menu_new(), *f3 = g_menu_new();
    g_menu_append(f1, "새로 만들기", "win.new");
    g_menu_append(f1, "열기...", "win.open");
    g_menu_append(f2, "저장", "win.save");
    g_menu_append(f2, "다른 이름으로 저장...", "win.saveas");
    g_menu_append(f3, "종료", "win.quit");
    g_menu_append_section(file, NULL, G_MENU_MODEL(f1));    /* 섹션 사이에 구분선 */
    g_menu_append_section(file, NULL, G_MENU_MODEL(f2));
    g_menu_append_section(file, NULL, G_MENU_MODEL(f3));
    GMenu *e1 = g_menu_new(), *e2 = g_menu_new();
    g_menu_append(e1, "실행 취소", "win.undo");
    g_menu_append(e1, "다시 실행", "win.redo");
    g_menu_append(e2, "잘라내기", "win.cut");
    g_menu_append(e2, "복사", "win.copy");
    g_menu_append(e2, "붙여넣기", "win.paste");
    g_menu_append(e2, "모두 선택", "win.selectall");
    g_menu_append_section(edit, NULL, G_MENU_MODEL(e1));
    g_menu_append_section(edit, NULL, G_MENU_MODEL(e2));
    g_menu_append_submenu(bar, "파일", G_MENU_MODEL(file));
    g_menu_append_submenu(bar, "편집", G_MENU_MODEL(edit));
    return gtk_popover_menu_bar_new_from_model(G_MENU_MODEL(bar));
}
 
static Editor *create_editor(GtkApplication *app)
{
    Editor *ed = g_new0(Editor, 1);
    ed->app = app;
    ed->window = gtk_application_window_new(app);
    gtk_window_set_default_size(GTK_WINDOW(ed->window), 640, 420);
    g_object_set_data_full(G_OBJECT(ed->window), "editor", ed, g_free);
 
    const GActionEntry entries[] = {
        { "new", act_new }, { "open", act_open }, { "save", act_save }, { "saveas", act_saveas },
        { "quit", act_quit }, { "undo", act_undo }, { "redo", act_redo }, { "cut", act_cut },
        { "copy", act_copy }, { "paste", act_paste }, { "selectall", act_selall },
    };
    g_action_map_add_action_entries(G_ACTION_MAP(ed->window), entries, G_N_ELEMENTS(entries), ed);
    struct { const char *action, *accel; } keys[] = {
        { "win.new", "<Control>n" }, { "win.open", "<Control>o" }, { "win.save", "<Control>s" },
        { "win.saveas", "<Control><Shift>s" }, { "win.quit", "<Control>q" },
        { "win.undo", "<Control>z" }, { "win.redo", "<Control><Shift>z" },
    };
    for (gsize i = 0; i < G_N_ELEMENTS(keys); i++) {
        const char *accels[] = { keys[i].accel, NULL };
        gtk_application_set_accels_for_action(app, keys[i].action, accels);
    }
 
    ed->view = gtk_text_view_new();
    ed->buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(ed->view));
    gtk_text_view_set_monospace(GTK_TEXT_VIEW(ed->view), TRUE);
    gtk_text_view_set_left_margin(GTK_TEXT_VIEW(ed->view), 6);
    gtk_text_buffer_set_enable_undo(ed->buffer, TRUE);
    g_signal_connect(ed->buffer, "modified-changed", G_CALLBACK(on_modified_changed), ed);
    g_signal_connect(ed->buffer, "changed", G_CALLBACK(on_changed), ed);
    g_signal_connect(ed->buffer, "notify::cursor-position", G_CALLBACK(on_cursor_moved), ed);
    g_signal_connect(ed->window, "close-request", G_CALLBACK(on_close_request), ed);
 
    GtkWidget *scroll = gtk_scrolled_window_new();
    gtk_widget_set_vexpand(scroll, TRUE);
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(scroll), ed->view);
    ed->status = gtk_label_new("");
    gtk_label_set_xalign(GTK_LABEL(ed->status), 0.0);
    gtk_widget_set_margin_start(ed->status, 6);
    gtk_widget_set_margin_top(ed->status, 3);
    gtk_widget_set_margin_bottom(ed->status, 3);
 
    GtkWidget *vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_box_append(GTK_BOX(vbox), build_menubar());
    gtk_box_append(GTK_BOX(vbox), scroll);
    gtk_box_append(GTK_BOX(vbox), gtk_separator_new(GTK_ORIENTATION_HORIZONTAL));
    gtk_box_append(GTK_BOX(vbox), ed->status);
    gtk_window_set_child(GTK_WINDOW(ed->window), vbox);
    set_file(ed, NULL);
    gtk_widget_grab_focus(ed->view);
    return ed;
}
 
static void activate(GtkApplication *app, gpointer data)
{
    gtk_window_present(GTK_WINDOW(create_editor(app)->window));
}
 
/* ./editor a.txt b.txt -> 파일마다 창 하나 (G_APPLICATION_HANDLES_OPEN) */
static void open_files(GtkApplication *app, GFile **files, int n, const char *hint, gpointer data)
{
    for (int i = 0; i < n; i++) {
        Editor *ed = create_editor(app);
        if (g_file_query_exists(files[i], NULL))
            load_file(ed, files[i]);
        else
            set_file(ed, files[i]);                     /* 새 파일: 저장하면 만들어짐 */
        gtk_window_present(GTK_WINDOW(ed->window));
    }
}
 
int main(int argc, char *argv[])
{
    GtkApplication *app = gtk_application_new("kr.ac.lab3.editor",
                                              G_APPLICATION_HANDLES_OPEN | G_APPLICATION_NON_UNIQUE);
    g_signal_connect(app, "activate", G_CALLBACK(activate), NULL);
    g_signal_connect(app, "open", G_CALLBACK(open_files), NULL);
    int status = g_application_run(G_APPLICATION(app), argc, argv);
    g_object_unref(app);
    return status;
}

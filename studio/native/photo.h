// SPDX-License-Identifier: GPL-3.0-only
// GTK adapter for the offline Blood Photo engine. Only original PNG bytes
// and adjustment values cross the process boundary, never project paths.
#pragma once
#include <errno.h>
#include <fcntl.h>
#include <glib/gstdio.h>
#include <sys/stat.h>
#include <unistd.h>

extern cairo_surface_t *bs_photo_capture(void);
extern bool bs_save_copy(const uint8_t *,size_t,const uint8_t *,size_t);

enum { PHOTO_LIMIT=16*1024*1024, PHOTO_FIELDS=9 };
// Store only controls. Switching variants always renders the original PNG.
typedef struct {
    double values[PHOTO_FIELDS];
    guint format;
    char title[81];
} PhotoRecipe;

typedef struct {
    GtkWindow *window;
    GtkWidget *picture, *format, *title, *controls[PHOTO_FIELDS], *source;
    GtkWidget *notice, *save, *pin, *swap;
    PhotoRecipe alternate;
    gboolean paired, editing_b;
    GCancellable *chooser;
    GSubprocess *child;
    GBytes *original, *candidate, *output;
    guint debounce, deadline;
    gboolean changing, from_file;
    int test_step;
} PhotoPanel;

static PhotoPanel photo;

static void photo_notice(const char *text) {
    gtk_label_set_text(GTK_LABEL(photo.notice),text);
}

static gboolean photo_icon(void) {
    return gtk_drop_down_get_selected(GTK_DROP_DOWN(photo.format))==1;
}

static void photo_adjust(GtkWidget *sender,gpointer data);

static void photo_compare_state(void) {
    gboolean ready=photo.output!=NULL && !photo.candidate;
    gtk_widget_set_sensitive(photo.pin,ready && (!photo.paired || photo.editing_b));
    gtk_widget_set_sensitive(photo.swap,ready && photo.paired);
    gtk_button_set_label(GTK_BUTTON(photo.pin),photo.paired ? "Remplacer A" : "Fixer A");
    gtk_button_set_label(GTK_BUTTON(photo.swap),photo.editing_b ? "Voir A" : "Voir B");
}

static PhotoRecipe photo_recipe(void) {
    PhotoRecipe r={0};
    r.format=gtk_drop_down_get_selected(GTK_DROP_DOWN(photo.format));
    g_strlcpy(r.title,gtk_editable_get_text(GTK_EDITABLE(photo.title)),sizeof r.title);
    for (int i=0;i<PHOTO_FIELDS;i++)
        r.values[i]=gtk_range_get_value(GTK_RANGE(photo.controls[i]));
    return r;
}

static void photo_compare(GtkButton *button,gpointer data) {
    (void)data;
    if (!photo.output || photo.candidate) return;
    if (GTK_WIDGET(button)==photo.pin) {
        if (photo.paired && !photo.editing_b) return;
        photo.alternate=photo_recipe();
        photo.paired=photo.editing_b=TRUE;
        photo_compare_state();
        photo_notice("A en mémoire. Modifiez B, puis cliquez sur Voir A.");
        return;
    }
    if (!photo.paired) return;
    PhotoRecipe next=photo.alternate;
    photo.alternate=photo_recipe();
    photo.editing_b=!photo.editing_b;
    photo.changing=TRUE;
    gtk_drop_down_set_selected(GTK_DROP_DOWN(photo.format),next.format);
    gtk_editable_set_text(GTK_EDITABLE(photo.title),next.title);
    for (int i=0;i<PHOTO_FIELDS;i++)
        gtk_range_set_value(GTK_RANGE(photo.controls[i]),next.values[i]);
    photo.changing=FALSE;
    photo_adjust(NULL,NULL);
}

// Cancelling an obsolete request must not clear the result of a newer one.
// The corresponding async callback still owns a reference to its source.
static void photo_cancel(gboolean shutdown) {
    if (photo.debounce) g_source_remove(photo.debounce);
    if (photo.deadline) g_source_remove(photo.deadline);
    photo.debounce=photo.deadline=0;
    if (photo.child) {
        g_subprocess_force_exit(photo.child);
        if (shutdown) g_subprocess_wait(photo.child,NULL,NULL);
        g_clear_object(&photo.child);
    }
}

static void photo_shutdown(void) {
    if (!photo.window) return;
    photo_cancel(TRUE);
    if (photo.chooser) g_cancellable_cancel(photo.chooser);
    g_clear_object(&photo.chooser);
    g_clear_pointer(&photo.original,g_bytes_unref);
    g_clear_pointer(&photo.candidate,g_bytes_unref);
    g_clear_pointer(&photo.output,g_bytes_unref);
    GtkWindow *window=photo.window;
    photo=(PhotoPanel){0};
    gtk_window_destroy(window);
}

static gboolean photo_close(GtkWindow *window,gpointer data) {
    (void)window; (void)data;
    photo_shutdown();
    return TRUE;
}

static gboolean photo_timeout(gpointer data) {
    (void)data;
    photo.deadline=0;
    photo_cancel(FALSE);
    photo_notice("Rendu trop long. Modifiez un réglage pour réessayer.");
    return G_SOURCE_REMOVE;
}

static void photo_ready(GObject *source,GAsyncResult *result,gpointer data) {
    (void)data;
    g_autoptr(GBytes) png=NULL;
    GSubprocess *child=G_SUBPROCESS(source);
    gboolean received=g_subprocess_communicate_finish(child,result,&png,NULL,NULL);
    if (!received) g_subprocess_force_exit(child);
    if (photo.child!=child) return;
    g_clear_object(&photo.child);
    g_source_remove(photo.deadline);
    photo.deadline=0;
    g_autoptr(GdkTexture) texture=NULL;
    if (received && g_subprocess_get_successful(child) && png && g_bytes_get_size(png)<=PHOTO_LIMIT)
        texture=gdk_texture_new_from_bytes(png,NULL);
    if (!texture || gdk_texture_get_width(texture)!=(photo_icon()?512:1920) ||
        gdk_texture_get_height(texture)!=(photo_icon()?512:1080)) {
        g_clear_pointer(&photo.candidate,g_bytes_unref);
        photo_notice(photo.original ? "Rendu refusé. Source précédente conservée. Modifiez un réglage."
                                    : "Image indisponible. Choisissez un autre PNG.");
        return;
    }
    if (photo.candidate) {
        g_clear_pointer(&photo.original,g_bytes_unref);
        photo.original=g_steal_pointer(&photo.candidate);
        photo.alternate=(PhotoRecipe){0};
        photo.paired=photo.editing_b=FALSE;
        gtk_label_set_text(GTK_LABEL(photo.source),photo.from_file ? "Source   ·   PNG local" : "Source   ·   Vue 3D");
    }
    gtk_picture_set_paintable(GTK_PICTURE(photo.picture),GDK_PAINTABLE(texture));
    photo.output=g_steal_pointer(&png);
    gtk_widget_set_sensitive(photo.save,TRUE);
    photo_compare_state();
    const char *status=photo_icon() ? "Icône prête   ·   512 × 512 px" : "Miniature prête   ·   1 920 × 1 080 px";
    g_autofree char *message=g_strconcat(photo.paired ? (photo.editing_b ? "B   ·   " : "A   ·   ") : "",status,NULL);
    photo_notice(message);
}

static gboolean photo_render(gpointer data) {
    (void)data;
    photo.debounce=0;
    const char *caption=gtk_editable_get_text(GTK_EDITABLE(photo.title));
    if (strlen(caption)>80) {
        photo_notice("Titre trop long. Limite de 80 octets en UTF-8.");
        return G_SOURCE_REMOVE;
    }
    for (const char *p=caption; *p; p=g_utf8_next_char(p)) {
        gunichar ch=g_utf8_get_char(p);
        if (g_unichar_iscntrl(ch) || ch==0x2028 || ch==0x2029) {
            photo_notice("Le titre contient un caractère de contrôle.");
            return G_SOURCE_REMOVE;
        }
    }
    g_autofree char *exe=g_file_read_link("/proc/self/exe",NULL);
    g_autofree char *dir=exe ? g_path_get_dirname(exe) : NULL;
    g_autofree char *helper=dir ? g_build_filename(dir,"bloodstudio-photo",NULL) : NULL;
    if (helper && !g_file_test(helper,G_FILE_TEST_IS_SYMLINK)) {
        char numbers[PHOTO_FIELDS][8];
        const char *args[PHOTO_FIELDS+4]={ helper, photo_icon() ? "icon" : "thumbnail" };
        for (int i=0;i<PHOTO_FIELDS;i++) {
            g_snprintf(numbers[i],sizeof numbers[i],"%.0f",gtk_range_get_value(GTK_RANGE(photo.controls[i])));
            args[i+2]=numbers[i];
        }
        args[PHOTO_FIELDS+2]=caption;
        g_autoptr(GSubprocessLauncher) launcher=g_subprocess_launcher_new(G_SUBPROCESS_FLAGS_STDIN_PIPE |
            G_SUBPROCESS_FLAGS_STDOUT_PIPE | G_SUBPROCESS_FLAGS_STDERR_SILENCE);
        char *env[]={"LANG=C.UTF-8",NULL};
        g_subprocess_launcher_set_environ(launcher,env);
        g_subprocess_launcher_set_cwd(launcher,"/");
        photo.child=g_subprocess_launcher_spawnv(launcher,args,NULL);
    }
    if (!photo.child) {
        photo_notice("Moteur bloodstudio-photo introuvable à côté de BloodStudio.");
        return G_SOURCE_REMOVE;
    }
    photo_notice("Rendu de l’aperçu…");
    photo.deadline=g_timeout_add_seconds(30,photo_timeout,NULL);
    g_subprocess_communicate_async(photo.child,photo.candidate ? photo.candidate : photo.original,
                                   NULL,photo_ready,NULL);
    return G_SOURCE_REMOVE;
}

static void photo_adjust(GtkWidget *sender,gpointer data) {
    (void)sender; (void)data;
    if (!photo.window || photo.changing) return;
    photo_cancel(FALSE);
    gtk_widget_set_sensitive(photo.save,FALSE);
    g_clear_pointer(&photo.output,g_bytes_unref);
    photo_compare_state();
    if (!photo.original && !photo.candidate) return;
    photo_notice("Mise à jour de l’aperçu…");
    photo.debounce=g_timeout_add(180,photo_render,NULL);
}

static void photo_format_changed(GObject *obj,GParamSpec *spec,gpointer data) {
    (void)spec;
    photo_adjust(GTK_WIDGET(obj),data);
}

// Presets keep the existing crop, title and target format. Reset also
// returns the crop to its centered position and removes the caption.
static void photo_preset(GtkButton *button,gpointer data) {
    (void)button;
    static const int values[][6]={
        {0,0,0,0,0,0}, {6,22,32,20,0,14}, {1,30,18,42,38,26}, {-17,12,-16,56,0,32}
    };
    int preset=GPOINTER_TO_INT(data);
    photo.changing=TRUE;
    if (!preset) {
        for (int i=0;i<3;i++) gtk_range_set_value(GTK_RANGE(photo.controls[i]),i ? 50 : 100);
        gtk_editable_set_text(GTK_EDITABLE(photo.title),"");
    }
    for (int i=0;i<6;i++) gtk_range_set_value(GTK_RANGE(photo.controls[i+3]),values[preset][i]);
    photo.changing=FALSE;
    photo_adjust(NULL,NULL);
}

static cairo_status_t photo_collect(void *data,const unsigned char *chunk,unsigned int len) {
    GByteArray *png=data;
    if (len>PHOTO_LIMIT-png->len) return CAIRO_STATUS_WRITE_ERROR;
    g_byte_array_append(png,chunk,len);
    return CAIRO_STATUS_SUCCESS;
}

static void photo_capture(GtkButton *button,gpointer data) {
    (void)data;
    if (button) { post(96,1,0,0); return; }
    cairo_surface_t *surface=bs_photo_capture();
    GByteArray *png=g_byte_array_new();
    cairo_status_t result=surface ? cairo_surface_write_to_png_stream(surface,photo_collect,png)
                                  : CAIRO_STATUS_READ_ERROR;
    if (surface) cairo_surface_destroy(surface);
    if (result!=CAIRO_STATUS_SUCCESS) {
        g_byte_array_unref(png);
        photo_notice("Vue 3D indisponible. Importez un PNG local de 16 Mio maximum.");
        return;
    }
    g_clear_pointer(&photo.candidate,g_bytes_unref);
    photo.candidate=g_byte_array_free_to_bytes(png);
    photo.from_file=FALSE;
    photo_adjust(NULL,NULL);
}

// Only accept a bounded local regular file. The Blood engine validates the PNG
// before it becomes a preview. Do not feed imported bytes to the GTK decoder.
static GBytes *photo_read(const char *path) {
    if (!path || !g_path_is_absolute(path)) return NULL;
    int fd=g_open(path,O_RDONLY|O_NONBLOCK|O_NOFOLLOW,0);
    if (fd<0) return NULL;
    struct stat st;
    gsize used=0;
    GBytes *result=NULL;
    if (!fstat(fd,&st) && S_ISREG(st.st_mode) && st.st_size>=8 && st.st_size<=PHOTO_LIMIT) {
        gsize length=(gsize)st.st_size;
        g_autofree guint8 *bytes=g_malloc(length+1);
        while (used<=length) {
            ssize_t n=read(fd,bytes+used,length+1-used);
            if (n<0 && errno==EINTR) continue;
            if (n<0) break;
            if (!n) {
                if (used==length && !memcmp(bytes,"\211PNG\r\n\032\n",8))
                    result=g_bytes_new_take(g_steal_pointer(&bytes),length);
                break;
            }
            used+=(gsize)n;
        }
    }
    close(fd);
    return result;
}

static gboolean photo_export(const char *path) {
    if (!photo.output || !path || !g_path_is_absolute(path) || strlen(path)<5 ||
        g_ascii_strcasecmp(path+strlen(path)-4,".png")) return FALSE;
    gsize n=0;
    const guint8 *data=g_bytes_get_data(photo.output,&n);
    return bs_save_copy((const uint8_t *)path,strlen(path),data,n);
}

static void photo_chosen(GObject *obj,GAsyncResult *res,gpointer data) {
    g_autoptr(GCancellable) token=data;
    GtkFileDialog *dialog=GTK_FILE_DIALOG(obj);
    gboolean saving=gtk_file_dialog_get_initial_name(dialog)!=NULL;
    g_autoptr(GFile) file=saving ? gtk_file_dialog_save_finish(dialog,res,NULL)
                                 : gtk_file_dialog_open_finish(dialog,res,NULL);
    if (token!=photo.chooser) return;
    g_clear_object(&photo.chooser);
    if (!file) return;
    g_autofree char *path=g_file_is_native(file) ? g_file_get_path(file) : NULL;
    if (saving) {
        photo_notice(photo_export(path) ? "PNG enregistré dans un nouveau fichier local."
            : "Écriture refusée. Choisissez un nouveau nom en .png dans un dossier accessible.");
        return;
    }
    GBytes *input=photo_read(path);
    if (!input) {
        photo_notice("PNG local requis, sans lien symbolique et de 16 Mio maximum.");
        return;
    }
    g_clear_pointer(&photo.candidate,g_bytes_unref);
    photo.candidate=input;
    photo.from_file=TRUE;
    photo_adjust(NULL,NULL);
}

static void photo_choose(GtkButton *button,gpointer data) {
    (void)data;
    if (photo.chooser) return;
    photo.chooser=g_cancellable_new();
    g_autoptr(GtkFileDialog) dialog=gtk_file_dialog_new();
    gtk_file_dialog_set_modal(dialog,TRUE);
    if (GTK_WIDGET(button)==photo.save) {
        gtk_file_dialog_set_title(dialog,"Exporter une copie PNG locale");
        gtk_file_dialog_set_initial_name(dialog,photo_icon() ? "icone.png" : "miniature.png");
        gtk_file_dialog_save(dialog,photo.window,photo.chooser,photo_chosen,g_object_ref(photo.chooser));
    } else {
        gtk_file_dialog_set_title(dialog,"Choisir un fichier PNG local");
        gtk_file_dialog_open(dialog,photo.window,photo.chooser,photo_chosen,g_object_ref(photo.chooser));
    }
}

static GtkWidget *photo_button(GtkWidget *parent,const char *name,GCallback fn,int id) {
    GtkWidget *button=gtk_button_new_with_label(name);
    g_signal_connect(button,"clicked",fn,GINT_TO_POINTER(id));
    append(parent,button);
    return button;
}

static void photo_style(void) {
    static gboolean installed;
    if (installed) return;
    static const char css[]=
        ".blood-photo { background:#191a1f; color:#f7f7f8; font:13px 'Inter',sans-serif; }"
        ".blood-photo .photo-body { background:#191a1f; padding:16px 18px; }"
        ".blood-photo .photo-mat { background:#0f1014; border:1px solid #353741; border-radius:8px; padding:12px; }"
        ".blood-photo .photo-group { color:#bcd3ff; font-weight:bold; margin-top:7px; }"
        ".blood-photo .photo-name { font-size:18px; font-weight:bold; }"
        ".blood-photo .photo-status { color:#bbbfcf; }"
        ".blood-photo .photo-tag { color:#94eac3; background:#1b382e; padding:4px 10px; border-radius:10px; }"
        ".blood-photo button, .blood-photo entry { min-height:30px; border-radius:6px; padding:0 10px;"
        " background:#2c2d33; color:#f7f7f8; border:1px solid #41434f; box-shadow:none; text-shadow:none; }"
        ".blood-photo button:hover { background:#3a3d48; }"
        ".blood-photo button.photo-export { background:#335fff; border-color:#335fff; font-weight:bold; }"
        ".blood-photo button.photo-export:hover { background:#5075ff; }"
        ".blood-photo button:disabled { opacity:0.45; }"
        ".blood-photo scale { padding:5px 10px; }"
        ".blood-photo scale highlight { background:#5276f9; }"
        ".blood-photo scale value { font:12px monospace; color:#d5dcfa; }";
    g_autoptr(GtkCssProvider) provider=gtk_css_provider_new();
#if GTK_CHECK_VERSION(4,12,0)
    gtk_css_provider_load_from_string(provider,css);
#else
    gtk_css_provider_load_from_data(provider,css,-1);
#endif
    gtk_style_context_add_provider_for_display(gdk_display_get_default(),GTK_STYLE_PROVIDER(provider),
                                                GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
    installed=TRUE;
}

static void photo_open(void) {
    if (photo.window) { gtk_window_present(photo.window); return; }
    photo_style();
    photo.window=GTK_WINDOW(gtk_window_new());
    gtk_window_set_title(photo.window,"Blood Photo  ·  BloodStudio");
    gtk_window_set_transient_for(photo.window,win);
    gtk_window_set_modal(photo.window,TRUE);
    gtk_window_set_default_size(photo.window,1060,640);
    g_signal_connect(photo.window,"close-request",G_CALLBACK(photo_close),NULL);
    style(GTK_WIDGET(photo.window),"blood-photo");
    GtkWidget *body=box(TRUE,14);
    style(body,"photo-body");
    gtk_window_set_child(photo.window,body);
    GtkWidget *head=box(FALSE,10);
    append(body,head);
    GtkWidget *brand=wide(label("","photo-name"));
    gtk_label_set_markup(GTK_LABEL(brand),"<span foreground='#fb475c'>Blood</span> Photo");
    append(head,brand);
    photo.source=label("Source","photo-tag");
    gtk_widget_set_valign(photo.source,GTK_ALIGN_CENTER);
    append(head,photo.source);
    photo_button(head,"Capturer la vue",G_CALLBACK(photo_capture),0);
    photo_button(head,"Importer un PNG…",G_CALLBACK(photo_choose),0);

    GtkWidget *content=box(FALSE,18);
    append(body,content);
    GtkWidget *left=wide(box(TRUE,10));
    append(content,left);
    photo.picture=style(gtk_picture_new(),"photo-mat");
    gtk_picture_set_can_shrink(GTK_PICTURE(photo.picture),TRUE);
    gtk_picture_set_content_fit(GTK_PICTURE(photo.picture),GTK_CONTENT_FIT_CONTAIN);
    gtk_widget_set_vexpand(photo.picture,TRUE);
    gtk_widget_set_size_request(photo.picture,315,200);
    append(left,photo.picture);
    GtkWidget *presets=box(FALSE,7);
    append(left,presets);
    append(presets,wide(label("Styles","photo-status")));
    const char *names[]={"Éclat","Impact","Nuit"};
    for (int i=0;i<3;i++) photo_button(presets,names[i],G_CALLBACK(photo_preset),i+1);
    GtkWidget *compare=box(FALSE,7);
    append(left,compare);
    append(compare,wide(label("Variantes","photo-status")));
    photo.pin=photo_button(compare,"Fixer A",G_CALLBACK(photo_compare),0);
    photo.swap=photo_button(compare,"Voir B",G_CALLBACK(photo_compare),0);
    gtk_widget_set_tooltip_text(photo.pin,"Mémoriser les réglages actuels en A et travailler sur B.");
    gtk_widget_set_tooltip_text(photo.swap,"Changer de variante en conservant le cadrage, le titre et les effets de chacune.");
    GtkWidget *panel=box(TRUE,3);
    GtkWidget *rail=scroll(panel,FALSE);
    gtk_widget_set_size_request(rail,322,-1);
    gtk_widget_set_margin_end(panel,12);
    append(content,rail);
    const char *formats[]={"Miniature    ·    1 920 × 1 080","Icône    ·    512 × 512",NULL};
    photo.format=gtk_drop_down_new_from_strings(formats);
    append(panel,photo.format);
    g_signal_connect(photo.format,"notify::selected",G_CALLBACK(photo_format_changed),NULL);
    photo.title=gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(photo.title),"Titre facultatif");
    gtk_entry_set_max_length(GTK_ENTRY(photo.title),80);
    append(panel,photo.title);
    g_signal_connect(photo.title,"changed",G_CALLBACK(photo_adjust),NULL);
    const char *groups[]={"Cadrage","Retouches","Effets"};
    const char *fields[]={"Zoom","Horizontal","Vertical","Luminosité","Contraste","Saturation",
                          "Vignette","Rayons","Lueur"};
    for (int i=0;i<PHOTO_FIELDS;i++) {
        if (i%3==0) append(panel,label(groups[i/3],"photo-group"));
        GtkWidget *row=box(FALSE,4);
        append(panel,row);
        GtkWidget *name=label(fields[i],"photo-status");
        gtk_widget_set_size_request(name,88,-1);
        append(row,name);
        int low=i==0 ? 100 : (i>=3 && i<=5 ? -100 : 0);
        GtkWidget *scale=wide(gtk_scale_new_with_range(GTK_ORIENTATION_HORIZONTAL,low,i?100:300,1));
        gtk_scale_set_digits(GTK_SCALE(scale),0);
        gtk_scale_set_draw_value(GTK_SCALE(scale),TRUE);
        gtk_scale_set_value_pos(GTK_SCALE(scale),GTK_POS_RIGHT);
        gtk_accessible_update_property(GTK_ACCESSIBLE(scale),GTK_ACCESSIBLE_PROPERTY_LABEL,fields[i],-1);
        append(row,scale);
        photo.controls[i]=scale;
        g_signal_connect(scale,"value-changed",G_CALLBACK(photo_adjust),NULL);
    }
    append(body,gtk_separator_new(GTK_ORIENTATION_HORIZONTAL));
    GtkWidget *foot=box(FALSE,10);
    append(body,foot);
    photo.notice=wide(label("","photo-status"));
    gtk_label_set_wrap(GTK_LABEL(photo.notice),TRUE);
    gtk_label_set_max_width_chars(GTK_LABEL(photo.notice),42);
    append(foot,photo.notice);
    photo_button(foot,"Réinitialiser",G_CALLBACK(photo_preset),0);
    photo.save=style(photo_button(foot,"Exporter le PNG…",G_CALLBACK(photo_choose),0),"photo-export");
    photo_preset(NULL,NULL);
    gtk_window_present(photo.window);
    photo_capture(NULL,NULL);
}

// Called only by the synthetic GTK exercise. The file chooser is the only
// part substituted. The normal renderer and create-only export both run.
static int photo_test(const char *dir) {
    if (!photo.window || !dir) return -1;
    if (photo.debounce || photo.child) return 0;
    if (!photo.output || !photo.original || !gtk_widget_is_sensitive(photo.save)) {
        g_printerr("Blood Photo: %s\n",gtk_label_get_text(GTK_LABEL(photo.notice)));
        return -1;
    }
    if (!photo.test_step++) {
        g_signal_emit_by_name(photo.pin,"clicked");
        if (!photo.editing_b || !gtk_widget_is_sensitive(photo.swap)) return -1;
        gtk_editable_set_text(GTK_EDITABLE(photo.title),"SKY ISLANDS");
        photo_preset(NULL,GINT_TO_POINTER(2));
        if (photo.output || gtk_widget_is_sensitive(photo.save)) return -1;
        return 0;
    }
    if (photo.test_step==2 || photo.test_step==3) {
        if (photo.editing_b!=(photo.test_step==2)) return -1;
        g_signal_emit_by_name(photo.swap,"clicked");
        if (photo.output || gtk_widget_is_sensitive(photo.save) || gtk_widget_is_sensitive(photo.swap)) return -1;
        const char *title=gtk_editable_get_text(GTK_EDITABLE(photo.title));
        if (strcmp(title,photo.editing_b ? "SKY ISLANDS" : "")) return -1;
        return 0;
    }
    if (!photo.editing_b) return -1;
    g_autofree char *path=g_build_filename(dir,"photo.png",NULL);
    if (!photo_export(path) || photo_export(path)) return -1;
    g_autoptr(GBytes) saved=photo_read(path);
    gboolean ok=saved && g_bytes_equal(saved,photo.output);
    photo_shutdown();
    return ok ? 1 : -1;
}

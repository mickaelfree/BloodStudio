// SPDX-License-Identifier: GPL-3.0-only
// Fields to change the focused instance of an open project. The form only
// holds text. Blood reads it, checks it and writes changes/editeur.edit.
enum { EDIT_NAME, EDIT_X, EDIT_Y, EDIT_Z, EDIT_WIDTH, EDIT_HEIGHT, EDIT_DEPTH,
       EDIT_COLOR, EDIT_ALPHA, EDIT_ENTRIES, EDIT_MATERIAL = EDIT_ENTRIES, EDIT_SEARCH };

struct BsEdit {
    GtkWidget *box, *entries[EDIT_ENTRIES], *part, *material, *apply, *remove, *code, *note;
    bool filling, dirty;
};

// Enum.Material. The first line keeps the material, which the preview does not read.
static const struct { const char *name; int value; } materials[] = {
    {"Ne pas changer", 0}, {"Plastic", 256}, {"SmoothPlastic", 272}, {"Neon", 288}, {"Wood", 512},
    {"WoodPlanks", 528}, {"Marble", 784}, {"Basalt", 788}, {"Slate", 800}, {"CrackedLava", 804},
    {"Concrete", 816}, {"Limestone", 820}, {"Granite", 832}, {"Pavement", 836}, {"Brick", 848},
    {"Pebble", 864}, {"Cobblestone", 880}, {"Rock", 896}, {"Sandstone", 912}, {"CorrodedMetal", 1040},
    {"DiamondPlate", 1056}, {"Foil", 1072}, {"Metal", 1088}, {"Grass", 1280}, {"LeafyGrass", 1284},
    {"Sand", 1296}, {"Fabric", 1312}, {"Snow", 1328}, {"Mud", 1344}, {"Ground", 1360}, {"Asphalt", 1376},
    {"Salt", 1392}, {"Ice", 1536}, {"Glacier", 1552}, {"Glass", 1568}, {"ForceField", 1584},
    {"Cardboard", 2304}, {"Carpet", 2305}, {"CeramicTiles", 2306}, {"ClayRoofTiles", 2307},
    {"RoofShingles", 2308}, {"Leather", 2309}, {"Plaster", 2310}, {"Rubber", 2311},
};

static void edit_changed(GtkWidget *w, gpointer data) {
    (void)w;
    BinaryView *v = data;
    if (v->edit->filling) return;
    v->edit->dirty = true;
    gtk_widget_set_sensitive(v->edit->apply, v->selected && v->selected->parent != -1);
}

static void edit_material(GObject *w, GParamSpec *spec, gpointer data) {
    (void)spec;
    edit_changed(GTK_WIDGET(w), data);
}

static void edit_send(GtkWidget *w, gpointer data) {
    (void)w;
    bs_command(GPOINTER_TO_INT(data));
}

static void edit_enter(GtkWidget *w, gpointer data) {
    (void)w;
    BinaryView *v = data;
    if (v->edit->dirty) bs_command(123);
}

// Values come from 32-bit floats. Write the shortest text that gives them back.
static void edit_number(GtkWidget *entry, double value) {
    char text[G_ASCII_DTOSTR_BUF_SIZE], format[8];
    for (int digits = 6; digits <= 9; ++digits) {
        g_snprintf(format, sizeof format, "%%.%dg", digits);
        g_ascii_formatd(text, sizeof text, format, value);
        if ((float)g_ascii_strtod(text, NULL) == (float)value) break;
    }
    gtk_editable_set_text(GTK_EDITABLE(entry), text);
}

static void reveal(BinaryView *v, BinaryRow *r);

static void edit_fill(BinaryView *v) {
    struct BsEdit *e = v->edit;
    if (!e) return;
    BinaryRow *r = v->selected;
    bool movable = r && r->parent != -1;
    bool part = movable && (r->available & 3) == 3 && strcmp(r->class_name, "Terrain") &&
                strcmp(r->class_name, "Attachment") && strcmp(r->class_name, "Bone");
    e->filling = true;
    for (int i = 0; i < EDIT_ENTRIES; ++i) gtk_editable_set_text(GTK_EDITABLE(e->entries[i]), "");
    if (r) gtk_editable_set_text(GTK_EDITABLE(e->entries[EDIT_NAME]), r->name);
    if (part) {
        for (int i = 0; i < 3; ++i) {
            edit_number(e->entries[EDIT_X + i], r->vectors[1][i]);
            edit_number(e->entries[EDIT_WIDTH + i], r->vectors[0][i]);
        }
        g_autofree char *rgb = r->rgb >= 0 ? g_strdup_printf("#%06X", (unsigned)r->rgb) : g_strdup("");
        gtk_editable_set_text(GTK_EDITABLE(e->entries[EDIT_COLOR]), rgb);
        edit_number(e->entries[EDIT_ALPHA], r->transparency);
    }
    gtk_drop_down_set_selected(GTK_DROP_DOWN(e->material), 0);
    e->filling = e->dirty = false;
    gtk_widget_set_visible(e->part, part);
    gtk_widget_set_visible(e->code, r && r->source);
    gtk_widget_set_sensitive(e->box, movable);
    gtk_widget_set_sensitive(e->apply, FALSE);
    gtk_label_set_text(GTK_LABEL(e->note), !r ? "Choisissez un objet dans la liste ou dans la vue." :
        movable ? "" : "Un service ne se modifie pas ici.");
    gtk_widget_set_visible(e->note, !movable);
}

static GtkWidget *edit_group(GtkWidget *parent, const char *caption) {
    append(parent, cell(caption, "muted"));
    return append(parent, gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 4));
}

static GtkWidget *edit_entry(BinaryView *v, GtkWidget *row, const char *tip) {
    GtkWidget *entry = append(row, expand(gtk_entry_new()));
    gtk_editable_set_width_chars(GTK_EDITABLE(entry), 4);
    gtk_widget_set_tooltip_text(entry, tip);
    g_signal_connect(entry, "changed", G_CALLBACK(edit_changed), v);
    g_signal_connect(entry, "activate", G_CALLBACK(edit_enter), v);
    return entry;
}

extern void bs_script_event(int what, const char *text);

// Explorer writes the language after the class, and its search finds it.
void bs_binary_mark(BinaryView *v, uint64_t i, int32_t kind) {
    if (!v || i >= v->rows->len) return;
    BinaryRow *r = g_ptr_array_index(v->rows, i);
    char *cut = strstr(r->class_name, " · ");
    if (cut) *cut = 0;
    char *name = g_strconcat(r->class_name, kind == 1 ? " · Blood" : kind == 2 ? " · Luau" : "", NULL);
    g_free(r->class_name);
    r->class_name = name;
    g_autofree char *text = g_strdup_printf("%s\n%s\n%d", r->name, r->class_name, r->id);
    g_free(r->search);
    r->search = g_utf8_casefold(text, -1);
}

// Rows already on screen change in place: the list keeps its position.
void bs_binary_marked(BinaryView *v) {
    if (v && !edit_playing) gtk_label_set_text(GTK_LABEL(v->hint), v->limit ? "Trop de blocs pour la vue : la liste contient tous les objets." :
        v->faces->len ? edit_hint : "Aucun bloc visible dans ce jeu.");
    for (guint i = 0; v && i < PAGE_ROWS && v->buttons[i]; ++i) {
        BinaryRow *r = g_object_get_data(G_OBJECT(v->buttons[i]), "instance");
        GtkWidget *kind = gtk_widget_get_last_child(gtk_button_get_child(GTK_BUTTON(v->buttons[i])));
        gtk_label_set_text(GTK_LABEL(kind), r->class_name);
        gtk_label_set_xalign(GTK_LABEL(kind), 1);
    }
}

// The line above the view, for the keys of a play or those of the edited place.
void bs_binary_playing(bool on) {
    BinaryView *v = bs_binary_current();
    edit_playing = on;
    if (v && on) gtk_label_set_text(GTK_LABEL(v->hint), "ZQSD / WASD ou flèches : marcher   ·   Espace : sauter   ·   Clic droit : tourner   ·   Molette : zoom   ·   Échap : arrêter");
    else if (v && v->edit) bs_binary_marked(v);
}

static void edit_list(GObject *scroll, GParamSpec *spec, gpointer data) {
    (void)scroll; (void)spec;
    bs_binary_marked(data);
}

// The read-only view keeps its own words. This one is for a person who edits.
static void edit_words(BinaryView *v) {
    for (GtkWidget *w = gtk_widget_get_first_child(v->header); w; w = gtk_widget_get_next_sibling(w))
        if (GTK_IS_BUTTON(w) && !g_strcmp0(gtk_button_get_label(GTK_BUTTON(w)), "Reset view"))
            gtk_button_set_label(GTK_BUTTON(w), "Vue de départ");
    g_object_set(v->search, "placeholder-text", "Nom, classe, Blood ou Luau", NULL);
    gtk_button_set_label(GTK_BUTTON(v->previous), "Avant");
    gtk_button_set_label(GTK_BUTTON(v->next), "Après");
    gtk_button_set_label(GTK_BUTTON(v->focus), "Cadrer · F");
    gtk_widget_set_tooltip_text(v->focus, "Placer la caméra devant l’objet choisi (F)");
    gtk_button_set_label(GTK_BUTTON(v->parent), "Parent");
    gtk_widget_set_tooltip_text(v->parent, "Aller à l’objet qui contient celui-ci");
    g_signal_connect(v->scroll, "notify::child", G_CALLBACK(edit_list), v);
}

void bs_binary_project(BinaryView *v, const uint8_t *name, size_t n) {
    if (v->edit) return;
    v->filename = g_strndup((const char *)name, n);
    gtk_label_set_text(GTK_LABEL(v->name), v->filename);
    gtk_label_set_text(GTK_LABEL(v->mode), "Jeu Roblox");
    const struct { const char *label, *tip; int command; } actions[] = {
        {"Annuler", "Annuler la dernière modification enregistrée (Ctrl+Z)", 125},
        {"Recevoir…", "Recevoir la dernière version depuis Roblox", 97},
        {"Envoyer…", "Vérifier les changements, puis envoyer vers Roblox", 98}};
    for (unsigned i = 0; i < G_N_ELEMENTS(actions); ++i) {
        GtkWidget *b = append(v->header, gtk_button_new_with_label(actions[i].label));
        gtk_widget_set_tooltip_text(b, actions[i].tip);
        g_signal_connect(b, "clicked", G_CALLBACK(edit_send), GINT_TO_POINTER(actions[i].command));
        if (actions[i].command == 98) gtk_widget_add_css_class(b, "apply");
    }
    gtk_button_set_label(GTK_BUTTON(v->close), "Fermer");
    gtk_box_reorder_child_after(GTK_BOX(v->header), v->close, gtk_widget_get_last_child(v->header));

    struct BsEdit *e = v->edit = g_new0(struct BsEdit, 1);
    GtkWidget *outer = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
    gtk_widget_add_css_class(outer, "inspector");
    gtk_box_insert_child_after(GTK_BOX(gtk_widget_get_parent(v->connections)), outer, v->connections);
    e->note = append(outer, cell("", "muted"));
    e->box = append(outer, gtk_box_new(GTK_ORIENTATION_VERTICAL, 4));
    static const char *axes[] = {"X", "Y", "Z"};
    e->entries[EDIT_NAME] = edit_entry(v, edit_group(e->box, "Nom"), "Nom");
    e->part = append(e->box, gtk_box_new(GTK_ORIENTATION_VERTICAL, 4));
    GtkWidget *row = edit_group(e->part, "Position  ·  X  Y  Z");
    for (int i = 0; i < 3; ++i) e->entries[EDIT_X + i] = edit_entry(v, row, axes[i]);
    row = edit_group(e->part, "Taille  ·  X  Y  Z");
    for (int i = 0; i < 3; ++i) e->entries[EDIT_WIDTH + i] = edit_entry(v, row, axes[i]);
    row = edit_group(e->part, "Couleur  ·  Transparence de 0 à 1");
    e->entries[EDIT_COLOR] = edit_entry(v, row, "Couleur, par exemple #F0565B");
    e->entries[EDIT_ALPHA] = edit_entry(v, row, "0 : visible, 1 : invisible");
    row = edit_group(e->part, "Matière");
    const char *names[G_N_ELEMENTS(materials) + 1] = {0};
    for (unsigned i = 0; i < G_N_ELEMENTS(materials); ++i) names[i] = materials[i].name;
    e->material = append(row, expand(gtk_drop_down_new_from_strings(names)));
    gtk_drop_down_set_enable_search(GTK_DROP_DOWN(e->material), FALSE);
    g_signal_connect(e->material, "notify::selected", G_CALLBACK(edit_material), v);
    row = append(e->box, gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6));
    e->apply = append(row, gtk_button_new_with_label("Appliquer"));
    gtk_widget_add_css_class(e->apply, "apply");
    e->code = append(row, gtk_button_new_with_label("Modifier le code"));
    e->remove = append(row, gtk_button_new_with_label("Supprimer"));
    g_signal_connect(e->apply, "clicked", G_CALLBACK(edit_send), GINT_TO_POINTER(123));
    g_signal_connect(e->code, "clicked", G_CALLBACK(edit_send), GINT_TO_POINTER(127));
    g_signal_connect(e->remove, "clicked", G_CALLBACK(edit_send), GINT_TO_POINTER(124));
    // The form already shows most of the details. Leave the room to the tree.
    GtkWidget *lower = gtk_widget_get_parent(v->details_scroll);
    GtkWidget *more = gtk_expander_new("Détails");
    gtk_widget_set_margin_start(more, 9);
    gtk_box_insert_child_after(GTK_BOX(lower), more, outer);
    g_object_ref(v->details_scroll);
    gtk_box_remove(GTK_BOX(lower), v->details_scroll);
    gtk_expander_set_child(GTK_EXPANDER(more), v->details_scroll);
    g_object_unref(v->details_scroll);
    edit_words(v);
    bs_project_view(true);
    bs_script_event(138, ""); // Blood finds the file of every script.
}

// While studio rebuilds the game, a second change waits for its result.
void bs_binary_busy(BinaryView *v, bool on) {
    if (!v || !v->edit) return;
    gtk_widget_set_sensitive(v->edit->box, !on);
    gtk_label_set_text(GTK_LABEL(v->edit->note), on ? "Construction du jeu…" : "");
    gtk_widget_set_visible(v->edit->note, on);
}

bool bs_binary_draft(BinaryView *v) { return v && v->edit && v->edit->dirty; }

uint64_t bs_binary_form(BinaryView *v, int32_t field, uint8_t *out, size_t cap) {
    if (!v || !v->edit || field < 0 || field > EDIT_SEARCH) return 0;
    char number[16];
    const char *text = number;
    if (field == EDIT_MATERIAL) {
        guint i = gtk_drop_down_get_selected(GTK_DROP_DOWN(v->edit->material));
        g_snprintf(number, sizeof number, "%d", i < G_N_ELEMENTS(materials) ? materials[i].value : 0);
    } else text = gtk_editable_get_text(GTK_EDITABLE(field == EDIT_SEARCH ? v->search : v->edit->entries[field]));
    size_t n = strlen(text);
    if (n && n <= cap) memcpy(out, text, n);
    return n;
}

// Only used by --project-test.
bool bs_edit_test_pick(BinaryView *v, const char *name) {
    // From the end: Door is the second of two twins.
    for (guint i = v ? v->rows->len : 0; i-- > 0;) {
        BinaryRow *r = g_ptr_array_index(v->rows, i);
        if (!strcmp(r->name, name)) { reveal(v, r); return true; }
    }
    return false;
}
const char *bs_edit_test_class(BinaryView *v) { return v && v->selected ? v->selected->class_name : ""; }
const char *bs_edit_test_name(BinaryView *v) { return v && v->selected ? v->selected->name : ""; }
const char *bs_edit_test_hint(BinaryView *v) { return v ? gtk_label_get_text(GTK_LABEL(v->hint)) : ""; }
void bs_edit_test_type(BinaryView *v, int field, const char *text) {
    gtk_editable_set_text(GTK_EDITABLE(v->edit->entries[field]), text);
}
const char *bs_edit_test_text(BinaryView *v, int field) {
    return gtk_editable_get_text(GTK_EDITABLE(v->edit->entries[field]));
}
void bs_edit_test_neon(BinaryView *v) { gtk_drop_down_set_selected(GTK_DROP_DOWN(v->edit->material), 3); }
bool bs_edit_test_idle(BinaryView *v) { return v && v->edit && !bs_binary_pending() && !gtk_widget_get_visible(v->edit->note); }
void bs_edit_test_orbit(BinaryView *v) { bs_motion_begin(&v->motion); bs_motion_offset(&v->motion, 60, 25); }
static void place_resized(GtkDrawingArea *area, int w, int h, gpointer data) {
    (void)area; (void)w; (void)h;
    if (bs_picture) ((BinaryView *)data)->marker_dirty = true; // Blood then asks for the size.
}
static void place_watch(BinaryView *v) {
    if (g_object_get_data(G_OBJECT(v->canvas), "resized")) return;
    g_signal_connect(v->canvas, "resize", G_CALLBACK(place_resized), v);
    g_object_set_data(G_OBJECT(v->canvas), "resized", v);
}
// The size for the picture of a large place: the one of its view, up to the
// number of points that turn smoothly.
void bs_binary_picture_size(int *w, int *h);
void bs_binary_picture_size(int *w, int *h) {
    BinaryView *v = bs_binary_current();
    int wide = v ? gtk_widget_get_width(v->canvas) : 0, high = v ? gtk_widget_get_height(v->canvas) : 0;
    if (v) place_watch(v);
    if (wide < 16 || high < 16) { wide = 960; high = 720; }
    double k = fmin(1, sqrt(960.0 * 720.0 / ((double)wide * high)));
    bs_picture_w = *w = (int)(wide * k);
    bs_picture_h = *h = (int)(high * k);
}
// The same place in full, made by another program (full_view.h).
void bs_binary_full(cairo_surface_t *picture);
void bs_binary_full(cairo_surface_t *picture) {
    if (bs_picture) cairo_surface_destroy(bs_picture);
    bs_picture = picture ? cairo_surface_reference(picture) : NULL;
    bs_fill = 1;
    BinaryView *v = bs_binary_current();
    if (v) gtk_widget_queue_draw(v->canvas);
}
// The view as it is on the screen, for the full picture.
void bs_binary_full_size(int *w, int *h, int *scale);
void bs_binary_full_size(int *w, int *h, int *scale) {
    BinaryView *v = bs_binary_current();
    *w = v ? gtk_widget_get_width(v->canvas) : 0;
    *h = v ? gtk_widget_get_height(v->canvas) : 0;
    if (!v) return;
    *scale = gtk_widget_get_scale_factor(v->canvas);
    place_watch(v);
}
// Blood then makes the faces and the picture again.
void bs_binary_full_changed(void);
void bs_binary_full_changed(void) {
    BinaryView *v = bs_binary_current();
    if (v) v->marker_dirty = true;
}
// The picture fills the view, edges included.
bool bs_edit_test_filled(BinaryView *v) {
    double w = gtk_widget_get_width(v->canvas), h = gtk_widget_get_height(v->canvas);
    return bs_picture && fabs(cairo_image_surface_get_width(bs_picture) / (double)cairo_image_surface_get_height(bs_picture) - w / h) < 0.01;
}
// The picture of a large place is there, and a click on its start finds it.
bool bs_edit_test_hit(BinaryView *v, double x, double y, const char *name) {
    if (!v || !bs_picture) return false;
    uint64_t hit = bs_binary_pick((const BsBinaryFace *)v->faces->data, v->faces->len,
                                  bs_binary_fit(640, 480), x, y, v->styles, v->rows->len);
    return hit < v->rows->len && !strcmp(((BinaryRow *)g_ptr_array_index(v->rows, hit))->name, name);
}
bool bs_edit_test_dense(BinaryView *v) { return bs_edit_test_hit(v, 320, 268, "Start"); }
double bs_edit_test_view(BinaryView *v) {
    double sum = 0;
    for (guint i = 0; i < v->faces->len; ++i)
        for (int k = 0; k < 8; ++k) sum += g_array_index(v->faces, BsBinaryFace, i).xy[k];
    return sum;
}

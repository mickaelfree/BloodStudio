// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <gtk/gtk.h>

GtkWidget *bs_account_button(GtkWindow *owner, GtkWidget *icon);
void bs_open_account(void);
gboolean bs_account_visible(void);
void bs_account_close(void);

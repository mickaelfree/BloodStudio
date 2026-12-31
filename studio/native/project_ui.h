// SPDX-License-Identifier: GPL-3.0-only
// Shared by the window, the binary view and the Roblox dialogs.
#pragma once
#include <gtk/gtk.h>
#include <stdbool.h>
#include <stdint.h>

// Kinds from BS_RUN_PULL up may talk to Roblox. project.blood uses the same numbers.
enum { BS_RUN_OPEN = 1, BS_RUN_EDIT, BS_RUN_SYNC, BS_RUN_REVIEW, BS_RUN_PULL, BS_RUN_DRAFT, BS_RUN_LIVE, BS_RUN_ASSETS };

bool bs_run_studio(int32_t kind, const char *const *args, const char *root, const char *key);
void bs_command(int32_t kind);
void bs_close_binary(void);
void bs_project_view(bool on);
bool bs_code_shown(void);
void bs_code_focus(void);

// publish.c
bool bs_place_ok(const char *text);
bool bs_key_ok(const char *text);
void bs_forget(char *secret);

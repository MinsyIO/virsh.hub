#pragma once

#include <adwaita.h>

#include "application/virshhub-application.h"

G_BEGIN_DECLS

#define VIRSHHUB_TYPE_WINDOW (virshhub_window_get_type ())
G_DECLARE_FINAL_TYPE (VirshHubWindow, virshhub_window, VIRSHHUB, WINDOW, AdwApplicationWindow)

VirshHubWindow *virshhub_window_new (VirshHubApplication *app);

G_END_DECLS

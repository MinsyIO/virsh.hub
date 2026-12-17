#pragma once

#include <adwaita.h>

G_BEGIN_DECLS

#define VIRSHHUB_TYPE_SIDEBAR (virshhub_sidebar_get_type ())
G_DECLARE_FINAL_TYPE (VirshHubSidebar, virshhub_sidebar, VIRSHHUB, SIDEBAR, AdwBin)

VirshHubSidebar *virshhub_sidebar_new              (GListModel      *domains_model);
void             virshhub_sidebar_select_default   (VirshHubSidebar *self);

G_END_DECLS

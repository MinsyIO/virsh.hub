#pragma once

#include <gio/gio.h>
#include <glib-object.h>

G_BEGIN_DECLS

#define VIRSHHUB_TYPE_CONNECTION_MANAGER (virshhub_connection_manager_get_type ())
G_DECLARE_FINAL_TYPE (VirshHubConnectionManager,
                      virshhub_connection_manager,
                      VIRSHHUB,
                      CONNECTION_MANAGER,
                      GObject)

VirshHubConnectionManager *virshhub_connection_manager_new          (void);
GListModel                *virshhub_connection_manager_get_domains  (VirshHubConnectionManager *self);
void                       virshhub_connection_manager_connect      (VirshHubConnectionManager *self,
                                                                     const char                *uri);
void                       virshhub_connection_manager_disconnect   (VirshHubConnectionManager *self);

G_END_DECLS

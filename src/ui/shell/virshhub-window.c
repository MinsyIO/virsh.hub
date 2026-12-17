#include "ui/shell/virshhub-window.h"
#include "core/connections/virshhub-connection-manager.h"
#include "ui/shell/virshhub-sidebar.h"
#include "ui/shell/virshhub-workspace.h"

struct _VirshHubWindow
{
  AdwApplicationWindow parent_instance;

  VirshHubConnectionManager *connections;
  VirshHubSidebar           *sidebar;
  VirshHubWorkspace         *workspace;
};

G_DEFINE_FINAL_TYPE (VirshHubWindow, virshhub_window, ADW_TYPE_APPLICATION_WINDOW)

static void
on_page_selected (VirshHubSidebar *sidebar,
                  const char      *page_id,
                  const char      *page_title,
                  gpointer         user_data)
{
  (void) sidebar;
  VirshHubWindow *self = VIRSHHUB_WINDOW (user_data);
  virshhub_workspace_select_page (self->workspace, page_id, page_title);
}

static void
on_connect_requested (VirshHubSidebar *sidebar, gpointer user_data)
{
  (void) sidebar;
  VirshHubWindow *self = VIRSHHUB_WINDOW (user_data);
  const char *uri = g_getenv ("VIRSHHUB_URI");
  if (uri == NULL || uri[0] == '\0')
    uri = "qemu:///system";

  virshhub_connection_manager_connect (self->connections, uri);
}

static void
on_connection_status_changed (VirshHubConnectionManager *manager,
                              const char                *status,
                              gpointer                   user_data)
{
  (void) manager;
  VirshHubWindow *self = VIRSHHUB_WINDOW (user_data);
  virshhub_workspace_set_subtitle (self->workspace, status);
}

static void
virshhub_window_dispose (GObject *object)
{
  VirshHubWindow *self = VIRSHHUB_WINDOW (object);
  g_clear_object (&self->connections);
  G_OBJECT_CLASS (virshhub_window_parent_class)->dispose (object);
}

static void
virshhub_window_init (VirshHubWindow *self)
{
  self->connections = virshhub_connection_manager_new ();
  g_signal_connect (self->connections,
                    "status-changed",
                    G_CALLBACK (on_connection_status_changed),
                    self);

  gtk_window_set_title (GTK_WINDOW (self), "virsh.hub");
  gtk_window_set_default_size (GTK_WINDOW (self), 1360, 860);

  AdwNavigationSplitView *split_view =
      ADW_NAVIGATION_SPLIT_VIEW (adw_navigation_split_view_new ());
  adw_navigation_split_view_set_min_sidebar_width (split_view, 240.0);
  adw_navigation_split_view_set_max_sidebar_width (split_view, 280.0);

  GListModel *domains = virshhub_connection_manager_get_domains (self->connections);
  self->sidebar = virshhub_sidebar_new (domains);
  g_signal_connect (self->sidebar, "page-selected", G_CALLBACK (on_page_selected), self);
  g_signal_connect (self->sidebar, "connect-requested", G_CALLBACK (on_connect_requested), self);

  self->workspace = virshhub_workspace_new ();

  AdwNavigationPage *sidebar_page =
      adw_navigation_page_new (GTK_WIDGET (self->sidebar), "virsh.hub");
  AdwNavigationPage *content_page =
      adw_navigation_page_new (GTK_WIDGET (self->workspace), "Workspace");

  adw_navigation_split_view_set_sidebar (split_view, sidebar_page);
  adw_navigation_split_view_set_content (split_view, content_page);
  adw_application_window_set_content (ADW_APPLICATION_WINDOW (self), GTK_WIDGET (split_view));

  virshhub_sidebar_select_default (self->sidebar);
}

static void
virshhub_window_class_init (VirshHubWindowClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  object_class->dispose = virshhub_window_dispose;
}

VirshHubWindow *
virshhub_window_new (VirshHubApplication *app)
{
  return g_object_new (VIRSHHUB_TYPE_WINDOW,
                       "application", app,
                       NULL);
}

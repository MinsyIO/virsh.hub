#include "ui/shell/virshhub-workspace.h"
#include "ui/shell/virshhub-navigation.h"

struct _VirshHubWorkspace
{
  AdwBin parent_instance;

  GtkStack       *stack;
  AdwWindowTitle *header_title;
};

G_DEFINE_FINAL_TYPE (VirshHubWorkspace, virshhub_workspace, ADW_TYPE_BIN)

static void
add_placeholder_pages (GtkStack              *stack,
                       const VirshHubNavItem *items,
                       size_t                 count,
                       const char            *description)
{
  for (size_t i = 0; i < count; i++)
    {
      GtkWidget *status = adw_status_page_new ();
      adw_status_page_set_icon_name (ADW_STATUS_PAGE (status), items[i].icon_name);
      adw_status_page_set_title (ADW_STATUS_PAGE (status), items[i].title);
      adw_status_page_set_description (ADW_STATUS_PAGE (status), description);
      gtk_stack_add_named (stack, status, items[i].id);
    }
}

static void
virshhub_workspace_init (VirshHubWorkspace *self)
{
  AdwToolbarView *toolbar_view = ADW_TOOLBAR_VIEW (adw_toolbar_view_new ());
  AdwHeaderBar *header_bar = ADW_HEADER_BAR (adw_header_bar_new ());

  self->header_title = ADW_WINDOW_TITLE (adw_window_title_new ("Summary", "No host connected"));
  adw_header_bar_set_title_widget (header_bar, GTK_WIDGET (self->header_title));
  adw_toolbar_view_add_top_bar (toolbar_view, GTK_WIDGET (header_bar));

  self->stack = GTK_STACK (gtk_stack_new ());
  gtk_stack_set_transition_type (self->stack, GTK_STACK_TRANSITION_TYPE_CROSSFADE);

  size_t host_count = 0;
  const VirshHubNavItem *host_items = virshhub_navigation_get_host_items (&host_count);
  add_placeholder_pages (self->stack,
                         host_items,
                         host_count,
                         "Connect a local or remote hypervisor to populate this workspace.");

  size_t vm_count = 0;
  const VirshHubNavItem *vm_items = virshhub_navigation_get_vm_items (&vm_count);
  add_placeholder_pages (self->stack,
                         vm_items,
                         vm_count,
                         "Select a virtual machine to inspect and configure.");

  adw_toolbar_view_set_content (toolbar_view, GTK_WIDGET (self->stack));
  adw_bin_set_child (ADW_BIN (self), GTK_WIDGET (toolbar_view));
}

static void
virshhub_workspace_class_init (VirshHubWorkspaceClass *klass)
{
}

VirshHubWorkspace *
virshhub_workspace_new (void)
{
  return g_object_new (VIRSHHUB_TYPE_WORKSPACE, NULL);
}

void
virshhub_workspace_select_page (VirshHubWorkspace *self,
                                const char        *page_id,
                                const char        *page_title)
{
  g_return_if_fail (VIRSHHUB_IS_WORKSPACE (self));

  if (page_id != NULL)
    gtk_stack_set_visible_child_name (self->stack, page_id);

  if (page_title != NULL)
    adw_window_title_set_title (self->header_title, page_title);
}

void
virshhub_workspace_set_subtitle (VirshHubWorkspace *self,
                                 const char        *subtitle)
{
  g_return_if_fail (VIRSHHUB_IS_WORKSPACE (self));
  adw_window_title_set_subtitle (self->header_title, subtitle != NULL ? subtitle : "");
}

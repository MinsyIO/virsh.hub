#include "ui/shell/virshhub-sidebar.h"
#include "core/models/virshhub-domain.h"
#include "ui/shell/virshhub-navigation.h"

struct _VirshHubSidebar
{
  AdwBin parent_instance;

  GtkListBox  *host_nav_list;
  GtkListBox  *vm_nav_list;
  GtkDropDown *domain_dropdown;
};

enum
{
  SIGNAL_PAGE_SELECTED,
  SIGNAL_CONNECT_REQUESTED,
  N_SIGNALS,
};

static guint signals[N_SIGNALS];

G_DEFINE_FINAL_TYPE (VirshHubSidebar, virshhub_sidebar, ADW_TYPE_BIN)

static void
on_domain_factory_setup (GtkSignalListItemFactory *factory,
                         GtkListItem              *list_item,
                         gpointer                  user_data)
{
  (void) factory;
  (void) user_data;
  GtkWidget *label = gtk_label_new (NULL);
  gtk_label_set_xalign (GTK_LABEL (label), 0.0f);
  gtk_list_item_set_child (list_item, label);
}

static void
on_domain_factory_bind (GtkSignalListItemFactory *factory,
                        GtkListItem              *list_item,
                        gpointer                  user_data)
{
  (void) factory;
  (void) user_data;
  GtkWidget *label = gtk_list_item_get_child (list_item);
  VirshHubDomain *domain = gtk_list_item_get_item (list_item);
  if (VIRSHHUB_IS_DOMAIN (domain))
    gtk_label_set_text (GTK_LABEL (label), virshhub_domain_get_name (domain));
}

static GtkWidget *
create_nav_row (const VirshHubNavItem *item)
{
  GtkWidget *row = gtk_list_box_row_new ();
  GtkWidget *box = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 10);
  GtkWidget *icon = gtk_image_new_from_icon_name (item->icon_name);
  GtkWidget *label = gtk_label_new (item->title);

  gtk_widget_set_margin_top (box, 6);
  gtk_widget_set_margin_bottom (box, 6);
  gtk_widget_set_margin_start (box, 8);
  gtk_widget_set_margin_end (box, 8);
  gtk_label_set_xalign (GTK_LABEL (label), 0.0f);
  gtk_box_append (GTK_BOX (box), icon);
  gtk_box_append (GTK_BOX (box), label);
  gtk_list_box_row_set_child (GTK_LIST_BOX_ROW (row), box);
  g_object_set_data (G_OBJECT (row), "page-id", (gpointer) item->id);
  g_object_set_data (G_OBJECT (row), "page-title", (gpointer) item->title);
  return row;
}

static GtkWidget *
create_section_label (const char *text)
{
  GtkWidget *label = gtk_label_new (text);
  gtk_label_set_xalign (GTK_LABEL (label), 0.0f);
  gtk_widget_add_css_class (label, "caption-heading");
  gtk_widget_add_css_class (label, "dim-label");
  gtk_widget_set_margin_top (label, 12);
  gtk_widget_set_margin_bottom (label, 4);
  gtk_widget_set_margin_start (label, 10);
  return label;
}

static void
on_nav_row_selected (GtkListBox    *box,
                     GtkListBoxRow *row,
                     gpointer       user_data)
{
  VirshHubSidebar *self = VIRSHHUB_SIDEBAR (user_data);
  if (row == NULL)
    return;

  if (box == self->host_nav_list)
    gtk_list_box_unselect_all (self->vm_nav_list);
  else
    gtk_list_box_unselect_all (self->host_nav_list);

  const char *page_id = g_object_get_data (G_OBJECT (row), "page-id");
  const char *page_title = g_object_get_data (G_OBJECT (row), "page-title");
  g_signal_emit (self, signals[SIGNAL_PAGE_SELECTED], 0, page_id, page_title);
}

static void
on_connect_button_clicked (GtkButton *button, gpointer user_data)
{
  (void) button;
  VirshHubSidebar *self = VIRSHHUB_SIDEBAR (user_data);
  g_signal_emit (self, signals[SIGNAL_CONNECT_REQUESTED], 0);
}

static void
virshhub_sidebar_init (VirshHubSidebar *self)
{
  AdwToolbarView *toolbar_view = ADW_TOOLBAR_VIEW (adw_toolbar_view_new ());
  AdwHeaderBar *header_bar = ADW_HEADER_BAR (adw_header_bar_new ());

  adw_header_bar_set_title_widget (header_bar, adw_window_title_new ("virsh.hub", NULL));
  GtkWidget *connect_button =
      gtk_button_new_from_icon_name ("network-transmit-receive-symbolic");
  gtk_widget_set_tooltip_text (connect_button, "Connect to Hypervisor");
  g_signal_connect (connect_button, "clicked", G_CALLBACK (on_connect_button_clicked), self);
  adw_header_bar_pack_end (header_bar, connect_button);
  adw_toolbar_view_add_top_bar (toolbar_view, GTK_WIDGET (header_bar));

  GtkWidget *scrolled = gtk_scrolled_window_new ();
  GtkWidget *content_box = gtk_box_new (GTK_ORIENTATION_VERTICAL, 4);
  gtk_widget_set_margin_start (content_box, 8);
  gtk_widget_set_margin_end (content_box, 8);
  gtk_widget_set_margin_bottom (content_box, 12);

  gtk_box_append (GTK_BOX (content_box), create_section_label ("HOST"));
  self->host_nav_list = GTK_LIST_BOX (gtk_list_box_new ());
  gtk_widget_add_css_class (GTK_WIDGET (self->host_nav_list), "navigation-sidebar");
  g_signal_connect (self->host_nav_list, "row-selected", G_CALLBACK (on_nav_row_selected), self);

  size_t host_count = 0;
  const VirshHubNavItem *host_items = virshhub_navigation_get_host_items (&host_count);
  for (size_t i = 0; i < host_count; i++)
    gtk_list_box_append (self->host_nav_list, create_nav_row (&host_items[i]));
  gtk_box_append (GTK_BOX (content_box), GTK_WIDGET (self->host_nav_list));

  gtk_box_append (GTK_BOX (content_box), create_section_label ("VIRTUAL MACHINES"));
  GtkListItemFactory *factory = gtk_signal_list_item_factory_new ();
  g_signal_connect (factory, "setup", G_CALLBACK (on_domain_factory_setup), NULL);
  g_signal_connect (factory, "bind", G_CALLBACK (on_domain_factory_bind), NULL);

  self->domain_dropdown = GTK_DROP_DOWN (gtk_drop_down_new (NULL, NULL));
  gtk_drop_down_set_factory (self->domain_dropdown, factory);
  g_object_unref (factory);
  gtk_widget_set_margin_start (GTK_WIDGET (self->domain_dropdown), 6);
  gtk_widget_set_margin_end (GTK_WIDGET (self->domain_dropdown), 6);
  gtk_widget_set_margin_bottom (GTK_WIDGET (self->domain_dropdown), 4);
  gtk_box_append (GTK_BOX (content_box), GTK_WIDGET (self->domain_dropdown));

  self->vm_nav_list = GTK_LIST_BOX (gtk_list_box_new ());
  gtk_widget_add_css_class (GTK_WIDGET (self->vm_nav_list), "navigation-sidebar");
  g_signal_connect (self->vm_nav_list, "row-selected", G_CALLBACK (on_nav_row_selected), self);

  size_t vm_count = 0;
  const VirshHubNavItem *vm_items = virshhub_navigation_get_vm_items (&vm_count);
  for (size_t i = 0; i < vm_count; i++)
    gtk_list_box_append (self->vm_nav_list, create_nav_row (&vm_items[i]));
  gtk_box_append (GTK_BOX (content_box), GTK_WIDGET (self->vm_nav_list));

  gtk_scrolled_window_set_child (GTK_SCROLLED_WINDOW (scrolled), content_box);
  adw_toolbar_view_set_content (toolbar_view, scrolled);
  adw_bin_set_child (ADW_BIN (self), GTK_WIDGET (toolbar_view));
}

static void
virshhub_sidebar_class_init (VirshHubSidebarClass *klass)
{
  signals[SIGNAL_PAGE_SELECTED] =
      g_signal_new ("page-selected",
                    G_TYPE_FROM_CLASS (klass),
                    G_SIGNAL_RUN_LAST,
                    0,
                    NULL,
                    NULL,
                    NULL,
                    G_TYPE_NONE,
                    2,
                    G_TYPE_STRING,
                    G_TYPE_STRING);

  signals[SIGNAL_CONNECT_REQUESTED] =
      g_signal_new ("connect-requested",
                    G_TYPE_FROM_CLASS (klass),
                    G_SIGNAL_RUN_LAST,
                    0,
                    NULL,
                    NULL,
                    NULL,
                    G_TYPE_NONE,
                    0);
}

VirshHubSidebar *
virshhub_sidebar_new (GListModel *domains_model)
{
  VirshHubSidebar *self = g_object_new (VIRSHHUB_TYPE_SIDEBAR, NULL);
  gtk_drop_down_set_model (self->domain_dropdown, domains_model);
  return self;
}

void
virshhub_sidebar_select_default (VirshHubSidebar *self)
{
  g_return_if_fail (VIRSHHUB_IS_SIDEBAR (self));
  gtk_list_box_select_row (self->host_nav_list,
                           gtk_list_box_get_row_at_index (self->host_nav_list, 0));
}

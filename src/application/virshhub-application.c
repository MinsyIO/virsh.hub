#include "application/virshhub-application.h"
#include "ui/shell/virshhub-window.h"
#include "virtualization/libvirt/virshhub-libvirt-events.h"

struct _VirshHubApplication
{
  AdwApplication parent_instance;
};

G_DEFINE_FINAL_TYPE (VirshHubApplication, virshhub_application, ADW_TYPE_APPLICATION)

static void
virshhub_application_activate (GApplication *app)
{
  GtkWindow *window = gtk_application_get_active_window (GTK_APPLICATION (app));

  if (window == NULL)
    window = GTK_WINDOW (virshhub_window_new (VIRSHHUB_APPLICATION (app)));

  gtk_window_present (window);
}

static void
virshhub_application_shutdown (GApplication *app)
{
  virshhub_libvirt_events_stop ();
  G_APPLICATION_CLASS (virshhub_application_parent_class)->shutdown (app);
}

static void
virshhub_application_class_init (VirshHubApplicationClass *klass)
{
  GApplicationClass *app_class = G_APPLICATION_CLASS (klass);
  app_class->activate = virshhub_application_activate;
  app_class->shutdown = virshhub_application_shutdown;
}

static void
virshhub_application_init (VirshHubApplication *self)
{
}

VirshHubApplication *
virshhub_application_new (void)
{
  return g_object_new (VIRSHHUB_TYPE_APPLICATION,
                       "application-id", "io.minsy.VirshHub",
                       "flags", G_APPLICATION_DEFAULT_FLAGS,
                       NULL);
}

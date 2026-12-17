#include "virtualization/libvirt/virshhub-libvirt-events.h"

#include <libvirt/libvirt.h>

static GMutex   g_event_lock;
static GThread *g_event_thread = NULL;
static gint     g_event_running = 0;

static void
wakeup_timer_cb (int timer, void *opaque)
{
  (void) timer;
  (void) opaque;
}

static gpointer
event_loop_thread (gpointer data)
{
  (void) data;
  const int timer_id = virEventAddTimeout (250, wakeup_timer_cb, NULL, NULL);

  while (g_atomic_int_get (&g_event_running) != 0)
    {
      if (virEventRunDefaultImpl () < 0)
        g_usleep (50000);
    }

  if (timer_id >= 0)
    virEventRemoveTimeout (timer_id);

  return NULL;
}

void
virshhub_libvirt_events_start (void)
{
  g_mutex_lock (&g_event_lock);
  if (g_event_thread == NULL && virEventRegisterDefaultImpl () == 0)
    {
      g_atomic_int_set (&g_event_running, 1);
      g_event_thread = g_thread_new ("virshhub-libvirt-ev", event_loop_thread, NULL);
    }
  g_mutex_unlock (&g_event_lock);
}

void
virshhub_libvirt_events_stop (void)
{
  g_mutex_lock (&g_event_lock);
  GThread *thread = g_event_thread;
  g_event_thread = NULL;
  g_atomic_int_set (&g_event_running, 0);
  g_mutex_unlock (&g_event_lock);

  if (thread != NULL)
    g_thread_join (thread);
}

#include "virtualization/libvirt/virshhub-libvirt-client.h"
#include "virtualization/libvirt/virshhub-libvirt-events.h"

#include <libvirt/libvirt.h>
#include <libvirt/virterror.h>

struct _VirshHubLibvirtClient
{
  GObject parent_instance;

  GMutex        lock;
  virConnectPtr conn;
  char         *uri;
  uint64_t      generation;
};

G_DEFINE_FINAL_TYPE (VirshHubLibvirtClient, virshhub_libvirt_client, G_TYPE_OBJECT)

void
virshhub_domain_summary_free (VirshHubDomainSummary *summary)
{
  if (summary == NULL)
    return;

  g_free (summary->name);
  g_free (summary->uuid);
  g_free (summary);
}

static void
virshhub_libvirt_client_dispose (GObject *object)
{
  VirshHubLibvirtClient *self = VIRSHHUB_LIBVIRT_CLIENT (object);
  virshhub_libvirt_client_disconnect (self);
  G_OBJECT_CLASS (virshhub_libvirt_client_parent_class)->dispose (object);
}

static void
virshhub_libvirt_client_finalize (GObject *object)
{
  VirshHubLibvirtClient *self = VIRSHHUB_LIBVIRT_CLIENT (object);
  g_mutex_clear (&self->lock);
  g_clear_pointer (&self->uri, g_free);
  G_OBJECT_CLASS (virshhub_libvirt_client_parent_class)->finalize (object);
}

static void
virshhub_libvirt_client_class_init (VirshHubLibvirtClientClass *klass)
{
  GObjectClass *obj_class = G_OBJECT_CLASS (klass);
  obj_class->dispose = virshhub_libvirt_client_dispose;
  obj_class->finalize = virshhub_libvirt_client_finalize;
}

static void
virshhub_libvirt_client_init (VirshHubLibvirtClient *self)
{
  g_mutex_init (&self->lock);
  virshhub_libvirt_events_start ();
}

VirshHubLibvirtClient *
virshhub_libvirt_client_new (void)
{
  return g_object_new (VIRSHHUB_TYPE_LIBVIRT_CLIENT, NULL);
}

void
virshhub_libvirt_client_disconnect (VirshHubLibvirtClient *self)
{
  g_return_if_fail (VIRSHHUB_IS_LIBVIRT_CLIENT (self));

  g_mutex_lock (&self->lock);
  self->generation++;
  if (self->conn != NULL)
    {
      virConnectClose (self->conn);
      self->conn = NULL;
    }

  g_clear_pointer (&self->uri, g_free);
  g_mutex_unlock (&self->lock);
}

char *
virshhub_libvirt_client_dup_uri (VirshHubLibvirtClient *self)
{
  g_return_val_if_fail (VIRSHHUB_IS_LIBVIRT_CLIENT (self), NULL);

  g_mutex_lock (&self->lock);
  char *copy = g_strdup (self->uri);
  g_mutex_unlock (&self->lock);
  return copy;
}

typedef struct
{
  char     *uri;
  uint64_t  generation;
} ConnectRequest;

static void
connect_request_free (ConnectRequest *req)
{
  g_free (req->uri);
  g_free (req);
}

static void
connect_worker (GTask        *task,
                gpointer      source_object,
                gpointer      task_data,
                GCancellable *cancellable)
{
  VirshHubLibvirtClient *self = VIRSHHUB_LIBVIRT_CLIENT (source_object);
  ConnectRequest *req = task_data;

  if (g_cancellable_is_cancelled (cancellable))
    {
      g_task_return_new_error (task, G_IO_ERROR, G_IO_ERROR_CANCELLED, "Connection cancelled.");
      return;
    }

  virConnectPtr conn = virConnectOpen (req->uri);
  if (conn == NULL)
    {
      virErrorPtr verr = virGetLastError ();
      g_task_return_new_error (task,
                               G_IO_ERROR,
                               G_IO_ERROR_FAILED,
                               "Failed to connect to %s: %s",
                               req->uri,
                               verr != NULL && verr->message != NULL ? verr->message : "unknown error");
      return;
    }

  g_mutex_lock (&self->lock);
  if (self->generation != req->generation || g_cancellable_is_cancelled (cancellable))
    {
      g_mutex_unlock (&self->lock);
      virConnectClose (conn);
      g_task_return_new_error (task, G_IO_ERROR, G_IO_ERROR_CANCELLED, "Stale connection discarded.");
      return;
    }

  if (self->conn != NULL)
    virConnectClose (self->conn);

  self->conn = conn;
  g_free (self->uri);
  self->uri = g_strdup (req->uri);
  g_mutex_unlock (&self->lock);

  g_task_return_boolean (task, TRUE);
}

void
virshhub_libvirt_client_connect_async (VirshHubLibvirtClient *self,
                                      const char           *uri,
                                      GCancellable         *cancellable,
                                      GAsyncReadyCallback   callback,
                                      gpointer              user_data)
{
  g_return_if_fail (VIRSHHUB_IS_LIBVIRT_CLIENT (self));
  g_return_if_fail (uri != NULL && uri[0] != '\0');

  g_mutex_lock (&self->lock);
  self->generation++;
  const uint64_t gen = self->generation;
  g_mutex_unlock (&self->lock);

  ConnectRequest *req = g_new0 (ConnectRequest, 1);
  req->uri = g_strdup (uri);
  req->generation = gen;

  g_autoptr (GTask) task = g_task_new (self, cancellable, callback, user_data);
  g_task_set_task_data (task, req, (GDestroyNotify) connect_request_free);
  g_task_run_in_thread (task, connect_worker);
}

bool
virshhub_libvirt_client_connect_finish (VirshHubLibvirtClient  *self,
                                       GAsyncResult          *result,
                                       GError               **error)
{
  g_return_val_if_fail (VIRSHHUB_IS_LIBVIRT_CLIENT (self), false);
  return g_task_propagate_boolean (G_TASK (result), error);
}

static void
list_domains_worker (GTask        *task,
                     gpointer      source_object,
                     gpointer      task_data,
                     GCancellable *cancellable)
{
  VirshHubLibvirtClient *self = VIRSHHUB_LIBVIRT_CLIENT (source_object);
  const uint64_t expected_gen = *(uint64_t *) task_data;

  g_mutex_lock (&self->lock);
  if (self->generation != expected_gen || self->conn == NULL)
    {
      g_mutex_unlock (&self->lock);
      g_task_return_new_error (task, G_IO_ERROR, G_IO_ERROR_NOT_CONNECTED, "Not connected.");
      return;
    }

  virConnectPtr conn = self->conn;
  virConnectRef (conn);
  g_mutex_unlock (&self->lock);

  virDomainPtr *domains = NULL;
  const int count = virConnectListAllDomains (conn, &domains, 0);
  if (count < 0)
    {
      virConnectClose (conn);
      g_task_return_new_error (task, G_IO_ERROR, G_IO_ERROR_FAILED, "Failed to list domains.");
      return;
    }

  GPtrArray *list = g_ptr_array_new_with_free_func ((GDestroyNotify) virshhub_domain_summary_free);
  const bool cancelled = g_cancellable_is_cancelled (cancellable);

  for (int i = 0; i < count; i++)
    {
      if (!cancelled && !g_cancellable_is_cancelled (cancellable))
        {
          VirshHubDomainSummary *item = g_new0 (VirshHubDomainSummary, 1);
          item->name = g_strdup (virDomainGetName (domains[i]));
          char uuid_str[VIR_UUID_STRING_BUFLEN] = { 0 };
          if (virDomainGetUUIDString (domains[i], uuid_str) == 0)
            item->uuid = g_strdup (uuid_str);

          int state = 0;
          int reason = 0;
          if (virDomainGetState (domains[i], &state, &reason, 0) == 0)
            item->state = state;

          item->active = virDomainIsActive (domains[i]) == 1;
          g_ptr_array_add (list, item);
        }

      virDomainFree (domains[i]);
    }

  free (domains);
  virConnectClose (conn);

  g_mutex_lock (&self->lock);
  const bool stale = (self->generation != expected_gen);
  g_mutex_unlock (&self->lock);

  if (stale || g_cancellable_is_cancelled (cancellable))
    {
      g_ptr_array_unref (list);
      g_task_return_new_error (task, G_IO_ERROR, G_IO_ERROR_CANCELLED, "Stale domain list discarded.");
      return;
    }

  g_task_return_pointer (task, list, (GDestroyNotify) g_ptr_array_unref);
}

void
virshhub_libvirt_client_list_domains_async (VirshHubLibvirtClient *self,
                                           GCancellable         *cancellable,
                                           GAsyncReadyCallback   callback,
                                           gpointer              user_data)
{
  g_return_if_fail (VIRSHHUB_IS_LIBVIRT_CLIENT (self));

  g_mutex_lock (&self->lock);
  uint64_t *gen_ptr = g_new (uint64_t, 1);
  *gen_ptr = self->generation;
  g_mutex_unlock (&self->lock);

  g_autoptr (GTask) task = g_task_new (self, cancellable, callback, user_data);
  g_task_set_task_data (task, gen_ptr, g_free);
  g_task_run_in_thread (task, list_domains_worker);
}

GPtrArray *
virshhub_libvirt_client_list_domains_finish (VirshHubLibvirtClient  *self,
                                            GAsyncResult          *result,
                                            GError               **error)
{
  g_return_val_if_fail (VIRSHHUB_IS_LIBVIRT_CLIENT (self), NULL);
  return g_task_propagate_pointer (G_TASK (result), error);
}

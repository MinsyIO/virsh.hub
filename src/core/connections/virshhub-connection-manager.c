#include "core/connections/virshhub-connection-manager.h"
#include "core/models/virshhub-domain.h"
#include "virtualization/libvirt/virshhub-libvirt-client.h"

struct _VirshHubConnectionManager
{
  GObject parent_instance;

  VirshHubLibvirtClient *client;
  GListStore            *domains;
  GCancellable          *active_cancellable;
  uint64_t               generation;
};

enum
{
  SIGNAL_STATUS_CHANGED,
  N_SIGNALS,
};

static guint signals[N_SIGNALS];

G_DEFINE_FINAL_TYPE (VirshHubConnectionManager, virshhub_connection_manager, G_TYPE_OBJECT)

typedef struct
{
  GWeakRef manager_ref;
  uint64_t generation;
} OperationContext;

static OperationContext *
operation_context_new (VirshHubConnectionManager *self, uint64_t generation)
{
  OperationContext *ctx = g_new0 (OperationContext, 1);
  g_weak_ref_init (&ctx->manager_ref, self);
  ctx->generation = generation;
  return ctx;
}

static void
operation_context_free (OperationContext *ctx)
{
  g_weak_ref_clear (&ctx->manager_ref);
  g_free (ctx);
}

static void
emit_status (VirshHubConnectionManager *self, const char *status)
{
  g_signal_emit (self, signals[SIGNAL_STATUS_CHANGED], 0, status);
}

static void
on_domains_listed (GObject      *source,
                   GAsyncResult *result,
                   gpointer      user_data)
{
  OperationContext *ctx = user_data;
  g_autoptr (VirshHubConnectionManager) self = g_weak_ref_get (&ctx->manager_ref);
  const uint64_t expected_gen = ctx->generation;
  operation_context_free (ctx);

  g_autoptr (GError) error = NULL;
  g_autoptr (GPtrArray) listed =
      virshhub_libvirt_client_list_domains_finish (VIRSHHUB_LIBVIRT_CLIENT (source),
                                                   result,
                                                   &error);

  if (self == NULL || self->generation != expected_gen)
    return;

  if (error != NULL)
    {
      emit_status (self, error->message);
      return;
    }

  g_list_store_remove_all (self->domains);
  for (guint i = 0; i < listed->len; i++)
    {
      const VirshHubDomainSummary *summary = g_ptr_array_index (listed, i);
      g_autoptr (VirshHubDomain) domain =
          virshhub_domain_new (summary->name, summary->uuid, summary->state, summary->active);
      g_list_store_append (self->domains, domain);
    }
}

static void
on_connected (GObject      *source,
              GAsyncResult *result,
              gpointer      user_data)
{
  OperationContext *ctx = user_data;
  g_autoptr (VirshHubConnectionManager) self = g_weak_ref_get (&ctx->manager_ref);
  const uint64_t expected_gen = ctx->generation;
  operation_context_free (ctx);

  g_autoptr (GError) error = NULL;
  const bool connected =
      virshhub_libvirt_client_connect_finish (VIRSHHUB_LIBVIRT_CLIENT (source),
                                              result,
                                              &error);

  if (self == NULL || self->generation != expected_gen)
    return;

  if (!connected)
    {
      emit_status (self, error != NULL ? error->message : "Connection failed");
      return;
    }

  g_autofree char *uri = virshhub_libvirt_client_dup_uri (self->client);
  emit_status (self, uri != NULL ? uri : "Connected");
  virshhub_libvirt_client_list_domains_async (self->client,
                                              self->active_cancellable,
                                              on_domains_listed,
                                              operation_context_new (self, expected_gen));
}

static void
virshhub_connection_manager_dispose (GObject *object)
{
  VirshHubConnectionManager *self = VIRSHHUB_CONNECTION_MANAGER (object);
  virshhub_connection_manager_disconnect (self);
  g_clear_object (&self->domains);
  g_clear_object (&self->client);
  G_OBJECT_CLASS (virshhub_connection_manager_parent_class)->dispose (object);
}

static void
virshhub_connection_manager_class_init (VirshHubConnectionManagerClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  object_class->dispose = virshhub_connection_manager_dispose;

  signals[SIGNAL_STATUS_CHANGED] =
      g_signal_new ("status-changed",
                    G_TYPE_FROM_CLASS (klass),
                    G_SIGNAL_RUN_LAST,
                    0,
                    NULL,
                    NULL,
                    NULL,
                    G_TYPE_NONE,
                    1,
                    G_TYPE_STRING);
}

static void
virshhub_connection_manager_init (VirshHubConnectionManager *self)
{
  self->client = virshhub_libvirt_client_new ();
  self->domains = g_list_store_new (VIRSHHUB_TYPE_DOMAIN);
}

VirshHubConnectionManager *
virshhub_connection_manager_new (void)
{
  return g_object_new (VIRSHHUB_TYPE_CONNECTION_MANAGER, NULL);
}

GListModel *
virshhub_connection_manager_get_domains (VirshHubConnectionManager *self)
{
  g_return_val_if_fail (VIRSHHUB_IS_CONNECTION_MANAGER (self), NULL);
  return G_LIST_MODEL (self->domains);
}

void
virshhub_connection_manager_connect (VirshHubConnectionManager *self, const char *uri)
{
  g_return_if_fail (VIRSHHUB_IS_CONNECTION_MANAGER (self));
  g_return_if_fail (uri != NULL && uri[0] != '\0');

  if (self->active_cancellable != NULL)
    g_cancellable_cancel (self->active_cancellable);

  g_clear_object (&self->active_cancellable);
  self->active_cancellable = g_cancellable_new ();
  self->generation++;

  g_list_store_remove_all (self->domains);
  emit_status (self, "Connecting…");
  virshhub_libvirt_client_connect_async (self->client,
                                         uri,
                                         self->active_cancellable,
                                         on_connected,
                                         operation_context_new (self, self->generation));
}

void
virshhub_connection_manager_disconnect (VirshHubConnectionManager *self)
{
  g_return_if_fail (VIRSHHUB_IS_CONNECTION_MANAGER (self));

  if (self->active_cancellable != NULL)
    g_cancellable_cancel (self->active_cancellable);

  g_clear_object (&self->active_cancellable);
  self->generation++;
  if (self->client != NULL)
    virshhub_libvirt_client_disconnect (self->client);

  if (self->domains != NULL)
    g_list_store_remove_all (self->domains);
}

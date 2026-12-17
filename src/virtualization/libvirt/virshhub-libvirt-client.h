#pragma once

#include <gio/gio.h>
#include <glib-object.h>
#include <stdbool.h>
#include <stdint.h>

G_BEGIN_DECLS

#define VIRSHHUB_TYPE_LIBVIRT_CLIENT (virshhub_libvirt_client_get_type ())
G_DECLARE_FINAL_TYPE (VirshHubLibvirtClient, virshhub_libvirt_client, VIRSHHUB, LIBVIRT_CLIENT, GObject)

typedef struct
{
  char *name;
  char *uuid;
  int   state;
  bool  active;
} VirshHubDomainSummary;

void virshhub_domain_summary_free (VirshHubDomainSummary *summary);

VirshHubLibvirtClient *virshhub_libvirt_client_new                 (void);
void                  virshhub_libvirt_client_connect_async       (VirshHubLibvirtClient *self,
                                                                  const char           *uri,
                                                                  GCancellable         *cancellable,
                                                                  GAsyncReadyCallback   callback,
                                                                  gpointer              user_data);
bool                  virshhub_libvirt_client_connect_finish      (VirshHubLibvirtClient *self,
                                                                  GAsyncResult         *result,
                                                                  GError              **error);
void                  virshhub_libvirt_client_list_domains_async  (VirshHubLibvirtClient *self,
                                                                  GCancellable         *cancellable,
                                                                  GAsyncReadyCallback   callback,
                                                                  gpointer              user_data);
GPtrArray            *virshhub_libvirt_client_list_domains_finish (VirshHubLibvirtClient *self,
                                                                  GAsyncResult         *result,
                                                                  GError              **error);
void                  virshhub_libvirt_client_disconnect          (VirshHubLibvirtClient *self);
char                 *virshhub_libvirt_client_dup_uri             (VirshHubLibvirtClient *self);

G_END_DECLS

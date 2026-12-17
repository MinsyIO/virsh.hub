#pragma once

#include <glib.h>

G_BEGIN_DECLS

typedef struct
{
  GPtrArray *video_models;
  GPtrArray *tpm_models;
  GPtrArray *tpm_backends;
  GPtrArray *firmware_paths;
} VirshHubDomainCapabilities;

void                       virshhub_domain_capabilities_free  (VirshHubDomainCapabilities  *caps);
VirshHubDomainCapabilities *virshhub_domain_capabilities_parse (const char                 *xml_text,
                                                              GError                    **error);

G_DEFINE_AUTOPTR_CLEANUP_FUNC (VirshHubDomainCapabilities, virshhub_domain_capabilities_free)

G_END_DECLS

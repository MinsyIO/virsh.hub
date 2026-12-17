#pragma once

#include <glib.h>
#include <stdbool.h>
#include <stdint.h>

G_BEGIN_DECLS

typedef struct
{
  char     *protocol;
  uint16_t  port;
  char     *listen;
  bool      spice_disable_compression;
  char     *video_model;
  uint32_t  vram_kib;
} VirshHubVirtualDisplaySpec;

char *virshhub_domain_config_set_uuid            (const char                       *xml_text,
                                                 const char                       *new_uuid,
                                                 GError                          **error);
char *virshhub_domain_config_set_virtual_display (const char                       *xml_text,
                                                 const VirshHubVirtualDisplaySpec  *spec,
                                                 GError                          **error);

G_END_DECLS

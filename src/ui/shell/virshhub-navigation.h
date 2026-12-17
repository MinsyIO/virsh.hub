#pragma once

#include <stddef.h>

G_BEGIN_DECLS

typedef struct
{
  const char *id;
  const char *title;
  const char *icon_name;
} VirshHubNavItem;

const VirshHubNavItem *virshhub_navigation_get_host_items (size_t *out_count);
const VirshHubNavItem *virshhub_navigation_get_vm_items   (size_t *out_count);

G_END_DECLS

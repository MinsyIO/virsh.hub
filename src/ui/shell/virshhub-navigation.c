#include <glib.h>

#include "ui/shell/virshhub-navigation.h"

static const VirshHubNavItem HOST_NAV_ITEMS[] = {
  { "host-summary",  "Summary",          "computer-symbolic" },
  { "host-hardware", "Hardware",         "drive-harddisk-symbolic" },
  { "host-buses",    "Buses",            "network-wired-symbolic" },
  { "host-sensors",  "Sensors",          "utilities-system-monitor-symbolic" },
  { "host-storage",  "Storage Pools",    "drive-multidisk-symbolic" },
  { "host-networks", "Virtual Networks", "network-workgroup-symbolic" },
};

static const VirshHubNavItem VM_NAV_ITEMS[] = {
  { "vm-overview",   "Overview",         "computer-symbolic" },
  { "vm-devices",    "Devices",          "applications-system-symbolic" },
  { "vm-allocation", "Allocation",       "preferences-system-symbolic" },
  { "vm-drives",     "Drives",           "drive-harddisk-symbolic" },
  { "vm-network",    "Network",          "network-wired-symbolic" },
  { "vm-firmware",   "Boot & Firmware",  "system-run-symbolic" },
  { "vm-identity",   "Identity",         "dialog-information-symbolic" },
  { "vm-tpm",        "TPM & Features",   "security-high-symbolic" },
  { "vm-snapshots",  "Snapshots",        "document-save-symbolic" },
  { "vm-xml",        "XML",              "text-x-generic-symbolic" },
};

const VirshHubNavItem *
virshhub_navigation_get_host_items (size_t *out_count)
{
  if (out_count != NULL)
    *out_count = G_N_ELEMENTS (HOST_NAV_ITEMS);
  return HOST_NAV_ITEMS;
}

const VirshHubNavItem *
virshhub_navigation_get_vm_items (size_t *out_count)
{
  if (out_count != NULL)
    *out_count = G_N_ELEMENTS (VM_NAV_ITEMS);
  return VM_NAV_ITEMS;
}

#pragma once

#include <glib.h>
#include <stdbool.h>

G_BEGIN_DECLS

typedef enum
{
  VIRSHHUB_SUPPORT_UNKNOWN = 0,
  VIRSHHUB_SUPPORT_SUPPORTED,
  VIRSHHUB_SUPPORT_UNSUPPORTED,
} VirshHubSupportState;

typedef enum
{
  VIRSHHUB_RUNTIME_UNKNOWN = 0,
  VIRSHHUB_RUNTIME_ACTIVE,
  VIRSHHUB_RUNTIME_INACTIVE,
} VirshHubRuntimeState;

typedef enum
{
  VIRSHHUB_AVAILABILITY_UNKNOWN = 0,
  VIRSHHUB_AVAILABILITY_AVAILABLE,
  VIRSHHUB_AVAILABILITY_UNAVAILABLE,
  VIRSHHUB_AVAILABILITY_NOT_APPLICABLE,
} VirshHubAvailabilityState;

typedef enum
{
  VIRSHHUB_PERMISSION_UNKNOWN = 0,
  VIRSHHUB_PERMISSION_AUTHORIZED,
  VIRSHHUB_PERMISSION_REQUIRED,
} VirshHubPermissionState;

typedef enum
{
  VIRSHHUB_FRESHNESS_UNKNOWN = 0,
  VIRSHHUB_FRESHNESS_CURRENT,
  VIRSHHUB_FRESHNESS_STALE,
} VirshHubFreshnessState;

typedef struct
{
  VirshHubSupportState      support;
  bool                     configured;
  VirshHubRuntimeState      runtime;
  VirshHubAvailabilityState availability;
  VirshHubPermissionState   permission;
  VirshHubFreshnessState    freshness;
  bool                     editable;
} VirshHubCapabilityStatus;

G_END_DECLS

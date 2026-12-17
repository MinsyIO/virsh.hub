#pragma once

#include <glib.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

G_BEGIN_DECLS

typedef struct
{
  int64_t ts_us;
  double  value;
  bool    valid;
} VirshHubSample;

typedef struct
{
  double current;
  double minimum;
  double maximum;
  double average;
  size_t valid_count;
  size_t total_count;
  bool   has_current;
} VirshHubTelemetryStats;

typedef struct _VirshHubRingBuffer VirshHubRingBuffer;

VirshHubRingBuffer *virshhub_ring_buffer_new          (size_t                   capacity);
void               virshhub_ring_buffer_free         (VirshHubRingBuffer       *self);
void               virshhub_ring_buffer_clear        (VirshHubRingBuffer       *self);
void               virshhub_ring_buffer_push         (VirshHubRingBuffer       *self,
                                                     int64_t                  ts_us,
                                                     double                   value,
                                                     bool                     valid);
bool               virshhub_ring_buffer_get_stats    (const VirshHubRingBuffer *self,
                                                     VirshHubTelemetryStats   *out_stats);
size_t             virshhub_ring_buffer_copy_samples (const VirshHubRingBuffer *self,
                                                     VirshHubSample           *out_buf,
                                                     size_t                   max_samples);

G_DEFINE_AUTOPTR_CLEANUP_FUNC (VirshHubRingBuffer, virshhub_ring_buffer_free)

G_END_DECLS

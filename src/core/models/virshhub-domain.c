#include "core/models/virshhub-domain.h"

struct _VirshHubDomain
{
  GObject parent_instance;

  char *name;
  char *uuid;
  int   state;
  bool  active;
};

G_DEFINE_FINAL_TYPE (VirshHubDomain, virshhub_domain, G_TYPE_OBJECT)

static void
virshhub_domain_finalize (GObject *object)
{
  VirshHubDomain *self = VIRSHHUB_DOMAIN (object);
  g_clear_pointer (&self->name, g_free);
  g_clear_pointer (&self->uuid, g_free);
  G_OBJECT_CLASS (virshhub_domain_parent_class)->finalize (object);
}

static void
virshhub_domain_class_init (VirshHubDomainClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  object_class->finalize = virshhub_domain_finalize;
}

static void
virshhub_domain_init (VirshHubDomain *self)
{
}

VirshHubDomain *
virshhub_domain_new (const char *name,
                     const char *uuid,
                     int         state,
                     bool        active)
{
  VirshHubDomain *self = g_object_new (VIRSHHUB_TYPE_DOMAIN, NULL);
  self->name = g_strdup (name != NULL ? name : "(unnamed)");
  self->uuid = g_strdup (uuid != NULL ? uuid : "");
  self->state = state;
  self->active = active;
  return self;
}

const char *
virshhub_domain_get_name (VirshHubDomain *self)
{
  g_return_val_if_fail (VIRSHHUB_IS_DOMAIN (self), NULL);
  return self->name;
}

const char *
virshhub_domain_get_uuid (VirshHubDomain *self)
{
  g_return_val_if_fail (VIRSHHUB_IS_DOMAIN (self), NULL);
  return self->uuid;
}

int
virshhub_domain_get_state (VirshHubDomain *self)
{
  g_return_val_if_fail (VIRSHHUB_IS_DOMAIN (self), 0);
  return self->state;
}

bool
virshhub_domain_is_active (VirshHubDomain *self)
{
  g_return_val_if_fail (VIRSHHUB_IS_DOMAIN (self), false);
  return self->active;
}

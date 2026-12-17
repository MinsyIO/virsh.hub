#pragma once

#include <glib-object.h>
#include <stdbool.h>

G_BEGIN_DECLS

#define VIRSHHUB_TYPE_DOMAIN (virshhub_domain_get_type ())
G_DECLARE_FINAL_TYPE (VirshHubDomain, virshhub_domain, VIRSHHUB, DOMAIN, GObject)

VirshHubDomain *virshhub_domain_new        (const char     *name,
                                            const char     *uuid,
                                            int             state,
                                            bool            active);
const char     *virshhub_domain_get_name   (VirshHubDomain *self);
const char     *virshhub_domain_get_uuid   (VirshHubDomain *self);
int             virshhub_domain_get_state  (VirshHubDomain *self);
bool            virshhub_domain_is_active  (VirshHubDomain *self);

G_END_DECLS

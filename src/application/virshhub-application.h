#pragma once

#include <adwaita.h>

G_BEGIN_DECLS

#define VIRSHHUB_TYPE_APPLICATION (virshhub_application_get_type ())
G_DECLARE_FINAL_TYPE (VirshHubApplication, virshhub_application, VIRSHHUB, APPLICATION, AdwApplication)

VirshHubApplication *virshhub_application_new (void);

G_END_DECLS

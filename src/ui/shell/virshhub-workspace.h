#pragma once

#include <adwaita.h>

G_BEGIN_DECLS

#define VIRSHHUB_TYPE_WORKSPACE (virshhub_workspace_get_type ())
G_DECLARE_FINAL_TYPE (VirshHubWorkspace, virshhub_workspace, VIRSHHUB, WORKSPACE, AdwBin)

VirshHubWorkspace *virshhub_workspace_new          (void);
void               virshhub_workspace_select_page  (VirshHubWorkspace *self,
                                                    const char        *page_id,
                                                    const char        *page_title);
void               virshhub_workspace_set_subtitle (VirshHubWorkspace *self,
                                                    const char        *subtitle);

G_END_DECLS

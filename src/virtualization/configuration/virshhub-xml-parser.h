#pragma once

#include <glib.h>
#include <libxml/tree.h>

G_BEGIN_DECLS

xmlDocPtr  virshhub_xml_parse_strict (const char  *xml_text,
                                     const char  *expected_root,
                                     GError     **error);
char      *virshhub_xml_serialize    (xmlDocPtr    doc);
xmlNodePtr virshhub_xml_find_child   (xmlNodePtr   parent,
                                     const char  *name);

G_END_DECLS

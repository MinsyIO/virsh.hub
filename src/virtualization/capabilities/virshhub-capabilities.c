#include "virtualization/capabilities/virshhub-capabilities.h"
#include "virtualization/configuration/virshhub-xml-parser.h"

#include <stdbool.h>

void
virshhub_domain_capabilities_free (VirshHubDomainCapabilities *caps)
{
  if (caps == NULL)
    return;

  g_clear_pointer (&caps->video_models, g_ptr_array_unref);
  g_clear_pointer (&caps->tpm_models, g_ptr_array_unref);
  g_clear_pointer (&caps->tpm_backends, g_ptr_array_unref);
  g_clear_pointer (&caps->firmware_paths, g_ptr_array_unref);
  g_free (caps);
}

static void
collect_enum_values (xmlNodePtr parent, const char *enum_name, GPtrArray *dest)
{
  if (parent == NULL)
    return;

  for (xmlNodePtr cur = parent->children; cur != NULL; cur = cur->next)
    {
      if (cur->type != XML_ELEMENT_NODE || xmlStrcmp (cur->name, BAD_CAST "enum") != 0)
        continue;

      xmlChar *name = xmlGetProp (cur, BAD_CAST "name");
      const bool match = (name != NULL && xmlStrcmp (name, BAD_CAST enum_name) == 0);
      if (name != NULL)
        xmlFree (name);

      if (!match)
        continue;

      for (xmlNodePtr val = cur->children; val != NULL; val = val->next)
        {
          if (val->type != XML_ELEMENT_NODE || xmlStrcmp (val->name, BAD_CAST "value") != 0)
            continue;

          xmlChar *txt = xmlNodeGetContent (val);
          if (txt != NULL && txt[0] != '\0')
            g_ptr_array_add (dest, g_strdup ((const char *) txt));

          if (txt != NULL)
            xmlFree (txt);
        }
    }
}

VirshHubDomainCapabilities *
virshhub_domain_capabilities_parse (const char *xml_text, GError **error)
{
  xmlDocPtr doc = virshhub_xml_parse_strict (xml_text, "domainCapabilities", error);
  if (doc == NULL)
    return NULL;

  VirshHubDomainCapabilities *caps = g_new0 (VirshHubDomainCapabilities, 1);
  caps->video_models = g_ptr_array_new_with_free_func (g_free);
  caps->tpm_models = g_ptr_array_new_with_free_func (g_free);
  caps->tpm_backends = g_ptr_array_new_with_free_func (g_free);
  caps->firmware_paths = g_ptr_array_new_with_free_func (g_free);

  xmlNodePtr root = xmlDocGetRootElement (doc);
  xmlNodePtr os_el = virshhub_xml_find_child (root, "os");
  xmlNodePtr loader_el = virshhub_xml_find_child (os_el, "loader");
  if (loader_el != NULL)
    {
      for (xmlNodePtr val = loader_el->children; val != NULL; val = val->next)
        {
          if (val->type != XML_ELEMENT_NODE || xmlStrcmp (val->name, BAD_CAST "value") != 0)
            continue;

          xmlChar *txt = xmlNodeGetContent (val);
          if (txt != NULL && txt[0] != '\0')
            g_ptr_array_add (caps->firmware_paths, g_strdup ((const char *) txt));

          if (txt != NULL)
            xmlFree (txt);
        }
    }

  xmlNodePtr devs = virshhub_xml_find_child (root, "devices");
  if (devs != NULL)
    {
      collect_enum_values (virshhub_xml_find_child (devs, "video"), "modelType", caps->video_models);
      xmlNodePtr tpm = virshhub_xml_find_child (devs, "tpm");
      collect_enum_values (tpm, "model", caps->tpm_models);
      collect_enum_values (tpm, "backendModel", caps->tpm_backends);
    }

  xmlFreeDoc (doc);
  return caps;
}

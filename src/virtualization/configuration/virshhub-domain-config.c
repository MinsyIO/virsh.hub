#include "virtualization/configuration/virshhub-domain-config.h"
#include "virtualization/configuration/virshhub-xml-parser.h"

static xmlNodePtr
find_primary_graphics (xmlNodePtr devices)
{
  for (xmlNodePtr node = devices->children; node != NULL; node = node->next)
    {
      if (node->type != XML_ELEMENT_NODE || xmlStrcmp (node->name, BAD_CAST "graphics") != 0)
        continue;

      xmlChar *type_attr = xmlGetProp (node, BAD_CAST "type");
      const bool matches =
          type_attr != NULL
          && (xmlStrcmp (type_attr, BAD_CAST "vnc") == 0
              || xmlStrcmp (type_attr, BAD_CAST "spice") == 0);
      if (type_attr != NULL)
        xmlFree (type_attr);

      if (matches)
        return node;
    }

  return NULL;
}

static xmlNodePtr
find_primary_video (xmlNodePtr devices)
{
  xmlNodePtr first_video = NULL;

  for (xmlNodePtr node = devices->children; node != NULL; node = node->next)
    {
      if (node->type != XML_ELEMENT_NODE || xmlStrcmp (node->name, BAD_CAST "video") != 0)
        continue;

      if (first_video == NULL)
        first_video = node;

      xmlNodePtr model_element = virshhub_xml_find_child (node, "model");
      if (model_element == NULL)
        continue;

      xmlChar *primary_attr = xmlGetProp (model_element, BAD_CAST "primary");
      const bool is_primary =
          primary_attr != NULL && xmlStrcmp (primary_attr, BAD_CAST "yes") == 0;
      if (primary_attr != NULL)
        xmlFree (primary_attr);

      if (is_primary)
        return node;
    }

  return first_video;
}

char *
virshhub_domain_config_set_uuid (const char  *xml_text,
                                 const char  *new_uuid,
                                 GError     **error)
{
  xmlDocPtr doc = virshhub_xml_parse_strict (xml_text, "domain", error);
  if (doc == NULL)
    return NULL;

  xmlNodePtr root = xmlDocGetRootElement (doc);
  xmlNodePtr uuid_node = virshhub_xml_find_child (root, "uuid");
  if (uuid_node == NULL)
    uuid_node = xmlNewChild (root, NULL, BAD_CAST "uuid", NULL);

  xmlNodeSetContent (uuid_node, BAD_CAST new_uuid);
  char *result = virshhub_xml_serialize (doc);
  xmlFreeDoc (doc);
  return result;
}

char *
virshhub_domain_config_set_virtual_display (const char                       *xml_text,
                                            const VirshHubVirtualDisplaySpec *spec,
                                            GError                          **error)
{
  g_return_val_if_fail (spec != NULL, NULL);

  xmlDocPtr doc = virshhub_xml_parse_strict (xml_text, "domain", error);
  if (doc == NULL)
    return NULL;

  xmlNodePtr root = xmlDocGetRootElement (doc);
  xmlNodePtr devices = virshhub_xml_find_child (root, "devices");
  if (devices == NULL)
    devices = xmlNewChild (root, NULL, BAD_CAST "devices", NULL);

  xmlNodePtr primary_graphics = find_primary_graphics (devices);
  const bool enable_protocol =
      spec->protocol != NULL
      && (g_ascii_strcasecmp (spec->protocol, "vnc") == 0
          || g_ascii_strcasecmp (spec->protocol, "spice") == 0);

  if (enable_protocol)
    {
      if (primary_graphics == NULL)
        primary_graphics = xmlNewChild (devices, NULL, BAD_CAST "graphics", NULL);

      g_autofree char *protocol_lowercase = g_ascii_strdown (spec->protocol, -1);
      g_autofree char *port_string = g_strdup_printf ("%u", (unsigned) spec->port);
      const char *listen_address = (spec->listen != NULL && spec->listen[0] != '\0')
                                       ? spec->listen
                                       : "127.0.0.1";

      xmlSetProp (primary_graphics, BAD_CAST "type", BAD_CAST protocol_lowercase);
      xmlSetProp (primary_graphics, BAD_CAST "port", BAD_CAST port_string);
      xmlSetProp (primary_graphics, BAD_CAST "autoport", BAD_CAST "no");
      xmlSetProp (primary_graphics, BAD_CAST "listen", BAD_CAST listen_address);

      if (g_strcmp0 (protocol_lowercase, "spice") == 0)
        {
          xmlNodePtr image_element = virshhub_xml_find_child (primary_graphics, "image");
          if (spec->spice_disable_compression)
            {
              if (image_element == NULL)
                image_element = xmlNewChild (primary_graphics, NULL, BAD_CAST "image", NULL);
              xmlSetProp (image_element, BAD_CAST "compression", BAD_CAST "off");
            }
          else if (image_element != NULL)
            {
              xmlUnlinkNode (image_element);
              xmlFreeNode (image_element);
            }
        }
    }
  else if (primary_graphics != NULL)
    {
      xmlUnlinkNode (primary_graphics);
      xmlFreeNode (primary_graphics);
    }

  xmlNodePtr primary_video = find_primary_video (devices);
  const bool has_model =
      spec->video_model != NULL
      && spec->video_model[0] != '\0'
      && g_ascii_strcasecmp (spec->video_model, "none") != 0;

  if (has_model)
    {
      if (primary_video == NULL)
        primary_video = xmlNewChild (devices, NULL, BAD_CAST "video", NULL);

      xmlNodePtr model_element = virshhub_xml_find_child (primary_video, "model");
      if (model_element == NULL)
        model_element = xmlNewChild (primary_video, NULL, BAD_CAST "model", NULL);

      g_autofree char *vram_string =
          g_strdup_printf ("%u", spec->vram_kib > 0 ? spec->vram_kib : 16384u);
      xmlSetProp (model_element, BAD_CAST "type", BAD_CAST spec->video_model);
      xmlSetProp (model_element, BAD_CAST "vram", BAD_CAST vram_string);
      xmlSetProp (model_element, BAD_CAST "primary", BAD_CAST "yes");
    }
  else if (enable_protocol)
    {
      if (primary_video == NULL)
        primary_video = xmlNewChild (devices, NULL, BAD_CAST "video", NULL);

      xmlNodePtr model_element = virshhub_xml_find_child (primary_video, "model");
      if (model_element == NULL)
        model_element = xmlNewChild (primary_video, NULL, BAD_CAST "model", NULL);

      xmlSetProp (model_element, BAD_CAST "type", BAD_CAST "none");
    }

  char *result = virshhub_xml_serialize (doc);
  xmlFreeDoc (doc);
  return result;
}

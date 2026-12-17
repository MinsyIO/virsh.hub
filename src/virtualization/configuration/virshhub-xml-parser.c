#include "virtualization/configuration/virshhub-xml-parser.h"

#include <gio/gio.h>
#include <libxml/parser.h>
#include <string.h>

xmlDocPtr
virshhub_xml_parse_strict (const char  *xml_text,
                          const char  *expected_root,
                          GError     **error)
{
  if (xml_text == NULL || xml_text[0] == '\0')
    {
      g_set_error (error, G_IO_ERROR, G_IO_ERROR_INVALID_DATA, "XML input is empty.");
      return NULL;
    }

  const int opts = XML_PARSE_NONET | XML_PARSE_NOERROR | XML_PARSE_NOWARNING;
  xmlDocPtr doc = xmlReadMemory (xml_text, (int) strlen (xml_text), NULL, "UTF-8", opts);
  if (doc == NULL)
    {
      g_set_error (error, G_IO_ERROR, G_IO_ERROR_INVALID_DATA, "Malformed XML document.");
      return NULL;
    }

  xmlNodePtr root = xmlDocGetRootElement (doc);
  if (root == NULL || root->name == NULL
      || (expected_root != NULL && xmlStrcmp (root->name, BAD_CAST expected_root) != 0))
    {
      xmlFreeDoc (doc);
      g_set_error (error,
                   G_IO_ERROR,
                   G_IO_ERROR_INVALID_DATA,
                   "Expected root element <%s>.",
                   expected_root != NULL ? expected_root : "domain");
      return NULL;
    }

  return doc;
}

char *
virshhub_xml_serialize (xmlDocPtr doc)
{
  xmlChar *buf = NULL;
  int len = 0;

  xmlDocDumpMemoryEnc (doc, &buf, &len, "UTF-8");
  if (buf == NULL)
    return NULL;

  char *out = g_strndup ((const char *) buf, (gsize) len);
  xmlFree (buf);
  return out;
}

xmlNodePtr
virshhub_xml_find_child (xmlNodePtr parent, const char *name)
{
  if (parent == NULL || name == NULL)
    return NULL;

  for (xmlNodePtr cur = parent->children; cur != NULL; cur = cur->next)
    {
      if (cur->type == XML_ELEMENT_NODE && xmlStrcmp (cur->name, BAD_CAST name) == 0)
        return cur;
    }

  return NULL;
}

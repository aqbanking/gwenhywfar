

#ifdef HAVE_CONFIG_H
# include <config.h>
#endif

#include <gwenhywfar/buffer.h>
#include <gwenhywfar/gwentime.h>
#include <gwenhywfar/xml.h>
#include <gwenhywfar/xmlctx.h>
#include <gwenhywfar/base64.h>
#include <gwenhywfar/debug.h>
#include <gwenhywfar/padd.h>
#include <gwenhywfar/cgui.h>
#include <gwenhywfar/directory.h>
#include <gwenhywfar/list.h>
#include <gwenhywfar/pathmanager.h>
#include <gwenhywfar/gwendate.h>
#include <gwenhywfar/syncio.h>
#include <gwenhywfar/json.h>
#include <gwenhywfar/json_read.h>
#include <gwenhywfar/json_dump.h>
#include <errno.h>
#include "gwenhywfar.h"



int check1()
{
  const char *testString="01234567890123456789";
  int rv;
  GWEN_BUFFER *buf1;
  GWEN_BUFFER *buf2;
  const char *p1, *p2;
  int i;
  int len;

  fprintf(stderr, "Check 1 ...");

  buf1=GWEN_Buffer_new(0, 256, 0, 1);
  rv=GWEN_Base64_Encode((const unsigned char *)testString,
                        strlen(testString),
                        buf1, 0);
  if (rv) {
    fprintf(stderr, "FAILED: Could not encode.\n");
    return 2;
  }

  buf2=GWEN_Buffer_new(0, 256, 0, 1);
  rv=GWEN_Base64_Decode((const unsigned char *)GWEN_Buffer_GetStart(buf1), 0,
                        buf2);
  if (rv) {
    fprintf(stderr, "FAILED: Could not decode.\n");
    return 2;
  }

  p1=testString;
  len=strlen(testString);
  p2=GWEN_Buffer_GetStart(buf2);
  if (GWEN_Buffer_GetUsedBytes(buf2)!=len) {
    fprintf(stderr, "Data differs in size\n");
    return 3;
  }
  rv=0;
  for (i=0; i<len; i++) {
    if (p1[i]!=p2[i]) {
      fprintf(stderr, "Buffer1:\n%s\n", testString);
      fprintf(stderr, "Buffer2:\n");
      GWEN_Buffer_Dump(buf2, 2);

      fprintf(stderr, "Differ at %d (%04x)\n", i, i);
      rv=-1;
    }
  }

  if (rv) {
    fprintf(stderr, "Data differs in content\n");
    return 3;
  }

  fprintf(stderr, "PASSED.\n");

  GWEN_Buffer_free(buf2);
  GWEN_Buffer_free(buf1);

  return 0;
}



int test_gui(GWEN_UNUSED int test_with_interaction)
{
#if 0
  char buffer[50];
  int rv;
  GWEN_GUI *gui = GWEN_Gui_CGui_new();

  /* Set the static GUI object */
  assert(gui);
  GWEN_Gui_SetGui(gui);
  GWEN_Gui_AddFlags(gui, GWEN_GUI_FLAGS_NONINTERACTIVE);

  rv = GWEN_Gui_ShowBox(0,
                        "This is a ShowBox test title",
                        "This is a ShowBox test.",
                        0);
  printf("GWEN_Gui_ShowBox: rv=%d\n", rv);
  GWEN_Gui_HideBox(rv);
  printf("GWEN_Gui_HideBox called.\n\n");

  if (test_with_interaction) {
    rv = GWEN_Gui_InputBox(0,
                           "This is a InputBox test title",
                           "Just enter something.",
                           buffer,
                           1, 40,
                           0);
    printf("GWEN_Gui_InputBox: rv=%d, result=\"%s\"\n\n",
           rv, buffer);

    rv = GWEN_Gui_MessageBox(0,
                             "Third test title, this time MessageBox",
                             "Just press the first or second button.",
                             "First button.", "Second button", NULL,
                             0);
    printf("GWEN_Gui_MessageBox: rv=%d; button=%s\n", rv,
           (rv == 1 ? "first" : (rv == 2 ? "second" : "unknown")));
  }

  GWEN_Gui_free(gui);
#endif
  return 0;
}



#ifndef MAX_PATH
# define MAX_PATH 200
#endif
int check_directory()
{
  char tmpdir[MAX_PATH];
  GWEN_DIRECTORY *dir;
  int rv;

  GWEN_Directory_GetTmpDirectory(tmpdir, MAX_PATH);
  printf("GWEN_Directory_GetTmpDirectory returns \"%s\" as tmp directory\n",
         tmpdir);

  dir = GWEN_Directory_new();
  rv = GWEN_Directory_Open(dir, tmpdir);
  if (rv) {
    /* error */
    printf("Error on GWEN_Directory_Open(\"%s\"): errno=%d: %s\n",
           tmpdir, errno, strerror(errno));
  }
  else {
    rv = GWEN_Directory_Close(dir);
  }
  GWEN_Directory_free(dir);
  return rv;
}

#define ASSERT(expr) if (!(expr)) \
 { printf("FAILED assertion in " __FILE__ ": %d: " #expr "\n", \
    __LINE__); return -1; }
int check_list()
{
  const char *e1 = "one", *e2 = "two", *e3 = "three";
  GWEN_LIST *list;
  GWEN_LIST_ITERATOR *iter;

  list = GWEN_List_new();
  ASSERT(GWEN_List_GetSize(list) == 0);
  GWEN_List_PushBack(list, (void *) e2);
  ASSERT(GWEN_List_GetSize(list) == 1);
  GWEN_List_PushBack(list, (void *) e3);
  ASSERT(GWEN_List_GetSize(list) == 2);
  GWEN_List_PushFront(list, (void *) e1);
  ASSERT(GWEN_List_GetSize(list) == 3);
  ASSERT(GWEN_List_GetFront(list) == e1);
  ASSERT(GWEN_List_GetBack(list) == e3);

  GWEN_List_Remove(list, e2);
  ASSERT(GWEN_List_GetSize(list) == 2);
  ASSERT(GWEN_List_GetFront(list) == e1);
  ASSERT(GWEN_List_GetBack(list) == e3);

  GWEN_List_PopBack(list);
  ASSERT(GWEN_List_GetSize(list) == 1);
  ASSERT(GWEN_List_GetFront(list) == e1);
  ASSERT(GWEN_List_GetBack(list) == e1);

  GWEN_List_PushBack(list, (void *) e2);
  ASSERT(GWEN_List_GetSize(list) == 2);
  ASSERT(GWEN_List_GetFront(list) == e1);
  ASSERT(GWEN_List_GetBack(list) == e2);

  iter = GWEN_List_First(list);
  ASSERT(GWEN_ListIterator_Data(iter) == e1);
  ASSERT(GWEN_ListIterator_Next(iter) == e2);
  ASSERT(GWEN_ListIterator_Data(iter) == e2);

  ASSERT(GWEN_ListIterator_Previous(iter) == e1);
  GWEN_List_Erase(list, iter);
  ASSERT(GWEN_List_GetSize(list) == 1);
  ASSERT(GWEN_List_GetFront(list) == e2);
  ASSERT(GWEN_List_GetBack(list) == e2);

  GWEN_List_Clear(list);
  ASSERT(GWEN_List_GetSize(list) == 0);

  GWEN_List_free(list);
  GWEN_ListIterator_free(iter);
  printf("check_list: All tests passed.\n");
  return 0;
}

int check_constlist()
{
  const char *e1 = "one", *e2 = "two", *e3 = "three";
  GWEN_CONSTLIST *list;
  GWEN_CONSTLIST_ITERATOR *iter;

  list = GWEN_ConstList_new();
  ASSERT(GWEN_ConstList_GetSize(list) == 0);
  GWEN_ConstList_PushBack(list, e2);
  ASSERT(GWEN_ConstList_GetSize(list) == 1);
  GWEN_ConstList_PushBack(list, e3);
  ASSERT(GWEN_ConstList_GetSize(list) == 2);
  GWEN_ConstList_PushFront(list, e1);
  ASSERT(GWEN_ConstList_GetSize(list) == 3);
  ASSERT(GWEN_ConstList_GetFront(list) == e1);
  ASSERT(GWEN_ConstList_GetBack(list) == e3);

  GWEN_ConstList_PopBack(list);
  ASSERT(GWEN_ConstList_GetSize(list) == 2);
  ASSERT(GWEN_ConstList_GetFront(list) == e1);
  ASSERT(GWEN_ConstList_GetBack(list) == e2);

  GWEN_ConstList_PushBack(list, e3);
  ASSERT(GWEN_ConstList_GetSize(list) == 3);
  ASSERT(GWEN_ConstList_GetFront(list) == e1);
  ASSERT(GWEN_ConstList_GetBack(list) == e3);

  iter = GWEN_ConstList_First(list);
  ASSERT(GWEN_ConstListIterator_Data(iter) == e1);
  ASSERT(GWEN_ConstListIterator_Next(iter) == e2);
  ASSERT(GWEN_ConstListIterator_Data(iter) == e2);

  ASSERT(GWEN_ConstListIterator_Previous(iter) == e1);

  GWEN_ConstList_Clear(list);
  ASSERT(GWEN_ConstList_GetSize(list) == 0);

  GWEN_ConstList_free(list);
  GWEN_ConstListIterator_free(iter);
  printf("check_constlist: All tests passed.\n");
  return 0;
}

static int check_xml_and_time_bounds(void)
{
  const char nulDataXml[]="<doc>ab\0cd</doc>";
  const char nulAttrXml[]="<doc a=\"x\0y\"/>";
  const char nulCommentXml[]="<doc><!--a\0b--></doc>";
  const char nulTagWsXml[]="< \0doc/>";
  const char nulEndTagXml[]="<doc></d\0oc>";
  const char nulEndWsXml[]="<doc></doc \0>";
  const char nulAttrWsXml[]="<doc \0a=\"1\"/>";
  const char nulDeclXml[]="<!\0doc>";
  const char nulDeclDashXml[]="<!-\0doc>";
  const char nulPiXml[]="<?xml?\0>";
  const char emptyEncXml[]="<?xml version=\"1.0\" encoding=\"\"?><doc/>";
  const char bareEncXml[]="<?xml version=\"1.0\" encoding?><doc/>";
  const char nsXml[]="<root><:bare :attr=\"1\"/><ns:tag ns:attr=\"2\"/></root>";
  GWEN_XMLNODE *doc;
  GWEN_XMLNODE *root;
  GWEN_XMLNODE *node;
  GWEN_XML_CONTEXT *ctx;
  GWEN_BUFFER *deepXml;
  GWEN_TIME *ti;
  int i;

  /* Embedded NUL bytes in XML data/attr/comment must fail cleanly without OOB read */
  doc=GWEN_XMLNode_fromString(nulDataXml, (int)(sizeof(nulDataXml)-1), GWEN_XML_FLAGS_DEFAULT);
  ASSERT(doc==NULL);
  doc=GWEN_XMLNode_fromString(nulAttrXml, (int)(sizeof(nulAttrXml)-1), GWEN_XML_FLAGS_DEFAULT);
  ASSERT(doc==NULL);
  doc=GWEN_XMLNode_fromString(nulCommentXml, (int)(sizeof(nulCommentXml)-1), GWEN_XML_FLAGS_DEFAULT);
  ASSERT(doc==NULL);
  doc=GWEN_XMLNode_fromString(nulTagWsXml, (int)(sizeof(nulTagWsXml)-1), GWEN_XML_FLAGS_DEFAULT);
  ASSERT(doc==NULL);
  doc=GWEN_XMLNode_fromString(nulEndTagXml, (int)(sizeof(nulEndTagXml)-1), GWEN_XML_FLAGS_DEFAULT);
  ASSERT(doc==NULL);
  doc=GWEN_XMLNode_fromString(nulEndWsXml, (int)(sizeof(nulEndWsXml)-1), GWEN_XML_FLAGS_DEFAULT);
  ASSERT(doc==NULL);
  doc=GWEN_XMLNode_fromString(nulAttrWsXml, (int)(sizeof(nulAttrWsXml)-1), GWEN_XML_FLAGS_DEFAULT);
  ASSERT(doc==NULL);
  doc=GWEN_XMLNode_fromString(nulDeclXml, (int)(sizeof(nulDeclXml)-1), GWEN_XML_FLAGS_DEFAULT);
  ASSERT(doc==NULL);
  doc=GWEN_XMLNode_fromString(nulDeclDashXml, (int)(sizeof(nulDeclDashXml)-1), GWEN_XML_FLAGS_DEFAULT);
  ASSERT(doc==NULL);
  doc=GWEN_XMLNode_fromString(nulPiXml, (int)(sizeof(nulPiXml)-1), GWEN_XML_FLAGS_DEFAULT);
  ASSERT(doc==NULL);

  /* GWEN_XMLNode_fromString must reject NULL / negative / empty input safely and parse valid XML */
  ASSERT(GWEN_XMLNode_fromString(NULL, 10, GWEN_XML_FLAGS_DEFAULT)==NULL);
  ASSERT(GWEN_XMLNode_fromString("<doc/>", -1, GWEN_XML_FLAGS_DEFAULT)==NULL);
  ASSERT(GWEN_XMLNode_fromString("", 0, GWEN_XML_FLAGS_DEFAULT)==NULL);
  doc=GWEN_XMLNode_fromString("<ok/>", 5, GWEN_XML_FLAGS_DEFAULT);
  ASSERT(doc!=NULL);
  GWEN_XMLNode_free(doc);

  /* GWEN_XMLContext_ReadFromString must NOT pass trailing NUL byte to XML reader */
  doc=GWEN_XMLNode_new(GWEN_XMLNodeTypeTag, "doc");
  ASSERT(doc!=NULL);
  ctx=GWEN_XmlCtxStore_new(doc, GWEN_XML_FLAGS_DEFAULT);
  ASSERT(ctx!=NULL);
  ASSERT(GWEN_XMLContext_ReadFromString(ctx, "<root><item>ok</item></root>")==0);
  GWEN_XmlCtx_free(ctx);
  root=GWEN_XMLNode_FindFirstTag(doc, "root", NULL, NULL);
  ASSERT(root!=NULL);
  node=GWEN_XMLNode_FindFirstTag(root, "item", NULL, NULL);
  ASSERT(node!=NULL);
  GWEN_XMLNode_free(doc);

  /* Tolerant end-tag recovery must tolerate ancestor nodes with NULL data */
  doc=GWEN_XMLNode_new(GWEN_XMLNodeTypeTag, NULL);
  ASSERT(doc!=NULL);
  ctx=GWEN_XmlCtxStore_new(doc, GWEN_XML_FLAGS_DEFAULT | GWEN_XML_FLAGS_TOLERANT_ENDTAGS);
  ASSERT(ctx!=NULL);
  ASSERT(GWEN_XMLContext_ReadFromString(ctx, "<a k=\"v\"><b></c>")<0);
  GWEN_XmlCtx_free(ctx);
  GWEN_XMLNode_free(doc);

  /* NormalizeNameSpaces must handle valueless xmlns / xmlns:p properties and NULL node data */
  doc=GWEN_XMLNode_new(GWEN_XMLNodeTypeTag, NULL);
  ASSERT(doc!=NULL);
  GWEN_XMLNode_SetProperty(doc, "xmlns", NULL);
  GWEN_XMLNode_SetProperty(doc, "xmlns:p", NULL);
  node=GWEN_XMLNode_new(GWEN_XMLNodeTypeTag, "child");
  ASSERT(node!=NULL);
  GWEN_XMLNode_SetProperty(node, "xmlns", NULL);
  GWEN_XMLNode_SetProperty(node, "xmlns:p", NULL);
  GWEN_XMLNode_AddChild(doc, node);
  ASSERT(GWEN_XMLNode_NormalizeNameSpaces(doc)==0);
  GWEN_XMLNode_free(doc);

  /* Deep XML nesting must be rejected cleanly by depth cap without stack exhaustion */
  deepXml=GWEN_Buffer_new(0, 4096, 0, 1);
  ASSERT(deepXml!=NULL);
  for (i=0; i<300; i++)
    GWEN_Buffer_AppendString(deepXml, "<a>");
  for (i=0; i<300; i++)
    GWEN_Buffer_AppendString(deepXml, "</a>");
  doc=GWEN_XMLNode_fromString(GWEN_Buffer_GetStart(deepXml),
                              (int)GWEN_Buffer_GetUsedBytes(deepXml),
                              GWEN_XML_FLAGS_DEFAULT);
  ASSERT(doc==NULL);
  GWEN_Buffer_free(deepXml);

  /* Programmatically constructed deep XML trees must free iteratively without stack overflow */
  doc=GWEN_XMLNode_new(GWEN_XMLNodeTypeTag, "root");
  ASSERT(doc!=NULL);
  root=doc;
  for (i=0; i<5000; i++) {
    node=GWEN_XMLNode_new(GWEN_XMLNodeTypeTag, "n");
    ASSERT(node!=NULL);
    GWEN_XMLNode_AddChild(root, node);
    root=node;
  }
  GWEN_XMLNode_free(doc);

  /* Empty or valueless <?xml encoding?> header attributes must not NULL-deref */
  doc=GWEN_XMLNode_fromString(emptyEncXml, (int)strlen(emptyEncXml), GWEN_XML_FLAGS_DEFAULT);
  ASSERT(doc!=NULL);
  GWEN_XMLNode_free(doc);
  doc=GWEN_XMLNode_fromString(bareEncXml, (int)strlen(bareEncXml), GWEN_XML_FLAGS_DEFAULT);
  ASSERT(doc!=NULL);
  GWEN_XMLNode_free(doc);

  /* StripNamespaces must handle leading ':' safely and preserve full namespace prefix */
  doc=GWEN_XMLNode_fromString(nsXml, (int)strlen(nsXml), GWEN_XML_FLAGS_DEFAULT);
  ASSERT(doc!=NULL);
  ASSERT(GWEN_XMLNode_StripNamespaces(doc)==0);
  root=GWEN_XMLNode_FindFirstTag(doc, "root", NULL, NULL);
  ASSERT(root!=NULL);
  node=GWEN_XMLNode_FindFirstTag(root, "bare", NULL, NULL);
  ASSERT(node!=NULL);
  ASSERT(GWEN_XMLNode_GetNamespace(node)==NULL);
  ASSERT(strcmp(GWEN_XMLNode_GetProperty(node, "attr", ""), "1")==0);
  node=GWEN_XMLNode_FindFirstTag(root, "tag", NULL, NULL);
  ASSERT(node!=NULL);
  ASSERT(GWEN_XMLNode_GetNamespace(node)!=NULL);
  ASSERT(strcmp(GWEN_XMLNode_GetNamespace(node), "ns")==0);
  ASSERT(strcmp(GWEN_XMLNode_GetProperty(node, "attr", ""), "2")==0);
  GWEN_XMLNode_free(doc);

  /* GWEN_Time must reject out-of-range dates/months/years cleanly without OOB or abort */
  ASSERT(GWEN_Time_fromUtcString("20269901-00:00:00", "YYYYMMDD-hh:mm:ss")==NULL);
  ASSERT(GWEN_Time_fromUtcString("20260001-00:00:00", "YYYYMMDD-hh:mm:ss")==NULL);
  ASSERT(GWEN_Time_fromUtcString("20260229-00:00:00", "YYYYMMDD-hh:mm:ss")==NULL);
  ASSERT(GWEN_Time_fromUtcString("19691231-23:59:59", "YYYYMMDD-hh:mm:ss")==NULL);
  ASSERT(GWEN_Time_fromUtcString("21060207-06:28:16", "YYYYMMDD-hh:mm:ss")==NULL);
  ASSERT(GWEN_Time_new(2026, 98, 1, 0, 0, 0, 1)==NULL);
  ASSERT(GWEN_Time_new(2026, -1, 1, 0, 0, 0, 1)==NULL);
  ASSERT(GWEN_Time_new(1969, 11, 31, 23, 59, 59, 0)==NULL);

  /* Valid dates including leap day and uint32 max boundary must still succeed */
  ti=GWEN_Time_fromUtcString("20240229-12:34:56", "YYYYMMDD-hh:mm:ss");
  ASSERT(ti!=NULL);
  GWEN_Time_free(ti);
  ti=GWEN_Time_fromUtcString("19700101-00:00:00", "YYYYMMDD-hh:mm:ss");
  ASSERT(ti!=NULL);
  ASSERT(GWEN_Time_Seconds(ti)==0);
  GWEN_Time_free(ti);
  ti=GWEN_Time_fromUtcString("21060207-06:28:15", "YYYYMMDD-hh:mm:ss");
  ASSERT(ti!=NULL);
  ASSERT(GWEN_Time_Seconds(ti)==0xffffffffu);
  GWEN_Time_free(ti);

  return 0;
}

void *printfunc(const char *s, void *u)
{
  const char *pathname = u;
  printf("Path %s contains: %s\n", pathname, s);
  return 0;
}
int print_paths()
{
  const char *paths[] = { GWEN_PM_SYSCONFDIR
                          , GWEN_PM_LOCALEDIR
                          , GWEN_PM_PLUGINDIR
                          , GWEN_PM_DATADIR
                          , 0
                        };
  const char **p = paths;
  for (; *p != 0; ++p) {
    const char *pathname = *p;
    GWEN_STRINGLIST *sl =
      GWEN_PathManager_GetPaths(GWEN_PM_LIBNAME, pathname);
    printf("Path %s has %d elements.\n", pathname, GWEN_StringList_Count(sl));
    GWEN_StringList_ForEach(sl, printfunc, (void *)pathname);
    GWEN_StringList_free(sl);
  }
  return 0;
}



int check2()
{
  const char *testString="01234567890123456789";
  int rv;
  GWEN_BUFFER *buf1;
  GWEN_BUFFER *buf2;
  const char *p1, *p2;
  int i;
  int len;

  fprintf(stderr, "Check 2 ...");

  buf1=GWEN_Buffer_new(0, 256, 0, 1);
  GWEN_Buffer_AppendString(buf1, testString);
  rv=GWEN_Padd_PaddWithIso9796_2(buf1, 256);
  if (rv) {
    fprintf(stderr, "FAILED: Could not padd.\n");
    return 2;
  }

  buf2=GWEN_Buffer_new(0, 256, 0, 1);
  GWEN_Buffer_AppendBuffer(buf2, buf1);
  rv=GWEN_Padd_UnpaddWithIso9796_2(buf2);
  if (rv) {
    fprintf(stderr, "FAILED: Could not unpadd.\n");
    return 2;
  }

  p1=testString;
  len=strlen(testString);
  p2=GWEN_Buffer_GetStart(buf2);
  if (GWEN_Buffer_GetUsedBytes(buf2)!=len) {
    fprintf(stderr, "Data differs in size\n");
    return 3;
  }
  rv=0;
  for (i=0; i<len; i++) {
    if (p1[i]!=p2[i]) {
      fprintf(stderr, "Buffer1:\n%s\n", testString);
      fprintf(stderr, "Buffer2:\n");
      GWEN_Buffer_Dump(buf2, 2);

      fprintf(stderr, "Differ at %d (%04x)\n", i, i);
      rv=-1;
    }
  }

  if (rv) {
    fprintf(stderr, "Data differs in content\n");
    return 3;
  }

  fprintf(stderr, "PASSED.\n");

  GWEN_Buffer_free(buf2);
  GWEN_Buffer_free(buf1);

  return 0;
}


int test_date()
{
  GWEN_DATE *dt1;
  GWEN_DATE *dt2;
  time_t tt;

  dt1=GWEN_Date_CurrentDate();
  assert(dt1);
  tt=GWEN_Date_toLocalTime(dt1);

  dt2=GWEN_Date_fromLocalTime(tt);
  if (GWEN_Date_Compare(dt1, dt2)!=0) {
    fprintf(stderr, "Error: Date doesn't match: dt1: %s dt2: %s\n",
            GWEN_Date_GetString(dt1), GWEN_Date_GetString(dt2));
    return 3;
  }
  else {
    fprintf(stderr, "Date is okay (%s)\n", GWEN_Date_GetString(dt2));
  }

  return 0;
}



int test_json(const char *fname, const char *sSearch)
{
  int rv;
  GWEN_BUFFER *buf;
  GWEN_JSON_ELEM *je;
  GWEN_JSON_ELEM *jeSearch;

  buf=GWEN_Buffer_new(0, 256, 0, 1);
  rv=GWEN_SyncIo_Helper_ReadFile(fname, buf);
  if (rv<0) {
    fprintf(stderr, "Error reading JSON file (%d).\n", rv);
    return 3;
  }

  je=GWEN_JsonElement_fromString(GWEN_Buffer_GetStart(buf));
  if (je==NULL) {
    fprintf(stderr, "Error parsing JSON file.\n");
    return 3;
  }
  fprintf(stdout, "File successfully read.\n");

  GWEN_Buffer_Reset(buf);
  GWEN_JsonElement_DumpToBuffer(je, 2, buf);
  fprintf(stdout, "%s\n", GWEN_Buffer_GetStart(buf));

  jeSearch=GWEN_JsonElement_GetElementByPath(je, sSearch, 0);
  if (jeSearch) {
    fprintf(stdout, "Found element %s:\n", sSearch);
    GWEN_Buffer_Reset(buf);
    GWEN_JsonElement_DumpToBuffer(jeSearch, 2, buf);
    fprintf(stdout, "%s\n", GWEN_Buffer_GetStart(buf));
  }

  GWEN_Buffer_free(buf);
  return 0;
}



int main(int argc, char **argv)
{
  int rv;
  const char *cmd;

  if (argc>1)
    cmd=argv[1];
  else
    cmd="check";

  if (strcasecmp(cmd, "check")==0) {
    rv=check_xml_and_time_bounds() ||
       check1() ||
       check2() ||
       test_gui(0) ||
       check_directory() ||
       check_list() ||
       check_constlist()
       || print_paths()
       ;
  }
  else if (strcasecmp(cmd, "gui")==0) {
    rv=test_gui(1);
  }
  else if (strcasecmp(cmd, "date")==0) {
    rv=test_date();
  }
  else if (strcasecmp(cmd, "json")==0) {
    if (argc<4) {
      fprintf(stderr, "args: FILENAME SEARCHPATH.\n");
      return 1;
    }
    rv=test_json(argv[2], argv[3]);
  }
  else {
    fprintf(stderr, "Unknown command \"%s\"\n", cmd);
    return 1;
  }
  return rv;
}



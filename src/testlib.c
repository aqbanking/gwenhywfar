

#ifdef HAVE_CONFIG_H
# include <config.h>
#endif

#include <gwenhywfar/buffer.h>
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

#include <gwenhywfar/text.h>
#include <gwenhywfar/db.h>
#include <gwenhywfar/xml.h>
#include <gwenhywfar/fastbuffer.h>
#include <gwenhywfar/ringbuffer.h>
#include <gwenhywfar/syncio_file.h>
#include <gwenhywfar/syncio_memory.h>
#include <gwenhywfar/mdigest.h>
#include <gwenhywfar/cryptkeyrsa.h>
#include <gwenhywfar/libloader.h>
#include <gwenhywfar/plugin.h>
#include <gwenhywfar/stringlist2.h>
#include <gwenhywfar/gui.h>

#define SEC18_ASSERT(expr) do { if (!(expr)) { printf("FAILED assertion in " __FILE__ ": %d: " #expr "\n", __LINE__); return -1; } } while (0)

static int check_dbio_plugin_gui_io_security(void)
{
  /* 1. Plugin / LibLoader path traversal rejection */
  {
    GWEN_LIBLOADER *ll;
    GWEN_PLUGIN_MANAGER *pm;

    ll=GWEN_LibLoader_new();
    SEC18_ASSERT(GWEN_LibLoader_OpenLibraryWithPath(ll, "/tmp", "../evil")==GWEN_ERROR_INVALID);
    SEC18_ASSERT(GWEN_LibLoader_OpenLibraryWithPath(ll, "/tmp", "sub/evil")==GWEN_ERROR_INVALID);
    SEC18_ASSERT(GWEN_LibLoader_OpenLibraryWithPath(ll, "/tmp", ".hidden")==GWEN_ERROR_INVALID);
    SEC18_ASSERT(GWEN_LibLoader_OpenLibraryWithPath(ll, "/tmp", "")==GWEN_ERROR_INVALID);
    GWEN_LibLoader_free(ll);

    pm=GWEN_PluginManager_new("dbio", "gwenhywfar");
    SEC18_ASSERT(GWEN_PluginManager_LoadPlugin(pm, "../evil")==NULL);
    SEC18_ASSERT(GWEN_PluginManager_LoadPlugin(pm, "a/b")==NULL);
    GWEN_PluginManager_free(pm);
  }

  /* 2. text.c zero-maxsize guards, signed-char UTF-8 ctype safety, and variable index/maxlen parsing */
  {
    char smallBuf[4];
    GWEN_BUFFER *b;
    GWEN_DB_NODE *dbVars;

    SEC18_ASSERT(GWEN_Text_Escape("abc", smallBuf, 0)==NULL);
    SEC18_ASSERT(GWEN_Text_EscapeTolerant("abc", smallBuf, 0)==NULL);
    SEC18_ASSERT(GWEN_Text_UnescapeN("abc", 3, smallBuf, 0)==NULL);
    SEC18_ASSERT(GWEN_Text_UnescapeTolerantN("abc", 3, smallBuf, 0)==NULL);
    SEC18_ASSERT(GWEN_Text_ToHexGrouped("ab", 2, smallBuf, 0, 2, ':', 0)==NULL);
    SEC18_ASSERT(GWEN_Text_ToHexGrouped("a", 1, smallBuf, sizeof(smallBuf), 0, ':', 0)!=NULL);
    SEC18_ASSERT(strcmp(smallBuf, "61")==0);

    b=GWEN_Buffer_new(0, 32, 0, 1);
    GWEN_Buffer_AppendString(b, "  \xc3\xa4\xc3\xb6\xc3\xbc   \xc3\x9f  ");
    GWEN_Text_CondenseBuffer(b);
    SEC18_ASSERT(strcmp(GWEN_Buffer_GetStart(b), " \xc3\xa4\xc3\xb6\xc3\xbc \xc3\x9f")==0);
    GWEN_Buffer_free(b);

    SEC18_ASSERT(GWEN_Text_StrCaseStr("Hello \xc3\x9c World", "\xc3\x9c world")!=NULL);
    SEC18_ASSERT(GWEN_Text_CheckSimilarity("\xc3\xa4\xc3\xb6", "\xc3\xa4\xc3\xbc", 1)>=0.0);

    /* Variable index + maxlen parsing: $(v[1]:3) must advance past ']' before ':' */
    dbVars=GWEN_DB_Group_new("vars");
    GWEN_DB_SetCharValue(dbVars, GWEN_DB_FLAGS_DEFAULT, "v", "first");
    GWEN_DB_SetCharValue(dbVars, GWEN_DB_FLAGS_DEFAULT, "v", "secondvalue");
    b=GWEN_Buffer_new(0, 32, 0, 1);
    SEC18_ASSERT(GWEN_DB_ReplaceVars(dbVars, "$(v[1]:3)", b)==0);
    SEC18_ASSERT(strcmp(GWEN_Buffer_GetStart(b), "sec")==0);
    GWEN_Buffer_Reset(b);
    /* Index overflow and trailing garbage must fail cleanly */
    SEC18_ASSERT(GWEN_DB_ReplaceVars(dbVars, "$(v[999999999999999])", b)<0);
    GWEN_Buffer_Reset(b);
    SEC18_ASSERT(GWEN_DB_ReplaceVars(dbVars, "$(v[0]junk)", b)<0);
    GWEN_Buffer_free(b);
    GWEN_DB_Group_free(dbVars);
  }

  /* 3. cryptkeyrsa.c invalid key size, Verify out-of-range signature, dup NULL/SAFE */
  {
    GWEN_CRYPT_KEY *pubKey=NULL;
    GWEN_CRYPT_KEY *secKey=NULL;
    uint8_t dummyMod[16];
    uint8_t dummyExp[3]={ 0x01, 0x00, 0x01 };
    uint8_t sigHigh[16];
    uint8_t msgHash[16];

    SEC18_ASSERT(GWEN_Crypt_KeyRsa_GeneratePair(0, 1, &pubKey, &secKey)==GWEN_ERROR_INVALID);
    SEC18_ASSERT(GWEN_Crypt_KeyRsa_GeneratePair(0x20000000U, 1, &pubKey, &secKey)==GWEN_ERROR_INVALID);

    memset(dummyMod, 0x7f, sizeof(dummyMod));
    dummyMod[0]=0x80;
    dummyMod[15]=0x01;
    memset(sigHigh, 0xff, sizeof(sigHigh));
    memset(msgHash, 0x11, sizeof(msgHash));
    pubKey=GWEN_Crypt_KeyRsa_fromModExp(sizeof(dummyMod), dummyMod, sizeof(dummyMod), dummyExp, sizeof(dummyExp));
    SEC18_ASSERT(pubKey!=NULL);
    SEC18_ASSERT(GWEN_Crypt_Key_Verify(pubKey, msgHash, sizeof(msgHash), sigHigh, sizeof(sigHigh))==GWEN_ERROR_VERIFY);
    {
      GWEN_CRYPT_KEY *dupKey=GWEN_Crypt_KeyRsa_dup(pubKey);
      SEC18_ASSERT(dupKey!=NULL);
      GWEN_Crypt_Key_free(dupKey);
    }
    GWEN_Crypt_Key_free(pubKey);
  }

  /* 4. buffer.c dup full buffer, IncrementPos overflow, OverwriteContent, Reset empty, ReadBytes, KeepTextBetweenStrings */
  {
    GWEN_BUFFER *b1;
    GWEN_BUFFER *b2;
    char raw4[4];
    char out[8];
    uint32_t rlen;

    memcpy(raw4, "ABCD", 4);
    b1=GWEN_Buffer_new(raw4, sizeof(raw4), sizeof(raw4), 0);
    b2=GWEN_Buffer_dup(b1);
    SEC18_ASSERT(b2!=NULL);
    SEC18_ASSERT(GWEN_Buffer_GetUsedBytes(b2)==4);
    SEC18_ASSERT(memcmp(GWEN_Buffer_GetStart(b2), "ABCD", 4)==0);
    SEC18_ASSERT(GWEN_Buffer_IncrementPos(b2, 100)==GWEN_ERROR_BUFFER_OVERFLOW);
    SEC18_ASSERT(GWEN_Buffer_IncrementPos(b2, (uint32_t)-1)==GWEN_ERROR_BUFFER_OVERFLOW);
    GWEN_Buffer_OverwriteContent(b2, 0);
    GWEN_Buffer_Rewind(b1);
    rlen=sizeof(out);
    SEC18_ASSERT(GWEN_Buffer_ReadBytes(b1, out, &rlen)==0 && rlen==4 && memcmp(out, "ABCD", 4)==0);
    GWEN_Buffer_free(b2);
    GWEN_Buffer_free(b1);

    b1=GWEN_Buffer_new(raw4, 0, 0, 0);
    GWEN_Buffer_Reset(b1);
    GWEN_Buffer_free(b1);

    b1=GWEN_Buffer_new(0, 32, 0, 1);
    GWEN_Buffer_AppendString(b1, "prefix<TAG>hello");
    SEC18_ASSERT(GWEN_Buffer_KeepTextBetweenStrings(b1, "<tag>", "</tag>", 1)==0);
    SEC18_ASSERT(GWEN_Buffer_GetUsedBytes(b1)==5 && strcmp(GWEN_Buffer_GetStart(b1), "hello")==0);
    GWEN_Buffer_free(b1);
  }

  /* 5. syncio_file.c unconnected Disconnect must NOT close fd 0; syncio_memory negative size */
  {
    GWEN_SYNCIO *fsio;
    GWEN_SYNCIO *msio;

    fsio=GWEN_SyncIo_File_new("/tmp/nonexistent-gwen-sec18-test", GWEN_SyncIo_File_CreationMode_OpenExisting);
    SEC18_ASSERT(fsio!=NULL);
    SEC18_ASSERT(GWEN_SyncIo_Disconnect(fsio)==GWEN_ERROR_NOT_OPEN);
    SEC18_ASSERT(GWEN_SyncIo_File_Seek(fsio, 0, GWEN_SyncIo_File_Whence_Set)==GWEN_ERROR_NOT_OPEN);
    GWEN_SyncIo_free(fsio);

    msio=GWEN_SyncIo_Memory_fromBuffer((const uint8_t *)"abc", -2);
    SEC18_ASSERT(msio==NULL);
  }

  /* 6. fastbuffer.c ReadLine & ringbuffer.c SkipBytes modulo wrap */
  {
    const char *lines="line1\r\nline2\n";
    GWEN_SYNCIO *msio;
    GWEN_FAST_BUFFER *fb;
    uint8_t lbuf[32];
    int n;
    GWEN_RINGBUFFER *rb;
    uint32_t sz;
    char tmp[8];

    msio=GWEN_SyncIo_Memory_fromBuffer((const uint8_t *)lines, (int)strlen(lines));
    fb=GWEN_FastBuffer_new(16, msio);
    n=GWEN_FastBuffer_ReadLine(fb, lbuf, (int)sizeof(lbuf));
    SEC18_ASSERT(n==6 && memcmp(lbuf, "line1\n", 6)==0);
    n=GWEN_FastBuffer_ReadLine(fb, lbuf, (int)sizeof(lbuf));
    SEC18_ASSERT(n==6 && memcmp(lbuf, "line2\n", 6)==0);
    n=GWEN_FastBuffer_ReadLine(fb, lbuf, (int)sizeof(lbuf));
    SEC18_ASSERT(n==GWEN_ERROR_EOF);
    GWEN_FastBuffer_free(fb);
    GWEN_SyncIo_free(msio);

    SEC18_ASSERT(GWEN_RingBuffer_new(0)==NULL);
    rb=GWEN_RingBuffer_new(5);
    SEC18_ASSERT(rb!=NULL);
    sz=4;
    SEC18_ASSERT(GWEN_RingBuffer_WriteBytes(rb, "1234", &sz)==0);
    GWEN_RingBuffer_SkipBytesRead(rb, 3);
    sz=3;
    SEC18_ASSERT(GWEN_RingBuffer_WriteBytes(rb, "567", &sz)==0);
    GWEN_RingBuffer_SkipBytesRead(rb, 3);
    sz=sizeof(tmp);
    SEC18_ASSERT(GWEN_RingBuffer_ReadBytes(rb, tmp, &sz)==0 && sz==1 && tmp[0]=='7');
    GWEN_RingBuffer_free(rb);
  }

  /* 7. mdigest.c PBKDF2 & mdigestgc.c End when unopened */
  {
    GWEN_MDIGEST *md;
    uint8_t keyOut[16];
    const uint8_t salt[4]={ 1, 2, 3, 4 };

    md=GWEN_MDigest_Sha256_new();
    SEC18_ASSERT(md!=NULL);
    SEC18_ASSERT(GWEN_MDigest_End(md)==GWEN_ERROR_NOT_OPEN);
    SEC18_ASSERT(GWEN_MDigest_PBKDF2(md, "pw", salt, sizeof(salt), keyOut, sizeof(keyOut), 5)==0);
    SEC18_ASSERT(GWEN_MDigest_PBKDF2(md, NULL, salt, sizeof(salt), keyOut, sizeof(keyOut), 5)==GWEN_ERROR_INVALID);
    GWEN_MDigest_free(md);
  }

  /* 8. xml.c NormalizeNameSpaces (FindNameSpaceByPrefix exact match & no leak); db.c AddCharValue/RemoveCharValue/IsValue */
  {
    GWEN_XMLNODE *xdoc;
    GWEN_XMLNODE *xchild;
    GWEN_DB_NODE *db;
    GWEN_DB_NODE *vvar;
    GWEN_DB_NODE *vnode;

    xdoc=GWEN_XMLNode_new(GWEN_XMLNodeTypeTag, "root");
    GWEN_XMLNode_SetProperty(xdoc, "xmlns:a", "urn:short");
    GWEN_XMLNode_SetProperty(xdoc, "xmlns:ab", "urn:long");
    xchild=GWEN_XMLNode_new(GWEN_XMLNodeTypeTag, "ab:item");
    GWEN_XMLNode_AddChild(xdoc, xchild);
    SEC18_ASSERT(GWEN_XMLNode_NormalizeNameSpaces(xdoc)==0);
    GWEN_XMLNode_free(xdoc);

    db=GWEN_DB_Group_new("root");
    SEC18_ASSERT(GWEN_DB_AddCharValue(db, "k", "Alpha", 1, 1)==0);
    SEC18_ASSERT(GWEN_DB_AddCharValue(db, "k", "alpha", 1, 1)==0);
    SEC18_ASSERT(GWEN_DB_AddCharValue(db, "k", "alpha", 1, 1)==1);
    SEC18_ASSERT(GWEN_DB_AddCharValue(db, "k", "ALPHA", 0, 1)==1);
    SEC18_ASSERT(GWEN_DB_RemoveCharValue(db, "k", "alpha", 1)==0);
    SEC18_ASSERT(GWEN_DB_GetCharValue(db, "k", 0, NULL)!=NULL && strcmp(GWEN_DB_GetCharValue(db, "k", 0, ""), "Alpha")==0);
    SEC18_ASSERT(GWEN_DB_GetCharValue(db, "k", 1, NULL)==NULL);
    vvar=GWEN_DB_FindFirstVar(db, "k");
    SEC18_ASSERT(vvar!=NULL);
    vnode=GWEN_DB_GetFirstValue(vvar);
    SEC18_ASSERT(vnode!=NULL && GWEN_DB_IsValue(vnode)!=0);
    SEC18_ASSERT(GWEN_DB_IsValue(db)==0);
    GWEN_DB_Group_free(db);
  }

  /* 9. gui_syncio.c GetSyncIo -> ExtendSyncIo non-http URL free & invalid URL error handling */
  {
    GWEN_GUI *oldGui;
    GWEN_GUI *tmpGui;
    GWEN_SYNCIO *extIo=NULL;

    oldGui=GWEN_Gui_GetGui();
    tmpGui=GWEN_Gui_new();
    GWEN_Gui_SetGui(tmpGui);
    SEC18_ASSERT(GWEN_Gui_GetSyncIo("", "http", 80, &extIo)<0);
    SEC18_ASSERT(GWEN_Gui_GetSyncIo("ftp://example.org/file", "ftp", 21, &extIo)==0);
    SEC18_ASSERT(extIo!=NULL);
    GWEN_SyncIo_free(extIo);
    GWEN_Gui_SetGui(oldGui);
    GWEN_Gui_free(tmpGui);
  }

  return 0;
}

#undef SEC18_ASSERT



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
  if (rv==0)
    rv=check_dbio_plugin_gui_io_security();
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
    rv=check1() ||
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



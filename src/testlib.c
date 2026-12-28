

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



#include <gwenhywfar/syncio_memory.h>
#include <gwenhywfar/syncio_buffered.h>
#include <gwenhywfar/syncio_http.h>
#include <gwenhywfar/tlv.h>
#include <gwenhywfar/mdigest.h>
#include <gwenhywfar/text.h>
#include <gwenhywfar/sar.h>
#ifdef HAVE_SYS_STAT_H
# include <sys/stat.h>
#endif
#include <gwenhywfar/nogui.h>
#include <gwenhywfar/gui_be.h>
#include <gwenhywfar/ssl_cert_descr.h>
#include <gwenhywfar/cryptkeyrsa.h>
#include <gwenhywfar/ctfile_be.h>
#include <gwenhywfar/memcache.h>
#include <gwenhywfar/multicache.h>
#include <gwenhywfar/tree.h>
#include <gwenhywfar/tree2.h>
#include <gwenhywfar/idmap.h>
#include <gwenhywfar/idlist64.h>
#include <gwenhywfar/url.h>
#include <gwenhywfar/urlfns.h>
#include <gwenhywfar/httpsession.h>
#include <gwenhywfar/simpleptrlist.h>
#include <gwenhywfar/stringlist2.h>
#include <gwenhywfar/msgengine.h>
#include <gwenhywfar/syncio_tls.h>

static int g_tlsTimeoutReadCalls=0;
static int g_waitForSocketsMsecs=-1;
static uint32_t g_waitForSocketsGuiId=0;

static int GWENHYWFAR_CB _testWaitForSockets(GWEN_UNUSED GWEN_GUI *gui,
                                             GWEN_UNUSED GWEN_SOCKET_LIST2 *readSockets,
                                             GWEN_UNUSED GWEN_SOCKET_LIST2 *writeSockets,
                                             int msecs,
                                             uint32_t guiid)
{
  g_waitForSocketsMsecs=msecs;
  g_waitForSocketsGuiId=guiid;
  return 0;
}

static int GWENHYWFAR_CB _testTree2CompareInt(void *a, void *b)
{
  int ia=*(const int *)a;
  int ib=*(const int *)b;

  if (ia<ib)
    return -1;
  if (ia>ib)
    return 1;
  return 0;
}

static int GWENHYWFAR_CB _failWriteConnect(GWEN_SYNCIO *sio)
{
  GWEN_SyncIo_SetStatus(sio, GWEN_SyncIo_Status_Connected);
  return 0;
}

static int GWENHYWFAR_CB _failWriteDisconnect(GWEN_SYNCIO *sio)
{
  GWEN_SyncIo_SetStatus(sio, GWEN_SyncIo_Status_Disconnected);
  return 0;
}

static int GWENHYWFAR_CB _failWriteWrite(GWEN_UNUSED GWEN_SYNCIO *sio,
                                         GWEN_UNUSED const uint8_t *buffer,
                                         GWEN_UNUSED uint32_t size)
{
  return GWEN_ERROR_IO;
}

static int GWENHYWFAR_CB _timeoutIoConnect(GWEN_SYNCIO *sio)
{
  GWEN_SyncIo_SetStatus(sio, GWEN_SyncIo_Status_Connected);
  return 0;
}

static int GWENHYWFAR_CB _timeoutIoDisconnect(GWEN_SYNCIO *sio)
{
  GWEN_SyncIo_SetStatus(sio, GWEN_SyncIo_Status_Disconnected);
  return 0;
}

static int GWENHYWFAR_CB _timeoutIoRead(GWEN_UNUSED GWEN_SYNCIO *sio,
                                        GWEN_UNUSED uint8_t *buffer,
                                        GWEN_UNUSED uint32_t size)
{
  errno=0;
  g_tlsTimeoutReadCalls++;
  if (g_tlsTimeoutReadCalls>=5)
    return GWEN_ERROR_IO;
  return GWEN_ERROR_TIMEOUT;
}

static int GWENHYWFAR_CB _timeoutIoWrite(GWEN_UNUSED GWEN_SYNCIO *sio,
                                         GWEN_UNUSED const uint8_t *buffer,
                                         uint32_t size)
{
  return (int)size;
}

static int check_core_sio_crypto_gui_security(void)
{
  /* 1. HTTP smuggling: path-separator header aliasing, empty/whitespace names, embedded NUL */
  {
    const char *badHeaders[4]={
      "HTTP/1.1 200 OK\r\n/Content-Length: 2\r\n\r\nok",
      "HTTP/1.1 200 OK\r\nFoo/Bar: baz\r\nContent-Length: 2\r\n\r\nok",
      "HTTP/1.1 200 OK\r\n: empty\r\nContent-Length: 2\r\n\r\nok",
      "HTTP/1.1 200 OK\r\n X-Leading-Ws: 1\r\nContent-Length: 2\r\n\r\nok"
    };
    const char nulHeader[]="HTTP/1.1 200 OK\r\nX-A: 1\0Content-Length: 99\r\nContent-Length: 2\r\n\r\nok";
    uint8_t readTmp[32];
    int idx;

    for (idx=0; idx<4; idx++) {
      GWEN_SYNCIO *memIo;
      GWEN_SYNCIO *bufIo;
      GWEN_SYNCIO *httpIo;

      memIo=GWEN_SyncIo_Memory_fromBuffer((const uint8_t *)badHeaders[idx], (int)strlen(badHeaders[idx]));
      bufIo=GWEN_SyncIo_Buffered_new(memIo);
      httpIo=GWEN_SyncIo_Http_new(bufIo);
      ASSERT(GWEN_SyncIo_Connect(httpIo)==0);
      ASSERT(GWEN_SyncIo_Read(httpIo, readTmp, sizeof(readTmp))==GWEN_ERROR_BAD_DATA);
      GWEN_SyncIo_free(httpIo);
    }

    {
      GWEN_SYNCIO *memIo;
      GWEN_SYNCIO *bufIo;
      GWEN_SYNCIO *httpIo;

      memIo=GWEN_SyncIo_Memory_fromBuffer((const uint8_t *)nulHeader, (int)(sizeof(nulHeader)-1));
      bufIo=GWEN_SyncIo_Buffered_new(memIo);
      httpIo=GWEN_SyncIo_Http_new(bufIo);
      ASSERT(GWEN_SyncIo_Connect(httpIo)==0);
      ASSERT(GWEN_SyncIo_Read(httpIo, readTmp, sizeof(readTmp))==GWEN_ERROR_BAD_DATA);
      GWEN_SyncIo_free(httpIo);
    }

    /* Outgoing Content-Length: -1 must be omitted (not written as Content-Length:-1) */
    {
      GWEN_BUFFER *outBuf;
      GWEN_SYNCIO *memIo;
      GWEN_SYNCIO *httpIo;

      outBuf=GWEN_Buffer_new(0, 256, 0, 1);
      memIo=GWEN_SyncIo_Memory_new(outBuf, 1);
      httpIo=GWEN_SyncIo_Http_new(memIo);
      ASSERT(GWEN_SyncIo_Connect(httpIo)==0);
      GWEN_DB_SetCharValue(GWEN_SyncIo_Http_GetDbCommandOut(httpIo), GWEN_DB_FLAGS_OVERWRITE_VARS,
                           "command", "GET");
      GWEN_DB_SetCharValue(GWEN_SyncIo_Http_GetDbCommandOut(httpIo), GWEN_DB_FLAGS_OVERWRITE_VARS,
                           "url", "/test");
      GWEN_DB_SetCharValue(GWEN_SyncIo_Http_GetDbCommandOut(httpIo), GWEN_DB_FLAGS_OVERWRITE_VARS,
                           "protocol", "HTTP/1.1");
      GWEN_DB_SetIntValue(GWEN_SyncIo_Http_GetDbHeaderOut(httpIo), GWEN_DB_FLAGS_OVERWRITE_VARS,
                          "Content-Length", -1);
      ASSERT(GWEN_SyncIo_Write(httpIo, (const uint8_t *)"", 0)>=0);
      ASSERT(strstr(GWEN_Buffer_GetStart(outBuf), "Content-Length:-1")==NULL);
      GWEN_SyncIo_free(httpIo);
    }
  }

  /* 2. SAR archive ScanFile bounds & CheckArchive UAF/double-free safety */
  {
    const char *badSar1="/tmp/gwen_test_sar_oversize.sar";
    const char *badSar2="/tmp/gwen_test_sar_badhash.sar";
    FILE *f;

    /* (a) Oversized GWEN_SAR_TAG_HEADER (tag 0x01 constructed = 0x21) length (0x7fffffff) */
    f=fopen(badSar1, "wb");
    if (f) {
      const uint8_t raw[6]={ 0x21, 0x84, 0x7f, 0xff, 0xff, 0xff };
      fwrite(raw, 1, sizeof(raw), f);
      fclose(f);
      ASSERT(GWEN_Sar_CheckArchive(badSar1)<0);
      remove(badSar1);
    }

    /* (b) Header with mismatched hash triggers CheckFile error (formerly UAF/double-free) */
    f=fopen(badSar2, "wb");
    if (f) {
      GWEN_BUFFER *sarBuf;
      GWEN_BUFFER *hdrBuf;
      const uint8_t badHash[20]={ 1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20 };
      const uint8_t ftype=1;

      hdrBuf=GWEN_Buffer_new(0, 64, 0, 1);
      GWEN_TLV_DirectlyToBuffer(0x04, 0x00, "ok.txt", 7, 1, hdrBuf);
      GWEN_TLV_DirectlyToBuffer(0x05, 0x00, &ftype, 1, 1, hdrBuf);
      sarBuf=GWEN_Buffer_new(0, 128, 0, 1);
      GWEN_TLV_DirectlyToBuffer(0x01, 0x20, GWEN_Buffer_GetStart(hdrBuf),
                                (int)GWEN_Buffer_GetUsedBytes(hdrBuf), 1, sarBuf);
      GWEN_TLV_DirectlyToBuffer(0x02, 0x00, "", 0, 1, sarBuf);
      GWEN_TLV_DirectlyToBuffer(0x03, 0x00, badHash, 20, 1, sarBuf);
      fwrite(GWEN_Buffer_GetStart(sarBuf), 1, GWEN_Buffer_GetUsedBytes(sarBuf), f);
      fclose(f);
      GWEN_Buffer_free(sarBuf);
      GWEN_Buffer_free(hdrBuf);
#ifdef HAVE_SYS_STAT_H
      chmod(badSar2, 0444);
#endif
      {
        int sarRv;

        sarRv=GWEN_Sar_CheckArchive(badSar2);
        ASSERT(sarRv<0 && sarRv!=GWEN_ERROR_PERMISSIONS);
      }
#ifdef HAVE_SYS_STAT_H
      chmod(badSar2, 0600);
#endif
      remove(badSar2);
    }
  }

  /* 3. CProgress_Log uint32 underflow on empty / HTML-only log message */
  {
    GWEN_GUI *cgui;
    GWEN_GUI *oldGui;
    uint32_t pid;

    cgui=GWEN_Gui_CGui_new();
    ASSERT(cgui!=NULL);
    GWEN_Gui_SubFlags(cgui, GWEN_GUI_FLAGS_NONINTERACTIVE);
    oldGui=GWEN_Gui_GetGui();
    GWEN_Gui_SetGui(cgui);
    pid=GWEN_Gui_ProgressStart(0, "t", "txt", 0, 0);
    ASSERT(GWEN_Gui_ProgressLog(pid, GWEN_LoggerLevel_Debug, "")==0);
    ASSERT(GWEN_Gui_ProgressLog(pid, GWEN_LoggerLevel_Debug, "<html><b>only</b></html>")==0);
    ASSERT(GWEN_Gui_ProgressEnd(pid)==0);
    GWEN_Gui_SetGui(oldGui);
    GWEN_Gui_free(cgui);
  }

  /* 4. RSA zero/trivial modulus/exponent, negative keySize, NULL secretExponent */
  {
    GWEN_DB_NODE *db;
    GWEN_CRYPT_KEY *k;
    const uint8_t zero1[1]={ 0x00 };
    const uint8_t one1[1]={ 0x01 };
    const uint8_t exp3[1]={ 0x03 };
    const uint8_t modOk[4]={ 0x00, 0x00, 0x00, 0x21 };
    uint8_t outBuf[32];
    uint32_t outLen;

    db=GWEN_DB_Group_new("key");
    GWEN_DB_SetCharValue(db, GWEN_DB_FLAGS_OVERWRITE_VARS, "cryptAlgoId", "rsa");
    GWEN_DB_SetIntValue(db, GWEN_DB_FLAGS_OVERWRITE_VARS, "keySize", 64);
    GWEN_DB_SetIntValue(db, GWEN_DB_FLAGS_OVERWRITE_VARS, "rsa/isPublic", 1);
    GWEN_DB_SetBinValue(db, GWEN_DB_FLAGS_OVERWRITE_VARS, "rsa/n", zero1, 1);
    GWEN_DB_SetBinValue(db, GWEN_DB_FLAGS_OVERWRITE_VARS, "rsa/e", exp3, 1);
    ASSERT(GWEN_Crypt_KeyRsa_fromDb(db)==NULL);

    GWEN_DB_SetBinValue(db, GWEN_DB_FLAGS_OVERWRITE_VARS, "rsa/n", one1, 1);
    ASSERT(GWEN_Crypt_KeyRsa_fromDb(db)==NULL);

    GWEN_DB_SetBinValue(db, GWEN_DB_FLAGS_OVERWRITE_VARS, "rsa/n", modOk, sizeof(modOk));
    GWEN_DB_SetBinValue(db, GWEN_DB_FLAGS_OVERWRITE_VARS, "rsa/e", zero1, 1);
    ASSERT(GWEN_Crypt_KeyRsa_fromDb(db)==NULL);

    GWEN_DB_SetBinValue(db, GWEN_DB_FLAGS_OVERWRITE_VARS, "rsa/e", exp3, 1);
    GWEN_DB_SetIntValue(db, GWEN_DB_FLAGS_OVERWRITE_VARS, "keySize", 0);
    ASSERT(GWEN_Crypt_KeyRsa_fromDb(db)==NULL);
    GWEN_DB_SetIntValue(db, GWEN_DB_FLAGS_OVERWRITE_VARS, "keySize", -8);
    ASSERT(GWEN_Crypt_KeyRsa_fromDb(db)==NULL);

    GWEN_DB_SetIntValue(db, GWEN_DB_FLAGS_OVERWRITE_VARS, "keySize", 4);
    k=GWEN_Crypt_KeyRsa_fromDb(db);
    ASSERT(k!=NULL);
    outLen=sizeof(outBuf);
    ASSERT(GWEN_Crypt_KeyRsa_GetSecretExponent(k, outBuf, &outLen)<0);
    GWEN_Crypt_Key_free(k);
    GWEN_DB_Group_free(db);
  }

  /* 5. GWEN_Time >8 repeated specifier template & Milliseconds 64-bit math */
  {
    GWEN_TIME *ti;
    GWEN_BUFFER *tb;

    ti=GWEN_Time_fromUtcString("20260715-12:34:56", "YYYYMMDD-hh:mm:ss");
    ASSERT(ti!=NULL);
    ASSERT(GWEN_Time_Milliseconds(ti)>1700000000000.0);
    tb=GWEN_Buffer_new(0, 64, 0, 1);
    ASSERT(GWEN_Time_toUtcString(ti, "YYYYYYYYYYYY-MM-DD", tb)==0);
    ASSERT(GWEN_Buffer_GetUsedBytes(tb)>0);
    GWEN_Buffer_free(tb);
    GWEN_Time_free(ti);
  }

  /* 6. GWEN_SimplePtrList_Clear CoW preservation & usedEntries reset */
  {
    GWEN_SIMPLEPTRLIST *pl1;
    GWEN_SIMPLEPTRLIST *pl2;
    int a=1, b=2;

    pl1=GWEN_SimplePtrList_new(4, 4);
    ASSERT(pl1!=NULL);
    GWEN_SimplePtrList_AddPtr(pl1, &a);
    GWEN_SimplePtrList_AddPtr(pl1, &b);
    pl2=GWEN_SimplePtrList_LazyCopy(pl1);
    ASSERT(pl2!=NULL);
    GWEN_SimplePtrList_Clear(pl2);
    ASSERT(GWEN_SimplePtrList_GetUsedEntries(pl2)==0);
    ASSERT(GWEN_SimplePtrList_GetUsedEntries(pl1)==2);
    ASSERT(GWEN_SimplePtrList_GetPtrAt(pl1, 0)==&a);
    ASSERT(GWEN_SimplePtrList_GetPtrAt(pl1, 1)==&b);
    GWEN_SimplePtrList_free(pl2);
    GWEN_SimplePtrList_free(pl1);
  }

  /* 7. GWEN_Gui_ConvertFromUtf8 on UTF-8 locale (charSet==NULL) & SetPasswordDb self-assign */
  {
    GWEN_GUI *gui;
    GWEN_BUFFER *cb;
    GWEN_DB_NODE *pdb;

    gui=GWEN_Gui_new();
    ASSERT(gui!=NULL);
    GWEN_Gui_SetCharSet(gui, "UTF-8");
    cb=GWEN_Buffer_new(0, 32, 0, 1);
    ASSERT(GWEN_Gui_ConvertFromUtf8(gui, "hello", 5, cb)==0);
    ASSERT(strcmp(GWEN_Buffer_GetStart(cb), "hello")==0);
    ASSERT(GWEN_Gui_ConvertFromUtf8(gui, "hello", -1, cb)<0);
    GWEN_Buffer_free(cb);

    pdb=GWEN_DB_Group_new("pw");
    GWEN_DB_SetCharValue(pdb, GWEN_DB_FLAGS_OVERWRITE_VARS, "p1", "secret");
    GWEN_Gui_SetPasswordDb(gui, pdb, 0);
    GWEN_Gui_SetPasswordDb(gui, pdb, 1);
    ASSERT(GWEN_Gui_GetPasswordDb(gui)==pdb);
    GWEN_Gui_free(gui);
  }

  /* 8. GWEN_StringList2_HasString & GWEN_StringList_RemoveCommonFirstEntries */
  {
    GWEN_STRINGLIST2 *sl2;
    GWEN_STRINGLIST *slA;
    GWEN_STRINGLIST *slB;

    sl2=GWEN_StringList2_new();
    GWEN_StringList2_AppendString(sl2, "alpha", 0, GWEN_StringList2_IntertMode_AlwaysAdd);
    ASSERT(GWEN_StringList2_HasString(sl2, "alpha")==1);
    ASSERT(GWEN_StringList2_HasString(sl2, "beta")==0);
    ASSERT(GWEN_StringList2_HasString(sl2, NULL)==0);
    GWEN_StringList2_free(sl2);

    slA=GWEN_StringList_new();
    slB=GWEN_StringList_new();
    GWEN_StringList_AppendString(slA, "same", 0, 0);
    GWEN_StringList_AppendString(slA, "aOnly", 0, 0);
    GWEN_StringList_AppendString(slB, "same", 0, 0);
    GWEN_StringList_AppendString(slB, "bOnly", 0, 0);
    GWEN_StringList_RemoveCommonFirstEntries(slA, slB);
    ASSERT(GWEN_StringList_Count(slA)==1);
    ASSERT(GWEN_StringList_Count(slB)==1);
    GWEN_StringList_free(slA);
    GWEN_StringList_free(slB);
  }

  /* 9. GWEN_Debug_Snprintf truncation & INT_MIN safety */
  {
    char dbgBuf[12];
    const char *dbgFmt="%d %x %s";

    memset(dbgBuf, 'Z', sizeof(dbgBuf));
    GWEN_Debug_Snprintf(dbgBuf, 4, dbgFmt, (-2147483647 - 1), 0xdeadbeefU, "abcdef");
    ASSERT(dbgBuf[3]==0);
    ASSERT(memcmp(dbgBuf+4, "ZZZZZZZZ", 8)==0);
  }

  /* 10. GWEN_TLV_DirectlyToBuffer, GWEN_Padd_MGF1, GWEN_Text_UnescapeToBuffer, GWEN_Buffer_ReserveBytes */
  {
    GWEN_BUFFER *tb;
    uint8_t out[16];
    GWEN_MDIGEST *md;
    const char *badEsc1="abc%";
    const char *badEsc2="abc%4";

    tb=GWEN_Buffer_new(0, 64, 0, 1);
    ASSERT(GWEN_TLV_DirectlyToBuffer(1, 0, NULL, -1, 1, tb)<0);
    ASSERT(GWEN_TLV_DirectlyToBuffer(1, 0, "a", -2, 1, tb)<0);
    ASSERT(GWEN_TLV_DirectlyToBuffer(1, 0, "a", 70000, 1, tb)<0);
    ASSERT(GWEN_TLV_DirectlyToBuffer(1, 0, "a", 300, 0, tb)<0);
    ASSERT(GWEN_TLV_DirectlyToBuffer(1, 0, "a", 1, 1, NULL)<0);

    ASSERT(GWEN_Padd_MGF1(out, sizeof(out), (const uint8_t *)"s", 1, NULL)<0);
    md=GWEN_MDigest_Sha256_new();
    ASSERT(GWEN_Padd_MGF1(NULL, sizeof(out), (const uint8_t *)"s", 1, md)<0);
    ASSERT(GWEN_Padd_MGF1(out, sizeof(out), NULL, 1, md)<0);
    /* Double Begin must not leak handle under LSan */
    ASSERT(GWEN_MDigest_Begin(md)==0);
    ASSERT(GWEN_MDigest_Begin(md)==0);
    ASSERT(GWEN_MDigest_End(md)==0);
    GWEN_MDigest_free(md);

    ASSERT(GWEN_Text_UnescapeToBuffer(badEsc1, tb)<0);
    ASSERT(GWEN_Text_UnescapeToBuffer(badEsc2, tb)<0);

    GWEN_Buffer_Reset(tb);
    GWEN_Buffer_AppendString(tb, "hi");
    ASSERT(GWEN_Buffer_ReserveBytes(tb, 8)==0);
    ASSERT(strcmp(GWEN_Buffer_GetStart(tb), "hi")==0);
    GWEN_Buffer_free(tb);
  }

  /* 11. GWEN_Date week-start-from-Sunday & quarter boundaries */
  {
    GWEN_DATE *dt;
    GWEN_DATE *q;

    dt=GWEN_Date_fromGregorian(2026, 7, 15);
    ASSERT(dt!=NULL);
    q=GWEN_Date_GetThisWeekStartFromSunday(dt);
    ASSERT(q!=NULL && GWEN_Date_GetYear(q)==2026 && GWEN_Date_GetMonth(q)==7 && GWEN_Date_GetDay(q)==12);
    GWEN_Date_free(q);

    q=GWEN_Date_GetThisQuarterYearStart(dt);
    ASSERT(q!=NULL && GWEN_Date_GetMonth(q)==7 && GWEN_Date_GetDay(q)==1);
    GWEN_Date_free(q);
    q=GWEN_Date_GetThisQuarterYearEnd(dt);
    ASSERT(q!=NULL && GWEN_Date_GetMonth(q)==9 && GWEN_Date_GetDay(q)==30);
    GWEN_Date_free(q);
    GWEN_Date_free(dt);

    dt=GWEN_Date_fromGregorian(2026, 10, 15);
    ASSERT(dt!=NULL);
    q=GWEN_Date_GetThisQuarterYearStart(dt);
    ASSERT(q!=NULL && GWEN_Date_GetMonth(q)==10 && GWEN_Date_GetDay(q)==1);
    GWEN_Date_free(q);
    q=GWEN_Date_GetThisQuarterYearEnd(dt);
    ASSERT(q!=NULL && GWEN_Date_GetMonth(q)==12 && GWEN_Date_GetDay(q)==31);
    GWEN_Date_free(q);
    GWEN_Date_free(dt);
  }

  /* 12. GWEN_XMLNode_GetXPath with NULL node data */
  {
    GWEN_XMLNODE *root;
    GWEN_XMLNODE *child;
    GWEN_BUFFER *xbuf;

    root=GWEN_XMLNode_new(GWEN_XMLNodeTypeTag, "root");
    child=GWEN_XMLNode_new(GWEN_XMLNodeTypeTag, NULL);
    GWEN_XMLNode_AddChild(root, child);
    xbuf=GWEN_Buffer_new(0, 64, 0, 1);
    ASSERT(GWEN_XMLNode_GetXPath(root, child, xbuf)==0);
    GWEN_Buffer_free(xbuf);
    GWEN_XMLNode_free(root);
  }

  /* 13. MsgEngine maxnum="0" group terminated by outer delimiter (FinTS HICAZ dayData pattern) */
  {
    const char *camtDefs=
      "<GROUPs>"
      "  <GROUPdef id=\"SegHead\" delimiter=\":\" hide=\"1\">"
      "    <ELEM name=\"code\" type=\"AN\" maxsize=\"6\" />"
      "    <ELEM name=\"seq\" type=\"num\" maxsize=\"15\" />"
      "    <ELEM name=\"version\" type=\"num\" maxsize=\"3\" />"
      "  </GROUPdef>"
      "</GROUPs>"
      "<SEGs>"
      "  <SEGdef id=\"CamtSeg\" code=\"HCAZ\" version=\"1\" delimiter=\"+\" terminator=\"'\">"
      "    <GROUP type=\"SegHead\" name=\"head\" />"
      "    <GROUP name=\"booked\" delimiter=\":\">"
      "      <ELEM name=\"dayData\" type=\"AN\" maxnum=\"0\" />"
      "    </GROUP>"
      "    <ELEM name=\"tail\" type=\"AN\" />"
      "  </SEGdef>"
      "</SEGs>";
    GWEN_XMLNODE *cdefs;
    GWEN_MSGENGINE *ce;
    GWEN_BUFFER *cmsg;
    GWEN_DB_NODE *cgr;

    cdefs=GWEN_XMLNode_fromString(camtDefs, (int)strlen(camtDefs), GWEN_XML_FLAGS_DEFAULT);
    ASSERT(cdefs!=NULL);
    ce=GWEN_MsgEngine_new();
    GWEN_MsgEngine_SetEscapeChar(ce, '?');
    GWEN_MsgEngine_SetDefinitions(ce, cdefs, 1);
    cmsg=GWEN_Buffer_new(0, 64, 0, 1);
    GWEN_Buffer_AppendString(cmsg, "HCAZ:1:1+d1:d2+tail'");
    GWEN_Buffer_Rewind(cmsg);
    cgr=GWEN_DB_Group_new("msg");
    ASSERT(GWEN_MsgEngine_ReadMessage(ce, "SEG", cmsg, cgr, 0)==0);
    ASSERT(strcmp(GWEN_DB_GetCharValue(cgr, "CamtSeg/booked/dayData", 0, ""), "d1")==0);
    ASSERT(strcmp(GWEN_DB_GetCharValue(cgr, "CamtSeg/booked/dayData", 1, ""), "d2")==0);
    ASSERT(strcmp(GWEN_DB_GetCharValue(cgr, "CamtSeg/tail", 0, ""), "tail")==0);
    GWEN_DB_Group_free(cgr);
    GWEN_Buffer_free(cmsg);
    GWEN_MsgEngine_free(ce);
  }

  /* 14. GWEN_SyncIo_Tls must fail closed on real GWEN_ERROR_TIMEOUT (errno==0) without spinning */
  {
    GWEN_SYNCIO *mockBase;
    GWEN_SYNCIO *tlsIo;

    g_tlsTimeoutReadCalls=0;
    mockBase=GWEN_SyncIo_new("mock-timeout", NULL);
    ASSERT(mockBase!=NULL);
    GWEN_SyncIo_SetConnectFn(mockBase, _timeoutIoConnect);
    GWEN_SyncIo_SetDisconnectFn(mockBase, _timeoutIoDisconnect);
    GWEN_SyncIo_SetReadFn(mockBase, _timeoutIoRead);
    GWEN_SyncIo_SetWriteFn(mockBase, _timeoutIoWrite);
    tlsIo=GWEN_SyncIo_Tls_new(mockBase);
    ASSERT(tlsIo!=NULL);
    ASSERT(GWEN_SyncIo_Connect(tlsIo)<0);
#ifndef GWEN_TLS_OPENSSL
    ASSERT(g_tlsTimeoutReadCalls==1);
#endif
    GWEN_SyncIo_free(tlsIo);
  }

  /* 15. GWEN_DB_ReadFromString must reject empty/whitespace/NUL/slash-only group names & stray '}' */
  {
    static const char * const badDbs[]={
      "{\n}\n",
      "  {\n}\n",
      "&20 {\n}\n",
      "&09 {\n}\n",
      "&00 {\n}\n",
      "&20&09 {\n}\n",
      "a&00b {\n}\n",
      "/// {\n}\n",
      "}\n"
    };
    size_t idx;
    GWEN_DB_NODE *dbOk;
    const char *okDb="g {\n  char x=\"ok\"\n}\n";

    for (idx=0; idx<sizeof(badDbs)/sizeof(badDbs[0]); idx++) {
      GWEN_DB_NODE *dbBad;

      dbBad=GWEN_DB_Group_new("root");
      ASSERT(dbBad!=NULL);
      ASSERT(GWEN_DB_ReadFromString(dbBad, badDbs[idx], (int)strlen(badDbs[idx]), GWEN_DB_FLAGS_DEFAULT)<0);
      GWEN_DB_Group_free(dbBad);
    }

    dbOk=GWEN_DB_Group_new("root");
    ASSERT(dbOk!=NULL);
    ASSERT(GWEN_DB_ReadFromString(dbOk, okDb, (int)strlen(okDb), GWEN_DB_FLAGS_DEFAULT)==0);
    ASSERT(strcmp(GWEN_DB_GetCharValue(dbOk, "g/x", 0, ""), "ok")==0);
    GWEN_DB_Group_free(dbOk);
  }

  /* 16. MsgEngine: unbounded empty group zero-progress guard & non-NUL ValueBin _writeStringValue */
  {
    const char *emptyGrpDefs=
      "<SEGs>"
      "  <SEGdef id=\"EmptyGrp\" terminator=\"'\">"
      "    <GROUP maxnum=\"0\" minnum=\"0\" />"
      "  </SEGdef>"
      "</SEGs>";
    GWEN_XMLNODE *defs;
    GWEN_XMLNODE *segNode;
    GWEN_MSGENGINE *me;
    GWEN_BUFFER *mbuf;
    GWEN_DB_NODE *gr;
    const char *strValDefs=
      "<SEGs>"
      "  <SEGdef id=\"StrSeg\" delimiter=\"+\" terminator=\"'\">"
      "    <ELEM name=\"v\" type=\"ascii\" />"
      "  </SEGdef>"
      "</SEGs>";
    char *exactBin;
    GWEN_BUFFER *outBuf;
    GWEN_MSGENGINE_TRUSTEDDATA *td;

    defs=GWEN_XMLNode_fromString(emptyGrpDefs, (int)strlen(emptyGrpDefs), GWEN_XML_FLAGS_DEFAULT);
    ASSERT(defs!=NULL);
    me=GWEN_MsgEngine_new();
    GWEN_MsgEngine_SetDefinitions(me, defs, 1);
    segNode=GWEN_MsgEngine_FindNodeByProperty(me, "SEG", "id", 0, "EmptyGrp");
    ASSERT(segNode!=NULL);
    mbuf=GWEN_Buffer_new(0, 16, 0, 1);
    GWEN_Buffer_AppendString(mbuf, "x'");
    GWEN_Buffer_Rewind(mbuf);
    gr=GWEN_DB_Group_new("gr");
    ASSERT(GWEN_MsgEngine_ParseMessage(me, segNode, mbuf, gr, 0)<0);
    GWEN_DB_Group_free(gr);
    GWEN_Buffer_free(mbuf);
    GWEN_MsgEngine_free(me);

    /* Non-NUL-terminated ValueBin serialized via ASCII element must not OOB-read */
    defs=GWEN_XMLNode_fromString(strValDefs, (int)strlen(strValDefs), GWEN_XML_FLAGS_DEFAULT);
    ASSERT(defs!=NULL);
    me=GWEN_MsgEngine_new();
    GWEN_MsgEngine_SetDefinitions(me, defs, 1);
    segNode=GWEN_MsgEngine_FindNodeByProperty(me, "SEG", "id", 0, "StrSeg");
    ASSERT(segNode!=NULL);
    gr=GWEN_DB_Group_new("gr");
    exactBin=(char *)malloc(4);
    ASSERT(exactBin!=NULL);
    memcpy(exactBin, "ABCD", 4);
    ASSERT(GWEN_DB_SetBinValue(gr, GWEN_DB_FLAGS_DEFAULT, "v", exactBin, 4)==0);
    free(exactBin);
    outBuf=GWEN_Buffer_new(0, 32, 0, 1);
    ASSERT(GWEN_MsgEngine_CreateMessageFromNode(me, segNode, outBuf, gr)==0);
    ASSERT(strcmp(GWEN_Buffer_GetStart(outBuf), "ABCD'")==0);
    GWEN_Buffer_free(outBuf);
    GWEN_DB_Group_free(gr);
    GWEN_MsgEngine_free(me);

    td=GWEN_MsgEngine_TrustedData_new("secret", 6, "pin", GWEN_MsgEngineTrustLevelHigh);
    ASSERT(td!=NULL);
    GWEN_MsgEngine_TrustedData_free(td);
  }

  /* 17. GWEN_DB: root-node protection on empty/slash paths & SAFE flag preservation in dup */
  {
    GWEN_DB_NODE *db;
    GWEN_DB_NODE *dupDb;
    GWEN_DB_NODE *varNode;

    db=GWEN_DB_Group_new("root");
    ASSERT(db!=NULL);
    ASSERT(GWEN_DB_SetCharValue(db, GWEN_DB_FLAGS_DEFAULT, "k", "v")==0);
    ASSERT(GWEN_DB_SetCharValue(db, GWEN_DB_FLAGS_DEFAULT, "", "bad")!=0);
    ASSERT(GWEN_DB_SetCharValue(db, GWEN_DB_FLAGS_DEFAULT, "/", "bad")!=0);
    ASSERT(GWEN_DB_DeleteVar(db, "")!=0);
    ASSERT(GWEN_DB_DeleteVar(db, "/")!=0);
    ASSERT(GWEN_DB_DeleteGroup(db, "")!=0);
    ASSERT(GWEN_DB_DeleteGroup(db, "/")!=0);
    ASSERT(GWEN_DB_GetGroup(db, GWEN_PATH_FLAGS_NAMEMUSTEXIST, "")==db);
    ASSERT(strcmp(GWEN_DB_GetCharValue(db, "k", 0, ""), "v")==0);

    GWEN_DB_ModifyBranchFlagsDown(db, GWEN_DB_NODE_FLAGS_SAFE, GWEN_DB_NODE_FLAGS_SAFE);
    dupDb=GWEN_DB_Group_dup(db);
    ASSERT(dupDb!=NULL);
    ASSERT((GWEN_DB_GetNodeFlags(dupDb) & GWEN_DB_NODE_FLAGS_SAFE)!=0);
    varNode=GWEN_DB_GetFirstVar(dupDb);
    ASSERT(varNode!=NULL);
    ASSERT((GWEN_DB_GetNodeFlags(varNode) & GWEN_DB_NODE_FLAGS_SAFE)!=0);
    GWEN_DB_Group_free(dupDb);
    GWEN_DB_Group_free(db);
  }

  /* 18. GWEN_NoGui fail-closed TLS & NOT_IMPLEMENTED stubs; GWEN_Gui_WaitForSockets arg order */
  {
    GWEN_GUI *oldGui;
    GWEN_GUI *noGui;
    GWEN_SSLCERTDESCR *cert;
    char pwBuf[32];
    GWEN_DB_NODE *pDb=NULL;
    GWEN_SYNCIO *pSio=NULL;

    oldGui=GWEN_Gui_GetGui();
    noGui=GWEN_NoGui_new();
    ASSERT(noGui!=NULL);
    GWEN_Gui_SetGui(noGui);

    cert=GWEN_SslCertDescr_new();
    ASSERT(cert!=NULL);
    GWEN_SslCertDescr_SetIsError(cert, 1);
    ASSERT(GWEN_Gui_CheckCert(cert, NULL, 0)==GWEN_ERROR_SSL_SECURITY);
    ASSERT(GWEN_Gui_CheckCert(NULL, NULL, 0)==GWEN_ERROR_SSL_SECURITY);
    GWEN_SslCertDescr_SetIsError(cert, 0);
    ASSERT(GWEN_Gui_CheckCert(cert, NULL, 0)==0);
    GWEN_SslCertDescr_free(cert);

    memset(pwBuf, 0, sizeof(pwBuf));
    ASSERT(GWEN_Gui_InputBox(0, "t", "x", pwBuf, 1, (int)sizeof(pwBuf), 0)==GWEN_ERROR_NOT_IMPLEMENTED);
    ASSERT(GWEN_Gui_GetPassword(0, "tok", "t", "x", pwBuf, 1, (int)sizeof(pwBuf),
                                GWEN_Gui_PasswordMethod_Text, NULL, 0)==GWEN_ERROR_NOT_IMPLEMENTED);
    ASSERT(GWEN_Gui_ReadDialogPrefs("g", "a", &pDb)==GWEN_ERROR_NOT_IMPLEMENTED);
    ASSERT(GWEN_Gui_GetSyncIo("https://example.invalid", "https", 443, &pSio)==GWEN_ERROR_NOT_IMPLEMENTED);

    GWEN_Gui_SetWaitForSocketsFn(noGui, _testWaitForSockets);
    g_waitForSocketsMsecs=-1;
    g_waitForSocketsGuiId=0;
    ASSERT(GWEN_Gui_WaitForSockets(NULL, NULL, 777U, 1234)==0);
    ASSERT(g_waitForSocketsMsecs==1234);
    ASSERT(g_waitForSocketsGuiId==777U);

    GWEN_Gui_SetGui(oldGui);
    GWEN_Gui_free(noGui);
  }

  /* 19. Buffered reconnect reset, HTTP chunked RFC 9112 writer/reader round-trip, & 100 Continue */
  {
    GWEN_BUFFER *backing;
    GWEN_SYNCIO *memIo;
    GWEN_SYNCIO *bufIo;
    GWEN_SYNCIO *httpIo;
    GWEN_DB_NODE *dbCmd;
    GWEN_DB_NODE *dbHdr;
    uint8_t lineBuf[32];
    int rv;
    const char *expectedWire;
    const char *resp100;
    GWEN_HTTP_SESSION *sess;
    GWEN_BUFFER *bodyBuf;
    GWEN_BUFFER *many100;
    int i;

    /* Buffered disconnect resets stale readBuffer bytes */
    backing=GWEN_Buffer_new(0, 32, 0, 1);
    GWEN_Buffer_AppendString(backing, "line1\nstale\n");
    GWEN_Buffer_Rewind(backing);
    memIo=GWEN_SyncIo_Memory_new(backing, 0);
    bufIo=GWEN_SyncIo_Buffered_new(memIo);
    ASSERT(GWEN_SyncIo_Connect(bufIo)==0);
    rv=GWEN_SyncIo_Read(bufIo, lineBuf, sizeof(lineBuf));
    ASSERT(rv==6 && strcmp((const char *)lineBuf, "line1\n")==0);
    GWEN_SyncIo_Disconnect(bufIo);
    GWEN_Buffer_Reset(backing);
    GWEN_Buffer_AppendString(backing, "fresh\n");
    GWEN_Buffer_Rewind(backing);
    ASSERT(GWEN_SyncIo_Connect(bufIo)==0);
    rv=GWEN_SyncIo_Read(bufIo, lineBuf, sizeof(lineBuf));
    ASSERT(rv==6 && strcmp((const char *)lineBuf, "fresh\n")==0);
    GWEN_SyncIo_free(bufIo);
    GWEN_Buffer_free(backing);

    /* Chunked HTTP writer emits valid RFC 9112 framing & round-trips through reader */
    backing=GWEN_Buffer_new(0, 128, 0, 1);
    memIo=GWEN_SyncIo_Memory_new(backing, 0);
    bufIo=GWEN_SyncIo_Buffered_new(memIo);
    httpIo=GWEN_SyncIo_Http_new(bufIo);
    GWEN_SyncIo_AddFlags(httpIo, GWEN_SYNCIO_FLAGS_PASSIVE);
    dbCmd=GWEN_SyncIo_Http_GetDbStatusOut(httpIo);
    GWEN_DB_SetCharValue(dbCmd, GWEN_DB_FLAGS_OVERWRITE_VARS, "protocol", "HTTP/1.1");
    GWEN_DB_SetIntValue(dbCmd, GWEN_DB_FLAGS_OVERWRITE_VARS, "code", 200);
    GWEN_DB_SetCharValue(dbCmd, GWEN_DB_FLAGS_OVERWRITE_VARS, "text", "OK");
    dbHdr=GWEN_SyncIo_Http_GetDbHeaderOut(httpIo);
    GWEN_DB_SetCharValue(dbHdr, GWEN_DB_FLAGS_OVERWRITE_VARS, "Transfer-Encoding", "chunked");
    ASSERT(GWEN_SyncIo_Connect(httpIo)==0);
    ASSERT(GWEN_SyncIo_Write(httpIo, (const uint8_t *)"hello", 5)==5);
    ASSERT(GWEN_SyncIo_Write(httpIo, (const uint8_t *)" world", 6)==6);
    ASSERT(GWEN_SyncIo_Write(httpIo, (const uint8_t *)"", 0)==0);
    GWEN_SyncIo_free(httpIo);

    expectedWire="HTTP/1.1 200 OK\r\nTransfer-Encoding:chunked\r\n\r\n5\r\nhello\r\n6\r\n world\r\n0\r\n\r\n";
    ASSERT(strcmp(GWEN_Buffer_GetStart(backing), expectedWire)==0);

    GWEN_Buffer_Rewind(backing);
    memIo=GWEN_SyncIo_Memory_new(backing, 0);
    bufIo=GWEN_SyncIo_Buffered_new(memIo);
    httpIo=GWEN_SyncIo_Http_new(bufIo);
    ASSERT(GWEN_SyncIo_Connect(httpIo)==0);
    bodyBuf=GWEN_Buffer_new(0, 32, 0, 1);
    ASSERT(GWEN_SyncIo_Http_RecvBody(httpIo, bodyBuf)==200);
    ASSERT(strcmp(GWEN_Buffer_GetStart(bodyBuf), "hello world")==0);
    GWEN_Buffer_free(bodyBuf);
    GWEN_SyncIo_free(httpIo);
    GWEN_Buffer_free(backing);

    /* HttpSession RecvPacket handles 100 Continue -> 200 OK and caps infinite 100 loop */
    resp100="HTTP/1.1 100 Continue\r\n\r\nHTTP/1.1 200 OK\r\nContent-Length: 2\r\n\r\nOK";
    memIo=GWEN_SyncIo_Memory_fromBuffer((const uint8_t *)resp100, (int)strlen(resp100));
    bufIo=GWEN_SyncIo_Buffered_new(memIo);
    httpIo=GWEN_SyncIo_Http_new(bufIo);
    sess=GWEN_HttpSession_fromSyncIoPassive(httpIo);
    GWEN_SyncIo_SubFlags(httpIo, GWEN_SYNCIO_FLAGS_PASSIVE);
    GWEN_SyncIo_SubFlags(bufIo, GWEN_SYNCIO_FLAGS_PASSIVE);
    GWEN_SyncIo_SubFlags(memIo, GWEN_SYNCIO_FLAGS_PASSIVE);
    ASSERT(GWEN_SyncIo_Connect(httpIo)==0);
    bodyBuf=GWEN_Buffer_new(0, 32, 0, 1);
    ASSERT(GWEN_HttpSession_RecvPacket(sess, bodyBuf)==200);
    ASSERT(strcmp(GWEN_Buffer_GetStart(bodyBuf), "OK")==0);
    GWEN_Buffer_free(bodyBuf);
    GWEN_HttpSession_free(sess);

    many100=GWEN_Buffer_new(0, 512, 0, 1);
    for (i=0; i<15; i++)
      GWEN_Buffer_AppendString(many100, "HTTP/1.1 100 Continue\r\n\r\n");
    memIo=GWEN_SyncIo_Memory_fromBuffer((const uint8_t *)GWEN_Buffer_GetStart(many100),
                                        (int)GWEN_Buffer_GetUsedBytes(many100));
    GWEN_Buffer_free(many100);
    bufIo=GWEN_SyncIo_Buffered_new(memIo);
    httpIo=GWEN_SyncIo_Http_new(bufIo);
    sess=GWEN_HttpSession_fromSyncIoPassive(httpIo);
    GWEN_SyncIo_SubFlags(httpIo, GWEN_SYNCIO_FLAGS_PASSIVE);
    GWEN_SyncIo_SubFlags(bufIo, GWEN_SYNCIO_FLAGS_PASSIVE);
    GWEN_SyncIo_SubFlags(memIo, GWEN_SYNCIO_FLAGS_PASSIVE);
    ASSERT(GWEN_SyncIo_Connect(httpIo)==0);
    bodyBuf=GWEN_Buffer_new(0, 32, 0, 1);
    ASSERT(GWEN_HttpSession_RecvPacket(sess, bodyBuf)==GWEN_ERROR_BAD_DATA);
    GWEN_Buffer_free(bodyBuf);
    GWEN_HttpSession_free(sess);
  }

  /* 20. Core data structures: MemCache, Tree, Tree2, IdMap, List, MultiCache, IdList64 */
  {
    GWEN_MEMCACHE *mc;
    GWEN_MEMCACHE_ENTRY *me;
    void *payload;
    GWEN_TREE *tr;
    GWEN_TREE_ELEMENT *te1, *te2, *te3, *te4;
    int v1=1, v2=2, v3=3, v4=4;
    GWEN_TREE2_ELEMENT *t2root, *t2a, *t2b, *t2c;
    int s1=30, s2=10, s3=20;
    GWEN_IDMAP *imap;
    uint32_t foundId=0;
    GWEN_LIST *l1, *l2;
    GWEN_MULTICACHE *mcache;
    GWEN_MULTICACHE_TYPE *mctype;
    GWEN_IDLIST64 *idl;

    /* MemCache: EndUse after PurgeEntry (no UAF), free purges entries, oversize rejection */
    mc=GWEN_MemCache_new(64, 4);
    ASSERT(mc!=NULL);
    payload=malloc(16);
    ASSERT(payload!=NULL);
    me=GWEN_MemCache_CreateEntry(mc, 1, payload, 16);
    ASSERT(me!=NULL);
    GWEN_MemCache_PurgeEntry(mc, 1);
    GWEN_MemCacheEntry_EndUse(me);
    payload=malloc(16);
    ASSERT(payload!=NULL);
    me=GWEN_MemCache_CreateEntry(mc, 2, payload, 16);
    ASSERT(me!=NULL);
    GWEN_MemCacheEntry_EndUse(me);
    ASSERT(GWEN_MemCache_CreateEntry(mc, 3, &v1, 128)==NULL);
    GWEN_MemCache_free(mc);

    /* Tree: Insert / InsertChild / Replace bidirectional links */
    tr=GWEN_Tree_new();
    te1=GWEN_TreeElement_new(&v1);
    te2=GWEN_TreeElement_new(&v2);
    te3=GWEN_TreeElement_new(&v3);
    te4=GWEN_TreeElement_new(&v4);
    GWEN_Tree_Insert(tr, te1);
    GWEN_Tree_Insert(tr, te2);
    ASSERT(GWEN_TreeElement_GetPrevious(te1)==&v2);
    ASSERT(GWEN_TreeElement_GetNext(te2)==&v1);
    GWEN_Tree_InsertChild(te2, te3);
    GWEN_Tree_Replace(te3, te4);
    ASSERT(GWEN_TreeElement_GetFirstChild(te2)==&v4);
    ASSERT(GWEN_TreeElement_GetLastChild(te2)==&v4);
    ASSERT(GWEN_TreeElement_GetParent(te4)==&v2);
    GWEN_Tree_Del(te4);
    GWEN_Tree_Del(te2);
    GWEN_Tree_Del(te1);
    GWEN_TreeElement_free(te4);
    GWEN_TreeElement_free(te3);
    GWEN_TreeElement_free(te2);
    GWEN_TreeElement_free(te1);
    GWEN_Tree_free(tr);

    /* Tree2: InsertChild prev link, GetChildrenCount, SortChildren */
    t2root=GWEN_Tree2Element_new(&v1);
    t2a=GWEN_Tree2Element_new(&s1);
    t2b=GWEN_Tree2Element_new(&s2);
    t2c=GWEN_Tree2Element_new(&s3);
    GWEN_Tree2_InsertChild(t2root, t2a);
    GWEN_Tree2_InsertChild(t2root, t2b);
    GWEN_Tree2_InsertChild(t2root, t2c);
    ASSERT(GWEN_Tree2Element_GetPrevious(t2b)==&s3);
    ASSERT(GWEN_Tree2Element_GetChildrenCount(t2root)==3);
    GWEN_Tree2Element_SortChildren(t2root, _testTree2CompareInt);
    ASSERT(GWEN_Tree2Element_GetFirstChild(t2root)==&s2);
    ASSERT(GWEN_Tree2Element_GetLastChild(t2root)==&s1);
    GWEN_Tree2_Unlink(t2a);
    GWEN_Tree2_Unlink(t2b);
    GWEN_Tree2_Unlink(t2c);
    GWEN_Tree2Element_free(t2a);
    GWEN_Tree2Element_free(t2b);
    GWEN_Tree2Element_free(t2c);
    GWEN_Tree2Element_free(t2root);

    /* IdMap: multi-nibble GetFirst/GetNext, overwrite count, absent Remove, Clear count */
    imap=GWEN_IdMap_new(GWEN_IdMapAlgo_Hex4);
    ASSERT(imap!=NULL);
    ASSERT(GWEN_IdMap_Insert(imap, 0x12345678U, &v1)==GWEN_IdMapResult_Ok);
    ASSERT(GWEN_IdMap_Insert(imap, 0x12345679U, &v2)==GWEN_IdMapResult_Ok);
    ASSERT(GWEN_IdMap_Insert(imap, 0x12345678U, &v3)==GWEN_IdMapResult_Ok);
    ASSERT(GWEN_IdMap_GetSize(imap)==2);
    ASSERT(GWEN_IdMap_Remove(imap, 0x12345670U)==GWEN_IdMapResult_NotFound);
    ASSERT(GWEN_IdMap_GetSize(imap)==2);
    ASSERT(GWEN_IdMap_GetFirst(imap, &foundId)==GWEN_IdMapResult_Ok);
    ASSERT(foundId==0x12345678U);
    ASSERT(GWEN_IdMap_GetNext(imap, &foundId)==GWEN_IdMapResult_Ok);
    ASSERT(foundId==0x12345679U);
    GWEN_IdMap_Clear(imap);
    ASSERT(GWEN_IdMap_GetSize(imap)==0);
    GWEN_IdMap_free(imap);

    /* List: Clear on shared dup clears only the target list */
    l1=GWEN_List_new();
    GWEN_List_PushBack(l1, &v1);
    l2=GWEN_List_dup(l1);
    GWEN_List_Clear(l2);
    ASSERT(GWEN_List_GetSize(l2)==0);
    ASSERT(GWEN_List_GetSize(l1)==1);
    GWEN_List_free(l2);
    GWEN_List_free(l1);

    /* MultiCache: oversize entry is not inserted into entryMap */
    mcache=GWEN_MultiCache_new(32);
    mctype=GWEN_MultiCache_Type_new(mcache);
    GWEN_MultiCache_Type_SetData(mctype, 1, &v1, 64);
    ASSERT(GWEN_MultiCache_Type_GetData(mctype, 1)==NULL);
    GWEN_MultiCache_Type_PurgeData(mctype, 1);
    GWEN_MultiCache_Type_free(mctype);
    GWEN_MultiCache_free(mcache);

    /* IdList64: HasId/DelId(0) rejection and slot reuse after DelId */
    idl=GWEN_IdList64_newWithSteps(2);
    ASSERT(GWEN_IdList64_AddId(idl, 11)>=0);
    ASSERT(GWEN_IdList64_AddId(idl, 22)>=0);
    ASSERT(GWEN_IdList64_HasId(idl, 0)==0);
    ASSERT(GWEN_IdList64_DelId(idl, 0)==0);
    ASSERT(GWEN_IdList64_DelId(idl, 11)==1);
    ASSERT(GWEN_IdList64_GetEntryCount(idl)==1);
    ASSERT(GWEN_IdList64_AddId(idl, 33)>=0);
    ASSERT(GWEN_IdList64_GetEntryCount(idl)==2);
    ASSERT(GWEN_IdList64_HasId(idl, 33)==1);
    GWEN_IdList64_free(idl);
  }

  /* 21. PKCS#1 PSS nbits%8==1 round-trip & Crypt_TokenFile fd=-1 lifecycle */
  {
    GWEN_MDIGEST *md;
    uint8_t hash[32];
    uint8_t em[256];
    int emLen;
    GWEN_CRYPT_TOKEN *ct;

    memset(hash, 0x42, sizeof(hash));
    md=GWEN_MDigest_Sha256_new();
    ASSERT(md!=NULL);
    emLen=GWEN_Padd_AddPkcs1Pss(em, sizeof(em), 1025, hash, sizeof(hash), sizeof(hash), md);
    ASSERT(emLen==129);
    ASSERT(em[0]==0x00);
    ASSERT(GWEN_Padd_VerifyPkcs1Pss(em, (uint32_t)emLen, 1025, hash, sizeof(hash), sizeof(hash), md)==0);
    emLen=GWEN_Padd_AddPkcs1Pss(em, sizeof(em), 1024, hash, sizeof(hash), sizeof(hash), md);
    ASSERT(emLen==128);
    ASSERT(GWEN_Padd_VerifyPkcs1Pss(em, (uint32_t)emLen, 1024, hash, sizeof(hash), sizeof(hash), md)==0);
    GWEN_MDigest_free(md);

    ct=GWEN_Crypt_TokenFile_new("ohbci", "/nonexistent/token.key");
    ASSERT(ct!=NULL);
    GWEN_Crypt_Token_free(ct);
  }

  /* 22. Url_toDb vars copy, bounded KeepTextBetweenStrings, Directory_Close(unopened), DB write errors */
  {
    GWEN_URL *u;
    GWEN_DB_NODE *db;
    char *raw;
    GWEN_BUFFER *sbuf;
    GWEN_DIRECTORY *dir;
    GWEN_SYNCIO *failIo;

    u=GWEN_Url_fromString("https://example.invalid/path?k=val");
    ASSERT(u!=NULL);
    db=GWEN_DB_Group_new("url");
    ASSERT(GWEN_Url_toDb(u, db)==0);
    ASSERT(strcmp(GWEN_DB_GetCharValue(db, "vars/k", 0, ""), "val")==0);
    GWEN_DB_Group_free(db);
    GWEN_Url_free(u);
    ASSERT(GWEN_Url_fromCommandString(NULL)==NULL);

    /* Non-NUL-terminated buffer must not OOB-read in KeepTextBetweenStrings */
    raw=(char *)malloc(14);
    ASSERT(raw!=NULL);
    memcpy(raw, "xx<A>hello</A>", 14);
    sbuf=GWEN_Buffer_new(raw, 14, 14, 0);
    ASSERT(sbuf!=NULL);
    ASSERT(GWEN_Buffer_KeepTextBetweenStrings(sbuf, "<a", "</a", 0)==0);
    ASSERT(GWEN_Buffer_GetUsedBytes(sbuf)==11);
    ASSERT(memcmp(GWEN_Buffer_GetStart(sbuf), "<A>hello</A", 11)==0);
    GWEN_Buffer_free(sbuf);
    free(raw);

    dir=GWEN_Directory_new();
    ASSERT(dir!=NULL);
    ASSERT(GWEN_Directory_Close(dir)==0);
    GWEN_Directory_free(dir);

    /* DB write failure must return negative error code (not positive 1) */
    failIo=GWEN_SyncIo_new("mock-fail-write", NULL);
    ASSERT(failIo!=NULL);
    GWEN_SyncIo_SetConnectFn(failIo, _failWriteConnect);
    GWEN_SyncIo_SetDisconnectFn(failIo, _failWriteDisconnect);
    GWEN_SyncIo_SetWriteFn(failIo, _failWriteWrite);
    ASSERT(GWEN_SyncIo_Connect(failIo)==0);
    db=GWEN_DB_Group_new("root");
    GWEN_DB_SetCharValue(db, GWEN_DB_FLAGS_DEFAULT, "a", "hello");
    ASSERT(GWEN_DB_WriteToIo(db, failIo, GWEN_DB_FLAGS_DEFAULT)<0);
    GWEN_DB_Group_free(db);
    GWEN_SyncIo_free(failIo);
  }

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
       || check_core_sio_crypto_gui_security()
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



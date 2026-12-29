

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



#include <gwenhywfar/tlv.h>
#include <gwenhywfar/tag16.h>
#include <gwenhywfar/mdigest.h>
#include <gwenhywfar/cryptkeysym.h>
#include <gwenhywfar/smalltresor.h>
#include <gwenhywfar/timestamp.h>
#include <gwenhywfar/text.h>
#include <gwenhywfar/gui.h>
#include <gwenhywfar/inetaddr.h>
#include <gwenhywfar/inetsocket.h>
#include <gwenhywfar/cryptdefs.h>
#include <gwenhywfar/crypthead.h>
#include <gwenhywfar/sighead.h>
#include <gwenhywfar/fslock.h>
#include <gwenhywfar/error.h>
#ifndef OS_WIN32
# include <unistd.h>
#endif

static int check_crypto_tlv_os_security(void)
{
  /* 1. Padding security tests (ZKA, ISO9796-2, PKCS#1 BT1/BT2, PKCS#1 PSS, ISO9796) */
  {
    GWEN_BUFFER *b;
    uint8_t zeros16[16];
    uint8_t zkaFull[16];
    uint8_t btBad[20];
    uint8_t isoBad[16];
    uint8_t pssBuf[129];
    uint8_t hash32[32];
    GWEN_MDIGEST *md;
    int rv;

    memset(zeros16, 0, sizeof(zeros16));
    b=GWEN_Buffer_new(0, 64, 0, 1);
    GWEN_Buffer_AppendBytes(b, (const char *)zeros16, sizeof(zeros16));
    ASSERT(GWEN_Padd_UnpaddWithZkaFromMultipleOf(b, 16)<0);

    GWEN_Buffer_Reset(b);
    GWEN_Buffer_AppendString(b, "0123456789abcdef");
    ASSERT(GWEN_Padd_UnpaddWithZkaFromMultipleOf(b, 16)<0);

    memset(zkaFull, 0, sizeof(zkaFull));
    zkaFull[0]=0x80;
    GWEN_Buffer_Reset(b);
    GWEN_Buffer_AppendBytes(b, (const char *)zkaFull, sizeof(zkaFull));
    ASSERT(GWEN_Padd_UnpaddWithZkaFromMultipleOf(b, 16)==0);
    ASSERT(GWEN_Buffer_GetUsedBytes(b)==0);

    GWEN_Buffer_Reset(b);
    GWEN_Buffer_AppendString(b, "hello-zka");
    ASSERT(GWEN_Padd_PaddWithZka(b)==0);
    ASSERT(GWEN_Padd_UnpaddWithZka(b)==0);
    ASSERT(strcmp(GWEN_Buffer_GetStart(b), "hello-zka")==0);

    /* ISO9796-2 OOB zero scan & missing 0xbc trailer */
    memset(isoBad, 0, sizeof(isoBad));
    isoBad[0]=0x60;
    GWEN_Buffer_Reset(b);
    GWEN_Buffer_AppendBytes(b, (const char *)isoBad, sizeof(isoBad));
    ASSERT(GWEN_Padd_UnpaddWithIso9796_2(b)<0);
    isoBad[15]=0xbc;
    GWEN_Buffer_Reset(b);
    GWEN_Buffer_AppendBytes(b, (const char *)isoBad, sizeof(isoBad));
    ASSERT(GWEN_Padd_UnpaddWithIso9796_2(b)<0);
    isoBad[1]=0x01;
    isoBad[15]=0xbb;
    GWEN_Buffer_Reset(b);
    GWEN_Buffer_AppendBytes(b, (const char *)isoBad, sizeof(isoBad));
    ASSERT(GWEN_Padd_UnpaddWithIso9796_2(b)<0);

    /* ISO9796 stack overflow guard (>20 bytes) */
    memset(hash32, 0x42, sizeof(hash32));
    GWEN_Buffer_Reset(b);
    GWEN_Buffer_AppendBytes(b, (const char *)hash32, sizeof(hash32));
    ASSERT(GWEN_Padd_PaddWithISO9796(b)<0);

    /* PKCS#1 BT1/BT2: empty buffer, missing 0x00 separator, non-0xFF in BT1, type confusion */
    GWEN_Buffer_Reset(b);
    ASSERT(GWEN_Padd_UnpaddWithPkcs1Bt1(b)<0);
    ASSERT(GWEN_Padd_UnpaddWithPkcs1Bt2(b)<0);

    memset(btBad, 0xff, sizeof(btBad));
    btBad[0]=0x00;
    btBad[1]=0x01;
    GWEN_Buffer_Reset(b);
    GWEN_Buffer_AppendBytes(b, (const char *)btBad, sizeof(btBad));
    ASSERT(GWEN_Padd_UnpaddWithPkcs1Bt1(b)<0);

    btBad[5]=0xfe;
    btBad[12]=0x00;
    GWEN_Buffer_Reset(b);
    GWEN_Buffer_AppendBytes(b, (const char *)btBad, sizeof(btBad));
    ASSERT(GWEN_Padd_UnpaddWithPkcs1Bt1(b)<0);

    /* Valid BT1 rejected by BT2, accepted by BT1 */
    GWEN_Buffer_Reset(b);
    GWEN_Buffer_AppendString(b, "sig");
    ASSERT(GWEN_Padd_PaddWithPkcs1Bt1(b, 32)==0);
    ASSERT(GWEN_Padd_UnpaddWithPkcs1Bt2(b)<0);
    ASSERT(GWEN_Padd_UnpaddWithPkcs1Bt1(b)==0);
    ASSERT(strcmp(GWEN_Buffer_GetStart(b), "sig")==0);

    /* Valid BT2 rejected by BT1, accepted by BT2 */
    GWEN_Buffer_Reset(b);
    GWEN_Buffer_AppendString(b, "key");
    ASSERT(GWEN_Padd_PaddWithPkcs1Bt2(b, 32)==0);
    ASSERT(GWEN_Padd_UnpaddWithPkcs1Bt1(b)<0);
    ASSERT(GWEN_Padd_UnpaddWithPkcs1Bt2(b)==0);
    ASSERT(strcmp(GWEN_Buffer_GetStart(b), "key")==0);
    GWEN_Buffer_free(b);

    /* PKCS#1 PSS bounds, 0xbc trailer, and ((nbits-1)&7)==0 leading zero check */
    md=GWEN_MDigest_Sha256_new();
    ASSERT(md!=NULL);
    ASSERT(GWEN_Padd_AddPkcs1Pss(pssBuf, 10, 1024, hash32, 32, 32, md)==GWEN_ERROR_BUFFER_OVERFLOW);
    ASSERT(GWEN_Padd_AddPkcs1Pss(pssBuf, sizeof(pssBuf), 64, hash32, 32, 32, md)<0);
    ASSERT(GWEN_Padd_VerifyPkcs1Pss(pssBuf, 0, 1024, hash32, 32, 32, md)<0);

    rv=GWEN_Padd_AddPkcs1Pss(pssBuf, 128, 1024, hash32, 32, 32, md);
    ASSERT(rv==128);
    ASSERT(GWEN_Padd_VerifyPkcs1Pss(pssBuf, 128, 1024, hash32, 32, 32, md)==0);
    pssBuf[127]=0xbd; /* tamper 0xbc trailer */
    ASSERT(GWEN_Padd_VerifyPkcs1Pss(pssBuf, 128, 1024, hash32, 32, 32, md)<0);

    /* 1025-bit modulus: ((nbits-1)&7)==0 -> emLen=129 with leading 0x00 byte */
    rv=GWEN_Padd_AddPkcs1Pss(pssBuf, 129, 1025, hash32, 32, 32, md);
    ASSERT(rv==128);
    ASSERT(pssBuf[0]==0x00);
    ASSERT(GWEN_Padd_VerifyPkcs1Pss(pssBuf, 129, 1025, hash32, 32, 32, md)==0);
    pssBuf[0]=0x01; /* non-zero leading byte must fail */
    ASSERT(GWEN_Padd_VerifyPkcs1Pss(pssBuf, 129, 1025, hash32, 32, 32, md)<0);
    GWEN_MDigest_free(md);
  }

  /* 2. BER-TLV & GWEN_Text_ToHex overflow / OOB / recursion tests */
  {
    char hexSmall[16];
    uint8_t trunc82[3]={0x04, 0x82, 0x00};
    uint8_t trunc84[5]={0x04, 0x84, 0x80, 0x00, 0x00};
    uint8_t wrapTlv[6]={0x04, 0x84, 0x80, 0x00, 0x00, 0x00};
    uint8_t ffTlv[3]={0x04, 0xff, 0x01};
    GWEN_BUFFER *tb;
    GWEN_TLV *tlv;
    GWEN_DB_NODE *db;
    uint32_t tll=99;
    int i;

    ASSERT(GWEN_Text_ToHex("a", 0x80000000U, hexSmall, sizeof(hexSmall))==NULL);

    tb=GWEN_Buffer_new(0, 64, 0, 1);
    GWEN_Buffer_AppendBytes(tb, (const char *)trunc82, sizeof(trunc82));
    GWEN_Buffer_Rewind(tb);
    ASSERT(GWEN_TLV_fromBuffer(tb, 1)==NULL);

    tlv=GWEN_TLV_new();
    ASSERT(GWEN_TLV_ReadHeader(tlv, trunc82, sizeof(trunc82), 1)<0);
    ASSERT(GWEN_TLV_ReadHeader(tlv, trunc84, sizeof(trunc84), 1)<0);
    GWEN_TLV_free(tlv);

    db=GWEN_DB_Group_new("tlv");
    GWEN_Buffer_Reset(tb);
    GWEN_Buffer_AppendBytes(tb, (const char *)wrapTlv, sizeof(wrapTlv));
    GWEN_Buffer_Rewind(tb);
    ASSERT(GWEN_TLV_Buffer_To_DB(db, tb, (int)sizeof(wrapTlv))<0);

    GWEN_Buffer_Reset(tb);
    GWEN_Buffer_AppendBytes(tb, (const char *)ffTlv, sizeof(ffTlv));
    GWEN_Buffer_Rewind(tb);
    ASSERT(GWEN_TLV_Buffer_To_DB(db, tb, (int)sizeof(ffTlv))<0);

    /* Deep BER-TLV constructed nesting (>64) must fail cleanly */
    GWEN_Buffer_Reset(tb);
    for (i=0; i<70; i++) {
      GWEN_Buffer_AppendByte(tb, (char)0x30);
      GWEN_Buffer_AppendByte(tb, (char)(138-i*2));
    }
    GWEN_Buffer_Rewind(tb);
    ASSERT(GWEN_TLV_Buffer_To_DB(db, tb, (int)GWEN_Buffer_GetUsedBytes(tb))<0);
    GWEN_DB_Group_free(db);

    GWEN_Buffer_Reset(tb);
    ASSERT(GWEN_TLV_ParseLength(tb, &tll)==0 && tll==0);
    GWEN_Buffer_free(tb);
  }

  /* 3. TAG16 GetBytesLeft OOB read prevention */
  {
    uint8_t raw[15];
    GWEN_BUFFER *tb;
    GWEN_TAG16 *t1;
    GWEN_TAG16 *t2;

    memset(raw, 'A', sizeof(raw));
    raw[0]=1; raw[1]=8; raw[2]=0; /* 3+8 = 11 bytes */
    raw[11]=2; raw[12]=10; raw[13]=0; /* claims 10 bytes, only 1 byte left (10 <= total 15) */
    tb=GWEN_Buffer_new(0, 32, 0, 1);
    GWEN_Buffer_AppendBytes(tb, (const char *)raw, sizeof(raw));
    GWEN_Buffer_Rewind(tb);
    t1=GWEN_Tag16_fromBuffer(tb, 0);
    ASSERT(t1!=NULL);
    GWEN_Tag16_free(t1);
    t2=GWEN_Tag16_fromBuffer(tb, 0);
    ASSERT(t2==NULL);
    GWEN_Buffer_free(tb);
  }

  /* 4. KeySym output bounds, SetKeyData no double-free, fromDb algo mapping & SmallTresor */
  {
    uint8_t key16[16];
    uint8_t pt[16];
    uint8_t ct[16];
    uint8_t dec[16];
    uint32_t outLen;
    GWEN_CRYPT_KEY *k;
    GWEN_CRYPT_KEY *k2;
    GWEN_DB_NODE *db;
    GWEN_BUFFER *outBuf;

    memset(key16, 0x11, sizeof(key16));
    memset(pt, 0x33, sizeof(pt));
    k=GWEN_Crypt_KeyAes128_fromData(GWEN_Crypt_CryptMode_Cbc, 16, key16, sizeof(key16));
    ASSERT(k!=NULL);

    outLen=8;
    ASSERT(GWEN_Crypt_Key_Encipher(k, pt, 16, ct, &outLen)==GWEN_ERROR_BUFFER_OVERFLOW);
    outLen=16;
    ASSERT(GWEN_Crypt_Key_Encipher(k, pt, 16, ct, &outLen)==0);
    outLen=8;
    ASSERT(GWEN_Crypt_Key_Decipher(k, ct, 16, dec, &outLen)==GWEN_ERROR_BUFFER_OVERFLOW);

    /* Round-trip through generic GWEN_Crypt_KeySym_fromDb must open AES128, not wrong enum */
    db=GWEN_DB_Group_new("key");
    ASSERT(GWEN_Crypt_KeySym_toDb(k, db)==0);
    k2=GWEN_Crypt_KeySym_fromDb(GWEN_Crypt_CryptMode_Cbc, db);
    ASSERT(k2!=NULL);
    GWEN_Crypt_KeyAes128_SetIV(k2, NULL, 0);
    outLen=16;
    ASSERT(GWEN_Crypt_Key_Decipher(k2, ct, 16, dec, &outLen)==0);
    ASSERT(memcmp(pt, dec, 16)==0);
    GWEN_Crypt_Key_free(k2);
    GWEN_DB_Group_free(db);

    /* SetKeyData error (invalid key length 3 for AES128) must NOT free k */
    ASSERT(GWEN_Crypt_KeyAes128_SetKeyData(k, key16, 3)<0);
    GWEN_Crypt_Key_free(k);

    /* SmallTresor negative cryptIterations must fail cleanly */
    outBuf=GWEN_Buffer_new(0, 64, 0, 1);
    ASSERT(GWEN_SmallTresor_Decrypt(pt, 16, "pw", outBuf, 1, -1)<0);
    GWEN_Buffer_free(outBuf);
  }

  /* 5. Similarity div-by-zero, ConvertCharset 3x expansion, Gui_ConvertString fixed buffer, Date/Timestamp & OS */
  {
    GWEN_BUFFER *cb;
    GWEN_BUFFER *fixed;
    char fixedRaw[4];
    char tmpSmall[4];
    const char euros[4]={(char)0xa4, (char)0xa4, (char)0xa4, (char)0xa4};
    char tmpDir[256];
    char lockPath[320];
    GWEN_FSLOCK *fl;

    ASSERT(GWEN_Text_CheckSimilarity("", "", 0)==100.0);

    cb=GWEN_Buffer_new(0, 8, 0, 1);
    ASSERT(GWEN_Text_ConvertCharset("ISO-8859-15", "UTF-8", euros, 4, cb)==0);
#ifdef HAVE_ICONV
    ASSERT(GWEN_Buffer_GetUsedBytes(cb)==12);
#endif
    GWEN_Buffer_free(cb);

    fixed=GWEN_Buffer_new(fixedRaw, (uint32_t)sizeof(fixedRaw), 0, 0);
    GWEN_Buffer_SubMode(fixed, GWEN_BUFFER_MODE_DYNAMIC | GWEN_BUFFER_MODE_ABORT_ON_MEMFULL);
    ASSERT(GWEN_Gui_ConvertString(euros, 4, fixed, "ISO-8859-15", "UTF-8")<0);
    GWEN_Buffer_free(fixed);

    ASSERT(GWEN_Date_fromString("2026AB01")==NULL);
    ASSERT(GWEN_Date_fromStringWithTemplate("99999999999999999999-01-01", "*Y-MM-DD")==NULL);
    ASSERT(GWEN_Timestamp_fromString("20260101XX0000")==NULL);

    memset(tmpSmall, 'Z', sizeof(tmpSmall));
    ASSERT(GWEN_Directory_GetTmpDirectory(tmpSmall, sizeof(tmpSmall))==0);
    ASSERT(tmpSmall[sizeof(tmpSmall)-1]=='\0');

#ifndef OS_WIN32
    {
      GWEN_INETADDRESS *ia;
      char addrBuf[32];

      ia=GWEN_InetAddr_new(GWEN_AddressFamilyUnix);
      ASSERT(ia!=NULL);
      ASSERT(GWEN_InetAddr_GetAddress(ia, addrBuf, sizeof(addrBuf))==0);
      GWEN_InetAddr_free(ia);
    }
#endif

    ASSERT(GWEN_Directory_GetTmpDirectory(tmpDir, sizeof(tmpDir))==0);
#ifndef OS_WIN32
    snprintf(lockPath, sizeof(lockPath), "%s/gwen-testlib-lock-%ld", tmpDir, (long)getpid());
#else
    snprintf(lockPath, sizeof(lockPath), "%s\\gwen-testlib-lock", tmpDir);
#endif
    fl=GWEN_FSLock_new(lockPath, GWEN_FSLock_TypeFile);
    ASSERT(fl!=NULL);
    ASSERT(GWEN_FSLock_Lock(fl, 1000, 0)==GWEN_FSLock_ResultOk);
    ASSERT(GWEN_FSLock_Unlock(fl)==GWEN_FSLock_ResultOk);
    GWEN_FSLock_free(fl);
  }

  /* 6. PIN transforms, Date/Timestamp/TLV/Tag16/Padd/KeySym/SmallTresor/CryptMsg/SocketSet hardening */
  {
    unsigned char pinBuf[16];
    unsigned int pinLen;
    GWEN_BUFFER *b;
    GWEN_BUFFER *enc;
    GWEN_BUFFER *dec;
    GWEN_TLV *tlv;
    GWEN_CRYPT_KEY *gk;
    GWEN_CRYPTHEAD *ch;
    GWEN_SIGHEAD *sh;
    GWEN_SOCKETSET *ss;
    const uint8_t bigTlv5[7]={0x04, 0x85, 0x01, 0x00, 0x00, 0x00, 0x00};
    const uint8_t dupCh[]={
      0x01, 0x03, 0x00, 'k', 'e', 'y',
      0x01, 0x03, 0x00, 'k', '2', '2',
      0x04, 0x04, 0x00, 1, 2, 3, 4,
      0x04, 0x04, 0x00, 5, 6, 7, 8
    };
    const uint8_t dupSh[]={
      0x01, 0x02, 0x00, 'k', '1',
      0x01, 0x02, 0x00, 'k', '2',
      0x04, 0x11, 0x00, '2','0','2','6','0','1','0','1','-','0','0',':','0','0',':','0','0',
      0x04, 0x11, 0x00, '2','0','2','6','0','1','0','2','-','0','0',':','0','0',':','0','0'
    };

    /* PIN transforms: valid round-trips and bounds checks */
    memset(pinBuf, 0, sizeof(pinBuf));
    memcpy(pinBuf, "12345", 5);
    pinLen=5;
    ASSERT(GWEN_Crypt_TransformPin(GWEN_Crypt_PinEncoding_Ascii, GWEN_Crypt_PinEncoding_FPin2,
                                   pinBuf, sizeof(pinBuf), &pinLen)==0);
    ASSERT(pinLen==8);
    ASSERT(GWEN_Crypt_TransformPin(GWEN_Crypt_PinEncoding_FPin2, GWEN_Crypt_PinEncoding_Ascii,
                                   pinBuf, sizeof(pinBuf), &pinLen)==0);
    ASSERT(pinLen==5 && memcmp(pinBuf, "12345", 5)==0);

    ASSERT(GWEN_Crypt_TransformPin(GWEN_Crypt_PinEncoding_Ascii, GWEN_Crypt_PinEncoding_Bcd,
                                   pinBuf, sizeof(pinBuf), &pinLen)==0);
    ASSERT(GWEN_Crypt_TransformPin(GWEN_Crypt_PinEncoding_Bcd, GWEN_Crypt_PinEncoding_Ascii,
                                   pinBuf, sizeof(pinBuf), &pinLen)==0);
    ASSERT(pinLen==5 && memcmp(pinBuf, "12345", 5)==0);

    ASSERT(GWEN_Crypt_TransformPin(GWEN_Crypt_PinEncoding_Ascii, GWEN_Crypt_PinEncoding_Bin,
                                   pinBuf, sizeof(pinBuf), &pinLen)==0);
    ASSERT(GWEN_Crypt_TransformPin(GWEN_Crypt_PinEncoding_Bin, GWEN_Crypt_PinEncoding_Ascii,
                                   pinBuf, sizeof(pinBuf), &pinLen)==0);
    ASSERT(pinLen==5 && memcmp(pinBuf, "12345", 5)==0);

    /* Zero-length FPIN2 decode & OOB pinLen > bufLength & NULL args */
    memset(pinBuf, 0xff, 8);
    pinBuf[0]=0x20;
    pinLen=8;
    ASSERT(GWEN_Crypt_TransformPin(GWEN_Crypt_PinEncoding_FPin2, GWEN_Crypt_PinEncoding_Ascii,
                                   pinBuf, 8, &pinLen)==0 && pinLen==0);
    pinLen=14;
    ASSERT(GWEN_Crypt_TransformPin(GWEN_Crypt_PinEncoding_Ascii, GWEN_Crypt_PinEncoding_FPin2,
                                   pinBuf, 8, &pinLen)<0);
    pinLen=100;
    ASSERT(GWEN_Crypt_TransformPin(GWEN_Crypt_PinEncoding_Ascii, GWEN_Crypt_PinEncoding_Bin,
                                   pinBuf, 8, &pinLen)<0);
    ASSERT(GWEN_Crypt_TransformPin(GWEN_Crypt_PinEncoding_Ascii, GWEN_Crypt_PinEncoding_Bcd,
                                   NULL, 8, &pinLen)<0);

    /* Date / Timestamp bounds */
    ASSERT(GWEN_Date_fromGregorian(0, 1, 1)==NULL);
    ASSERT(GWEN_Date_fromGregorian(10000, 1, 1)==NULL);
    ASSERT(GWEN_Date_fromJulian(-1)==NULL);
    ASSERT(GWEN_Date_fromJulian(99999999)==NULL);
    ASSERT(GWEN_Date_DaysInYear(NULL)==0);
    {
      GWEN_DATE *dtChk;

      dtChk=GWEN_Date_fromGregorian(2026, 7, 15);
      ASSERT(dtChk!=NULL);
      GWEN_Date_AddDays(dtChk, 2147483647);
      ASSERT(GWEN_Date_GetYear(dtChk)==2026 && GWEN_Date_GetMonth(dtChk)==7 && GWEN_Date_GetDay(dtChk)==15);
      GWEN_Date_SubDays(dtChk, 2147483647);
      ASSERT(GWEN_Date_GetYear(dtChk)==2026 && GWEN_Date_GetMonth(dtChk)==7 && GWEN_Date_GetDay(dtChk)==15);
      GWEN_Date_free(dtChk);
    }
    ASSERT(GWEN_Timestamp_new(2026, 99, 1, 0, 0, 0)==NULL);
    ASSERT(GWEN_Timestamp_new(10000, 1, 1, 0, 0, 0)==NULL);
    ASSERT(GWEN_Timestamp_fromInt64(-1)==NULL);

    /* TLV 64-bit length overflow in ReadHeader */
    tlv=GWEN_TLV_new();
    ASSERT(GWEN_TLV_ReadHeader(tlv, bigTlv5, sizeof(bigTlv5), 1)<0);
    GWEN_TLV_free(tlv);

    /* Tag16 NULL / invalid startPos / >64KiB checks */
    ASSERT(GWEN_Tag16_newCopy(1, 4, NULL)==NULL);
    ASSERT(GWEN_Tag16_fromBuffer2(NULL, 10, 1)==NULL);
    b=GWEN_Buffer_new(0, 64, 0, 1);
    ASSERT(GWEN_Tag16_EndTagInBuffer(0, NULL)<0);
    ASSERT(GWEN_Tag16_EndTagInBuffer(-1, b)<0);
    ASSERT(GWEN_Tag16_EndTagInBuffer(0, b)<0);

    /* Padd negative dstSize / invalid block size checks */
    ASSERT(GWEN_Padd_PaddWithIso9796_2(b, -1)<0);
    ASSERT(GWEN_Padd_PaddWithPkcs1Bt1(b, -1)<0);
    ASSERT(GWEN_Padd_PaddWithPkcs1Bt2(b, -1)<0);
    ASSERT(GWEN_Padd_PaddWithAnsiX9_23ToMultipleOf(b, 0)<0);
    ASSERT(GWEN_Padd_PaddWithAnsiX9_23ToMultipleOf(b, 256)<0);
    ASSERT(GWEN_Padd_PaddWithZkaToMultipleOf(b, 0)<0);
    ASSERT(GWEN_Padd_PaddWithZkaToMultipleOf(b, 256)<0);
    GWEN_Buffer_free(b);

    /* KeySym_Generate must use matching malloc/free allocator (verified under ASan) */
    gk=GWEN_Crypt_KeyAes128_Generate(GWEN_Crypt_CryptMode_Cbc, 16, 0);
    ASSERT(gk!=NULL);
    GWEN_Crypt_Key_free(gk);

    /* SmallTresor round-trip and slen > 0xffff guard */
    enc=GWEN_Buffer_new(0, 256, 0, 1);
    dec=GWEN_Buffer_new(0, 256, 0, 1);
    ASSERT(GWEN_SmallTresor_Encrypt((const uint8_t *)"hello-tresor", 12, "pw", enc, 2, 1)==0);
    ASSERT(GWEN_SmallTresor_Decrypt((const uint8_t *)GWEN_Buffer_GetStart(enc),
                                    GWEN_Buffer_GetUsedBytes(enc), "pw", dec, 2, 1)==0);
    ASSERT(GWEN_Buffer_GetUsedBytes(dec)==12 && memcmp(GWEN_Buffer_GetStart(dec), "hello-tresor", 12)==0);
    ASSERT(GWEN_SmallTresor_Encrypt((const uint8_t *)"x", 0x10000U, "pw", enc, 1, 1)<0);
    GWEN_Buffer_free(dec);
    GWEN_Buffer_free(enc);

    /* Duplicate TLVs in CryptHead/SigHead/SigTail must not leak (verified under LSan) */
    ch=GWEN_CryptHead_fromBuffer(dupCh, (uint32_t)sizeof(dupCh));
    ASSERT(ch!=NULL && strcmp(GWEN_CryptHead_GetKeyName(ch), "k22")==0);
    GWEN_CryptHead_free(ch);
    sh=GWEN_SigHead_fromBuffer(dupSh, (uint32_t)sizeof(dupSh));
    ASSERT(sh!=NULL && strcmp(GWEN_SigHead_GetKeyName(sh), "k2")==0);
    GWEN_SigHead_free(sh);

    /* SocketSet_Clear must reset count */
    ss=GWEN_SocketSet_new();
    ASSERT(ss!=NULL);
    ASSERT(GWEN_SocketSet_Clear(ss)==0);
    ASSERT(GWEN_SocketSet_GetSocketCount(ss)==0);
    GWEN_SocketSet_free(ss);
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

  return check_crypto_tlv_os_security();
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



/***************************************************************************
 $RCSfile$
                             -------------------
    cvs         : $Id: crypttoken.h 1113 2007-01-10 09:14:16Z martin $
    begin       : Wed Mar 16 2005
    copyright   : (C) 2005 by Martin Preuss
    email       : martin@libchipcard.de

 ***************************************************************************
 *          Please see toplevel file COPYING for license details           *
 ***************************************************************************/

#ifdef HAVE_CONFIG_H
# include <config.h>
#endif


#include "cryptdefs_p.h"
#include <gwenhywfar/misc.h>
#include <gwenhywfar/debug.h>

#include <gwenhywfar/mdigest.h>

#include <gcrypt.h>




GWEN_CRYPT_PINTYPE GWEN_Crypt_PinType_fromString(const char *s)
{
  assert(s);
  if (strcasecmp(s, "none")==0)
    return GWEN_Crypt_PinType_None;
  else if (strcasecmp(s, "access")==0)
    return GWEN_Crypt_PinType_Access;
  else if (strcasecmp(s, "manage")==0)
    return GWEN_Crypt_PinType_Manage;
  return GWEN_Crypt_PinType_Unknown;
}



const char *GWEN_Crypt_PinType_toString(GWEN_CRYPT_PINTYPE pt)
{
  switch (pt) {
  case GWEN_Crypt_PinType_None:
    return "none";
  case GWEN_Crypt_PinType_Access:
    return "access";
  case GWEN_Crypt_PinType_Manage:
    return "manage";
  default:
    return "unknown";
  }
}



GWEN_CRYPT_PINENCODING GWEN_Crypt_PinEncoding_fromString(const char *s)
{
  assert(s);
  if (strcasecmp(s, "none")==0)
    return GWEN_Crypt_PinEncoding_None;
  else if (strcasecmp(s, "bin")==0)
    return GWEN_Crypt_PinEncoding_Bin;
  else if (strcasecmp(s, "bcd")==0)
    return GWEN_Crypt_PinEncoding_Bcd;
  else if (strcasecmp(s, "ascii")==0)
    return GWEN_Crypt_PinEncoding_Ascii;
  else if (strcasecmp(s, "fpin2")==0)
    return GWEN_Crypt_PinEncoding_FPin2;
  return GWEN_Crypt_PinEncoding_Unknown;
}



const char *GWEN_Crypt_PinEncoding_toString(GWEN_CRYPT_PINENCODING pe)
{
  switch (pe) {
  case GWEN_Crypt_PinEncoding_None:
    return "none";
  case GWEN_Crypt_PinEncoding_Bin:
    return "bin";
  case GWEN_Crypt_PinEncoding_Bcd:
    return "bcd";
  case GWEN_Crypt_PinEncoding_Ascii:
    return "ascii";
  case GWEN_Crypt_PinEncoding_FPin2:
    return "fpin2";
  default:
    return "unknown";
  }
}



static void _cryptDefsWipeMem(void *ptr, size_t len)
{
  volatile unsigned char *p=(volatile unsigned char *)ptr;

  while (len--)
    *p++=0;
}



int GWEN_Crypt__TransformFromBCD(unsigned char *buffer,
                                 unsigned int bufLength,
                                 unsigned int *pinLength)
{
  unsigned char *newBuf;
  unsigned char *p;
  unsigned int newSize;
  unsigned int i;
  unsigned int cnt=0;

  if (buffer==NULL || pinLength==NULL)
    return GWEN_ERROR_INVALID;
  if (*pinLength==0)
    return 0;
  if (*pinLength>bufLength) {
    DBG_ERROR(GWEN_LOGDOMAIN, "PIN length exceeds buffer length (%u>%u)",
              *pinLength, bufLength);
    return GWEN_ERROR_BUFFER_OVERFLOW;
  }
  if (*pinLength>((unsigned int)-1)/2U) {
    DBG_ERROR(GWEN_LOGDOMAIN, "PIN length overflow (%u)", *pinLength);
    return GWEN_ERROR_BUFFER_OVERFLOW;
  }

  newSize=*pinLength*2U;
  newBuf=(unsigned char *)malloc(newSize);
  if (newBuf==NULL)
    return GWEN_ERROR_MEMORY_FULL;
  p=newBuf;
  for (i=0; i<*pinLength; i++) {
    unsigned char c1;
    unsigned char c2;

    c1=buffer[i];
    /* 1st digit */
    c2=(c1 & 0xf0)>>4;
    if (c2==0x0f)
      break;
    *(p++)=c2+'0';
    cnt++;
    /* 2nd digit */
    c2=(c1 & 0x0f);
    if (c2==0x0f)
      break;
    *(p++)=c2+'0';
    cnt++;
  }

  if (cnt>bufLength) {
    DBG_ERROR(GWEN_LOGDOMAIN, "Converted pin is too long (%u>%u)",
              cnt, bufLength);
    _cryptDefsWipeMem(newBuf, newSize);
    free(newBuf);
    return GWEN_ERROR_BUFFER_OVERFLOW;
  }

  _cryptDefsWipeMem(buffer, bufLength);
  if (cnt>0)
    memmove(buffer, newBuf, cnt);
  *pinLength=cnt;
  _cryptDefsWipeMem(newBuf, newSize);
  free(newBuf);
  return 0;
}



int GWEN_Crypt__TransformFromFPIN2(unsigned char *buffer,
                                   unsigned int bufLength,
                                   unsigned int *pinLength)
{
  unsigned char *newBuf;
  unsigned char *p;
  unsigned int newSize;
  unsigned int i;
  unsigned int cnt=0;
  unsigned int len;

  if (buffer==NULL || pinLength==NULL)
    return GWEN_ERROR_INVALID;
  if (bufLength<8 || *pinLength>bufLength || *pinLength<8) {
    DBG_ERROR(GWEN_LOGDOMAIN, "Invalid FPIN2 length (%u, bufLength=%u)",
              *pinLength, bufLength);
    return GWEN_ERROR_INVALID;
  }
  len=(buffer[0] & 0x0f);
  if (len==0) {
    _cryptDefsWipeMem(buffer, bufLength);
    *pinLength=0;
    return 0;
  }
  newSize=len*2U;
  newBuf=(unsigned char *)malloc(newSize);
  if (newBuf==NULL)
    return GWEN_ERROR_MEMORY_FULL;
  p=newBuf;
  for (i=1; i<8; i++) {
    unsigned char c1;
    unsigned char c2;

    if (cnt>=len)
      break;

    c1=buffer[i];
    /* 1st digit */
    c2=(c1 & 0xf0)>>4;
    if (c2==0x0f)
      break;
    *(p++)=c2+'0';
    cnt++;
    if (cnt>=len)
      break;

    /* 2nd digit */
    c2=(c1 & 0x0f);
    if (c2==0x0f)
      break;
    *(p++)=c2+'0';
    cnt++;
  }

  if (cnt>bufLength) {
    DBG_ERROR(GWEN_LOGDOMAIN, "Converted pin is too long (%u>%u)",
              cnt, bufLength);
    _cryptDefsWipeMem(newBuf, newSize);
    free(newBuf);
    return GWEN_ERROR_BUFFER_OVERFLOW;
  }

  _cryptDefsWipeMem(buffer, bufLength);
  if (cnt>0)
    memmove(buffer, newBuf, cnt);
  _cryptDefsWipeMem(newBuf, newSize);
  free(newBuf);
  *pinLength=cnt;
  return 0;
}



int GWEN_Crypt__TransformFromBin(unsigned char *buffer,
                                 unsigned int bufLength,
                                 unsigned int *pinLength)
{
  unsigned int i;
  unsigned char *newBuf;
  unsigned char *p;
  unsigned int newSize;

  if (buffer==NULL || pinLength==NULL)
    return GWEN_ERROR_INVALID;
  if (*pinLength==0)
    return 0;
  if (*pinLength>bufLength) {
    DBG_ERROR(GWEN_LOGDOMAIN, "PIN length exceeds buffer length (%u>%u)",
              *pinLength, bufLength);
    return GWEN_ERROR_BUFFER_OVERFLOW;
  }

  newSize=*pinLength;
  newBuf=(unsigned char *)malloc(newSize);
  if (newBuf==NULL)
    return GWEN_ERROR_MEMORY_FULL;
  p=newBuf;

  for (i=0; i<*pinLength; i++) {
    unsigned char c;

    c=buffer[i];
    if (c>9) {
      DBG_ERROR(GWEN_LOGDOMAIN, "Invalid element in pin (a digit > 9)");
      _cryptDefsWipeMem(newBuf, newSize);
      free(newBuf);
      return GWEN_ERROR_INVALID;
    }
    *(p++)=c+'0';
  }
  _cryptDefsWipeMem(buffer, bufLength);
  memmove(buffer, newBuf, *pinLength);
  _cryptDefsWipeMem(newBuf, newSize);
  free(newBuf);

  return 0;
}



int GWEN_Crypt__TransformToBCD(unsigned char *buffer,
                               unsigned int bufLength,
                               unsigned int *pinLength)
{
  unsigned char *newBuf;
  unsigned char *p;
  unsigned int newSize;
  unsigned int i;
  unsigned int cnt=0;

  if (buffer==NULL || pinLength==NULL)
    return GWEN_ERROR_INVALID;
  if (*pinLength>bufLength) {
    DBG_ERROR(GWEN_LOGDOMAIN, "PIN length exceeds buffer length (%u>%u)",
              *pinLength, bufLength);
    return GWEN_ERROR_BUFFER_OVERFLOW;
  }

  newSize=(*pinLength/2U)+1U;
  newBuf=(unsigned char *)malloc(newSize);
  if (newBuf==NULL)
    return GWEN_ERROR_MEMORY_FULL;
  memset(newBuf, 0xff, newSize);
  p=newBuf;
  i=0;
  while (i<*pinLength) {
    unsigned char c1;
    unsigned char c2;

    /* 1st digit */
    c1=buffer[i];
    if (c1<'0' || c1>'9') {
      DBG_ERROR(GWEN_LOGDOMAIN, "Invalid element in pin (a non-number character)");
      _cryptDefsWipeMem(newBuf, newSize);
      free(newBuf);
      return GWEN_ERROR_INVALID;
    }
    c1-='0';
    c1=c1<<4;
    *p=c1+0x0f; /* don't incement yet */
    cnt++; /* only increment once !! */
    i++;
    if (i>=*pinLength)
      break;

    /* 2nd digit */
    c2=buffer[i];
    if (c2<'0' || c2>'9') {
      DBG_ERROR(GWEN_LOGDOMAIN, "Invalid element in pin (a non-number character)");
      _cryptDefsWipeMem(newBuf, newSize);
      free(newBuf);
      return GWEN_ERROR_INVALID;
    }
    c2-='0';
    c1|=(c2 & 0x0f);
    *(p++)=c1;
    i++;
  }

  if (cnt>bufLength) {
    DBG_ERROR(GWEN_LOGDOMAIN, "Converted pin is too long (%u>%u)",
              cnt, bufLength);
    _cryptDefsWipeMem(newBuf, newSize);
    free(newBuf);
    return GWEN_ERROR_BUFFER_OVERFLOW;
  }

  _cryptDefsWipeMem(buffer, bufLength);
  for (i=0; i<cnt; i++)
    buffer[i]=newBuf[i];
  *pinLength=cnt;
  _cryptDefsWipeMem(newBuf, newSize);
  free(newBuf);
  return 0;
}



int GWEN_Crypt__TransformToFPIN2(unsigned char *buffer,
                                 unsigned int bufLength,
                                 unsigned int *pinLength)
{
  unsigned char *newBuf;
  unsigned char *p;
  unsigned int newSize;
  unsigned int i;

  if (buffer==NULL || pinLength==NULL)
    return GWEN_ERROR_INVALID;
  if (*pinLength>bufLength) {
    DBG_ERROR(GWEN_LOGDOMAIN, "PIN length exceeds buffer length (%u>%u)",
              *pinLength, bufLength);
    return GWEN_ERROR_BUFFER_OVERFLOW;
  }
  if (*pinLength>14) {
    DBG_ERROR(GWEN_LOGDOMAIN, "Pin too long for FPIN2 (%u>14)",
              *pinLength);
    return GWEN_ERROR_INVALID;
  }
  if (8>bufLength) {
    DBG_ERROR(GWEN_LOGDOMAIN, "Converted pin is too long (8>%u)",
              bufLength);
    return GWEN_ERROR_BUFFER_OVERFLOW;
  }

  newSize=8;
  newBuf=(unsigned char *)malloc(newSize);
  if (newBuf==NULL)
    return GWEN_ERROR_MEMORY_FULL;
  memset(newBuf, 0xff, newSize);
  p=newBuf;
  *(p++)=(unsigned char)(0x20+*pinLength);
  i=0;
  while (i<*pinLength) {
    unsigned char c1;
    unsigned char c2;

    /* 1st digit */
    c1=buffer[i];
    if (c1<'0' || c1>'9') {
      DBG_ERROR(GWEN_LOGDOMAIN, "Invalid element in pin (a non-number character)");
      _cryptDefsWipeMem(newBuf, newSize);
      free(newBuf);
      return GWEN_ERROR_INVALID;
    }
    c1-='0';
    c1=c1<<4;
    *p=c1+0x0f; /* don't incement yet */
    i++;
    if (i>=*pinLength)
      break;

    /* 2nd digit */
    c2=buffer[i];
    if (c2<'0' || c2>'9') {
      DBG_ERROR(GWEN_LOGDOMAIN, "Invalid element in pin (a non-number character)");
      _cryptDefsWipeMem(newBuf, newSize);
      free(newBuf);
      return GWEN_ERROR_INVALID;
    }
    c2-='0';
    c1|=(c2 & 0x0f);
    *(p++)=c1;
    i++;
  }

  _cryptDefsWipeMem(buffer, bufLength);
  for (i=0; i<8; i++)
    buffer[i]=newBuf[i];
  *pinLength=8;
  _cryptDefsWipeMem(newBuf, newSize);
  free(newBuf);
  return 0;

}



int GWEN_Crypt__TransformToBin(unsigned char *buffer,
                               unsigned int bufLength,
                               unsigned int *pinLength)
{
  unsigned int i;
  unsigned char *newBuf;
  unsigned char *p;
  unsigned int newSize;

  if (buffer==NULL || pinLength==NULL)
    return GWEN_ERROR_INVALID;
  if (*pinLength==0)
    return 0;
  if (*pinLength>bufLength) {
    DBG_ERROR(GWEN_LOGDOMAIN, "PIN length exceeds buffer length (%u>%u)",
              *pinLength, bufLength);
    return GWEN_ERROR_BUFFER_OVERFLOW;
  }

  newSize=*pinLength;
  newBuf=(unsigned char *)malloc(newSize);
  if (newBuf==NULL)
    return GWEN_ERROR_MEMORY_FULL;
  p=newBuf;

  for (i=0; i<*pinLength; i++) {
    unsigned char c;

    c=buffer[i];
    if (c<'0' || c>'9') {
      DBG_ERROR(GWEN_LOGDOMAIN, "Invalid element in pin (a non-number character)");
      _cryptDefsWipeMem(newBuf, newSize);
      free(newBuf);
      return GWEN_ERROR_INVALID;
    }
    *(p++)=c-'0';
  }
  _cryptDefsWipeMem(buffer, bufLength);
  memmove(buffer, newBuf, *pinLength);
  _cryptDefsWipeMem(newBuf, newSize);
  free(newBuf);

  return 0;
}



int GWEN_Crypt_TransformPin(GWEN_CRYPT_PINENCODING peSrc,
                            GWEN_CRYPT_PINENCODING peDst,
                            unsigned char *buffer,
                            unsigned int bufLength,
                            unsigned int *pinLength)
{
  int rv;

  if (buffer==NULL || pinLength==NULL)
    return GWEN_ERROR_INVALID;
  if (*pinLength>bufLength)
    return GWEN_ERROR_BUFFER_OVERFLOW;
  if (peSrc==peDst)
    return 0;

  switch (peSrc) {
  case GWEN_Crypt_PinEncoding_Bin:
    rv=GWEN_Crypt__TransformFromBin(buffer, bufLength, pinLength);
    break;
  case GWEN_Crypt_PinEncoding_Bcd:
    rv=GWEN_Crypt__TransformFromBCD(buffer, bufLength, pinLength);
    break;
  case GWEN_Crypt_PinEncoding_Ascii:
    rv=0;
    break;
  case GWEN_Crypt_PinEncoding_FPin2:
    rv=GWEN_Crypt__TransformFromFPIN2(buffer, bufLength, pinLength);
    break;
  default:
    DBG_ERROR(GWEN_LOGDOMAIN,
              "Unhandled source encoding \"%s\"",
              GWEN_Crypt_PinEncoding_toString(peSrc));
    return GWEN_ERROR_INVALID;
  }
  if (rv) {
    DBG_INFO(GWEN_LOGDOMAIN, "here (%d)", rv);
    return rv;
  }

  switch (peDst) {
  case GWEN_Crypt_PinEncoding_Bin:
    rv=GWEN_Crypt__TransformToBin(buffer, bufLength, pinLength);
    break;
  case GWEN_Crypt_PinEncoding_Bcd:
    rv=GWEN_Crypt__TransformToBCD(buffer, bufLength, pinLength);
    break;
  case GWEN_Crypt_PinEncoding_Ascii:
    rv=0;
    break;
  case GWEN_Crypt_PinEncoding_FPin2:
    rv=GWEN_Crypt__TransformToFPIN2(buffer, bufLength, pinLength);
    break;
  default:
    DBG_ERROR(GWEN_LOGDOMAIN,
              "Unhandled destination encoding \"%s\"",
              GWEN_Crypt_PinEncoding_toString(peDst));
    return GWEN_ERROR_INVALID;
  }
  if (rv) {
    DBG_INFO(GWEN_LOGDOMAIN, "here (%d)", rv);
    return rv;
  }

  return 0;
}




static int GWEN_Crypt__KeyDataFromText(const char *text,
                                       unsigned char *buffer,
                                       unsigned int bufLength)
{
  GWEN_MDIGEST *md;
  int rv;

  assert(text);
  assert(buffer);
  assert(bufLength);

  switch (bufLength) {
  case 16:
    md=GWEN_MDigest_Md5_new();
    break;
  case 20:
    md=GWEN_MDigest_Rmd160_new();
    break;
  default:
    DBG_ERROR(GWEN_LOGDOMAIN, "Bad size (%d)", bufLength);
    return GWEN_ERROR_BAD_SIZE;
  }

  rv=GWEN_MDigest_Begin(md);
  if (rv) {
    DBG_INFO(GWEN_LOGDOMAIN, "here (%d)", rv);
    GWEN_MDigest_free(md);
    return rv;
  }

  rv=GWEN_MDigest_Update(md,
                         (const uint8_t *)text,
                         strlen(text));
  if (rv) {
    DBG_INFO(GWEN_LOGDOMAIN, "here (%d)", rv);
    GWEN_MDigest_free(md);
    return rv;
  }

  rv=GWEN_MDigest_End(md);
  if (rv) {
    DBG_INFO(GWEN_LOGDOMAIN, "here (%d)", rv);
    GWEN_MDigest_free(md);
    return rv;
  }

  /* get hash, copy it to given buffer */
  memmove(buffer, GWEN_MDigest_GetDigestPtr(md), bufLength);

  /* cleanup, return */
  GWEN_MDigest_free(md);
  return 0;
}



int GWEN_Crypt_KeyDataFromText(const char *text,
                               unsigned char *buffer,
                               unsigned int bufLength)
{
  if (bufLength==24) {
    int rv;

    rv=GWEN_Crypt__KeyDataFromText(text, buffer, 16);
    if (rv)
      return rv;
    memmove(buffer+16, buffer, 8);
    return rv;
  }
  else
    return GWEN_Crypt__KeyDataFromText(text, buffer, bufLength);
}



void GWEN_Crypt_Random(int quality, uint8_t *buffer, uint32_t len)
{
  enum gcry_random_level q;

  switch (quality) {
  case 0:
    q=GCRY_WEAK_RANDOM;
    break;
  case 1:
    q=GCRY_STRONG_RANDOM;
    break;
  case 2:
  default:
    q=GCRY_VERY_STRONG_RANDOM;
    break;
  }

  gcry_randomize(buffer, len, q);
}







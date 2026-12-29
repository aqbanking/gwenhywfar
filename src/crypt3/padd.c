/***************************************************************************
 begin       : Mon Jan 05 2004
 copyright   : (C) 2004 by Martin Preuss
 email       : martin@libchipcard.de

 ***************************************************************************
 *                                                                         *
 *   This library is free software; you can redistribute it and/or         *
 *   modify it under the terms of the GNU Lesser General Public            *
 *   License as published by the Free Software Foundation; either          *
 *   version 2.1 of the License, or (at your option) any later version.    *
 *                                                                         *
 *   This library is distributed in the hope that it will be useful,       *
 *   but WITHOUT ANY WARRANTY; without even the implied warranty of        *
 *   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU     *
 *   Lesser General Public License for more details.                       *
 *                                                                         *
 *   You should have received a copy of the GNU Lesser General Public      *
 *   License along with this library; if not, write to the Free Software   *
 *   Foundation, Inc., 59 Temple Place, Suite 330, Boston,                 *
 *   MA  02111-1307  USA                                                   *
 *                                                                         *
 ***************************************************************************/


#ifdef HAVE_CONFIG_H
# include <config.h>
#endif

#define DISABLE_DEBUGLOG


#include "padd_p.h"
#include <gwenhywfar/misc.h>
#include <gwenhywfar/debug.h>
#include <gwenhywfar/error.h>
#include <gwenhywfar/cryptdefs.h>
#include <gwenhywfar/text.h>

#include <string.h>
#include <stdlib.h>


static uint8_t nullarray[]= {0, 0, 0, 0, 0, 0, 0, 0};


/*
 * This code has been taken from OpenHBCI (rsakey.cpp, written by Fabian
 * Kaiser)
 */
unsigned char GWEN_Padd_permutate(unsigned char input)
{
  unsigned char leftNibble;
  unsigned char rightNibble;
  static const unsigned char lookUp[2][16] = {
    {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15},
    {14, 3, 5, 8, 9, 4, 2, 15, 0, 13, 11, 6, 7, 10, 12, 1}
  };

  rightNibble = input & 15;
  leftNibble = input & 240;
  leftNibble = leftNibble / 16;
  rightNibble = lookUp[1][rightNibble];
  leftNibble = lookUp[1][leftNibble];
  leftNibble = leftNibble * 16;

  return leftNibble + rightNibble;
}



/*
 * The original code (in C++) has been written by Fabian Kaiser for OpenHBCI
 * (file rsakey.cpp). Translated to C by Martin Preuss
 */
int GWEN_Padd_PaddWithISO9796(GWEN_BUFFER *src)
{
  unsigned char *p;
  unsigned int l;
  unsigned int i;
  unsigned char buffer[GWEN_PADD_ISO9796_KEYSIZE];
  unsigned char hash[20];
  unsigned char c;

  if (src==NULL)
    return GWEN_ERROR_INVALID;
  p=(unsigned char *)GWEN_Buffer_GetStart(src);
  l=GWEN_Buffer_GetUsedBytes(src);
  if (l!=sizeof(hash)) {
    DBG_ERROR(GWEN_LOGDOMAIN, "Invalid hash length for ISO9796 (%u != %u)",
              l, (unsigned int)sizeof(hash));
    return GWEN_ERROR_INVALID;
  }
  memmove(hash, p, l);

  /* src+src+src */
  if (GWEN_Buffer_AppendBytes(src, (const char *)hash, l)) {
    DBG_INFO(GWEN_LOGDOMAIN, "here");
    return -1;
  }

  if (GWEN_Buffer_AppendBytes(src, (const char *)hash, l)) {
    DBG_INFO(GWEN_LOGDOMAIN, "here");
    return -1;
  }

  /* src=src(20,40) */
  if (GWEN_Buffer_Crop(src, 20, 40)) {
    DBG_INFO(GWEN_LOGDOMAIN, "here");
    return -1;
  }

  memset(buffer, 0, sizeof(buffer));

  /* append redundancy */
  p=(unsigned char *)GWEN_Buffer_GetStart(src);
  for (i=0; i<=47; i++) {
    int j1, j2, j3;

    j1=1 + sizeof(buffer) - (2*i);
    j2=40-i;
    j3=sizeof(buffer) - (2*i);

    if (j1>=0 && j1<(int)sizeof(buffer) && j2>=0) {
      buffer[j1]=p[j2];
    }
    if (j3>=0 && j3<(int)sizeof(buffer) && j2>=0) {
      buffer[j3]=GWEN_Padd_permutate(p[j2]);
    }
  } /* for */

  /* copy last 16 bytes to the beginning */
  memmove(buffer, buffer+(sizeof(buffer)-16), 16);

  p=buffer;
  /* finish */
  c=p[sizeof(buffer)-1];
  c = (c & 15) * 16;
  c += 6;
  p[sizeof(buffer)-1]=c;
  p[0] = p[0] & 127;
  p[0] = p[0] | 64;
  p[sizeof(buffer) - 40] = p[sizeof(buffer) - 40] ^ 1;

  GWEN_Buffer_Reset(src);
  if (GWEN_Buffer_AppendBytes(src, (const char *)buffer, sizeof(buffer))) {
    DBG_INFO(GWEN_LOGDOMAIN, "here");
    return -1;
  }

  return 0;
}


int GWEN_Padd_PaddWithIso9796_2(GWEN_BUFFER *buf, int dstSize)
{
  unsigned int diff;
  char *p;
  unsigned int i;

  if (buf==NULL || dstSize<12 || GWEN_Buffer_GetUsedBytes(buf)>(uint32_t)dstSize-12U) {
    /*DBG_ERROR(GWEN_LOGDOMAIN, "Buffer contains too much data");*/
    return GWEN_ERROR_INVALID;
  }

  /* add trailer */
  if (GWEN_Buffer_AppendByte(buf, 0xbc)<0)
    return GWEN_ERROR_GENERIC;

  /* reset position to 0 */
  GWEN_Buffer_Rewind(buf);

  /* insert room for header */
  diff=dstSize-GWEN_Buffer_GetUsedBytes(buf)-11+1;
  if (GWEN_Buffer_InsertRoom(buf, 1+diff+1+8)) {
    DBG_ERROR(GWEN_LOGDOMAIN,
              "Could not insert room for %d bytes",
              1+diff+1+8);
    return GWEN_ERROR_GENERIC;
  }

  /* insert header and more-data-bit */
  p=GWEN_Buffer_GetStart(buf);
  *(p++)=0x60;

  /* insert padding field */
  for (i=0; i<diff; i++)
    *(p++)=0x0;
  *(p++)=0x01;

  /* insert 8 random bytes */
  GWEN_Crypt_Random(2, (uint8_t *)p, 8);
  for (i=0; i<8; i++) {
    if (*p==0)
      /* TODO: Need to find a better but yet fast way */
      *p=0xff;
    p++;
  }

  return 0;
}


int GWEN_Padd_UnpaddWithIso9796_2(GWEN_BUFFER *buf)
{
  uint32_t usedBytes;
  uint32_t l;
  uint32_t realSize;
  const uint8_t *p;
  int rv;

  if (buf==NULL)
    return GWEN_ERROR_INVALID;

  usedBytes=GWEN_Buffer_GetUsedBytes(buf);
  if (usedBytes<11) {
    DBG_ERROR(GWEN_LOGDOMAIN, "Buffer contains too few bytes");
    return GWEN_ERROR_INVALID;
  }

  p=(const uint8_t *)GWEN_Buffer_GetStart(buf);
  if (*p!=0x60) {
    DBG_ERROR(GWEN_LOGDOMAIN, "First byte is not a 0x60");
    return GWEN_ERROR_BAD_DATA;
  }
  if (p[usedBytes-1]!=0xbc) {
    DBG_ERROR(GWEN_LOGDOMAIN, "Last byte is not 0xbc");
    return GWEN_ERROR_BAD_DATA;
  }

  l=0;
  while ((1U+l)<usedBytes && p[1U+l]==0x00) {
    l++;
  }
  if ((1U+l)>=usedBytes || p[1U+l]!=0x01) {
    /*DBG_ERROR(GWEN_LOGDOMAIN, "First byte after padding is not a 0x01");*/
    return GWEN_ERROR_BAD_DATA;
  }
  if (l>usedBytes-11U) {
    DBG_ERROR(GWEN_LOGDOMAIN, "ISO9796-2 padding exceeds buffer bounds");
    return GWEN_ERROR_BAD_DATA;
  }

  realSize=usedBytes-11U-l;
  rv=GWEN_Buffer_Crop(buf, 10U+l, realSize);
  if (rv<0) {
    DBG_ERROR(GWEN_LOGDOMAIN, "Could not crop ISO9796-2 buffer (%d)", rv);
    return rv;
  }

  return 0;
}



int GWEN_Padd_PaddWithAnsiX9_23ToMultipleOf(GWEN_BUFFER *src, int y)
{
  unsigned char paddLength;
  unsigned int i;

  if (src==NULL || y<=0 || y>255) {
    DBG_ERROR(GWEN_LOGDOMAIN, "Invalid ANSI X9.23 padding block size (%d)", y);
    return GWEN_ERROR_INVALID;
  }
  paddLength=(unsigned char)((unsigned int)y-(GWEN_Buffer_GetUsedBytes(src) % (unsigned int)y));
  for (i=0; i<paddLength; i++) {
    if (GWEN_Buffer_AppendByte(src, paddLength)<0)
      return GWEN_ERROR_GENERIC;
  }
  return 0;
}



int GWEN_Padd_UnpaddWithAnsiX9_23FromMultipleOf(GWEN_BUFFER *src, int y)
{
  const uint8_t *p;
  unsigned int used;
  unsigned int newSize;
  unsigned char paddLength;
  int rv;

  if (src==NULL || y<=0 || y>255) {
    DBG_ERROR(GWEN_LOGDOMAIN, "Invalid ANSI X9.23 parameters");
    return -1;
  }

  used=GWEN_Buffer_GetUsedBytes(src);
  if (used<(unsigned int)y) {
    DBG_ERROR(GWEN_LOGDOMAIN, "Buffer too small");
    return -1;
  }

  p=(const uint8_t *)GWEN_Buffer_GetStart(src)+(used-1U);
  paddLength=*p;
  if (paddLength<1 || (int)paddLength>y || (unsigned int)paddLength>used) {
    DBG_ERROR(GWEN_LOGDOMAIN, "Invalid padding (%d bytes ?)", paddLength);
    return -1;
  }
  newSize=used-(unsigned int)paddLength;
  rv=GWEN_Buffer_Crop(src, 0, newSize);
  if (rv<0)
    return rv;
  GWEN_Buffer_SetPos(src, newSize);
  return 0;
}



int GWEN_Padd_PaddWithAnsiX9_23(GWEN_BUFFER *src)
{
  return GWEN_Padd_PaddWithAnsiX9_23ToMultipleOf(src, 8);
}



int GWEN_Padd_UnpaddWithAnsiX9_23(GWEN_BUFFER *src)
{
  return GWEN_Padd_UnpaddWithAnsiX9_23FromMultipleOf(src, 8);
}



int GWEN_Padd_PaddWithPkcs1Bt1(GWEN_BUFFER *buf, int dstSize)
{
  unsigned int diff;
  char *p;

  if (buf==NULL || dstSize<11 || GWEN_Buffer_GetUsedBytes(buf)>(uint32_t)dstSize-11U) {
    DBG_ERROR(GWEN_LOGDOMAIN, "Buffer contains too much data");
    return GWEN_ERROR_INVALID;
  }
  diff=(unsigned int)dstSize-GWEN_Buffer_GetUsedBytes(buf);
  if (diff<11) {
    /* honour minimum padding length for BT 1 of 8 bytes, plus the
     * leading and the trailing zero and the block type identifier */
    DBG_ERROR(GWEN_LOGDOMAIN,
              "Buffer contains too many bytes (diff is <11)");
    return GWEN_ERROR_INVALID;
  }

  /* reset position to 0 */
  GWEN_Buffer_Rewind(buf);
  if (GWEN_Buffer_InsertRoom(buf, diff)) {
    DBG_ERROR(GWEN_LOGDOMAIN, "Could not insert room for %d bytes", diff);
    return GWEN_ERROR_GENERIC;
  }

  p=GWEN_Buffer_GetStart(buf);
  *(p++)=0x00;
  *(p++)=0x01; /* block type 01 */
  if (diff>3) {
    memset(p, 0xff, diff-3);
    p+=diff-3;
  }
  *(p++)=0x00;

  return 0;
}



int GWEN_Padd_PaddWithPkcs1Bt2(GWEN_BUFFER *buf, int dstSize)
{
  unsigned int diff;
  char *p;
  int i;

  if (buf==NULL || dstSize<11 || GWEN_Buffer_GetUsedBytes(buf)>(uint32_t)dstSize-11U) {
    DBG_ERROR(GWEN_LOGDOMAIN, "Buffer contains too much data");
    return GWEN_ERROR_INVALID;
  }
  diff=(unsigned int)dstSize-GWEN_Buffer_GetUsedBytes(buf);
  if (diff<11) {
    /* honour minimum padding length for BT 1 of 8 bytes, plus the
     * leading and the trailing zero and the block type identifier */
    DBG_ERROR(GWEN_LOGDOMAIN,
              "Buffer contains too many bytes (diff is <11)");
    return GWEN_ERROR_INVALID;
  }

  /* reset position to 0 */
  GWEN_Buffer_Rewind(buf);
  if (GWEN_Buffer_InsertRoom(buf, diff)) {
    DBG_ERROR(GWEN_LOGDOMAIN, "Could not insert room for %d bytes", diff);
    return GWEN_ERROR_GENERIC;
  }

  p=GWEN_Buffer_GetStart(buf);
  *(p++)=0x00;
  *(p++)=0x02; /* block type 02 */
  GWEN_Crypt_Random(2, (uint8_t *)p, diff-3);
  for (i=0; i<diff-3; i++) {
    if (*p==0)
      /* TODO: Need to find a better but yet fast way */
      *p=0xff;
    p++;
  }
  *(p++)=0x00;

  return 0;
}



static int GWEN_Padd__UnpaddWithPkcs1Bt(GWEN_BUFFER *buf, uint8_t expectedBt)
{
  const uint8_t *p;
  uint32_t used;
  uint32_t len;
  uint32_t paddBytes;
  uint8_t bt;
  int rv;

  if (buf==NULL)
    return GWEN_ERROR_INVALID;
  used=GWEN_Buffer_GetUsedBytes(buf);
  if (used==0) {
    DBG_ERROR(GWEN_LOGDOMAIN, "Empty PKCS#1 buffer");
    return GWEN_ERROR_INVALID;
  }

  len=used;
  p=(const uint8_t *)GWEN_Buffer_GetStart(buf);
  if (*p==0x00) {
    p++;
    len--;
  }
  if (len<10) {
    DBG_ERROR(GWEN_LOGDOMAIN, "Too few bytes left (%u)", len);
    return GWEN_ERROR_INVALID;
  }

  bt=*p;
  if (expectedBt!=0) {
    if (bt!=expectedBt) {
      DBG_ERROR(GWEN_LOGDOMAIN, "Unexpected PKCS#1 block type 0x%02x (expected 0x%02x)", bt, expectedBt);
      return GWEN_ERROR_INVALID;
    }
  }
  else if (bt!=0x01 && bt!=0x02) {
    DBG_ERROR(GWEN_LOGDOMAIN, "Unsupported block type %02x", bt);
    return GWEN_ERROR_INVALID;
  }
  p++;
  len--;

  /* skip padding bytes */
  paddBytes=0;
  while (len>0 && *p!=0x00) {
    if (bt==0x01 && *p!=0xff) {
      DBG_ERROR(GWEN_LOGDOMAIN, "Invalid PKCS#1 BT1 padding byte 0x%02x", *p);
      return GWEN_ERROR_INVALID;
    }
    p++;
    len--;
    paddBytes++;
  }

  if (len==0 || *p!=0x00) {
    DBG_ERROR(GWEN_LOGDOMAIN, "Bad padding (missing 0x00 separator)");
    return GWEN_ERROR_INVALID;
  }
  p++;
  len--;

  if (paddBytes<8) {
    /* at least 8 padding bytes are needed */
    DBG_ERROR(GWEN_LOGDOMAIN, "Bad padding (too few padding bytes)");
    return GWEN_ERROR_INVALID;
  }

  rv=GWEN_Buffer_Crop(buf, used-len, len);
  if (rv<0) {
    DBG_ERROR(GWEN_LOGDOMAIN, "Could not crop PKCS#1 buffer (%d)", rv);
    return rv;
  }

  return 0;
}



int GWEN_Padd__UnpaddWithPkcs1Bt1Or2(GWEN_BUFFER *buf)
{
  return GWEN_Padd__UnpaddWithPkcs1Bt(buf, 0);
}



int GWEN_Padd_UnpaddWithPkcs1Bt1(GWEN_BUFFER *src)
{
  return GWEN_Padd__UnpaddWithPkcs1Bt(src, 0x01);
}



int GWEN_Padd_UnpaddWithPkcs1Bt2(GWEN_BUFFER *src)
{
  return GWEN_Padd__UnpaddWithPkcs1Bt(src, 0x02);
}



int GWEN_Padd_MGF1(uint8_t *pDestBuffer,
                   uint32_t lDestBuffer,
                   const uint8_t *pSeed,
                   uint32_t lSeed,
                   GWEN_MDIGEST *md)
{
  uint32_t bytesLeft=lDestBuffer;
  uint32_t i;
  uint8_t counter[4];
  uint8_t *p;

  p=pDestBuffer;

  for (i=0; bytesLeft>0; i++) {
    int rv;
    uint32_t l;

    counter[0]= (uint8_t)((i>>24) & 0xff);
    counter[1]= (uint8_t)((i>>16) & 0xff);
    counter[2]= (uint8_t)((i>>8) & 0xff);
    counter[3]= (uint8_t)(i & 0xff);

    rv=GWEN_MDigest_Begin(md);
    if (rv<0) {
      DBG_INFO(GWEN_LOGDOMAIN, "here (%d)", rv);
      return rv;
    }

    rv=GWEN_MDigest_Update(md, pSeed, lSeed);
    if (rv<0) {
      DBG_INFO(GWEN_LOGDOMAIN, "here (%d)", rv);
      return rv;
    }

    rv=GWEN_MDigest_Update(md, counter, 4);
    if (rv<0) {
      DBG_INFO(GWEN_LOGDOMAIN, "here (%d)", rv);
      return rv;
    }

    rv=GWEN_MDigest_End(md);
    if (rv<0) {
      DBG_INFO(GWEN_LOGDOMAIN, "here (%d)", rv);
      return rv;
    }

    l=GWEN_MDigest_GetDigestSize(md);
    if (bytesLeft<l)
      l=bytesLeft;
    memmove(p, GWEN_MDigest_GetDigestPtr(md), l);
    bytesLeft-=l;
    p+=l;
  }

  return 0;
}



int GWEN_Padd_AddPkcs1Pss(uint8_t *pDestBuffer,
                          uint32_t lDestBuffer,
                          uint32_t nbits,
                          const uint8_t *pHash,
                          uint32_t lHash,
                          uint32_t lSalt,
                          GWEN_MDIGEST *md)
{
  uint32_t emLen;
  uint32_t digestSize;
  uint8_t *pSalt=NULL;
  uint8_t *pDB=NULL;
  uint8_t *pDbMask=NULL;
  uint32_t x;
  uint32_t i;
  uint8_t *p;
  int rv;
  uint8_t hashMBar[64];
  int numberOfBitsInByte0;

  if (pDestBuffer==NULL || md==NULL || nbits==0 || (lHash>0 && pHash==NULL)) {
    DBG_ERROR(GWEN_LOGDOMAIN, "Invalid arguments for PKCS#1 PSS encoding");
    return GWEN_ERROR_INVALID;
  }

  digestSize=GWEN_MDigest_GetDigestSize(md);
  if (digestSize==0 || digestSize>sizeof(hashMBar)) {
    DBG_ERROR(GWEN_LOGDOMAIN, "Invalid digest size (%u)", digestSize);
    return GWEN_ERROR_INVALID;
  }

  emLen=nbits/8U;
  if (nbits%8U)
    emLen++;

  if (lDestBuffer<emLen) {
    DBG_ERROR(GWEN_LOGDOMAIN, "Destination buffer too small (%u < %u)", lDestBuffer, emLen);
    return GWEN_ERROR_BUFFER_OVERFLOW;
  }

  /* adjust emLen because the maximum number of bits in emLen is length of modulus-1 */
  numberOfBitsInByte0=(int)((nbits-1U) & 0x07U);
  if (numberOfBitsInByte0==0) {
    if (emLen==0)
      return GWEN_ERROR_INVALID;
    *(pDestBuffer++)=0;
    emLen--;
  }

  if (lSalt>(uint32_t)-1-digestSize-2U || emLen<(digestSize+lSalt+2U)) {
    DBG_ERROR(GWEN_LOGDOMAIN, "Key too small for PKCS#1 PSS parameters");
    return GWEN_ERROR_INVALID;
  }

  /* generate salt */
  if (lSalt>0) {
    pSalt=(uint8_t *) malloc(lSalt);
    if (pSalt==NULL)
      return GWEN_ERROR_MEMORY_FULL;
    GWEN_Crypt_Random(2, pSalt, lSalt);
  }

  /* M'=00 00 00 00 00 00 00 00 | HASH(M) | SALT */
  rv=GWEN_MDigest_Begin(md);
  if (rv<0) {
    DBG_INFO(GWEN_LOGDOMAIN, "here (%d)", rv);
    free(pSalt);
    return rv;
  }

  rv=GWEN_MDigest_Update(md, nullarray, 8);
  if (rv<0) {
    DBG_INFO(GWEN_LOGDOMAIN, "here (%d)", rv);
    free(pSalt);
    return rv;
  }

  if (lHash>0) {
    rv=GWEN_MDigest_Update(md, pHash, lHash);
    if (rv<0) {
      DBG_INFO(GWEN_LOGDOMAIN, "here (%d)", rv);
      free(pSalt);
      return rv;
    }
  }

  if (lSalt>0) {
    rv=GWEN_MDigest_Update(md, pSalt, lSalt);
    if (rv<0) {
      DBG_INFO(GWEN_LOGDOMAIN, "here (%d)", rv);
      free(pSalt);
      return rv;
    }
  }

  rv=GWEN_MDigest_End(md);
  if (rv<0) {
    DBG_INFO(GWEN_LOGDOMAIN, "here (%d)", rv);
    free(pSalt);
    return rv;
  }
  /* hashMBar=HASH(M') */
  memmove(hashMBar,
          GWEN_MDigest_GetDigestPtr(md),
          digestSize);

  /* generate DB (PS | '01' | SALT) */
  x=emLen-digestSize-lSalt-2U;
  pDB=(uint8_t *)malloc(emLen);
  if (pDB==NULL) {
    free(pSalt);
    return GWEN_ERROR_MEMORY_FULL;
  }
  p=pDB;
  if (x>0) {
    memset(p, 0, x);
    p+=x;
  }
  *(p++)=0x01;
  if (lSalt>0) {
    memmove(p, pSalt, lSalt);
    p+=lSalt;
  }

  /* create DBMask */
  x=emLen-digestSize-1U;
  pDbMask=(uint8_t *)malloc(x);
  if (pDbMask==NULL) {
    free(pDB);
    free(pSalt);
    return GWEN_ERROR_MEMORY_FULL;
  }
  rv=GWEN_Padd_MGF1(pDbMask, x,
                    hashMBar, digestSize,
                    md);
  if (rv<0) {
    DBG_INFO(GWEN_LOGDOMAIN, "here (%d)", rv);
    free(pDbMask);
    free(pDB);
    free(pSalt);
    return rv;
  }

  /* created maskedDB in destination buffer */
  p=pDestBuffer;
  for (i=0; i<x; i++)
    *(p++)=pDB[i] ^ pDbMask[i];

  /* append hashMBar */
  memmove(p, hashMBar, digestSize);
  p+=digestSize;
  /* append '0xbc' */
  *(p++)=0xbc;

  /* adjust first byte */
  if (numberOfBitsInByte0)
    pDestBuffer[0] &= 0xff >> (8-numberOfBitsInByte0);

  free(pDbMask);
  free(pDB);
  free(pSalt);

  return (int)emLen;
}



int GWEN_Padd_VerifyPkcs1Pss(const uint8_t *pSrcBuffer,
                             uint32_t lSrcBuffer,
                             uint32_t nbits,
                             const uint8_t *pHash,
                             uint32_t lHash,
                             uint32_t lSalt,
                             GWEN_MDIGEST *md)
{
  uint32_t emLen;
  uint32_t digestSize;
  const uint8_t *pSalt;
  uint8_t *pDB;
  uint32_t x;
  uint32_t i;
  int rv;
  const uint8_t *hashMBar;
  int numberOfBitsInByte0;

  if (pSrcBuffer==NULL || md==NULL || nbits==0 || (lHash>0 && pHash==NULL)) {
    DBG_ERROR(GWEN_LOGDOMAIN, "Invalid arguments for PKCS#1 PSS verification");
    return GWEN_ERROR_INVALID;
  }

  digestSize=GWEN_MDigest_GetDigestSize(md);
  if (digestSize==0) {
    DBG_ERROR(GWEN_LOGDOMAIN, "Invalid digest size");
    return GWEN_ERROR_INVALID;
  }

  emLen=nbits/8U;
  if (nbits%8U)
    emLen++;

  /* check for length of provided data BEFORE reading pSrcBuffer[0] */
  if (lSrcBuffer<emLen) {
    DBG_ERROR(GWEN_LOGDOMAIN, "Bad padding: Provided data too small (is %u, expected %u)",
              lSrcBuffer, emLen);
    return GWEN_ERROR_BAD_DATA;
  }

  /* check for leading bits to be zero */
  numberOfBitsInByte0=(int)((nbits-1U) & 0x07U);

  if (numberOfBitsInByte0==0) {
    if (pSrcBuffer[0]!=0x00) {
      DBG_ERROR(GWEN_LOGDOMAIN, "Bad padding: leading byte must be zero");
      return GWEN_ERROR_BAD_DATA;
    }
    pSrcBuffer++;
    lSrcBuffer--;
    emLen--;
  }
  else {
    if (pSrcBuffer[0] & (0xff << numberOfBitsInByte0)) {
      DBG_ERROR(GWEN_LOGDOMAIN, "Bad padding: leading bits must be zero (%d)", numberOfBitsInByte0);
      return GWEN_ERROR_BAD_DATA;
    }
  }

  /* check for key length */
  if (lSalt>(uint32_t)-1-digestSize-2U || emLen<(digestSize+lSalt+2U)) {
    DBG_ERROR(GWEN_LOGDOMAIN, "Bad padding: Key too small for data");
    return GWEN_ERROR_BAD_DATA;
  }

  if (lSrcBuffer<emLen) {
    DBG_ERROR(GWEN_LOGDOMAIN, "Bad padding: Provided data too small after leading-byte check");
    return GWEN_ERROR_BAD_DATA;
  }

  /* verify mandatory 0xbc trailer byte per RFC 8017 Section 9.1.2 */
  if (pSrcBuffer[emLen-1U]!=0xbc) {
    DBG_ERROR(GWEN_LOGDOMAIN, "Bad padding: trailing byte is not 0xbc (0x%02x)",
              pSrcBuffer[emLen-1U]);
    return GWEN_ERROR_BAD_DATA;
  }

  /* get DB (PS | '01' | SALT) */
  x=emLen-digestSize-1U;

  pDB=(uint8_t *)malloc(x);
  if (pDB==NULL)
    return GWEN_ERROR_MEMORY_FULL;
  hashMBar=pSrcBuffer+x;
  rv=GWEN_Padd_MGF1(pDB, x,
                    hashMBar, digestSize,
                    md);
  if (rv<0) {
    DBG_INFO(GWEN_LOGDOMAIN, "here (%d)", rv);
    free(pDB);
    return rv;
  }

  /* un-XOR DB using DBMask from source buffer (EM) */
  for (i=0; i<x; i++)
    pDB[i] ^= pSrcBuffer[i];

  /* check for leading bits */
  if (numberOfBitsInByte0)
    pDB[0] &= (0xff >> (8-numberOfBitsInByte0));

  /* pDB now contains PS | '01' | SALT */

  /* recover salt: skip all '00' and wait for '01' */
  for (i=0; (i<(x-1U) && pDB[i]==0); i++);
  /* i now points to a byte which is not zero, expect it to be '01' */
  if (pDB[i]!=0x01) {
    DBG_ERROR(GWEN_LOGDOMAIN, "Bad padding: byte 0x01 missing before salt");
    free(pDB);
    return GWEN_ERROR_BAD_DATA;
  }
  i++;

  /* check for length of salt */
  if ((x-i)!=lSalt) {
    DBG_ERROR(GWEN_LOGDOMAIN, "Bad padding: bad length for salt (is %u, should be %u)",
              x-i, lSalt);
    free(pDB);
    return GWEN_ERROR_BAD_DATA;
  }

  /* get pointer to salt */
  pSalt=pDB+i;

  /* M'=00 00 00 00 00 00 00 00 | HASH(M) | SALT */
  rv=GWEN_MDigest_Begin(md);
  if (rv<0) {
    DBG_INFO(GWEN_LOGDOMAIN, "here (%d)", rv);
    free(pDB);
    return rv;
  }

  rv=GWEN_MDigest_Update(md, nullarray, 8);
  if (rv<0) {
    DBG_INFO(GWEN_LOGDOMAIN, "here (%d)", rv);
    free(pDB);
    return rv;
  }

  if (lHash) {
    rv=GWEN_MDigest_Update(md, pHash, lHash);
    if (rv<0) {
      DBG_INFO(GWEN_LOGDOMAIN, "here (%d)", rv);
      free(pDB);
      return rv;
    }
  }

  if (lSalt) {
    rv=GWEN_MDigest_Update(md, pSalt, lSalt);
    if (rv<0) {
      DBG_INFO(GWEN_LOGDOMAIN, "here (%d)", rv);
      free(pDB);
      return rv;
    }
  }

  rv=GWEN_MDigest_End(md);
  if (rv<0) {
    DBG_INFO(GWEN_LOGDOMAIN, "here (%d)", rv);
    free(pDB);
    return rv;
  }
  if (memcmp(hashMBar,
             GWEN_MDigest_GetDigestPtr(md),
             digestSize)!=0) {
    DBG_ERROR(GWEN_LOGDOMAIN, "Bad padding: hash does not match");

    free(pDB);
    return GWEN_ERROR_VERIFY;
  }

  free(pDB);

  DBG_INFO(GWEN_LOGDOMAIN, "Hash ok.");
  return 0;
}



int GWEN_Padd_ApplyPaddAlgo(const GWEN_CRYPT_PADDALGO *a, GWEN_BUFFER *buf)
{
  int rv;
  unsigned int diff;
  unsigned int bsize;
  unsigned int dstSize;
  unsigned int chunkSize;
  GWEN_CRYPT_PADDALGOID aid;

  assert(a);
  assert(buf);

  aid=GWEN_Crypt_PaddAlgo_GetId(a);
  if (aid==GWEN_Crypt_PaddAlgoId_None)
    /* short return if there is no padding to be done */
    return 0;

  chunkSize=GWEN_Crypt_PaddAlgo_GetPaddSize(a);
  if (chunkSize==0) {
    DBG_ERROR(GWEN_LOGDOMAIN, "Invalid chunk size (0)");
    return GWEN_ERROR_INVALID;
  }

  bsize=GWEN_Buffer_GetUsedBytes(buf);
  dstSize=bsize+(chunkSize-1);
  dstSize=(dstSize/chunkSize)*chunkSize;
  diff=dstSize-bsize;

  DBG_INFO(GWEN_LOGDOMAIN, "Padding with algo \"%s\"",
           GWEN_Crypt_PaddAlgoId_toString(aid));

  switch (aid) {
  case GWEN_Crypt_PaddAlgoId_None:
    rv=0;
    break;

  case GWEN_Crypt_PaddAlgoId_Iso9796_1A4:
    if (dstSize>96) {
      DBG_ERROR(GWEN_LOGDOMAIN,
                "Padding size must be <=96 bytes (is %d)",
                dstSize);
      return GWEN_ERROR_INVALID;
    }
    rv=GWEN_Padd_PaddWithISO9796(buf);
    break;

  case GWEN_Crypt_PaddAlgoId_Pkcs1_1:
    rv=GWEN_Padd_PaddWithPkcs1Bt1(buf, dstSize);
    break;

  case GWEN_Crypt_PaddAlgoId_Pkcs1_2:
    rv=GWEN_Padd_PaddWithPkcs1Bt2(buf, dstSize);
    break;

  case GWEN_Crypt_PaddAlgoId_LeftZero:
    rv=GWEN_Buffer_FillLeftWithBytes(buf, 0, diff);
    break;

  case GWEN_Crypt_PaddAlgoId_RightZero:
    rv=GWEN_Buffer_FillWithBytes(buf, 0, diff);
    break;

  case GWEN_Crypt_PaddAlgoId_AnsiX9_23:
    return GWEN_Padd_PaddWithAnsiX9_23(buf);

  case GWEN_Crypt_PaddAlgoId_Iso9796_2:
    return GWEN_Padd_PaddWithIso9796_2(buf, dstSize);

  case GWEN_Crypt_PaddAlgoId_Iso9796_1:
  default:
    DBG_INFO(GWEN_LOGDOMAIN, "Algo-Type %d (%s) not supported",
             aid, GWEN_Crypt_PaddAlgoId_toString(aid));
    return GWEN_ERROR_NOT_AVAILABLE;
  }

  if (rv) {
    DBG_ERROR(GWEN_LOGDOMAIN, "Error padding with algo %d (%s)",
              aid, GWEN_Crypt_PaddAlgoId_toString(aid));
    return GWEN_ERROR_GENERIC;
  }

  return rv;
}



int GWEN_Padd_UnapplyPaddAlgo(const GWEN_CRYPT_PADDALGO *a, GWEN_BUFFER *buf)
{
  int rv;
  GWEN_CRYPT_PADDALGOID aid;

  assert(a);
  assert(buf);

  aid=GWEN_Crypt_PaddAlgo_GetId(a);
  DBG_INFO(GWEN_LOGDOMAIN, "Unpadding with algo \"%s\"",
           GWEN_Crypt_PaddAlgoId_toString(aid));

  switch (aid) {
  case GWEN_Crypt_PaddAlgoId_None:
    rv=0;
    break;

  case GWEN_Crypt_PaddAlgoId_Pkcs1_1:
    rv=GWEN_Padd_UnpaddWithPkcs1Bt1(buf);
    break;

  case GWEN_Crypt_PaddAlgoId_Pkcs1_2:
    rv=GWEN_Padd_UnpaddWithPkcs1Bt2(buf);
    break;

  case GWEN_Crypt_PaddAlgoId_AnsiX9_23:
    return GWEN_Padd_UnpaddWithAnsiX9_23(buf);

  case GWEN_Crypt_PaddAlgoId_Iso9796_2:
    return GWEN_Padd_UnpaddWithIso9796_2(buf);

  case GWEN_Crypt_PaddAlgoId_Iso9796_1:
  case GWEN_Crypt_PaddAlgoId_LeftZero:
  case GWEN_Crypt_PaddAlgoId_RightZero:
  case GWEN_Crypt_PaddAlgoId_Iso9796_1A4:
  default:
    DBG_INFO(GWEN_LOGDOMAIN, "Algo-Type %d (%s) not supported",
             aid, GWEN_Crypt_PaddAlgoId_toString(aid));
    return GWEN_ERROR_NOT_AVAILABLE;
  }

  if (rv) {
    DBG_ERROR(GWEN_LOGDOMAIN, "Error padding with algo %d (%s)",
              aid, GWEN_Crypt_PaddAlgoId_toString(aid));
    return GWEN_ERROR_GENERIC;
  }

  return rv;
}



int GWEN_Padd_PaddWithZka(GWEN_BUFFER *src)
{
  return GWEN_Padd_PaddWithZkaToMultipleOf(src, 16);
}



int GWEN_Padd_PaddWithZkaToMultipleOf(GWEN_BUFFER *src, int y)
{
  unsigned char paddLength;
  unsigned int i;

  if (src==NULL || y<=0 || y>255) {
    DBG_ERROR(GWEN_LOGDOMAIN, "Invalid ZKA padding block size (%d)", y);
    return GWEN_ERROR_INVALID;
  }
  paddLength=(unsigned char)((unsigned int)y-(GWEN_Buffer_GetUsedBytes(src) % (unsigned int)y));
  if (paddLength>0) {
    if (GWEN_Buffer_AppendByte(src, 0x80)<0)
      return GWEN_ERROR_GENERIC;
    for (i=1; i<paddLength; i++) {
      if (GWEN_Buffer_AppendByte(src, 0x0)<0)
        return GWEN_ERROR_GENERIC;
    }
  }
  return 0;
}



int GWEN_Padd_UnpaddWithZkaFromMultipleOf(GWEN_BUFFER *buf, int y)
{
  const uint8_t *start;
  const uint8_t *p;
  unsigned int used;
  unsigned int paddLength;
  unsigned int newSize;
  int rv;

  if (buf==NULL || y<=0) {
    DBG_ERROR(GWEN_LOGDOMAIN, "Invalid ZKA padding parameters");
    return -1;
  }

  used=GWEN_Buffer_GetUsedBytes(buf);
  if (used<(unsigned int)y) {
    DBG_ERROR(GWEN_LOGDOMAIN, "Buffer too small");
    return -1;
  }

  start=(const uint8_t *)GWEN_Buffer_GetStart(buf);
  p=start+used;
  paddLength=0;

  while (p>start && paddLength<(unsigned int)y && *(p-1)==0x00) {
    paddLength++;
    p--;
  }

  /* first pad byte must be 0x80 */
  if (p==start || *(p-1)!=0x80) {
    DBG_ERROR(GWEN_LOGDOMAIN, "Invalid ZKA padding: missing 0x80 marker (%u zero bytes)", paddLength);
    return -1;
  }
  paddLength++;
  p--;

  if (paddLength==0 || paddLength>(unsigned int)y || paddLength>used) {
    DBG_ERROR(GWEN_LOGDOMAIN, "Invalid ZKA padding (%u bytes ?)", paddLength);
    return -1;
  }

  newSize=used-paddLength;
  rv=GWEN_Buffer_Crop(buf, 0, newSize);
  if (rv<0)
    return rv;
  GWEN_Buffer_SetPos(buf, newSize);
  return 0;
}



int GWEN_Padd_UnpaddWithZka(GWEN_BUFFER *buf)
{
  return GWEN_Padd_UnpaddWithZkaFromMultipleOf(buf, 16);
}



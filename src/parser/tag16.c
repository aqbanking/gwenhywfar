/***************************************************************************
    begin       : Sun Jun 13 2004
    copyright   : (C) 2024 by Martin Preuss
    email       : martin@libchipcard.de

 ***************************************************************************
 *          Please see toplevel file COPYING for license details           *
 ***************************************************************************/

#ifdef HAVE_CONFIG_H
# include <config.h>
#endif

#define DISABLE_DEBUGLOG


#include "tag16_p.h"
#include <gwenhywfar/debug.h>
#include <gwenhywfar/inherit.h>
#include <gwenhywfar/misc.h>
#include <gwenhywfar/text.h>
#include <gwenhywfar/portable_endian.h>

#include <stdlib.h>
#include <assert.h>
#include <string.h>



GWEN_LIST_FUNCTIONS(GWEN_TAG16, GWEN_Tag16)



/* ------------------------------------------------------------------------------------------------
 * forward declarations
 * ------------------------------------------------------------------------------------------------
 */

static void _writeTagToBuffer(unsigned int tagType, const uint8_t *p, int size, GWEN_BUFFER *buf);



/* ------------------------------------------------------------------------------------------------
 * code
 * ------------------------------------------------------------------------------------------------
 */

GWEN_TAG16 *GWEN_Tag16_new(void)
{
  GWEN_TAG16 *tag;

  GWEN_NEW_OBJECT(GWEN_TAG16, tag);
  GWEN_LIST_INIT(GWEN_TAG16, tag);

  return tag;
}



GWEN_TAG16 *GWEN_Tag16_newNoCopy(unsigned int tagType, unsigned int tagLength, const uint8_t *tagData)
{
  GWEN_TAG16 *tag;

  tag=GWEN_Tag16_new();
  tag->tagType=tagType;
  tag->tagLength=tagLength;
  if (tagLength) {
    tag->tagData=tagData;
    tag->dataOwned=0;
  }

  tag->tagSize=tagLength+3;
  return tag;
}



GWEN_TAG16 *GWEN_Tag16_newCopy(unsigned int tagType, unsigned int tagLength, const uint8_t *tagData)
{
  GWEN_TAG16 *tag;

  if ((tagLength>0 && tagData==NULL) || tagLength>((unsigned int)-1)-3U)
    return NULL;

  tag=GWEN_Tag16_new();
  if (tag==NULL)
    return NULL;
  tag->tagType=tagType;
  tag->tagLength=tagLength;
  if (tagLength) {
    uint8_t *p;

    p=(uint8_t *)malloc(tagLength);
    if (p==NULL) {
      GWEN_Tag16_free(tag);
      return NULL;
    }
    memmove(p, tagData, tagLength);
    tag->tagData=(const uint8_t*)p;
    tag->dataOwned=1;
  }

  tag->tagSize=tagLength+3U;
  return tag;
}






void GWEN_Tag16_free(GWEN_TAG16 *tag)
{
  if (tag) {
    if (tag->dataOwned)
      free((uint8_t*)(tag->tagData));
    GWEN_LIST_FINI(GWEN_TAG16, tag);
    GWEN_FREE_OBJECT(tag);
  }
}



unsigned int GWEN_Tag16_GetTagType(const GWEN_TAG16 *tag)
{
  return tag?(tag->tagType):0;
}



unsigned int GWEN_Tag16_GetTagLength(const GWEN_TAG16 *tag)
{
  return tag?(tag->tagLength):0;
}



unsigned int GWEN_Tag16_GetTagSize(const GWEN_TAG16 *tag)
{
  return tag?(tag->tagSize):0;
}



const void *GWEN_Tag16_GetTagData(const GWEN_TAG16 *tag)
{
  return tag?(tag->tagData):NULL;
}



GWEN_TAG16 *GWEN_Tag16_fromBuffer(GWEN_BUFFER *mbuf, GWEN_UNUSED int isBerTlv)
{
  GWEN_TAG16 *tag;

  if (mbuf==NULL)
    return NULL;
  tag=GWEN_Tag16_fromBuffer2((const uint8_t*) GWEN_Buffer_GetPosPointer(mbuf), GWEN_Buffer_GetBytesLeft(mbuf), 1);
  if (tag)
    GWEN_Buffer_IncrementPos(mbuf, tag->tagSize);
  return tag;
}



GWEN_TAG16 *GWEN_Tag16_fromBuffer2(const uint8_t *bufferPtr, uint32_t bufferLen, int doCopy)
{
  unsigned int tagType;
  unsigned int tagLength;

  if (bufferPtr==NULL || bufferLen<3) {
    DBG_ERROR(GWEN_LOGDOMAIN, "Buffer too small to contain a TAG16 object (%d < 3)", bufferLen);
    return NULL;
  }

  tagType=*(bufferPtr++);
  bufferLen--;
  tagLength=(uint16_t)(bufferPtr[0])+(bufferPtr[1]<<8);
  bufferPtr+=2;
  bufferLen-=2;
  if (bufferLen<tagLength) {
    DBG_ERROR(GWEN_LOGDOMAIN, "Buffer too small to contain complete TAG16 object with data (%d < %d)", bufferLen, tagLength);
    return NULL;
  }

  return (doCopy?GWEN_Tag16_newCopy(tagType, tagLength, bufferPtr):GWEN_Tag16_newNoCopy(tagType, tagLength, bufferPtr));
}



void GWEN_Tag16_WriteStringTagToBuffer(unsigned int tagType, const char *s, GWEN_BUFFER *buf)
{
  if (s) {
    size_t slen=strlen(s);

    if (slen>=65535U) {
      DBG_ERROR(GWEN_LOGDOMAIN, "TAG16 string too long (%lu)", (unsigned long)slen);
      return;
    }
    _writeTagToBuffer(tagType, (const uint8_t *)s, (int)(slen+1U), buf);
  }
  else
    _writeTagToBuffer(tagType, NULL, 0, buf);
}



void GWEN_Tag16_WriteUint8TagToBuffer(unsigned int tagType, uint8_t data, GWEN_BUFFER *buf)
{
  _writeTagToBuffer(tagType, (const uint8_t*) &data, 1, buf);
}



void GWEN_Tag16_WriteUint16TagToBuffer(unsigned int tagType, uint16_t data, GWEN_BUFFER *buf)
{
  uint16_t dataInLittleEndian;

  dataInLittleEndian=htole16(data);
  _writeTagToBuffer(tagType, (const uint8_t*) &dataInLittleEndian, sizeof(uint16_t), buf);
}



void GWEN_Tag16_WriteUint32TagToBuffer(unsigned int tagType, uint32_t data, GWEN_BUFFER *buf)
{
  uint32_t dataInLittleEndian;

  dataInLittleEndian=htole32(data);
  _writeTagToBuffer(tagType, (const uint8_t*) &dataInLittleEndian, sizeof(uint32_t), buf);
}



void GWEN_Tag16_WriteUint64TagToBuffer(unsigned int tagType, uint64_t data, GWEN_BUFFER *buf)
{
  uint64_t dataInLittleEndian;

  dataInLittleEndian=htole64(data);
  _writeTagToBuffer(tagType, (const uint8_t*) &dataInLittleEndian, sizeof(uint64_t), buf);
}



void GWEN_Tag16_WriteDoubleTagToBuffer(unsigned int tagType, double data, GWEN_BUFFER *buf)
{
  uint64_t dataInLittleEndian;
  union {
    double d;
    uint64_t u;
  } v;

  v.d=data;
  dataInLittleEndian=htole64(v.u);
  _writeTagToBuffer(tagType, (const uint8_t*) &dataInLittleEndian, sizeof(uint64_t), buf);
}



void GWEN_Tag16_DirectlyToBuffer(unsigned int tagType,
                                 const char *p,
                                 int size,
                                 GWEN_BUFFER *buf)
{
  if (size==-1) {
    size_t slen;

    if (p==NULL) {
      DBG_ERROR(GWEN_LOGDOMAIN, "NULL string passed to GWEN_Tag16_DirectlyToBuffer");
      return;
    }
    slen=strlen(p);
    if (slen>65535U) {
      DBG_ERROR(GWEN_LOGDOMAIN, "TAG16 payload too long (%lu)", (unsigned long)slen);
      return;
    }
    size=(int)slen;
  }
  _writeTagToBuffer(tagType, (const uint8_t *)p, size, buf);
}



uint8_t GWEN_Tag16_GetTagDataAsUint8(const GWEN_TAG16 *tag, uint8_t defaultValue)
{
  if (tag && tag->tagLength>=sizeof(uint8_t))
    return *(uint8_t*)(tag->tagData);
  return defaultValue;
}



uint16_t GWEN_Tag16_GetTagDataAsUint16(const GWEN_TAG16 *tag, uint16_t defaultValue)
{
  if (tag && tag->tagLength>=sizeof(uint16_t)) {
    uint16_t v;

    /* tag data is not necessarily aligned */
    memcpy(&v, tag->tagData, sizeof(v));
    return le16toh(v);
  }
  return defaultValue;
}



uint32_t GWEN_Tag16_GetTagDataAsUint32(const GWEN_TAG16 *tag, uint32_t defaultValue)
{
  if (tag && tag->tagLength>=sizeof(uint32_t)) {
    uint32_t v;

    /* tag data is not necessarily aligned */
    memcpy(&v, tag->tagData, sizeof(v));
    return le32toh(v);
  }
  return defaultValue;
}



uint64_t GWEN_Tag16_GetTagDataAsUint64(const GWEN_TAG16 *tag, uint64_t defaultValue)
{
  if (tag && tag->tagLength>=sizeof(uint64_t)) {
    uint64_t v;

    /* tag data is not necessarily aligned */
    memcpy(&v, tag->tagData, sizeof(v));
    return le64toh(v);
  }
  return defaultValue;
}



double GWEN_Tag16_GetTagDataAsDouble(const GWEN_TAG16 *tag, double defaultValue)
{
  if (tag && tag->tagLength>=sizeof(uint64_t)) {
    union {
      double d;
      uint64_t u;
    } v;

    /* tag data is not necessarily aligned */
    memcpy(&v.u, tag->tagData, sizeof(v.u));
    v.u=le64toh(v.u);
    return v.d;
  }
  return defaultValue;
}



char *GWEN_Tag16_GetTagDataAsNewString(const GWEN_TAG16 *tag, const char *defaultValue)
{
  if (tag && tag->tagLength)
    return GWEN_Text_strndup((const char*)(tag->tagData), tag->tagLength);
  return defaultValue?strdup(defaultValue):NULL;
}



const GWEN_TAG16 *GWEN_Tag16_List_FindFirstByTagType(const GWEN_TAG16_LIST *tagList, unsigned int tagType)
{
  const GWEN_TAG16 *tag;

  tag=GWEN_Tag16_List_First(tagList);
  while(tag) {
    if (tag->tagType==tagType)
      return tag;
    tag=GWEN_Tag16_List_Next(tag);
  }

  return NULL;
}



const GWEN_TAG16 *GWEN_Tag16_List_FindNextByTagType(const GWEN_TAG16 *tag, unsigned int tagType)
{
  if (tag) {
    tag=GWEN_Tag16_List_Next(tag);
    while(tag) {
      if (tag->tagType==tagType)
	return tag;
      tag=GWEN_Tag16_List_Next(tag);
    }
  }

  return NULL;
}



GWEN_TAG16_LIST *GWEN_Tag16_List_fromBuffer(const uint8_t *p, uint32_t l, int doCopy)
{
  GWEN_TAG16_LIST *tagList;

  tagList=GWEN_Tag16_List_new();
  while(l) {
    GWEN_TAG16 *tag;

    tag=GWEN_Tag16_fromBuffer2(p, l, doCopy);
    if (tag==NULL) {
      DBG_INFO(GWEN_LOGDOMAIN, "here");
      GWEN_Tag16_List_free(tagList);
      return NULL;
    }
    GWEN_Tag16_List_Add(tag, tagList);
    if (l<tag->tagSize) {
      DBG_ERROR(GWEN_LOGDOMAIN, "Invalid remaining data (%d < %d)", l, tag->tagSize);
      GWEN_Tag16_List_free(tagList);
      return NULL;
    }
    p+=tag->tagSize;
    l-=tag->tagSize;
  }

  if (GWEN_Tag16_List_GetCount(tagList)<1) {
    DBG_ERROR(GWEN_LOGDOMAIN, "No entries in tag list");
    GWEN_Tag16_List_free(tagList);
    return NULL;
  }
  return tagList;
}



void GWEN_Tag16_WriteTagToBuffer(unsigned int tagType, const uint8_t *s, int size, GWEN_BUFFER *buf)
{
  _writeTagToBuffer(tagType, s, size, buf);
}



void _writeTagToBuffer(unsigned int tagType, const uint8_t *p, int size, GWEN_BUFFER *buf)
{
  if (buf==NULL || size<0 || size>65535 || (size>0 && p==NULL)) {
    DBG_ERROR(GWEN_LOGDOMAIN, "Invalid TAG16 write parameters (size=%d)", size);
    return;
  }
  if (GWEN_Buffer_AllocRoom(buf, (uint32_t)size+3U)==0) {
    uint8_t *posPtr;

    posPtr=(uint8_t*) GWEN_Buffer_GetPosPointer(buf);
    *(posPtr++)=tagType & 0xff;
    *(posPtr++)=size & 0xff;
    *(posPtr++)=(size>>8) & 0xff;
    if (size)
      memmove(posPtr, p, (size_t)size);
    GWEN_Buffer_IncrementPos(buf, (uint32_t)size+3U);
    GWEN_Buffer_AdjustUsedBytes(buf);
  }
  else {
    DBG_INFO(GWEN_LOGDOMAIN, "here");
  }
}



int GWEN_Tag16_StartTagInBuffer(unsigned int tagType, GWEN_BUFFER *buf)
{
  if (buf) {
    int pos;
    int rv;

    pos=GWEN_Buffer_GetPos(buf);
    rv=GWEN_Buffer_AllocRoom(buf, 3);
    if (rv==0) {
      uint8_t *posPtr;

      posPtr=(uint8_t*) GWEN_Buffer_GetPosPointer(buf);
      *(posPtr++)=tagType & 0xff;
      *(posPtr++)=0;
      *(posPtr++)=0;
      GWEN_Buffer_IncrementPos(buf, 3);
      GWEN_Buffer_AdjustUsedBytes(buf);
    }
    else {
      DBG_INFO(GWEN_LOGDOMAIN, "here (%d)", rv);
      return rv;
    }
    return pos;
  }
  else {
    DBG_INFO(GWEN_LOGDOMAIN, "NULLPOINTER");
    return GWEN_ERROR_INVALID;
  }
}



int GWEN_Tag16_EndTagInBuffer(int startPos, GWEN_BUFFER *buf)
{
  uint32_t currentPos;
  uint32_t usedBytes;
  uint32_t payloadSize;
  uint8_t *posPtr;

  if (buf==NULL || startPos<0) {
    DBG_ERROR(GWEN_LOGDOMAIN, "Invalid buffer or startPos (%d)", startPos);
    return GWEN_ERROR_INVALID;
  }
  currentPos=GWEN_Buffer_GetPos(buf);
  usedBytes=GWEN_Buffer_GetUsedBytes(buf);
  if ((uint32_t)startPos>usedBytes || usedBytes-(uint32_t)startPos<3U ||
      currentPos<(uint32_t)startPos+3U) {
    DBG_ERROR(GWEN_LOGDOMAIN, "Bad startPos (%d) or currentPos (%u)", startPos, currentPos);
    return GWEN_ERROR_GENERIC;
  }
  payloadSize=currentPos-(uint32_t)startPos-3U;
  if (payloadSize>0xffffU) {
    DBG_ERROR(GWEN_LOGDOMAIN, "TAG16 payload exceeds 16-bit maximum (%u)", payloadSize);
    return GWEN_ERROR_BUFFER_OVERFLOW;
  }

  posPtr=(uint8_t *)GWEN_Buffer_GetStart(buf)+(uint32_t)startPos+1U;
  *(posPtr++)=(uint8_t)(payloadSize & 0xffU);
  *(posPtr++)=(uint8_t)((payloadSize>>8) & 0xffU);
  return 0;
}






#include "tag16-t.c"



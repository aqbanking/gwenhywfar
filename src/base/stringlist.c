/***************************************************************************
 begin       : Thu Apr 03 2003
 copyright   : (C) 2026 by Martin Preuss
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


#include "stringlist_p.h"
#include <gwenhywfar/gwenhywfarapi.h>
#include <gwenhywfar/misc.h>
#include <gwenhywfar/text.h>
#include <gwenhywfar/list1.h>
#include <gwenhywfar/debug.h>

#include <stdlib.h>
#include <assert.h>
#include <ctype.h>
#include <string.h>
#include <strings.h>



/* ------------------------------------------------------------------------------------------------
 * forward declarations
 * ------------------------------------------------------------------------------------------------
 */


static void _stringListEntry_free(GWEN_STRINGLISTENTRY *se);
static GWEN_STRINGLISTENTRY *_stringListEntry_dup(const GWEN_STRINGLISTENTRY *se);

static int _compar_asc_nocase(const void *a, const void *b);
static int _compar_desc_nocase(const void *a, const void *b);
static int _compar_asc_case(const void *a, const void *b);
static int _compar_desc_case(const void *a, const void *b);
static int _compar_asc_int(const void *a, const void *b);
static int _compar_desc_int(const void *a, const void *b);



/* ------------------------------------------------------------------------------------------------
 * list, tree, inherit
 * ------------------------------------------------------------------------------------------------
 */

GWEN_LIST_FUNCTIONS(GWEN_STRINGLISTENTRY, _stringListEntry)




/* ------------------------------------------------------------------------------------------------
 * code
 * ------------------------------------------------------------------------------------------------
 */

GWEN_STRINGLIST *GWEN_StringList_new(void)
{
  GWEN_STRINGLIST *sl;

  GWEN_NEW_OBJECT(GWEN_STRINGLIST, sl);
  assert(sl);
  sl->entryList=_stringListEntry_List_new();
  return sl;
}



void GWEN_StringList_free(GWEN_STRINGLIST *sl)
{
  if (sl) {
    _stringListEntry_List_free(sl->entryList);
    GWEN_FREE_OBJECT(sl);
  }
}



void GWEN_StringList_SetSenseCase(GWEN_STRINGLIST *sl, int i)
{
  assert(sl);
  sl->senseCase=i;
}



void GWEN_StringList_SetIgnoreRefCount(GWEN_STRINGLIST *sl, GWEN_UNUSED int i)
{
  assert(sl);
  /* do nothing (will be removed later) */
}



GWEN_STRINGLISTENTRY *GWEN_StringListEntry_new(const char *s, int take)
{
  GWEN_STRINGLISTENTRY *sl;

  GWEN_NEW_OBJECT(GWEN_STRINGLISTENTRY, sl);
  assert(sl);
  GWEN_LIST_INIT(GWEN_STRINGLISTENTRY, sl);
  if (s) {
    if (take)
      sl->data=(char*) s;
    else
      sl->data=strdup(s);
  }
  return sl;
}



void GWEN_StringListEntry_ReplaceString(GWEN_STRINGLISTENTRY *e, const char *s, int take)
{
  assert(e);
  if (e->data)
    free((void *)(e->data));
  if (take)
    e->data=(char*) s;
  else
    e->data=s?strdup(s):NULL;
}



void GWEN_StringListEntry_free(GWEN_STRINGLISTENTRY *se)
{
  _stringListEntry_free(se);
}



void GWEN_StringList_AppendEntry(GWEN_STRINGLIST *sl, GWEN_STRINGLISTENTRY *se)
{
  if (sl && se)
    _stringListEntry_List_Add(se, sl->entryList);
}



GWEN_STRINGLIST *GWEN_StringList_fromTabString(const char *s, int checkDup)
{
  GWEN_STRINGLIST *sl;

  sl=GWEN_StringList_new();
  if (s && *s) {
    while (*s) {
      const char *t;
      char *tmpStr;

      t=strchr(s, '\t');
      if (t) {
        int len;

        len=(t-s);
        tmpStr=(char *) malloc(len+1);
        assert(tmpStr);
        memmove(tmpStr, s, len);
        tmpStr[len]=0;
        /* add partial string, take it over */
        GWEN_StringList_AppendString(sl, tmpStr, 1, checkDup);
        s=t+1;
      }
      else {
        /* just add the remaining string (don't take over, copy!) */
        GWEN_StringList_AppendString(sl, s, 0, checkDup);
        break;
      }
    }
  }

  return sl;
}



void GWEN_StringList_RemoveEntry(GWEN_STRINGLIST *sl, GWEN_STRINGLISTENTRY *se)
{
  if (sl && se)
    _stringListEntry_List_Del(se);
}



void GWEN_StringList_Clear(GWEN_STRINGLIST *sl)
{
  if (sl)
    _stringListEntry_List_Clear(sl->entryList);
}



int GWEN_StringList_AppendString(GWEN_STRINGLIST *sl, const char *s, int take, int checkDouble)
{
  GWEN_STRINGLISTENTRY *se;

  if (checkDouble) {
    if (GWEN_StringList_HasString(sl, s)) {
      if (take)
        free((void*)s);  /* discard const here */
      return 0;
    }
  } /* if checkdouble */

  se=GWEN_StringListEntry_new(s, take);
  _stringListEntry_List_Add(se, sl->entryList);
  return 1;
}



int GWEN_StringList_InsertString(GWEN_STRINGLIST *sl, const char *s, int take, int checkDouble)
{
  GWEN_STRINGLISTENTRY *se;

  if (checkDouble) {
    if (GWEN_StringList_HasString(sl, s)) {
      if (take)
        free((void*)s);  /* discard const here */
      return 0;
    }
  } /* if checkdouble */

  se=GWEN_StringListEntry_new(s, take);
  _stringListEntry_List_Insert(se, sl->entryList);
  return 1;
}



int GWEN_StringList_RemoveString(GWEN_STRINGLIST *sl, const char *s)
{
  int removed=0;

  if (sl && s) {
    GWEN_STRINGLISTENTRY *se;

    if (sl->senseCase) {
      se=_stringListEntry_List_First(sl->entryList);
      while(se) {
        GWEN_STRINGLISTENTRY *seNext;

        seNext=_stringListEntry_List_Next(se);
        if (se->data && strcmp(se->data, s)==0) {
          _stringListEntry_List_Del(se);
          GWEN_StringListEntry_free(se);
          removed=1;
        }
        se=seNext;
      }
    }
    else {
      se=_stringListEntry_List_First(sl->entryList);
      while(se) {
        GWEN_STRINGLISTENTRY *seNext;

        seNext=_stringListEntry_List_Next(se);
        if (se->data && strcasecmp(se->data, s)==0) {
          _stringListEntry_List_Del(se);
          GWEN_StringListEntry_free(se);
          removed=1;
        }
        se=seNext;
      }
    }
  }

  return removed?1:0;
}



void GWEN_StringList_RemoveFirstString(GWEN_STRINGLIST *sl)
{
  if (sl) {
    GWEN_STRINGLISTENTRY *se;

    se=_stringListEntry_List_First(sl->entryList);
    if (se) {
      _stringListEntry_List_Del(se);
      GWEN_StringListEntry_free(se);
    }
  }
}



GWEN_STRINGLISTENTRY *GWEN_StringList_FirstEntry(const GWEN_STRINGLIST *sl)
{
  return sl?_stringListEntry_List_First(sl->entryList):NULL;
}



GWEN_STRINGLISTENTRY *GWEN_StringListEntry_Next(const GWEN_STRINGLISTENTRY *se)
{
  return se?_stringListEntry_List_Next(se):NULL;
}



const char *GWEN_StringListEntry_Data(const GWEN_STRINGLISTENTRY *se)
{
  return se?se->data:NULL;
}



void GWEN_StringListEntry_SetData(GWEN_STRINGLISTENTRY *se, const char *s)
{
  if (se) {
    free(se->data);
    se->data=s?strdup(s):NULL;
  }
}



unsigned int GWEN_StringList_Count(const GWEN_STRINGLIST *sl)
{
  return sl?_stringListEntry_List_GetCount(sl->entryList):0;
}



int GWEN_StringList_HasString(const GWEN_STRINGLIST *sl,
                              const char *s)
{
  if (sl && s) {
    GWEN_STRINGLISTENTRY *se;

    if (sl->senseCase) {
      se=_stringListEntry_List_First(sl->entryList);
      while(se) {
        if (se->data && strcmp(se->data, s)==0)
          return 1;
        se=_stringListEntry_List_Next(se);
      }
    }
    else {
      se=_stringListEntry_List_First(sl->entryList);
      while(se) {
        if (se->data && strcasecmp(se->data, s)==0)
          return 1;
        se=_stringListEntry_List_Next(se);
      }
    }
  }

  return 0;
}



int GWEN_StringList_GetStringPos(const GWEN_STRINGLIST *sl, const char *s)
{
  if (sl && s) {
    GWEN_STRINGLISTENTRY *se;
    int idx=0;

    if (sl->senseCase) {
      se=_stringListEntry_List_First(sl->entryList);
      while(se) {
        if (se->data && strcmp(se->data, s)==0)
          return idx;
        idx++;
        se=_stringListEntry_List_Next(se);
      }
    }
    else {
      se=_stringListEntry_List_First(sl->entryList);
      while(se) {
        if (se->data && strcasecmp(se->data, s)==0)
          return idx;
        idx++;
        se=_stringListEntry_List_Next(se);
      }
    }
  }

  return -1;
}



GWEN_STRINGLISTENTRY *GWEN_StringList_FindStringEntry(const GWEN_STRINGLIST *sl, const char *s)
{
  if (sl && s) {
    GWEN_STRINGLISTENTRY *se;

    if (sl->senseCase) {
      se=_stringListEntry_List_First(sl->entryList);
      while(se) {
        if (se->data && strcmp(se->data, s)==0)
          return se;
        se=_stringListEntry_List_Next(se);
      }
    }
    else {
      se=_stringListEntry_List_First(sl->entryList);
      while(se) {
        if (se->data && strcasecmp(se->data, s)==0)
          return se;
        se=_stringListEntry_List_Next(se);
      }
    }
  }

  return NULL;
}



GWEN_STRINGLIST *GWEN_StringList_dup(const GWEN_STRINGLIST *sl)
{
  if (sl) {
    GWEN_STRINGLIST *newsl;
    const GWEN_STRINGLISTENTRY *se;

    newsl=GWEN_StringList_new();
    se=_stringListEntry_List_First(sl->entryList);
    while(se) {
      _stringListEntry_List_Add(_stringListEntry_dup(se), newsl->entryList);
      se=_stringListEntry_List_Next(se);
    }
    return newsl;
  }

  return NULL;
}


void *GWEN_StringList_ForEach(const GWEN_STRINGLIST *l,
                              void *(*func)(const char *s, void *u),
                              void *user_data)
{
  const GWEN_STRINGLISTENTRY *se;

  se=_stringListEntry_List_First(l->entryList);
  while(se) {
    void *result;

    result=func(se->data, user_data);
    if (result)
      return result;
    se=_stringListEntry_List_Next(se);
  }

  return NULL;
}



const char *GWEN_StringList_FirstString(const GWEN_STRINGLIST *l)
{
  if (l) {
    const GWEN_STRINGLISTENTRY *se;

    se=_stringListEntry_List_First(l->entryList);
    return se?se->data:NULL;
  }

  return NULL;
}



void GWEN_StringList_Sort(GWEN_STRINGLIST *l, int ascending, GWEN_STRINGLIST_SORT_MODE sortMode)
{
  if (l) {
    GWEN_LIST1_SORT_FN2 fn;

    switch(sortMode) {
    case GWEN_StringList_SortModeNoCase:
      fn=ascending?_compar_asc_nocase:_compar_desc_nocase;
      break;
    case GWEN_StringList_SortModeCase:
      fn=ascending?_compar_asc_case:_compar_desc_case;
      break;
    case GWEN_StringList_SortModeInt:
      fn=ascending?_compar_asc_int:_compar_desc_int;
      break;
    default:
      DBG_ERROR(GWEN_LOGDOMAIN, "Unknown sortmode %d", sortMode);
      fn=ascending?_compar_asc_case:_compar_desc_case;
      break;
    }
    _stringListEntry_List_SortWithFunction(l->entryList, fn);
  }
}



const char *GWEN_StringList_StringAt(const GWEN_STRINGLIST *sl, int idx)
{
  GWEN_STRINGLISTENTRY *se;

  se=_stringListEntry_List_First(sl->entryList);
  while(se) {
    if (idx--==0)
      return se->data;
    se=_stringListEntry_List_Next(se);
  }

  return NULL;
}



int GWEN_StringList_StringAsIntAt(const GWEN_STRINGLIST *l, int idx, int defaultValue)
{
  const char *s;

  s=GWEN_StringList_StringAt(l, idx);
  if (s&& *s) {
    int i;

    if (1==sscanf(s, "%d", &i))
      return i;
  }

  return defaultValue;
}



GWEN_STRINGLIST *GWEN_StringList_fromString(const char *str, const char *delimiters, int checkDouble)
{
  if (str && *str) {
    GWEN_STRINGLIST *sl;
    const unsigned char *s;

    sl=GWEN_StringList_new();
    s=(const unsigned char *)str;

    while (*s) {
      /* skip blanks */
      while (*s && *s<33)
        s++;

      if (*s) {
        const unsigned char *pStart;
        int len;

        /* read word */
        pStart=s;
        //s++;
        while (*s && strchr(delimiters, *s)==NULL)
          s++;
        len=s-pStart;

        if (len) {
          char *toAdd;

          toAdd=(char *) malloc(len+1);
          assert(toAdd);

          memmove(toAdd, pStart, len);
          toAdd[len]=0;

          GWEN_StringList_AppendString(sl, toAdd, 1, checkDouble);
        }
      }

      if (*s==0)
        break;
      s++;
    }

    if (GWEN_StringList_Count(sl)==0) {
      GWEN_StringList_free(sl);
      return NULL;
    }
    return sl;
  }
  else
    return NULL;
}



GWEN_STRINGLIST *GWEN_StringList_fromString2(const char *str, const char *delimiters, int checkDouble, uint32_t flags)
{
  if (str && *str) {
    GWEN_STRINGLIST *sl;
    const char *s;
    GWEN_BUFFER *wbuf;

    sl=GWEN_StringList_new();
    s=(const char *)str;

    wbuf=GWEN_Buffer_new(0, 256, 0, 1);
    while (*s) {
      char *copyOfWord;

      while (*s && isspace((int)*s))
        s++;
      if (!(*s))
        break;

      DBG_VERBOUS(GWEN_LOGDOMAIN, "Reading word from here: [%s] (delimiters: [%s])", s, delimiters);
      if (GWEN_Text_GetWordToBuffer(s, delimiters, wbuf, flags, &s))
        break;

      copyOfWord=strdup(GWEN_Buffer_GetStart(wbuf));
      GWEN_StringList_AppendString(sl, copyOfWord, 1, checkDouble);
      GWEN_Buffer_Reset(wbuf);
      if (*s)
        s++;
    } /* while */
    GWEN_Buffer_free(wbuf);

    if (GWEN_StringList_Count(sl)==0) {
      GWEN_StringList_free(sl);
      return NULL;
    }
    return sl;
  }

  return NULL;
}



int GWEN_StringList_toBuffer(const GWEN_STRINGLIST *sl, const char *delimiter, GWEN_BUFFER *outBuffer)
{
  int entriesAdded=0;

  if (sl) {
    const GWEN_STRINGLISTENTRY *se;

    se=_stringListEntry_List_First(sl->entryList);
    while (se) {
      if (se->data && *(se->data)) {
        if (entriesAdded && delimiter && *delimiter)
          GWEN_Buffer_AppendString(outBuffer, delimiter);
        GWEN_Buffer_AppendString(outBuffer, se->data);
        entriesAdded++;
      }
      se=_stringListEntry_List_Next(se);
    } /* while */
  }
  return entriesAdded;
}



void GWEN_StringList_RemoveCommonFirstEntries(GWEN_STRINGLIST *sl1, GWEN_STRINGLIST *sl2)
{
  GWEN_STRINGLISTENTRY *se1;
  GWEN_STRINGLISTENTRY *se2;

  se1=GWEN_StringList_FirstEntry(sl1);
  se2=GWEN_StringList_FirstEntry(sl2);

  while(se1 && se2) {
    GWEN_STRINGLISTENTRY *se1Next;
    GWEN_STRINGLISTENTRY *se2Next;
    const char *s1;
    const char *s2;

    se1Next=GWEN_StringListEntry_Next(se1);
    se2Next=GWEN_StringListEntry_Next(se2);

    s1=GWEN_StringListEntry_Data(se1);
    s2=GWEN_StringListEntry_Data(se2);
    if (!(s1 && *s1 && s2 && *s2 && strcasecmp(s1, s2)==0))
      break;
    GWEN_StringList_RemoveEntry(sl1, se1);
    GWEN_StringList_RemoveEntry(sl2, se2);

    se1=se1Next;
    se2=se2Next;
  }
}



void GWEN_StringList_AppendStringList(GWEN_STRINGLIST *slDest, const GWEN_STRINGLIST *slSource, int checkDouble)
{
  if (slSource) {
    const GWEN_STRINGLISTENTRY *se;

    se=GWEN_StringList_FirstEntry(slSource);
    while (se) {
      if (se->data && *(se->data))
        GWEN_StringList_AppendString(slDest, se->data, 0, checkDouble);
      se=GWEN_StringListEntry_Next(se);
    } /* while */
  }
}



void _stringListEntry_free(GWEN_STRINGLISTENTRY *se)
{
  if (se) {
    free(se->data);
    GWEN_LIST_FINI(GWEN_STRINGLISTENTRY, se);
    GWEN_FREE_OBJECT(se);
  }
}



GWEN_STRINGLISTENTRY *_stringListEntry_dup(const GWEN_STRINGLISTENTRY *se)
{
  return se?GWEN_StringListEntry_new(se->data, 0):NULL;
}



int _compar_asc_nocase(const void *a, const void *b)
{
  const GWEN_STRINGLISTENTRY *e1=(const GWEN_STRINGLISTENTRY*)a;
  const GWEN_STRINGLISTENTRY *e2=(const GWEN_STRINGLISTENTRY*)b;
  const char *s1=e1?e1->data:NULL;
  const char *s2=e2?e2->data:NULL;

  DBG_ERROR(NULL, "Callback: %s, %s", s1, s2);

  if (s1 && s2)
    return strcmp(s1, s2);
  return 0;
}



int _compar_desc_nocase(const void *a, const void *b)
{
  const GWEN_STRINGLISTENTRY *e1=(const GWEN_STRINGLISTENTRY*)a;
  const GWEN_STRINGLISTENTRY *e2=(const GWEN_STRINGLISTENTRY*)b;
  const char *s1=e1?e1->data:NULL;
  const char *s2=e2?e2->data:NULL;

  DBG_ERROR(NULL, "Callback: %s, %s", s1, s2);

  if (s1 && s2)
    return strcmp(s2, s1);
  return 0;
}



int _compar_asc_case(const void *a, const void *b)
{
  const GWEN_STRINGLISTENTRY *e1=(const GWEN_STRINGLISTENTRY*)a;
  const GWEN_STRINGLISTENTRY *e2=(const GWEN_STRINGLISTENTRY*)b;
  const char *s1=e1?e1->data:NULL;
  const char *s2=e2?e2->data:NULL;

  DBG_ERROR(NULL, "Callback: %s, %s", s1, s2);

  if (s1 && s2)
    return strcasecmp(s1, s2);
  return 0;
}



int _compar_desc_case(const void *a, const void *b)
{
  const GWEN_STRINGLISTENTRY *e1=(const GWEN_STRINGLISTENTRY*)a;
  const GWEN_STRINGLISTENTRY *e2=(const GWEN_STRINGLISTENTRY*)b;
  const char *s1=e1?e1->data:NULL;
  const char *s2=e2?e2->data:NULL;

  DBG_ERROR(NULL, "Callback: %s, %s", s1, s2);

  if (s1 && s2)
    return strcasecmp(s2, s1);
  return 0;
}



int _compar_asc_int(const void *a, const void *b)
{
  const GWEN_STRINGLISTENTRY *e1=(const GWEN_STRINGLISTENTRY*)a;
  const GWEN_STRINGLISTENTRY *e2=(const GWEN_STRINGLISTENTRY*)b;
  const char *s1=e1?e1->data:NULL;
  const char *s2=e2?e2->data:NULL;

  DBG_ERROR(NULL, "Callback: %s, %s", s1, s2);

  if (s1 && s2) {
    int i1, i2;

    i1=atoi(s1);
    i2=atoi(s2);
    return (i1>i2) - (i1<i2);
  }
  return 0;
}



int _compar_desc_int(const void *a, const void *b)
{
  const GWEN_STRINGLISTENTRY *e1=(const GWEN_STRINGLISTENTRY*)a;
  const GWEN_STRINGLISTENTRY *e2=(const GWEN_STRINGLISTENTRY*)b;
  const char *s1=e1?e1->data:NULL;
  const char *s2=e2?e2->data:NULL;

  DBG_ERROR(NULL, "Callback: %s, %s", s1, s2);

  if (s1 && s2) {
    int i1, i2;

    i1=atoi(s1);
    i2=atoi(s2);
    return (i2>i1) - (i2<i1);
  }
  return 0;
}


#include "stringlist-t.c"



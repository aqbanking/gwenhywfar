/***************************************************************************
    begin       : Thu Dec 03 2026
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


/* This file is included by "buffer.c" */


#include <gwenhywfar/testframework.h>
#include "stringlist-t.h"


#ifdef GWENHYWFAR_ENABLE_TESTCODE



/* ------------------------------------------------------------------------------------------------
 * forward declarations
 * ------------------------------------------------------------------------------------------------
 */

static int GWENHYWFAR_CB test1(GWEN_TEST_MODULE *mod);
static int GWENHYWFAR_CB test2(GWEN_TEST_MODULE *mod);
static int GWENHYWFAR_CB test3(GWEN_TEST_MODULE *mod);
static int GWENHYWFAR_CB test4(GWEN_TEST_MODULE *mod);
static int GWENHYWFAR_CB test5(GWEN_TEST_MODULE *mod);
static int GWENHYWFAR_CB test6(GWEN_TEST_MODULE *mod);
static int GWENHYWFAR_CB test7(GWEN_TEST_MODULE *mod);
static int GWENHYWFAR_CB test8(GWEN_TEST_MODULE *mod);

static int _compareStringList(const GWEN_STRINGLIST *sl, const char **arr);





/* ------------------------------------------------------------------------------------------------
 * implementations
 * ------------------------------------------------------------------------------------------------
 */


int GWEN_StringList_AddTests(GWEN_TEST_MODULE *mod)
{
  GWEN_TEST_MODULE *newMod;

  newMod=GWEN_Test_Module_AddModule(mod, "GWEN_StringList", NULL);

  GWEN_Test_Module_AddTest(newMod, "append strings (unsorted)", test1, NULL);
  GWEN_Test_Module_AddTest(newMod, "sort strings (ascending, case insensitive)", test2, NULL);
  GWEN_Test_Module_AddTest(newMod, "sort strings (descending, case insensitive)", test3, NULL);
  GWEN_Test_Module_AddTest(newMod, "sort strings (ascending, case sensitive)", test4, NULL);
  GWEN_Test_Module_AddTest(newMod, "append strings (avoid dupes)", test5, NULL);
  GWEN_Test_Module_AddTest(newMod, "sort strings (ascending, integer mode)", test6, NULL);
  GWEN_Test_Module_AddTest(newMod, "GWEN_StringList_HasString()", test7, NULL);
  GWEN_Test_Module_AddTest(newMod, "GWEN_StringList_RemoveString()", test8, NULL);

  return 0;
}



int test1(GWEN_UNUSED GWEN_TEST_MODULE *mod)
{
  GWEN_STRINGLIST *sl;
  const char *testData[]={"Justus", "Peter", "Bob", NULL};
  const char *expdData[]={"Justus", "Peter", "Bob", NULL};
  int i;
  int rv;

  sl=GWEN_StringList_new();

  for(i=0; ; i++) {
    const char *s;

    s=testData[i];
    if (s)
      GWEN_StringList_AppendString(sl, s, 0, 0);
    else
      break;
  }

  rv=_compareStringList(sl, expdData);
  GWEN_StringList_free(sl);

  return (rv<0)?GWEN_ERROR_GENERIC:0;
}



int test2(GWEN_UNUSED GWEN_TEST_MODULE *mod)
{
  GWEN_STRINGLIST *sl;
  const char *testData[]={"justus", "Peter", "Bob", NULL};
  const char *expdData[]={"Bob", "justus", "Peter", NULL};
  int i;
  int rv;

  sl=GWEN_StringList_new();

  for(i=0; ; i++) {
    const char *s;

    s=testData[i];
    if (s)
      GWEN_StringList_AppendString(sl, s, 0, 0);
    else
      break;
  }

  GWEN_StringList_Sort(sl, 1, GWEN_StringList_SortModeCase);

  rv=_compareStringList(sl, expdData);
  GWEN_StringList_free(sl);

  return (rv<0)?GWEN_ERROR_GENERIC:0;
}



int test3(GWEN_UNUSED GWEN_TEST_MODULE *mod)
{
  GWEN_STRINGLIST *sl;
  const char *testData[]={"Justus", "Peter", "Bob", NULL};
  const char *expdData[]={"Peter", "Justus", "Bob", NULL};
  int i;
  int rv;

  sl=GWEN_StringList_new();

  for(i=0; ; i++) {
    const char *s;

    s=testData[i];
    if (s)
      GWEN_StringList_AppendString(sl, s, 0, 0);
    else
      break;
  }

  GWEN_StringList_Sort(sl, 0, GWEN_StringList_SortModeCase);

  rv=_compareStringList(sl, expdData);
  GWEN_StringList_free(sl);

  return (rv<0)?GWEN_ERROR_GENERIC:0;
}



int test4(GWEN_UNUSED GWEN_TEST_MODULE *mod)
{
  GWEN_STRINGLIST *sl;
  const char *testData[]={"justus", "Peter", "Bob", NULL};
  const char *expdData[]={"Bob", "Peter", "justus", NULL};
  int i;
  int rv;

  sl=GWEN_StringList_new();

  for(i=0; ; i++) {
    const char *s;

    s=testData[i];
    if (s)
      GWEN_StringList_AppendString(sl, s, 0, 0);
    else
      break;
  }

  GWEN_StringList_Sort(sl, 1, GWEN_StringList_SortModeNoCase);

  rv=_compareStringList(sl, expdData);
  GWEN_StringList_free(sl);

  return (rv<0)?GWEN_ERROR_GENERIC:0;
}



int test5(GWEN_UNUSED GWEN_TEST_MODULE *mod)
{
  GWEN_STRINGLIST *sl;
  const char *testData[]={"Justus", "Peter", "Justus", "Bob", "Peter", NULL};
  const char *expdData[]={"Justus", "Peter", "Bob", NULL};
  int i;
  int rv;

  sl=GWEN_StringList_new();

  for(i=0; ; i++) {
    const char *s;

    s=testData[i];
    if (s)
      GWEN_StringList_AppendString(sl, s, 0, 1);
    else
      break;
  }

  rv=_compareStringList(sl, expdData);
  GWEN_StringList_free(sl);

  return (rv<0)?GWEN_ERROR_GENERIC:0;
}



int test6(GWEN_UNUSED GWEN_TEST_MODULE *mod)
{
  GWEN_STRINGLIST *sl;
  const char *testData[]={"100", "3", "40", NULL};
  const char *expdData[]={"3", "40", "100", NULL};
  int i;
  int rv;

  sl=GWEN_StringList_new();

  for(i=0; ; i++) {
    const char *s;

    s=testData[i];
    if (s)
      GWEN_StringList_AppendString(sl, s, 0, 0);
    else
      break;
  }

  GWEN_StringList_Sort(sl, 1, GWEN_StringList_SortModeInt);

  rv=_compareStringList(sl, expdData);
  GWEN_StringList_free(sl);

  return (rv<0)?GWEN_ERROR_GENERIC:0;
}



int test7(GWEN_UNUSED GWEN_TEST_MODULE *mod)
{
  GWEN_STRINGLIST *sl;
  const char *testData[]={"Justus", "Peter", "Bob", NULL};
  int i;

  sl=GWEN_StringList_new();

  for(i=0; ; i++) {
    const char *s;

    s=testData[i];
    if (s)
      GWEN_StringList_AppendString(sl, s, 0, 0);
    else
      break;
  }

  if (!GWEN_StringList_HasString(sl, "Peter")) {
    DBG_ERROR(GWEN_LOGDOMAIN, "Should have string \"Peter\"");
    GWEN_StringList_free(sl);
    return GWEN_ERROR_GENERIC;
  }

  if (GWEN_StringList_HasString(sl, "Mary")) {
    DBG_ERROR(GWEN_LOGDOMAIN, "Should not have string \"Mary\"");
    GWEN_StringList_free(sl);
    return GWEN_ERROR_GENERIC;
  }

  GWEN_StringList_free(sl);

  return 0;
}



int test8(GWEN_UNUSED GWEN_TEST_MODULE *mod)
{
  GWEN_STRINGLIST *sl;
  const char *testData[]={"Justus", "Peter", "Bob", NULL};
  const char *expdData[]={"Justus", "Bob", NULL};
  int i;
  int rv;

  sl=GWEN_StringList_new();

  for(i=0; ; i++) {
    const char *s;

    s=testData[i];
    if (s)
      GWEN_StringList_AppendString(sl, s, 0, 0);
    else
      break;
  }

  rv=GWEN_StringList_RemoveString(sl, "Peter");
  if (rv==0) {
    DBG_ERROR(GWEN_LOGDOMAIN, "Should have removed string \"Peter\"");
    GWEN_StringList_free(sl);
    return GWEN_ERROR_GENERIC;
  }

  rv=_compareStringList(sl, expdData);
  GWEN_StringList_free(sl);

  return (rv<0)?GWEN_ERROR_GENERIC:0;
}









int _compareStringList(const GWEN_STRINGLIST *sl, const char **arr)
{
  int i=0;
  const GWEN_STRINGLISTENTRY *se;

  se=GWEN_StringList_FirstEntry(sl);
  while(se) {
    const char *s1;
    const char *s2;

    s1=GWEN_StringListEntry_Data(se);
    s2=arr[i];
    if (s2==NULL) {
      DBG_ERROR(GWEN_LOGDOMAIN, "Too many strings in list");
      return GWEN_ERROR_GENERIC;
    }
    if (strcmp(s1, s2)!=0) {
      DBG_ERROR(GWEN_LOGDOMAIN, "Unexpected string (expected \"%s\", got \"%s\")", s2, s1);
      return GWEN_ERROR_GENERIC;
    }
    i++;
    se=GWEN_StringListEntry_Next(se);
  }

  if (arr[i]!=NULL) {
    DBG_ERROR(GWEN_LOGDOMAIN, "Too few strings in list");
    return GWEN_ERROR_GENERIC;
  }

  return 0;
}




#else

int GWEN_StringList_AddTests(GWEN_UNUSED GWEN_TEST_MODULE *mod)
{
  DBG_ERROR(GWEN_LOGDOMAIN, "Gwenhywfar was compiled without test code enabled.");
  return GWEN_ERROR_GENERIC;
}


#endif


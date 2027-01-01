// Exercise JQL lookups and updates against indexed collections, including rejected writes.
#include "ejdb2.h"
#include "ejdb_test.h"
#include <iowow/iwjbl.h>
#include <iowow/iwkv.h>
#include "iwtests.h"

static int init_suite(void) {
  iwrc rc = ejdb_init();
  return rc;
}

static void clean_suite(void) {
}

static void ejdb_test3_1(void) {
  struct ejdb_opts opts = {
    .kv = {
      .path = "ejdb_test3_1.db",
      .oflags = IWKV_TRUNC
    },
    .no_wal = true
  };

  struct ejdb *db;
  char dbuf[1024];
  struct ejdb_list *list = 0;
  IWXSTR *log = iwxstr_new();
  IW_TEST_ASSERT_PTR_NOT_NULL_FATAL(log);
  IWXSTR *xstr = iwxstr_new();
  IW_TEST_ASSERT_PTR_NOT_NULL_FATAL(xstr);

  iwrc rc = ejdb_open(&opts, &db);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);

  rc = ejdb_ensure_index(db, "c1", "/f/b", EJDB_IDX_UNIQUE | EJDB_IDX_I64);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);

  for (int i = 1; i <= 10; ++i) {
    snprintf(dbuf, sizeof(dbuf), "{\"f\":{\"b\":%d},\"n\":%d}", i, i);
    rc = put_json(db, "c1", dbuf);
    IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
    if (i == 1) { // Check unique index constraint violation
      rc = put_json(db, "c1", dbuf);
      IW_TEST_ASSERT_EQUAL(rc, EJDB_ERROR_UNIQUE_INDEX_CONSTRAINT_VIOLATED);
    }
    rc = put_json(db, "c2", dbuf);
    IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
  }

  rc = ejdb_ensure_index(db, "c2", "/f/b", EJDB_IDX_UNIQUE | EJDB_IDX_I64);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);

  rc = ejdb_list3(db, "c1", "/f/[b = 1]", 0, log, &list);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);

  IW_TEST_ASSERT_PTR_NOT_NULL_FATAL(strstr(iwxstr_ptr(log), "[INDEX] MATCHED  UNIQUE|I64|10 /f/b EXPR1: 'b = 1' "
                                      "INIT: IWKV_CURSOR_EQ"));
  IW_TEST_ASSERT_PTR_NOT_NULL(strstr(iwxstr_ptr(log), "[INDEX] SELECTED UNIQUE|I64|10 /f/b EXPR1: 'b = 1' "
                                "INIT: IWKV_CURSOR_EQ"));
  int i = 0;
  for (struct ejdb_doc *doc = list->first; doc; doc = doc->next, ++i) {
    iwxstr_clear(xstr);
    rc = jbl_as_json(doc->raw, jbl_xstr_json_printer, xstr, 0);
    IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
    IW_TEST_ASSERT_STR_EQUAL(iwxstr_ptr(xstr), "{\"f\":{\"b\":1},\"n\":1}");
  }
  ejdb_list_destroy(&list);
  iwxstr_clear(log);

  // Q: /f/[b > 1]
  rc = ejdb_list3(db, "c1", "/f/[b > 1]", 0, log, &list);
  //if (rc) iwlog_ecode_error3(rc);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
  IW_TEST_ASSERT_PTR_NOT_NULL(strstr(iwxstr_ptr(log), "MATCHED  UNIQUE|I64|10 /f/b EXPR1: 'b > 1' "
                                "INIT: IWKV_CURSOR_GE"));
  IW_TEST_ASSERT_PTR_NOT_NULL(strstr(iwxstr_ptr(log), "SELECTED UNIQUE|I64|10 /f/b EXPR1: 'b > 1' "
                                "INIT: IWKV_CURSOR_GE"));

  i = 0;
  for (struct ejdb_doc *doc = list->first; doc; doc = doc->next, ++i) {
    iwxstr_clear(xstr);
    rc = jbl_as_json(doc->raw, jbl_xstr_json_printer, xstr, 0);
    IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
    if (i == 0) {
      IW_TEST_ASSERT_STR_EQUAL(iwxstr_ptr(xstr), "{\"f\":{\"b\":2},\"n\":2}");
    } else if (i == 8) {
      IW_TEST_ASSERT_STR_EQUAL(iwxstr_ptr(xstr), "{\"f\":{\"b\":10},\"n\":10}");
    }
  }
  IW_TEST_ASSERT_EQUAL(i, 9);
  ejdb_list_destroy(&list);
  iwxstr_clear(log);

  // Q: /f/[b >= 2]
  rc = ejdb_list3(db, "c1", "/f/[b >= 3]", 0, log, &list);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
  i = 0;
  for (struct ejdb_doc *doc = list->first; doc; doc = doc->next, ++i) {
    iwxstr_clear(xstr);
    rc = jbl_as_json(doc->raw, jbl_xstr_json_printer, xstr, 0);
    IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
    if (i == 0) {
      IW_TEST_ASSERT_STR_EQUAL(iwxstr_ptr(xstr), "{\"f\":{\"b\":3},\"n\":3}");
    } else if (i == 8) {
      IW_TEST_ASSERT_STR_EQUAL(iwxstr_ptr(xstr), "{\"f\":{\"b\":10},\"n\":10}");
    }
  }
  IW_TEST_ASSERT_EQUAL(i, 8);
  ejdb_list_destroy(&list);
  iwxstr_clear(log);

  // Q: /f/[b < 9]
  rc = ejdb_list3(db, "c1", "/f/[b < 9]", 0, log, &list);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
  i = 0;
  for (struct ejdb_doc *doc = list->first; doc; doc = doc->next, ++i) {
    iwxstr_clear(xstr);
    rc = jbl_as_json(doc->raw, jbl_xstr_json_printer, xstr, 0);
    IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
    if (i == 0) {
      IW_TEST_ASSERT_STR_EQUAL(iwxstr_ptr(xstr), "{\"f\":{\"b\":8},\"n\":8}");
    } else if (i == 7) {
      IW_TEST_ASSERT_STR_EQUAL(iwxstr_ptr(xstr), "{\"f\":{\"b\":1},\"n\":1}");
    }
  }
  IW_TEST_ASSERT_EQUAL(i, 8);
  ejdb_list_destroy(&list);

  // Q: /f/[b < 11]
  rc = ejdb_list3(db, "c1", "/f/[b < 11]", 0, log, &list);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
  i = 0;
  for (struct ejdb_doc *doc = list->first; doc; doc = doc->next, ++i) {
    iwxstr_clear(xstr);
    rc = jbl_as_json(doc->raw, jbl_xstr_json_printer, xstr, 0);
    IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
    if (i == 0) {
      IW_TEST_ASSERT_STR_EQUAL(iwxstr_ptr(xstr), "{\"f\":{\"b\":10},\"n\":10}");
    } else if (i == 9) {
      IW_TEST_ASSERT_STR_EQUAL(iwxstr_ptr(xstr), "{\"f\":{\"b\":1},\"n\":1}");
    }
  }
  ejdb_list_destroy(&list);
  iwxstr_clear(log);

  // Q: /f/[b < 11 and b >= 4]
  rc = ejdb_list3(db, "c1", "/f/[b < 11 and b >= 4]", 0, log, &list);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
  IW_TEST_ASSERT_PTR_NOT_NULL(strstr(iwxstr_ptr(log), "[INDEX] SELECTED UNIQUE|I64|10 /f/b EXPR1: 'b >= 4' EXPR2: 'b < 11' "
                                "INIT: IWKV_CURSOR_GE"));
  i = 0;
  for (struct ejdb_doc *doc = list->first; doc; doc = doc->next, ++i) {
    iwxstr_clear(xstr);
    rc = jbl_as_json(doc->raw, jbl_xstr_json_printer, xstr, 0);
    IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
    if (i == 0) {
      IW_TEST_ASSERT_STR_EQUAL(iwxstr_ptr(xstr), "{\"f\":{\"b\":4},\"n\":4}");
    } else if (i == 6) {
      IW_TEST_ASSERT_STR_EQUAL(iwxstr_ptr(xstr), "{\"f\":{\"b\":10},\"n\":10}");
    }
  }
  ejdb_list_destroy(&list);
  iwxstr_clear(log);

  // Q: /f/[b < 11 and b > 0 or b = 0]
  rc = ejdb_list3(db, "c1", "/f/[b < 11 and b > 0 or b = 0]", 0, log, &list);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
  ejdb_list_destroy(&list);
  iwxstr_clear(log);

  // Q: /f/[b > 1 and b < 2 and b = 2 and b < 3]
  rc = ejdb_list3(db, "c1", "/f/[b > 1 and b < 2 and b = 2 and b < 3]", 0, log, &list);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
  IW_TEST_ASSERT_PTR_NOT_NULL(strstr(iwxstr_ptr(log),
                                "[INDEX] SELECTED UNIQUE|I64|10 /f/b EXPR1: 'b = 2' "
                                "INIT: IWKV_CURSOR_EQ"));
  ejdb_list_destroy(&list);
  iwxstr_clear(log);

  // Q: /f/[b > 1 and b < 3 and b <= 4]
  rc = ejdb_list3(db, "c1", "/f/[b > 1 and b < 3 and b <= 4]", 0, log, &list);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
  IW_TEST_ASSERT_PTR_NOT_NULL(strstr(iwxstr_ptr(log),
                                "[INDEX] SELECTED UNIQUE|I64|10 /f/b EXPR1: 'b > 1' EXPR2: 'b < 3' "
                                "INIT: IWKV_CURSOR_GE"));
  i = 0;
  for (struct ejdb_doc *doc = list->first; doc; doc = doc->next, ++i) {
    iwxstr_clear(xstr);
    rc = jbl_as_json(doc->raw, jbl_xstr_json_printer, xstr, 0);
    IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
    IW_TEST_ASSERT_STR_EQUAL(iwxstr_ptr(xstr), "{\"f\":{\"b\":2},\"n\":2}");
  }
  IW_TEST_ASSERT_EQUAL(i, 1);
  ejdb_list_destroy(&list);
  iwxstr_clear(log);

  // Q: /f/[b > 1] and /f/[b < 3]
  rc = ejdb_list3(db, "c1", "/f/[b > 1] and /f/[b < 3]", 0, log, &list);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
  IW_TEST_ASSERT_PTR_NOT_NULL(strstr(iwxstr_ptr(log),
                                "[INDEX] MATCHED  UNIQUE|I64|10 /f/b EXPR1: 'b > 1' INIT: IWKV_CURSOR_GE"));
  IW_TEST_ASSERT_PTR_NOT_NULL(strstr(iwxstr_ptr(log),
                                "[INDEX] MATCHED  UNIQUE|I64|10 /f/b EXPR1: 'b < 3' INIT: IWKV_CURSOR_GE"));
  IW_TEST_ASSERT_PTR_NOT_NULL(strstr(iwxstr_ptr(log),
                                "[INDEX] SELECTED UNIQUE|I64|10 /f/b EXPR1: 'b > 1' INIT: IWKV_CURSOR_GE"));
  ejdb_list_destroy(&list);
  iwxstr_clear(log);

  // Q: /f/[b > 1 or b != 1] and /f/[b < 3]
  rc = ejdb_list3(db, "c1", "/f/[b > 1 or b != 1] and /f/[b < 3]", 0, log, &list);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
  IW_TEST_ASSERT_PTR_NOT_NULL(strstr(iwxstr_ptr(log),
                                "[INDEX] SELECTED UNIQUE|I64|10 /f/b EXPR1: 'b < 3' "
                                "INIT: IWKV_CURSOR_GE"));
  IW_TEST_ASSERT_PTR_NOT_NULL(strstr(iwxstr_ptr(log), "[COLLECTOR] PLAIN"));
  i = 0;
  for (struct ejdb_doc *doc = list->first; doc; doc = doc->next, ++i) {
    iwxstr_clear(xstr);
    rc = jbl_as_json(doc->raw, jbl_xstr_json_printer, xstr, 0);
    IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
    IW_TEST_ASSERT_STR_EQUAL(iwxstr_ptr(xstr), "{\"f\":{\"b\":2},\"n\":2}");
  }
  ejdb_list_destroy(&list);
  iwxstr_clear(log);

  // Q: /f/[b in [2,1112,4,6]]
  rc = ejdb_list3(db, "c1", "/f/[b in [2,1112,4,6]]", 0, log, &list);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
  IW_TEST_ASSERT_PTR_NOT_NULL(strstr(iwxstr_ptr(log),
                                "[INDEX] SELECTED UNIQUE|I64|10 /f/b EXPR1: 'b in [2,1112,4,6]' "
                                "INIT: IWKV_CURSOR_EQ"));
  IW_TEST_ASSERT_PTR_NOT_NULL(strstr(iwxstr_ptr(log), "[COLLECTOR] PLAIN"));
  i = 0;
  for (struct ejdb_doc *doc = list->first; doc; doc = doc->next, ++i) {
    iwxstr_clear(xstr);
    rc = jbl_as_json(doc->raw, jbl_xstr_json_printer, xstr, 0);
    IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
    if (i == 0) {
      IW_TEST_ASSERT_STR_EQUAL(iwxstr_ptr(xstr), "{\"f\":{\"b\":2},\"n\":2}");
    } else if (i == 1) {
      IW_TEST_ASSERT_STR_EQUAL(iwxstr_ptr(xstr), "{\"f\":{\"b\":4},\"n\":4}");
    } else if (i == 2) {
      IW_TEST_ASSERT_STR_EQUAL(iwxstr_ptr(xstr), "{\"f\":{\"b\":6},\"n\":6}");
    }
  }
  IW_TEST_ASSERT_EQUAL(i, 3);
  ejdb_list_destroy(&list);
  iwxstr_clear(log);

  // Q: /f/[b > 1] | asc /f/b
  rc = ejdb_list3(db, "c1", "/f/[b > 1] | asc /f/b", 0, log, &list);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
  IW_TEST_ASSERT_PTR_NOT_NULL(strstr(iwxstr_ptr(log),
                                "[INDEX] SELECTED UNIQUE|I64|10 /f/b EXPR1: 'b > 1' "
                                "INIT: IWKV_CURSOR_GE STEP: IWKV_CURSOR_PREV ORDERBY"));
  IW_TEST_ASSERT_PTR_NOT_NULL(strstr(iwxstr_ptr(log), "[COLLECTOR] PLAIN"));
  i = 0;
  for (struct ejdb_doc *doc = list->first; doc; doc = doc->next, ++i) {
    iwxstr_clear(xstr);
    rc = jbl_as_json(doc->raw, jbl_xstr_json_printer, xstr, 0);
    IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
    if (i == 0) {
      IW_TEST_ASSERT_STR_EQUAL(iwxstr_ptr(xstr), "{\"f\":{\"b\":2},\"n\":2}");
    } else if (i == 8) {
      IW_TEST_ASSERT_STR_EQUAL(iwxstr_ptr(xstr), "{\"f\":{\"b\":10},\"n\":10}");
    }
  }
  IW_TEST_ASSERT_EQUAL(i, 9);
  ejdb_list_destroy(&list);
  iwxstr_clear(log);

  // Q: /f/[b > 1] | desc /f/b
  rc = ejdb_list3(db, "c1", "/f/[b > 1] | desc /f/b", 0, log, &list);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
  IW_TEST_ASSERT_PTR_NOT_NULL(strstr(iwxstr_ptr(log),
                                "[INDEX] SELECTED UNIQUE|I64|10 /f/b EXPR1: 'b > 1' "
                                "INIT: IWKV_CURSOR_GE"));
  IW_TEST_ASSERT_PTR_NOT_NULL(strstr(iwxstr_ptr(log), "[COLLECTOR] SORTER"));
  i = 0;
  for (struct ejdb_doc *doc = list->first; doc; doc = doc->next, ++i) {
    iwxstr_clear(xstr);
    rc = jbl_as_json(doc->raw, jbl_xstr_json_printer, xstr, 0);
    IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
    if (i == 0) {
      IW_TEST_ASSERT_STR_EQUAL(iwxstr_ptr(xstr), "{\"f\":{\"b\":10},\"n\":10}");
    } else if (i == 8) {
      IW_TEST_ASSERT_STR_EQUAL(iwxstr_ptr(xstr), "{\"f\":{\"b\":2},\"n\":2}");
    }
  }
  IW_TEST_ASSERT_EQUAL(i, 9);
  ejdb_list_destroy(&list);
  iwxstr_clear(log);

  // Q: /f/[b > 2 and b < 10] | asc /f/b
  rc = ejdb_list3(db, "c1", "/f/[b > 2 and b < 10] | asc /f/b", 0, log, &list);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
  IW_TEST_ASSERT_PTR_NOT_NULL(strstr(iwxstr_ptr(log),
                                "[INDEX] SELECTED UNIQUE|I64|10 /f/b EXPR1: 'b > 2' EXPR2: 'b < 10' "
                                "INIT: IWKV_CURSOR_GE STEP: IWKV_CURSOR_PREV ORDERBY"));
  IW_TEST_ASSERT_PTR_NOT_NULL(strstr(iwxstr_ptr(log), "[COLLECTOR] PLAIN"));
  i = 0;
  for (struct ejdb_doc *doc = list->first; doc; doc = doc->next, ++i) {
    iwxstr_clear(xstr);
    rc = jbl_as_json(doc->raw, jbl_xstr_json_printer, xstr, 0);
    IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
    if (i == 0) {
      IW_TEST_ASSERT_STR_EQUAL(iwxstr_ptr(xstr), "{\"f\":{\"b\":3},\"n\":3}");
    } else if (i == 6) {
      IW_TEST_ASSERT_STR_EQUAL(iwxstr_ptr(xstr), "{\"f\":{\"b\":9},\"n\":9}");
    }
  }
  IW_TEST_ASSERT_EQUAL(i, 7);
  ejdb_list_destroy(&list);
  iwxstr_clear(log);

  // Q: /f/[b > 2 and b < 10] | desc /f/b
  rc = ejdb_list3(db, "c1", "/f/[b > 2 and b < 10] | desc /f/b", 0, log, &list);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
  IW_TEST_ASSERT_PTR_NOT_NULL(strstr(iwxstr_ptr(log), "[INDEX] SELECTED UNIQUE|I64|10 /f/b EXPR1: 'b < 10' EXPR2: 'b > 2' "
                                "INIT: IWKV_CURSOR_GE STEP: IWKV_CURSOR_NEXT ORDERBY"));
  IW_TEST_ASSERT_PTR_NOT_NULL(strstr(iwxstr_ptr(log), "[COLLECTOR] PLAIN"));
  i = 0;
  for (struct ejdb_doc *doc = list->first; doc; doc = doc->next, ++i) {
    iwxstr_clear(xstr);
    rc = jbl_as_json(doc->raw, jbl_xstr_json_printer, xstr, 0);
    IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
    if (i == 0) {
      IW_TEST_ASSERT_STR_EQUAL(iwxstr_ptr(xstr), "{\"f\":{\"b\":9},\"n\":9}");
    } else if (i == 6) {
      IW_TEST_ASSERT_STR_EQUAL(iwxstr_ptr(xstr), "{\"f\":{\"b\":3},\"n\":3}");
    }
  }
  IW_TEST_ASSERT_EQUAL(i, 7);
  ejdb_list_destroy(&list);
  iwxstr_clear(log);

  rc = ejdb_close(&db);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
  iwxstr_destroy(log);
  iwxstr_destroy(xstr);
}

static void ejdb_test3_2(void) {
  struct ejdb_opts opts = {
    .kv = {
      .path = "ejdb_test3_2.db",
      .oflags = IWKV_TRUNC
    },
    .no_wal = true
  };

  struct ejdb *db;
  char dbuf[1024];
  struct ejdb_list *list = 0;
  int i = 0;
  IWXSTR *log = iwxstr_new();
  IW_TEST_ASSERT_PTR_NOT_NULL_FATAL(log);
  IWXSTR *xstr = iwxstr_new();
  IW_TEST_ASSERT_PTR_NOT_NULL_FATAL(xstr);

  iwrc rc = ejdb_open(&opts, &db);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);

  rc = ejdb_ensure_index(db, "a1", "/f/b", EJDB_IDX_I64);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);

  // Data:
  //
  //  {"f":{"b":16777215},"n":9}
  //  {"f":{"b":16777215},"n":7}
  //  {"f":{"b":16777215},"n":5}
  //  {"f":{"b":16777215},"n":3}
  //  {"f":{"b":16777215},"n":1}
  //  {"f":{"b":127},"n":10}
  //  {"f":{"b":127},"n":8}
  //  {"f":{"b":127},"n":6}
  //  {"f":{"b":127},"n":4}
  //  {"f":{"b":127},"n":2}
  //  {"f":{"b":126},"n":12}
  //  {"f":{"b":126},"n":11}
  //

  for (i = 1; i <= 10; ++i) {
    int v = (i % 2) ? 0xffffff : 127;
    //fprintf(stderr, "\n{\"f\":{\"b\":%d},\"n\":%d}", v, i);
    snprintf(dbuf, sizeof(dbuf), "{\"f\":{\"b\":%d},\"n\":%d}", v, i);
    rc = put_json(db, "a1", dbuf);
    IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
  }
  snprintf(dbuf, sizeof(dbuf), "{\"f\":{\"b\":%d},\"n\":%d}", 126, 11);
  rc = put_json(db, "a1", dbuf);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
  snprintf(dbuf, sizeof(dbuf), "{\"f\":{\"b\":%d},\"n\":%d}", 126, 12);
  rc = put_json(db, "a1", dbuf);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);

  // GT
  rc = ejdb_list3(db, "a1", "/f/[b > 127]", 0, log, &list);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);

  IW_TEST_ASSERT_PTR_NOT_NULL(strstr(iwxstr_ptr(log), "[INDEX] SELECTED I64|12 /f/b EXPR1: 'b > 127' "
                                "INIT: IWKV_CURSOR_GE STEP: IWKV_CURSOR_PREV"));

  i = 1;
  for (struct ejdb_doc *doc = list->first; doc; doc = doc->next, ++i) {
    iwxstr_clear(xstr);
    if (i == 1) {
      rc = jbl_as_json(doc->raw, jbl_xstr_json_printer, xstr, 0);
      IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
      IW_TEST_ASSERT_STR_EQUAL(iwxstr_ptr(xstr), "{\"f\":{\"b\":16777215},\"n\":1}");
    } else if (i == 9) {
      rc = jbl_as_json(doc->raw, jbl_xstr_json_printer, xstr, 0);
      IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
      IW_TEST_ASSERT_STR_EQUAL(iwxstr_ptr(xstr), "{\"f\":{\"b\":16777215},\"n\":9}");
    }
  }
  IW_TEST_ASSERT_EQUAL(i, 6);
  ejdb_list_destroy(&list);
  iwxstr_clear(log);

  // LT
  rc = ejdb_list3(db, "a1", "/f/[b < 127]", 0, log, &list);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
  IW_TEST_ASSERT_PTR_NOT_NULL(strstr(iwxstr_ptr(log), "SELECTED I64|12 /f/b EXPR1: 'b < 127' "
                                "INIT: IWKV_CURSOR_GE STEP: IWKV_CURSOR_NEXT"));

  i = 1;
  for (struct ejdb_doc *doc = list->first; doc; doc = doc->next, ++i) {
    iwxstr_clear(xstr);
    rc = jbl_as_json(doc->raw, jbl_xstr_json_printer, xstr, 0);
    IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
    if (i == 1) {
      IW_TEST_ASSERT_STR_EQUAL(iwxstr_ptr(xstr), "{\"f\":{\"b\":126},\"n\":12}");
    } else if (i == 2) {
      IW_TEST_ASSERT_STR_EQUAL(iwxstr_ptr(xstr), "{\"f\":{\"b\":126},\"n\":11}");
    }
  }
  IW_TEST_ASSERT_EQUAL(i, 3);
  ejdb_list_destroy(&list);
  iwxstr_clear(log);

  // LT2
  rc = ejdb_list3(db, "a1", "/f/[b < 16777216]", 0, log, &list);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
  i = 1;
  for (struct ejdb_doc *doc = list->first; doc; doc = doc->next, ++i) {
    iwxstr_clear(xstr);
    if (i == 1) {
      rc = jbl_as_json(doc->raw, jbl_xstr_json_printer, xstr, 0);
      IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
      IW_TEST_ASSERT_STR_EQUAL(iwxstr_ptr(xstr), "{\"f\":{\"b\":16777215},\"n\":9}");
    } else if (i == 12) {
      rc = jbl_as_json(doc->raw, jbl_xstr_json_printer, xstr, 0);
      IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
      IW_TEST_ASSERT_STR_EQUAL(iwxstr_ptr(xstr), "{\"f\":{\"b\":126},\"n\":11}");
    }
  }
  IW_TEST_ASSERT_EQUAL(i, 13);
  ejdb_list_destroy(&list);
  iwxstr_clear(log);

  // EQ
  rc = ejdb_list3(db, "a1", "/f/[b = 127]", 0, log, &list);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
  IW_TEST_ASSERT_PTR_NOT_NULL(strstr(iwxstr_ptr(log), "SELECTED I64|12 /f/b EXPR1: 'b = 127' "
                                "INIT: IWKV_CURSOR_EQ"));

  i = 1;
  for (struct ejdb_doc *doc = list->first; doc; doc = doc->next, ++i) {
    iwxstr_clear(xstr);
    if (i == 1) {
      rc = jbl_as_json(doc->raw, jbl_xstr_json_printer, xstr, 0);
      IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
      IW_TEST_ASSERT_STR_EQUAL(iwxstr_ptr(xstr), "{\"f\":{\"b\":127},\"n\":2}");
    } else if (i == 5) {
      rc = jbl_as_json(doc->raw, jbl_xstr_json_printer, xstr, 0);
      IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
      IW_TEST_ASSERT_STR_EQUAL(iwxstr_ptr(xstr), "{\"f\":{\"b\":127},\"n\":10}");
    }
  }
  IW_TEST_ASSERT_EQUAL(i, 6);
  ejdb_list_destroy(&list);
  iwxstr_clear(log);

  // IN
  rc = ejdb_list3(db, "a1", "/f/[b in [333, 16777215, 127, 16777216]]", 0, log, &list);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
  IW_TEST_ASSERT_PTR_NOT_NULL(strstr(iwxstr_ptr(log), "[INDEX] SELECTED I64|12 /f/b "
                                "EXPR1: 'b in [333,16777215,127,16777216]' "
                                "INIT: IWKV_CURSOR_EQ"));
  i = 1;
  for (struct ejdb_doc *doc = list->first; doc; doc = doc->next, ++i) {
    iwxstr_clear(xstr);
    if (i == 1) {
      rc = jbl_as_json(doc->raw, jbl_xstr_json_printer, xstr, 0);
      IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
      IW_TEST_ASSERT_STR_EQUAL(iwxstr_ptr(xstr), "{\"f\":{\"b\":127},\"n\":2}");
    } else if (i == 5) {
      rc = jbl_as_json(doc->raw, jbl_xstr_json_printer, xstr, 0);
      IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
      IW_TEST_ASSERT_STR_EQUAL(iwxstr_ptr(xstr), "{\"f\":{\"b\":127},\"n\":10}");
    } else if (i == 6) {
      rc = jbl_as_json(doc->raw, jbl_xstr_json_printer, xstr, 0);
      IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
      IW_TEST_ASSERT_STR_EQUAL(iwxstr_ptr(xstr), "{\"f\":{\"b\":16777215},\"n\":1}");
    } else if (i == 10) {
      rc = jbl_as_json(doc->raw, jbl_xstr_json_printer, xstr, 0);
      IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
      IW_TEST_ASSERT_STR_EQUAL(iwxstr_ptr(xstr), "{\"f\":{\"b\":16777215},\"n\":9}");
    }
  }
  IW_TEST_ASSERT_EQUAL(i, 11);

  ejdb_list_destroy(&list);
  iwxstr_clear(log);

  rc = ejdb_close(&db);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
  iwxstr_destroy(log);
  iwxstr_destroy(xstr);
}

static void ejdb_test3_3(void) {
  struct ejdb_opts opts = {
    .kv = {
      .path = "ejdb_test3_3.db",
      .oflags = IWKV_TRUNC
    },
    .no_wal = true
  };
  struct ejdb *db;
  char dbuf[1024];

  int i = 0;
  struct ejdb_list *list = 0;
  IWXSTR *log = iwxstr_new();
  IW_TEST_ASSERT_PTR_NOT_NULL_FATAL(log);
  IWXSTR *xstr = iwxstr_new();
  IW_TEST_ASSERT_PTR_NOT_NULL_FATAL(xstr);

  iwrc rc = ejdb_open(&opts, &db);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);

  rc = ejdb_ensure_index(db, "a2", "/f/b", EJDB_IDX_STR);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);

  char *data[] = {
    // len: 200
    "Ar4prlJssa2ckf0IpmDuRBZ2b0Q6PtPdTacjWFFuO23CiCjdyfHaliz9JaqK1HFEeaneiMO"
    "7sNh87oDLVkvz7TnOV22v0njqmmd6b8DSfzaCwxFxcqrF7MinjUvJvct1Fr07MJWeG7C6SP"
    "MlUjFQ4jNlds3kUQDP9yxQImH7BkmCqBCisIoh5zar8zSax1Pk7nZSpm1b",

    // len: 115
    "BkMSITU2qJ56xeX3nftUd3g4PuZwo9LY2mTGFtYKrrqhilPiR0UTHrDobstoShELlMHvPx61"
    "KF8qQRPAn4OOUttNtkPE95XsjZQ8PPZW9ruWo1R9UMx",

    // len: 64
    "C1257xkZuJqXhQ5v5eWG8TlwKdCY77DQ0ScLyC3nGDTtC3A8DPDAiVC09EBFTUxp",

    // len: 800
    "D9z1bYv2oEp8n8B0BtY1VI4ezy8adAnPvqno9rdxM7RsMZDcLQyCEJ3vDMFqoJaRNbCtdbHh09"
    "L0UijAR6wmQ87P90eAGKaEvuhoRzhoDZYpa37o7HZrBctcCxGHSrQMR0o1NKOz2vmEvhX6k02M"
    "QopatRrL6jIkr9XXKgekOh6xcVyvUcnr6ttD3tqF0v0QN3ZPnXRCcVYyx0Ot9T6EfZik7HO3QW"
    "jyblg4f4qqohprmGWKO8UfIIsF1gRPPacPc8oJXEFrbJu5NR4LidKpn6ygmTpstGVCanpCq2Yi"
    "pkWrQpC1LkdSh3h2hNMUZbgZDgsvGzocuBuGgnyDd6I91PJjBmbFTXmILkT9t0ApvCGJTrc9aB"
    "Sw5I9CAZRFRqVnRFUr7fA0OfQhN2zCu4d5m1XQg3yh9We4GI1ffhWsbnH4g59HbuAkm9jmz4mp"
    "B6IJUSewlgq6YDgfsPNQXHboBVWAuR9NONIpfpmnU4wjuwI3j3QJAbi81u23QXAWJETvVBRqqU"
    "ZqtqUjwnOCoPvkRV3WhfEHezmN9HTuxxl75WowRXyz8nwUe3xOXadmQwkhyYbWSSrO835XziTj"
    "58e00zGi6eLwXD7xrKC7YeEb7HE4L8eKeEFiM1xC00ySIDkBNoclMxmExPg6kBUpiUT7HAEfaN"
    "AN2VbdWFZsumDQHu3Q5XwrGdiQ6ubLTMuQEIv1IPTZIRTV5TQ59aUdiM6POdLFv9xuDjEgnBYd"
    "MxcP60sNDIakuW2IeabKScwF5yx9PAg7D9K5WVWhpSQuzDFiTSSJPwkQfoWo"
  };

  snprintf(dbuf, sizeof(dbuf), "{\"f\":{\"b\":\"%s\"},\"n\":%d}", data[0], 1);
  rc = put_json(db, "a2", dbuf);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);

  snprintf(dbuf, sizeof(dbuf), "{\"f\":{\"b\":\"%s\"},\"n\":%d}", data[1], 2);
  rc = put_json(db, "a2", dbuf);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);

  snprintf(dbuf, sizeof(dbuf), "{\"f\":{\"b\":\"%s\"},\"n\":%" PRId64 "}", data[1], INT64_MAX - 1);
  rc = put_json(db, "a2", dbuf);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);

  snprintf(dbuf, sizeof(dbuf), "{\"f\":{\"b\":\"%s\"},\"n\":%d}", data[2], 3);
  rc = put_json(db, "a2", dbuf);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);

  snprintf(dbuf, sizeof(dbuf), "{\"f\":{\"b\":\"%s\"},\"n\":%d}", data[2], 4);
  rc = put_json(db, "a2", dbuf);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);


  snprintf(dbuf, sizeof(dbuf), "{\"f\":{\"b\":\"%s\"},\"n\":%d}", data[3], 5);
  rc = put_json(db, "a2", dbuf);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);

  // Q: /f/[b >= data[0]]
  struct jql *q;
  rc = jql_create(&q, "a2", "/f/[b >= :?]");
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);

  rc = jql_set_str(q, 0, 0, data[0]);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);

  rc = ejdb_list4(db, q, 0, log, &list);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
  IW_TEST_ASSERT_PTR_NOT_NULL(strstr(iwxstr_ptr(log), "[INDEX] SELECTED STR|6 /f/b EXPR1: 'b >= :?' "
                                "INIT: IWKV_CURSOR_GE STEP: IWKV_CURSOR_PREV"));
  i = 1;
  for (struct ejdb_doc *doc = list->first; doc; doc = doc->next, ++i) {
    JBL jbl1, jbl2;
    rc = jbl_at(doc->raw, "/f/b", &jbl1);
    IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
    rc = jbl_at(doc->raw, "/n", &jbl2);
    IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
    int64_t llv = jbl_get_i64(jbl2);
    const char *str = jbl_get_str(jbl1);
    switch (i) {
      case 1:
        IW_TEST_ASSERT_EQUAL(llv, 1);
        IW_TEST_ASSERT_STR_EQUAL(str, data[0]);
        break;
      case 2:
        IW_TEST_ASSERT_EQUAL(llv, 2);
        IW_TEST_ASSERT_STR_EQUAL(str, data[1]);
        break;
      case 3:
        IW_TEST_ASSERT_EQUAL(llv, INT64_MAX - 1);
        IW_TEST_ASSERT_STR_EQUAL(str, data[1]);
        break;
      case 4:
        IW_TEST_ASSERT_EQUAL(llv, 3);
        IW_TEST_ASSERT_STR_EQUAL(str, data[2]);
        break;
      case 5:
        IW_TEST_ASSERT_EQUAL(llv, 4);
        IW_TEST_ASSERT_STR_EQUAL(str, data[2]);
        break;
      case 6:
        IW_TEST_ASSERT_EQUAL(llv, 5);
        IW_TEST_ASSERT_STR_EQUAL(str, data[3]);
        break;
    }
    jbl_destroy(&jbl1);
    jbl_destroy(&jbl2);
  }
  IW_TEST_ASSERT_EQUAL(i, 7);

  ejdb_list_destroy(&list);
  iwxstr_clear(log);

  // Q: /f/[b >= data[3]]
  rc = jql_set_str(q, 0, 0, data[3]);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);

  rc = ejdb_list4(db, q, 0, log, &list);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
  IW_TEST_ASSERT_PTR_NOT_NULL(strstr(iwxstr_ptr(log), "[INDEX] SELECTED STR|6 /f/b EXPR1: 'b >= :?' "
                                "INIT: IWKV_CURSOR_GE STEP: IWKV_CURSOR_PREV"));

  i = 1;
  for (struct ejdb_doc *doc = list->first; doc; doc = doc->next, ++i) {
    JBL jbl1, jbl2;
    rc = jbl_at(doc->raw, "/f/b", &jbl1);
    IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
    rc = jbl_at(doc->raw, "/n", &jbl2);
    IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
    int64_t llv = jbl_get_i64(jbl2);
    const char *str = jbl_get_str(jbl1);
    IW_TEST_ASSERT_EQUAL(llv, 5);
    IW_TEST_ASSERT_STR_EQUAL(str, data[3]);
    jbl_destroy(&jbl1);
    jbl_destroy(&jbl2);
  }
  IW_TEST_ASSERT_EQUAL(i, 2);

  // todo: record update
  // todo: record removal

  ejdb_list_destroy(&list);
  iwxstr_clear(log);
  jql_destroy(&q);

  rc = ejdb_close(&db);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
  iwxstr_destroy(log);
  iwxstr_destroy(xstr);
}

// Test array index
static void ejdb_test3_4(void) {
  struct ejdb_opts opts = {
    .kv = {
      .path = "ejdb_test3_4.db",
      .oflags = IWKV_TRUNC
    },
    .no_wal = true
  };
  struct ejdb *db;
  char dbuf[1024];

  int i = 0;
  struct ejdb_list *list = 0;
  int64_t docId = 0;

  IWPOOL *pool = iwpool_create(1024);
  IW_TEST_ASSERT_PTR_NOT_NULL_FATAL(pool);
  IWXSTR *log = iwxstr_new();
  IW_TEST_ASSERT_PTR_NOT_NULL_FATAL(log);
  IWXSTR *xstr = iwxstr_new();
  IW_TEST_ASSERT_PTR_NOT_NULL_FATAL(xstr);

  iwrc rc = ejdb_open(&opts, &db);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);

  rc = ejdb_ensure_index(db, "a3", "/tags", EJDB_IDX_STR);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);

  snprintf(dbuf, sizeof(dbuf), "{\"tags\": [\"foo\", \"bar\", \"gaz\"],\"n\":%d}", 1);
  rc = put_json(db, "a3", dbuf);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);

  snprintf(dbuf, sizeof(dbuf), "{\"tags\": [\"gaz\", \"zaz\"],\"n\":%d}", 2);
  rc = put_json2(db, "a3", dbuf, &docId);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);

  struct jql *q;
  rc = jql_create(&q, "a3", "/tags/[** in :tags]");
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);

  // Q:
  JBL_NODE qtags;
  rc = jbn_from_json("[\"zaz\",\"gaz\"]", &qtags, pool);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);

  rc = jql_set_json(q, "tags", 0, qtags);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);

  rc = ejdb_list4(db, q, 0, log, &list);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);

  IW_TEST_ASSERT_PTR_NOT_NULL(strstr(iwxstr_ptr(log),
                                "[INDEX] SELECTED STR|5 /tags EXPR1: '** in :tags' "
                                "INIT: IWKV_CURSOR_EQ"));
  i = 1;
  for (struct ejdb_doc *doc = list->first; doc; doc = doc->next, ++i) {
    iwxstr_clear(xstr);
    rc = jbl_as_json(doc->raw, jbl_xstr_json_printer, xstr, 0);
    IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
    if (i == 1) {
      IW_TEST_ASSERT_STR_EQUAL(iwxstr_ptr(xstr), "{\"tags\":[\"foo\",\"bar\",\"gaz\"],\"n\":1}");
    } else if ((i == 2) || (i == 3)) {
      IW_TEST_ASSERT_STR_EQUAL(iwxstr_ptr(xstr), "{\"tags\":[\"gaz\",\"zaz\"],\"n\":2}");
    }
  }
  IW_TEST_ASSERT_EQUAL(i, 4);
  ejdb_list_destroy(&list);
  iwxstr_clear(log);


  // Get
  IW_TEST_ASSERT_TRUE(docId > 0);
  JBL jbl;
  rc = ejdb_get(db, "a3", docId, &jbl);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
  iwxstr_clear(xstr);
  rc = jbl_as_json(jbl, jbl_xstr_json_printer, xstr, 0);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
  jbl_destroy(&jbl);
  IW_TEST_ASSERT_STR_EQUAL(iwxstr_ptr(xstr), "{\"tags\":[\"gaz\",\"zaz\"],\"n\":2}");
  rc = put_json2(db, "a3", "{\"tags\": [\"gaz\",\"zaz\"],\"n\":2}", &docId);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);

  // Update {"tags":["gaz","zaz", "boo"], "n":2}
  rc = put_json2(db, "a3", "{\"tags\": [\"gaz\",\"zaz\",\"boo\"],\"n\":2}", &docId);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);

  // Q:
  rc = jbn_from_json("[\"zaz\",\"boo\"]", &qtags, pool);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
  rc = jql_set_json(q, "tags", 0, qtags);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);

  rc = ejdb_list4(db, q, 0, log, &list);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
  IW_TEST_ASSERT_PTR_NOT_NULL(strstr(iwxstr_ptr(log),
                                "[INDEX] SELECTED STR|6 /tags EXPR1: '** in :tags' "
                                "INIT: IWKV_CURSOR_EQ"));
  i = 1;
  for (struct ejdb_doc *doc = list->first; doc; doc = doc->next, ++i) {
    iwxstr_clear(xstr);
    rc = jbl_as_json(doc->raw, jbl_xstr_json_printer, xstr, 0);
    IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
    IW_TEST_ASSERT_STR_EQUAL(iwxstr_ptr(xstr), "{\"tags\":[\"gaz\",\"zaz\",\"boo\"],\"n\":2}");
  }
  IW_TEST_ASSERT_EQUAL(i, 3);
  ejdb_list_destroy(&list);
  iwxstr_clear(log);

  // Remove last
  rc = ejdb_del(db, "a3", docId);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);

  // G2
  rc = jbn_from_json("[\"gaz\"]", &qtags, pool);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
  rc = jql_set_json(q, "tags", 0, qtags);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);

  rc = ejdb_list4(db, q, 0, log, &list);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
  IW_TEST_ASSERT_PTR_NOT_NULL(strstr(iwxstr_ptr(log),
                                "[INDEX] SELECTED STR|3 /tags EXPR1: '** in :tags' "
                                "INIT: IWKV_CURSOR_EQ"));
  i = 1;
  for (struct ejdb_doc *doc = list->first; doc; doc = doc->next, ++i) {
    iwxstr_clear(xstr);
    rc = jbl_as_json(doc->raw, jbl_xstr_json_printer, xstr, 0);
    IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
    IW_TEST_ASSERT_STR_EQUAL(iwxstr_ptr(xstr), "{\"tags\":[\"foo\",\"bar\",\"gaz\"],\"n\":1}");
  }
  IW_TEST_ASSERT_EQUAL(i, 2);

  ejdb_list_destroy(&list);
  iwxstr_clear(log);


  jql_destroy(&q);

  rc = jql_create(&q, "a3", "/[n in :v]");
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
  rc = jbn_from_json("{\"x\":1}", &qtags, pool);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
  rc = jql_set_json(q, "v", 0, qtags);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
  rc = ejdb_list4(db, q, 0, 0, &list);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
  IW_TEST_ASSERT_PTR_NULL(list->first);
  ejdb_list_destroy(&list);
  jql_destroy(&q);

  rc = ejdb_close(&db);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
  iwxstr_destroy(log);
  iwxstr_destroy(xstr);
  iwpool_destroy(pool);
}

static void ejdb_test3_5(void) {
  struct ejdb_opts opts = {
    .kv = {
      .path = "ejdb_test3_5.db",
      .oflags = IWKV_TRUNC
    },
    .no_wal = true
  };
  struct ejdb *db;
  struct ejdb_list *list = 0;
  char dbuf[1024];
  IWXSTR *xstr = iwxstr_new();
  IW_TEST_ASSERT_PTR_NOT_NULL_FATAL(xstr);

  iwrc rc = ejdb_open(&opts, &db);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);

  for (int i = 1; i <= 10; ++i) {
    snprintf(dbuf, sizeof(dbuf), "{\"f\":{\"b\":%d},\"n\":%d}", i, i);
    rc = put_json(db, "c1", dbuf);
    IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
  }

  rc = ejdb_list3(db, "c1", "/f/[b = 2] | del", 0, 0, &list);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
  int i = 0;
  for (struct ejdb_doc *doc = list->first; doc; doc = doc->next, ++i) {
    iwxstr_clear(xstr);
    rc = jbl_as_json(doc->raw, jbl_xstr_json_printer, xstr, 0);
    IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
    IW_TEST_ASSERT_STR_EQUAL(iwxstr_ptr(xstr), "{\"f\":{\"b\":2},\"n\":2}");
  }
  IW_TEST_ASSERT_EQUAL_FATAL(i, 1);
  ejdb_list_destroy(&list);

  // Check if /f/[b = 2] has been deleted
  rc = ejdb_list3(db, "c1", "/f/[b = 2]", 0, 0, &list);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
  IW_TEST_ASSERT_PTR_NULL(list->first);
  ejdb_list_destroy(&list);

  // Ensure index on /f/b
  rc = ejdb_ensure_index(db, "c2", "/f/b", EJDB_IDX_UNIQUE | EJDB_IDX_I64);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);

  rc = ejdb_list3(db, "c1", "/f/[b = 3] | del", 0, 0, &list);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
  ejdb_list_destroy(&list);

  // Check if /f/[b = 3] has been deleted
  rc = ejdb_list3(db, "c1", "/f/[b = 3]", 0, 0, &list);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
  IW_TEST_ASSERT_PTR_NULL(list->first);
  ejdb_list_destroy(&list);

  rc = ejdb_list3(db, "c1", "/* | asc /f/b", 0, 0, &list);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
  i = 0;
  for (struct ejdb_doc *doc = list->first; doc; doc = doc->next, ++i) {
    iwxstr_clear(xstr);
    rc = jbl_as_json(doc->raw, jbl_xstr_json_printer, xstr, 0);
    IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
    if (i == 0) {
      IW_TEST_ASSERT_STR_EQUAL(iwxstr_ptr(xstr), "{\"f\":{\"b\":1},\"n\":1}");
    } else if (i == 1) {
      IW_TEST_ASSERT_STR_EQUAL(iwxstr_ptr(xstr), "{\"f\":{\"b\":4},\"n\":4}");
    } else if (i == 7) {
      IW_TEST_ASSERT_STR_EQUAL(iwxstr_ptr(xstr), "{\"f\":{\"b\":10},\"n\":10}");
    }
  }
  ejdb_list_destroy(&list);
  IW_TEST_ASSERT_EQUAL_FATAL(i, 8);

  // Remove rest of elements
  rc = ejdb_list3(db, "c1", "/* | del | desc /f/b", 0, 0, &list);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
  ejdb_list_destroy(&list);

  // Check coll is empty
  rc = ejdb_list3(db, "c1", "/*", 0, 0, &list);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
  IW_TEST_ASSERT_PTR_NULL(list->first);
  ejdb_list_destroy(&list);

  rc = ejdb_close(&db);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
  iwxstr_destroy(xstr);
}

static void jql_free_str(void *ptr, void *op) {
  if (ptr) {
    free(ptr);
  }
}

static void ejdb_test3_6(void) {
  struct ejdb_opts opts = {
    .kv = {
      .path = "ejdb_test3_6.db",
      .oflags = IWKV_TRUNC
    }
  };

  struct jql *q;
  struct ejdb *db;
  struct ejdb_list *list = 0;
  IWXSTR *xstr = iwxstr_new();
  IW_TEST_ASSERT_PTR_NOT_NULL_FATAL(xstr);

  iwrc rc = ejdb_open(&opts, &db);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);

  rc = ejdb_ensure_index(db, "mycoll", "/foo", EJDB_IDX_UNIQUE | EJDB_IDX_STR);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);


  rc = put_json(db, "mycoll", "{\"foo\":\"baz\",\"baz\":\"qux\"}");
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);

  rc = jql_create(&q, 0, "@mycoll/[foo re :?]");
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);

  rc = jql_set_regexp(q, 0, 0, ".*");
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);

  rc = ejdb_list4(db, q, 0, 0, &list);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
  IW_TEST_ASSERT_PTR_NOT_NULL_FATAL(list->first);

  iwxstr_clear(xstr);
  rc = jbl_as_json(list->first->raw, jbl_xstr_json_printer, xstr, 0);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
  IW_TEST_ASSERT_STR_EQUAL(iwxstr_ptr(xstr), "{\"foo\":\"baz\",\"baz\":\"qux\"}");
  ejdb_list_destroy(&list);

  // Now set regexp again
  rc = jql_set_regexp2(q, 0, 0, strdup(".*"), jql_free_str, 0);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);

  rc = ejdb_list4(db, q, 0, 0, &list);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
  IW_TEST_ASSERT_PTR_NOT_NULL_FATAL(list->first);

  ejdb_list_destroy(&list);

  rc = ejdb_close(&db);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
  iwxstr_destroy(xstr);
  jql_destroy(&q);
}

static void ejdb_test3_7(void) {
  struct ejdb_opts opts = {
    .kv = {
      .path = "ejdb_test3_7.db",
      .oflags = IWKV_TRUNC
    }
  };
  struct ejdb *db;
  iwrc rc = ejdb_open(&opts, &db);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);

  rc = put_json(db, "cc1", "{'foo':1}");
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);

  rc = ejdb_rename_collection(db, "cc1", "cc2");
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);

  JBL jbl;
  rc = ejdb_get(db, "cc2", 1, &jbl);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
  jbl_destroy(&jbl);

  rc = ejdb_rename_collection(db, "cc1", "cc2");
  IW_TEST_ASSERT_EQUAL_FATAL(rc, EJDB_ERROR_COLLECTION_NOT_FOUND);

  rc = ejdb_rename_collection(db, "cc2", "cc2");
  IW_TEST_ASSERT_EQUAL_FATAL(rc, EJDB_ERROR_TARGET_COLLECTION_EXISTS);

  rc = ejdb_rename_collection(db, "cc2", "");
  IW_TEST_ASSERT_EQUAL_FATAL(rc, EJDB_ERROR_INVALID_COLLECTION_NAME);

  char lname[EJDB_COLLECTION_NAME_MAX_LEN + 2];
  memset(lname, 'a', sizeof(lname) - 1);
  lname[sizeof(lname) - 1] = '\0';
  rc = ejdb_rename_collection(db, "cc2", lname);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, EJDB_ERROR_INVALID_COLLECTION_NAME);

  rc = ejdb_close(&db);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);

  opts.kv.oflags = 0;

  rc = ejdb_open(&opts, &db);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);

  rc = ejdb_get(db, "cc2", 1, &jbl);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
  jbl_destroy(&jbl);

  rc = ejdb_close(&db);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
}

static void ejdb_test3_8(void) {
  struct ejdb_opts opts = {
    .kv = {
      .path = "ejdb_test3_8.db",
      .oflags = IWKV_TRUNC
    },
    .no_wal = true
  };

  struct ejdb *db;
  struct jql *q;
  char buf[64];
  JBL_NODE n;

  int64_t id1 = 0, id2 = 0;
  struct ejdb_list *list = 0;

  IWPOOL *pool = iwpool_create(255);
  IWXSTR *log = iwxstr_new();
  IW_TEST_ASSERT_PTR_NOT_NULL_FATAL(log);

  iwrc rc = ejdb_open(&opts, &db);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);

  rc = put_json2(db, "users", "{'name':'Andy'}", &id1);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);

  rc = put_json2(db, "users", "{'name':'John'}", &id2);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);

  rc = jql_create(&q, "users", "/=:?");
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
  rc = jql_set_i64(q, 0, 0, id1);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);

  rc = ejdb_list4(db, q, 0, log, &list);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);

  IW_TEST_ASSERT_PTR_NOT_NULL(strstr(iwxstr_ptr(log), "[INDEX] PK [COLLECTOR] PLAIN"));
  IW_TEST_ASSERT_PTR_NOT_NULL(list->first);
  IW_TEST_ASSERT_PTR_NULL(list->first->next);

  jql_destroy(&q);
  ejdb_list_destroy(&list);
  iwxstr_clear(log);

  rc = jql_create(&q, 0, "@users/=:id");
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
  rc = jql_set_str(q, "id", 0, "1");
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
  rc = ejdb_list4(db, q, 0, log, &list);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
  IW_TEST_ASSERT_PTR_NOT_NULL(list->first);
  IW_TEST_ASSERT_PTR_NULL(list->first->next);
  jql_destroy(&q);
  ejdb_list_destroy(&list);

  // matching against PK array
  snprintf(buf, sizeof(buf), "@users/=[%" PRId64 ",%" PRId64 "]", id1, id2);
  rc = jql_create(&q, 0, buf);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
  rc = ejdb_list4(db, q, 0, log, &list);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
  IW_TEST_ASSERT_PTR_NOT_NULL(list->first);
  IW_TEST_ASSERT_PTR_NOT_NULL(list->first->next);
  jql_destroy(&q);
  ejdb_list_destroy(&list);

  // matching against PK array as JSON query paramater
  snprintf(buf, sizeof(buf), "[%" PRId64 ",%" PRId64 "]", id1, id2);
  rc = jbn_from_json(buf, &n, pool);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
  rc = jql_create(&q, 0, "@users/=:?");
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
  rc = jql_set_json(q, 0, 0, n);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
  rc = ejdb_list4(db, q, 0, log, &list);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
  IW_TEST_ASSERT_PTR_NOT_NULL(list->first);
  IW_TEST_ASSERT_PTR_NOT_NULL(list->first->next);
  jql_destroy(&q);
  ejdb_list_destroy(&list);

  snprintf(buf, sizeof(buf), "\"%" PRId64 "\"", id2);
  rc = jbn_from_json(buf, &n, pool);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
  rc = jql_create(&q, 0, "@users/=:?");
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
  rc = jql_set_json(q, 0, 0, n);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
  rc = ejdb_list4(db, q, 0, log, &list);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
  IW_TEST_ASSERT_PTR_NOT_NULL_FATAL(list->first);
  IW_TEST_ASSERT_EQUAL(list->first->id, id2);
  IW_TEST_ASSERT_PTR_NULL(list->first->next);
  jql_destroy(&q);
  ejdb_list_destroy(&list);

  rc = ejdb_close(&db);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
  iwxstr_destroy(log);
  iwpool_destroy(pool);
}

static void ejdb_test3_9(void) {
  struct ejdb_opts opts = {
    .kv = {
      .path = "ejdb_test3_9",
      .oflags = IWKV_TRUNC
    },
    .no_wal = true
  };
  struct ejdb *db;
  struct ejdb_list *list = 0;
  iwrc rc = ejdb_open(&opts, &db);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);

  rc = put_json(db, "zzz", "[[\"one\",\"two\"]]");
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);

  rc = put_json(db, "zzz", "[[\"red\",\"brown\"],[false]]");
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);

  rc = ejdb_list3(db, "zzz", "/*/[** = one]", 0, 0, &list);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);

  IW_TEST_ASSERT_PTR_NOT_NULL(list->first);
  IW_TEST_ASSERT_PTR_NULL(list->first->next);

  ejdb_list_destroy(&list);

  rc = ejdb_close(&db);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
}

// Regression: JSON paths addressing array elements by their position.
//
// The query document traversal used to pass `iter.idx` as the key of an array
// element, but `binn_iter_next()` reports `idx == -1` for list elements. So a
// position node like `/arr/1` never matched anything, while `/arr/-1` matched
// any element. The traversal must pass the element position instead.
static void ejdb_test3_10(void) {
  struct ejdb_opts opts = {
    .kv = {
      .path = "ejdb_test3_10.db",
      .oflags = IWKV_TRUNC
    },
    .no_wal = true
  };
  struct ejdb *db;
  struct ejdb_list *list = 0;
  iwrc rc = ejdb_open(&opts, &db);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);

  rc = put_json(db, "pos", "{'arr':['a','b','c'],'nest':{'tags':[{'v':1},{'v':2}]}}");
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
  rc = put_json(db, "pos", "{'arr':['x']}");
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);

  static const struct {
    const char *query;
    int expected; // Number of matched documents
  } cases[] = {
    { "/arr/1", 1 },         // Second element exists
    { "/arr/2", 1 },         // Third element exists
    { "/arr/3", 0 },         // Out of bounds
    { "/arr/-1", 0 },        // Negative position is not a wildcard
    { "/nest/tags/1/v", 1 }, // Position of an object inside a nested array
    { "/arr/*", 2 },         // Any element
  };
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
    int num = 0;
    rc = ejdb_list3(db, "pos", cases[i].query, 0, 0, &list);
    IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
    for (struct ejdb_doc *doc = list->first; doc; doc = doc->next) {
      ++num;
    }
    ejdb_list_destroy(&list);
    IW_TEST_ASSERT_EQUAL(num, cases[i].expected);
  }

  rc = ejdb_close(&db);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
}

// Regression: the same patch applied to several documents of one query.
//
// The query owns a single patch tree, and `jbn_patch_auto()` links patch nodes
// into the patched document. Without a per-document copy of the patch, the next
// document relinks nodes from the already released document pool, which
// corrupts the previously patched documents (keys may be lost or renamed).
static void ejdb_test3_11(void) {
  struct ejdb_opts opts = {
    .kv = {
      .path = "ejdb_test3_11.db",
      .oflags = IWKV_TRUNC
    },
    .no_wal = true
  };
  struct ejdb *db;
  iwrc rc = ejdb_open(&opts, &db);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);

  rc = put_json(db,
                "ap",
                "{'firstName':'John','lastName':'Ryan','age':39,'tags':['a','bestseller'],'meta':{'x':{'y':7}},'active':true,'score':1.5,'nil':null}");
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
  rc = put_json(db, "ap", "{'firstName':'John','lastName':'Ryan2','age':39}");
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);

  // The same merge patch is applied to every document of the collection.
  // Stream execution without a caller provided pool is used here, since the
  // per-document patch pool is released right after a document is patched.
  struct jql *q;
  rc = jql_create(&q, 0, "@ap/* | apply {\"adult\": true}");
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
  struct ejdb_exec ux = {
    .db = db,
    .q = q,
  };
  rc = ejdb_exec(&ux);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
  IW_TEST_ASSERT_EQUAL(ux.cnt, 2);
  jql_destroy(&q);

  // Both documents must keep all of their keys
  IWXSTR *xstr = iwxstr_new();
  IW_TEST_ASSERT_PTR_NOT_NULL_FATAL(xstr);
  static const struct {
    int64_t     id;
    const char *expect[4];
  } docs[] = {
    { 1, { "\"firstName\":\"John\"", "\"lastName\":\"Ryan\"", "\"age\":39", "\"adult\":true" } },
    { 2, { "\"firstName\":\"John\"", "\"lastName\":\"Ryan2\"", "\"age\":39", "\"adult\":true" } },
  };
  for (size_t i = 0; i < sizeof(docs) / sizeof(docs[0]); ++i) {
    JBL jbl;
    rc = ejdb_get(db, "ap", docs[i].id, &jbl);
    IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
    iwxstr_clear(xstr);
    rc = jbl_as_json(jbl, jbl_xstr_json_printer, xstr, 0);
    IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
    jbl_destroy(&jbl);
    for (size_t j = 0; j < sizeof(docs[i].expect) / sizeof(docs[i].expect[0]); ++j) {
      IW_TEST_ASSERT_PTR_NOT_NULL(strstr(iwxstr_ptr(xstr), docs[i].expect[j]));
    }
  }
  iwxstr_destroy(xstr);

  rc = ejdb_close(&db);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
}

// A conflict on /v must preserve both documents and undo the earlier change to /n.
static void ejdb_test3_12(void) {
  struct ejdb_opts opts = {
    .kv = { .path = "ejdb_test3_12.db", .oflags = IWKV_TRUNC }
  };
  struct ejdb *db;
  struct jbl *doc;
  int64_t id = 2;
  IW_TEST_ASSERT_EQUAL_FATAL(ejdb_open(&opts, &db), 0);
  IW_TEST_ASSERT_EQUAL_FATAL(ejdb_ensure_index(db, "c1", "/v", EJDB_IDX_UNIQUE | EJDB_IDX_STR), 0);
  IW_TEST_ASSERT_EQUAL_FATAL(ejdb_ensure_index(db, "c1", "/n", EJDB_IDX_UNIQUE | EJDB_IDX_I64), 0);
  IW_TEST_ASSERT_EQUAL_FATAL(put_json(db, "c1", "{'v':'one','n':10}"), 0);
  IW_TEST_ASSERT_EQUAL_FATAL(put_json(db, "c1", "{'v':'two','n':20}"), 0);

  iwrc rc = put_json2(db, "c1", "{'v':'one','n':30}", &id);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, EJDB_ERROR_UNIQUE_INDEX_CONSTRAINT_VIOLATED);

  for (int pass = 0; pass < 2; ++pass) {
    if (pass) {
      IW_TEST_ASSERT_EQUAL_FATAL(ejdb_close(&db), 0);
      opts.kv.oflags = 0;
      IW_TEST_ASSERT_EQUAL_FATAL(ejdb_open(&opts, &db), 0);
    }
    const char *v;
    int64_t n;
    IW_TEST_ASSERT_EQUAL_FATAL(ejdb_get(db, "c1", id, &doc), 0);
    IW_TEST_ASSERT_EQUAL_FATAL(jbl_object_get_str(doc, "v", &v), 0);
    IW_TEST_ASSERT_STR_EQUAL(v, "two");
    IW_TEST_ASSERT_EQUAL_FATAL(jbl_object_get_i64(doc, "n", &n), 0);
    IW_TEST_ASSERT_EQUAL(n, 20);
    jbl_destroy(&doc);

    static const struct {
      const char *query;
      int64_t     id;
    } cases[] = {
      { "/[v=one]", 1 }, { "/[v=two]", 2 }, { "/[n=20]", 2 }
    };
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
      struct ejdb_list *list;
      IW_TEST_ASSERT_EQUAL_FATAL(ejdb_list2(db, "c1", cases[i].query, 0, &list), 0);
      IW_TEST_ASSERT_PTR_NOT_NULL_FATAL(list->first);
      IW_TEST_ASSERT_EQUAL(list->first->id, cases[i].id);
      IW_TEST_ASSERT_PTR_NULL(list->first->next);
      ejdb_list_destroy(&list);
    }
  }
  // Neither rejected write should claim ID 3 or the new /n key.
  rc = put_json(db, "c1", "{'v':'two','n':30}");
  IW_TEST_ASSERT_EQUAL_FATAL(rc, EJDB_ERROR_UNIQUE_INDEX_CONSTRAINT_VIOLATED);
  IW_TEST_ASSERT_EQUAL(ejdb_get(db, "c1", 3, &doc), IWKV_ERROR_NOTFOUND);
  jbl_destroy(&doc);
  id = 0;
  IW_TEST_ASSERT_EQUAL_FATAL(put_json2(db, "c1", "{'v':'three','n':30}", &id), 0);
  IW_TEST_ASSERT_EQUAL(id, 3);
  IW_TEST_ASSERT_EQUAL_FATAL(ejdb_close(&db), 0);
}

int main(int argc, char *argv[]) {
  static const struct iw_test_case cases[] = {
    IW_TEST_CASE(ejdb_test3_1),
    IW_TEST_CASE(ejdb_test3_2),
    IW_TEST_CASE(ejdb_test3_3),
    IW_TEST_CASE(ejdb_test3_4),
    IW_TEST_CASE(ejdb_test3_5),
    IW_TEST_CASE(ejdb_test3_6),
    IW_TEST_CASE(ejdb_test3_7),
    IW_TEST_CASE(ejdb_test3_8),
    IW_TEST_CASE(ejdb_test3_9),
    IW_TEST_CASE(ejdb_test3_10),
    IW_TEST_CASE(ejdb_test3_11),
    IW_TEST_CASE(ejdb_test3_12),
  };
  return iw_test_run(argc, argv, IW_TEST_SUITE("ejdb_test3", cases, init_suite, clean_suite));
}

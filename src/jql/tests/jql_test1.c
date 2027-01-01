#include "jqp.h"
#include "ejdb2_internal.h"
#include <iowow/iwxstr.h>
#include <iowow/iwutils.h>
#include "iwtests.h"
#include <stdlib.h>

static int init_suite(void) {
  iwrc rc = ejdb_init();
  return rc;
}

static void clean_suite(void) {
}

static void _jql_test1_1(int num, iwrc expected) {
  fprintf(stderr, "%03d.jql\n", num);

  iwrc rc;
  char path[64];
  char path_expected[64];
  struct jqp_aux *aux;
  char *data, *edata = 0;
  IWXSTR *res = iwxstr_new();
  IW_TEST_ASSERT_PTR_NOT_NULL_FATAL(res);

  snprintf(path, sizeof(path), "data%c%03d.jql", IW_PATH_CHR, num);
  snprintf(path_expected, sizeof(path_expected), "data%c%03d.expected.jql", IW_PATH_CHR, num);
  data = iwu_file_read_as_buf(path);
  IW_TEST_ASSERT_PTR_NOT_NULL_FATAL(data);

  rc = jqp_aux_create(&aux, data);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);

  rc = jqp_parse(aux);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, expected);
  if (expected) {
    goto finish;
  }

  IW_TEST_ASSERT_PTR_NOT_NULL_FATAL(aux->query);

  edata = iwu_file_read_as_buf(path_expected);
  IW_TEST_ASSERT_PTR_NOT_NULL_FATAL(edata);
  rc = jqp_print_query(aux->query, jbl_xstr_json_printer, res);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);

  // fprintf(stderr, "%s\n", iwxstr_ptr(res));
  // fprintf(stderr, "%s\n", path_expected);
  // fprintf(stderr, "%s\n", edata);

  //  fprintf(stderr, "%d\n", strcmp(edata, iwxstr_ptr(res)));
  //  FILE *out = fopen("out.txt", "w+");
  //  fprintf(out, "%s", iwxstr_ptr(res));
  //  fclose(out);

  IW_TEST_ASSERT_EQUAL_FATAL(strcmp(edata, iwxstr_ptr(res)), 0);

finish:
  if (edata) {
    free(edata);
  }
  free(data);
  iwxstr_destroy(res);
  jqp_aux_destroy(&aux);
}

static void jql_test1_1(void) {
  _jql_test1_1(22, 0);

  for (int i = 0; i <= 10; ++i) {
    _jql_test1_1(i, 0);
  }
  for (int i = 11; i <= 13; ++i) {
    _jql_test1_1(i, JQL_ERROR_QUERY_PARSE);
  }
  for (int i = 14; i <= 22; ++i) {
    _jql_test1_1(i, 0);
  }
}

static void _jql_test1_2(const char *jsondata, const char *q, bool match) {
  JBL jbl;
  struct jql *jql;
  char *json = iwu_replace_char(strdup(jsondata), '\'', '"');
  IW_TEST_ASSERT_PTR_NOT_NULL_FATAL(json);
  iwrc rc = jql_create(&jql, "c1", q);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
  rc = jbl_from_json(&jbl, json);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
  bool m = false;
  rc = jql_matched(jql, jbl, &m);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
  IW_TEST_ASSERT_EQUAL_FATAL(m, match);

  jql_destroy(&jql);
  jbl_destroy(&jbl);
  free(json);
}

static void jql_test1_2(void) {
  _jql_test1_2("{}", "/*", true);
  _jql_test1_2("{}", "/**", true);
  _jql_test1_2("{'foo':{'bar':22}}", "/*", true);
  _jql_test1_2("{'foo':{'bar':22}}", "/**", true);
  _jql_test1_2("{'foo':{'bar':22}}", "/foo/bar", true);
  _jql_test1_2("{'foo':{'bar':22}}", "/foo/baz", false);
  _jql_test1_2("{'foo':{'bar':22}}", "/foo/bar and /foo/bar or /foo", true);
  _jql_test1_2("{'foo':{'bar':22}}", "/foo/baz or /foo", true);
  _jql_test1_2("{'foo':{'bar':22}}", "/foo/baz and (/foo/daz or /foo/bar)", false);
  _jql_test1_2("{'foo':{'bar':22}}", "(/boo or /foo) and (/foo/daz or /foo/bar)", true);
  _jql_test1_2("{'foo':{'bar':22, 'bar2':'vvv2'}}", "/foo/bar2", true);

  // Negated top level filter must be evaluated against the whole document
  _jql_test1_2("{'name':'Anton','age':20}", "/name and not /age", false);
  _jql_test1_2("{'age':20,'name':'Anton'}", "/name and not /age", false);
  _jql_test1_2("{'name':'Anton','other':10}", "/name and not /age", true);
  _jql_test1_2("{'name':'Anton'}", "/name and not /age", true);
  _jql_test1_2("{'age':20}", "/name or not /age", false);
  _jql_test1_2("{'other':10}", "/name or not /age", true);

  // Node expressions combining conditions on different fields
  _jql_test1_2("{'name':'Anton','age':20}", "/[name = Anton and age = 20]", true);
  _jql_test1_2("{'age':20,'name':'Anton'}", "/[name = Anton and age = 20]", true);
  _jql_test1_2("{'name':'Anton','age':21}", "/[name = Anton and age = 20]", false);
  _jql_test1_2("{'name':'Anton'}", "/[name = Anton and age = 20]", false);
  _jql_test1_2("{'name':'Anton','age':20}", "/[name = Anton and name = Anton]", true);
  _jql_test1_2("{'age':25}", "/[age > 20 and age < 30]", true);
  _jql_test1_2("{'age':20}", "/[age > 20 and age < 30]", false);
  _jql_test1_2("{'name':'Anton','age':20}", "/[name = Anton or age = 30]", true);
  _jql_test1_2("{'name':'Bob','age':30}", "/[name = Anton or age = 20]", false);
  _jql_test1_2("{'p':{'name':'Anton','age':20}}", "/p/[name = Anton and age = 20]", true);
  _jql_test1_2("{'a':1,'b':2,'c':3}", "/[a = 1 and b = 2 and c = 3]", true);
  _jql_test1_2("{'a':1,'b':2}", "/[a = 1 and b = 2 and c = 3]", false);
  // Conditions of the same node expression must not leak between objects
  _jql_test1_2("{'a':{'x':1},'b':{'y':2}}", "/**/[x = 1 and y = 2]", false);
  _jql_test1_2("{'a':{'x':1,'y':2}}", "/**/[x = 1 and y = 2]", true);
  // Already evaluated conditions must keep their state while other fields are visited
  _jql_test1_2("{'a':1,'b':2,'c':3}", "/[a = 1 and not b = 2 and c = 3]", false);
  _jql_test1_2("{'a':1,'b':3,'c':3}", "/[a = 1 and not b = 2 and c = 3]", true);
  _jql_test1_2("{'a':1,'c':3}", "/[a = 1 and not b = 2 and c = 3]", true);

  // Negated conditions must be evaluated at the end of the object scope
  _jql_test1_2("{'name':'Anton','age':20}", "/[name = Anton and not age = 20]", false);
  _jql_test1_2("{'age':20,'name':'Anton'}", "/[name = Anton and not age = 20]", false);
  _jql_test1_2("{'name':'Anton','age':30}", "/[name = Anton and not age = 20]", true);
  _jql_test1_2("{'name':'Anton'}", "/[name = Anton and not age = 20]", true);
  _jql_test1_2("{'a':1,'c':{'d':9}}", "/[a = 1 and not b = 2]", true);
  _jql_test1_2("{'a':1,'c':{'d':9},'b':2}", "/[a = 1 and not b = 2]", false);
  _jql_test1_2("{'foo':{'a':1}}", "/foo/[a = 1 and not b = 2]", true);
  _jql_test1_2("{'foo':{'a':1,'b':2}}", "/foo/[a = 1 and not b = 2]", false);
  _jql_test1_2("{'foo':{'a':1},'bar':1}", "/foo/[a = 1 and not b = 2]", true);
  _jql_test1_2("{'p':{'a':1},'q':{'a':1,'b':2}}", "/*/[a = 1 and not b = 2]", true);
  _jql_test1_2("{'p':{'a':1,'b':2},'q':{'a':1}}", "/*/[a = 1 and not b = 2]", true);
  _jql_test1_2("{'p':{'a':1,'b':2}}", "/*/[a = 1 and not b = 2]", false);
  _jql_test1_2("{'a':{'x':1}}", "/**/[x = 1 and not y = 2]", true);
  _jql_test1_2("{'a':{'x':1,'y':2}}", "/**/[x = 1 and not y = 2]", false);
  _jql_test1_2("{'a':{'y':2},'b':{'x':1}}", "/**/[x = 1 and not y = 2]", true);
  // Nested objects visited between the conditions
  _jql_test1_2("{'a':1,'n':{'deep':{'x':1}}}", "/[a = 1 and not b = 2]", true);
  _jql_test1_2("{'a':1,'n':{'deep':{'x':1}},'b':2}", "/[a = 1 and not b = 2]", false);
  _jql_test1_2("{'a':1,'n':{'deep':{'x':1}}}", "/**/[a = 1 and not b = 2]", true);
  // Multiple pending negations
  _jql_test1_2("{'a':1,'b':2,'c':4}", "/[a = 1 and not b = 2 and not c = 3]", false);
  _jql_test1_2("{'a':1,'c':4}", "/[a = 1 and not b = 2 and not c = 3]", true);
  // OR with a negated condition
  _jql_test1_2("{'a':1,'b':2}", "/[a = 1 or not b = 2]", true);
  _jql_test1_2("{'a':0,'b':3}", "/[a = 1 or not b = 2]", true);
  _jql_test1_2("{'a':0,'b':2}", "/[a = 1 or not b = 2]", false);

  _jql_test1_2("{'foo':{'bar':22}}", "/foo/[bar = 22]", true);
  _jql_test1_2("{'foo':{'bar':22}}", "/foo/[bar eq 22]", true);
  _jql_test1_2("{'foo':{'bar':22}}", "/foo/[bar !eq 22]", false);
  _jql_test1_2("{'foo':{'bar':22}}", "/foo/[bar != 22]", false);
  _jql_test1_2("{'foo':{'bar':22}}", "/foo/[bar >= 22]", true);
  _jql_test1_2("{'foo':{'bar':22}}", "/*/[bar >= 22]", true);
  _jql_test1_2("{'foo':{'bar':22}}", "/foo/[bar > 21]", true);
  _jql_test1_2("{'foo':{'bar':22}}", "/foo/[bar > 22]", false);
  _jql_test1_2("{'foo':{'bar':22}}", "/foo/[bar < 23]", true);
  _jql_test1_2("{'foo':{'bar':22}}", "/foo/[bar <= 22]", true);
  _jql_test1_2("{'foo':{'bar':22}}", "/foo/[bar < 22]", false);
  _jql_test1_2("{'foo':{'bar':22}}", "/*/[bar < 22]", false);
  _jql_test1_2("{'foo':{'bar':22}}", "/*/[bar > 20 and bar <= 23]", true);
  _jql_test1_2("{'foo':{'bar':22}}", "/*/[bar > 22 and bar <= 23]", false);
  _jql_test1_2("{'foo':{'bar':22}}", "/*/[bar > 23 or bar < 23]", true);
  _jql_test1_2("{'foo':{'bar':22}}", "/*/[bar < 23 or bar > 23]", true);
  // Strings are compared lexicographically, whatever their length
  _jql_test1_2("{'name':'Bob'}", "/[name > Alice]", true);
  _jql_test1_2("{'name':'Alice'}", "/[name > Bob]", false);
  _jql_test1_2("{'name':'Alice'}", "/[name < Bob]", true);
  _jql_test1_2("{'name':'Bob'}", "/[name >= Alice]", true);
  _jql_test1_2("{'name':'Alice'}", "/[name <= Bob]", true);
  _jql_test1_2("{'name':'Al'}", "/[name < Alice]", true);
  _jql_test1_2("{'name':'Alice'}", "/[name > Al]", true);
  _jql_test1_2("{'name':'Bob'}", "/[name > Alice and name < Carl]", true);
  _jql_test1_2("{'foo':{'bar':22}}", "/foo/[[* = bar] = 22]", true);
  _jql_test1_2("{'foo':{'bar':22}}", "/foo/[[* = bar] != 23]", true);
  _jql_test1_2("{'foo':{'bar':22}}", "/[* = foo]/[[* = bar] != 23]", true);
  _jql_test1_2("{'foo':{'bar':22}}", "/[* != foo]/[[* = bar] != 23]", false);

  // regexp
  _jql_test1_2("{'foo':{'bar':22}}", "/[* re \"foo\"]", true);
  _jql_test1_2("{'foo':{'bar':22}}", "/[* re fo]", true);
  _jql_test1_2("{'foo':{'bar':22}}", "/[* re ^foo$]", true);
  _jql_test1_2("{'foo':{'bar':22}}", "/[* re ^fo$]", false);
  _jql_test1_2("{'foo':{'bar':22}}", "/[* not re ^fo$]", true);
  _jql_test1_2("{'foo':{'bar':22}}", "/foo/[bar re 22]", true);
  _jql_test1_2("{'foo':{'bar':22}}", "/foo/[bar re \"2+\"]", true);

  // in
  _jql_test1_2("{'foo':{'bar':22}}", "/foo/[bar in [21, \"22\"]]", true);
  _jql_test1_2("{'foo':{'bar':22}}", "/foo/[bar in [21, 23]]", false);
  _jql_test1_2("{'foo':{'bar':22}}", "/[* in [\"foo\"]]/[bar in [21, 22]]", true);
  _jql_test1_2("{'foo':{'bar':22}}", "/[* not in [\"foo\"]]/[bar in [21, 22]]", false);

  // Array element
  _jql_test1_2("{'tags':['bar', 'foo']}", "/tags/[** in [\"bar\", \"baz\"]]", true);
  _jql_test1_2("{'tags':['bar', 'foo']}", "/tags/[** in [\"zaz\", \"gaz\"]]", false);

  // /**
  _jql_test1_2("{'foo':{'bar':22}}", "/**", true);
  _jql_test1_2("{'foo':{'bar':22}}", "/**/bar", true);
  _jql_test1_2("{'foo':{'bar':22}}", "/**/baz", false);
  _jql_test1_2("{'foo':{'bar':22}}", "/**/**/bar", true);
  _jql_test1_2("{'foo':{'bar':22, 'baz':{'zaz':33}}}", "/foo/**/zaz", true);
  _jql_test1_2("{'foo':{'bar':22, 'baz':{'zaz':33}}}", "/foo/**/[zaz > 30]", true);
  _jql_test1_2("{'foo':{'bar':22, 'baz':{'zaz':33}}}", "/foo/**/[zaz < 30]", false);

  // arr/obj
  _jql_test1_2("{'foo':[1,2]}", "/[foo = [1,2]]", true);
  _jql_test1_2("{'foo':[1,2]}", "/[foo ni 2]", true);
  _jql_test1_2("{'foo':[1,2]}", "/[foo in [[1,2]]]", true);
  _jql_test1_2("{'foo':{'arr':[1,2,3,4]}}", "/foo/[arr = [1,2,3,4]]", true);
  _jql_test1_2("{'foo':{'arr':[1,2,3,4]}}", "/foo/**/[arr = [1,2,3,4]]", true);
  _jql_test1_2("{'foo':{'arr':[1,2,3,4]}}", "/foo/*/[arr = [1,2,3,4]]", false);
  _jql_test1_2("{'foo':{'arr':[1,2,3,4]}}", "/foo/[arr = [1,2,3]]", false);
  _jql_test1_2("{'foo':{'arr':[1,2,3,4]}}", "/foo/[arr = [1,12,3,4]]", false);
  _jql_test1_2("{'foo':{'obj':{'f':'d','e':'j'}}}", "/foo/[obj = {\"e\":\"j\",\"f\":\"d\"}]", true);
  _jql_test1_2("{'foo':{'obj':{'f':'d','e':'j'}}}", "/foo/[obj = {\"e\":\"j\",\"f\":\"dd\"}]", false);

  _jql_test1_2("{'f':22}", "/f", true);
  _jql_test1_2("{'a':'bar'}", "/f | asc /f", false);

  // PK
  _jql_test1_2("{'f':22}", "/=22", true);
  _jql_test1_2("{'f':22}", "@mycoll/=22", true);

  //
  const char *doc
    = "{"
      " 'foo':{"
      "   'bar': {'baz':{'zaz':33}},"
      "   'sas': {'gaz':{'zaz':44, 'zarr':[42]}},"
      "   'arr': [1,2,3,4]"
      " }"
      "}";
  _jql_test1_2(doc, "/foo/sas/gaz/zaz", true);
  _jql_test1_2(doc, "/foo/sas/gaz/[zaz = 44]", true);
  _jql_test1_2(doc, "/**/[zaz = 44]", true);
  _jql_test1_2(doc, "/foo/**/[zaz = 44]", true);
  _jql_test1_2(doc, "/foo/*/*/[zaz = 44]", true);
  _jql_test1_2(doc, "/foo/[arr ni 3]", true);
  _jql_test1_2(doc, "/**/[zarr ni 42]", true);
  _jql_test1_2(doc, "/**/[[* in [\"zarr\"]] in [[42]]]", true);
}

static void _jql_test1_3(bool has_apply_or_project, const char *jsondata, const char *q, const char *eq) {
  JBL jbl;
  struct jql *jql;
  JBL_NODE out = 0, eqn = 0;
  IWPOOL *pool = iwpool_create(512);

  char *json = iwu_replace_char(strdup(jsondata), '\'', '"');
  IW_TEST_ASSERT_PTR_NOT_NULL_FATAL(json);
  char *eqjson = iwu_replace_char(strdup(eq), '\'', '"');
  IW_TEST_ASSERT_PTR_NOT_NULL_FATAL(eqjson);
  char *qstr = iwu_replace_char(strdup(q), '\'', '"');
  IW_TEST_ASSERT_PTR_NOT_NULL_FATAL(qstr);

  iwrc rc = jql_create(&jql, "c1", qstr);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
  rc = jbl_from_json(&jbl, json);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
  bool m = false;
  rc = jql_matched(jql, jbl, &m);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
  IW_TEST_ASSERT_EQUAL_FATAL(m, true);

  bool hapl = jql_has_apply(jql) || jql_has_projection(jql);
  IW_TEST_ASSERT_EQUAL_FATAL(hapl, has_apply_or_project);
  if (!hapl) {
    goto finish;
  }

  IW_TEST_ASSERT_PTR_NOT_NULL_FATAL(pool);
  rc = jql_apply_and_project(jql, jbl, &out, 0, pool);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
  IW_TEST_ASSERT_PTR_NOT_NULL_FATAL(out);

  rc = jbn_from_json(eqjson, &eqn, pool);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);

  int cmp = jbn_compare_nodes(out, eqn, &rc);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
  IW_TEST_ASSERT_EQUAL_FATAL(cmp, 0);

finish:
  jql_destroy(&jql);
  jbl_destroy(&jbl);
  free(json);
  free(eqjson);
  free(qstr);
  iwpool_destroy(pool);
}

static void jql_test1_3(void) {
  _jql_test1_3(true, "{'foo':{'bar':22}}",
               "/foo/bar | apply [{'op':'add', 'path':'/baz', 'value':'qux'}]",
               "{'foo':{'bar':22},'baz':'qux'}");

  _jql_test1_3(true, "{'foo':{'bar':22}}",
               "/foo/bar | apply {'baz':'qux'}",
               "{'foo':{'bar':22},'baz':'qux'}");
}

// Test projections
static void jql_test_1_4(void) {
  _jql_test1_3(false, "{'foo':{'bar':22}}", "/** | all", "{'foo':{'bar':22}}");
  _jql_test1_3(false, "{'foo':{'bar':22}}", "/** | all+all + all", "{'foo':{'bar':22}}");
  _jql_test1_3(true, "{'foo':{'bar':22}}", "/** | all - all", "{}");
  _jql_test1_3(true, "{'foo':{'bar':22}}", "/** | all-all +all", "{}");
  _jql_test1_3(true, "{'foo':{'bar':22}}", "/** | /foo/bar", "{'foo':{'bar':22}}");
  _jql_test1_3(true, "{'foo':{'bar':22, 'baz':'gaz'}}", "/** | /foo/bar", "{'foo':{'bar':22}}");
  _jql_test1_3(true, "{'foo':{'bar':22, 'baz':'gaz'}}", "/** | /foo/{daz,bar}", "{'foo':{'bar':22}}");
  _jql_test1_3(true, "{'foo':{'bar':22, 'baz':{'gaz':444, 'zaz':555}}}", "/** | /foo/bar + /foo/baz/zaz",
               "{'foo':{'bar':22, 'baz':{'zaz':555}}}");
  _jql_test1_3(true, "{'foo':{'bar':22, 'baz':{'gaz':444, 'zaz':555}}}", "/** | /foo/bar + /foo/baz/zaz - /*/bar",
               "{'foo':{'baz':{'zaz':555}}}");
  _jql_test1_3(true, "{'foo':{'bar':22, 'baz':{'gaz':444, 'zaz':555}}}", "/** | all + /foo/bar + /foo/baz/zaz - /*/bar",
               "{'foo':{'baz':{'zaz':555}}}");
  _jql_test1_3(true, "{'foo':{'bar':22}}", "/** | /zzz", "{}");
  _jql_test1_3(true, "{'foo':{'bar':22}}", "/** | /fooo", "{}");
  _jql_test1_3(true, "{'foo':{'bar':22},'name':'test'}", "/** | all - /name", "{'foo':{'bar':22}}");
}

// Test placeholder projecttion
static void jql_test_1_5(void) {
  struct jql *q = 0;
  JBL jbl = 0;
  JBL_NODE n = 0, n2 = 0;
  IWXSTR *xstr = iwxstr_new();
  IWPOOL *pool = iwpool_create_empty();
  IW_TEST_ASSERT_PTR_NOT_NULL_FATAL(pool);
  iwrc rc = jql_create(&q, "c1", "/* | /:name+/:?");
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);

  rc = jql_set_i64(q, 0, 0, 1);
  IW_TEST_ASSERT_EQUAL(rc, JQL_ERROR_INVALID_PLACEHOLDER_VALUE_TYPE);

  rc = jql_set_str(q, "name", 0, "foo");
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);

  rc = jql_set_str(q, 0, 0, "baz");
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);

  rc = jbl_from_json(&jbl, "{\"foo\":1,\"bar\":2,\"baz\":3}");
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
  bool m = false;
  rc = jql_matched(q, jbl, &m);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
  IW_TEST_ASSERT_TRUE(m && jql_has_projection(q));

  rc = jql_apply_and_project(q, jbl, &n, 0, pool);
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);

  jbn_as_json(n, jbl_xstr_json_printer, xstr, 0);
  IW_TEST_ASSERT_STR_EQUAL(iwxstr_ptr(xstr), "{\"foo\":1,\"baz\":3}");

  jql_destroy(&q);
  jbl_destroy(&jbl);
  iwpool_destroy(pool);
  iwxstr_destroy(xstr);
}

// https://github.com/Softmotions/ejdb/issues/378
static void jql_test_1_6(void) {
  struct jql *q = 0;
  iwrc rc = jql_create(&q, "c1", "/* | apply {\"pr\":2.2E1,\"b\":1}");
  IW_TEST_ASSERT_EQUAL_FATAL(rc, 0);
  jql_destroy(&q);
}

// JSON escapes in query strings: `\r` is a carriage return, not a line feed.
// Documents spell the carriage return as `\u000d`.
static void jql_test_1_7(void) {
  _jql_test1_2("{'foo':'a\\u000d\\nb'}", "/[foo = \"a\\r\\nb\"]", true);
  _jql_test1_2("{'foo':'a\\n\\nb'}", "/[foo = \"a\\r\\nb\"]", false);
  _jql_test1_2("{'foo':'a\\u000d\\nb'}", "/[foo = \"a\\n\\nb\"]", false);
  _jql_test1_2("{'foo':'a\\tb\\n'}", "/[foo = \"a\\tb\\n\"]", true);
  _jql_test1_2("{'foo':'a\\u000d'}", "/[foo in [\"a\\r\"]]", true);

  _jql_test1_3(true, "{'foo':1}",
               "/foo | apply {'bar':'a\\r\\nb'}",
               "{'foo':1,'bar':'a\\u000d\\nb'}");
}

int main(int argc, char *argv[]) {
  static const struct iw_test_case cases[] = {
    IW_TEST_CASE(jql_test1_1),
    IW_TEST_CASE(jql_test1_2),
    IW_TEST_CASE(jql_test1_3),
    IW_TEST_CASE(jql_test_1_4),
    IW_TEST_CASE(jql_test_1_5),
    IW_TEST_CASE(jql_test_1_6),
    IW_TEST_CASE(jql_test_1_7),
  };
  return iw_test_run(argc, argv, IW_TEST_SUITE("jql_test1", cases, init_suite, clean_suite));
}

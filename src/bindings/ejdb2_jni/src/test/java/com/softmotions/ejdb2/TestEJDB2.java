package com.softmotions.ejdb2;

import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.StringWriter;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;
import java.util.Objects;
import java.util.UUID;

import com.softmotions.ejdb2.JSON.ObjectBuilder;
import com.softmotions.ejdb2.JSON.ValueType;

/**
 * @author Adamansky Anton (adamansky@softmotions.com)
 */
public class TestEJDB2 {

  private TestEJDB2() {
  }

  private static EJDB2Exception expectEjdbError(Runnable action) {
    try {
      action.run();
    } catch (EJDB2Exception e) {
      return e;
    }
    throw new AssertionError("Expected EJDB2Exception");
  }

  private static void expectJsonMissing(Runnable action) {
    try {
      action.run();
    } catch (JSONMissingException e) {
      return;
    }
    throw new AssertionError("Expected JSONMissingException");
  }

  private static void jsonBasicTest() throws Exception {
    JSON json = JSON.fromString("{\"foo\":\"bar\"}");
    assert json.type == ValueType.OBJECT;
    assert json.value != null;
    Map<String, Object> map = (Map<String, Object>) json.value;
    assert map.get("foo").equals("bar");

    ObjectBuilder b = JSON.object();
    b.put("foo", "bar").putArray("baz").add(1).add("one").toJSON();

    json = b.toJSON().at("/baz/1");
    assert json.isString();
    assert "one".equals(json.value);
  }

  private static void jsonApiTest() throws Exception {
    String src = "{\"foo\":\"bar\",\"arr\":[1,true,null,\"x\"],\"num\":42,\"neg\":-1.5}";
    JSON json = JSON.fromString(src);
    assert json.isObject();
    assert json.isContainer();
    assert !json.isUnknown();
    assert !json.isNullOrUnknown();
    assert !json.isNull();
    assert json.length() == 4;
    assert json.keys().size() == 4;
    assert json.keys().contains("foo");
    assert "bar".equals(json.gets("foo"));
    assert json.get("foo").isString();
    assert !json.get("foo").isNumber();
    assert !json.get("foo").isBoolean();
    assert !json.get("foo").isArray();
    assert "bar".equals(json.get("foo").asString());
    assert "bar".equals(json.get("foo").asStringOr("fallback"));
    assert "bar".equals(json.get("foo").asText());
    assert json.get("foo").asTextOr("fallback").equals("bar");
    assert json.get("foo").keys().isEmpty();
    assert json.get("foo").length() == 0;

    JSON arr = json.get("arr");
    assert arr.isArray();
    assert arr.isContainer();
    assert arr.length() == 4;
    assert arr.get(0).isNumber();
    assert arr.get(1).isBoolean();
    assert arr.get(1).asBoolean();
    assert arr.get(2).isNull();
    assert arr.get(2).isNullOrUnknown();
    assert arr.get(2).asString() == null;
    assert "x".equals(arr.get(3).asString());
    assert "x".equals(arr.gets(3));
    assert "x".equals(arr.get("3").asString());
    assert "x".equals(arr.gets("3"));
    assert arr.get("not-an-index").isUnknown();
    assert arr.get(-1).isUnknown();
    assert arr.get(99).isUnknown();

    JSON num = json.get("num");
    assert num.isNumber();
    assert num.asNumber().intValue() == 42;
    assert num.asInteger() == 42;
    assert num.asIntegerOr(7) == 42;
    assert num.asNumberOr(7).intValue() == 42;
    assert num.asText().equals("42");
    assert json.get("neg").asNumber().doubleValue() == -1.5;

    JSON missing = json.get("missing");
    assert missing.isUnknown();
    assert missing.isNullOrUnknown();
    assert missing.asString() == null;
    assert "fb".equals(missing.asStringOr("fb"));
    assert "fb".equals(missing.asTextOr("fb"));
    assert missing.asBoolean() == null;
    assert missing.asBooleanOr(true);
    assert missing.asNumber() == null;
    assert missing.asNumberOr(3).intValue() == 3;
    assert missing.asInteger() == null;
    assert missing.asIntegerOr(3) == 3;
    assert missing.asMapOr(null) == null;
    assert missing.asMapOrEmpty().isEmpty();
    assert missing.asListOr(null) == null;
    assert missing.asListOrEmpty().isEmpty();
    assert missing.asKnownJsonOr(json) == json;
    assert missing.asKnownJson() == null;
    assert json.asKnownJson() == json;
    assert json.asMapOrEmpty().containsKey("foo");
    assert json.asListOrEmpty().isEmpty();
    assert arr.asListOrEmpty().size() == 4;
    assert json.asStringArray().length == 0;
    assert arr.asStringArray().length == 4;
    assert "x".equals(arr.asStringArray()[3]);
    assert num.asMapOr(null) == null;
    assert num.asListOr(null) == null;
    assert "bar".equals(json.get("foo").cast());
    assert "bar".equals(json.get("foo").orDefault("fb"));
    assert "fb".equals(missing.orDefault("fb"));
    assert arr.get(2).orDefault("fb") == null;
    assert "fb".equals(arr.get(2).orDefaultNotNull("fb"));
    assert "bar".equals(json.get("foo").orDefaultNotNull("fb"));
    assert json.get("foo").asBooleanOr(true);

    assert json.at("") == json;
    assert json.at("/") == json;
    assert "bar".equals(json.at("/foo").asString());
    assert "x".equals(json.at("/arr/3").asString());
    assert json.at("/missing").isUnknown();
    assert "bar".equals(json.atOrThrow("/foo").asString());
    JSON escaped = JSON.fromString("{\"a/b\":1,\"c~d\":2}");
    assert escaped.at("/a~1b").asInteger() == 1;
    assert escaped.at("/c~0d").asInteger() == 2;
    assert "bar".equals(json.at("#/foo").asString());
    assert json.at("#") == json;
    assert "привет".equals(JSON.fromString("{\"w\":\"привет\"}").gets("w"));
    assert "bar".equals(json.getOrThrow("foo").asString());
    assert "x".equals(arr.getOrThrow(3).asString());
    expectJsonMissing(() -> json.getOrThrow("nope"));
    expectJsonMissing(() -> arr.getOrThrow(99));
    expectJsonMissing(() -> json.atOrThrow("/nope"));

    byte[] bytes = src.getBytes(StandardCharsets.UTF_8);
    assert JSON.fromBytes(bytes).equals(json);
    assert JSON.fromBytes(bytes, 0, bytes.length).equals(json);
    byte[] padded = ("  " + src).getBytes(StandardCharsets.UTF_8);
    assert JSON.fromBytes(padded, 2, bytes.length).equals(json);

    Map<String, Object> map = new LinkedHashMap<>();
    map.put("k", "v");
    assert "v".equals(JSON.fromMap(map).gets("k"));
    List<Object> list = new ArrayList<>();
    list.add("a");
    list.add(1);
    JSON listJson = JSON.fromList(list);
    assert listJson.isArray();
    assert listJson.length() == 2;
    assert "a".equals(listJson.get(0).asString());
    assert listJson.get(1).asInteger() == 1;
    assert JSON.fromObject(json) == json;
    assert JSON.fromObject("str").asString().equals("str");
    assert JSON.fromObject(Boolean.TRUE).asBoolean();

    JSON clone = (JSON) json.clone();
    assert clone != json;
    assert clone.equals(json);
    JSON primitiveClone = (JSON) json.get("foo").clone();
    assert primitiveClone.isString();
    assert "bar".equals(primitiveClone.asString());

    StringWriter sw = new StringWriter();
    json.write(sw);
    assert JSON.fromString(sw.toString()).equals(json);
    assert JSON.fromString(json.toString()).equals(json);

    assert JSON.fromString("{\"a\":1,\"b\":2}").equals(JSON.fromString("{\"b\":2,\"a\":1}"));
    assert JSON.fromString("{\"a\":1,\"b\":2}").hashCode()
        == JSON.fromString("{\"b\":2,\"a\":1}").hashCode();
    assert !JSON.fromString("[1]").equals(JSON.fromString("[1,2]"));
    assert !JSON.fromString("[1,2]").equals(JSON.fromString("[1,3]"));
    assert !json.equals(null);
    assert !json.equals("x");

    assert JSON.fromString("1").compareTo(JSON.fromString("2")) < 0;
    assert JSON.fromString("2").compareTo(JSON.fromString("1")) > 0;
    assert JSON.fromString("\"a\"").compareTo(JSON.fromString("\"b\"")) < 0;
    assert JSON.fromString("true").compareTo(JSON.fromString("false")) > 0;
    assert JSON.fromString("[1,2]").compareTo(JSON.fromString("[1,3]")) < 0;
    assert JSON.fromString("[1]").compareTo(JSON.fromString("[1,2]")) < 0;
    assert JSON.fromString("{\"a\":1}").compareTo(JSON.fromString("{\"a\":2}")) < 0;
    assert JSON.fromString("null").compareTo(JSON.fromString("null")) == 0;
    assert JSON.fromString("null").compareTo(null) == 1;

    assert ValueType.getTypeOf(null) == ValueType.NULL;
    assert ValueType.getTypeOf("s") == ValueType.STRING;
    assert ValueType.getTypeOf(Boolean.TRUE) == ValueType.BOOLEAN;
    assert ValueType.getTypeOf(Integer.valueOf(1)) == ValueType.NUMBER;
    assert ValueType.getTypeOf(map) == ValueType.OBJECT;
    assert ValueType.getTypeOf(list) == ValueType.ARRAY;
    assert ValueType.getTypeOf(new Object()) == ValueType.UNKNOWN;

    JSONMissingException missingEx = new JSONMissingException("key");
    assert missingEx.getMessage().contains("key");
    JSONMissingException missingIdxEx = new JSONMissingException(3);
    assert missingIdxEx.getMessage().contains("3");
    assert new JSONException().getMessage() == null;
    assert "msg".equals(new JSONException("msg").getMessage());
    assert new JSONException("msg", new RuntimeException("r")).getCause() != null;
    assert new JSONException(new RuntimeException("r")).getCause() != null;

    ObjectBuilder ob = JSON.object("k1", "v1", "k2", 2);
    assert "v1".equals(ob.value.get("k1"));
    ob.put("str", "v");
    ob.put("num", 1);
    ob.put("bool", true);
    ob.put("uuid", UUID.fromString("00000000-0000-0000-0000-000000000001"));
    ob.put("uuidNull", (UUID) null);
    ob.put("raw", (Object) new StringBuilder("sb"));
    ob.put("json", JSON.fromString("{\"j\":1}"));
    ob.put("jsonNull", (JSON) null);
    ob.putNull("nil");
    ob.putObject("nested").put("child", "c");
    ob.putObject("nested2", JSON.fromString("{\"child\":2}"));
    ob.putObject("nestedNull", (JSON) null);
    ob.putArray("arr1").add("a").add(2);
    ob.putArray("arr2", b -> b.add("b").add(3));
    ob.putArray("arr3", JSON.fromString("[4,5]"));
    ob.putArray("arrNull", (JSON) null);
    ob.put("del", "x");
    ob.put("moveMe", "m");
    ob.move("moveMe", "moved");
    ob.delete("del");
    JSON.ObjectBuilder ob2 = ob.putObject("nested3");
    ob2.toJSON();
    JSON objJson = ob.toJSON();
    assert objJson.isObject();
    assert "v".equals(objJson.gets("str"));
    assert objJson.get("num").asInteger() == 1;
    assert objJson.get("bool").asBoolean();
    assert "00000000-0000-0000-0000-000000000001".equals(objJson.gets("uuid"));
    assert objJson.get("uuidNull").isNull();
    assert objJson.toString().contains("\"raw\":\"sb\"");
    assert objJson.get("json").get("j").asInteger() == 1;
    assert objJson.get("jsonNull").isNull();
    assert objJson.get("nil").isNull();
    assert "c".equals(objJson.at("/nested/child").asString());
    assert objJson.at("/nested2/child").asInteger() == 2;
    assert objJson.get("nestedNull").isNull();
    assert objJson.at("/arr1/1").asInteger() == 2;
    assert objJson.at("/arr2/0").asString().equals("b");
    assert objJson.at("/arr2/1").asInteger() == 3;
    assert objJson.at("/arr3/1").asInteger() == 5;
    assert objJson.get("arrNull").isNull();
    assert "m".equals(objJson.gets("moved"));
    assert objJson.get("moveMe").isUnknown();
    assert objJson.get("del").isUnknown();
    Iterable<String> okeys = ob.keys();
    boolean foundKey = false;
    for (String k : okeys) {
      if ("str".equals(k)) {
        foundKey = true;
      }
    }
    assert foundKey;
    assert ob.toString().contains("\"num\":1");

    JSON.ArrayBuilder ab = JSON.array();
    assert ab.addAll(new String[] { "a", "b" }) == ab;
    assert ab.addAll(new Number[] { 1, 2 }) == ab;
    assert ab.addAll(new Boolean[] { true, false }) == ab;
    assert ab.addArray() != null;
    ab.add("s").add(3).add(false).addNull();
    ab.add(JSON.fromString("\"j\""));
    ab.add((JSON) null);
    ab.addObject().put("x", 1);
    ab.addObject(JSON.fromString("{\"y\":2}"));
    ab.addObject(JSON.fromString("null"));
    ab.addArray().add("z");
    ab.addArray(JSON.fromString("[9]"));
    ab.addArray(JSON.fromString("null"));
    JSON arrJson = ab.toJSON();
    assert arrJson.isArray();
    assert ab.length() == arrJson.length();
    assert "a".equals(ab.get(0));
    assert ab.get(9999) == null;
    assert JSON.fromString(ab.toString()).isArray();
    int beforeDelete = ab.length();
    assert ab.delete(0) == ab;
    assert ab.length() == beforeDelete - 1;

    JSON arrayToModify = JSON.fromString("[1,2]");
    JSON.Builder mb = arrayToModify.modify();
    assert mb.length() == 2;
    assert mb.get(0).equals(1);
    mb.add("s").add(3).add(true).addNull();
    mb.addObject().put("k", 1);
    mb.addObject(JSON.fromString("{\"k\":2}"));
    mb.addArray().add(7);
    mb.addArray(JSON.fromString("[8]"));
    assert mb.toJSON() == arrayToModify;
    assert mb.toString().contains("1");
    int mbLen = mb.length();
    assert mb.delete(0) != null;
    assert mb.length() == mbLen - 1;
    try {
      JSON.fromString("1").modify();
      throw new AssertionError("Expected JSONException");
    } catch (JSONException e) {
      assert e.getMessage() != null;
    }

    JSON objectToModify = JSON.fromString("{\"a\":1}");
    JSON.Builder omb = objectToModify.modify();
    omb.putObject("o1").put("x", 1);
    omb.putObject("o2", JSON.fromString("{\"x\":2}"));
    omb.putArray("a1").add(1);
    omb.putArray("a2", JSON.fromString("[2]"));
    omb.put("s", "v");
    omb.put("j", JSON.fromString("{\"v\":3}"));
    omb.put("n", 4);
    omb.put("b", true);
    omb.putNull("nullv");
    omb.put("tmp", "x");
    omb.move("tmp", "moved");
    omb.delete("s");
    assert omb.keys().iterator().hasNext();
    assert omb.toJSON() == objectToModify;
    assert omb.toString().contains("\"n\":4");
    assert objectToModify.at("/o1/x").asInteger() == 1;
    assert objectToModify.at("/o2/x").asInteger() == 2;
    assert objectToModify.at("/a1/0").asInteger() == 1;
    assert objectToModify.at("/a2/0").asInteger() == 2;
    assert objectToModify.get("j").isObject();
    assert objectToModify.get("j").get("v").asInteger() == 3;
    assert objectToModify.get("n").asInteger() == 4;
    assert objectToModify.get("b").asBoolean();
    assert objectToModify.get("nullv").isNull();
    assert "x".equals(objectToModify.gets("moved"));
    assert objectToModify.get("s").isUnknown();
  }

  private static void builderOptionsTest() throws Exception {
    String path = "api-opts.db";
    EJDB2Builder b = new EJDB2Builder(path)
        .noWAL(true).withWAL()
        .sortBufferSize(1024)
        .documentBufferSize(2048)
        .truncate()
        .readonly()
        .fileLockFailFast(false)
        .randomSeed(42L)
        .walCRCOnCheckpoint(true)
        .walSavepointTimeoutSec(1)
        .walCheckpointTimeoutSec(2)
        .walBufferSize(4096)
        .walCheckpointBufferSize(8192)
        .httpEnabled(true)
        .httpPort(12345)
        .httpBind("127.0.0.1")
        .httpAccessToken("secret")
        .httpReadAnon(true)
        .httpMaxBodySize(65536);
    assert !b.isNoWal();
    assert b.getSortBufferSize() == 1024;
    assert b.getDocumentBufferSize() == 2048;
    IWKVOptions kw = b.getIWKVOptions();
    assert path.equals(kw.getPath());
    assert kw.isTruncate();
    assert kw.isReadOnly();
    assert !kw.getFileLockFailFast();
    assert kw.getRandomSeed() == 42L;
    IWKVOptions.WALOptions wal = kw.getWALOptions();
    assert wal.getCheckCRCOnCheckpoint();
    assert wal.getSavePointTimeoutSec() == 1;
    assert wal.getCheckPointTimeoutSec() == 2;
    assert wal.getBufferSize() == 4096;
    assert wal.getCheckpointBufferSize() == 8192;
    EJDB2Builder.EJDB2HttpOptions http = b.getHttpOptions();
    assert http.isEnabled();
    assert http.getPort() == 12345;
    assert "127.0.0.1".equals(http.getBind());
    assert "secret".equals(http.getAccessToken());
    assert http.getReadAnon();
    assert http.getMaxBodySize() == 65536;
    assert b.toString().contains("EJDB2Builder");
    assert kw.toString().contains("IWKVOptions");
    assert wal.toString().contains("WALOptions");
    assert http.toString().contains("EJDB2HttpOptions");

    EJDB2Builder ob = new EJDB2Builder("api-options-open.db")
        .truncate().withWAL()
        .sortBufferSize(4096)
        .documentBufferSize(4096)
        .fileLockFailFast(true)
        .randomSeed(7L)
        .walCRCOnCheckpoint(true)
        .walSavepointTimeoutSec(1)
        .walCheckpointTimeoutSec(1)
        .walBufferSize(65536)
        .walCheckpointBufferSize(65536)
        .httpEnabled(false)
        .httpPort(12345)
        .httpBind("127.0.0.1")
        .httpAccessToken("secret")
        .httpReadAnon(false)
        .httpMaxBodySize(1024);
    try (EJDB2 db = ob.open()) {
      assert db.getOptions() == ob;
      long id = db.put("opts", "{\"ok\":true}");
      assert id == 1;
      assert "{\"ok\":true}".equals(db.getAsString("opts", id));
    }

    try (EJDB2 db = new EJDB2Builder("api-nowal.db").noWAL(true).truncate()
        .fileLockFailFast(false).open()) {
      assert db.getOptions().isNoWal();
      db.put("nw", "{\"a\":1}");
      assert db.getAsString("nw", 1).equals("{\"a\":1}");
    }

    try (EJDB2 db = new EJDB2Builder("api-ro.db").truncate().withWAL().open()) {
      db.put("ro", "{\"v\":1}");
    }
    EJDB2Builder rob = new EJDB2Builder("api-ro.db").readonly().fileLockFailFast(true);
    assert rob.getIWKVOptions().isReadOnly();
    try (EJDB2 db = rob.open()) {
      assert "{\"v\":1}".equals(db.getAsString("ro", 1));
      assert db.infoAsJSON().isObject();
    }
  }

  private static void documentsApiTest() throws Exception {
    try (EJDB2 db = new EJDB2Builder("api-docs.db").truncate().withWAL().open()) {
      String json = "{\"foo\":\"bar\",\"n\":1}";
      JSON jjson = JSON.fromString(json);
      long id1 = db.put("docs", json);
      long id2 = db.put("docs", jjson);
      long id3 = db.put("docs", "{\"foo\":\"explicit\"}", 100);
      long id4 = db.put("docs", JSON.fromString("{\"foo\":\"explicitjson\",\"j\":true}"), 101);
      assert id1 == 1 && id2 == 2 && id3 == 100 && id4 == 101;

      ByteArrayOutputStream bos = new ByteArrayOutputStream();
      db.get("docs", id1, bos);
      assert json.equals(bos.toString());
      assert json.equals(db.getAsString("docs", id1));

      EJDB2Document doc = db.getAsDocument("docs", id1);
      assert doc.id == id1;
      assert doc.json.equals(jjson);
      assert "bar".equals(doc.json.gets("foo"));
      assert doc.toString().contains(json);
      assert doc.equals(db.getAsDocument("docs", id1));
      assert !doc.equals(doc.json);
      assert doc.hashCode() == db.getAsDocument("docs", id1).hashCode();

      JSON got = db.getAsJSON("docs", id2);
      assert got.equals(jjson);

      bos.reset();
      db.getPrettified("docs", id1, bos);
      String pretty = bos.toString();
      assert pretty.contains("\n");
      assert JSON.fromString(pretty).equals(jjson);

      String patch = "[{\"op\":\"add\",\"path\":\"/baz\",\"value\":\"qux\"}]";
      db.patch("docs", patch, id1);
      assert "qux".equals(db.getAsJSON("docs", id1).gets("baz"));

      JSON jpatch = JSON.fromString("[{\"op\":\"replace\",\"path\":\"/foo\",\"value\":\"patched\"}]");
      db.patch("docs", jpatch, id1);
      assert "patched".equals(db.getAsJSON("docs", id1).gets("foo"));

      db.patchOrPut("docs", "{\"foo\":\"merge\"}", 200);
      assert "{\"foo\":\"merge\"}".equals(db.getAsString("docs", 200));
      db.patchOrPut("docs", JSON.fromString("{\"extra\":2}"), 200);
      JSON merged = db.getAsJSON("docs", 200);
      assert "merge".equals(merged.gets("foo"));
      assert merged.get("extra").asInteger() == 2;

      bos.reset();
      db.info(bos);
      assert bos.toString().contains("\"name\":\"docs\"");
      assert db.infoAsString().contains("\"name\":\"docs\"");
      assert db.infoAsJSON().isObject();

      assert db.removeCollection("docs") == db;
      assert db.infoAsString().contains("\"collections\":[]");

      long did = db.put("delcoll", "{\"x\":1}");
      db.del("delcoll", did);
      EJDB2Exception delEx = expectEjdbError(() -> db.del("delcoll", did));
      assert delEx.getCode() != 0;
      assert delEx.getErrno() >= 0;

      long rid = db.put("rc1", "{\"r\":1}");
      db.renameCollection("rc1", "rc2");
      assert "{\"r\":1}".equals(db.getAsString("rc2", rid));
    }
  }

  private static void indexesApiTest() throws Exception {
    try (EJDB2 db = new EJDB2Builder("api-idx.db").truncate().withWAL().open()) {
      db.put("idx", "{\"age\":30,\"score\":1.5,\"name\":\"a\"}");
      db.put("idx", "{\"age\":40,\"score\":2.5,\"name\":\"b\"}");
      assert db.ensureStringIndex("idx", "/name", false) == db;
      assert db.ensureIntIndex("idx", "/age", true) == db;
      assert db.ensureFloatIndex("idx", "/score", true) == db;
      String info = db.infoAsString();
      assert info.contains("\"ptr\":\"/name\"");
      assert info.contains("\"mode\":4");
      assert info.contains("\"ptr\":\"/age\"");
      assert info.contains("\"mode\":9");
      assert info.contains("\"ptr\":\"/score\"");
      assert info.contains("\"mode\":17");
      assert db.removeStringIndex("idx", "/name", false) == db;
      assert db.removeIntIndex("idx", "/age", true) == db;
      assert db.removeFloatIndex("idx", "/score", true) == db;
      assert db.infoAsString().contains("\"indexes\":[]");
    }
  }

  private static void queryApiTest() throws Exception {
    try (EJDB2 db = new EJDB2Builder("api-query.db").truncate().withWAL().open()) {
      db.put("q", "{\"name\":\"Alice\",\"age\":30,\"active\":true,\"score\":1.5,\"tag\":null}");
      db.put("q", "{\"name\":\"Bob\",\"age\":20,\"active\":false,\"score\":2.5,\"tag\":\"x\"}");
      db.put("q", "{\"name\":\"Carol\",\"age\":40,\"active\":true,\"score\":3.5,\"tag\":\"y\"}");

      try (JQL q = db.createQuery("@q/*")) {
        assert q.getDb() == db;
        assert "@q/*".equals(q.getQuery());
        assert "q".equals(q.getCollection());
        assert q.setCollection("q") == q;
        assert q.toString().contains("@q/*");
        q.withNoExplain();
        assert q.getExplainLog() == null;
        q.withExplain();
        List<EJDB2Document> all = q.list();
        assert all.size() == 3;
        assert q.getExplainLog() != null && !q.getExplainLog().isEmpty();
        q.withNoExplain();
        assert q.getExplainLog() == null;
      }

      final List<EJDB2Document> callbackDocs = new ArrayList<>();
      db.createQuery("@q/*").execute(doc -> {
        callbackDocs.add(doc);
        return 1;
      });
      assert callbackDocs.size() == 3;
      final int[] stopped = { 0 };
      db.createQuery("@q/*").execute(doc -> {
        stopped[0]++;
        return 0;
      });
      assert stopped[0] == 1;
      db.createQuery("@q/*").execute();
      db.createQuery("@q/*").executeRaw(null);
      final int[] rawCount = { 0 };
      db.createQuery("@q/*").executeRaw((id, s) -> {
        rawCount[0]++;
        return 1;
      });
      assert rawCount[0] == 3;

      assert db.createQuery("@q/[name = Bob]").firstValue().contains("Bob");
      assert db.createQuery("@q/[name = Bob]").first().id == 2;
      assert db.createQuery("@q/[name = Bob]").firstId() == 2;
      assert db.createQuery("@q/[name = Nobody]").first() == null;
      assert db.createQuery("@q/[name = Nobody]").firstValue() == null;
      assert db.createQuery("@q/[name = Nobody]").firstId() == null;

      try (JQL ql = db.createQuery("@q/*")) {
        assert ql.getSkip() == 0;
        assert ql.getLimit() == 0;
        ql.setSkip(1).setLimit(1);
        assert ql.getSkip() == 1;
        assert ql.getLimit() == 1;
        assert ql.list().size() == 1;
      }

      try (JQL qs = db.createQuery("@q/[name = :name]").setString("name", "Alice")) {
        assert qs.firstId() == 1;
      }
      try (JQL qs = db.createQuery("@q/[name = :?]").setString(0, "Bob")) {
        assert qs.firstId() == 2;
      }
      try (JQL ql = db.createQuery("@q/[age > :age]").setLong("age", 25)) {
        assert ql.executeScalarInt() == 2;
      }
      try (JQL ql = db.createQuery("@q/[age = :?]").setLong(0, 20)) {
        assert db.getAsJSON("q", ql.firstId()).gets("name").equals("Bob");
      }
      try (JQL qd = db.createQuery("@q/[score > :score]").setDouble("score", 2.0)) {
        assert qd.list().size() == 2;
      }
      try (JQL qd = db.createQuery("@q/[score = :?]").setDouble(0, 1.5)) {
        assert qd.firstId() == 1;
      }
      try (JQL qb = db.createQuery("@q/[active = :active]").setBoolean("active", true)) {
        assert qb.list().size() == 2;
      }
      try (JQL qb = db.createQuery("@q/[active = :?]").setBoolean(0, false)) {
        assert qb.firstId() == 2;
      }
      try (JQL qn = db.createQuery("@q/[tag = :tag]").setNull("tag")) {
        assert qn.firstId() == 1;
      }
      try (JQL qn = db.createQuery("@q/[tag = :?]").setNull(0)) {
        assert qn.firstId() == 1;
      }
      try (JQL qr = db.createQuery("@q/[name re :pat]").setRegexp("pat", "A.*")) {
        assert qr.firstId() == 1;
      }
      try (JQL qr = db.createQuery("@q/[name re :?]").setRegexp(0, "C.*")) {
        assert qr.firstId() == 3;
      }

      db.put("q2", "{\"name\":\"Other\"}");
      try (JQL qc = db.createQuery("/[name = :?]", "q")) {
        qc.setString(0, "Bob");
        assert qc.firstId() == 2;
        assert qc.setCollection("q2") == qc;
        assert "q2".equals(qc.getCollection());
        qc.setString(0, "Other");
        assert qc.firstValue().contains("Other");
      }

      db.put("qapply", "{\"name\":\"T1\"}");
      db.put("qapply", "{\"name\":\"T2\"}");
      db.put("qapply", "{\"name\":\"T3\"}");
      db.put("qapply", "{\"name\":\"T4\"}");
      try (JQL qj = db.createQuery("@qapply/[name = :?] | apply :?")
          .setString(0, "T1").setJSON(1, "{\"a\":1}")) {
        qj.execute();
      }
      assert db.getAsJSON("qapply", 1).get("a").asInteger() == 1;
      try (JQL qj = db.createQuery("@qapply/[name = :name] | apply :patch")
          .setString("name", "T2").setJSON("patch", "{\"b\":2}")) {
        qj.execute();
      }
      assert db.getAsJSON("qapply", 2).get("b").asInteger() == 2;
      try (JQL qj = db.createQuery("@qapply/[name = :?] | apply :?")
          .setString(0, "T3").setJSON(1, JSON.fromString("{\"c\":3}"))) {
        qj.execute();
      }
      assert db.getAsJSON("qapply", 3).get("c").asInteger() == 3;
      try (JQL qj = db.createQuery("@qapply/[name = :name] | apply :patch")
          .setString("name", "T4").setJSON("patch", JSON.fromString("{\"d\":4}"))) {
        qj.execute();
      }
      assert db.getAsJSON("qapply", 4).get("d").asInteger() == 4;

      try (JQL qr = db.createQuery("@q/[name = :?]")) {
        qr.setString(0, "Alice");
        assert qr.firstId() == 1;
        qr.reset();
        qr.setString(0, "Bob");
        assert qr.firstId() == 2;
      }

      JQL closedQ = db.createQuery("@q/*");
      closedQ.close();
      closedQ.close();
      EJDB2Exception closedEx = expectEjdbError(() -> closedQ.first());
      assert closedEx.getCode() != 0;
    }
  }

  private static void closedDbApiTest() throws Exception {
    EJDB2 db = new EJDB2Builder("api-closed.db").truncate().withWAL().open();
    db.put("c", "{\"x\":1}");
    JQL q = db.createQuery("@c/*");
    db.close();
    db.close();

    EJDB2Exception ex = expectEjdbError(() -> db.get("c", 1, new ByteArrayOutputStream()));
    assert ex.getCode() != 0;
    assert ex.getErrno() >= 0;
    ex = expectEjdbError(() -> db.info(new ByteArrayOutputStream()));
    assert ex.getCode() != 0;
    ex = expectEjdbError(() -> db.getAsString("c", 1));
    assert ex.getCode() != 0;
    ex = expectEjdbError(() -> db.infoAsJSON());
    assert ex.getCode() != 0;
    ex = expectEjdbError(() -> db.put("c", "{\"y\":2}"));
    assert ex.getCode() != 0;
    ex = expectEjdbError(() -> q.execute());
    assert ex.getCode() != 0;
    q.close();
  }

  private static void dbTest() throws Exception {
    try (EJDB2 db = new EJDB2Builder("test.db").truncate().withWAL().open()) {
      EJDB2Exception exception = null;
      String json = "{'foo':'bar'}".replace('\'', '"');
      String patch = "[{'op':'add', 'path':'/baz', 'value':'qux'}]".replace('\'', '"');

      long id = db.put("c1", json);
      assert (id == 1L);

      ByteArrayOutputStream bos = new ByteArrayOutputStream();
      db.get("c1", 1L, bos);
      assert (bos.toString().equals(json));

      db.patch("c1", patch, id);
      bos.reset();
      db.get("c1", 1L, bos);
      assert (bos.toString().equals("{'foo':'bar','baz':'qux'}".replace('\'', '"')));
      bos.reset();

      db.del("c1", id);

      exception = null;
      try {
        db.get("c1", id, bos);
      } catch (EJDB2Exception e) {
        exception = e;
      }
      assert (exception != null);
      assert (exception.getMessage().contains("IWKV_ERROR_NOTFOUND"));

      // JQL resources can be closed explicitly or garbage collected
      JQL q = db.createQuery("@mycoll/*");
      assert (q.getDb() != null);
      assert (Objects.equals(q.getCollection(), "mycoll"));

      id = db.put("mycoll", "{'foo':'bar'}".replace('\'', '"'));
      assert (id == 1);

      exception = null;
      try {
        db.put("mycoll", "{\"");
      } catch (EJDB2Exception e) {
        exception = e;
      }
      assert (exception != null && exception.getMessage() != null);
      assert (exception.getCode() == 76005);
      assert (exception.getMessage().contains("JBL_ERROR_PARSE_UNQUOTED_STRING"));

      db.put("mycoll", "{'foo':'baz'}".replace('\'', '"'));

      Map<Long, String> results = new LinkedHashMap<>();
      q.executeRaw((docId, doc) -> {
        assert (docId > 0 && doc != null);
        results.put(docId, doc);
        return 1;
      });
      assert (results.size() == 2);
      assert (Objects.equals(results.get(1L), "{\"foo\":\"bar\"}"));
      assert (Objects.equals(results.get(2L), "{\"foo\":\"baz\"}"));
      results.clear();

      try (JQL q2 = db.createQuery("/[foo=:?]", "mycoll").setString(0, "zaz")) {
        q2.executeRaw((docId, doc) -> {
          results.put(docId, doc);
          return 1;
        });
      }
      assert (results.isEmpty());

      try (JQL q2 = db.createQuery("/[foo=:val]", "mycoll").setString("val", "bar")) {
        q2.executeRaw((docId, doc) -> {
          results.put(docId, doc);
          return 1;
        });
      }
      assert (results.size() == 1);
      assert (Objects.equals(results.get(1L), "{\"foo\":\"bar\"}"));

      exception = null;
      try {
        db.createQuery("@mycoll/[");
      } catch (EJDB2Exception e) {
        exception = e;
      }
      assert (exception != null && exception.getMessage() != null);
      assert (exception.getCode() == 87001);
      assert (exception.getMessage().contains("@mycoll/[ <---"));

      long count = db.createQuery("@mycoll/* | count").executeScalarInt();
      assert (count == 2);

      q.withExplain().execute();
      assert (q.getExplainLog().contains("[INDEX] NO [COLLECTOR] PLAIN"));

      json = db.infoAsString();
      assert (json != null);
      assert (json.contains("{\"name\":\"mycoll\",\"dbid\":4,\"rnum\":2,\"indexes\":[]}"));

      // Indexes
      db.ensureStringIndex("mycoll", "/foo", true);
      json = db.infoAsString();
      assert (json.contains("\"indexes\":[{\"ptr\":\"/foo\",\"mode\":5,\"idbf\":0,\"dbid\":5,\"rnum\":2}]"));

      db.patch("mycoll", patch, 2);

      json = db.createQuery("@mycoll/[foo=:?] and /[baz=:?]").setString(0, "baz").setString(1, "qux").firstValue();
      assert ("{\"foo\":\"baz\",\"baz\":\"qux\"}".equals(json));

      json = db.createQuery("@mycoll/[foo re :?]").setRegexp(0, ".*").firstValue();
      assert ("{\"foo\":\"baz\",\"baz\":\"qux\"}".equals(json));

      db.removeStringIndex("mycoll", "/foo", true);
      json = db.infoAsString();
      assert (json.contains("{\"name\":\"mycoll\",\"dbid\":4,\"rnum\":2,\"indexes\":[]}"));

      db.removeCollection("mycoll");
      db.removeCollection("c1");
      json = db.infoAsString();
      assert (json.contains("\"collections\":[]"));

      // Test rename collection
      bos.reset();
      db.put("cc1", "{\"foo\": 1}");
      db.renameCollection("cc1", "cc2");
      db.get("cc2", 1, bos);
      assert (bos.toString().equals("{\"foo\":1}"));

      // Check limit
      q = db.createQuery("@mycoll/* | limit 2 skip 3");
      assert (q.getLimit() == 2);
      assert (q.getSkip() == 3);

      // Test #333
      db.put("test333", "{\"foo\":1.1}");

      long ts0 = System.currentTimeMillis();
      long ts = db.onlineBackup("test-bkp.db");
      assert (ts > ts0);
      assert (new File("test-bkp.db").exists());
    }

    try (EJDB2 db = new EJDB2Builder("test-bkp.db").withWAL().open()) {
      String val = db.getAsString("cc2", 1);
      assert (val.equals("{\"foo\":1}"));
    }
  }

  public static void main(String[] args) throws Exception {
    jsonBasicTest();
    jsonApiTest();
    builderOptionsTest();
    documentsApiTest();
    indexesApiTest();
    queryApiTest();
    closedDbApiTest();
    dbTest();
  }
}

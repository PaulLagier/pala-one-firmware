#include <fstream>
#include <iterator>
#include "test_framework.h"
#include "src/state.h"
#include "src/storage/book_metadata.h"
#include "src/storage/library.h"
#include "src/web/repack.h"
#include "src/web/upload.h"
#include "src/pure/paths.h"
#include "src/hal/packed_file_stream.h"
MemoryFS FS;
TestServer server;
TestCatalog g_library;
std::map<std::string,std::string> g_bookMetadata;
unsigned cacheDeletes=0;
namespace {
std::vector<uint8_t> fixture(const char* name="book.pbt") {
  std::ifstream input(std::string(PACKED_FIXTURES)+"/"+name,std::ios::binary);
  return {std::istreambuf_iterator<char>(input),{}};
}
void reset() {
  resetBookUpload(); resetBookRepack(); FS=MemoryFS{}; server=TestServer{};
  g_library=TestCatalog{}; g_bookMetadata.clear(); cacheDeletes=0;
  registerUploadRoutes(); registerRepackRoutes();
}
void event(UploadStatus status) {
  server.incoming.status=status; server.routes.at("/upload").second();
}
void repackEvent(UploadStatus status) {
  server.incoming.status=status; server.routes.at("/api/books/repack").second();
}
void seedBook(const char* path,const std::vector<uint8_t>& bytes,const char* meta=nullptr) {
  auto f=FS.open(path,"w"); f.write(bytes.data(),bytes.size()); f.close();
  std::snprintf(g_library.books[g_library.bookCount].path,96,"%s",path);
  g_library.bookCount++;
  if(meta) g_bookMetadata[path]=meta;
}
void repack(const char* path,const std::vector<uint8_t>& bytes,size_t chunk=257) {
  server.args["path"]=path;
  server.incoming.filename="packed.pbt"; repackEvent(UPLOAD_FILE_START);
  for(size_t at=0;at<bytes.size();at+=chunk) {
    server.incoming.buf=const_cast<uint8_t*>(bytes.data()+at);
    server.incoming.currentSize=(std::min)(chunk,bytes.size()-at);
    repackEvent(UPLOAD_FILE_WRITE);
  }
  server.incoming.totalSize=bytes.size(); repackEvent(UPLOAD_FILE_END);
  server.routes.at("/api/books/repack").first();
}
std::vector<uint8_t> makeRawPbt1(const std::string& text) {
  auto pushU32=[](std::vector<uint8_t>& out,uint32_t v) {
    for(int i=0;i<4;++i) out.push_back(uint8_t((v>>(8*i))&0xff));
  };
  uint32_t crc=uint32_t(::crc32(0,reinterpret_cast<const Bytef*>(text.data()),uInt(text.size())));
  std::vector<uint8_t> out={'P','B','T','1'};
  pushU32(out,uint32_t(text.size())); pushU32(out,4096u); pushU32(out,1u);
  pushU32(out,24u); pushU32(out,24u+8u+uint32_t(text.size()));
  pushU32(out,uint32_t(text.size())|0x80000000u); pushU32(out,crc);
  out.insert(out.end(),text.begin(),text.end());
  return out;
}
void upload(const std::vector<uint8_t>& bytes,const char* name="book.pbt",size_t chunk=17) {
  server.incoming.filename=name; event(UPLOAD_FILE_START);
  for(size_t at=0;at<bytes.size();at+=chunk) {
    server.incoming.buf=const_cast<uint8_t*>(bytes.data()+at);
    server.incoming.currentSize=(std::min)(chunk,bytes.size()-at);
    event(UPLOAD_FILE_WRITE);
  }
  server.incoming.totalSize=bytes.size(); event(UPLOAD_FILE_END);
  server.routes.at("/upload").first();
}
void oldBook() { auto f=FS.open("/books/book.pbt","w"); f.print("old book"); }
bool oldRetained() {
  auto f=FS.open("/books/book.pbt","r");
  return f.bytes && std::string(f.bytes->begin(),f.bytes->end())=="old book";
}
}
TEST_CASE("Web packed upload retains exact bytes across binary chunk boundaries") {
  for(size_t chunk : {1u,17u,512u,8192u}) {
    reset(); auto bytes=fixture(); REQUIRE(!bytes.empty());
    upload(bytes,"book.pbt",chunk);
    CHECK_EQ(server.status,200); CHECK_EQ(cacheDeletes,1u);
    REQUIRE(FS.exists("/books/book.pbt"));
    CHECK(*FS.files.at("/books/book.pbt")==bytes);
    CHECK(!FS.exists("/books/book.pbt.tmp"));
    auto f=FS.open("/books/book.pbt","r");
    REQUIRE(validatePackedBook(f));
  }
}
TEST_CASE("Web packed upload rejects corrupt containers without replacing existing books") {
  auto bytes=fixture(); REQUIRE(!bytes.empty());
  for(size_t at : {0u,4u,16u,unsigned(bytes.size()-1)}) {
    reset(); oldBook(); auto bad=bytes; bad[at]^=0x40;
    upload(bad,"new-book.pbt"); CHECK_EQ(server.status,400); CHECK(oldRetained());
    CHECK_EQ(cacheDeletes,0u); CHECK(!FS.exists("/books/new-book.pbt.tmp"));
  }
  reset(); oldBook(); upload({},"new-book.pbt"); CHECK_EQ(server.status,400); CHECK(oldRetained());
}
TEST_CASE("Web packed upload preserves old book on failed writes rename and low space") {
  for(int failure=0;failure<3;++failure) {
    reset(); oldBook();
    FS.shortWrite=failure==0; FS.failRename=failure==1;
    if(failure==2) FS.freeBytes=1;
    upload(fixture(),"new-book.pbt"); CHECK_EQ(server.status,400); CHECK(oldRetained());
    CHECK_EQ(cacheDeletes,0u); CHECK(!FS.exists("/books/new-book.pbt.tmp"));
  }
}
TEST_CASE("Web packed upload abort and session reset remove staging only") {
  for(bool abort : {false,true}) {
    reset(); oldBook(); server.incoming.filename="new-book.pbt";
    event(UPLOAD_FILE_START); REQUIRE(FS.exists("/books/new-book.pbt.tmp"));
    if(abort) event(UPLOAD_FILE_ABORTED); else resetBookUpload();
    CHECK(!FS.exists("/books/new-book.pbt.tmp")); CHECK(oldRetained());
    CHECK_EQ(cacheDeletes,0u);
  }
}
TEST_CASE("Book adapter maintains decoded size position and plain buffering") {
  reset(); auto bytes=fixture();
  auto f=FS.open("/books/book.pbt","w"); f.write(bytes.data(),bytes.size());
  f=FS.open("/books/book.pbt","r"); REQUIRE(f.seek(3));
  auto logical=bookLogicalSize(f); CHECK(logical>bytes.size()); CHECK_EQ(f.position(),3u);
  BookReadStream packed(f); REQUIRE(packed.valid()); CHECK_EQ(packed.size(),logical);
  REQUIRE(packed.seek(4095)); CHECK_EQ(packed.read(),0xc3); CHECK_EQ(packed.read(),0xa9);
  REQUIRE(packed.seek(logical)); CHECK_EQ(packed.read(),-1);
  f=FS.open("/books/plain.txt","w"); f.print("plain text");
  f=FS.open("/books/plain.txt","r"); BookReadStream plain(f);
  REQUIRE(plain.valid()); CHECK_EQ(plain.size(),10u); CHECK_EQ(plain.read(),int('p'));
  REQUIRE(plain.seek(6)); CHECK_EQ(plain.read(),int('t'));
}

TEST_CASE("Browser uploads reject exact sanitized and truncated name collisions without changing books") {
  for(bool packed : {false,true}) {
    const auto bytes=packed?fixture():std::vector<uint8_t>{'f','i','r','s','t'};
    const std::string extension=packed?".pbt":".txt";
    for(bool longName : {false,true}) {
      reset();
      const std::string prefix=longName?std::string(110,'a'):"same";
      const std::string first=prefix+(longName?"-first":"?")+extension;
      const std::string second=prefix+(longName?"-second":":")+extension;
      REQUIRE(sanitizeUploadedFilename(first.c_str())==sanitizeUploadedFilename(second.c_str()));
      upload(bytes,first.c_str()); REQUIRE(server.status==200);
      const std::string path="/books/"+std::string(sanitizeUploadedFilename(first.c_str()).c_str());
      const auto original=*FS.files.at(path); const auto deleted=cacheDeletes;
      for(const auto& name : {first,second}) {
        upload(bytes,name.c_str()); CHECK_EQ(server.status,409);
        CHECK(*FS.files.at(path)==original); CHECK_EQ(cacheDeletes,deleted);
        CHECK_EQ(FS.files.size(),1u);
      }
      upload(bytes,("different"+extension).c_str());
      CHECK_EQ(server.status,200);CHECK_EQ(FS.files.size(),2u);
      CHECK(*FS.files.at(path)==original);
    }
  }
}
TEST_CASE("Browser upload preserves a destination created after streaming starts") {
  reset(); server.incoming.filename="racing.txt";event(UPLOAD_FILE_START);
  uint8_t content[]={'n','e','w'};server.incoming.buf=content;server.incoming.currentSize=3;
  event(UPLOAD_FILE_WRITE);
  auto old=FS.open("/books/racing.txt","w");old.print("keep this");old.close();
  server.incoming.totalSize=3;event(UPLOAD_FILE_END);server.routes.at("/upload").first();
  CHECK_EQ(server.status,409);CHECK_EQ(cacheDeletes,0u);
  CHECK_EQ(FS.files.size(),1u);
  const auto& kept=*FS.files.at("/books/racing.txt");
  CHECK(std::string(kept.begin(),kept.end())=="keep this");
}
TEST_CASE("Web upload stores .md.pbt as validated packed markdown book") {
  reset();
  auto bytes = fixture();
  REQUIRE(!bytes.empty());
  upload(bytes, "story.md.pbt", 31);
  CHECK_EQ(server.status, 200);
  REQUIRE(FS.exists("/books/story.md.pbt"));
  CHECK(*FS.files.at("/books/story.md.pbt") == bytes);
  CHECK(isMarkdownBookPath("/books/story.md.pbt"));
  auto f = FS.open("/books/story.md.pbt", "r");
  REQUIRE(validatePackedBook(f));
}
TEST_CASE("Atomic repack replaces .txt/.md in place and migrates metadata") {
  auto plain = fixture("book.txt"); auto packed = fixture("book.pbt");
  REQUIRE(!plain.empty() && !packed.empty());
  reset();
  seedBook("/books/plain.txt", plain, "offset=120,bm=1");
  seedBook("/books/sub/story.md", plain, "offset=456,bm=2,pc=ok");

  repack("/books/plain.txt", packed);
  CHECK_EQ(server.status, 200);
  CHECK(!FS.exists("/books/plain.txt"));
  CHECK(!FS.exists("/books/.repack.tmp"));
  REQUIRE(FS.exists("/books/plain.pbt"));
  CHECK(*FS.files.at("/books/plain.pbt") == packed);
  CHECK(g_bookMetadata.count("/books/plain.txt") == 0u);
  CHECK_EQ(g_bookMetadata.at("/books/plain.pbt"), "offset=120,bm=1");

  repack("/books/sub/story.md", packed);
  CHECK_EQ(server.status, 200);
  CHECK(std::string(server.body.c_str()).find("\"/books/sub/story.md\"") != std::string::npos);
  CHECK(std::string(server.body.c_str()).find("\"/books/sub/story.md.pbt\"") != std::string::npos);
  CHECK(!FS.exists("/books/sub/story.md"));
  CHECK(!FS.exists("/books/sub/.repack.tmp"));
  REQUIRE(FS.exists("/books/sub/story.md.pbt"));
  CHECK(*FS.files.at("/books/sub/story.md.pbt") == packed);
  CHECK(isMarkdownBookPath("/books/sub/story.md.pbt"));
  CHECK(g_bookMetadata.count("/books/sub/story.md") == 0u);
  CHECK_EQ(g_bookMetadata.at("/books/sub/story.md.pbt"), "offset=456,bm=2,pc=ok");
}
TEST_CASE("Atomic repack aborts and failures leave original book and metadata untouched") {
  auto plain = fixture("book.txt"); auto packed = fixture("book.pbt");
  for (bool viaReset : {false, true}) {
    reset();
    seedBook("/books/sub/story.md", plain, "offset=789,bm=keep");
    server.args["path"] = "/books/sub/story.md";
    server.incoming.filename = "packed.pbt";
    repackEvent(UPLOAD_FILE_START);
    REQUIRE(FS.exists("/books/sub/.repack.tmp"));
    server.incoming.buf = packed.data();
    server.incoming.currentSize = 64;
    repackEvent(UPLOAD_FILE_WRITE);
    if (viaReset) resetBookRepack(); else repackEvent(UPLOAD_FILE_ABORTED);
    CHECK(!FS.exists("/books/sub/.repack.tmp"));
    CHECK(!FS.exists("/books/sub/story.md.pbt"));
    REQUIRE(FS.exists("/books/sub/story.md"));
    CHECK(*FS.files.at("/books/sub/story.md") == plain);
    CHECK_EQ(g_bookMetadata.at("/books/sub/story.md"), "offset=789,bm=keep");
  }
  { // Corrupt PBT1
    reset(); seedBook("/books/story.md", plain, "keep");
    auto bad = packed; bad[24] ^= 0x55;
    repack("/books/story.md", bad);
    CHECK_EQ(server.status, 422);
    CHECK(!FS.exists("/books/.repack.tmp")); CHECK(!FS.exists("/books/story.md.pbt"));
    CHECK(*FS.files.at("/books/story.md") == plain); CHECK_EQ(g_bookMetadata.at("/books/story.md"), "keep");
  }
  { // Valid PBT1 container whose plaintext does not match the original
    reset(); seedBook("/books/story.md", plain, "keep");
    repack("/books/story.md", makeRawPbt1("completely different text"));
    CHECK_EQ(server.status, 422);
    CHECK(!FS.exists("/books/.repack.tmp")); CHECK(!FS.exists("/books/story.md.pbt"));
    CHECK(*FS.files.at("/books/story.md") == plain); CHECK_EQ(g_bookMetadata.at("/books/story.md"), "keep");
  }
  { // Destination collision (409)
    reset(); seedBook("/books/story.md", plain, "keep");
    seedBook("/books/story.md.pbt", packed, "existing");
    repack("/books/story.md", packed);
    CHECK_EQ(server.status, 409);
    CHECK(*FS.files.at("/books/story.md") == plain); CHECK_EQ(g_bookMetadata.at("/books/story.md"), "keep");
    CHECK_EQ(g_bookMetadata.at("/books/story.md.pbt"), "existing");
  }
  { // Low free space (507)
    reset(); seedBook("/books/story.md", plain, "keep");
    FS.freeBytes = 4096;
    repack("/books/story.md", packed);
    CHECK_EQ(server.status, 507);
    CHECK(!FS.exists("/books/.repack.tmp"));
    CHECK(*FS.files.at("/books/story.md") == plain); CHECK_EQ(g_bookMetadata.at("/books/story.md"), "keep");
  }
}

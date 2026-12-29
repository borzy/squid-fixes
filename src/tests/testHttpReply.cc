/*
 * Copyright (C) 1996-2026 The Squid Software Foundation and contributors
 *
 * Squid software is distributed under GPLv2+ license and includes
 * contributions from numerous individuals and organizations.
 * Please see the COPYING and CONTRIBUTORS files for details.
 */

#include "squid.h"
#include <cppunit/TestAssert.h>

#include "compat/cppunit.h"
#include "HttpHeader.h"
#include "HttpReply.h"
#include "mime_header.h"
#include "SquidConfig.h"
#include "unitTestMain.h"

class TestHttpReply : public CPPUNIT_NS::TestFixture
{
    CPPUNIT_TEST_SUITE(TestHttpReply);
    CPPUNIT_TEST(testSanityCheckFirstLine);
    CPPUNIT_TEST(testMake304IsPersistent);
    CPPUNIT_TEST(testNotModifiedKeepsContentLength);
    CPPUNIT_TEST(testNotModifiedContentLengthOnly);
    CPPUNIT_TEST(testNotModifiedAddsNoContentLength);
    CPPUNIT_TEST_SUITE_END();

protected:
    void testSanityCheckFirstLine();
    void testMake304IsPersistent();
    void testNotModifiedKeepsContentLength();
    void testNotModifiedContentLengthOnly();
    void testNotModifiedAddsNoContentLength();
};

CPPUNIT_TEST_SUITE_REGISTRATION( TestHttpReply );

class SquidConfig Config;

/* stub functions to link successfully */

#include "MemObject.h"
int64_t
MemObject::endOffset() const
{
    return 0;
}

/* end */

/// customizes our test setup
class MyTestProgram: public TestProgram
{
public:
    /* TestProgram API */
    void startup() override;
};

void
MyTestProgram::startup()
{
    Mem::Init();
    httpHeaderInitModule();
}

void
TestHttpReply::testSanityCheckFirstLine()
{
    MemBuf input;
    HttpReply engine;
    Http::StatusCode error = Http::scNone;
    size_t hdr_len;
    input.init();

    // a valid status line
    input.append("HTTP/1.1 200 Okay\n\n", 19);
    hdr_len = headersEnd(input.content(),input.contentSize());
    CPPUNIT_ASSERT( 1 && engine.sanityCheckStartLine(input.content(), hdr_len, &error) );
    CPPUNIT_ASSERT_EQUAL(error, Http::scNone);
    input.reset();
    error = Http::scNone;

    input.append("HTTP/1.1    200  Okay     \n\n", 28);
    hdr_len = headersEnd(input.content(),input.contentSize());
    CPPUNIT_ASSERT( 2 && engine.sanityCheckStartLine(input.content(), hdr_len, &error) );
    CPPUNIT_ASSERT_EQUAL(error, Http::scNone);
    input.reset();
    error = Http::scNone;

#if TODO // these cases are only checked after parse...
    // invalid status line
    input.append("HTTP/1.1 999 Okay\n\n", 19);
    hdr_len = headersEnd(input.content(),input.contentSize());
    CPPUNIT_ASSERT( 3 && !engine.sanityCheckStartLine(input.content(), hdr_len, &error) );
    CPPUNIT_ASSERT_EQUAL(error, Http::scInvalidHeader);
    input.reset();
    error = Http::scNone;

    input.append("HTTP/1.1    2000  Okay     \n\n", 29);
    hdr_len = headersEnd(input.content(),input.contentSize());
    CPPUNIT_ASSERT( 4 && engine.sanityCheckStartLine(input.content(), hdr_len, &error) );
    CPPUNIT_ASSERT_EQUAL(error, Http::scNone);
    input.reset();
    error = Http::scNone;
#endif

    // valid ICY protocol status line
    input.append("ICY 200 Okay\n\n", 14);
    hdr_len = headersEnd(input.content(),input.contentSize());
    CPPUNIT_ASSERT( engine.sanityCheckStartLine(input.content(), hdr_len, &error) );
    CPPUNIT_ASSERT_EQUAL(error, Http::scNone);
    input.reset();
    error = Http::scNone;
    /* NP: the engine saves details about the protocol. even when being reset :( */
    engine.protoPrefix="HTTP/";
    engine.reset();

    // empty status line
    input.append("\n\n", 2);
    hdr_len = headersEnd(input.content(),input.contentSize());
    CPPUNIT_ASSERT( 5 && !engine.sanityCheckStartLine(input.content(), hdr_len, &error) );
    CPPUNIT_ASSERT_EQUAL(error, Http::scInvalidHeader);
    input.reset();
    error = Http::scNone;

    input.append("      \n\n", 8);
    hdr_len = headersEnd(input.content(),input.contentSize());
    CPPUNIT_ASSERT( 6 && !engine.sanityCheckStartLine(input.content(), hdr_len, &error) );
    CPPUNIT_ASSERT_EQUAL(error, Http::scInvalidHeader);
    input.reset();
    error = Http::scNone;

    // status line with no message
    input.append("HTTP/1.1 200\n\n", 14); /* real case seen */
    hdr_len = headersEnd(input.content(),input.contentSize());
    CPPUNIT_ASSERT(engine.sanityCheckStartLine(input.content(), hdr_len, &error) );
    CPPUNIT_ASSERT_EQUAL(error, Http::scNone);
    input.reset();
    error = Http::scNone;

    input.append("HTTP/1.1 200 \n\n", 15); /* real case seen */
    hdr_len = headersEnd(input.content(),input.contentSize());
    CPPUNIT_ASSERT(engine.sanityCheckStartLine(input.content(), hdr_len, &error) );
    CPPUNIT_ASSERT_EQUAL(error, Http::scNone);
    input.reset();
    error = Http::scNone;

    // incomplete (short) status lines... not sane (yet), but no error either.
    input.append("H", 1);
    hdr_len = headersEnd(input.content(),input.contentSize());
    CPPUNIT_ASSERT(!engine.sanityCheckStartLine(input.content(), hdr_len, &error) );
    CPPUNIT_ASSERT_EQUAL(error, Http::scNone);
    input.reset();
    error = Http::scNone;

    input.append("HTTP/", 5);
    hdr_len = headersEnd(input.content(),input.contentSize());
    CPPUNIT_ASSERT(!engine.sanityCheckStartLine(input.content(), hdr_len, &error) );
    CPPUNIT_ASSERT_EQUAL(error, Http::scNone);
    input.reset();
    error = Http::scNone;

    input.append("HTTP/1", 6);
    hdr_len = headersEnd(input.content(),input.contentSize());
    CPPUNIT_ASSERT(!engine.sanityCheckStartLine(input.content(), hdr_len, &error) );
    CPPUNIT_ASSERT_EQUAL(error, Http::scNone);
    input.reset();
    error = Http::scNone;

    input.append("HTTP/1.1", 8);
    hdr_len = headersEnd(input.content(),input.contentSize());
    CPPUNIT_ASSERT(!engine.sanityCheckStartLine(input.content(), hdr_len, &error) );
    CPPUNIT_ASSERT_EQUAL(error, Http::scNone);
    input.reset();
    error = Http::scNone;

    input.append("HTTP/1.1 ", 9); /* real case seen */
    hdr_len = headersEnd(input.content(),input.contentSize());
    CPPUNIT_ASSERT(!engine.sanityCheckStartLine(input.content(), hdr_len, &error) );
    CPPUNIT_ASSERT_EQUAL(error, Http::scNone);
    input.reset();
    error = Http::scNone;

    input.append("HTTP/1.1    20", 14);
    hdr_len = headersEnd(input.content(),input.contentSize());
    CPPUNIT_ASSERT(!engine.sanityCheckStartLine(input.content(), hdr_len, &error) );
    CPPUNIT_ASSERT_EQUAL(error, Http::scNone);
    input.reset();
    error = Http::scNone;

    // status line with no status
    input.append("HTTP/1.1 \n\n", 11);
    hdr_len = headersEnd(input.content(),input.contentSize());
    CPPUNIT_ASSERT(!engine.sanityCheckStartLine(input.content(), hdr_len, &error) );
    CPPUNIT_ASSERT_EQUAL(error, Http::scInvalidHeader);
    input.reset();
    error = Http::scNone;

    input.append("HTTP/1.1     \n\n", 15);
    hdr_len = headersEnd(input.content(),input.contentSize());
    CPPUNIT_ASSERT(!engine.sanityCheckStartLine(input.content(), hdr_len, &error) );
    CPPUNIT_ASSERT_EQUAL(error, Http::scInvalidHeader);
    input.reset();
    error = Http::scNone;

    input.append("HTTP/1.1  Okay\n\n", 16); /* real case seen */
    hdr_len = headersEnd(input.content(),input.contentSize());
    CPPUNIT_ASSERT(!engine.sanityCheckStartLine(input.content(), hdr_len, &error) );
    CPPUNIT_ASSERT_EQUAL(error, Http::scInvalidHeader);
    input.reset();
    error = Http::scNone;

    // status line with nul-byte
    input.append("HTTP/1.1" "\0" "200 Okay\n\n", 19); /* real case seen */
    hdr_len = headersEnd(input.content(),input.contentSize());
    CPPUNIT_ASSERT(!engine.sanityCheckStartLine(input.content(), hdr_len, &error) );
    CPPUNIT_ASSERT_EQUAL(error, Http::scInvalidHeader);
    input.reset();
    error = Http::scNone;

    // status line with negative status
    input.append("HTTP/1.1 -000\n\n", 15); /* real case seen */
    hdr_len = headersEnd(input.content(),input.contentSize());
    CPPUNIT_ASSERT(!engine.sanityCheckStartLine(input.content(), hdr_len, &error) );
    CPPUNIT_ASSERT_EQUAL(error, Http::scInvalidHeader);
    input.reset();
    error = Http::scNone;
}

void
TestHttpReply::testMake304IsPersistent()
{
    HttpReply cached;
    // differs from the 304 version, so copying it would fail the checks below
    cached.sline.set(Http::ProtocolVersion(1,0), Http::scOkay);

    const auto notModified = cached.make304();
    CPPUNIT_ASSERT_EQUAL(Http::ProtocolVersion(), notModified->http_ver);
    CPPUNIT_ASSERT(notModified->persistent());

    // clientReplyContext::cloneReply() sends a clone of the stored 304
    const HttpReplyPointer sent(notModified->clone());
    CPPUNIT_ASSERT(sent->persistent());
}

/// \returns a reply with a Server header and, unless contentLength is negative,
/// a Content-Length header
static HttpReply::Pointer
MakeReply(const Http::StatusCode status, const int64_t contentLength, const char *server)
{
    const HttpReply::Pointer reply = new HttpReply;
    reply->sline.set(Http::ProtocolVersion(), status);
    if (contentLength >= 0)
        reply->header.putInt64(Http::HdrType::CONTENT_LENGTH, contentLength);
    reply->header.putStr(Http::HdrType::SERVER, server);
    reply->hdrCacheInit();
    return reply;
}

void
TestHttpReply::testNotModifiedKeepsContentLength()
{
    // some broken servers send Content-Length:0 in their 304 responses
    const auto stored = MakeReply(Http::scOkay, 1391, "old");
    const auto reply304 = MakeReply(Http::scNotModified, 0, "new");
    const auto updated = stored->recreateOnNotModified(*reply304);
    CPPUNIT_ASSERT(updated);
    CPPUNIT_ASSERT_EQUAL(std::string("new"), std::string(updated->header.getStr(Http::HdrType::SERVER)));
    CPPUNIT_ASSERT_EQUAL(int64_t(1391), updated->header.getInt64(Http::HdrType::CONTENT_LENGTH));
    CPPUNIT_ASSERT_EQUAL(int64_t(1391), updated->content_length);
}

void
TestHttpReply::testNotModifiedContentLengthOnly()
{
    // any Content-Length is ignored, not just zero
    const auto stored = MakeReply(Http::scOkay, 1391, "same");
    const auto reply304 = MakeReply(Http::scNotModified, 777, "same");
    CPPUNIT_ASSERT(!stored->recreateOnNotModified(*reply304));
}

void
TestHttpReply::testNotModifiedAddsNoContentLength()
{
    const auto stored = MakeReply(Http::scOkay, -1, "old");
    const auto reply304 = MakeReply(Http::scNotModified, 0, "new");
    const auto updated = stored->recreateOnNotModified(*reply304);
    CPPUNIT_ASSERT(updated);
    CPPUNIT_ASSERT(!updated->header.has(Http::HdrType::CONTENT_LENGTH));
    CPPUNIT_ASSERT_EQUAL(int64_t(-1), updated->content_length);
}

int
main(int argc, char *argv[])
{
    return MyTestProgram().run(argc, argv);
}


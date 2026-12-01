/* Copyright (c) 2026 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#include "brave/components/tor/custom_proxy_checker.h"

#include <memory>
#include <optional>
#include <string>
#include <string_view>

#include "base/location.h"
#include "base/memory/scoped_refptr.h"
#include "base/test/test_future.h"
#include "base/threading/sequence_bound.h"
#include "content/public/browser/browser_task_traits.h"
#include "content/public/browser/browser_thread.h"
#include "content/public/test/browser_task_environment.h"
#include "net/base/io_buffer.h"
#include "net/base/ip_address.h"
#include "net/base/ip_endpoint.h"
#include "net/base/net_errors.h"
#include "net/base/test_completion_callback.h"
#include "net/log/net_log.h"
#include "net/log/net_log_source.h"
#include "net/socket/stream_socket.h"
#include "net/socket/tcp_server_socket.h"
#include "net/traffic_annotation/network_traffic_annotation_test_helper.h"
#include "testing/gtest/include/gtest/gtest.h"

namespace tor {

namespace {

// The greeting CustomProxyChecker sends: SOCKS5, offering no authentication
// and username/password authentication.
constexpr std::string_view kExpectedGreeting("\x05\x02\x00\x02", 4);

}  // namespace

// Runs a CustomProxyChecker on the IO thread against a loopback
// TCPServerSocket owned by the test, which plays the proxy.
class CustomProxyCheckerTest : public testing::Test {
 public:
  CustomProxyCheckerTest()
      : task_environment_(content::BrowserTaskEnvironment::IO_MAINLOOP) {}

  void SetUp() override {
    server_ = std::make_unique<net::TCPServerSocket>(net::NetLog::Get(),
                                                     net::NetLogSource());
    ASSERT_EQ(net::OK, server_->Listen(
                           net::IPEndPoint(net::IPAddress::IPv4Localhost(), 0),
                           1, std::nullopt));
    ASSERT_EQ(net::OK, server_->GetLocalAddress(&endpoint_));
  }

  void TearDown() override {
    // Destroy the checker on the IO thread before the task environment goes.
    checker_.Reset();
    base::test::TestFuture<void> destroyed;
    content::GetIOThreadTaskRunner({})->PostTask(FROM_HERE,
                                                 destroyed.GetCallback());
    ASSERT_TRUE(destroyed.Wait());
  }

 protected:
  // Starts a check of the test server.
  void StartCheck(base::test::TestFuture<bool>& result) {
    checker_.emplace(content::GetIOThreadTaskRunner({}), endpoint_);
    checker_.AsyncCall(&CustomProxyChecker::Check)
        .WithArgs(result.GetSequenceBoundCallback());
  }

  void Accept() {
    net::TestCompletionCallback callback;
    ASSERT_EQ(net::OK, callback.GetResult(
                           server_->Accept(&client_, callback.callback())));
  }

  // Reads exactly `expected.size()` bytes from the checker.
  void ExpectReceived(std::string_view expected) {
    std::string received;
    while (received.size() < expected.size()) {
      auto buffer = base::MakeRefCounted<net::IOBufferWithSize>(
          expected.size() - received.size());
      net::TestCompletionCallback callback;
      const int rv = callback.GetResult(
          client_->Read(buffer.get(), buffer->size(), callback.callback()));
      ASSERT_GT(rv, 0);
      received.append(buffer->data(), static_cast<size_t>(rv));
    }
    EXPECT_EQ(expected, received);
  }

  void Send(std::string_view data) {
    auto buffer = base::MakeRefCounted<net::DrainableIOBuffer>(
        base::MakeRefCounted<net::StringIOBuffer>(std::string(data)),
        data.size());
    while (buffer->BytesRemaining() > 0) {
      net::TestCompletionCallback callback;
      const int rv = callback.GetResult(
          client_->Write(buffer.get(), buffer->BytesRemaining(),
                         callback.callback(), TRAFFIC_ANNOTATION_FOR_TESTS));
      ASSERT_GT(rv, 0);
      buffer->DidConsume(rv);
    }
  }

  // Answers the checker's greeting with `reply` and returns the result.
  bool CheckWithReply(std::string_view reply) {
    base::test::TestFuture<bool> result;
    StartCheck(result);
    Accept();
    ExpectReceived(kExpectedGreeting);
    Send(reply);
    return result.Get();
  }

  content::BrowserTaskEnvironment task_environment_;
  std::unique_ptr<net::TCPServerSocket> server_;
  std::unique_ptr<net::StreamSocket> client_;
  net::IPEndPoint endpoint_;
  base::SequenceBound<CustomProxyChecker> checker_;
};

TEST_F(CustomProxyCheckerTest, AcceptsNoAuthentication) {
  EXPECT_TRUE(CheckWithReply(std::string_view("\x05\x00", 2)));
}

TEST_F(CustomProxyCheckerTest, AcceptsUsernamePassword) {
  EXPECT_TRUE(CheckWithReply("\x05\x02"));
}

TEST_F(CustomProxyCheckerTest, AcceptsReplySplitAcrossWrites) {
  base::test::TestFuture<bool> result;
  StartCheck(result);
  Accept();
  ExpectReceived(kExpectedGreeting);
  Send("\x05");
  Send(std::string_view("\x00", 1));
  EXPECT_TRUE(result.Get());
}

TEST_F(CustomProxyCheckerTest, RejectsNoAcceptableMethod) {
  EXPECT_FALSE(CheckWithReply("\x05\xff"));
}

TEST_F(CustomProxyCheckerTest, RejectsWrongVersion) {
  EXPECT_FALSE(CheckWithReply(std::string_view("\x04\x00", 2)));
}

TEST_F(CustomProxyCheckerTest, RejectsHttpServer) {
  EXPECT_FALSE(CheckWithReply("HTTP/1.1 400 Bad Request\r\n\r\n"));
}

TEST_F(CustomProxyCheckerTest, FailsWhenConnectionClosesEarly) {
  base::test::TestFuture<bool> result;
  StartCheck(result);
  Accept();
  ExpectReceived(kExpectedGreeting);
  Send("\x05");
  client_.reset();
  EXPECT_FALSE(result.Get());
}

TEST_F(CustomProxyCheckerTest, FailsWhenNothingListens) {
  server_.reset();
  base::test::TestFuture<bool> result;
  StartCheck(result);
  EXPECT_FALSE(result.Get());
}

}  // namespace tor

/*
 * Severalnines Tools
 * Copyright (C) 2016  Severalnines AB
 *
 * This file is part of s9s-tools.
 *
 * s9s-tools is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 2 of the License, or
 * (at your option) any later version.
 *
 * s9s-tools is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with s9s-tools. If not, see <http://www.gnu.org/licenses/>.
 */
#include "ut_s9srpcclient.h"

#include "s9snode.h"
#include "s9soptions.h"
#include "s9srpcreply.h"
#include "s9srpcclient_p.h"
#include "s9sbusinesslogic.h"

#include <cstdio>
#include <cstring>
#include <algorithm>
#include <map>
#include <vector>
#include <unistd.h>
#include <signal.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <netinet/in.h>
#include <arpa/inet.h>

//#define DEBUG
#define WARNING
#include "s9sdebug.h"

#define JOB_DATA "/job/job_spec/job_data/"

/******************************************************************************
 *
 */
bool 
S9sRpcClientTester::doExecuteRequest(
        const S9sString &uri,
        S9sVariantMap &payload,
        S9s::Redirect redirect)
{
    S9S_DEBUG("*** ");
    S9S_DEBUG("*** uri     : %s", STR(uri));
    S9S_DEBUG("*** payload : \n%s\n", STR(payload.toString()));

    S9sString operation = payload["operation"].toString();

    m_urls     << uri;
    m_payloads << payload.toString();
    m_requests << payload;
    m_lastPayload = payload;

    if (m_onRequest)
        m_onRequest(uri);

    if (m_failures.contains(operation))
    {
        setError(m_failures.at(operation).toString());
        return false;
    }

    // Give the canned reply for this operation, or an empty one.
    if (m_replies.contains(operation))
        setReply(m_replies.at(operation).toVariantMap());
    else if (m_repliesByOperation.contains(operation))
        setReply(m_repliesByOperation.at(operation).toVariantMap());
    else
        setReply(S9sVariantMap());

    return true;
}

/**
 * Sets the reply the tester gives to every request of \p operation.
 */
void
S9sRpcClientTester::setReplyFor(
        const S9sString     &operation,
        const S9sVariantMap &reply)
{
    m_repliesByOperation[operation] = reply;
}

/**
 * Requests with \a operation get \a reply from now on; other requests get
 * the reply set for them with setReplyFor(), or an empty one.
 */
void
S9sRpcClientTester::setCannedReply(
        const S9sString &operation, const S9sVariantMap &reply)
{
    m_replies[operation] = reply;
}

/**
 * Requests with \a operation fail from now on as if the controller could not
 * be reached, with \a errorString as the error.
 */
void
S9sRpcClientTester::setCannedFailure(
        const S9sString &operation, const S9sString &errorString)
{
    m_failures[operation] = errorString;
}

/**
 * Calls \a hook with the URI of every request from now on, after the request
 * is recorded, e.g. to set what a real reply would carry in its headers.
 */
void
S9sRpcClientTester::setOnRequest(
        std::function<void(const S9sString &uri)> hook)
{
    m_onRequest = std::move(hook);
}

int
S9sRpcClientTester::nRequests(const S9sString &operation) const
{
    int retval = 0;

    for (uint idx = 0u; idx < m_requests.size(); ++idx)
    {
        S9sVariantMap request = m_requests[idx].toVariantMap();

        if (request["operation"].toString() == operation)
            ++retval;
    }

    return retval;
}

/**
 * \returns The first request sent with \a operation, empty if none was.
 */
S9sVariantMap
S9sRpcClientTester::request(const S9sString &operation) const
{
    for (uint idx = 0u; idx < m_requests.size(); ++idx)
    {
        S9sVariantMap request = m_requests[idx].toVariantMap();

        if (request["operation"].toString() == operation)
            return request;
    }

    return S9sVariantMap();
}

/**
 * \returns Every request sent so far, in the order they were sent.
 */
S9sVariantList
S9sRpcClientTester::requests() const
{
    return m_requests;
}

S9sString 
S9sRpcClientTester::uri(
        const uint index) const
{
    if (index >= m_urls.size())
        return S9sString();

    return m_urls[index].toString();
}

S9sString 
S9sRpcClientTester::payload(
        const uint index) const
{
    if (index >= m_payloads.size())
        return S9sString("INDEX OUT OF RANGE");

    return m_payloads[index].toString();
}


S9sVariantMap &
S9sRpcClientTester::lastPayload() 
{
    return m_lastPayload;
}

/******************************************************************************
 *
 */
UtS9sRpcClient::UtS9sRpcClient()
{
}

UtS9sRpcClient::~UtS9sRpcClient()
{
}

bool
UtS9sRpcClient::runTest(
        const char *testName)
{
    bool retval = true;

    PERFORM_TEST(testCreate,              retval);
    PERFORM_TEST(testComposeRequest,      retval);
    PERFORM_TEST(testComposeJob,          retval);
    PERFORM_TEST(testGetNextMaintenance,  retval);
    PERFORM_TEST(testGetSqlProcesses,     retval);
    PERFORM_TEST(testGetTopQueries,       retval);
    PERFORM_TEST(testGetDatabases,        retval);
    PERFORM_TEST(testGetTree,             retval);
    PERFORM_TEST(testGetClusterConfig,    retval);
    PERFORM_TEST(testPingController,      retval);
    PERFORM_TEST(testConnectFallbackPort, retval);
    PERFORM_TEST(testConnectFailoverSkipsFailedHost, retval);
    PERFORM_TEST(testGetCpuInfo,          retval);
    PERFORM_TEST(testGetCpuStats,         retval);
    PERFORM_TEST(testGetSqlStats,         retval);
    PERFORM_TEST(testGetMemStats,         retval);
    PERFORM_TEST(testGetMemoryStats,      retval);
    PERFORM_TEST(testGetRunningProcesses, retval);
    PERFORM_TEST(testGetJobInstances,     retval);
    PERFORM_TEST(testKillJobInstance,     retval);
    PERFORM_TEST(testCloneJobInstance,    retval);
    PERFORM_TEST(testGetDbGrowth,         retval);

    PERFORM_TEST(testCreateContainer,     retval);
    PERFORM_TEST(testDeleteContainer,     retval);
    PERFORM_TEST(testStartContainer,      retval);
    PERFORM_TEST(testStopContainer,       retval);

    PERFORM_TEST(testCreateCluster01,     retval);
    PERFORM_TEST(testCreateCluster02,     retval);
    PERFORM_TEST(testCreateCluster03,     retval);
    PERFORM_TEST(testCreateCluster04,     retval);
    PERFORM_TEST(testCreateCluster05,     retval);
    PERFORM_TEST(testCreateCluster06,     retval);
    PERFORM_TEST(testRegisterClickHouse,  retval);
    PERFORM_TEST(testCreateElasticsearchVendor, retval);
    PERFORM_TEST(testRegisterElasticsearchVendor, retval);
    PERFORM_TEST(testRegisterElasticsearchMessages, retval);
    PERFORM_TEST(testElasticVendorPrecheck, retval);
    PERFORM_TEST(testAddShardClickHouse,  retval);
    PERFORM_TEST(testRemoveShard,         retval);
    PERFORM_TEST(testDropCluster,         retval);
    PERFORM_TEST(testDropClusterUninstallFirst, retval);
    PERFORM_TEST(testDropClusterUninstallRefused, retval);
    PERFORM_TEST(testDropClusterPlainUnchanged, retval);
    PERFORM_TEST(testDropClusterUninstallOutcome, retval);
    PERFORM_TEST(testDropClusterUninstallTimeout, retval);
    PERFORM_TEST(testDropClusterUninstallUnreadableEnd, retval);
    PERFORM_TEST(testEditShard,           retval);
    PERFORM_TEST(testGetAlarmHistory,     retval);
    PERFORM_TEST(testAddShardRejectsNonClickHouseNodes, retval);
    PERFORM_TEST(testAddNodeClickHouseShardId, retval);
    PERFORM_TEST(testAddNodeClickHouseShardIdProperty, retval);
    PERFORM_TEST(testClickHouseLeadingZeroProperties, retval);
    PERFORM_TEST(testCreateClickHouseFlatUnchanged, retval);
    PERFORM_TEST(testCreateClickHouseShards, retval);
    PERFORM_TEST(testCreateClickHouseShardsRefused, retval);
    PERFORM_TEST(testCreateClickHouseKeeperShardProperties, retval);
    PERFORM_TEST(testAddShardClickHouseWeight, retval);
    PERFORM_TEST(testAddShardClickHouseWeightRefused, retval);


    PERFORM_TEST(testGetAllClusterInfo,   retval);
    PERFORM_TEST(testGetCluster,          retval);
    PERFORM_TEST(testGetClusterShards,    retval);
    PERFORM_TEST(testPing,                retval);
    PERFORM_TEST(testGetMateTypes,        retval);
    PERFORM_TEST(testGetMetaTypeProps,    retval);
    PERFORM_TEST(testGetJobInstance,      retval);
    PERFORM_TEST(testDeleteJobInstance,   retval);
    PERFORM_TEST(testGetJobLog,           retval);
    PERFORM_TEST(testGetAlarm,            retval);
    PERFORM_TEST(testGetAlarmStatistics,  retval);
    PERFORM_TEST(testCreateFailJob,       retval);
    PERFORM_TEST(testCreateSuccessJob,    retval);
    PERFORM_TEST(testRollingRestart,      retval);
    PERFORM_TEST(testRegisterServers,     retval);
    PERFORM_TEST(testUnregisterServers,   retval);
    PERFORM_TEST(testCreateServer,        retval);
    PERFORM_TEST(testSetHost,             retval);
    PERFORM_TEST(testCreateGalera,        retval);
    PERFORM_TEST(testDeployAgentsDefault, retval);
    PERFORM_TEST(testDeployAgentsNoAgent, retval);
    PERFORM_TEST(testDeployAgentsAutoAgent, retval);
    PERFORM_TEST(testCreateReplication,   retval);
    PERFORM_TEST(testCreateNdbCluster,    retval);
    PERFORM_TEST(testAddNode,             retval);
    PERFORM_TEST(testRemoveNode,          retval);
    PERFORM_TEST(testCreateHaproxy,       retval);
    PERFORM_TEST(testComposeBackupJob,    retval);
    PERFORM_TEST(testBackup,              retval);
    PERFORM_TEST(testBackupSchedule,      retval);
    PERFORM_TEST(testSetUserPreferences,    retval);
    PERFORM_TEST(testGetUserPreferences,    retval);
    PERFORM_TEST(testDeleteUserPreferences, retval);

    PERFORM_TEST(testDatetimeRegex, retval);

    PERFORM_TEST(testAddPublication, retval);
    PERFORM_TEST(testModifyPublication, retval);
    PERFORM_TEST(testDropPublication, retval);
    PERFORM_TEST(testListPublications, retval);
    PERFORM_TEST(testAddSubscription, retval);
    PERFORM_TEST(testModifySubscription, retval);
    PERFORM_TEST(testDropSubscription, retval);
    PERFORM_TEST(testListSubscriptions, retval);

    PERFORM_TEST(testConfigureWal, retval);
    PERFORM_TEST(testAddController, retval);
    PERFORM_TEST(testAddDb, retval);
    PERFORM_TEST(testUpdateCmon, retval);
    PERFORM_TEST(testDeleteDb, retval);
    PERFORM_TEST(testListDb, retval);
    PERFORM_TEST(testAddServicesBundle, retval);
    PERFORM_TEST(testDeleteServicesBundle, retval);
    PERFORM_TEST(testServicesBundleControllerId, retval);
    PERFORM_TEST(testGetServicesBundles, retval);
    PERFORM_TEST(testAddControllerSite, retval);
    PERFORM_TEST(testInstallOpenBao, retval);
    PERFORM_TEST(testListConfigStorage, retval);
    PERFORM_TEST(testListOpenBaoVersions, retval);
    PERFORM_TEST(testBootstrapDb, retval);
    PERFORM_TEST(testGetPoolModeReadiness, retval);
    PERFORM_TEST(testSetPoolModePrerequisites, retval);
    PERFORM_TEST(testPoolModeSetupCommands, retval);
    PERFORM_TEST(testPoolModeReadinessMccPackage, retval);
    PERFORM_TEST(testRemoveOpenBao, retval);
    PERFORM_TEST(testStopStartOpenBao, retval);
    PERFORM_TEST(testRestoreBackupPlain, retval);
    PERFORM_TEST(testRestoreBackupPlainForce, retval);
    PERFORM_TEST(testRestoreBackupElastic, retval);
    PERFORM_TEST(testRestoreBackupElasticForce, retval);
    PERFORM_TEST(testRestoreBackupElasticTimeout, retval);
    PERFORM_TEST(testRestoreBackupElasticControllerVersion, retval);

    return retval;
}

/**
 * \returns true if everything went well.
 *
 * This method is called before each test method.
 */
bool
UtS9sRpcClient::prepareToRunTestCase()
{
    bool retval;
    
    retval = S9sUnitTest::prepareToRunTestCase();
    S9sOptions::uninit();

    return retval;
}

/**
 * \returns true if everything went well.
 *
 * This method is called after each test method.
 */
bool
UtS9sRpcClient::finalizeRunTestCase()
{
    bool retval;
    
    retval = S9sUnitTest::finalizeRunTestCase();
    return retval;
}

bool
UtS9sRpcClient::testCreate()
{
    S9sRpcClient client1("myhost.com", 4242, "/path", true);
    S9sRpcClient client2(client1);
    S9sRpcClient client3;

    client3 = client2;

    S9S_COMPARE(client1.hostName(), "myhost.com");
    S9S_COMPARE(client2.hostName(), client1.hostName());
    S9S_COMPARE(client3.hostName(), client1.hostName());
    
    S9S_COMPARE(client1.useTls(), true);
    S9S_COMPARE(client2.useTls(), client1.useTls());
    S9S_COMPARE(client3.useTls(), client1.useTls());

    S9S_COMPARE(client1.port(), 4242);
    S9S_COMPARE(client2.port(), client1.port());
    S9S_COMPARE(client3.port(), client1.port());
    return true;
}

/**
 * Testing the composeRequest() method.
 */
bool
UtS9sRpcClient::testComposeRequest()
{
    S9sOptions          *options     = S9sOptions::instance();
    S9sRpcClientTester   client;
    S9sVariantMap        request;

    options->m_options["cluster_id"] = 42;

    request = client.composeRequest();
    if (isVerbose())
        printDebug(request);

    S9S_COMPARE(request["class_name"], "CmonRpcRequest");
    S9S_COMPARE(request["cluster_id"], 42);
    return true;
}

bool
UtS9sRpcClient::testComposeJob()
{
    S9sRpcClientTester  client;
    S9sVariantMap       job;

    job = client.composeJob();
    if (isVerbose())
        printDebug(job);

    return true;
}

/**
 * Testing the getNextMaintenance() method.
 */
bool
UtS9sRpcClient::testGetNextMaintenance()
{
    S9sOptions         *options = S9sOptions::instance();
    S9sRpcClientTester  client;
    S9sVariantMap       payload;
    
    options->m_options["cluster_id"] = 42;

    S9S_VERIFY(client.getNextMaintenance());
    payload = client.lastPayload();
    if (isVerbose())
        printDebug(payload);

    S9S_COMPARE(payload.size(), 4);
    S9S_COMPARE(payload["cluster_id"].toInt(), 42);
    S9S_COMPARE(payload["operation"].toString(), "getNextMaintenance");

    return true;
}

bool
UtS9sRpcClient::testGetSqlProcesses()
{
    S9sOptions         *options = S9sOptions::instance();
    S9sRpcClientTester  client;
    S9sVariantMap       payload;
    
    options->m_options["cluster_id"] = 42;
    options->m_options["limit"]      = 43;
    S9S_VERIFY(client.getSqlProcesses());
    
    payload = client.lastPayload();
    if (isVerbose())
        printDebug(payload);

    S9S_COMPARE(payload.size(), 6);
    S9S_COMPARE(payload["limit"].toInt(), 43);
    S9S_COMPARE(payload["cluster_id"].toInt(), 42);
    S9S_COMPARE(payload["operation"].toString(), "getSqlProcesses");

    return true;
}

bool
UtS9sRpcClient::testGetTopQueries()
{
    S9sOptions         *options = S9sOptions::instance();
    S9sRpcClientTester  client;
    S9sVariantMap       payload;
    
    options->m_options["cluster_id"] = 42;
    options->m_options["limit"]      = 43;
    options->m_options["offset"]     = 44;
    S9S_VERIFY(client.getTopQueries());
    
    payload = client.lastPayload();
    if (isVerbose())
        printDebug(payload);

    //S9S_COMPARE(payload.size(), 6);
    S9S_COMPARE(payload["limit"].toInt(), 43);
    S9S_COMPARE(payload["offset"].toInt(), 44);
    S9S_COMPARE(payload["cluster_id"].toInt(), 42);
    S9S_COMPARE(payload["operation"].toString(), "getTopQueries");

    return true;
}

bool
UtS9sRpcClient::testGetDatabases()
{
    S9sOptions         *options = S9sOptions::instance();
    S9sRpcClientTester  client;
    S9sVariantMap       payload;
    
    options->m_options["cluster_id"] = 42;
    S9S_VERIFY(client.getDatabases());
    
    payload = client.lastPayload();
    if (isVerbose())
        printDebug(payload);

    //S9S_COMPARE(payload.size(), 6);
    S9S_COMPARE(payload["cluster_id"].toInt(), 42);
    S9S_COMPARE(payload["with_databases"].toBoolean(), true);
    S9S_COMPARE(payload["operation"].toString(), "getClusterInfo");

    return true;
}

bool
UtS9sRpcClient::testGetTree()
{
    S9sOptions         *options = S9sOptions::instance();
    S9sRpcClientTester  client;
    S9sVariantMap       payload;
    
    
    options->addExtraArgument("/myPath");
    options->m_options["refresh"] = true;

    S9S_VERIFY(client.getTree(true));

    payload = client.lastPayload();
    if (isVerbose())
        printDebug(payload);

    //S9S_COMPARE(payload.size(), 6);
    S9S_COMPARE(payload["with_dot_dot"].toBoolean(), true);
    S9S_COMPARE(payload["refresh_now"].toBoolean(), true);
    S9S_COMPARE(payload["path"].toString(), "/myPath");
    S9S_COMPARE(payload["operation"].toString(), "getTree");

    return true;
}

bool
UtS9sRpcClient::testGetClusterConfig()
{
    S9sOptions         *options = S9sOptions::instance();
    S9sRpcClientTester  client;
    S9sVariantMap       payload;
    
    options->m_options["cluster_id"] = 42;
    S9S_VERIFY(client.getClusterConfig());
    
    payload = client.lastPayload();
    if (isVerbose())
        printDebug(payload);

    S9S_COMPARE(payload.size(), 5);
    S9S_COMPARE(payload["cluster_id"].toInt(), 42);
    S9S_COMPARE(payload["operation"].toString(), "getConfig");

    return true;
}

/**
 * Opens a listening TCP socket on a free loopback port.
 * \returns the socket, -1 on error; the port is stored in \p port.
 */
static int
listenOnFreePort(
        int &port)
{
    struct sockaddr_in addr;
    socklen_t          addrLength = sizeof(addr);
    int                fd = socket(AF_INET, SOCK_STREAM, 0);

    if (fd < 0)
        return -1;

    memset(&addr, 0, sizeof(addr));
    addr.sin_family      = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    addr.sin_port        = 0;

    if (bind(fd, (struct sockaddr *) &addr, sizeof(addr)) != 0 ||
            listen(fd, 4) != 0 ||
            getsockname(fd, (struct sockaddr *) &addr, &addrLength) != 0)
    {
        close(fd);
        return -1;
    }

    port = ntohs(addr.sin_port);
    return fd;
}

/**
 * \returns a loopback port nothing listens on (connect is refused).
 */
static int
closedPort()
{
    int port = 0;
    int fd   = listenOnFreePort(port);

    if (fd < 0)
        return -1;

    close(fd);
    return port;
}

/**
 * The connect falls back to the fallback port once when the first port
 * refuses the connection or does not speak TLS (an old controller answering
 * plain HTTP), and never without a fallback port.
 */
bool
UtS9sRpcClient::testConnectFallbackPort()
{
    int listenPort = 0;
    int listenFd   = listenOnFreePort(listenPort);
    int refused    = closedPort();

    S9S_VERIFY(listenFd >= 0);
    S9S_VERIFY(refused > 0);

    // Refused without a fallback port: fails, stays on the given port.
    {
        S9sRpcClient client("127.0.0.1", refused, "", false);

        S9S_VERIFY(!client.m_priv->connect(S9s::DenyRedirect));
        S9S_COMPARE(client.port(), refused);
    }

    // Refused with a fallback port: connects on the fallback port.
    {
        S9sRpcClient client("127.0.0.1", refused, "", false);

        client.setFallbackPort(listenPort);
        S9S_VERIFY(client.m_priv->connect(S9s::DenyRedirect));
        S9S_COMPARE(client.port(), listenPort);
        client.m_priv->close();
    }

    // The fallback is tried only once: the second failure is final.
    {
        S9sRpcClient client("127.0.0.1", refused, "", false);

        client.setFallbackPort(closedPort());
        S9S_VERIFY(!client.m_priv->connect(S9s::DenyRedirect));
        S9S_COMPARE(client.port(), refused);
    }

    close(listenFd);

    // A plain HTTP service where TLS is expected (pre 2.5.1 controller on
    // the default port): the handshake fails and the fallback port is tried.
    {
        int   httpPort = 0;
        int   httpFd   = listenOnFreePort(httpPort);
        pid_t child;

        S9S_VERIFY(httpFd >= 0);
        child = fork();
        if (child == 0)
        {
            int  connFd = accept(httpFd, NULL, NULL);
            char buffer[1024];
            const char *reply = "HTTP/1.0 400 Bad Request\r\n\r\n";

            if (connFd >= 0)
            {
                if (read(connFd, buffer, sizeof(buffer)) >= 0 &&
                        write(connFd, reply, strlen(reply)) >= 0)
                {
                    shutdown(connFd, SHUT_RDWR);
                }

                close(connFd);
            }

            _exit(0);
        }

        S9S_VERIFY(child > 0);
        close(httpFd);

        S9sRpcClient client("127.0.0.1", httpPort, "", true);
        S9sString    expected;

        client.setFallbackPort(refused);
        // Reap the server before any check: a failing check returns at once.
        const bool connected = client.m_priv->connect(S9s::DenyRedirect);
        kill(child, SIGKILL);
        waitpid(child, NULL, 0);

        S9S_VERIFY(!connected);

        expected.sprintf("Port %d:", refused);
        S9S_VERIFY(client.errorString().contains("SSL handshake failed."));
        S9S_VERIFY(client.errorString().contains(STR(expected)));
        S9S_COMPARE(client.port(), httpPort);
    }

    return true;
}

/**
 * When the original host fails on both ports (TLS failure on the first, the
 * fallback refused) the failover must not pick a cached entry of the original
 * host again, but the next controller.
 */
bool
UtS9sRpcClient::testConnectFailoverSkipsFailedHost()
{
    int   httpPort = 0;
    int   httpFd   = listenOnFreePort(httpPort);
    int   refused  = closedPort();
    pid_t child;

    S9S_VERIFY(httpFd >= 0);
    S9S_VERIFY(refused > 0);

    // Answers plain HTTP to every connection, so every TLS handshake fails.
    child = fork();
    if (child == 0)
    {
        for (;;)
        {
            int  connFd = accept(httpFd, NULL, NULL);
            char buffer[1024];
            const char *reply = "HTTP/1.0 400 Bad Request\r\n\r\n";

            if (connFd < 0)
                continue;

            if (read(connFd, buffer, sizeof(buffer)) >= 0 &&
                    write(connFd, reply, strlen(reply)) >= 0)
            {
                shutdown(connFd, SHUT_RDWR);
            }

            close(connFd);
        }
    }

    S9S_VERIFY(child > 0);
    close(httpFd);

    S9sRpcClient  client("127.0.0.1", httpPort, "", true);
    S9sVariantMap original, secondary;

    original["hostname"]  = "127.0.0.1";
    original["port"]      = httpPort;
    secondary["hostname"] = "127.0.0.2";
    secondary["port"]     = refused;

    client.m_priv->m_servers.clear();
    client.m_priv->m_servers << S9sController(original);
    client.m_priv->m_servers << S9sController(secondary);

    client.setFallbackPort(refused);
    // Reap the server before any check: a failing check returns at once.
    const bool connected = client.m_priv->connect(S9s::AllowRedirect);
    kill(child, SIGKILL);
    waitpid(child, NULL, 0);

    S9S_VERIFY(!connected);

    S9S_COMPARE(client.m_priv->m_hostName, "127.0.0.2");
    S9S_COMPARE(client.m_priv->m_port, refused);

    return true;
}

bool
UtS9sRpcClient::testPingController()
{
    //S9sOptions         *options = S9sOptions::instance();
    S9sRpcClientTester  client;
    S9sVariantMap       payload;
    
    S9S_VERIFY(client.pingController());
    
    payload = client.lastPayload();
    if (isVerbose())
        printDebug(payload);

    S9S_COMPARE(payload.size(), 3);
    S9S_COMPARE(payload["operation"].toString(), "ping");
    S9S_VERIFY(payload["request_created"].toString().startsWith("20"));

    return true;
}

bool
UtS9sRpcClient::testGetCpuInfo()
{
    S9sOptions         *options = S9sOptions::instance();
    S9sRpcClientTester  client;
    S9sVariantMap       payload;
    
    options->m_options["cluster_id"] = 42;
    S9S_VERIFY(client.getCpuInfo(42));
    
    payload = client.lastPayload();
    if (isVerbose())
        printDebug(payload);

    S9S_COMPARE(payload.size(), 4);
    S9S_COMPARE(payload["cluster_id"].toInt(), 42);
    S9S_COMPARE(payload["operation"].toString(), "getCpuPhysicalInfo");

    return true;
}

bool
UtS9sRpcClient::testGetCpuStats()
{
    S9sOptions         *options = S9sOptions::instance();
    S9sRpcClientTester  client;
    S9sVariantMap       payload;
    
    options->m_options["cluster_id"] = 42;
    S9S_VERIFY(client.getCpuStats(42));
    
    payload = client.lastPayload();
    if (isVerbose())
        printDebug(payload);

    S9S_COMPARE(payload.size(), 8);
    S9S_COMPARE(payload["cluster_id"].toInt(), 42);
    S9S_COMPARE(payload["operation"].toString(), "statByName");
    S9S_COMPARE(payload["name"].toString(), "cpustat");
    S9S_COMPARE(payload["with_hosts"].toBoolean(), true);

    return true;
}

bool
UtS9sRpcClient::testGetSqlStats()
{
    S9sOptions         *options = S9sOptions::instance();
    S9sRpcClientTester  client;
    S9sVariantMap       payload;
    
    options->m_options["cluster_id"] = 42;
    S9S_VERIFY(client.getSqlStats(42));
    
    payload = client.lastPayload();
    if (isVerbose())
        printDebug(payload);

    S9S_COMPARE(payload.size(), 8);
    S9S_COMPARE(payload["cluster_id"].toInt(), 42);
    S9S_COMPARE(payload["operation"].toString(), "statByName");
    S9S_COMPARE(payload["name"].toString(), "sqlstat");
    S9S_COMPARE(payload["with_hosts"].toBoolean(), true);

    return true;
}

bool
UtS9sRpcClient::testGetMemStats()
{
    S9sOptions         *options = S9sOptions::instance();
    S9sRpcClientTester  client;
    S9sVariantMap       payload;
    
    options->m_options["cluster_id"] = 42;
    S9S_VERIFY(client.getMemStats(42));
    
    payload = client.lastPayload();
    if (isVerbose())
        printDebug(payload);

    S9S_COMPARE(payload.size(), 8);
    S9S_COMPARE(payload["cluster_id"].toInt(), 42);
    S9S_COMPARE(payload["operation"].toString(), "statByName");
    S9S_COMPARE(payload["name"].toString(), "memorystat");
    S9S_COMPARE(payload["with_hosts"].toBoolean(), true);

    return true;
}

bool
UtS9sRpcClient::testGetMemoryStats()
{
    S9sOptions         *options = S9sOptions::instance();
    S9sRpcClientTester  client;
    S9sVariantMap       payload;
    
    options->m_options["cluster_id"] = 42;
    S9S_VERIFY(client.getMemoryStats(42));
    
    payload = client.lastPayload();
    if (isVerbose())
        printDebug(payload);

    S9S_COMPARE(payload.size(), 5);
    S9S_COMPARE(payload["cluster_id"].toInt(), 42);
    S9S_COMPARE(payload["operation"].toString(), "statByName");
    S9S_COMPARE(payload["name"].toString(), "memorystat");

    return true;
}

bool
UtS9sRpcClient::testGetRunningProcesses()
{
    S9sOptions         *options = S9sOptions::instance();
    S9sRpcClientTester  client;
    S9sVariantMap       payload;
    
    options->m_options["cluster_id"] = 42;
    S9S_VERIFY(client.getRunningProcesses());
    
    payload = client.lastPayload();
    if (isVerbose())
        printDebug(payload);

    S9S_COMPARE(payload.size(), 5);
    S9S_COMPARE(payload["cluster_id"].toInt(), 42);
    S9S_COMPARE(payload["operation"].toString(), "getRunningProcesses");

    return true;
}

bool
UtS9sRpcClient::testGetJobInstances()
{
    S9sOptions         *options = S9sOptions::instance();
    S9sRpcClientTester  client;
    S9sVariantMap       payload;
    
    options->m_options["cluster_id"] = 42;
    options->m_options["limit"] = 10;
    options->m_options["offset"] = 100;
    S9S_VERIFY(client.getJobInstances("clustername", 42));
    
    payload = client.lastPayload();
    if (isVerbose())
        printDebug(payload);

    S9S_COMPARE(payload.size(), 7);
    S9S_COMPARE(payload["cluster_id"].toInt(), 42);
    S9S_COMPARE(payload["operation"].toString(), "getJobInstances");
    S9S_COMPARE(payload["limit"].toInt(), 10);
    S9S_COMPARE(payload["offset"].toInt(), 100);

    return true;
}

bool
UtS9sRpcClient::testKillJobInstance()
{
    //S9sOptions         *options = S9sOptions::instance();
    S9sRpcClientTester  client;
    S9sVariantMap       payload;
    
    //options->m_options["cluster_id"] = 42;
    //options->m_options["limit"] = 10;
    //options->m_options["offset"] = 100;
    S9S_VERIFY(client.killJobInstance(142));
    
    payload = client.lastPayload();
    if (isVerbose())
        printDebug(payload);

    S9S_COMPARE(payload.size(), 5);
    S9S_COMPARE(payload["operation"].toString(), "killJobInstance");
    S9S_COMPARE(payload["signal"].toInt(), 15);
    S9S_COMPARE(payload["job_id"].toInt(), 142);

    return true;
}

bool
UtS9sRpcClient::testCloneJobInstance()
{
    //S9sOptions         *options = S9sOptions::instance();
    S9sRpcClientTester  client;
    S9sVariantMap       payload;
    
    //options->m_options["cluster_id"] = 42;
    //options->m_options["limit"] = 10;
    //options->m_options["offset"] = 100;
    S9S_VERIFY(client.cloneJobInstance(142));
    
    payload = client.lastPayload();
    if (isVerbose())
        printDebug(payload);

    S9S_COMPARE(payload.size(), 5);
    S9S_COMPARE(payload["operation"].toString(), "cloneJobInstance");
    S9S_COMPARE(payload["job_id"].toInt(), 142);

    return true;
}

bool
UtS9sRpcClient::testGetDbGrowth()
{
    S9sOptions         *options = S9sOptions::instance();
    S9sRpcClientTester  client;
    S9sVariantMap       payload;

    options->m_options["cluster_id"] = 42;
    S9S_VERIFY(client.getDbGrowth());

    payload = client.lastPayload();
    if (isVerbose())
        printDebug(payload);

    S9S_COMPARE(payload.size(), 5);
    S9S_COMPARE(payload["operation"].toString(), "getdbgrowth");
    S9S_COMPARE(payload["cluster_id"].toInt(), 42);

    return true;
}

bool
UtS9sRpcClient::testCreateContainer()
{
    S9sOptions         *options = S9sOptions::instance();
    S9sRpcClientTester  client;
    S9sVariantMap       payload;
    S9sVariantList      containerList;
    S9sVariantMap       properties;

    /*
     * Setting up the options.
     */
    options->appendVolumes("vol1:5:hdd;vol2:10:hdd");
    options->setServers("lxc://host01");
    options->setContainers("containername1;containername2");

    options->m_options["template"] = "templatename";
    options->m_options["image"] = "imagename";
    options->m_options["image_os_user"] = "username";
    options->m_options["cloud"] = "cloudname";
    options->m_options["subnet_id"] = "subnetname";
    options->m_options["vpc_id"] = "vpcname";

    /*
     * Calling the test function to emit a request.
     */
    S9S_VERIFY(client.createContainerWithJob());
    payload = client.lastPayload();
    if (isVerbose())
        printDebug(payload);

    /*
     * Checking the emitted request.
     */
    S9S_COMPARE(client.uri(0), "/v2/jobs/");
    S9S_COMPARE(payload["operation"].toString(), "createJobInstance");
    
    S9S_COMPARE(
            payload.valueByPath("/job/title").toString(),
            "Create Containers");

    S9S_COMPARE(
            payload.valueByPath("/job/job_spec/command").toString(),
            "create_containers");
    
    containerList = payload.valueByPath(JOB_DATA "containers").toVariantList();
    S9S_COMPARE(containerList.size(), 2);

    // Checking the properties of the first container.
    properties = containerList[0].toVariantMap();
    S9S_COMPARE(properties["class_name"], "CmonContainer");
    S9S_COMPARE(properties["alias"], "containername1");
    S9S_COMPARE(properties["image"], "imagename");
    S9S_COMPARE(properties["image_os_user"], "username");
    S9S_COMPARE(properties["parent_server"], "host01");
    S9S_COMPARE(properties["provider"], "cloudname");
    S9S_COMPARE(properties["template"], "templatename");
    S9S_COMPARE(properties["subnet"]["id"], "subnetname");
    S9S_COMPARE(properties["subnet"]["vpc_id"], "vpcname");
    
    S9S_COMPARE(properties["volumes"][0]["name"], "vol1");
    S9S_COMPARE(properties["volumes"][0]["size"], 5);
    S9S_COMPARE(properties["volumes"][0]["type"], "hdd");
    
    S9S_COMPARE(properties["volumes"][1]["name"], "vol2");
    S9S_COMPARE(properties["volumes"][1]["size"], 10);
    S9S_COMPARE(properties["volumes"][1]["type"], "hdd");
    
    // Checking the properties of the second container.
    properties = containerList[1].toVariantMap();
    S9S_COMPARE(properties["class_name"], "CmonContainer");
    S9S_COMPARE(properties["alias"], "containername2");
    S9S_COMPARE(properties["image"], "imagename");
    S9S_COMPARE(properties["image_os_user"], "username");
    S9S_COMPARE(properties["parent_server"], "host01");
    S9S_COMPARE(properties["provider"], "cloudname");
    S9S_COMPARE(properties["template"], "templatename");
    S9S_COMPARE(properties["subnet"]["id"], "subnetname");
    S9S_COMPARE(properties["subnet"]["vpc_id"], "vpcname");
    
    S9S_COMPARE(properties["volumes"][0]["name"], "vol1");
    S9S_COMPARE(properties["volumes"][0]["size"], 5);
    S9S_COMPARE(properties["volumes"][0]["type"], "hdd");
    
    S9S_COMPARE(properties["volumes"][1]["name"], "vol2");
    S9S_COMPARE(properties["volumes"][1]["size"], 10);
    S9S_COMPARE(properties["volumes"][1]["type"], "hdd");

    return true;
}

bool
UtS9sRpcClient::testDeleteContainer()
{
    S9sOptions         *options = S9sOptions::instance();
    S9sRpcClientTester  client;
    S9sVariantMap       payload, tmpMap;
    
    /*
     * Setting up the options.
     */
    options->setContainers("containername");
    
    /*
     * Calling the test function to emit a request.
     */
    S9S_VERIFY(client.deleteContainerWithJob());
    payload = client.lastPayload();
    if (isVerbose())
        printDebug(payload);

    /*
     * Checking the emitted request.
     */
    S9S_COMPARE(client.uri(0), "/v2/jobs/");
    S9S_COMPARE(payload["operation"].toString(), "createJobInstance");
    
    S9S_COMPARE(
            payload.valueByPath("/job/title").toString(),
            "Delete Container");

    S9S_COMPARE(
            payload.valueByPath("/job/job_spec/command").toString(),
            "delete_container");
    
    tmpMap =  payload.valueByPath(JOB_DATA "container").toVariantMap();
    S9S_COMPARE(tmpMap["class_name"], "CmonContainer");
    S9S_COMPARE(tmpMap["alias"], "containername");

    return true;
}

bool
UtS9sRpcClient::testStartContainer()
{
    S9sOptions         *options = S9sOptions::instance();
    S9sRpcClientTester  client;
    S9sVariantMap       payload, tmpMap;
    
    /*
     * Setting up the options.
     */
    options->setContainers("containername");
    S9S_VERIFY(client.startContainerWithJob());
    
    payload = client.lastPayload();
    if (isVerbose())
        printDebug(payload);

    S9S_COMPARE(client.uri(0), "/v2/jobs/");
    S9S_COMPARE(payload["operation"].toString(), "createJobInstance");
    
    S9S_COMPARE(
            payload.valueByPath("/job/title").toString(),
            "Start Container");

    S9S_COMPARE(
            payload.valueByPath("/job/job_spec/command").toString(),
            "start_container");
    
    tmpMap =  payload.valueByPath(JOB_DATA "container").toVariantMap();
    S9S_COMPARE(tmpMap["class_name"], "CmonContainer");
    S9S_COMPARE(tmpMap["alias"], "containername");

    return true;
}

bool
UtS9sRpcClient::testStopContainer()
{
    S9sOptions         *options = S9sOptions::instance();
    S9sRpcClientTester  client;
    S9sVariantMap       payload, tmpMap;
    
    /*
     * Setting up the options.
     */
    options->setContainers("containername");
    S9S_VERIFY(client.stopContainerWithJob());
    
    payload = client.lastPayload();
    if (isVerbose())
        printDebug(payload);

    S9S_COMPARE(client.uri(0), "/v2/jobs/");
    S9S_COMPARE(payload["operation"].toString(), "createJobInstance");
    
    S9S_COMPARE(
            payload.valueByPath("/job/title").toString(),
            "Stop Container");

    S9S_COMPARE(
            payload.valueByPath("/job/job_spec/command").toString(),
            "stop_container");
    
    tmpMap =  payload.valueByPath(JOB_DATA "container").toVariantMap();
    S9S_COMPARE(tmpMap["class_name"], "CmonContainer");
    S9S_COMPARE(tmpMap["alias"], "containername");

    return true;
}

bool
UtS9sRpcClient::testCreateCluster01()
{
    S9sOptions         *options = S9sOptions::instance();
    S9sRpcClientTester  client;
    S9sVariantMap       payload;
    
    options->m_options["cluster_type"]      = "galera";
    options->m_options["vendor"]            = "myvendor";
    options->m_options["provider_version"]  = "myversion";

    options->setNodes("NODE1:42;NODE2:42;NODE3:42");
    options->setContainers("NODE1;NODE2;NODE3");
    S9S_VERIFY(client.createCluster());
    
    payload = client.lastPayload();
    if (isVerbose())
        printDebug(payload);

    S9S_COMPARE(payload["operation"].toString(), "createJobInstance");

    S9S_COMPARE(
            payload.valueByPath("/job/title").toString(),
            "Create Galera Cluster");
    
    S9S_COMPARE(
            payload.valueByPath("/job/job_spec/command").toString(),
            "create_cluster");
   
    S9S_COMPARE(
            payload.valueByPath(JOB_DATA "cluster_type").toString(),
            "galera");
    
    S9S_COMPARE(
            payload.valueByPath(JOB_DATA "enable_uninstall").toBoolean(),
            false);
    
    S9S_COMPARE(
            payload.valueByPath(JOB_DATA "install_software").toBoolean(),
            true);
    
    S9S_COMPARE(
            payload.valueByPath(JOB_DATA "vendor").toString(),
            "myvendor");
    
    S9S_COMPARE(
            payload.valueByPath(JOB_DATA "version").toString(),
            "myversion");

    return true;
}

bool
UtS9sRpcClient::testCreateCluster02()
{
    S9sOptions         *options = S9sOptions::instance();
    S9sRpcClientTester  client;
    S9sVariantMap       payload;
    
    options->m_options["cluster_type"]      = "mysqlreplication";
    options->m_options["vendor"]            = "myvendor";
    options->m_options["provider_version"]  = "myversion";

    options->setNodes("NODE1:42;NODE2:42;NODE3:42");
    options->setContainers("NODE1;NODE2;NODE3");
    S9S_VERIFY(client.createCluster());
    
    payload = client.lastPayload();
    if (isVerbose())
        printDebug(payload);

    S9S_COMPARE(payload["operation"].toString(), "createJobInstance");

    S9S_COMPARE(
            payload.valueByPath("/job/title").toString(),
            "Create MySQL Replication Cluster");
    
    S9S_COMPARE(
            payload.valueByPath("/job/job_spec/command").toString(),
            "create_cluster");
   
    S9S_COMPARE(
            payload.valueByPath(JOB_DATA "cluster_type").toString(),
            "replication");
    
    S9S_COMPARE(
            payload.valueByPath(JOB_DATA "enable_uninstall").toBoolean(),
            false);
    
    S9S_COMPARE(
            payload.valueByPath(JOB_DATA "install_software").toBoolean(),
            true);
    
    S9S_COMPARE(
            payload.valueByPath(JOB_DATA "vendor").toString(),
            "myvendor");
    
    S9S_COMPARE(
            payload.valueByPath(JOB_DATA "version").toString(),
            "myversion");

    return true;
}

bool
UtS9sRpcClient::testCreateCluster03()
{
    S9sOptions         *options = S9sOptions::instance();
    S9sRpcClientTester  client;
    S9sVariantMap       payload;
    
    options->m_options["cluster_type"]      = "groupreplication";
    options->m_options["vendor"]            = "myvendor";
    options->m_options["provider_version"]  = "myversion";

    options->setNodes("NODE1:42;NODE2:42;NODE3:42");
    options->setContainers("NODE1;NODE2;NODE3");
    S9S_VERIFY(client.createCluster());

    payload = client.lastPayload();
    if (isVerbose())
        printDebug(payload);

    S9S_COMPARE(payload["operation"].toString(), "createJobInstance");

    S9S_COMPARE(
            payload.valueByPath("/job/title").toString(),
            "Create MySQL Group Replication Cluster");
    
    S9S_COMPARE(
            payload.valueByPath("/job/job_spec/command").toString(),
            "create_cluster");
   
    S9S_COMPARE(
            payload.valueByPath(JOB_DATA "cluster_type").toString(),
            "group_replication");
    
    S9S_COMPARE(
            payload.valueByPath(JOB_DATA "enable_uninstall").toBoolean(),
            false);
    
    S9S_COMPARE(
            payload.valueByPath(JOB_DATA "install_software").toBoolean(),
            true);
    
    S9S_COMPARE(
            payload.valueByPath(JOB_DATA "vendor").toString(),
            "myvendor");
    
    S9S_COMPARE(
            payload.valueByPath(JOB_DATA "version").toString(),
            "myversion");

    return true;
}

bool
UtS9sRpcClient::testCreateCluster04()
{
    S9sOptions         *options = S9sOptions::instance();
    S9sRpcClientTester  client;
    S9sVariantMap       payload;
    
    options->m_options["cluster_type"]      = "postgresql";
    //options->m_options["vendor"]            = "myvendor";
    options->m_options["provider_version"]  = "myversion";

    options->setNodes("NODE1:42;NODE2:42;NODE3:42");
    options->setContainers("NODE1;NODE2;NODE3");
    S9S_VERIFY(client.createCluster());
    
    payload = client.lastPayload();
    if (isVerbose())
        printDebug(payload);

    S9S_COMPARE(payload["operation"].toString(), "createJobInstance");

    S9S_COMPARE(
            payload.valueByPath("/job/title").toString(),
            "Creating PostgreSQL Cluster");
    
    S9S_COMPARE(
            payload.valueByPath("/job/job_spec/command").toString(),
            "create_cluster");
   
    S9S_COMPARE(
            payload.valueByPath(JOB_DATA "cluster_type").toString(),
            "postgresql_single");
    
    S9S_COMPARE(
            payload.valueByPath(JOB_DATA "enable_uninstall").toBoolean(),
            false);
    
    S9S_COMPARE(
            payload.valueByPath(JOB_DATA "install_software").toBoolean(),
            true);
    
    //S9S_COMPARE(
    //        payload.valueByPath(JOB_DATA "vendor").toString(),
    //        "myvendor");
    
    S9S_COMPARE(
            payload.valueByPath(JOB_DATA "version").toString(),
            "myversion");

    // Test hba_preset is passed when pghba_preset option is set.
    {
        options->m_options["pghba_preset"] = "my_hba_preset.conf";

        S9S_VERIFY(client.createCluster());
        payload = client.lastPayload();

        S9S_COMPARE(
                payload.valueByPath(
                    JOB_DATA "hba_preset").toString(),
                "my_hba_preset.conf");

        options->m_options.erase("pghba_preset");
    }

    // Test save_as_hba_preset and hba_preset_name are passed when set.
    {
        S9sVariantMap rule;
        S9sVariantList rules;

        rule["type"]     = "host";
        rule["database"] = "all";
        rule["user"]     = "save_preset_user";
        rule["address"]  = "192.0.2.0/24";
        rule["method"]   = "md5";
        rules << rule;
        options->m_options["pghba_rules"]        = rules;
        options->m_options["save_as_hba_preset"] = true;
        options->m_options["hba_preset_name"]    = "viafirma";

        S9S_VERIFY(client.createCluster());
        payload = client.lastPayload();

        S9S_COMPARE(
                payload.valueByPath(
                    JOB_DATA "save_as_hba_preset").toBoolean(),
                true);
        S9S_COMPARE(
                payload.valueByPath(
                    JOB_DATA "hba_preset_name").toString(),
                "viafirma");

        options->m_options.erase("pghba_rules");
        options->m_options.erase("save_as_hba_preset");
        options->m_options.erase("hba_preset_name");
    }

    // Test extra_hba_rules is passed when pghba_rules option is set.
    {
        S9S_VERIFY(options->appendPgHbaRules("host all viafirma 192.168.201.0/24 md5"));

        S9S_VERIFY(client.createCluster());
        payload = client.lastPayload();

        S9sVariantList hbaRules =
            payload.valueByPath(JOB_DATA "extra_hba_rules").toVariantList();
        S9S_COMPARE(hbaRules.size(), 1);
        S9sVariantMap firstRule = hbaRules[0].toVariantMap();
        S9S_COMPARE(firstRule["type"].toString(),    "host");
        S9S_COMPARE(firstRule["user"].toString(),    "viafirma");
        S9S_COMPARE(firstRule["address"].toString(), "192.168.201.0/24");
        S9S_COMPARE(firstRule["method"].toString(),  "md5");

        options->m_options.erase("pghba_rules");
    }

    return true;
}

bool
UtS9sRpcClient::testCreateCluster05()
{
    S9sOptions         *options = S9sOptions::instance();
    S9sRpcClientTester  client;
    S9sVariantMap       payload;
    
    options->m_options["cluster_type"]      = "mongodb";
    options->m_options["vendor"]            = "myvendor";
    options->m_options["provider_version"]  = "myversion";

    options->setNodes("NODE1:42;NODE2:42;NODE3:42");
    options->setContainers("NODE1;NODE2;NODE3");
    S9S_VERIFY(client.createCluster());
    
    payload = client.lastPayload();
    if (isVerbose())
        printDebug(payload);

    S9S_COMPARE(payload["operation"].toString(), "createJobInstance");

    S9S_COMPARE(
            payload.valueByPath("/job/title").toString(),
            "Create Mongo Cluster");
    
    S9S_COMPARE(
            payload.valueByPath("/job/job_spec/command").toString(),
            "create_cluster");
   
    S9S_COMPARE(
            payload.valueByPath(JOB_DATA "cluster_type").toString(),
            "mongodb");
    
    S9S_COMPARE(
            payload.valueByPath(JOB_DATA "enable_uninstall").toBoolean(),
            false);
    
    S9S_COMPARE(
            payload.valueByPath(JOB_DATA "install_software").toBoolean(),
            true);
    
    S9S_COMPARE(
            payload.valueByPath(JOB_DATA "vendor").toString(),
            "myvendor");
    
    // FIXME: MongoDb has a different "version" name.
    S9S_COMPARE(
            payload.valueByPath(JOB_DATA "mongodb_version").toString(),
            "myversion");

    return true;
}

bool
UtS9sRpcClient::testCreateCluster06()
{
    S9sOptions         *options = S9sOptions::instance();
    S9sRpcClientTester  client;
    S9sVariantMap       payload;
    
    options->m_options["cluster_type"]      = "ndbcluster";
    options->m_options["vendor"]            = "myvendor";
    options->m_options["provider_version"]  = "myversion";

    options->setNodes("NODE1:42;NODE2:42;NODE3:42");
    options->setContainers("NODE1;NODE2;NODE3");
    S9S_VERIFY(client.createCluster());
    
    payload = client.lastPayload();
    if (isVerbose())
        printDebug(payload);

    S9S_COMPARE(payload["operation"].toString(), "createJobInstance");

    S9S_COMPARE(
            payload.valueByPath("/job/title").toString(),
            "Create NDB Cluster");
    
    S9S_COMPARE(
            payload.valueByPath("/job/job_spec/command").toString(),
            "create_cluster");
   
    S9S_COMPARE(
            payload.valueByPath(JOB_DATA "cluster_type").toString(),
            "mysqlcluster");
    
    S9S_COMPARE(
            payload.valueByPath(JOB_DATA "enable_uninstall").toBoolean(),
            false);
    
    S9S_COMPARE(
            payload.valueByPath(JOB_DATA "install_software").toBoolean(),
            true);
    
    S9S_COMPARE(
            payload.valueByPath(JOB_DATA "vendor").toString(),
            "myvendor");
    
    S9S_COMPARE(
            payload.valueByPath(JOB_DATA "version").toString(),
            "myversion");

    return true;
}

bool
UtS9sRpcClient::testRegisterClickHouse()
{
    S9sOptions         *options = S9sOptions::instance();
    S9sRpcClientTester  client;
    S9sVariantMap       payload;

    options->m_options["cluster_type"]       = "clickhouse";
    options->m_options["cluster_name"]       = "ch_001";
    options->m_options["db_admin_user_name"] = "default";
    options->m_options["db_admin_password"]  = "secret";
    options->setNodes("NODE1:9440");

    S9S_VERIFY(client.registerCluster());

    payload = client.lastPayload();
    if (isVerbose())
        printDebug(payload);

    S9S_COMPARE(client.uri(0), "/v2/jobs/");
    S9S_COMPARE(payload["operation"].toString(), "createJobInstance");

    S9S_COMPARE(
            payload.valueByPath("/job/title").toString(),
            "Register ClickHouse Cluster");

    S9S_COMPARE(
            payload.valueByPath("/job/job_spec/command").toString(),
            "add_cluster");

    S9S_COMPARE(
            payload.valueByPath(JOB_DATA "cluster_type").toString(),
            "clickhouse");

    S9S_COMPARE(
            payload.valueByPath(JOB_DATA "type").toString(),
            "clickhouse");

    S9S_COMPARE(
            payload.valueByPath(JOB_DATA "cluster_name").toString(),
            "ch_001");

    S9S_COMPARE(
            payload.valueByPath(JOB_DATA "db_user").toString(),
            "default");

    S9S_COMPARE(
            payload.valueByPath(JOB_DATA "db_password").toString(),
            "secret");

    // Exactly one node was forwarded for topology discovery.
    S9S_COMPARE(
            payload.valueByPath(JOB_DATA "nodes").toVariantList().size(),
            1);

    return true;
}

/**
 * \returns A successful getVendors reply listing \a vendors (separated by
 *   semicolons), the way the controller answers it.
 */
static S9sVariantMap
vendorsReply(const char *vendors)
{
    S9sVariantMap  reply;
    S9sVariantList list = S9sString(vendors).split(";");

    reply["request_status"] = "Ok";
    reply["vendors"]        = list;

    return reply;
}

/**
 * Both Elastic distributions share the "elastic" cluster type, so the vendor
 * in the job data is what tells the controller which one to deploy; the job
 * title names the distribution the user asked for.
 */
bool
UtS9sRpcClient::testCreateElasticsearchVendor()
{
    const char *cases[][2] =
    {
        { "elasticsearch", "Creating Elasticsearch Cluster" },
        { "opensearch",    "Creating OpenSearch Cluster"    },
    };

    for (const auto &testCase : cases)
    {
        S9sOptions         *options = S9sOptions::instance();
        S9sRpcClientTester  client;
        S9sVariantMap       payload;

        options->m_options.clear();
        options->m_options["cluster_type"]     = "elastic";
        options->m_options["vendor"]           = testCase[0];
        options->m_options["provider_version"] = "2.19";
        options->setNodes("elastic://NODE1:9200;elastic://NODE2:9200");
        client.setCannedReply(
                "getVendors",
                vendorsReply("elasticsearch;opensearch"));

        S9S_VERIFY(client.createCluster());

        payload = client.lastPayload();
        if (isVerbose())
            printDebug(payload);

        S9S_COMPARE(payload["operation"].toString(), "createJobInstance");

        S9S_COMPARE(
                payload.valueByPath("/job/title").toString(),
                testCase[1]);

        S9S_COMPARE(
                payload.valueByPath("/job/job_spec/command").toString(),
                "create_cluster");

        S9S_COMPARE(
                payload.valueByPath(JOB_DATA "cluster_type").toString(),
                "elastic");

        S9S_COMPARE(
                payload.valueByPath(JOB_DATA "type").toString(),
                "elastic");

        S9S_COMPARE(
                payload.valueByPath(JOB_DATA "vendor").toString(),
                testCase[0]);
    }

    return true;
}

/**
 * Puts \a vendor into the user's configuration as if s9s.conf set it; an
 * empty string leaves both configuration files empty.
 */
static void
setConfigVendor(
        S9sConfigFile   &userConfig,
        S9sConfigFile   &systemConfig,
        const S9sString &vendor)
{
    S9sString content;

    userConfig   = S9sConfigFile();
    systemConfig = S9sConfigFile();
    if (vendor.empty())
        return;

    content.sprintf("vendor = %s\n", STR(vendor));
    userConfig.parse(STR(content));
}

/**
 * On registration the vendor is optional: when given with --vendor it is
 * forwarded verbatim so the controller can check it against the distribution
 * it detects, when omitted the job carries no vendor at all and the controller
 * relies on detection. A vendor set only in s9s.conf is meant for installing
 * new clusters, so registration ignores it. A vendor other than elasticsearch
 * or opensearch is refused, see testElasticVendorPrecheck.
 */
bool
UtS9sRpcClient::testRegisterElasticsearchVendor()
{
    // --vendor, s9s.conf vendor, title, vendor sent (empty: no key).
    const char *cases[][4] =
    {
        { "elasticsearch", "", "Register Elasticsearch Cluster", "elasticsearch" },
        { "opensearch",    "", "Register OpenSearch Cluster",    "opensearch"    },
        { "",              "", "Register Elasticsearch Cluster", ""              },
        { "", "opensearch",    "Register Elasticsearch Cluster", ""              },
        { "", "percona",       "Register Elasticsearch Cluster", ""              },
    };

    for (const auto &testCase : cases)
    {
        S9sOptions         *options = S9sOptions::instance();
        S9sRpcClientTester  client;
        S9sVariantMap       payload;
        S9sVariantMap       jobData;
        S9sString           vendor       = testCase[0];
        S9sString           configVendor = testCase[1];
        S9sString           sentVendor   = testCase[3];

        options->m_options.clear();
        setConfigVendor(
                options->m_userConfig, options->m_systemConfig, configVendor);
        options->m_options["cluster_type"]       = "elastic";
        options->m_options["db_admin_user_name"] = "admin";
        options->m_options["db_admin_password"]  = "secret";
        if (!vendor.empty())
            options->m_options["vendor"] = vendor;

        options->setNodes("elastic://NODE1:9200");
        client.setCannedReply(
                "getVendors",
                vendorsReply("elasticsearch;opensearch"));

        // The configured vendor must be visible, or the row proves nothing.
        if (!configVendor.empty())
        {
            S9S_VERIFY(!options->hasVendorOption());
            S9S_COMPARE(options->vendor(), configVendor);
        }

        S9S_VERIFY(client.registerCluster());

        payload = client.lastPayload();
        if (isVerbose())
            printDebug(payload);

        S9S_COMPARE(payload["operation"].toString(), "createJobInstance");

        S9S_COMPARE(
                payload.valueByPath("/job/title").toString(),
                testCase[2]);

        S9S_COMPARE(
                payload.valueByPath("/job/job_spec/command").toString(),
                "add_cluster");

        S9S_COMPARE(
                payload.valueByPath(JOB_DATA "cluster_type").toString(),
                "elastic");

        S9S_COMPARE(
                payload.valueByPath(JOB_DATA "type").toString(),
                "elastic");

        jobData = payload.valueByPath("/job/job_spec/job_data").toVariantMap();
        if (sentVendor.empty())
        {
            S9S_VERIFY(!jobData.contains("vendor"));
        } else {
            S9S_COMPARE(
                    payload.valueByPath(JOB_DATA "vendor").toString(),
                    sentVendor);
        }
    }

    setConfigVendor(
            S9sOptions::instance()->m_userConfig,
            S9sOptions::instance()->m_systemConfig, "");

    return true;
}

/**
 * \returns What S9sRpcClient::registerCluster() prints on the standard error
 *   for the current options; \a success receives its return value.
 */
static S9sString
registerClusterErrors(
        S9sRpcClientTester &client,
        bool               &success)
{
    S9sString    retval;
    FILE        *output = ::tmpfile();
    int          savedStderr;
    char         buffer[1024];

    ::fflush(stderr);
    savedStderr = ::dup(STDERR_FILENO);
    ::dup2(::fileno(output), STDERR_FILENO);

    success = client.registerCluster();

    ::fflush(stderr);
    ::dup2(savedStderr, STDERR_FILENO);
    ::close(savedStderr);

    ::rewind(output);
    while (::fgets(buffer, sizeof(buffer), output) != NULL)
        retval += buffer;

    ::fclose(output);
    return retval;
}

/**
 * The messages printed while registering an elastic cluster name the
 * distribution the vendor selects, and the certificate password hint is only
 * given for Elasticsearch: OpenSearch has no keystore password to supply.
 */
bool
UtS9sRpcClient::testRegisterElasticsearchMessages()
{
    // --vendor, s9s.conf vendor, the distribution the messages name.
    const char *cases[][3] =
    {
        { "elasticsearch", "",           "Elasticsearch" },
        { "",              "",           "Elasticsearch" },
        { "opensearch",    "",           "OpenSearch"    },
        { "",              "opensearch", "Elasticsearch" },
    };

    for (const auto &testCase : cases)
    {
        S9sOptions         *options = S9sOptions::instance();
        S9sRpcClientTester  client;
        S9sString           vendor       = testCase[0];
        S9sString           configVendor = testCase[1];
        S9sString           name         = testCase[2];
        S9sString           errors;
        S9sString           expected;
        bool                success;

        // A valid registration: only the certificate hints are printed.
        options->m_options.clear();
        setConfigVendor(
                options->m_userConfig, options->m_systemConfig, configVendor);
        options->m_options["cluster_type"]       = "elastic";
        options->m_options["db_admin_user_name"] = "admin";
        options->m_options["db_admin_password"]  = "secret";
        if (!vendor.empty())
            options->m_options["vendor"] = vendor;

        options->setNodes("elastic://NODE1:9200");
        client.setCannedReply(
                "getVendors",
                vendorsReply("elasticsearch;opensearch"));

        errors = registerClusterErrors(client, success);
        if (isVerbose())
            printf("%s", STR(errors));

        S9S_VERIFY(success);

        expected.sprintf(
                "Certificated password (--ssl-pass) is recommended for %s "
                "cluster import. Add node operation may fail without it.",
                STR(name));

        if (vendor == "opensearch")
        {
            S9S_VERIFY(!errors.contains("--ssl-pass"));
        } else {
            S9S_VERIFY(errors.contains(STR(expected)));
        }

        expected.sprintf(
                "It has not been specified the certificates folder to use "
                "for %s imported cluster (--move-certs-dir). Add node "
                "operation may fail without it.",
                STR(name));
        S9S_VERIFY(errors.contains(STR(expected)));

        // More than one node.
        options->setNodes("elastic://NODE1:9200;elastic://NODE2:9200");
        errors = registerClusterErrors(client, success);
        S9S_VERIFY(!success);

        expected.sprintf(
                "%s clusters requires only one cluster's node to discover "
                "topology", STR(name));
        S9S_VERIFY(errors.contains(STR(expected)));

        // No database user.
        options->setNodes("elastic://NODE1:9200");
        options->m_options.erase("db_admin_user_name");
        errors = registerClusterErrors(client, success);
        S9S_VERIFY(!success);

        expected.sprintf("Database user is required for %s cluster", STR(name));
        S9S_VERIFY(errors.contains(STR(expected)));

        // No database password.
        options->m_options["db_admin_user_name"] = "admin";
        options->m_options.erase("db_admin_password");
        errors = registerClusterErrors(client, success);
        S9S_VERIFY(!success);

        expected.sprintf(
                "Database password is required for %s cluster", STR(name));
        S9S_VERIFY(errors.contains(STR(expected)));
    }

    setConfigVendor(
            S9sOptions::instance()->m_userConfig,
            S9sOptions::instance()->m_systemConfig, "");

    return true;
}

/**
 * A controller older than 2.5.2 ignores the vendor of an elastic cluster and
 * deploys Elasticsearch whatever was asked for. Before sending a create or
 * register job for any other elastic vendor the client asks the controller
 * for the vendors it lists, and refuses, without sending the job, when the
 * vendor is missing or the question cannot be answered. Elasticsearch, no
 * --vendor and other cluster types never ask.
 *
 * Only --vendor counts for an elastic create, as for a register: a vendor set
 * in s9s.conf, such as percona for MySQL clusters, is neither checked nor
 * sent, so the controller deploys Elasticsearch. A create or register with an
 * explicit vendor other than elasticsearch or opensearch is refused by s9s
 * without asking, because the controller lists the vendors of all cluster
 * types together and would list percona. A create without any vendor, on the
 * command line or in s9s.conf, is refused earlier, before the builder runs.
 */
bool
UtS9sRpcClient::testElasticVendorPrecheck()
{
    enum Probe
    {
        NoProbe,
        Lists,
        Refuses,
        Fails,
        NotOk,
        Local
    };
    enum Command
    {
        Create,
        Register
    };

    struct Case
    {
            Command     command;
            const char *clusterType;
            const char *vendor;
            const char *configVendor;
            Probe       probe;
            const char *listed;
    };

    // clang-format off
    const Case cases[] =
    {
        { Create,   "elastic", "opensearch",    "",           Lists,
            "percona;elasticsearch;opensearch" },
        { Create,   "elastic", "opensearch",    "",           Refuses,
            "percona;elasticsearch" },
        { Create,   "elastic", "opensearch",    "",           Fails,    "" },
        { Create,   "elastic", "opensearch",    "",           NotOk,    "" },
        { Create,   "elastic", "",              "percona",    NoProbe,
            "percona;elasticsearch;opensearch" },
        { Create,   "elastic", "",              "opensearch", NoProbe,
            "elasticsearch;opensearch" },
        { Create,   "elastic", "percona",       "",           Local,
            "percona;elasticsearch;opensearch" },
        { Create,   "elastic", "elasticsearch", "",           NoProbe,  "" },
        { Create,   "galera",  "percona",       "",           NoProbe,  "" },
        { Register, "elastic", "opensearch",    "",           Lists,
            "elasticsearch;opensearch" },
        { Register, "elastic", "opensearch",    "",           Refuses,
            "elasticsearch" },
        { Register, "elastic", "opensearch",    "",           Fails,    "" },
        { Register, "elastic", "foo",           "",           Local,
            "elasticsearch;opensearch;foo" },
        { Register, "elastic", "percona",       "",           Local,
            "percona;elasticsearch;opensearch" },
        { Register, "elastic", "elasticsearch", "",           NoProbe,  "" },
        { Register, "elastic", "",              "opensearch", NoProbe,  "" },
    };
    // clang-format on

    for (const auto &testCase : cases)
    {
        S9sOptions        *options = S9sOptions::instance();
        S9sRpcClientTester client;
        S9sString          clusterType  = testCase.clusterType;
        S9sString          vendor       = testCase.vendor;
        S9sString          configVendor = testCase.configVendor;
        S9sString          error;
        S9sString          errors;
        S9sString          quoted;
        S9sVariantMap      probe;
        S9sVariantMap      notOk;
        bool               success;

        options->m_options.clear();
        options->setExitStatus(S9sOptions::ExitOk);
        setConfigVendor(
                options->m_userConfig,
                options->m_systemConfig,
                configVendor);
        options->m_options["cluster_type"]       = clusterType;
        options->m_options["provider_version"]   = "2.19";
        options->m_options["db_admin_user_name"] = "admin";
        options->m_options["db_admin_password"]  = "secret";
        if (!vendor.empty())
            options->m_options["vendor"] = vendor;

        if (clusterType == "elastic")
        {
            options->setNodes(
                    testCase.command == Create
                            ? "elastic://NODE1:9200;elastic://NODE2:9200"
                            : "elastic://NODE1:9200");
        }
        else
        {
            options->setNodes("NODE1:3306;NODE2:3306;NODE3:3306");
        }

        switch (testCase.probe)
        {
        case NoProbe:
        case Lists:
        case Refuses:
        case Local:
            client.setCannedReply("getVendors", vendorsReply(testCase.listed));
            break;

        case Fails:
            client.setCannedFailure("getVendors", "Connection refused.");
            break;

        case NotOk:
            notOk["request_status"] = "AccessDenied";
            notOk["error_string"]   = "Access denied.";
            client.setCannedReply("getVendors", notOk);
            break;
        }

        if (testCase.command == Create)
            success = client.createCluster();
        else
            errors = registerClusterErrors(client, success);

        error = client.errorString();

        // The certificate hints only make sense for a register that is
        // going ahead: a refused one prints none of them. A register that
        // is sent prints the hint, so the capture itself is known to work.
        if (testCase.command == Register)
        {
            S9S_COMPARE(errors.contains("--move-certs-dir"), success);
            if (!success)
                S9S_VERIFY(!errors.contains("--ssl-pass"));
        }
        if (isVerbose())
        {
            printf("%s/%s/%s: %s, '%s'\n",
                   STR(clusterType),
                   STR(vendor),
                   STR(configVendor),
                   success ? "sent" : "refused",
                   STR(error));
        }

        if (testCase.probe == NoProbe)
        {
            S9S_COMPARE(client.nRequests("getVendors"), 0);
            S9S_VERIFY(success);
            S9S_COMPARE(client.nRequests("createJobInstance"), 1);
            S9S_COMPARE(
                    client.lastPayload()
                            .valueByPath(JOB_DATA "vendor")
                            .toString(),
                    vendor);
            continue;
        }

        // Refused by s9s itself: the controller is never asked, no job is
        // sent, the error names the vendor and the two elastic vendors.
        if (testCase.probe == Local)
        {
            S9S_VERIFY(!success);
            S9S_COMPARE(client.nRequests("getVendors"), 0);
            S9S_COMPARE(client.nRequests("createJobInstance"), 0);
            quoted = "'" + vendor + "'";
            S9S_VERIFY(error.contains(STR(quoted)));
            S9S_VERIFY(error.contains("elasticsearch"));
            S9S_VERIFY(error.contains("opensearch"));
            client.setExitStatus();
            S9S_VERIFY(options->exitStatus() != S9sOptions::ExitOk);
            continue;
        }

        // The probe asks about the elastic cluster type on dbversions.
        S9S_COMPARE(client.nRequests("getVendors"), 1);
        S9S_COMPARE(client.uri(0u), "/v2/dbversions/");
        probe = client.request("getVendors");
        S9S_COMPARE(probe["cluster_type"].toString(), "elastic");

        if (testCase.probe == Lists)
        {
            S9S_VERIFY(success);
            S9S_COMPARE(client.nRequests("createJobInstance"), 1);
            S9S_COMPARE(
                    client.lastPayload()
                            .valueByPath(JOB_DATA "vendor")
                            .toString(),
                    vendor);
            continue;
        }

        // Refused: no job is sent, the error names the vendor and the
        // controller, and the exit status is a failure.
        S9S_VERIFY(!success);
        S9S_COMPARE(client.nRequests("createJobInstance"), 0);
        quoted = "'" + vendor + "'";
        S9S_VERIFY(error.contains(STR(quoted)));
        S9S_VERIFY(error.contains("controller"));

        if (testCase.probe == Refuses)
        {
            S9S_VERIFY(error.contains("does not list vendor"));
            if (vendor == "opensearch")
                S9S_VERIFY(error.contains("ClusterControl 2.5.2 or later"));
        }
        else if (testCase.probe == Fails)
        {
            S9S_VERIFY(error.contains("Connection refused."));
        }
        else
        {
            S9S_VERIFY(error.contains("Access denied."));
        }

        client.setExitStatus();
        S9S_VERIFY(options->exitStatus() != S9sOptions::ExitOk);
    }

    S9sOptions *options = S9sOptions::instance();

    options->setExitStatus(S9sOptions::ExitOk);
    setConfigVendor(options->m_userConfig, options->m_systemConfig, "");

    return true;
}

bool
UtS9sRpcClient::testAddShardClickHouse()
{
    S9sOptions         *options = S9sOptions::instance();
    S9sRpcClientTester  client;
    S9sVariantMap       payload;
    S9sVariantList      nodes;

    options->m_options.clear();
    options->m_options["cluster_id"] = 5;
    options->setNodes("clickhouse://10.0.2.11;clickhouse://10.0.2.12");

    S9S_VERIFY(client.addShard());

    payload = client.lastPayload();
    if (isVerbose())
        printDebug(payload);

    S9S_COMPARE(client.uri(0), "/v2/jobs/");
    S9S_COMPARE(payload["operation"].toString(), "createJobInstance");
    S9S_COMPARE(payload["cluster_id"], 5);
    S9S_COMPARE(
            payload.valueByPath("/job/title").toString(),
            "Add Shard to Cluster");
    S9S_COMPARE(
            payload.valueByPath("/job/job_spec/command").toString(),
            "add_shard");

    nodes = payload.valueByPath(JOB_DATA "nodes").toVariantList();
    S9S_COMPARE(nodes.size(), 2);
    S9S_COMPARE(nodes[0]["hostname"].toString(), "10.0.2.11");
    S9S_COMPARE(nodes[0]["class_name"].toString(), "CmonClickHouseHost");
    S9S_COMPARE(nodes[1]["hostname"].toString(), "10.0.2.12");

    S9S_VERIFY(payload.valueByPath(JOB_DATA "install_software").toBoolean());
    S9S_VERIFY(payload.valueByPath(JOB_DATA "disable_firewall").toBoolean());

    return true;
}

bool
UtS9sRpcClient::testRemoveShard()
{
    S9sOptions *options = S9sOptions::instance();

    // The tester never contacts a controller, so the cluster lookup answers with this reply.
    const auto setClusterReply = [](S9sRpcClientTester &client, int clusterId,
            const char *clusterName, const char *clusterType)
    {
        S9sVariantMap cluster;
        cluster["cluster_id"]   = clusterId;
        cluster["cluster_name"] = clusterName;
        cluster["cluster_type"] = clusterType;

        S9sVariantMap reply;
        reply["request_status"] = "Ok";
        reply["cluster"]        = cluster;
        client.setReplyFor("getClusterInfo", reply);
    };

    {
        S9sRpcClientTester client;
        options->m_options.clear();
        options->m_options["cluster_id"] = 5;
        options->m_options["shard_id"]   = 2;
        setClusterReply(client, 5, "ch", "CLICKHOUSE");

        S9S_VERIFY(client.removeShard());
        S9S_COMPARE(client.uri(0), "/v2/clusters/");
        S9S_COMPARE(client.uri(1), "/v2/jobs/");

        S9sVariantMap payload = client.lastPayload();
        S9S_COMPARE(payload["operation"].toString(), "createJobInstance");
        S9S_COMPARE(payload["cluster_id"], 5);
        S9S_COMPARE(payload.valueByPath("/job/title").toString(), "Remove Shard from Cluster");
        S9S_COMPARE(payload.valueByPath("/job/job_spec/command").toString(), "remove_shard");
        S9S_COMPARE(payload.valueByPath(JOB_DATA "shard_id"), 2);
        S9S_COMPARE(payload.valueByPath(JOB_DATA "drop_rows").toBoolean(), false);
        S9S_VERIFY(
                !payload.valueByPath(JOB_DATA "enable_uninstall").toBoolean());
    }

    {
        S9sRpcClientTester client;
        options->m_options.clear();
        options->m_options["cluster_id"] = 5;
        options->m_options["shard_id"]   = 2;
        options->m_options["uninstall"]  = true;
        setClusterReply(client, 5, "ch", "CLICKHOUSE");

        S9S_VERIFY(client.removeShard());
        S9sVariantMap payload = client.lastPayload();
        S9S_VERIFY(payload.valueByPath(JOB_DATA "enable_uninstall").isBoolean());
        S9S_VERIFY(payload.valueByPath(JOB_DATA "enable_uninstall").toBoolean());
    }

    {
        S9sRpcClientTester client;
        options->m_options.clear();
        options->m_options["cluster_id"] = 5;
        options->m_options["shard_id"]   = 2;
        options->m_options["drop_rows"]  = true;
        setClusterReply(client, 5, "ch", "CLICKHOUSE");

        S9S_VERIFY(client.removeShard());
        S9S_COMPARE(client.lastPayload().valueByPath(JOB_DATA "drop_rows").toBoolean(), true);
    }

    {
        S9sRpcClientTester client;
        options->m_options.clear();
        options->m_options["cluster_id"] = 5;
        options->m_options["shard_id"]   = 2;
        setClusterReply(client, 5, "galera", "GALERA");

        S9S_VERIFY(!client.removeShard());
        S9S_COMPARE(options->exitStatus(), S9sOptions::BadOptions);
        S9S_COMPARE(client.uri(1), "");
        S9S_VERIFY(!client.reply().isOk());
        S9S_COMPARE(client.errorString(),
                "The --remove-shard option is only supported for ClickHouse clusters.");
    }

    {
        S9sRpcClientTester client;
        options->m_options.clear();
        options->m_options["cluster_id"] = 5;
        options->m_options["shard_id"]   = 2;
        setClusterReply(client, 7, "other", "CLICKHOUSE");
        options->setExitStatus(S9sOptions::ExitOk);

        S9S_VERIFY(!client.removeShard());
        S9S_COMPARE(options->exitStatus(), S9sOptions::BadOptions);
        S9S_COMPARE(client.uri(1), "");
        S9S_VERIFY(!client.reply().isOk());
        S9S_COMPARE(client.errorString(),
                "The --remove-shard option needs the --cluster-id or "
                "--cluster-name of an existing cluster.");
    }

    {
        S9sRpcClientTester client;
        options->m_options.clear();
        options->m_options["cluster_name"] = "ch";
        options->m_options["shard_id"]     = 2;
        options->m_userConfig.parse("[global]\ndefault_cluster_id = 5\n");
        setClusterReply(client, 5, "other", "CLICKHOUSE");
        options->setExitStatus(S9sOptions::ExitOk);

        S9S_VERIFY(!client.removeShard());
        S9S_COMPARE(options->exitStatus(), S9sOptions::BadOptions);
        S9S_COMPARE(client.uri(1), "");
        S9S_COMPARE(client.errorString(),
                "The cluster 'ch' given by --cluster-name was not found, "
                "or default_cluster_id in s9s.conf selects another "
                "cluster; use --cluster-id.");
        options->m_userConfig.parse("");
    }

    {
        S9sRpcClientTester client;
        options->m_options.clear();
        options->m_options["shard_id"] = 2;
        options->m_userConfig.parse("[global]\ndefault_cluster_id = 5\n");
        setClusterReply(client, 5, "ch", "CLICKHOUSE");

        S9S_VERIFY(client.removeShard());
        S9S_COMPARE(client.uri(1), "/v2/jobs/");
        S9S_COMPARE(client.lastPayload().valueByPath(JOB_DATA "shard_id"), 2);
        options->m_userConfig.parse("");
    }

    options->setExitStatus(S9sOptions::ExitOk);
    return true;
}

/**
 * This function tests that dropCluster() creates the same remove_cluster job
 * with and without --uninstall: the software is removed by a job of its own
 * that runs before it, so the drop job never asks for it.
 */
bool
UtS9sRpcClient::testDropCluster()
{
    S9sOptions *options = S9sOptions::instance();

    {
        S9sRpcClientTester client;
        options->m_options.clear();
        options->m_options["cluster_id"] = 7;

        S9S_VERIFY(client.dropCluster());
        S9S_COMPARE(client.uri(0), "/v2/jobs/");

        S9sVariantMap payload = client.lastPayload();
        S9S_COMPARE(payload["operation"].toString(), "createJobInstance");
        S9S_COMPARE(
                payload.valueByPath("/job/job_spec/command").toString(),
                "remove_cluster");
        S9S_COMPARE(payload.valueByPath(JOB_DATA "clusterid"), 7);

        S9sVariantMap jobData
                = payload.valueByPath("/job/job_spec/job_data").toVariantMap();
        S9S_VERIFY(jobData.contains("clusterid"));
        S9S_VERIFY(!jobData.contains("enable_uninstall"));
        S9S_VERIFY(!jobData.contains("force"));
    }

    {
        S9sRpcClientTester client;
        options->m_options.clear();
        options->m_options["cluster_id"] = 7;
        options->m_options["uninstall"]  = true;

        S9S_VERIFY(client.dropCluster());

        S9sVariantMap payload = client.lastPayload();
        S9S_COMPARE(
                payload.valueByPath("/job/job_spec/command").toString(),
                "remove_cluster");
        S9S_COMPARE(payload.valueByPath(JOB_DATA "clusterid"), 7);

        S9sVariantMap jobData
                = payload.valueByPath("/job/job_spec/job_data").toVariantMap();
        S9S_VERIFY(jobData.contains("clusterid"));
        S9S_VERIFY(!jobData.contains("enable_uninstall"));
    }

    // The drop job carries --force as it always did (composeJobData()),
    // whether or not --uninstall is given.
    {
        S9sRpcClientTester client;
        options->m_options.clear();
        options->m_options["cluster_id"] = 7;
        options->m_options["uninstall"]  = true;
        options->m_options["force"]      = true;

        S9S_VERIFY(client.dropCluster());

        S9sVariantMap payload = client.lastPayload();
        S9S_COMPARE(
                payload.valueByPath("/job/job_spec/command").toString(),
                "remove_cluster");

        S9sVariantMap jobData
                = payload.valueByPath("/job/job_spec/job_data").toVariantMap();
        S9S_VERIFY(jobData.contains("clusterid"));
        S9S_VERIFY(jobData["force"].isBoolean());
        S9S_VERIFY(jobData["force"].toBoolean());
    }

    options->m_options.clear();
    return true;
}

/**
 * \returns The commands of the jobs \a requests create and the operations of
 *   the other requests, in the order they were sent, joined with spaces.
 */
static S9sString
requestSequence(const S9sVariantList &requests)
{
    S9sString retval;

    for (uint idx = 0u; idx < requests.size(); ++idx)
    {
        S9sVariantMap request = requests[idx].toVariantMap();
        S9sString     command;

        command = request.valueByPath("/job/job_spec/command").toString();
        if (!retval.empty())
            retval += " ";

        retval += command.empty() ? request["operation"].toString() : command;
    }

    return retval;
}

/**
 * \returns A getJobInstance reply for job \a jobId in \a status.
 */
static S9sVariantMap
jobReply(const S9sString &status, const int jobId = 42)
{
    S9sVariantMap reply;
    S9sVariantMap job;

    job["job_id"]           = jobId;
    job["status"]           = status;
    reply["request_status"] = "Ok";
    reply["job"]            = job;

    return reply;
}

/**
 * This function tests that "s9s cluster --drop --uninstall" first creates the
 * uninstall_cluster_software job on the cluster, waits for it to end even
 * without --wait, and creates the remove_cluster job only when the first job
 * FINISHED. Any other outcome leaves the cluster managed and fails the
 * command. Without --uninstall the drop is what it always was.
 */
bool
UtS9sRpcClient::testDropClusterUninstallFirst()
{
    S9sOptions   *options = S9sOptions::instance();
    S9sVariantMap created = jobReply("DEFINED");

    // Without --uninstall: only the drop job, nothing to wait for.
    {
        S9sRpcClientTester client;
        S9sBusinessLogic   logic;

        options->m_options.clear();
        options->m_options["cluster_id"] = 7;
        options->setExitStatus(S9sOptions::ExitOk);
        client.setReplyFor("createJobInstance", created);
        client.setReplyFor("getJobInstance", jobReply("FINISHED"));

        logic.executeDropCluster(client, 7);
        S9S_COMPARE(requestSequence(client.requests()), "remove_cluster");
        S9S_COMPARE(options->exitStatus(), S9sOptions::ExitOk);
    }

    // The software is removed: the uninstall job runs on the cluster itself
    // with no job data, the drop job follows once it FINISHED.
    {
        S9sRpcClientTester client;
        S9sBusinessLogic   logic;
        S9sVariantMap      first;

        options->m_options.clear();
        options->m_options["cluster_id"] = 7;
        options->m_options["uninstall"]  = true;
        options->setExitStatus(S9sOptions::ExitOk);
        client.setReplyFor("createJobInstance", created);
        client.setReplyFor("getJobInstance", jobReply("FINISHED"));

        logic.executeDropCluster(client, 7);
        S9S_COMPARE(
                requestSequence(client.requests()),
                "uninstall_cluster_software getJobInstance remove_cluster");

        first = client.requests()[0].toVariantMap();
        S9S_COMPARE(first["operation"].toString(), "createJobInstance");
        S9S_COMPARE(first["cluster_id"], 7);
        S9S_VERIFY(first.valueByPath("/job/job_spec/job_data")
                           .toVariantMap()
                           .empty());

        S9S_COMPARE(client.requests()[1].toVariantMap().at("job_id"), 42);
        S9S_VERIFY(!client.lastPayload()
                            .valueByPath(JOB_DATA "enable_uninstall")
                            .isBoolean());
        S9S_COMPARE(client.lastPayload().valueByPath(JOB_DATA "clusterid"), 7);
        S9S_COMPARE(options->exitStatus(), S9sOptions::ExitOk);
    }

    // --force reaches the uninstall job as its force option, the consent the
    // controller needs before it deletes anything; the drop job carries it as
    // it always did.
    {
        S9sRpcClientTester client;
        S9sBusinessLogic   logic;
        S9sVariantMap      first;
        S9sVariantMap      dropJobData;

        options->m_options.clear();
        options->m_options["cluster_id"] = 7;
        options->m_options["uninstall"]  = true;
        options->m_options["force"]      = true;
        options->setExitStatus(S9sOptions::ExitOk);
        client.setReplyFor("createJobInstance", created);
        client.setReplyFor("getJobInstance", jobReply("FINISHED"));

        logic.executeDropCluster(client, 7);
        S9S_COMPARE(
                requestSequence(client.requests()),
                "uninstall_cluster_software getJobInstance remove_cluster");

        first = client.requests()[0].toVariantMap();
        S9S_COMPARE(
                first.valueByPath("/job/job_spec/command").toString(),
                "uninstall_cluster_software");
        S9S_VERIFY(first.valueByPath(JOB_DATA "force").isBoolean());
        S9S_VERIFY(first.valueByPath(JOB_DATA "force").toBoolean());
        S9S_COMPARE(first["cluster_id"], 7);

        dropJobData = client.lastPayload()
                              .valueByPath("/job/job_spec/job_data")
                              .toVariantMap();
        S9S_VERIFY(dropJobData.contains("clusterid"));
        S9S_VERIFY(dropJobData["force"].toBoolean());
        S9S_COMPARE(options->exitStatus(), S9sOptions::ExitOk);
    }

    // A job that is still running is waited for, not taken for an end.
    {
        S9sRpcClientTester client;
        S9sBusinessLogic   logic;

        options->m_options.clear();
        options->m_options["cluster_id"] = 7;
        options->m_options["uninstall"]  = true;
        options->setExitStatus(S9sOptions::ExitOk);
        client.setReplyFor("createJobInstance", created);
        client.setReplyFor("getJobInstance", jobReply("RUNNING"));
        client.setOnRequest(
                [&client](const S9sString &)
                {
                    if (client.nRequests("getJobInstance") == 2)
                        client.setCannedReply(
                                "getJobInstance",
                                jobReply("FINISHED"));
                });

        logic.executeDropCluster(client, 7);
        S9S_COMPARE(
                requestSequence(client.requests()),
                "uninstall_cluster_software getJobInstance getJobInstance "
                "remove_cluster");
    }

    // With --wait both jobs are followed and the drop still waits for the
    // first one to end.
    {
        S9sRpcClientTester client;
        S9sBusinessLogic   logic;
        S9sString          sequence;

        options->m_options.clear();
        options->m_options["cluster_id"] = 7;
        options->m_options["uninstall"]  = true;
        options->m_options["wait"]       = true;
        options->setExitStatus(S9sOptions::ExitOk);
        client.setReplyFor("createJobInstance", created);
        client.setReplyFor("getJobInstance", jobReply("FINISHED"));

        logic.executeDropCluster(client, 7);
        sequence = requestSequence(client.requests());
        S9S_VERIFY(sequence.startsWith(
                "uninstall_cluster_software getJobInstance"));
        S9S_VERIFY(sequence.find("remove_cluster") != std::string::npos);
        S9S_COMPARE(options->exitStatus(), S9sOptions::ExitOk);
    }

    // The first job FAILED or was ABORTED: no drop job, the command fails.
    for (const char *status : { "FAILED", "ABORTED" })
    {
        S9sRpcClientTester client;
        S9sBusinessLogic   logic;

        options->m_options.clear();
        options->m_options["cluster_id"] = 7;
        options->m_options["uninstall"]  = true;
        options->setExitStatus(S9sOptions::ExitOk);
        client.setReplyFor("createJobInstance", created);
        client.setReplyFor("getJobInstance", jobReply(status));

        logic.executeDropCluster(client, 7);
        S9S_COMPARE(
                requestSequence(client.requests()),
                "uninstall_cluster_software getJobInstance");
        S9S_COMPARE(options->exitStatus(), S9sOptions::JobFailed);
    }

    // The controller rejects the first job, e.g. it does not know the
    // command, or cannot be reached: no drop job, the command fails.
    for (int rejected = 0; rejected < 2; ++rejected)
    {
        S9sRpcClientTester client;
        S9sBusinessLogic   logic;
        S9sVariantMap      refused;

        options->m_options.clear();
        options->m_options["cluster_id"] = 7;
        options->m_options["uninstall"]  = true;
        options->setExitStatus(S9sOptions::ExitOk);

        refused["request_status"] = "InvalidRequest";
        refused["error_string"]   = "Unknown command.";
        if (rejected == 0)
            client.setReplyFor("createJobInstance", refused);
        else
            client.setCannedFailure("createJobInstance", "Connection refused.");

        client.setReplyFor("getJobInstance", jobReply("FINISHED"));

        logic.executeDropCluster(client, 7);
        S9S_COMPARE(
                requestSequence(client.requests()),
                "uninstall_cluster_software");
        S9S_COMPARE(options->exitStatus(), S9sOptions::Failed);
    }

    options->m_options.clear();
    options->setExitStatus(S9sOptions::ExitOk);
    return true;
}

/**
 * \returns Everything written to \a file, which is closed.
 */
static S9sString
contentOf(FILE *file)
{
    S9sString retval;
    char      buffer[1024];

    ::rewind(file);
    while (::fgets(buffer, sizeof(buffer), file) != NULL)
        retval += buffer;

    ::fclose(file);
    return retval;
}

/**
 * Runs S9sBusinessLogic::executeDropCluster() for \a clusterId and returns
 * what it printed on the standard output in \a out and on the standard error
 * in \a err.
 */
static void
executeDropClusterPrinting(
        S9sRpcClientTester &client,
        const int           clusterId,
        S9sString          &out,
        S9sString          &err)
{
    S9sBusinessLogic logic;
    FILE            *outFile = ::tmpfile();
    FILE            *errFile = ::tmpfile();
    int              savedStdout;
    int              savedStderr;

    ::fflush(stdout);
    ::fflush(stderr);
    savedStdout = ::dup(STDOUT_FILENO);
    savedStderr = ::dup(STDERR_FILENO);
    ::dup2(::fileno(outFile), STDOUT_FILENO);
    ::dup2(::fileno(errFile), STDERR_FILENO);

    logic.executeDropCluster(client, clusterId);

    ::fflush(stdout);
    ::fflush(stderr);
    ::dup2(savedStdout, STDOUT_FILENO);
    ::dup2(savedStderr, STDERR_FILENO);
    ::close(savedStdout);
    ::close(savedStderr);

    out = contentOf(outFile);
    err = contentOf(errFile);
}

/**
 * A controller for the drop tests that tells the jobs apart: the first job
 * created gets ID 42, the second 43, and every getJobInstance for a job gets
 * the next status listed for that job in statuses, the last one repeating.
 * Besides the job statuses a listed status can be "ERROR" (a reply with an
 * error), "CONNERR" (an error reply after which the exit status is the one a
 * failed connection sets, as S9sRpcClient::doExecuteRequest() does), "AUTH"
 * (the session expired) or "NOJOB" (an Ok reply without the job). A job with
 * no status listed is not known to the controller. The job created as number
 * refusedCreate (counted from 0) is refused for lack of access, and the one
 * created as number jobLessCreate gets an Ok reply without a job.
 */
class FakeJobController
{
    public:
        explicit FakeJobController(S9sRpcClientTester &client)
            : refusedCreate(-1)
            , jobLessCreate(-1)
            , m_client(client)
            , m_nCreated(0)
        {
            m_client.setOnRequest([this](const S9sString &) { answer(); });
        }

        std::map<int, std::vector<S9sString>> statuses;
        int                                   refusedCreate;
        int                                   jobLessCreate;

    private:
        void answer()
        {
            S9sVariantMap request   = m_client.lastPayload();
            S9sString     operation = request["operation"].toString();
            S9sVariantMap reply;
            S9sString     status;
            int           jobId;

            if (operation == "createJobInstance")
            {
                if (m_nCreated == refusedCreate)
                {
                    reply["request_status"] = "AccessDenied";
                    reply["error_string"]   = "Access denied.";
                    m_client.setCannedReply(operation, reply);
                    ++m_nCreated;
                    return;
                }

                if (m_nCreated == jobLessCreate)
                {
                    reply["request_status"] = "Ok";
                    m_client.setCannedReply(operation, reply);
                    ++m_nCreated;
                    return;
                }

                m_client.setCannedReply(
                        operation,
                        jobReply("DEFINED", 42 + m_nCreated++));

                return;
            }

            if (operation != "getJobInstance")
                return;

            jobId = request["job_id"].toInt();
            if (statuses[jobId].empty())
            {
                reply["request_status"] = "ObjectNotFound";
                m_client.setCannedReply(operation, reply);
                return;
            }

            status = statuses[jobId][std::min(
                    m_nPolls[jobId]++,
                    (int)statuses[jobId].size() - 1)];

            if (status == "ERROR" || status == "CONNERR")
            {
                reply["request_status"] = "UnknownError";
                reply["error_string"]   = "Connection lost.";
                if (status == "CONNERR")
                    S9sOptions::instance()->setExitStatus(
                            S9sOptions::ConnectionError);
            }
            else if (status == "AUTH")
            {
                reply["request_status"] = "AuthRequired";
            }
            else if (status == "NOJOB")
            {
                reply["request_status"] = "Ok";
            }
            else
            {
                reply = jobReply(status, jobId);
            }

            m_client.setCannedReply(operation, reply);
        }

        S9sRpcClientTester &m_client;
        int                 m_nCreated;
        std::map<int, int>  m_nPolls;
};

/**
 * \returns The number of getJobInstance requests for \a jobId in \a requests
 *   sent after the first request creating a job with \a command.
 */
static int
pollsAfter(
        const S9sVariantList &requests,
        const S9sString      &command,
        const int             jobId)
{
    bool created = false;
    int  retval  = 0;

    for (uint idx = 0u; idx < requests.size(); ++idx)
    {
        S9sVariantMap request = requests[idx].toVariantMap();

        if (request.valueByPath("/job/job_spec/command").toString() == command)
            created = true;
        else if (
                created && request["operation"].toString() == "getJobInstance"
                && request["job_id"].toInt() == jobId)
            ++retval;
    }

    return retval;
}

/**
 * Clears the options and sets those every "--drop --uninstall" test case
 * shares: cluster 7, --uninstall, --force and a zero exit status.
 */
void
UtS9sRpcClient::setDropUninstallOptions(S9sOptions *options)
{
    options->m_options.clear();
    options->m_userConfig            = S9sConfigFile();
    options->m_options["cluster_id"] = 7;
    options->m_options["uninstall"]  = true;
    options->m_options["force"]      = true;
    options->setExitStatus(S9sOptions::ExitOk);
}

/**
 * This function tests that "s9s cluster --drop --uninstall" refuses, before
 * it sends any request, the options that would let the uninstall job and the
 * drop job reach different clusters, or let the uninstall job run when no
 * drop can follow it: no --cluster-id (a --cluster-name, or only a default
 * cluster in the configuration), a --cluster-name next to --cluster-id,
 * --schedule, --recurrence and --dry (the uninstall job has no dry run, so it
 * would delete the software while the drop job only pretends).
 */
bool
UtS9sRpcClient::testDropClusterUninstallRefused()
{
    S9sOptions *options = S9sOptions::instance();

    for (int variant = 0; variant < 6; ++variant)
    {
        S9sRpcClientTester client;
        S9sString          out, err;
        const char        *named = "--cluster-id";

        setDropUninstallOptions(options);
        client.setReplyFor("createJobInstance", jobReply("DEFINED"));
        client.setReplyFor("getJobInstance", jobReply("FINISHED"));

        switch (variant)
        {
        case 0:
            options->m_options.erase("cluster_id");
            options->m_options["cluster_name"] = "es1";
            break;

        case 1:
            options->m_options.erase("cluster_id");
            S9S_VERIFY(options->m_userConfig.parse("default_cluster_id = 3\n"));
            S9S_COMPARE(options->clusterId(), 3);
            break;

        case 2:
            options->m_options["cluster_name"] = "es1";
            named                              = "--cluster-name";
            break;

        case 3:
            options->m_options["schedule"] = "2026-12-12T03:00:00.000Z";
            named                          = "--schedule";
            break;

        case 4:
            options->m_options["recurrence"] = "0 3 * * *";
            named                            = "--recurrence";
            break;

        case 5:
            options->m_options["dry"] = true;
            named                     = "--dry";
            break;

        default:
            S9S_VERIFY(false);
        }

        executeDropClusterPrinting(client, options->clusterId(), out, err);
        S9S_COMPARE(requestSequence(client.requests()), "");
        S9S_COMPARE(options->exitStatus(), S9sOptions::BadOptions);
        S9S_VERIFY(err.contains(named));
        S9S_VERIFY(err.contains("--uninstall"));
    }

    options->m_options.clear();
    options->m_userConfig = S9sConfigFile();
    options->setExitStatus(S9sOptions::ExitOk);
    return true;
}

/**
 * This function pins what a plain "s9s cluster --drop" does, so the checks
 * and the bookkeeping of --uninstall do not reach it: it sends its job with
 * only a --cluster-name, only a default cluster, or a --schedule, prints the
 * job ID alone in batch mode, and keeps the exit status the controller's
 * refusal maps to.
 */
bool
UtS9sRpcClient::testDropClusterPlainUnchanged()
{
    S9sOptions *options = S9sOptions::instance();

    for (int variant = 0; variant < 4; ++variant)
    {
        S9sRpcClientTester client;
        S9sString          out, err;
        S9sVariantMap      drop;

        options->m_options.clear();
        options->m_userConfig = S9sConfigFile();
        options->setExitStatus(S9sOptions::ExitOk);
        client.setReplyFor("createJobInstance", jobReply("DEFINED", 43));

        switch (variant)
        {
        case 0:
            options->m_options["cluster_name"] = "es1";
            break;

        case 1:
            S9S_VERIFY(options->m_userConfig.parse("default_cluster_id = 3\n"));
            break;

        case 2:
            options->m_options["cluster_id"] = 7;
            options->m_options["schedule"]   = "2026-12-12T03:00:00.000Z";
            break;

        case 3:
            options->m_options["cluster_id"] = 7;
            options->m_options["batch"]      = true;
            break;

        default:
            S9S_VERIFY(false);
        }

        executeDropClusterPrinting(client, options->clusterId(), out, err);
        S9S_COMPARE(requestSequence(client.requests()), "remove_cluster");
        S9S_COMPARE(options->exitStatus(), S9sOptions::ExitOk);

        drop = client.lastPayload();
        S9S_VERIFY(!drop.contains("cluster_id"));
        if (variant == 0)
        {
            S9S_COMPARE(
                    drop.valueByPath(JOB_DATA "cluster_name").toString(),
                    "es1");
            S9S_VERIFY(drop.valueByPath(JOB_DATA "clusterid").isInvalid());
        }
        else if (variant == 1)
        {
            S9S_VERIFY(drop.valueByPath(JOB_DATA "clusterid").isInvalid());
        }
        else if (variant == 2)
        {
            S9S_COMPARE(
                    drop.valueByPath("/job/scheduled").toString(),
                    "2026-12-12T03:00:00.000Z");
        }
        else
        {
            S9S_COMPARE(out, "43\n");
        }
    }

    // The controller refuses the drop: the exit status names why.
    {
        S9sRpcClientTester client;
        S9sString          out, err;
        S9sVariantMap      denied;

        options->m_options.clear();
        options->m_options["cluster_id"] = 7;
        options->setExitStatus(S9sOptions::ExitOk);
        denied["request_status"] = "AccessDenied";
        denied["error_string"]   = "Access denied.";
        client.setReplyFor("createJobInstance", denied);

        executeDropClusterPrinting(client, 7, out, err);
        S9S_COMPARE(requestSequence(client.requests()), "remove_cluster");
        S9S_COMPARE(options->exitStatus(), S9sOptions::AccessDenied);
    }

    options->m_options.clear();
    options->m_userConfig = S9sConfigFile();
    options->setExitStatus(S9sOptions::ExitOk);
    return true;
}

/**
 * This function tests how "s9s cluster --drop --uninstall" follows its two
 * jobs and what it reports: the uninstall job (ID 42) and the drop job (ID
 * 43) are told apart, an unknown outcome of the first is not reported as a
 * failure of it, an error the program recovered from does not fail the
 * command, the controller's reason for refusing a job keeps its exit status,
 * a drop reply without a job is a refusal, batch mode prints only the drop
 * job's ID, and with --wait the drop job's own end sets the exit status.
 */
bool
UtS9sRpcClient::testDropClusterUninstallOutcome()
{
    S9sOptions *options = S9sOptions::instance();

    // The state of the uninstall job can not be read: the replies are
    // errors, carry no job, or ask for a login that fails. Nothing is dropped
    // and the outcome is reported as unknown, not as a failed job.
    for (const char *poll : { "ERROR", "NOJOB", "AUTH" })
    {
        S9sRpcClientTester client;
        FakeJobController  controller(client);
        S9sString          out, err, sequence;

        setDropUninstallOptions(options);
        controller.statuses[42] = { poll, poll, poll, poll, "FINISHED" };

        executeDropClusterPrinting(client, 7, out, err);
        sequence = requestSequence(client.requests());
        S9S_VERIFY(sequence.find("remove_cluster") == std::string::npos);
        if (S9sString(poll) != "AUTH")
        {
            S9S_COMPARE(
                    sequence,
                    "uninstall_cluster_software getJobInstance "
                    "getJobInstance getJobInstance getJobInstance");
        }

        // The failed login sets its own exit status (no key is configured
        // here); the other failed reads leave the generic failure.
        S9S_COMPARE(
                options->exitStatus(),
                S9sString(poll) == "AUTH" ? S9sOptions::BadOptions
                                          : S9sOptions::Failed);
        S9S_VERIFY(err.contains("Could not read the state of job 42"));
        S9S_VERIFY(!err.contains("was not removed"));
    }

    // A poll fails, the next one sees the job FINISHED: the cluster is
    // dropped and the failed poll leaves no trace in the exit status.
    {
        S9sRpcClientTester client;
        FakeJobController  controller(client);
        S9sString          out, err;

        setDropUninstallOptions(options);
        controller.statuses[42] = { "CONNERR", "FINISHED" };

        executeDropClusterPrinting(client, 7, out, err);
        S9S_COMPARE(
                requestSequence(client.requests()),
                "uninstall_cluster_software getJobInstance getJobInstance "
                "remove_cluster");
        S9S_COMPARE(options->exitStatus(), S9sOptions::ExitOk);
    }

    // The controller refuses the uninstall job: the exit status says why, as
    // for any other job, and a reply without a job ID is a refusal too.
    for (int variant = 0; variant < 4; ++variant)
    {
        S9sRpcClientTester    client;
        S9sString             out, err;
        S9sVariantMap         refused;
        S9sOptions::ExitCodes expected;

        setDropUninstallOptions(options);
        switch (variant)
        {
        case 0:
            refused["request_status"] = "InvalidRequest";
            expected                  = S9sOptions::Failed;
            break;

        case 1:
            refused["request_status"] = "AccessDenied";
            expected                  = S9sOptions::AccessDenied;
            break;

        case 2:
            refused["request_status"] = "ClusterNotFound";
            expected                  = S9sOptions::NotFound;
            break;

        case 3:
            refused["request_status"] = "Ok";
            expected                  = S9sOptions::Failed;
            break;

        default:
            S9S_VERIFY(false);
            expected = S9sOptions::ExitOk;
        }

        client.setReplyFor("createJobInstance", refused);
        client.setReplyFor("getJobInstance", jobReply("FINISHED"));

        executeDropClusterPrinting(client, 7, out, err);
        S9S_COMPARE(
                requestSequence(client.requests()),
                "uninstall_cluster_software");
        S9S_COMPARE(options->exitStatus(), expected);
        S9S_VERIFY(err.contains("Cluster 7 was not dropped."));
    }

    // Batch mode prints the ID of the job that drops the cluster, and only
    // that, as a plain --drop does.
    {
        S9sRpcClientTester client;
        FakeJobController  controller(client);
        S9sString          out, err;

        setDropUninstallOptions(options);
        options->m_options["batch"] = true;
        controller.statuses[42]     = { "FINISHED" };

        executeDropClusterPrinting(client, 7, out, err);
        S9S_COMPARE(
                requestSequence(client.requests()),
                "uninstall_cluster_software getJobInstance remove_cluster");
        S9S_COMPARE(out, "43\n");
        S9S_COMPARE(options->exitStatus(), S9sOptions::ExitOk);
    }

    // With --print-json the output is one JSON document, the reply that
    // registered the drop job; when the uninstall job does not finish, there
    // is no document and the error names that job.
    for (const char *uninstallStatus : { "FAILED", "FINISHED" })
    {
        S9sRpcClientTester client;
        FakeJobController  controller(client);
        S9sString          out, err;
        bool               finished;
        int                nDocuments = 0;

        setDropUninstallOptions(options);
        options->m_options["print_json"] = true;
        controller.statuses[42]          = { uninstallStatus };
        finished = S9sString(uninstallStatus) == "FINISHED";

        executeDropClusterPrinting(client, 7, out, err);
        for (size_t at = out.find("request_status"); at != std::string::npos;
             at        = out.find("request_status", at + 1))
        {
            ++nDocuments;
        }

        S9S_COMPARE(nDocuments, finished ? 1 : 0);
        S9S_COMPARE(out.contains("43"), finished);
        S9S_VERIFY(!out.contains("42"));
        S9S_COMPARE(err.contains("See job 42."), !finished);
    }

    // Without --wait both jobs are named, and so is the wait between them.
    {
        S9sRpcClientTester client;
        FakeJobController  controller(client);
        S9sString          out, err;

        setDropUninstallOptions(options);
        controller.statuses[42] = { "FINISHED" };

        executeDropClusterPrinting(client, 7, out, err);
        S9S_VERIFY(out.contains("Job with ID 42 registered."));
        S9S_VERIFY(out.contains("Waiting for job 42"));
        S9S_VERIFY(out.contains("Job with ID 43 registered."));
    }

    // With --wait, the drop job is followed by its own ID and its end sets
    // the exit status, with and without --print-json.
    for (int json = 0; json < 2; ++json)
    {
        for (const char *dropStatus : { "FINISHED", "FAILED", "ABORTED" })
        {
            S9sRpcClientTester client;
            FakeJobController  controller(client);
            S9sString          out, err;

            setDropUninstallOptions(options);
            options->m_options["wait"] = true;
            if (json)
                options->m_options["print_json"] = true;

            controller.statuses[42] = { "FINISHED" };
            controller.statuses[43] = { dropStatus };

            executeDropClusterPrinting(client, 7, out, err);
            S9S_VERIFY(pollsAfter(client.requests(), "remove_cluster", 43) > 0);
            S9S_COMPARE(
                    options->exitStatus(),
                    S9sString(dropStatus) == "FINISHED"
                            ? S9sOptions::ExitOk
                            : S9sOptions::JobFailed);
        }
    }

    // With --wait the uninstall job was seen FINISHED; a lookup failing
    // after that does not take it back.
    for (int json = 0; json < 2; ++json)
    {
        S9sRpcClientTester client;
        FakeJobController  controller(client);
        S9sString          out, err;

        setDropUninstallOptions(options);
        options->m_options["wait"] = true;
        if (json)
            options->m_options["print_json"] = true;

        controller.statuses[42] = { "FINISHED", "ERROR" };
        controller.statuses[43] = { "FINISHED" };

        executeDropClusterPrinting(client, 7, out, err);
        S9S_VERIFY(
                requestSequence(client.requests()).contains("remove_cluster"));
        S9S_COMPARE(options->exitStatus(), S9sOptions::ExitOk);
    }

    // The software is gone but the drop job is refused: the command fails
    // and says how to drop the cluster now.
    {
        S9sRpcClientTester client;
        FakeJobController  controller(client);
        S9sString          out, err;

        setDropUninstallOptions(options);
        controller.statuses[42]  = { "FINISHED" };
        controller.refusedCreate = 1;

        executeDropClusterPrinting(client, 7, out, err);
        S9S_COMPARE(
                requestSequence(client.requests()),
                "uninstall_cluster_software getJobInstance remove_cluster");
        S9S_COMPARE(options->exitStatus(), S9sOptions::AccessDenied);
        S9S_VERIFY(err.contains("s9s cluster --drop --cluster-id=7"));
    }

    // The uninstall job FAILED: without --force the controller deletes no
    // data, so the error names --force as the remedy; with --force, or when
    // the job was ABORTED, it does not.
    for (int variant = 0; variant < 3; ++variant)
    {
        S9sRpcClientTester client;
        FakeJobController  controller(client);
        S9sString          out, err;

        setDropUninstallOptions(options);
        if (variant != 1)
            options->m_options.erase("force");

        controller.statuses[42] = { variant == 2 ? "ABORTED" : "FAILED" };

        executeDropClusterPrinting(client, 7, out, err);
        S9S_COMPARE(
                requestSequence(client.requests()),
                "uninstall_cluster_software getJobInstance");
        S9S_COMPARE(options->exitStatus(), S9sOptions::JobFailed);
        S9S_VERIFY(err.contains("See job 42."));
        S9S_COMPARE(err.contains("again with --force"), variant == 0);
    }

    // The drop job's reply is Ok but carries no job: nothing reports it as
    // created, batch and JSON output stay empty, and no job is followed.
    for (const char *mode : { "", "batch", "print_json", "wait" })
    {
        S9sRpcClientTester client;
        FakeJobController  controller(client);
        S9sString          out, err;

        setDropUninstallOptions(options);
        if (*mode)
            options->m_options[mode] = true;

        controller.statuses[42]  = { "FINISHED" };
        controller.jobLessCreate = 1;

        executeDropClusterPrinting(client, 7, out, err);
        S9S_COMPARE(
                requestSequence(client.requests()),
                "uninstall_cluster_software getJobInstance remove_cluster");
        S9S_COMPARE(options->exitStatus(), S9sOptions::Failed);
        S9S_VERIFY(err.contains("s9s cluster --drop --cluster-id=7"));
        if (S9sString(mode) == "batch" || S9sString(mode) == "print_json")
            S9S_COMPARE(out, "");
    }

    options->m_options.clear();
    options->setExitStatus(S9sOptions::ExitOk);
    return true;
}

/**
 * This function tests that an explicit --timeout reaches both jobs of
 * "s9s cluster --drop --uninstall", and neither job gets one without it.
 */
bool
UtS9sRpcClient::testDropClusterUninstallTimeout()
{
    S9sOptions *options = S9sOptions::instance();

    for (int withTimeout = 0; withTimeout < 2; ++withTimeout)
    {
        S9sRpcClientTester client;
        FakeJobController  controller(client);
        S9sString          out, err;
        S9sVariantMap      first;

        setDropUninstallOptions(options);
        if (withTimeout)
            options->m_options["timeout"] = 60;

        controller.statuses[42] = { "FINISHED" };

        executeDropClusterPrinting(client, 7, out, err);
        S9S_COMPARE(
                requestSequence(client.requests()),
                "uninstall_cluster_software getJobInstance remove_cluster");

        first = client.requests()[0].toVariantMap();
        if (withTimeout)
        {
            S9S_COMPARE(first.valueByPath(JOB_DATA "timeout"), 60);
            S9S_COMPARE(
                    client.lastPayload().valueByPath(JOB_DATA "timeout"),
                    60);
        }
        else
        {
            S9S_VERIFY(first.valueByPath(JOB_DATA "timeout").isInvalid());
            S9S_VERIFY(client.lastPayload()
                               .valueByPath(JOB_DATA "timeout")
                               .isInvalid());
        }
    }

    options->m_options.clear();
    options->setExitStatus(S9sOptions::ExitOk);
    return true;
}

/**
 * This function tests "s9s cluster --drop --uninstall" with --wait or --log
 * when the end of a job can not be read because every poll fails: an unknown
 * end of the drop job fails the command and names that job, keeping the exit
 * status a failed connection set; an unknown end of the uninstall job drops
 * nothing. A failed connection the wait for the drop job recovers from does
 * not fail the command once the job is seen FINISHED.
 */
bool
UtS9sRpcClient::testDropClusterUninstallUnreadableEnd()
{
    S9sOptions *options = S9sOptions::instance();

    // The drop job was created, but no poll of it succeeds.
    for (const char *follow : { "wait", "log", "json" })
    {
        for (const char *poll : { "ERROR", "CONNERR" })
        {
            S9sRpcClientTester client;
            FakeJobController  controller(client);
            S9sString          out, err, mode(follow);
            S9sVariantMap      failed;

            setDropUninstallOptions(options);
            options->m_options[mode == "log" ? "log" : "wait"] = true;
            if (mode == "json")
                options->m_options["print_json"] = true;

            controller.statuses[42] = { "FINISHED" };
            controller.statuses[43] = { poll };

            // --log reads the job through its log; it can not be read either.
            failed["request_status"] = "UnknownError";
            failed["error_string"]   = "Connection lost.";
            client.setReplyFor("getJobLog", failed);

            executeDropClusterPrinting(client, 7, out, err);
            S9S_VERIFY(requestSequence(client.requests())
                               .contains("remove_cluster"));
            S9S_COMPARE(
                    options->exitStatus(),
                    S9sString(poll) == "CONNERR" && mode != "log"
                            ? S9sOptions::ConnectionError
                            : S9sOptions::Failed);
            S9S_VERIFY(err.contains("Could not read how job 43"));
        }
    }

    // A poll of the drop job fails, the next one sees it FINISHED: the
    // cluster was dropped and the failed poll leaves no trace.
    for (int json = 0; json < 2; ++json)
    {
        S9sRpcClientTester client;
        FakeJobController  controller(client);
        S9sString          out, err;

        setDropUninstallOptions(options);
        options->m_options["wait"] = true;
        if (json)
            options->m_options["print_json"] = true;

        controller.statuses[42] = { "FINISHED" };
        controller.statuses[43] = { "CONNERR", "FINISHED" };

        executeDropClusterPrinting(client, 7, out, err);
        S9S_COMPARE(pollsAfter(client.requests(), "remove_cluster", 43), 2);
        S9S_COMPARE(options->exitStatus(), S9sOptions::ExitOk);
        S9S_VERIFY(!err.contains("Could not read how job 43"));
    }

    // The uninstall job's end can not be read: nothing is dropped.
    for (const char *follow : { "wait", "log" })
    {
        S9sRpcClientTester client;
        FakeJobController  controller(client);
        S9sString          out, err, sequence;
        S9sVariantMap      failed;

        setDropUninstallOptions(options);
        options->m_options[follow] = true;
        controller.statuses[42]    = { "ERROR" };

        failed["request_status"] = "UnknownError";
        failed["error_string"]   = "Connection lost.";
        client.setReplyFor("getJobLog", failed);

        executeDropClusterPrinting(client, 7, out, err);
        sequence = requestSequence(client.requests());
        S9S_VERIFY(sequence.find("remove_cluster") == std::string::npos);
        S9S_COMPARE(options->exitStatus(), S9sOptions::Failed);
        S9S_VERIFY(err.contains("Could not read the state of job 42"));
    }

    options->m_options.clear();
    options->setExitStatus(S9sOptions::ExitOk);
    return true;
}

bool
UtS9sRpcClient::testEditShard()
{
    S9sOptions *options = S9sOptions::instance();

    const auto setClusterReply = [](S9sRpcClientTester &client, int clusterId,
            const char *clusterName, const char *clusterType)
    {
        S9sVariantMap cluster;
        cluster["cluster_id"]   = clusterId;
        cluster["cluster_name"] = clusterName;
        cluster["cluster_type"] = clusterType;

        S9sVariantMap reply;
        reply["request_status"] = "Ok";
        reply["cluster"]        = cluster;
        client.setReplyFor("getClusterInfo", reply);
    };

    const int weights[] = { 0, 7, 1000 };

    for (int weight : weights)
    {
        S9sRpcClientTester client;
        options->m_options.clear();
        options->m_options["cluster_id"]   = 5;
        options->m_options["shard_id"]     = 2;
        options->m_options["shard_weight"] = weight;
        setClusterReply(client, 5, "ch", "CLICKHOUSE");

        S9S_VERIFY(client.editShard());
        S9S_COMPARE(client.uri(0), "/v2/clusters/");
        S9S_COMPARE(client.uri(1), "/v2/jobs/");

        S9sVariantMap  payload = client.lastPayload();
        S9sVariantList shards  =
            payload.valueByPath(JOB_DATA "shards").toVariantList();

        S9S_COMPARE(payload["operation"].toString(), "createJobInstance");
        S9S_COMPARE(payload["cluster_id"], 5);
        S9S_COMPARE(
                payload.valueByPath("/job/title").toString(),
                "Change Shard Weight");
        S9S_COMPARE(
                payload.valueByPath("/job/job_spec/command").toString(),
                "set_shard_weights");
        S9S_COMPARE(shards.size(), 1);
        S9S_VERIFY(shards[0]["shard_id"].isInt());
        S9S_VERIFY(shards[0]["weight"].isInt());
        S9S_COMPARE(shards[0]["shard_id"], 2);
        S9S_COMPARE(shards[0]["weight"], weight);
    }

    {
        S9sRpcClientTester client;
        options->m_options.clear();
        options->m_options["cluster_id"]   = 5;
        options->m_options["shard_id"]     = 2;
        options->m_options["shard_weight"] = 3;
        setClusterReply(client, 5, "galera", "GALERA");

        S9S_VERIFY(!client.editShard());
        S9S_COMPARE(options->exitStatus(), S9sOptions::BadOptions);
        S9S_COMPARE(client.uri(1), "");
        S9S_COMPARE(client.errorString(),
                "The --edit-shard option is only supported for ClickHouse clusters.");
    }

    {
        S9sRpcClientTester client;
        options->m_options.clear();
        options->m_options["cluster_id"]   = 5;
        options->m_options["shard_id"]     = 2;
        options->m_options["shard_weight"] = 3;
        setClusterReply(client, 7, "other", "CLICKHOUSE");
        options->setExitStatus(S9sOptions::ExitOk);

        S9S_VERIFY(!client.editShard());
        S9S_COMPARE(options->exitStatus(), S9sOptions::BadOptions);
        S9S_COMPARE(client.uri(1), "");
        S9S_COMPARE(client.errorString(),
                "The --edit-shard option needs the --cluster-id or "
                "--cluster-name of an existing cluster.");
    }

    options->setExitStatus(S9sOptions::ExitOk);
    return true;
}

/**
 * Checks the request getAlarmHistory builds: the endpoint, the operation, and
 * that paging only appears when it was asked for.
 *
 * The endpoint is one letter from the existing /v2/events, the live
 * service-event stream, so a typo here would reach a real handler with the
 * opposite meaning rather than failing.
 */
bool
UtS9sRpcClient::testGetAlarmHistory()
{
    S9sOptions         *options = S9sOptions::instance();
    S9sRpcClientTester  client;
    S9sVariantMap       payload;

    options->m_options.clear();
    options->m_options["cluster_id"] = 7;

    S9S_VERIFY(client.getAlarmHistory());

    payload = client.lastPayload();
    if (isVerbose())
        printDebug(payload);

    S9S_COMPARE(client.uri(0), "/v2/eventhistory/");
    S9S_COMPARE(payload["operation"].toString(), "getAlarmHistory");
    S9S_COMPARE(payload["cluster_id"], 7);

    // Absent, not zero: the controller treats a limit of 0 as a limit.
    S9S_VERIFY(!payload.contains("limit"));
    S9S_VERIFY(!payload.contains("offset"));

    options->m_options["limit"]  = 25;
    options->m_options["offset"] = 50;

    S9S_VERIFY(client.getAlarmHistory());
    payload = client.lastPayload();

    S9S_COMPARE(payload["limit"], 25);
    S9S_COMPARE(payload["offset"], 50);

    return true;
}

bool
UtS9sRpcClient::testAddShardRejectsNonClickHouseNodes()
{
    S9sOptions         *options = S9sOptions::instance();
    S9sRpcClientTester  client;

    options->m_options.clear();
    options->m_options["cluster_id"] = 5;
    options->setNodes("clickhouse://10.0.2.11;clickhouse-keeper://10.0.9.14");

    S9S_VERIFY(!client.addShard());
    S9S_COMPARE(options->exitStatus(), S9sOptions::BadOptions);
    S9S_COMPARE(client.uri(0), "");

    options->m_options.clear();
    options->m_options["cluster_id"] = 5;
    options->setNodes("10.0.2.11");

    S9S_VERIFY(!client.addShard());
    S9S_COMPARE(client.uri(0), "");

    options->m_options.clear();
    options->m_options["cluster_id"] = 5;

    S9S_VERIFY(!client.addShard());
    S9S_COMPARE(client.uri(0), "");

    options->setExitStatus(S9sOptions::ExitOk);
    return true;
}

bool
UtS9sRpcClient::testAddNodeClickHouseShardId()
{
    S9sOptions         *options = S9sOptions::instance();
    S9sRpcClientTester  client;
    S9sRpcClientTester  clientWithoutShard;
    S9sVariantMap       payload;

    options->m_options.clear();
    options->m_options["cluster_id"] = 5;
    options->m_options["shard_id"]   = 2;
    options->setNodes("clickhouse://10.0.2.13");

    S9S_VERIFY(client.createNode());

    payload = client.lastPayload();
    if (isVerbose())
        printDebug(payload);

    S9S_COMPARE(
            payload.valueByPath("/job/job_spec/command").toString(),
            "addnode");
    S9S_COMPARE(payload.valueByPath(JOB_DATA "shard_id"), 2);

    options->m_options.clear();
    options->m_options["cluster_id"] = 5;
    options->setNodes("clickhouse://10.0.2.13");

    S9S_VERIFY(clientWithoutShard.createNode());

    payload = clientWithoutShard.lastPayload();
    S9S_VERIFY(!payload.valueByPath("/job/job_spec/job_data").toVariantMap()
            .contains("shard_id"));

    const char *nonClickHouseNodes[] = {
            "mysql://10.0.3.11", "10.0.3.11", "clickhouse-keeper://10.0.9.14" };
    for (const char *nodes : nonClickHouseNodes)
    {
        S9sRpcClientTester rejectedClient;

        options->m_options.clear();
        options->m_options["cluster_id"] = 5;
        options->m_options["shard_id"]   = 2;
        options->setNodes(nodes);

        S9S_VERIFY(!rejectedClient.createNode());
        S9S_COMPARE(options->exitStatus(), S9sOptions::BadOptions);
        S9S_COMPARE(rejectedClient.uri(0), "");
    }

    options->setExitStatus(S9sOptions::ExitOk);
    return true;
}

bool
UtS9sRpcClient::testAddNodeClickHouseShardIdProperty()
{
    S9sOptions         *options = S9sOptions::instance();
    S9sRpcClientTester  client;
    S9sVariantMap       jobData;

    options->m_options.clear();
    options->m_options["cluster_id"] = 5;
    options->setNodes("clickhouse://10.0.2.13?shard_id=2");

    S9S_VERIFY(client.createNode());

    jobData = client.lastPayload()
        .valueByPath("/job/job_spec/job_data").toVariantMap();
    S9S_VERIFY(jobData["shard_id"].isInt());
    S9S_COMPARE(jobData["shard_id"], 2);
    S9S_COMPARE(jobData["node"]["hostname"].toString(), "10.0.2.13");
    S9S_VERIFY(!jobData["node"].toVariantMap().contains("shard_id"));

    {
        S9sRpcClientTester same;

        options->m_options["shard_id"] = 2;
        S9S_VERIFY(same.createNode());
    }

    const char *refused[] = {
        "clickhouse://10.0.2.13?shard_id=0",
        "clickhouse://10.0.2.13?shard_id=-1",
        "clickhouse://10.0.2.13?shard_id=two",
        "clickhouse://10.0.2.13?shard_id=1;clickhouse://10.0.2.14?shard_id=2",
        "clickhouse://10.0.2.13?shard_id=2;clickhouse-keeper://10.0.9.14",
        "clickhouse://10.0.2.13?shard_id=2;haproxy://10.0.3.10" };

    for (const char *nodes : refused)
    {
        S9sRpcClientTester rejected;

        options->m_options.clear();
        options->m_options["cluster_id"] = 5;
        options->setNodes(nodes);

        S9S_VERIFY(!rejected.createNode());
        S9S_COMPARE(options->exitStatus(), S9sOptions::BadOptions);
        S9S_COMPARE(rejected.uri(0), "");
        options->setExitStatus(S9sOptions::ExitOk);
    }

    {
        S9sRpcClientTester conflict;

        options->m_options.clear();
        options->m_options["cluster_id"] = 5;
        options->m_options["shard_id"]   = 3;
        options->setNodes("clickhouse://10.0.2.13?shard_id=2");

        S9S_VERIFY(!conflict.createNode());
        S9S_COMPARE(options->exitStatus(), S9sOptions::BadOptions);
        S9S_COMPARE(conflict.uri(0), "");
        options->setExitStatus(S9sOptions::ExitOk);
    }

    return true;
}

bool
UtS9sRpcClient::testClickHouseLeadingZeroProperties()
{
    S9sOptions     *options = S9sOptions::instance();
    S9sVariantList  shards;
    S9sVariantMap   jobData;

    {
        S9sRpcClientTester client;

        setClickHouseCreateOptions(
                "clickhouse://10.0.2.11?shard_id=01&weight=010;"
                "clickhouse://10.0.2.12?shard_id=2&weight=09;"
                "clickhouse://10.0.2.13?shard_id=3&weight=0100");
        S9S_VERIFY(client.createCluster());

        shards = client.lastPayload().valueByPath(
                "/job/job_spec/job_data/shards").toVariantList();
        S9S_COMPARE(shards.size(), 3);
        S9S_COMPARE(shards[0]["weight"], 10);
        S9S_COMPARE(shards[1]["weight"], 9);
        S9S_COMPARE(shards[2]["weight"], 100);
        S9S_COMPARE(shards[0]["nodes"][0]["hostname"].toString(), "10.0.2.11");
    }

    S9S_VERIFY(createRefused("clickhouse://10.0.2.11?shard_id=02"));
    S9S_VERIFY(createRefused("clickhouse://10.0.2.11?shard_id=00"));

    const struct { const char *nodes; int weight; } addShard[] = {
        { "clickhouse://10.0.2.11?weight=010", 10 },
        { "clickhouse://10.0.2.11?weight=09",  9 },
        { "clickhouse://10.0.2.11?weight=0100", 100 } };

    for (const auto &entry : addShard)
    {
        S9sRpcClientTester client;

        options->m_options.clear();
        options->m_options["cluster_id"] = 5;
        options->setNodes(entry.nodes);

        S9S_VERIFY(client.addShard());
        S9S_COMPARE(
                client.lastPayload().valueByPath(JOB_DATA "weight"),
                entry.weight);
    }

    const struct { const char *nodes; int shardId; } addNode[] = {
        { "clickhouse://10.0.2.13?shard_id=01", 1 },
        { "clickhouse://10.0.2.13?shard_id=09", 9 },
        { "clickhouse://10.0.2.13?shard_id=010", 10 } };

    for (const auto &entry : addNode)
    {
        S9sRpcClientTester client;

        options->m_options.clear();
        options->m_options["cluster_id"] = 5;
        options->setNodes(entry.nodes);

        S9S_VERIFY(client.createNode());
        jobData = client.lastPayload()
            .valueByPath("/job/job_spec/job_data").toVariantMap();
        S9S_COMPARE(jobData["shard_id"], entry.shardId);
    }

    return true;
}

void
UtS9sRpcClient::setClickHouseCreateOptions(
        const char *nodes)
{
    S9sOptions *options = S9sOptions::instance();

    options->m_options.clear();
    options->m_options["cluster_type"]     = "clickhouse";
    options->m_options["cluster_name"]     = "ch_001";
    options->m_options["provider_version"] = "25.3";
    options->setNodes(nodes);
}

bool
UtS9sRpcClient::createRefused(
        const char *nodes)
{
    S9sOptions         *options = S9sOptions::instance();
    S9sRpcClientTester  client;
    bool                refused;

    setClickHouseCreateOptions(nodes);

    refused = !client.createCluster()
        && options->exitStatus() == S9sOptions::BadOptions
        && client.uri(0) == "";

    options->setExitStatus(S9sOptions::ExitOk);
    return refused;
}

bool
UtS9sRpcClient::testCreateClickHouseFlatUnchanged()
{
    S9sRpcClientTester  flat;
    S9sRpcClientTester  withKeeper;
    S9sVariantMap       spec;
    S9sVariantMap       jobData;

    setClickHouseCreateOptions(
            "clickhouse://10.0.2.11;clickhouse://10.0.2.12");
    S9S_VERIFY(flat.createCluster());
    spec    = flat.lastPayload().valueByPath("/job/job_spec").toVariantMap();
    jobData = spec["job_data"].toVariantMap();
    jobData.erase("ssh_keyfile");
    jobData.erase("ssh_user");
    spec["job_data"] = jobData;
    S9S_COMPARE(spec.toString(), "{\n"
            "    \"command\": \"create_cluster\",\n"
            "    \"job_data\": \n"
            "    {\n"
            "        \"cluster_name\": \"ch_001\",\n"
            "        \"cluster_type\": \"clickhouse\",\n"
            "        \"db_password\": \"\",\n"
            "        \"db_user\": \"\",\n"
            "        \"deploy_agents\": true,\n"
            "        \"disable_firewall\": true,\n"
            "        \"install_software\": true,\n"
            "        \"nodes\": [ \n"
            "        {\n"
            "            \"class_name\": \"CmonClickHouseHost\",\n"
            "            \"hostname\": \"10.0.2.11\"\n"
            "        }, \n"
            "        {\n"
            "            \"class_name\": \"CmonClickHouseHost\",\n"
            "            \"hostname\": \"10.0.2.12\"\n"
            "        } ],\n"
            "        \"type\": \"clickhouse\",\n"
            "        \"version\": \"25.3\"\n"
            "    }\n"
            "}");

    setClickHouseCreateOptions(
            "clickhouse://10.0.2.11;clickhouse-keeper://10.0.9.14");
    S9S_VERIFY(withKeeper.createCluster());
    spec    = withKeeper.lastPayload()
        .valueByPath("/job/job_spec").toVariantMap();
    jobData = spec["job_data"].toVariantMap();
    jobData.erase("ssh_keyfile");
    jobData.erase("ssh_user");
    spec["job_data"] = jobData;
    S9S_COMPARE(spec.toString(), "{\n"
            "    \"command\": \"create_cluster\",\n"
            "    \"job_data\": \n"
            "    {\n"
            "        \"cluster_name\": \"ch_001\",\n"
            "        \"cluster_type\": \"clickhouse\",\n"
            "        \"db_password\": \"\",\n"
            "        \"db_user\": \"\",\n"
            "        \"deploy_agents\": true,\n"
            "        \"disable_firewall\": true,\n"
            "        \"install_software\": true,\n"
            "        \"nodes\": [ \n"
            "        {\n"
            "            \"class_name\": \"CmonClickHouseHost\",\n"
            "            \"hostname\": \"10.0.2.11\"\n"
            "        }, \n"
            "        {\n"
            "            \"class_name\": \"CmonClickHouseHost\",\n"
            "            \"hostname\": \"10.0.9.14\",\n"
            "            \"nodetype\": \"clickhouse_keeper\"\n"
            "        } ],\n"
            "        \"type\": \"clickhouse\",\n"
            "        \"version\": \"25.3\"\n"
            "    }\n"
            "}");

    return true;
}

bool
UtS9sRpcClient::testCreateClickHouseShards()
{
    S9sRpcClientTester  client;
    S9sVariantMap       payload;
    S9sVariantMap       jobData;
    S9sVariantList      shards;
    S9sVariantList      keepers;
    S9sVariantList      nodes;

    setClickHouseCreateOptions(
            "clickhouse://10.0.2.21?shard_id=2&weight=5;"
            "clickhouse://10.0.2.11?shard_id=1&weight=2;"
            "clickhouse://10.0.2.22?shard_id=2&weight=5;"
            "clickhouse://10.0.2.12?shard_id=1&weight=2;"
            "clickhouse-keeper://10.0.9.1;"
            "clickhouse-keeper://10.0.9.2;"
            "clickhouse-keeper://10.0.9.3");

    S9S_VERIFY(client.createCluster());
    payload = client.lastPayload();
    if (isVerbose())
        printDebug(payload);

    S9S_COMPARE(
            payload.valueByPath("/job/job_spec/command").toString(),
            "create_cluster");

    jobData = payload.valueByPath("/job/job_spec/job_data").toVariantMap();
    S9S_VERIFY(!jobData.contains("nodes"));
    S9S_COMPARE(jobData["cluster_type"].toString(), "clickhouse");

    shards = jobData["shards"].toVariantList();
    S9S_COMPARE(shards.size(), 2);

    S9S_VERIFY(shards[0]["weight"].isInt());
    S9S_COMPARE(shards[0]["weight"], 2);
    nodes = shards[0]["nodes"].toVariantList();
    S9S_COMPARE(nodes.size(), 2);
    S9S_COMPARE(nodes[0]["hostname"].toString(), "10.0.2.11");
    S9S_COMPARE(nodes[1]["hostname"].toString(), "10.0.2.12");
    S9S_COMPARE(nodes[0]["class_name"].toString(), "CmonClickHouseHost");
    S9S_VERIFY(!nodes[0].toVariantMap().contains("shard_id"));
    S9S_VERIFY(!nodes[0].toVariantMap().contains("weight"));

    S9S_VERIFY(shards[1]["weight"].isInt());
    S9S_COMPARE(shards[1]["weight"], 5);
    nodes = shards[1]["nodes"].toVariantList();
    S9S_COMPARE(nodes.size(), 2);
    S9S_COMPARE(nodes[0]["hostname"].toString(), "10.0.2.21");
    S9S_COMPARE(nodes[1]["hostname"].toString(), "10.0.2.22");

    keepers = jobData["keepers"].toVariantList();
    S9S_COMPARE(keepers.size(), 3);
    S9S_COMPARE(keepers[0]["hostname"].toString(), "10.0.9.1");
    S9S_COMPARE(keepers[2]["hostname"].toString(), "10.0.9.3");
    S9S_COMPARE(keepers[0]["nodetype"].toString(), "clickhouse_keeper");

    // Shards that give no weight stay without one, cmon defaults it to 1.
    {
        S9sRpcClientTester noWeight;

        setClickHouseCreateOptions(
                "clickhouse://10.0.2.11?shard_id=1;"
                "clickhouse://10.0.2.21?shard_id=2");
        S9S_VERIFY(noWeight.createCluster());

        jobData = noWeight.lastPayload()
            .valueByPath("/job/job_spec/job_data").toVariantMap();
        shards = jobData["shards"].toVariantList();
        S9S_COMPARE(shards.size(), 2);
        S9S_VERIFY(!shards[0].toVariantMap().contains("weight"));
        S9S_VERIFY(!jobData.contains("keepers"));
    }

    return true;
}

bool
UtS9sRpcClient::testCreateClickHouseShardsRefused()
{
    S9S_VERIFY(createRefused(
            "clickhouse://10.0.2.11?shard_id=1;"
            "clickhouse://10.0.2.13?shard_id=3"));

    S9S_VERIFY(createRefused(
            "clickhouse://10.0.2.11?shard_id=0;"
            "clickhouse://10.0.2.12?shard_id=1"));
    S9S_VERIFY(createRefused("clickhouse://10.0.2.11?shard_id=-1"));
    S9S_VERIFY(createRefused("clickhouse://10.0.2.11?shard_id=one"));

    S9S_VERIFY(createRefused(
            "clickhouse://10.0.2.11?shard_id=1;clickhouse://10.0.2.12"));
    S9S_VERIFY(createRefused(
            "clickhouse://10.0.2.11?weight=2;clickhouse://10.0.2.12"));
    S9S_VERIFY(createRefused("clickhouse://10.0.2.11?weight=2"));

    S9S_VERIFY(createRefused(
            "clickhouse://10.0.2.11?shard_id=1&weight=2;"
            "clickhouse://10.0.2.12?shard_id=1&weight=3"));
    S9S_VERIFY(createRefused(
            "clickhouse://10.0.2.11?shard_id=1&weight=2;"
            "clickhouse://10.0.2.12?shard_id=1"));

    S9S_VERIFY(createRefused("clickhouse://10.0.2.11?shard_id=1&weight=-0"));
    S9S_VERIFY(createRefused("clickhouse://10.0.2.11?shard_id=1&weight=-2"));
    S9S_VERIFY(createRefused("clickhouse://10.0.2.11?shard_id=1&weight=1.5"));
    S9S_VERIFY(createRefused("clickhouse://10.0.2.11?shard_id=1&weight=2.0"));
    S9S_VERIFY(createRefused("clickhouse://10.0.2.11?shard_id=1&weight=heavy"));
    S9S_VERIFY(createRefused("clickhouse://10.0.2.11?shard_id=1&weight=true"));
    S9S_VERIFY(createRefused(
            "clickhouse://10.0.2.11?shard_id=1&weight=2147483648"));
    S9S_VERIFY(createRefused(
            "clickhouse://10.0.2.11?shard_id=1&weight=2147483647"));
    S9S_VERIFY(createRefused("clickhouse://10.0.2.11?shard_id=1&weight=1001"));

    S9S_VERIFY(createRefused(
            "clickhouse://10.0.2.11?shard_id=1;"
            "clickhouse-keeper://10.0.9.1?shard_id=1"));
    S9S_VERIFY(createRefused(
            "clickhouse://10.0.2.11?shard_id=1;"
            "clickhouse-keeper://10.0.9.1?weight=2"));

    S9S_VERIFY(createRefused(
            "clickhouse://10.0.2.11?shard_id=1;mysql://10.0.3.1"));

    {
        S9sRpcClientTester client;
        S9sVariantList     shards;

        setClickHouseCreateOptions(
                "clickhouse://10.0.2.11?shard_id=1&weight=1000");
        S9S_VERIFY(client.createCluster());
        shards = client.lastPayload().valueByPath(
                "/job/job_spec/job_data/shards").toVariantList();
        S9S_COMPARE(shards[0]["weight"], 1000);
    }

    {
        S9sRpcClientTester client;
        S9sVariantList     shards;

        setClickHouseCreateOptions(
                "clickhouse://10.0.2.11?shard_id=1&weight=0;"
                "clickhouse://10.0.2.12?shard_id=2&weight=2");
        S9S_VERIFY(client.createCluster());
        shards = client.lastPayload().valueByPath(
                "/job/job_spec/job_data/shards").toVariantList();
        S9S_VERIFY(shards[0]["weight"].isInt());
        S9S_COMPARE(shards[0]["weight"], 0);
        S9S_COMPARE(shards[1]["weight"], 2);
    }

    {
        S9sString nodes;

        for (int shardId = 1; shardId <= 10; ++shardId)
        {
            nodes += S9sString("clickhouse://10.0.2.") +
                std::to_string(shardId) + "?shard_id=" +
                std::to_string(shardId) + "&weight=1000;";
        }

        {
            S9sRpcClientTester client;

            setClickHouseCreateOptions(STR(nodes));
            S9S_VERIFY(client.createCluster());
        }

        nodes += "clickhouse://10.0.2.11?shard_id=11";
        S9S_VERIFY(createRefused(STR(nodes)));
    }

    return true;
}

bool
UtS9sRpcClient::testCreateClickHouseKeeperShardProperties()
{
    S9S_VERIFY(createRefused(
            "clickhouse://10.0.2.11;clickhouse-keeper://10.0.9.1?shard_id=1"));
    S9S_VERIFY(createRefused(
            "clickhouse://10.0.2.11;clickhouse-keeper://10.0.9.1?weight=2"));
    S9S_VERIFY(createRefused("clickhouse-keeper://10.0.9.1?shard_id=1"));

    return true;
}

bool
UtS9sRpcClient::testAddShardClickHouseWeight()
{
    S9sOptions         *options = S9sOptions::instance();
    S9sRpcClientTester  client;
    S9sVariantMap       payload;
    S9sVariantList      nodes;

    options->m_options.clear();
    options->m_options["cluster_id"] = 5;
    options->setNodes(
            "clickhouse://10.0.2.11?weight=3;clickhouse://10.0.2.12?weight=3");

    S9S_VERIFY(client.addShard());
    payload = client.lastPayload();
    if (isVerbose())
        printDebug(payload);

    S9S_VERIFY(payload.valueByPath(JOB_DATA "weight").isInt());
    S9S_COMPARE(payload.valueByPath(JOB_DATA "weight"), 3);

    nodes = payload.valueByPath(JOB_DATA "nodes").toVariantList();
    S9S_COMPARE(nodes.size(), 2);
    S9S_COMPARE(nodes[0]["hostname"].toString(), "10.0.2.11");
    S9S_VERIFY(!nodes[0].toVariantMap().contains("weight"));

    options->m_options.clear();
    options->m_options["cluster_id"] = 5;
    options->setNodes("clickhouse://10.0.2.11;clickhouse://10.0.2.12");

    S9sRpcClientTester withoutWeight;
    S9S_VERIFY(withoutWeight.addShard());
    S9S_VERIFY(!withoutWeight.lastPayload()
            .valueByPath("/job/job_spec/job_data").toVariantMap()
            .contains("weight"));

    S9sRpcClientTester maxWeight;
    options->m_options.clear();
    options->m_options["cluster_id"] = 5;
    options->setNodes("clickhouse://10.0.2.11?weight=1000");
    S9S_VERIFY(maxWeight.addShard());
    S9S_COMPARE(
            maxWeight.lastPayload().valueByPath(JOB_DATA "weight"), 1000);

    S9sRpcClientTester zeroWeight;
    options->m_options.clear();
    options->m_options["cluster_id"] = 5;
    options->setNodes("clickhouse://10.0.2.11?weight=0");
    S9S_VERIFY(zeroWeight.addShard());
    S9S_VERIFY(zeroWeight.lastPayload().valueByPath(JOB_DATA "weight").isInt());
    S9S_COMPARE(
            zeroWeight.lastPayload().valueByPath(JOB_DATA "weight"), 0);

    return true;
}

bool
UtS9sRpcClient::testAddShardClickHouseWeightRefused()
{
    S9sOptions *options = S9sOptions::instance();
    const char *refused[] = {
        "clickhouse://10.0.2.11?weight=3;clickhouse://10.0.2.12?weight=4",
        "clickhouse://10.0.2.11?weight=3;clickhouse://10.0.2.12",
        "clickhouse://10.0.2.11?weight=-0",
        "clickhouse://10.0.2.11?weight=-1",
        "clickhouse://10.0.2.11?weight=1.5",
        "clickhouse://10.0.2.11?weight=two",
        "clickhouse://10.0.2.11?weight=true",
        "clickhouse://10.0.2.11?weight=2147483648",
        "clickhouse://10.0.2.11?weight=2147483647",
        "clickhouse://10.0.2.11?weight=1001" };

    for (const char *nodes : refused)
    {
        S9sRpcClientTester client;

        options->m_options.clear();
        options->m_options["cluster_id"] = 5;
        options->setNodes(nodes);

        S9S_VERIFY(!client.addShard());
        S9S_COMPARE(options->exitStatus(), S9sOptions::BadOptions);
        S9S_COMPARE(client.uri(0), "");
        options->setExitStatus(S9sOptions::ExitOk);
    }

    return true;
}

/**
 * Testing the getAllClusterInfo() call.
 */
bool
UtS9sRpcClient::testGetAllClusterInfo()
{
    S9sRpcClientTester client;
    S9sVariantMap      payload;

    S9S_VERIFY(client.getClusters());
    S9S_COMPARE(client.uri(0u), "/v2/clusters/");
    
    payload = client.lastPayload();
    S9S_COMPARE(payload["operation"], "getAllClusterInfo");

    return true;
}

bool
UtS9sRpcClient::testGetCluster()
{
    S9sRpcClientTester client;
    S9sVariantMap      payload;

    S9S_VERIFY(client.getCluster("", 42));
    S9S_COMPARE(client.uri(0u), "/v2/clusters/");
    
    payload = client.lastPayload();
    S9S_COMPARE(payload["operation"],  "getClusterInfo");
    S9S_COMPARE(payload["cluster_id"], 42);
    S9S_COMPARE(payload["with_hosts"], true);

    return true;
}

bool
UtS9sRpcClient::testGetClusterShards()
{
    S9sOptions *options = S9sOptions::instance();

    {
        S9sRpcClientTester client;

        options->m_options.clear();
        options->m_options["cluster_id"] = 5;

        S9S_VERIFY(client.getClusters());
        S9S_VERIFY(!client.lastPayload().contains("with_shards"));
    }

    {
        S9sRpcClientTester client;

        options->m_options.clear();
        options->m_options["cluster_id"]          = 5;
        options->m_options["include_shards_info"] = true;

        S9S_VERIFY(client.getClusters());
        S9S_COMPARE(client.lastPayload()["operation"], "getClusterInfo");
        S9S_COMPARE(client.lastPayload()["cluster_id"], 5);
        S9S_COMPARE(client.lastPayload()["with_shards"], true);
    }

    {
        S9sRpcClientTester client;

        options->m_options.clear();
        options->m_options["cluster_name"]        = "ch";
        options->m_options["include_shards_info"] = true;

        S9S_VERIFY(client.getClusters());
        S9S_COMPARE(client.lastPayload()["cluster_name"], "ch");
        S9S_COMPARE(client.lastPayload()["with_shards"], true);
    }

    {
        S9sRpcClientTester client;

        options->m_options.clear();
        options->m_options["include_shards_info"] = true;

        S9S_VERIFY(client.getClusters());
        S9S_COMPARE(client.lastPayload()["operation"], "getAllClusterInfo");
        S9S_COMPARE(client.lastPayload()["with_shards"], true);
    }

    options->m_options.clear();
    return true;
}

bool
UtS9sRpcClient::testPing()
{
    S9sRpcClientTester client;
    S9sVariantMap      payload;

    S9S_VERIFY(client.pingCluster());
    S9S_COMPARE(client.uri(0u), "/v2/clusters/");
    
    payload = client.lastPayload();
    S9S_COMPARE(payload["operation"],  "ping");
    S9S_VERIFY(payload["request_created"].toString().startsWith("202"));

    return true;
}

bool
UtS9sRpcClient::testGetMateTypes()
{
    S9sRpcClientTester client;
    S9sVariantMap      payload;

    S9S_VERIFY(client.getMetaTypes());
    S9S_COMPARE(client.uri(0u), "/v2/metatype/");
    
    payload = client.lastPayload();
    S9S_COMPARE(payload["operation"],  "getMetaTypes");
    S9S_VERIFY(payload["request_created"].toString().startsWith("202"));

    return true;
}

bool
UtS9sRpcClient::testGetMetaTypeProps()
{
    S9sRpcClientTester client;
    S9sVariantMap      payload;

    S9S_VERIFY(client.getMetaTypeProperties("typename"));
    S9S_COMPARE(client.uri(0u), "/v2/metatype/");
    
    payload = client.lastPayload();
    S9S_COMPARE(payload["operation"],  "getMetaTypeInfo");
    S9S_COMPARE(payload["type-name"],  "typename");
    S9S_VERIFY(payload["request_created"].toString().startsWith("202"));

    return true;
}

bool
UtS9sRpcClient::testGetJobInstance()
{
    S9sRpcClientTester client;
    S9sVariantMap      payload;

    S9S_VERIFY(client.getJobInstance(42));
    S9S_COMPARE(client.uri(0u), "/v2/jobs/");
    
    payload = client.lastPayload();
    S9S_COMPARE(payload["operation"],  "getJobInstance");
    S9S_COMPARE(payload["job_id"],     42);
    S9S_VERIFY(payload["request_created"].toString().startsWith("202"));

    return true;
}

bool
UtS9sRpcClient::testDeleteJobInstance()
{
    S9sRpcClientTester client;
    S9sVariantMap      payload;

    S9S_VERIFY(client.deleteJobInstance(42));
    S9S_COMPARE(client.uri(0u), "/v2/jobs/");
    
    payload = client.lastPayload();
    S9S_COMPARE(payload["operation"],  "deleteJobInstance");
    S9S_COMPARE(payload["job_id"],     42);
    S9S_VERIFY(payload["request_created"].toString().startsWith("202"));

    return true;
}

bool
UtS9sRpcClient::testGetJobLog()
{
    S9sRpcClientTester client;
    S9sVariantMap      payload;

    S9S_VERIFY(client.getJobLog(42, 10, 25));
    S9S_COMPARE(client.uri(0u), "/v2/jobs/");
    
    payload = client.lastPayload();
    S9S_COMPARE(payload["operation"],  "getJobLog");
    S9S_COMPARE(payload["job_id"],     42);
    S9S_COMPARE(payload["ascending"],  true);
    S9S_COMPARE(payload["limit"],      10);
    S9S_COMPARE(payload["offset"],     25);

    S9S_VERIFY(payload["request_created"].toString().startsWith("202"));

    return true;
}

bool
UtS9sRpcClient::testGetAlarm()
{
    S9sRpcClientTester client;
    S9sVariantMap      payload;

    S9S_VERIFY(client.getAlarm());
    S9S_COMPARE(client.uri(0u), "/v2/alarm/");
    
    payload = client.lastPayload();
    S9S_COMPARE(payload["operation"],  "getAlarm");

    S9S_VERIFY(payload["request_created"].toString().startsWith("202"));

    return true;
}

bool
UtS9sRpcClient::testGetAlarmStatistics()
{
    S9sRpcClientTester client;
    S9sVariantMap      payload;

    S9S_VERIFY(client.getAlarmStatistics());
    S9S_COMPARE(client.uri(0u), "/v2/alarm/");
    
    payload = client.lastPayload();
    S9S_COMPARE(payload["operation"],  "getStatistics");

    S9S_VERIFY(payload["request_created"].toString().startsWith("202"));

    return true;
}

bool
UtS9sRpcClient::testCreateFailJob()
{
    S9sOptions         *options = S9sOptions::instance();
    S9sRpcClientTester  client;
    S9sVariantMap       payload;

    options->m_options.clear();
    options->m_options["timeout"] = 100;
    options->m_options["cluster_id"]     = 42;

    S9S_VERIFY(client.createFailJob());
    S9S_COMPARE(client.uri(0u), "/v2/jobs/");
    
    payload = client.lastPayload();
    S9S_COMPARE(payload["operation"], "createJobInstance");
    S9S_COMPARE(payload["cluster_id"], 42);
    S9S_COMPARE(payload["job"]["class_name"], "CmonJobInstance");
    S9S_COMPARE(payload["job"]["title"], "Simulated Failure");
    S9S_COMPARE(payload["job"]["job_spec"]["command"],  "fail");
    S9S_COMPARE(payload["job"]["job_spec"]["job_data"]["timeout"],  100);

    S9S_VERIFY(payload["request_created"].toString().startsWith("202"));

    return true;
}

bool
UtS9sRpcClient::testCreateSuccessJob()
{
    S9sOptions         *options = S9sOptions::instance();
    S9sRpcClientTester  client;
    S9sVariantMap       payload;

    options->m_options.clear();
    options->m_options["timeout"] = 100;
    options->m_options["cluster_id"]     = 42;

    S9S_VERIFY(client.createSuccessJob());
    S9S_COMPARE(client.uri(0u), "/v2/jobs/");
    
    payload = client.lastPayload();
    S9S_COMPARE(payload["operation"], "createJobInstance");
    S9S_COMPARE(payload["cluster_id"], 42);
    S9S_COMPARE(payload["job"]["class_name"], "CmonJobInstance");
    S9S_COMPARE(payload["job"]["title"], "Simulated Success");
    S9S_COMPARE(payload["job"]["job_spec"]["command"],  "success");
    S9S_COMPARE(payload["job"]["job_spec"]["job_data"]["timeout"],  100);

    S9S_VERIFY(payload["request_created"].toString().startsWith("202"));

    return true;
}

bool
UtS9sRpcClient::testRollingRestart()
{
    S9sOptions         *options = S9sOptions::instance();
    S9sRpcClientTester  client;
    S9sVariantMap       payload;

    options->m_options.clear();
    options->m_options["cluster_id"]     = 42;

    S9S_VERIFY(client.rollingRestart());
    S9S_COMPARE(client.uri(0u), "/v2/jobs/");
    
    payload = client.lastPayload();
    S9S_COMPARE(payload["operation"], "createJobInstance");
    S9S_COMPARE(payload["cluster_id"], 42);
    S9S_COMPARE(payload["job"]["class_name"], "CmonJobInstance");
    S9S_COMPARE(payload["job"]["title"], "Rolling Restart");
    S9S_COMPARE(payload["job"]["job_spec"]["command"],  "rolling_restart");

    S9S_VERIFY(payload["request_created"].toString().startsWith("202"));

    return true;
}

bool
UtS9sRpcClient::testRegisterServers()
{
    S9sOptions         *options = S9sOptions::instance();
    S9sRpcClientTester  client;
    S9sVariantMap       payload;

    options->m_options.clear();
    options->setServers("lxc://10.10.2.3;cmon-cloud://10.10.2.4");

    S9S_VERIFY(client.registerServers());
    S9S_COMPARE(client.uri(0u), "/v2/host/");
    
    payload = client.lastPayload();
    S9S_COMPARE(payload["operation"], "registerServers");
    S9S_COMPARE(payload["servers"][0]["class_name"], "CmonLxcServer");
    S9S_COMPARE(payload["servers"][0]["hostname"],   "10.10.2.3");
    //S9S_COMPARE(payload["servers"][0]["protocol"],   "lxc");
    
    S9S_COMPARE(payload["servers"][1]["class_name"], "CmonCloudServer");
    S9S_COMPARE(payload["servers"][1]["hostname"],   "10.10.2.4");
    //S9S_COMPARE(payload["servers"][1]["protocol"],   "cmon-cloud");

    S9S_VERIFY(payload["request_created"].toString().startsWith("202"));

    return true;
}

bool
UtS9sRpcClient::testUnregisterServers()
{
    S9sOptions         *options = S9sOptions::instance();
    S9sRpcClientTester  client;
    S9sVariantMap       payload;

    options->m_options.clear();
    options->setServers("lxc://10.10.2.3;cmon-cloud://10.10.2.4");

    S9S_VERIFY(client.unregisterServers());
    S9S_COMPARE(client.uri(0u), "/v2/host/");
    
    payload = client.lastPayload();
    S9S_COMPARE(payload["operation"], "unregisterServers");
    S9S_COMPARE(payload["servers"][0]["class_name"], "CmonLxcServer");
    S9S_COMPARE(payload["servers"][0]["hostname"],   "10.10.2.3");
    //S9S_COMPARE(payload["servers"][0]["protocol"],   "lxc");
    
    S9S_COMPARE(payload["servers"][1]["class_name"], "CmonCloudServer");
    S9S_COMPARE(payload["servers"][1]["hostname"],   "10.10.2.4");
    //S9S_COMPARE(payload["servers"][1]["protocol"],   "cmon-cloud");

    S9S_VERIFY(payload["request_created"].toString().startsWith("202"));

    return true;
}

bool
UtS9sRpcClient::testCreateServer()
{
    S9sOptions         *options = S9sOptions::instance();
    S9sRpcClientTester  client;
    S9sVariantMap       payload;
    S9sVariantMap       jobData;

    options->m_options.clear();
    options->setServers("lxc://10.10.2.3");

    S9S_VERIFY(client.createServer());
    S9S_COMPARE(client.uri(0u), "/v2/jobs/");
    
    payload = client.lastPayload();
    S9S_COMPARE(payload["operation"], "createJobInstance");
    
    S9S_COMPARE(payload["job"]["class_name"], "CmonJobInstance");
    S9S_COMPARE(payload["job"]["title"], "Create Container Server");
    S9S_COMPARE(payload["job"]["job_spec"]["command"], "create_container_server");

    jobData = payload["job"]["job_spec"]["job_data"].toVariantMap();
    S9S_COMPARE(jobData["disable_firewall"], true);
    S9S_COMPARE(jobData["disable_selinux"], true);
    S9S_COMPARE(jobData["install_software"], true);

    S9S_COMPARE(jobData["server"]["class_name"], "CmonLxcServer");
    S9S_COMPARE(jobData["server"]["hostname"],   "10.10.2.3");
    //S9S_COMPARE(jobData["server"]["protocol"],   "lxc");
    
    S9S_VERIFY(payload["request_created"].toString().startsWith("202"));

    return true;
}

/**
 * Testing the setHost() call.
 */
bool
UtS9sRpcClient::testSetHost()
{
    S9sRpcClientTester client;
    S9sVariantList     hosts;
    S9sVariantMap      properties;
    S9sString          uri, payload;

    properties["name"] = "value";
    hosts << S9sNode("myserver.eu:80");

    S9S_VERIFY(client.setHost(hosts, properties));
    uri     = client.uri(0u);
    payload = client.payload(0u);

    S9S_DEBUG("*** uri     : %s", STR(uri));
    S9S_DEBUG("*** payload : %s", STR(payload));

    S9S_COMPARE(uri, "/v2/host");
    S9S_VERIFY(payload.contains("\"operation\": \"setHost\""));
    S9S_VERIFY(payload.contains("\"hostname\": \"myserver.eu\""));
    S9S_VERIFY(payload.contains("\"port\": 80"));
    S9S_VERIFY(payload.contains("\"name\": \"value\""));

    return true;
}

/**
 * Testing the createGaleraCluster() call.
 */
bool
UtS9sRpcClient::testCreateGalera()
{
    S9sRpcClientTester client;
    S9sVariantList     hosts;
    S9sVariantMap      properties;
    S9sString          uri, payload;

    properties["name"] = "value";
    hosts << S9sNode("192.168.1.191");
    hosts << S9sNode("192.168.1.192");
    hosts << S9sNode("192.168.1.193");

    S9S_VERIFY(client.createGaleraCluster(hosts, "pi", "percona", "5.6"));
    uri     = client.uri(0u);
    payload = client.payload(0u);

    if (isVerbose())
        printDebug(payload);

    S9S_COMPARE(uri, "/v2/jobs/");
    S9S_VERIFY(payload.contains("\"command\": \"create_cluster\""));
    S9S_VERIFY(payload.contains("\"cluster_type\": \"galera\""));
    S9S_VERIFY(payload.contains("\"vendor\": \"percona\""));
    S9S_VERIFY(payload.contains("\"version\": \"5.6\""));
    S9S_VERIFY(payload.contains("\"hostname\": \"192.168.1.193\""));

    return true;
}

/**
 * Checking that a plain create cluster asks for the agents.
 */
bool
UtS9sRpcClient::testDeployAgentsDefault()
{
    S9sRpcClientTester client;
    S9sVariantList     hosts;
    S9sString          payload;

    hosts << S9sNode("192.168.1.191");

    S9S_VERIFY(client.createGaleraCluster(hosts, "pi", "percona", "5.6"));
    payload = client.payload(0u);

    S9S_VERIFY(payload.contains("\"deploy_agents\": true"));

    S9sOptions::uninit();
    return true;
}

/**
 * Checking that --no-agent refuses the agents.
 */
bool
UtS9sRpcClient::testDeployAgentsNoAgent()
{
    S9sOptions        *options = S9sOptions::instance();
    S9sRpcClientTester client;
    S9sVariantList     hosts;
    S9sString          payload;

    options->m_options["no_agent"] = true;
    hosts << S9sNode("192.168.1.191");

    S9S_VERIFY(client.createGaleraCluster(hosts, "pi", "percona", "5.6"));
    payload = client.payload(0u);

    S9S_VERIFY(payload.contains("\"deploy_agents\": false"));

    S9sOptions::uninit();
    return true;
}

/**
 * Checking that --auto-agent leaves the key out of the request.
 */
bool
UtS9sRpcClient::testDeployAgentsAutoAgent()
{
    S9sOptions        *options = S9sOptions::instance();
    S9sRpcClientTester client;
    S9sVariantList     hosts;
    S9sString          payload;

    options->m_options["auto_agent"] = true;
    hosts << S9sNode("192.168.1.191");

    S9S_VERIFY(client.createGaleraCluster(hosts, "pi", "percona", "5.6"));
    payload = client.payload(0u);

    S9S_VERIFY(!payload.contains("deploy_agents"));

    S9sOptions::uninit();
    return true;
}

/**
 * Testing the createMySqlReplication() call.
 */
bool
UtS9sRpcClient::testCreateReplication()
{
    S9sRpcClientTester client;
    S9sVariantList     hosts;
    S9sString          uri, payload;

    hosts << S9sNode("192.168.1.191");
    hosts << S9sNode("192.168.1.192");
    hosts << S9sNode("192.168.1.193");

    S9S_VERIFY(client.createMySqlReplication(
                hosts, "pi", "percona", "5.6"));

    uri     = client.uri(0u);
    payload = client.payload(0u);

    S9S_DEBUG("*** uri     : %s", STR(uri));
    S9S_DEBUG("*** payload : %s", STR(payload));
    S9S_COMPARE(uri, "/v2/jobs/");
    S9S_VERIFY(payload.contains("\"command\": \"create_cluster\""));
    S9S_VERIFY(payload.contains("\"cluster_type\": \"replication\""));
    S9S_VERIFY(payload.contains("\"vendor\": \"percona\""));
    S9S_VERIFY(payload.contains("\"version\": \"5.6\""));

    #if 0
    S9S_VERIFY(payload.contains(
                "\"mysql_hostnames\": "
                "[ \"192.168.1.191\", \"192.168.1.192\", \"192.168.1.193\" ]"));
    #endif

    return true;
}

/**
 * Testing the createNdbCluster() method.
 */
bool
UtS9sRpcClient::testCreateNdbCluster()
{
    S9sRpcClientTester client;
    S9sVariantList     mySqlHosts, mgmdHosts, ndbdHosts;
    S9sString          uri, payload;

    mySqlHosts << 
        S9sNode("192.168.1.100") << 
        S9sNode("192.168.1.101") <<
        S9sNode("192.168.1.102");
    
    mgmdHosts << 
        S9sNode("192.168.1.110") << 
        S9sNode("192.168.1.111") <<
        S9sNode("192.168.1.112");
    
    ndbdHosts << 
        S9sNode("192.168.1.120") << 
        S9sNode("192.168.1.121") <<
        S9sNode("192.168.1.122");

    S9S_VERIFY(client.createNdbCluster(
                mySqlHosts, mgmdHosts, ndbdHosts,
                "pip", "oracle", "5.6"));

    uri     = client.uri(0u);
    payload = client.payload(0u);

    //S9S_DEBUG("*** uri     : %s", STR(uri));
    //S9S_DEBUG("*** payload : %s", STR(payload));
    S9S_COMPARE(uri, "/v2/jobs/");
    S9S_VERIFY(payload.contains("\"command\": \"create_cluster\""));
    S9S_VERIFY(payload.contains("\"cluster_type\": \"mysqlcluster\""));
    S9S_VERIFY(payload.contains("\"type\": \"mysql\""));
    S9S_VERIFY(payload.contains("\"vendor\": \"oracle\""));
    S9S_VERIFY(payload.contains("\"version\": \"5.6\""));

    S9S_VERIFY(payload.contains(
                "\"mgmd_hostnames\": [ \"192.168.1.110\", \"192.168.1.111\","));

    S9S_VERIFY(payload.contains(
                "\"mysql_hostnames\": [ \"192.168.1.100\", \"192.168.1.101\""));

    S9S_VERIFY(payload.contains(
                "\"ndbd_hostnames\": [ \"192.168.1.120\", \"192.168.1.121\""));

    return true;
}

/**
 * This function tests the addNode() method of the RPC client.
 */
bool
UtS9sRpcClient::testAddNode()
{
    S9sOptions         *options = S9sOptions::instance();
    S9sRpcClientTester  client;
    S9sVariantList      hosts;
    S9sString           uri, payload;
    int                 clusterId = 1;

    hosts << S9sNode("192.168.1.191");
    options->m_options["cluster_id"] = clusterId;
    S9S_VERIFY(client.addNode(hosts));

    uri     = client.uri(0u);
    payload = client.payload(0u);

    S9S_COMPARE(uri, "/v2/jobs/");
    S9S_VERIFY(payload.contains("\"command\": \"addnode\""));
    S9S_VERIFY(payload.contains("\"disable_firewall\": true"));
    S9S_VERIFY(payload.contains("\"disable_selinux\": true"));
    S9S_VERIFY(payload.contains("\"hostname\": \"192.168.1.191\""));
    S9S_VERIFY(payload.contains("\"install_software\": true"));
    //S9S_VERIFY(payload.contains("\"user_name\": \"pipas\""));

    return true;
}

/**
 * This function tests the removeNode() method of the RPC client.
 */
bool
UtS9sRpcClient::testRemoveNode()
{
    S9sOptions        *options = S9sOptions::instance();
    S9sRpcClientTester client;

    for (int j = 0; j < 4; ++j)
    {
        bool const enableUninstall = (j & 1); // bit 01
        bool const unregisterOnly  = (j & 2); // bit 10
        bool const badOptions      = (enableUninstall && unregisterOnly);

        options->setNodes("node1:1234");
        options->m_options["cluster_id"]      = 42;
        options->m_options["uninstall"]       = enableUninstall;
        options->m_options["unregister_only"] = unregisterOnly;

        if (badOptions)
        {
            // must fail.
            S9S_VERIFY(!client.removeNode());
            continue;
        }

        S9S_VERIFY(client.removeNode());
        S9sVariantMap payload = client.lastPayload();
        if (isVerbose())
            printDebug(payload);

        S9S_COMPARE(payload["operation"].toString(), "createJobInstance");
        S9S_COMPARE(payload.valueByPath("cluster_id"), 42);
        S9S_COMPARE(
                payload.valueByPath("/job/title").toString(),
                "Remove 'node1' from the Cluster");
        S9S_COMPARE(
                payload.valueByPath("/job/job_spec/command").toString(),
                "removenode");

        S9S_COMPARE(
                payload.valueByPath(JOB_DATA "enable_uninstall").toBoolean(),
                enableUninstall);
        S9S_COMPARE(
                payload.valueByPath(JOB_DATA "unregister_only").toBoolean(),
                unregisterOnly);
    }

    return true;
}

bool
UtS9sRpcClient::testCreateHaproxy()
{
    // FIXME: I will have to write some tests...
#if 0
    S9sOptions         *options = S9sOptions::instance();    
    S9sRpcClientTester  client;
    
    options->setNodes("node1?rw_port=42&ro_port=45");
#endif
    return true;
}

bool
UtS9sRpcClient::testComposeBackupJob()
{
    S9sOptions         *options = S9sOptions::instance();    
    S9sRpcClientTester  client;
    S9sVariantMap       job, jobData;
    S9sString           jsonString;

    options->setNodes("node1:43");
    options->m_options["cluster_id"]          = 42;    
    options->m_options["backup_method"]       = "mybackupmethod";
    options->m_options["backup_directory"]    = "/backupdir";
    options->m_options["subdirectory"]        = "subdir";
    options->m_options["backup_user"]         = "backupuser";
    options->m_options["backup_password"]     = "backuppassword";
    options->m_options["databases"]           = "databases";
    options->m_options["pitr_compatible"]     = true;
    options->m_options["compression"]         = false;
    options->m_options["use_pigz"]            = true;
    options->m_options["on_node"]             = true;
    options->m_options["on_controller"]       = false;
    options->m_options["parallellism"]        = 10;
    options->m_options["compression_threads"] = 6;
    options->m_options["encrypt_backup"]      = true;
    options->m_options["backup_retention"]    = 8;
    options->m_options["to_individual_files"] = true;
    options->m_options["test_server"]         = "testserver1.com";

    // Composing the backup job.
    job = client.composeBackupJob();
    jobData = job.valueByPath("job_spec/job_data").toVariantMap();
    jsonString = job.toString();
    //::printf("\n%s\n", STR(jsonString));

    // 
    S9S_COMPARE(
            jobData.valueByPath("backup_individual_schemas"),
            true);

    S9S_COMPARE(
            jobData.valueByPath("backup_method"),
            "mybackupmethod");
    
    S9S_COMPARE(
            jobData.valueByPath("backup_retention"),
            8);
    
    S9S_COMPARE(
            jobData.valueByPath("backup_user"),
            "backupuser");
    
    S9S_COMPARE(
            jobData.valueByPath("backup_user_password"),
            "backuppassword");
    
    S9S_COMPARE(
            jobData.valueByPath("backupdir"),
            "/backupdir");
    
    S9S_COMPARE(
            jobData.valueByPath("backupsubdir"),
            "subdir");
    
    S9S_COMPARE(
            jobData.valueByPath("cc_storage"),
            false);
    
    S9S_COMPARE(
            jobData.valueByPath("description"),
            "Backup created by s9s-tools.");
    
    S9S_COMPARE(
            jobData.valueByPath("encrypt_backup"),
            true);
    
    S9S_COMPARE(
            jobData.valueByPath("hostname"),
            "node1");
    
    S9S_COMPARE(
            jobData.valueByPath("include_databases"),
            "databases");
    
    S9S_COMPARE(
            jobData.valueByPath("pitr_compatible"),
            true);
    
    S9S_COMPARE(
            jobData.valueByPath("port"),
            43);
    
    S9S_COMPARE(
            jobData.valueByPath("terminate_db_server"),
            true);

    S9S_COMPARE(
            jobData.valueByPath("use_pigz"),
            true);
    
    S9S_COMPARE(
            jobData.valueByPath("verify_backup/disable_firewall"),
            true);
    
    S9S_COMPARE(
            jobData.valueByPath("verify_backup/disable_selinux"),
            true);
    
    S9S_COMPARE(
            jobData.valueByPath("verify_backup/install_software"),
            "true");

    S9S_COMPARE(
            jobData.valueByPath("verify_backup/server_address"),
            "testserver1.com");
    
    S9S_COMPARE(
            jobData.valueByPath("xtrabackup_parallellism"),
            10);

    S9S_COMPARE(
            jobData.valueByPath("compression_threads"),
            6);

    return true;
}

bool
UtS9sRpcClient::testBackup()
{
    S9sOptions         *options = S9sOptions::instance();    
    S9sRpcClientTester  client;
    S9sVariantMap       payload, jobData;
  
    options->setNodes("node1:43");
    options->m_options["cluster_id"]          = 42;    
    options->m_options["backup_method"]       = "mybackupmethod1";
    options->m_options["backup_directory"]    = "/backupdir1";
    options->m_options["snapshot_repository"] = "snapshotRepo1";
    options->m_options["snapshot_repository_type"] = "fs";
    options->m_options["credential_id"]       = 1;
    options->m_options["s3_bucket"]           = "elastic-s3-test";
    options->m_options["s3_region"]           = "eu-west-3";
    options->m_options["cloud_only"]          = true;
    options->m_options["cloud_provider"]      = "aws";
    options->m_options["delete_after_upload"] = true;
    options->m_options["snapshot_location"]   = "/home/vagrant/backups/es-snapshot-repositories";
    options->m_options["subdirectory"]        = "subdir1";
    options->m_options["backup_user"]         = "backupuser1";
    options->m_options["backup_password"]     = "backuppassword1";
    options->m_options["databases"]           = "databases1";
    options->m_options["pitr_compatible"]     = true;
    options->m_options["compression"]      = false;
    options->m_options["use_pigz"]            = true;
    options->m_options["on_node"]             = true;
    options->m_options["on_controller"]       = false;
    options->m_options["parallellism"]        = 10;
    options->m_options["encrypt_backup"]      = true;
    options->m_options["backup_retention"]    = 8;
    options->m_options["to_individual_files"] = true;
    options->m_options["test_server"]         = "testserver1.com";

    S9S_VERIFY(client.createBackup());
    payload = client.lastPayload();
    jobData = payload.valueByPath("job/job_spec/job_data").toVariantMap();

    //if (isVerbose())
    //    ::printf("\n%s\n", STR(payload.toString()));
   
    //
    //
    //
    S9S_COMPARE(
            payload.valueByPath("cluster_id"),
            42);
    
    S9S_COMPARE(
            payload.valueByPath("job/class_name"),
            "CmonJobInstance");
    
    S9S_COMPARE(
            payload.valueByPath("job/job_spec/command"),
            "backup");
    
    S9S_COMPARE(
            jobData.valueByPath("backup_individual_schemas"),
            true);
    
    S9S_COMPARE(
            jobData.valueByPath("backup_method"),
            "mybackupmethod1");
    
    S9S_COMPARE(
            jobData.valueByPath(
                    "upload_backup_data_to_cloud_storage/backup_retention"),
            8);

    S9S_COMPARE(
            jobData.valueByPath("backup_user"),
            "backupuser1");

    S9S_COMPARE(
            jobData.valueByPath("backup_user_password"),
            "backuppassword1");

    S9S_COMPARE(
            jobData.valueByPath("backupdir"),
            "/backupdir1");

    S9S_COMPARE(
            jobData.valueByPath("snapshot_repository"),
            "snapshotRepo1");

    S9S_COMPARE(
            jobData.valueByPath("snapshot_repository_type"),
            "fs");

    S9S_COMPARE(
            jobData.valueByPath(
                    "upload_backup_data_to_cloud_storage/cloud_storage_credentials_id"),
            1);

    S9S_COMPARE(
            jobData.valueByPath("upload_backup_data_to_cloud_storage/bucket"),
            "elastic-s3-test");

    S9S_COMPARE(
            jobData.valueByPath("s3_region"),
            "eu-west-3");

    S9S_COMPARE(
            jobData.valueByPath("cloud_only"),
            true);

    S9S_COMPARE(
            jobData.valueByPath(
                    "upload_backup_data_to_cloud_storage/delete_after_upload"),
            true);

    S9S_COMPARE(
            jobData.valueByPath("snapshot_location"),
            "/home/vagrant/backups/es-snapshot-repositories");

    S9S_COMPARE(
            jobData.valueByPath("cc_storage"),
            false);
    
    S9S_COMPARE(
            jobData.valueByPath("description"),
            "Backup created by s9s-tools.");
    
    S9S_COMPARE(
            jobData.valueByPath("encrypt_backup"),
            true);
    
    S9S_COMPARE(
            jobData.valueByPath("hostname"),
            "node1");
    
    S9S_COMPARE(
            jobData.valueByPath("include_databases"),
            "databases1");
    
    S9S_COMPARE(
            jobData.valueByPath("pitr_compatible"),
            true);
    
    S9S_COMPARE(
            jobData.valueByPath("port"),
            43);
    
    S9S_COMPARE(
            jobData.valueByPath("terminate_db_server"),
            true);

    S9S_COMPARE(
            jobData.valueByPath("use_pigz"),
            true);
    
    S9S_COMPARE(
            jobData.valueByPath("verify_backup/disable_firewall"),
            true);
    
    S9S_COMPARE(
            jobData.valueByPath("backupsubdir"),
            "subdir1");
    
    S9S_COMPARE(
            jobData.valueByPath("cc_storage"),
            false);
    
    S9S_COMPARE(
            jobData.valueByPath("description"),
            "Backup created by s9s-tools.");
    
    S9S_COMPARE(
            jobData.valueByPath("encrypt_backup"),
            true);
    
    S9S_COMPARE(
            jobData.valueByPath("hostname"),
            "node1");
    
    S9S_COMPARE(
            jobData.valueByPath("include_databases"),
            "databases1");
    
    S9S_COMPARE(
            jobData.valueByPath("pitr_compatible"),
            true);
    
    S9S_COMPARE(
            jobData.valueByPath("port"),
            43);
    
    S9S_COMPARE(
            jobData.valueByPath("terminate_db_server"),
            true);

    S9S_COMPARE(
            jobData.valueByPath("use_pigz"),
            true);
    
    S9S_COMPARE(
            jobData.valueByPath("verify_backup/disable_firewall"),
            true);
    
    S9S_COMPARE(
            jobData.valueByPath("verify_backup/disable_selinux"),
            true);
    
    S9S_COMPARE(
            jobData.valueByPath("verify_backup/install_software"),
            "true");

    S9S_COMPARE(
            jobData.valueByPath("verify_backup/server_address"),
            "testserver1.com");
    
    S9S_COMPARE(
            jobData.valueByPath("xtrabackup_parallellism"),
            10);
    
    S9S_COMPARE(
            payload.valueByPath("operation"),
            "createJobInstance");

    return true;
}

bool
UtS9sRpcClient::testBackupSchedule()
{
    S9sOptions         *options = S9sOptions::instance();    
    S9sRpcClientTester  client;
    S9sVariantMap       payload;
  
    options->setNodes("node1:43");
    options->m_options["cluster_id"]          = 42;    
    options->m_options["backup_method"]       = "mybackupmethod1";
    options->m_options["backup_directory"]    = "/backupdir1";
    options->m_options["subdirectory"]        = "subdir1";
    options->m_options["backup_user"]         = "backupuser1";
    options->m_options["backup_password"]     = "backuppassword1";
    options->m_options["databases"]           = "databases1";
    options->m_options["pitr_compatible"]     = true;
    options->m_options["compression"]         = false;
    options->m_options["use_pigz"]            = true;
    options->m_options["on_node"]             = true;
    options->m_options["on_controller"]       = false;
    options->m_options["parallellism"]        = 10;
    options->m_options["encrypt_backup"]      = true;
    options->m_options["backup_retention"]    = 8;
    options->m_options["to_individual_files"] = true;
    options->m_options["test_server"]         = "testserver1.com";
    options->m_options["recurrence"]          = "0 12 * * 5";

    S9S_VERIFY(client.createBackupSchedule());
    payload = client.lastPayload();

    if (isVerbose())
        printDebug(payload);

    return true;
}

bool
UtS9sRpcClient::testSetUserPreferences()
{
    S9sOptions         *options = S9sOptions::instance();
    S9sRpcClientTester  client;
    S9sVariantMap       payload;

    options->setNodes("node1:43");
    options->m_options["cmon_user"]           = "s9s";
    options->m_options["preferences_to_set"]  = "key1=value1;key2=value2;key3=value3;key4=value4;";
    options->m_options["preferences"]  = true;

    //====================================================

    S9S_VERIFY(client.setUserPreferences());
    payload = client.lastPayload();

    if (isVerbose())
        printDebug(payload);

    S9S_COMPARE(payload["operation"], "setUserPreferences");
    S9S_VERIFY(!payload["request_created"].toString().empty());
    S9S_COMPARE(payload["request_id"].toInt(), 1);
    S9S_COMPARE(payload["user"]["class_name"], "CmonUser");
    S9S_COMPARE(payload["user"]["user_name"], "s9s");
    S9S_COMPARE(payload["user"]["preferences"]["key1"], "value1");
    S9S_COMPARE(payload["user"]["preferences"]["key2"], "value2");
    S9S_COMPARE(payload["user"]["preferences"]["key3"], "value3");
    S9S_COMPARE(payload["user"]["preferences"]["key4"], "value4");

    //====================================================

    options->m_options["preferences_to_set"]  = "key1=BIGVALUE1;key3=BIGVALUE3;";

    S9S_VERIFY(client.setUserPreferences());
    payload = client.lastPayload();

    if (isVerbose())
        printDebug(payload);

    S9S_COMPARE(payload["operation"], "setUserPreferences");
    S9S_VERIFY(!payload["request_created"].toString().empty());
    S9S_COMPARE(payload["request_id"].toInt(), 2);
    S9S_COMPARE(payload["user"]["class_name"], "CmonUser");
    S9S_COMPARE(payload["user"]["user_name"], "s9s");
    S9S_COMPARE(payload["user"]["preferences"]["key1"], "BIGVALUE1");
    S9S_COMPARE(payload["user"]["preferences"]["key3"], "BIGVALUE3");

    //====================================================

    return true;
}

bool
UtS9sRpcClient::testGetUserPreferences()
{
    S9sOptions         *options = S9sOptions::instance();
    S9sRpcClientTester  client;
    S9sVariantMap       payload;

    options->setNodes("node1:43");
    options->m_options["cmon_user"]           = "s9s";
    options->m_options["get_preferences"]     = true;

    //====================================================

    S9S_VERIFY(client.getUserPreferences());
    payload = client.lastPayload();

    if (isVerbose())
        printDebug(payload);

    S9S_COMPARE(payload["operation"], "getUserPreferences");
    S9S_VERIFY(!payload["request_created"].toString().empty());
    S9S_COMPARE(payload["request_id"].toInt(), 1);
    S9S_COMPARE(payload["user"]["class_name"], "CmonUser");
    S9S_COMPARE(payload["user"]["user_name"], "s9s");

    //====================================================

    return true;
}

bool
UtS9sRpcClient::testDeleteUserPreferences()
{
    S9sOptions         *options = S9sOptions::instance();
    S9sRpcClientTester  client;
    S9sVariantMap       payload;

    options->setNodes("node1:43");
    options->m_options["cmon_user"]             = "s9s";
    options->m_options["preferences_to_delete"] = "key1;key3;key4;";
    options->m_options["preferences"]           = true;

    //====================================================

    S9S_VERIFY(client.deleteUserPreferences());
    payload = client.lastPayload();

    if (isVerbose())
        printDebug(payload);

    S9S_COMPARE(payload["operation"], "deleteUserPreferences");
    S9S_VERIFY(!payload["request_created"].toString().empty());
    S9S_COMPARE(payload["request_id"].toInt(), 1);
    S9S_COMPARE(payload["user"]["class_name"], "CmonUser");
    S9S_COMPARE(payload["user"]["user_name"], "s9s");
    S9S_COMPARE(payload["user"]["preferences"]["key1"], "");
    S9S_COMPARE(payload["user"]["preferences"]["key2"], "");
    S9S_COMPARE(payload["user"]["preferences"]["key4"], "");

    //====================================================

    return true;
}

bool
UtS9sRpcClient::testDatetimeRegex() {
    S9S_COMPARE(isValidDateTimeFormat("randomStr"), false);
    S9S_COMPARE(isValidDateTimeFormat("2020-12-31T14:27:40"), false);
    S9S_COMPARE(isValidDateTimeFormat("2020-13-31 14:27:40"), false);
    S9S_COMPARE(isValidDateTimeFormat("2020-12-32 14:27:40"), false);
    S9S_COMPARE(isValidDateTimeFormat("2020-12-1 14:27:40"), false);
    S9S_COMPARE(isValidDateTimeFormat("2020-12-10 24:27:40"), false);
    S9S_COMPARE(isValidDateTimeFormat("2020-12-10 21:60:40"), false);
    S9S_COMPARE(isValidDateTimeFormat("2020-12-10 21:06:60"), false);
    S9S_COMPARE(isValidDateTimeFormat("aaa2020-12-31 14:27:40"), false);
    S9S_COMPARE(isValidDateTimeFormat("2020-12-31 14:27:40ccc"), false);
    S9S_COMPARE(isValidDateTimeFormat("2020-12-31 14:27:40+12345"), false);

    S9S_COMPARE(isValidDateTimeFormat("2023-12-31 23:59:59"), true);
    S9S_COMPARE(isValidDateTimeFormat("2024-01-01 00:00:00"), true);
    S9S_COMPARE(isValidDateTimeFormat("2020-12-31 14:27:40"), true);
    S9S_COMPARE(isValidDateTimeFormat("2020-12-31 14:27:40Z"), true); // UTC
    S9S_COMPARE(isValidDateTimeFormat("2020-12-31 14:27:40+02:30"), true);
    S9S_COMPARE(isValidDateTimeFormat("2020-12-31 14:27:40-02"), true);
    S9S_COMPARE(isValidDateTimeFormat("2020-12-31 14:27:40+10"), true);
    S9S_COMPARE(isValidDateTimeFormat("2020-12-31 14:27:40-02:20"), true);
    S9S_COMPARE(isValidDateTimeFormat("2020-12-31 14:27:40-0220"), true);
    S9S_COMPARE(isValidDateTimeFormat("2020-12-31 14:27:40+0000"), true);


    return true;
}

bool
UtS9sRpcClient::testAddPublication()
{
    S9sOptions        *options = S9sOptions::instance();
    S9sRpcClientTester client;
    S9sVariantMap      payload;

    // Test invalid request - missing subcluster id/name
    options->m_options.clear();
    options->m_options["db_name"]            = "mydb";
    options->m_options["pub_name"]           = "mypub";
    options->m_options["include_all_tables"] = true;
    S9S_VERIFY(!client.addPublication());

    // Test with subcluster id and include all tables
    options->m_options.clear();
    options->m_options["db_name"]            = "mydb";
    options->m_options["pub_name"]           = "mypub";
    options->m_options["subcluster_id"]      = 42;
    options->m_options["include_all_tables"] = true;
    S9S_VERIFY(client.addPublication());

    payload = client.lastPayload();
    if (isVerbose())
        printDebug(payload);

    S9S_COMPARE(payload["operation"], "createPublication");
    S9S_COMPARE(payload["pub_db_name"], "mydb");
    S9S_COMPARE(payload["pub_name"], "mypub");
    S9S_COMPARE(payload["subcluster_id"], 42);
    S9S_VERIFY(payload["include_all_tables"].toBoolean());

    // Test with subcluster name and specific tables
    options->m_options.clear();
    options->m_options["db_name"]         = "mydb";
    options->m_options["pub_name"]        = "mypub";
    options->m_options["subcluster_name"] = "source";
    options->m_options["db_tables"]       = "table1;table2";

    S9S_VERIFY(client.addPublication());

    payload = client.lastPayload();
    if (isVerbose())
        printDebug(payload);

    S9S_COMPARE(payload["operation"], "createPublication");
    S9S_COMPARE(payload["pub_db_name"], "mydb");
    S9S_COMPARE(payload["pub_name"], "mypub");
    S9S_COMPARE(payload["subcluster_name"], "source");
    S9S_COMPARE(payload["db_tables"], "table1;table2");

    return true;
}

bool
UtS9sRpcClient::testModifyPublication()
{
    S9sOptions        *options = S9sOptions::instance();
    S9sRpcClientTester client;
    S9sVariantMap      payload;

    // Test invalid request - missing subcluster id/name
    options->m_options.clear();
    options->m_options["db_name"]  = "mydb";
    options->m_options["pub_name"] = "mypub";
    S9S_VERIFY(!client.modifyPublication());

    // Test invalid request - no changes specified
    options->m_options.clear();
    options->m_options["db_name"]       = "mydb";
    options->m_options["pub_name"]      = "mypub";
    options->m_options["subcluster_id"] = 42;
    S9S_VERIFY(!client.modifyPublication());

    // Test with new name
    options->m_options.clear();
    options->m_options["db_name"]       = "mydb";
    options->m_options["pub_name"]      = "oldpub";
    options->m_options["new_pub_name"]  = "newpub";
    options->m_options["subcluster_id"] = 42;

    S9S_VERIFY(client.modifyPublication());

    payload = client.lastPayload();
    if (isVerbose())
        printDebug(payload);

    S9S_COMPARE(payload["operation"], "modifyPublication");
    S9S_COMPARE(payload["pub_db_name"], "mydb");
    S9S_COMPARE(payload["pub_name"], "oldpub");
    S9S_COMPARE(payload["new_pub_name"], "newpub");
    S9S_COMPARE(payload["subcluster_id"], 42);

    // Test with new table settings
    options->m_options.clear();
    options->m_options["db_name"]            = "mydb";
    options->m_options["pub_name"]           = "mypub";
    options->m_options["subcluster_id"]      = 42;
    options->m_options["include_all_tables"] = true;

    S9S_VERIFY(client.modifyPublication());

    payload = client.lastPayload();
    if (isVerbose())
        printDebug(payload);

    S9S_COMPARE(payload["operation"], "modifyPublication");
    S9S_COMPARE(payload["pub_db_name"], "mydb");
    S9S_COMPARE(payload["pub_name"], "mypub");
    S9S_COMPARE(payload["subcluster_id"], 42);
    S9S_VERIFY(payload["include_all_tables"].toBoolean());

    return true;
}

bool
UtS9sRpcClient::testDropPublication()
{
    S9sOptions        *options = S9sOptions::instance();
    S9sRpcClientTester client;
    S9sVariantMap      payload;

    // Test invalid request - missing subcluster id/name
    options->m_options.clear();
    options->m_options["db_name"]  = "mydb";
    options->m_options["pub_name"] = "mypub";
    S9S_VERIFY(!client.dropPublication());

    // Test with subcluster id
    options->m_options.clear();
    options->m_options["db_name"]       = "mydb";
    options->m_options["pub_name"]      = "mypub";
    options->m_options["subcluster_id"] = 42;

    S9S_VERIFY(client.dropPublication());

    payload = client.lastPayload();
    if (isVerbose())
        printDebug(payload);

    S9S_COMPARE(payload["operation"], "dropPublication");
    S9S_COMPARE(payload["pub_db_name"], "mydb");
    S9S_COMPARE(payload["pub_name"], "mypub");
    S9S_COMPARE(payload["subcluster_id"], 42);

    // Test with subcluster name
    options->m_options.clear();
    options->m_options["db_name"]         = "mydb";
    options->m_options["pub_name"]        = "mypub";
    options->m_options["subcluster_name"] = "source";

    S9S_VERIFY(client.dropPublication());

    payload = client.lastPayload();
    if (isVerbose())
        printDebug(payload);

    S9S_COMPARE(payload["operation"], "dropPublication");
    S9S_COMPARE(payload["pub_db_name"], "mydb");
    S9S_COMPARE(payload["pub_name"], "mypub");
    S9S_COMPARE(payload["subcluster_name"], "source");

    return true;
}

bool
UtS9sRpcClient::testListPublications()
{
    S9sOptions        *options = S9sOptions::instance();
    S9sRpcClientTester client;
    S9sVariantMap      payload;

    // Test invalid request - missing subcluster id/name
    options->m_options.clear();
    S9S_VERIFY(!client.listPublications());

    // Test with subcluster id
    options->m_options["subcluster_id"] = 42;
    S9S_VERIFY(client.listPublications());

    payload = client.lastPayload();
    if (isVerbose())
        printDebug(payload);

    S9S_COMPARE(payload["operation"], "getPublications");
    S9S_COMPARE(payload["subcluster_id"], 42);

    // Test with subcluster name
    options->m_options.clear();
    options->m_options["subcluster_name"] = "source";
    S9S_VERIFY(client.listPublications());

    payload = client.lastPayload();
    if (isVerbose())
        printDebug(payload);

    S9S_COMPARE(payload["operation"], "getPublications");
    S9S_COMPARE(payload["subcluster_name"], "source");

    return true;
}

bool
UtS9sRpcClient::testAddSubscription()
{
    S9sOptions        *options = S9sOptions::instance();
    S9sRpcClientTester client;
    S9sVariantMap      payload;

    // Test invalid request - missing subcluster id/name
    options->m_options.clear();
    options->m_options["db_name"]  = "mydb";
    options->m_options["pub_name"] = "mypub";
    options->m_options["sub_name"] = "mysub";
    S9S_VERIFY(!client.addSubscription());

    // Test with subcluster id
    options->m_options.clear();
    options->m_options["db_name"]       = "mydb";
    options->m_options["pub_name"]      = "mypub";
    options->m_options["sub_name"]      = "mysub";
    options->m_options["subcluster_id"] = 42;

    S9S_VERIFY(client.addSubscription());

    payload = client.lastPayload();
    if (isVerbose())
        printDebug(payload);

    S9S_COMPARE(payload["operation"], "createSubscription");
    S9S_COMPARE(payload["sub_db_name"], "mydb");
    S9S_COMPARE(payload["pub_name"], "mypub");
    S9S_COMPARE(payload["sub_name"], "mysub");
    S9S_COMPARE(payload["subcluster_id"], 42);

    // Test with subcluster name
    options->m_options.clear();
    options->m_options["db_name"]         = "mydb";
    options->m_options["pub_name"]        = "mypub";
    options->m_options["sub_name"]        = "mysub";
    options->m_options["subcluster_name"] = "target";

    S9S_VERIFY(client.addSubscription());

    payload = client.lastPayload();
    if (isVerbose())
        printDebug(payload);

    S9S_COMPARE(payload["operation"], "createSubscription");
    S9S_COMPARE(payload["sub_db_name"], "mydb");
    S9S_COMPARE(payload["pub_name"], "mypub");
    S9S_COMPARE(payload["sub_name"], "mysub");
    S9S_COMPARE(payload["subcluster_name"], "target");

    return true;
}

bool
UtS9sRpcClient::testModifySubscription()
{
    S9sOptions        *options = S9sOptions::instance();
    S9sRpcClientTester client;
    S9sVariantMap      payload;

    // Test invalid request - missing subcluster id/name
    options->m_options.clear();
    options->m_options["db_name"]  = "mydb";
    options->m_options["sub_name"] = "mysub";
    S9S_VERIFY(!client.modifySubscription());

    // Test invalid request - no changes specified
    options->m_options.clear();
    options->m_options["db_name"]       = "mydb";
    options->m_options["sub_name"]      = "mysub";
    options->m_options["subcluster_id"] = 42;
    S9S_VERIFY(!client.modifySubscription());

    // Test with new name and publication
    options->m_options.clear();
    options->m_options["db_name"]       = "mydb";
    options->m_options["sub_name"]      = "oldsub";
    options->m_options["new_sub_name"]  = "newsub";
    options->m_options["pub_name"]      = "newpub";
    options->m_options["subcluster_id"] = 42;

    S9S_VERIFY(client.modifySubscription());

    payload = client.lastPayload();
    if (isVerbose())
        printDebug(payload);

    S9S_COMPARE(payload["operation"], "modifySubscription");
    S9S_COMPARE(payload["sub_db_name"], "mydb");
    S9S_COMPARE(payload["sub_name"], "oldsub");
    S9S_COMPARE(payload["new_sub_name"], "newsub");
    S9S_COMPARE(payload["pub_name"], "newpub");
    S9S_COMPARE(payload["subcluster_id"], 42);

    // Test with enabled state change
    options->m_options.clear();
    options->m_options["db_name"]       = "mydb";
    options->m_options["sub_name"]      = "mysub";
    options->m_options["subcluster_id"] = 42;
    options->m_options["disable"]       = true;

    S9S_VERIFY(client.modifySubscription());

    payload = client.lastPayload();
    if (isVerbose())
        printDebug(payload);

    S9S_COMPARE(payload["operation"], "modifySubscription");
    S9S_COMPARE(payload["sub_db_name"], "mydb");
    S9S_COMPARE(payload["sub_name"], "mysub");
    S9S_COMPARE(payload["subcluster_id"], 42);
    S9S_VERIFY(!payload["enabled"].toBoolean());

    return true;
}

bool
UtS9sRpcClient::testDropSubscription()
{
    S9sOptions        *options = S9sOptions::instance();
    S9sRpcClientTester client;
    S9sVariantMap      payload;

    // Test invalid request - missing subcluster id/name
    options->m_options.clear();
    options->m_options["db_name"]  = "mydb";
    options->m_options["sub_name"] = "mysub";
    S9S_VERIFY(!client.dropSubscription());

    // Test with subcluster id
    options->m_options.clear();
    options->m_options["db_name"]       = "mydb";
    options->m_options["sub_name"]      = "mysub";
    options->m_options["subcluster_id"] = 42;

    S9S_VERIFY(client.dropSubscription());

    payload = client.lastPayload();
    if (isVerbose())
        printDebug(payload);

    S9S_COMPARE(payload["operation"], "dropSubscription");
    S9S_COMPARE(payload["sub_db_name"], "mydb");
    S9S_COMPARE(payload["sub_name"], "mysub");
    S9S_COMPARE(payload["subcluster_id"], 42);

    // Test with subcluster name
    options->m_options.clear();
    options->m_options["db_name"]         = "mydb";
    options->m_options["sub_name"]        = "mysub";
    options->m_options["subcluster_name"] = "target";

    S9S_VERIFY(client.dropSubscription());

    payload = client.lastPayload();
    if (isVerbose())
        printDebug(payload);

    S9S_COMPARE(payload["operation"], "dropSubscription");
    S9S_COMPARE(payload["sub_db_name"], "mydb");
    S9S_COMPARE(payload["sub_name"], "mysub");
    S9S_COMPARE(payload["subcluster_name"], "target");

    return true;
}

bool
UtS9sRpcClient::testListSubscriptions()
{
    S9sOptions        *options = S9sOptions::instance();
    S9sRpcClientTester client;
    S9sVariantMap      payload;

    // Test invalid request - missing subcluster id/name
    options->m_options.clear();
    S9S_VERIFY(!client.listSubscriptions());

    // Test with subcluster id
    options->m_options["subcluster_id"] = 42;
    S9S_VERIFY(client.listSubscriptions());

    payload = client.lastPayload();
    if (isVerbose())
        printDebug(payload);

    S9S_COMPARE(payload["operation"], "getSubscriptions");
    S9S_COMPARE(payload["subcluster_id"], 42);

    // Test with subcluster name
    options->m_options.clear();
    options->m_options["subcluster_name"] = "target";
    S9S_VERIFY(client.listSubscriptions());

    payload = client.lastPayload();
    if (isVerbose())
        printDebug(payload);

    S9S_COMPARE(payload["operation"], "getSubscriptions");
    S9S_COMPARE(payload["subcluster_name"], "target");

    return true;
}

/**
 * Testing the configureWal() RPC call sends the correct payload.
 */
bool
UtS9sRpcClient::testConfigureWal()
{
    S9sOptions         *options = S9sOptions::instance();
    S9sRpcClientTester  client;
    S9sVariantMap       payload, jobData;

    options->setNodes("pghost:5432");
    options->m_options["cluster_id"]    = 1;
    options->m_options["configure_wal"] = true;
    options->m_options["archive_mode"]  = "on";
    options->m_options["summarize_wal"] = "on";

    S9S_VERIFY(client.configureWal());
    payload = client.lastPayload();

    S9S_COMPARE(payload["operation"], "createJobInstance");
    S9S_COMPARE(payload["cluster_id"], 1);

    S9S_COMPARE(
            payload.valueByPath("job/class_name"),
            "CmonJobInstance");

    S9S_COMPARE(
            payload.valueByPath("job/title"),
            "Configure WAL");

    S9S_COMPARE(
            payload.valueByPath("job/job_spec/command"),
            "enable_log_archiving");

    jobData = payload.valueByPath("job/job_spec/job_data").toVariantMap();

    S9S_COMPARE(jobData["hostname"], "pghost");
    S9S_COMPARE(jobData["port"], 5432);
    S9S_COMPARE(jobData["archive_mode"], "on");
    S9S_COMPARE(jobData["summarize_wal"], "on");

    // Test with summarize_wal=off and archive_mode=always
    options->m_options["archive_mode"]  = "always";
    options->m_options["summarize_wal"] = "off";

    S9S_VERIFY(client.configureWal());
    payload = client.lastPayload();
    jobData = payload.valueByPath("job/job_spec/job_data").toVariantMap();

    S9S_COMPARE(jobData["archive_mode"], "always");
    S9S_COMPARE(jobData["summarize_wal"], "off");

    return true;
}

bool
UtS9sRpcClient::testAddController()
{
    S9sOptions         *options = S9sOptions::instance();
    S9sRpcClientTester  client;
    S9sVariantMap       payload;

    options->setNodes("10.16.186.1:9500");
    options->m_options["provider_version"] = "2.3.4-17176";

    S9S_VERIFY(client.addNewController(options));
    payload = client.lastPayload();

    if (isVerbose())
        printDebug(payload);

    S9S_COMPARE(payload["operation"], "createJobInstance");
    S9S_COMPARE(
            payload.valueByPath("/job/job_spec/command").toString(),
            "addController");

    auto jobData = payload["job"]["job_spec"]["job_data"].toVariantMap();
    S9S_COMPARE(jobData["version"], "2.3.4-17176");
    S9S_COMPARE(jobData["server_address"], "10.16.186.1");
    S9S_COMPARE(jobData["port"], 9500);

    return true;
}

/**
 * Testing addNewCmonDbInstance() (the "pool-controllers --add-db" job -
 * CmdAddCmonDbInstance) request shape: job_spec.command, and job_data's
 * server_address/port/force fields.
 */
/*
 * updateCmon(): updateCmonVersion job; upgrade_services_bundle is true unless
 * --no-services-bundle was given.
 */
bool
UtS9sRpcClient::testUpdateCmon()
{
    S9sOptions         *options;
    S9sRpcClientTester  client;
    S9sVariantMap       payload;
    S9sVariantMap       jobData;

    S9sOptions::uninit();
    options = S9sOptions::instance();
    options->m_options["controller_id"] = 2;

    S9S_VERIFY(client.updateCmon(options));
    payload = client.lastPayload();
    if (isVerbose())
        printDebug(payload);

    S9S_COMPARE(payload["operation"], "createJobInstance");
    S9S_COMPARE(
            payload.valueByPath("/job/job_spec/command").toString(),
            "updateCmonVersion");
    jobData = payload["job"]["job_spec"]["job_data"].toVariantMap();
    S9S_COMPARE(jobData["controller_id"], 2);
    S9S_COMPARE(jobData["upgrade_services_bundle"].toBoolean(), true);

    options->m_options["no_services_bundle"] = true;
    S9S_VERIFY(client.updateCmon(options));
    payload = client.lastPayload();
    jobData = payload["job"]["job_spec"]["job_data"].toVariantMap();
    S9S_COMPARE(jobData["controller_id"], 2);
    S9S_COMPARE(jobData["upgrade_services_bundle"].toBoolean(), false);

    return true;
}

bool
UtS9sRpcClient::testAddDb()
{
    S9sOptions         *options = S9sOptions::instance();
    S9sRpcClientTester  client;
    S9sVariantMap       payload;
    S9sVariantMap       jobData;

    // Explicit port, force omitted (must default to false).
    S9sOptions::uninit();
    options = S9sOptions::instance();
    options->setNodes("10.0.1.87:3307");

    S9S_VERIFY(client.addNewCmonDbInstance(options));
    payload = client.lastPayload();

    if (isVerbose())
        printDebug(payload);

    S9S_COMPARE(payload["operation"], "createJobInstance");
    S9S_COMPARE(
            payload.valueByPath("/job/job_spec/command").toString(),
            "addCmonDbInstance");

    jobData = payload["job"]["job_spec"]["job_data"].toVariantMap();
    S9S_COMPARE(jobData["server_address"], "10.0.1.87");
    S9S_COMPARE(jobData["port"], 3307);
    S9S_VERIFY(!jobData["force"].toBoolean());
    // No --site: no key, the controller picks the site.
    S9S_VERIFY(!jobData.contains("site"));

    // No port on --nodes -> must default to 3306 (S9sNode::port() itself
    // defaults to 0, not 3306, so addNewCmonDbInstance() must apply the
    // fallback itself). --force must also come through.
    S9sOptions::uninit();
    options = S9sOptions::instance();
    options->setNodes("10.0.1.87");
    options->m_options["force"] = true;
    options->m_options["site"]  = "site-b";

    S9S_VERIFY(client.addNewCmonDbInstance(options));
    payload = client.lastPayload();

    jobData = payload["job"]["job_spec"]["job_data"].toVariantMap();
    S9S_COMPARE(jobData["server_address"], "10.0.1.87");
    S9S_COMPARE(jobData["port"], 3306);
    S9S_VERIFY(jobData["force"].toBoolean());
    S9S_COMPARE(jobData["site"], "site-b");

    return true;
}

/**
 * Testing deleteCmonDbInstance() (the "pool-controllers --delete-db" job -
 * CmdDeleteCmonDbInstance) request shape: job_spec.command, and job_data's
 * server_address/port/force fields.
 */
bool
UtS9sRpcClient::testDeleteDb()
{
    S9sOptions         *options = S9sOptions::instance();
    S9sRpcClientTester  client;
    S9sVariantMap       payload;
    S9sVariantMap       jobData;

    // Explicit port, force omitted (must default to false).
    S9sOptions::uninit();
    options = S9sOptions::instance();
    options->setNodes("10.0.1.87:3307");

    S9S_VERIFY(client.deleteCmonDbInstance(options));
    payload = client.lastPayload();

    if (isVerbose())
        printDebug(payload);

    S9S_COMPARE(payload["operation"], "createJobInstance");
    S9S_COMPARE(
            payload.valueByPath("/job/job_spec/command").toString(),
            "DeleteCmonDbInstance");

    jobData = payload["job"]["job_spec"]["job_data"].toVariantMap();
    S9S_COMPARE(jobData["server_address"], "10.0.1.87");
    S9S_COMPARE(jobData["port"], 3307);
    S9S_VERIFY(!jobData["force"].toBoolean());

    // No port on --nodes -> must default to 3306 (S9sNode::port() itself
    // defaults to 0, not 3306, so deleteCmonDbInstance() must apply the
    // fallback itself). --force must also come through.
    S9sOptions::uninit();
    options = S9sOptions::instance();
    options->setNodes("10.0.1.87");
    options->m_options["force"] = true;

    S9S_VERIFY(client.deleteCmonDbInstance(options));
    payload = client.lastPayload();

    jobData = payload["job"]["job_spec"]["job_data"].toVariantMap();
    S9S_COMPARE(jobData["server_address"], "10.0.1.87");
    S9S_COMPARE(jobData["port"], 3306);
    S9S_VERIFY(jobData["force"].toBoolean());

    // --node is an alternative to --nodes: it must send "node" instead of
    // server_address/port, and take priority even if --nodes was also set.
    S9sOptions::uninit();
    options = S9sOptions::instance();
    options->setNodes("10.0.1.87:3307");
    options->m_options["node"] = "10.0.1.87";

    S9S_VERIFY(client.deleteCmonDbInstance(options));
    payload = client.lastPayload();

    jobData = payload["job"]["job_spec"]["job_data"].toVariantMap();
    S9S_COMPARE(jobData["node"], "10.0.1.87");
    S9S_VERIFY(!jobData.contains("server_address"));
    S9S_VERIFY(!jobData.contains("port"));

    return true;
}

/**
 * Testing listDbClusterNodes() (the "pool-controllers --list-db" call -
 * the read-only getCmonDbClusterNodes RPC) request shape: unlike
 * add/import/deleteCmonDbInstance this is not a job, just a flat request
 * with the operation name.
 */
bool
UtS9sRpcClient::testListDb()
{
    S9sOptions         *options = S9sOptions::instance();
    S9sRpcClientTester  client;
    S9sVariantMap       payload;

    S9sOptions::uninit();
    options = S9sOptions::instance();

    S9S_VERIFY(client.listDbClusterNodes(options));
    payload = client.lastPayload();

    if (isVerbose())
        printDebug(payload);

    S9S_COMPARE(payload["operation"], "getcmondbclusternodes");

    return true;
}

/**
 * Testing addServicesBundle() (the "pool-controllers --add-services-bundle" job):
 * command, server_address, web_port from HOST:PORT (443 without one), site,
 * force, install_software / use_internal_repos - and no SSH credentials,
 * even when an OS user is configured.
 */
bool
UtS9sRpcClient::testAddServicesBundle()
{
    S9sOptions         *options;
    S9sRpcClientTester  client;
    S9sVariantMap       payload;
    S9sVariantMap       jobData;

    S9sOptions::uninit();
    options = S9sOptions::instance();
    options->setNodes("10.0.0.12:8443");
    options->m_options["site"] = "site-b";
    options->m_options["force"] = true;
    options->m_options["no_install"] = true;
    options->m_options["use_internal_repos"] = true;
    options->m_options["os_user"] = "configured-user";
    options->m_options["os_key_file"] = "/home/configured-user/.ssh/id_rsa";
    options->m_options["os_password"] = "configured-password";

    S9S_VERIFY(client.addServicesBundle(options));
    payload = client.lastPayload();

    if (isVerbose())
        printDebug(payload);

    S9S_COMPARE(payload["operation"], "createJobInstance");
    S9S_COMPARE(payload.valueByPath("/job/job_spec/command").toString(),
            "addServicesBundle");
    S9S_COMPARE(payload.valueByPath("/job/title").toString(), "Add Services Bundle to Pool");

    jobData = payload["job"]["job_spec"]["job_data"].toVariantMap();
    S9S_COMPARE(jobData["server_address"], "10.0.0.12");
    S9S_COMPARE(jobData["web_port"], 8443);
    S9S_COMPARE(jobData["site"], "site-b");
    S9S_VERIFY(jobData["force"].toBoolean());
    S9S_VERIFY(!jobData["install_software"].toBoolean());
    S9S_VERIFY(jobData["use_internal_repos"].toBoolean());
    for (const char *key : { "ssh_user", "ssh_keydata", "ssh_password", "ssh_keyfile", "ssh_port" })
        S9S_VERIFY(!jobData.contains(key));

    // No port, no site, no force.
    S9sOptions::uninit();
    options = S9sOptions::instance();
    options->setNodes("10.0.0.13");

    S9S_VERIFY(client.addServicesBundle(options));
    jobData = client.lastPayload()["job"]["job_spec"]["job_data"].toVariantMap();
    S9S_COMPARE(jobData["server_address"], "10.0.0.13");
    S9S_COMPARE(jobData["web_port"], 443);
    S9S_VERIFY(!jobData.contains("site"));
    S9S_VERIFY(!jobData["force"].toBoolean());
    S9S_VERIFY(!jobData.contains("install_software"));

    S9sOptions::uninit();
    return true;
}

bool
UtS9sRpcClient::testDeleteServicesBundle()
{
    S9sOptions         *options;
    S9sRpcClientTester  client;
    S9sVariantMap       payload;
    S9sVariantMap       jobData;

    S9sOptions::uninit();
    options = S9sOptions::instance();
    options->setNodes("10.0.0.12");
    options->m_options["force"] = true;
    options->m_options["os_user"] = "configured-user";

    S9S_VERIFY(client.deleteServicesBundle(options));
    payload = client.lastPayload();

    S9S_COMPARE(payload.valueByPath("/job/job_spec/command").toString(),
            "deleteServicesBundle");
    S9S_COMPARE(payload.valueByPath("/job/title").toString(), "Delete Services Bundle from Pool");

    jobData = payload["job"]["job_spec"]["job_data"].toVariantMap();
    S9S_COMPARE(jobData["server_address"], "10.0.0.12");
    S9S_VERIFY(jobData["force"].toBoolean());
    S9S_VERIFY(!jobData.contains("ssh_user"));

    // The services bundle list is read first. Here it gives no reply, so the
    // job has no controller_id, as from an older client.
    S9S_COMPARE(client.uri(0u), "/v2/poolcontrollers/");
    S9S_COMPARE(client.uri(1u), "/v2/jobs/");
    S9S_VERIFY(!jobData.contains("controller_id"));
    S9S_VERIFY(!jobData.contains("orphan_only"));

    options->m_options["orphan_only"] = true;
    S9S_VERIFY(client.deleteServicesBundle(options));
    jobData = client.lastPayload()["job"]["job_spec"]["job_data"].toVariantMap();
    S9S_VERIFY(jobData["orphan_only"].toBoolean());
    S9S_VERIFY(!jobData.contains("controller_id"));

    // The list shows one services bundle on the host: its controller_id is
    // sent, whatever its status, with and without --orphan-only.
    S9sVariantMap  listReply;
    S9sVariantList servicesBundles;
    S9sVariantMap  onHost;
    S9sVariantMap  otherHost;

    onHost["hostname"]       = "10.0.0.12";
    onHost["controller_id"]  = 5;
    onHost["status"]         = "offline";
    onHost["controller_status"] = "stopped";
    otherHost["hostname"]      = "10.0.0.13";
    otherHost["controller_id"] = 3;
    otherHost["status"]        = "online";

    servicesBundles << onHost << otherHost;
    listReply["request_status"]   = "Ok";
    listReply["services_bundles"] = servicesBundles;
    client.setReplyFor("getServicesBundles", listReply);

    options->m_options["orphan_only"] = false;
    S9S_VERIFY(client.deleteServicesBundle(options));
    jobData = client.lastPayload()["job"]["job_spec"]["job_data"].toVariantMap();
    S9S_COMPARE(jobData["controller_id"].toInt(), 5);
    S9S_VERIFY(!jobData.contains("orphan_only"));

    options->m_options["orphan_only"] = true;
    S9S_VERIFY(client.deleteServicesBundle(options));
    jobData = client.lastPayload()["job"]["job_spec"]["job_data"].toVariantMap();
    S9S_COMPARE(jobData["controller_id"].toInt(), 5);
    S9S_VERIFY(jobData["orphan_only"].toBoolean());

    // Two services bundles on the host: no controller_id is sent.
    S9sVariantMap secondOnHost = onHost;
    secondOnHost["controller_id"] = 2;
    secondOnHost["status"]        = "online";
    secondOnHost["controller_status"] = "running";
    servicesBundles << secondOnHost;
    listReply["services_bundles"] = servicesBundles;
    client.setReplyFor("getServicesBundles", listReply);

    S9S_VERIFY(client.deleteServicesBundle(options));
    jobData = client.lastPayload()["job"]["job_spec"]["job_data"].toVariantMap();
    S9S_VERIFY(!jobData.contains("controller_id"));
    S9S_VERIFY(jobData["orphan_only"].toBoolean());

    S9sOptions::uninit();
    return true;
}

/*
 * The controller id the delete job sends: the one services bundle listed on
 * the host, or 0 (none sent) when there is none or more than one.
 */
bool
UtS9sRpcClient::testServicesBundleControllerId()
{
    S9sVariantList servicesBundles;
    S9sVariantMap  live;
    S9sVariantMap  orphan;
    S9sVariantMap  other;

    // An orphan is listed with a normal status, so the status is not checked.
    live["hostname"]       = "10.0.0.12";
    live["controller_id"]  = 2;
    live["status"]         = "online";
    orphan["hostname"]     = "10.0.0.12";
    orphan["controller_id"] = 5;
    orphan["status"]       = "degraded";
    orphan["controller_status"] = "stopped";
    other["hostname"]      = "10.0.0.13";
    other["controller_id"] = 3;
    other["status"]        = "unknown";

    servicesBundles << live << other;
    S9S_COMPARE(S9sRpcClient::servicesBundleControllerId(servicesBundles, "10.0.0.12"), 2);
    S9S_COMPARE(S9sRpcClient::servicesBundleControllerId(servicesBundles, "10.0.0.13"), 3);
    S9S_COMPARE(S9sRpcClient::servicesBundleControllerId(servicesBundles, "10.0.0.14"), 0);

    servicesBundles.clear();
    servicesBundles << orphan << other;
    S9S_COMPARE(S9sRpcClient::servicesBundleControllerId(servicesBundles, "10.0.0.12"), 5);

    servicesBundles << live;
    S9S_COMPARE(S9sRpcClient::servicesBundleControllerId(servicesBundles, "10.0.0.12"), 0);

    S9S_COMPARE(S9sRpcClient::servicesBundleControllerId(S9sVariantList(), "10.0.0.12"), 0);
    return true;
}

bool
UtS9sRpcClient::testGetServicesBundles()
{
    S9sOptions         *options;
    S9sRpcClientTester  client;
    S9sVariantMap       payload;

    S9sOptions::uninit();
    options = S9sOptions::instance();

    S9S_VERIFY(client.getServicesBundles(options));
    payload = client.lastPayload();

    S9S_COMPARE(payload["operation"], "getServicesBundles");
    S9S_COMPARE(client.uri(0u), "/v2/poolcontrollers/");

    S9sOptions::uninit();
    return true;
}

bool
UtS9sRpcClient::testAddControllerSite()
{
    S9sOptions         *options;
    S9sRpcClientTester  client;
    S9sVariantMap       jobData;

    S9sOptions::uninit();
    options = S9sOptions::instance();
    options->setNodes("10.16.186.1:9500");
    options->m_options["site"] = "site-b";

    S9S_VERIFY(client.addNewController(options));
    jobData = client.lastPayload()["job"]["job_spec"]["job_data"].toVariantMap();
    S9S_COMPARE(jobData["site"], "site-b");

    S9sOptions::uninit();
    options = S9sOptions::instance();
    options->setNodes("10.16.186.1:9500");
    S9S_VERIFY(client.addNewController(options));
    jobData = client.lastPayload()["job"]["job_spec"]["job_data"].toVariantMap();
    S9S_VERIFY(!jobData.contains("site"));

    S9sOptions::uninit();
    return true;
}

/**
 * Testing installOpenBao() (the "pool-controllers --add-openbao" job -
 * CmdSetupOpenBao) request shape.
 *
 * The version and the listener port are deliberately NOT openbao-specific
 * options: they ride the standard --provider-version option and the node
 * specification, exactly as the add-controller job takes them.
 */
bool
UtS9sRpcClient::testInstallOpenBao()
{
    S9sOptions         *options = S9sOptions::instance();
    S9sRpcClientTester  client;
    S9sVariantMap       payload;

    S9sOptions::uninit();
    options = S9sOptions::instance();

    // Port from the node spec, version from --provider-version.
    options->setNodes("10.16.186.1:8300");
    options->m_options["provider_version"]      = "2.5.4";
    options->m_options["openbao_mount"]         = "clustercontrol";
    options->m_options["openbao_namespace"]     = "tenant1";
    options->m_options["openbao_force_reinit"]  = true;
    options->m_options["no_install"]            = true;
    options->m_options["keep_firewall"]         = true;
    options->m_options["os_user"]               = "alvaro";
    options->m_options["os_key_file"]           = "/home/alvaro/.ssh/id_ed25519";
    options->m_options["site"]                  = "site-b";

    S9S_VERIFY(client.installOpenBao(options));
    payload = client.lastPayload();

    if (isVerbose())
        printDebug(payload);

    S9S_COMPARE(payload["operation"], "createJobInstance");
    // The controller registers the action as SETUP_OPENBAO and uppercases
    // whatever it receives, so this must not be camel-cased.
    S9S_COMPARE(
            payload.valueByPath("/job/job_spec/command").toString(),
            "setup_openbao");
    S9S_COMPARE(payload.valueByPath("/job/title").toString(), "Setup OpenBao");

    auto jobData = payload["job"]["job_spec"]["job_data"].toVariantMap();
    S9S_COMPARE(jobData["server_address"], "10.16.186.1");
    S9S_COMPARE(jobData["port"], 8300);
    S9S_COMPARE(jobData["version"], "2.5.4");
    S9S_COMPARE(jobData["openbao_mount"], "clustercontrol");
    S9S_COMPARE(jobData["openbao_namespace"], "tenant1");
    S9S_COMPARE(jobData["openbao_force_reinit"], true);
    S9S_COMPARE(jobData["install_software"], false);
    // --keep-firewall: the controller keeps the firewall and opens the OpenBao
    // ports in it.
    S9S_COMPARE(jobData["disable_firewall"], false);
    // The ssh login for the OpenBao host.
    S9S_COMPARE(jobData["ssh_user"], "alvaro");
    S9S_COMPARE(jobData["ssh_keyfile"], "/home/alvaro/.ssh/id_ed25519");
    S9S_COMPARE(jobData["site"], "site-b");

    /*
     * Without the parameters the job_data must carry no openbao_* key and no
     * version, so that the controller applies its own defaults.
     */
    S9sOptions::uninit();
    options = S9sOptions::instance();
    options->setNodes("10.16.186.1");

    S9S_VERIFY(client.installOpenBao(options));
    payload = client.lastPayload();
    jobData = payload["job"]["job_spec"]["job_data"].toVariantMap();

    S9S_COMPARE(jobData["server_address"], "10.16.186.1");
    // No port in the node spec: the key is omitted so the controller uses its
    // own OpenBao default rather than being handed a 0.
    S9S_VERIFY(!jobData.contains("port"));
    S9S_VERIFY(!jobData.contains("version"));
    S9S_VERIFY(!jobData.contains("openbao_mount"));
    S9S_VERIFY(!jobData.contains("openbao_namespace"));
    S9S_VERIFY(!jobData.contains("openbao_force_reinit"));
    S9S_VERIFY(!jobData.contains("install_software"));
    S9S_VERIFY(!jobData.contains("site"));
    // Like every other job that installs software on a host, the firewall is
    // disabled unless --keep-firewall was given.
    S9S_COMPARE(jobData["disable_firewall"], true);

    return true;
}

/**
 * Testing listConfigStorage() (the "pool-controllers --list-config-storage"
 * call) request shape.
 *
 * A read of what the controller already knows: it takes no arguments, so the
 * only thing that can be wrong is the endpoint and the operation name, and the
 * controller lower-cases nothing - it compares the operation as sent.
 */
bool
UtS9sRpcClient::testListConfigStorage()
{
    S9sOptions         *options = S9sOptions::instance();
    S9sRpcClientTester  client;
    S9sVariantMap       payload;

    S9sOptions::uninit();
    options = S9sOptions::instance();

    S9S_VERIFY(client.listConfigStorage(options));
    payload = client.lastPayload();

    if (isVerbose())
        printDebug(payload);

    S9S_COMPARE(payload["operation"], "listconfigstorage");

    // Nothing else belongs in the request: adding a filter here would have to
    // be matched on the controller side, and it is not.
    S9S_VERIFY(!payload.contains("job"));
    S9S_VERIFY(!payload.contains("cluster_id"));

    return true;
}

/**
 * Testing listOpenBaoVersions() (the "pool-controllers
 * --list-openbao-versions" call) request shape.
 */
bool
UtS9sRpcClient::testListOpenBaoVersions()
{
    S9sOptions         *options = S9sOptions::instance();
    S9sRpcClientTester  client;
    S9sVariantMap       payload;

    S9sOptions::uninit();
    options = S9sOptions::instance();

    S9S_VERIFY(client.listOpenBaoVersions(options));
    payload = client.lastPayload();

    if (isVerbose())
        printDebug(payload);

    S9S_COMPARE(payload["operation"], "listopenbaoversions");
    S9S_VERIFY(!payload.contains("job"));

    return true;
}

/**
 * Testing bootstrapCmonDbCluster() (the "pool-controllers --bootstrap-db"
 * job - CmdBootstrapCmonDbCluster) request shape: a pool-level job with no
 * cluster_id and an empty job_data.
 */
bool
UtS9sRpcClient::testBootstrapDb()
{
    S9sOptions         *options = S9sOptions::instance();
    S9sRpcClientTester  client;
    S9sVariantMap       payload;

    S9sOptions::uninit();
    options = S9sOptions::instance();

    S9S_VERIFY(client.bootstrapCmonDbCluster(options));
    payload = client.lastPayload();

    if (isVerbose())
        printDebug(payload);

    S9S_COMPARE(client.uri(0), "/v2/jobs/");
    S9S_COMPARE(payload["operation"], "createJobInstance");
    S9S_COMPARE(
            payload.valueByPath("/job/job_spec/command").toString(),
            "bootstrap_cmondb_cluster");
    S9S_COMPARE(
            payload.valueByPath("/job/title").toString(),
            "Bootstrap CC DB Cluster");
    S9S_VERIFY(payload["job"]["job_spec"]["job_data"].toVariantMap().empty());
    S9S_VERIFY(!payload.contains("cluster_id"));

    return true;
}

/**
 * Testing getPoolModeReadiness() (the "pool-controllers --pool-readiness"
 * call) request shape: a flat, read-only request, not a job.
 */
bool
UtS9sRpcClient::testGetPoolModeReadiness()
{
    S9sOptions         *options = S9sOptions::instance();
    S9sRpcClientTester  client;
    S9sVariantMap       payload;

    S9sOptions::uninit();
    options = S9sOptions::instance();

    S9S_VERIFY(client.getPoolModeReadiness(options));
    payload = client.lastPayload();

    if (isVerbose())
        printDebug(payload);

    S9S_COMPARE(client.uri(0), "/v2/poolcontrollers/");
    S9S_COMPARE(payload["operation"], "getpoolmodereadiness");
    S9S_VERIFY(!payload.contains("job"));

    return true;
}

/**
 * Testing setPoolMode() with the --no-require-db-cluster opt-out:
 * require_cmon_db_cluster is only sent, as false, when opted out - the
 * controller defaults it to true. require_config_storage is never sent: the
 * CC configuration storage has no opt-out (CLUS-9117).
 */
bool
UtS9sRpcClient::testSetPoolModePrerequisites()
{
    S9sOptions         *options = S9sOptions::instance();
    S9sRpcClientTester  client;
    S9sVariantMap       payload;

    // No opt-out: neither field is sent.
    S9sOptions::uninit();
    options = S9sOptions::instance();
    options->m_options["set_pool_mode"] = true;

    S9S_VERIFY(client.setPoolMode(options));
    payload = client.lastPayload();

    if (isVerbose())
        printDebug(payload);

    S9S_COMPARE(payload["operation"], "setPoolMode");
    S9S_VERIFY(payload["pool_mode"].toBoolean());
    S9S_VERIFY(!payload.contains("require_cmon_db_cluster"));
    S9S_VERIFY(!payload.contains("require_config_storage"));
    // The old setPoolMode-side bootstrap is gone.
    S9S_VERIFY(!payload.contains("bootstrap_db_ha"));

    // Opted out.
    S9sOptions::uninit();
    options = S9sOptions::instance();
    options->m_options["set_pool_mode"]         = true;
    options->m_options["no_require_db_cluster"] = true;

    S9S_VERIFY(client.setPoolMode(options));
    payload = client.lastPayload();

    S9S_VERIFY(payload.contains("require_cmon_db_cluster"));
    S9S_VERIFY(!payload["require_cmon_db_cluster"].toBoolean());
    S9S_VERIFY(!payload.contains("require_config_storage"));

    // Disabling pool mode has no prerequisites to check.
    S9sOptions::uninit();
    options = S9sOptions::instance();
    options->m_options["unset_pool_mode"]       = true;
    options->m_options["no_require_db_cluster"] = true;

    S9S_VERIFY(client.setPoolMode(options));
    payload = client.lastPayload();

    S9S_VERIFY(!payload["pool_mode"].toBoolean());
    S9S_VERIFY(!payload.contains("require_cmon_db_cluster"));

    return true;
}

/**
 * \returns What S9sRpcReply::printPoolModeReadiness() prints for the given
 *   getPoolModeReadiness reply.
 */
static S9sString
readinessSummary(
        const S9sVariantMap &readiness)
{
    S9sRpcReply  reply;
    S9sString    retval;
    FILE        *output = ::tmpfile();
    int          savedStdout;
    char         buffer[1024];

    for (const auto &key : readiness.keys())
        reply[key] = readiness.at(key);

    reply["request_status"] = "ok";

    ::fflush(stdout);
    savedStdout = ::dup(STDOUT_FILENO);
    ::dup2(::fileno(output), STDOUT_FILENO);

    reply.printPoolModeReadiness();

    ::fflush(stdout);
    ::dup2(savedStdout, STDOUT_FILENO);
    ::close(savedStdout);

    ::rewind(output);
    while (::fgets(buffer, sizeof(buffer), output) != NULL)
        retval += buffer;

    ::fclose(output);
    return retval;
}

/**
 * Testing S9sRpcReply::poolModeSetupCommands(), the commands the
 * "--pool-readiness" summary (and a failed "--set-pool-mode") suggests for a
 * getPoolModeReadiness reply - in particular how the cmon DB migration and
 * bootstrap state decide whether --bootstrap-db or the manual migration of
 * cmon's DB to MySQL is suggested.
 */
bool
UtS9sRpcClient::testPoolModeSetupCommands()
{
    S9sVariantMap  readiness;
    S9sVariantMap  dbCluster;
    S9sVariantList missing;
    S9sStringList  commands;
    S9sString      summary;

    S9sOptions::uninit();

    missing << S9sVariant("cmon_db_cluster") << S9sVariant("config_storage");
    dbCluster["ready"]              = false;
    dbCluster["db_backend"]         = "mariadb";
    dbCluster["migration_required"] = true;
    dbCluster["migration_state"]    = "none";

    readiness["pool_mode"]       = false;
    readiness["applicable"]      = true;
    readiness["ready"]           = false;
    readiness["missing"]         = missing;
    readiness["cmon_db_cluster"] = dbCluster;

    // MariaDB, nothing migrated yet: there is no command to migrate it, and
    // --bootstrap-db only follows once cmon is back on MySQL.
    commands = S9sRpcReply::poolModeSetupCommands(readiness);
    S9S_COMPARE(commands.size(), 1);
    S9S_COMPARE(commands[0],
            "s9s pool-controllers --add-openbao --nodes=HOST --log");

    // The summary points at the manual procedure for both OS families.
    summary = readinessSummary(readiness);
    S9S_VERIFY(summary.contains("migrate cmon's database to MySQL 8.4 manually"));
    S9S_VERIFY(summary.contains(
            "#migrating-the-cmon-database-to-mysql-on-rhel-rocky-linux-and-almalinux"));
    S9S_VERIFY(summary.contains(
            "#migrating-the-cmon-database-to-mysql-on-debian-and-ubuntu"));
    S9S_VERIFY(summary.contains("check --pool-readiness again"));
    S9S_VERIFY(!summary.contains("--migrate-db"));

    // A docs URL in the controller's reason is the one pointed at.
    dbCluster["migration_supported"]          = false;
    dbCluster["migration_unsupported_reason"] =
        "cmon's DB is migrated manually on this host, see "
        "https://docs.severalnines.com/clustercontrol/latest/admin-guide/"
        "scalable-controllers-pool/"
        "#migrating-the-cmon-database-to-mysql-on-debian-and-ubuntu.";
    readiness["cmon_db_cluster"] = dbCluster;
    commands = S9sRpcReply::poolModeSetupCommands(readiness);
    S9S_COMPARE(commands.size(), 1);

    summary = readinessSummary(readiness);
    S9S_VERIFY(summary.contains(
            "#migrating-the-cmon-database-to-mysql-on-debian-and-ubuntu),"));
    S9S_VERIFY(!summary.contains("on-rhel-rocky-linux-and-almalinux"));
    S9S_VERIFY(!summary.contains("--migrate-db"));

    // The same from bootstrap_unsupported_reason.
    dbCluster["migration_unsupported_reason"] = "";
    dbCluster["bootstrap_unsupported_reason"] =
        "see https://docs.severalnines.com/clustercontrol/latest/admin-guide/"
        "scalable-controllers-pool/"
        "#migrating-the-cmon-database-to-mysql-on-rhel-rocky-linux-and-almalinux";
    readiness["cmon_db_cluster"] = dbCluster;
    summary = readinessSummary(readiness);
    S9S_VERIFY(summary.contains("on-rhel-rocky-linux-and-almalinux),"));
    S9S_VERIFY(!summary.contains("on-debian-and-ubuntu"));
    dbCluster["migration_supported"]          = true;
    dbCluster["bootstrap_unsupported_reason"] = "";

    // A migration in progress (run by the operator): the CC DB cluster can
    // not be bootstrapped while it runs, and no manual step is suggested.
    dbCluster["migration_state"] = "running";
    readiness["cmon_db_cluster"] = dbCluster;
    commands = S9sRpcReply::poolModeSetupCommands(readiness);
    S9S_COMPARE(commands.size(), 1);
    S9S_COMPARE(commands[0],
            "s9s pool-controllers --add-openbao --nodes=HOST --log");

    summary = readinessSummary(readiness);
    S9S_VERIFY(summary.contains("Migration              : in progress"));
    S9S_VERIFY(summary.contains("wait for the cmon DB migration in progress"));
    S9S_VERIFY(!summary.contains("MySQL 8.4 manually"));

    // An unknown migration state is taken as running: nothing is started.
    dbCluster["migration_state"] = "unknown";
    readiness["cmon_db_cluster"] = dbCluster;
    commands = S9sRpcReply::poolModeSetupCommands(readiness);
    S9S_COMPARE(commands.size(), 1);
    S9S_COMPARE(commands[0],
            "s9s pool-controllers --add-openbao --nodes=HOST --log");

    summary = readinessSummary(readiness);
    S9S_VERIFY(summary.contains("Migration              : state unknown"));
    S9S_VERIFY(summary.contains("wait until the cmon DB migration state is known"));
    S9S_VERIFY(!summary.contains("MySQL 8.4 manually"));

    // The same with only the CC DB cluster missing: wait, then re-check.
    S9sVariantList dbMissingOnly;

    dbMissingOnly << S9sVariant("cmon_db_cluster");
    readiness["missing"] = dbMissingOnly;
    summary = readinessSummary(readiness);
    S9S_VERIFY(summary.contains("wait until the cmon DB migration state is known"));
    S9S_VERIFY(summary.contains("re-check with 's9s pool-controllers --pool-readiness'"));
    S9S_VERIFY(!summary.contains("--set-pool-mode"));
    readiness["missing"] = missing;

    // A failed one that rolled back to MariaDB: the outcome is shown and the
    // manual migration suggested again.
    dbCluster["migration_state"]   = "failed";
    dbCluster["migration_outcome"] = "rolled_back";
    readiness["cmon_db_cluster"] = dbCluster;
    commands = S9sRpcReply::poolModeSetupCommands(readiness);
    S9S_COMPARE(commands.size(), 1);

    summary = readinessSummary(readiness);
    S9S_VERIFY(summary.contains("failed and was rolled back to MariaDB"));
    S9S_VERIFY(summary.contains("journalctl -u cmon-db-migration' before retrying"));
    S9S_VERIFY(summary.contains("MySQL 8.4 manually"));
    S9S_VERIFY(!summary.contains("--migrate-db"));

    // Without migration_outcome (an older cmon) the failure is still told.
    dbCluster.erase("migration_outcome");
    readiness["cmon_db_cluster"] = dbCluster;
    summary = readinessSummary(readiness);
    S9S_VERIFY(summary.contains("rolls back to MariaDB"));
    S9S_VERIFY(!summary.contains("untouched"));
    dbCluster["migration_state"] = "none";

    // Oracle MySQL, not bootstrapped yet: --bootstrap-db.
    dbCluster["db_backend"]                   = "mysql";
    dbCluster["migration_required"]           = false;
    dbCluster["migration_supported"]          = true;
    dbCluster["migration_unsupported_reason"] = "";
    readiness["cmon_db_cluster"] = dbCluster;
    commands = S9sRpcReply::poolModeSetupCommands(readiness);
    S9S_COMPARE(commands.size(), 2);
    S9S_COMPARE(commands[0], "s9s pool-controllers --bootstrap-db --log");

    // A migration that failed after cmon ran on MySQL: nothing to retry.
    dbCluster["migration_state"] = "failed";
    readiness["cmon_db_cluster"] = dbCluster;
    commands = S9sRpcReply::poolModeSetupCommands(readiness);
    S9S_COMPARE(commands.size(), 2);
    S9S_COMPARE(commands[0], "s9s pool-controllers --bootstrap-db --log");

    summary = readinessSummary(readiness);
    S9S_VERIFY(summary.contains("the last migration failed"));
    S9S_VERIFY(!summary.contains("before retrying"));
    S9S_VERIFY(!summary.contains("MySQL 8.4 manually"));

    // The same with the outcome reported.
    dbCluster["migration_outcome"] = "failed_after_cutover";
    readiness["cmon_db_cluster"] = dbCluster;
    summary = readinessSummary(readiness);
    S9S_VERIFY(summary.contains("failed after cmon was started on MySQL"));
    S9S_VERIFY(!summary.contains("before retrying"));

    // A completed one is reported as such.
    dbCluster["migration_state"]   = "none";
    dbCluster["migration_outcome"] = "migrated";
    readiness["cmon_db_cluster"] = dbCluster;
    summary = readinessSummary(readiness);
    S9S_VERIFY(summary.contains("Migration              : the last migration completed"));
    dbCluster["migration_outcome"] = "none";

    // A bootstrap job in progress must not be started again.
    dbCluster["migration_state"]       = "none";
    dbCluster["bootstrap_in_progress"] = true;
    readiness["cmon_db_cluster"] = dbCluster;
    commands = S9sRpcReply::poolModeSetupCommands(readiness);
    S9S_COMPARE(commands.size(), 1);
    S9S_COMPARE(commands[0],
            "s9s pool-controllers --add-openbao --nodes=HOST --log");

    summary = readinessSummary(readiness);
    S9S_VERIFY(summary.contains("Bootstrap              : in progress"));

    // The same with the storage ready: pool mode can not be enabled yet, so
    // it is not suggested either.
    S9sVariantList dbOnly;

    dbOnly << S9sVariant("cmon_db_cluster");
    readiness["missing"] = dbOnly;
    commands = S9sRpcReply::poolModeSetupCommands(readiness);
    S9S_VERIFY(commands.empty());

    summary = readinessSummary(readiness);
    S9S_VERIFY(summary.contains("wait for the CC DB cluster bootstrap in progress"));
    S9S_VERIFY(summary.contains("re-check with 's9s pool-controllers --pool-readiness'"));
    S9S_VERIFY(!summary.contains("--set-pool-mode"));

    // MariaDB with the storage ready: the manual migration is the way
    // forward, and pool mode is not suggested yet.
    dbCluster["db_backend"]            = "mariadb";
    dbCluster["migration_required"]    = true;
    dbCluster["bootstrap_in_progress"] = false;
    readiness["cmon_db_cluster"] = dbCluster;
    commands = S9sRpcReply::poolModeSetupCommands(readiness);
    S9S_VERIFY(commands.empty());

    summary = readinessSummary(readiness);
    S9S_VERIFY(summary.contains("To set up the missing CC DB cluster,"));
    S9S_VERIFY(summary.contains("migrate cmon's database to MySQL 8.4 manually"));
    S9S_VERIFY(summary.contains("re-check with 's9s pool-controllers --pool-readiness'"));
    S9S_VERIFY(!summary.contains("--set-pool-mode"));
    S9S_VERIFY(!summary.contains("--migrate-db"));

    // Nothing required missing: now pool mode is suggested.
    readiness["missing"] = S9sVariantList();
    summary = readinessSummary(readiness);
    S9S_VERIFY(summary.contains("Run 's9s pool-controllers --set-pool-mode'"));

    readiness["missing"] = missing;

    // An opted-out prerequisite gets no command; the CC configuration
    // storage has no opt-out.
    dbCluster["db_backend"]            = "mysql";
    dbCluster["migration_required"]    = false;
    dbCluster["migration_supported"]   = true;
    readiness["cmon_db_cluster"] = dbCluster;
    S9sOptions::instance()->m_options["no_require_db_cluster"] = true;
    commands = S9sRpcReply::poolModeSetupCommands(readiness);
    S9S_COMPARE(commands.size(), 1);
    S9S_COMPARE(commands[0], "s9s pool-controllers --add-openbao --nodes=HOST --log");
    S9sOptions::uninit();

    // Nothing to do when not applicable.
    readiness["applicable"] = false;
    commands = S9sRpcReply::poolModeSetupCommands(readiness);
    S9S_VERIFY(commands.empty());

    return true;
}

/**
 * The "mcc_package" prerequisite (clustercontrol-mcc installed) of a
 * getPoolModeReadiness reply: shown in the summary, and while it is missing
 * pool mode is not suggested. No s9s command sets it up.
 */
bool
UtS9sRpcClient::testPoolModeReadinessMccPackage()
{
    S9sVariantMap  readiness;
    S9sVariantMap  dbCluster;
    S9sVariantMap  storage;
    S9sVariantMap  mcc;
    S9sVariantList missing;
    S9sString      summary;

    S9sOptions::uninit();

    dbCluster["ready"]      = true;
    dbCluster["db_backend"] = "mysql";
    storage["ready"]        = true;
    storage["type"]         = "openbao";
    mcc["ready"]            = false;
    mcc["package"]          = "clustercontrol-mcc";
    mcc["reason"]           = "clustercontrol-mcc is not installed on this controller";
    missing << S9sVariant("mcc_package");

    readiness["pool_mode"]       = false;
    readiness["applicable"]      = true;
    readiness["ready"]           = false;
    readiness["missing"]         = missing;
    readiness["cmon_db_cluster"] = dbCluster;
    readiness["config_storage"]  = storage;
    readiness["mcc_package"]     = mcc;

    // Only the package missing: no command, no --set-pool-mode either.
    S9S_VERIFY(S9sRpcReply::poolModeSetupCommands(readiness).empty());
    summary = readinessSummary(readiness);
    S9S_VERIFY(summary.contains("Pool mode readiness: not ready"));
    S9S_VERIFY(summary.contains("MCC package              : missing (clustercontrol-mcc)"));
    S9S_VERIFY(summary.contains("clustercontrol-mcc is not installed on this controller"));
    S9S_VERIFY(summary.contains("To set up the missing MCC package, install the "
                "clustercontrol-mcc package on this host,"));
    S9S_VERIFY(summary.contains("re-check with 's9s pool-controllers --pool-readiness'"));
    S9S_VERIFY(!summary.contains("--set-pool-mode"));

    // Missing together with the storage: the manual step comes with the
    // command list.
    missing << S9sVariant("config_storage");
    storage["ready"]            = false;
    readiness["missing"]        = missing;
    readiness["config_storage"] = storage;
    summary = readinessSummary(readiness);
    S9S_VERIFY(summary.contains("run in this order:\n"
                "  (install the clustercontrol-mcc package on this host)\n"
                "  s9s pool-controllers --add-openbao --nodes=HOST --log\n"));

    // Installed: reported ready, pool mode can be enabled.
    mcc["ready"]             = true;
    mcc["reason"]            = "";
    readiness["mcc_package"] = mcc;
    readiness["missing"]     = S9sVariantList();
    readiness["ready"]       = true;
    summary = readinessSummary(readiness);
    S9S_VERIFY(summary.contains("MCC package              : ready (clustercontrol-mcc)"));
    S9S_VERIFY(summary.contains("Run 's9s pool-controllers --set-pool-mode'"));

    // A cmon older than the check sends no mcc_package: no line for it.
    readiness.erase("mcc_package");
    summary = readinessSummary(readiness);
    S9S_VERIFY(!summary.contains("MCC package"));

    S9sOptions::uninit();
    return true;
}

/**
 * Testing removeOpenBao() (the "pool-controllers --remove-openbao" job): the
 * host and the port go under the keys installOpenBao() uses, and "force" and
 * "purge" are always sent.
 */
bool
UtS9sRpcClient::testRemoveOpenBao()
{
    S9sOptions         *options;
    S9sVariantMap       payload;

    const char *argv1[] = { "/bin/s9s",
                            "pool-controllers",
                            "--remove-openbao",
                            "--nodes=10.16.186.3:8300",
                            "--purge",
                            "--os-user=alvaro",
                            "--os-key-file=/home/alvaro/.ssh/id_ed25519",
                            nullptr };
    int         argc1   = sizeof(argv1) / sizeof(char *) - 1;

    S9sOptions::uninit();
    options = S9sOptions::instance();
    S9S_VERIFY(options->readOptions(&argc1, (char **)argv1));

    S9sRpcClientTester  client;
    S9S_VERIFY(client.removeOpenBao(options));
    payload = client.lastPayload();

    if (isVerbose())
        printDebug(payload);

    S9S_COMPARE(client.uri(0), "/v2/jobs/");
    S9S_COMPARE(payload["operation"], "createJobInstance");
    S9S_COMPARE(
            payload.valueByPath("/job/job_spec/command").toString(),
            "remove_openbao");
    S9S_COMPARE(payload.valueByPath(JOB_DATA "server_address").toString(),
            "10.16.186.3");
    S9S_COMPARE(payload.valueByPath(JOB_DATA "port").toInt(), 8300);
    S9S_COMPARE(payload.valueByPath(JOB_DATA "purge").toBoolean(), true);
    S9S_COMPARE(payload.valueByPath(JOB_DATA "force").toBoolean(), false);
    // The ssh login for the OpenBao host.
    S9S_COMPARE(payload.valueByPath(JOB_DATA "ssh_user").toString(), "alvaro");
    S9S_COMPARE(payload.valueByPath(JOB_DATA "ssh_keyfile").toString(),
            "/home/alvaro/.ssh/id_ed25519");

    // Default port: no "port" key, the controller applies its default.
    const char *argv2[] = { "/bin/s9s",
                            "pool-controllers",
                            "--remove-openbao",
                            "--nodes=10.16.186.3",
                            "--force",
                            nullptr };
    int         argc2   = sizeof(argv2) / sizeof(char *) - 1;

    S9sOptions::uninit();
    options = S9sOptions::instance();
    S9S_VERIFY(options->readOptions(&argc2, (char **)argv2));

    S9sRpcClientTester  client2;
    S9S_VERIFY(client2.removeOpenBao(options));
    payload = client2.lastPayload();

    S9S_VERIFY(!payload.valueByPath("/job/job_spec/job_data").toVariantMap().contains("port"));
    S9S_COMPARE(payload.valueByPath(JOB_DATA "force").toBoolean(), true);
    S9S_COMPARE(payload.valueByPath(JOB_DATA "purge").toBoolean(), false);

    S9sOptions::uninit();
    return true;
}

/**
 * Testing stopOpenBao() and startOpenBao() (the "pool-controllers
 * --stop-openbao/--start-openbao" jobs): the host and the port go under the
 * keys removeOpenBao() uses, no "port" without one, the ssh login is forwarded.
 */
bool
UtS9sRpcClient::testStopStartOpenBao()
{
    S9sOptions         *options;
    S9sVariantMap       payload;

    const char *argv1[] = { "/bin/s9s",
                            "pool-controllers",
                            "--stop-openbao",
                            "--nodes=10.16.186.3:8300",
                            "--os-user=alvaro",
                            "--os-key-file=/home/alvaro/.ssh/id_ed25519",
                            nullptr };
    int         argc1   = sizeof(argv1) / sizeof(char *) - 1;

    S9sOptions::uninit();
    options = S9sOptions::instance();
    S9S_VERIFY(options->readOptions(&argc1, (char **)argv1));

    S9sRpcClientTester  client;
    S9S_VERIFY(client.stopOpenBao(options));
    payload = client.lastPayload();

    if (isVerbose())
        printDebug(payload);

    S9S_COMPARE(client.uri(0), "/v2/jobs/");
    S9S_COMPARE(payload["operation"], "createJobInstance");
    S9S_COMPARE(
            payload.valueByPath("/job/job_spec/command").toString(),
            "stop_openbao");
    S9S_COMPARE(payload.valueByPath("/job/title").toString(), "Stop OpenBao");
    S9S_COMPARE(payload.valueByPath(JOB_DATA "server_address").toString(),
            "10.16.186.3");
    S9S_COMPARE(payload.valueByPath(JOB_DATA "port").toInt(), 8300);
    S9S_COMPARE(payload.valueByPath(JOB_DATA "ssh_user").toString(), "alvaro");
    S9S_COMPARE(payload.valueByPath(JOB_DATA "ssh_keyfile").toString(),
            "/home/alvaro/.ssh/id_ed25519");

    const char *argv2[] = { "/bin/s9s",
                            "pool-controllers",
                            "--start-openbao",
                            "--nodes=10.16.186.3",
                            nullptr };
    int         argc2   = sizeof(argv2) / sizeof(char *) - 1;

    S9sOptions::uninit();
    options = S9sOptions::instance();
    S9S_VERIFY(options->readOptions(&argc2, (char **)argv2));

    S9sRpcClientTester  client2;
    S9S_VERIFY(client2.startOpenBao(options));
    payload = client2.lastPayload();

    S9S_COMPARE(
            payload.valueByPath("/job/job_spec/command").toString(),
            "start_openbao");
    S9S_COMPARE(payload.valueByPath("/job/title").toString(), "Start OpenBao");
    S9S_COMPARE(payload.valueByPath(JOB_DATA "server_address").toString(),
            "10.16.186.3");
    // Default port: no "port" key, the controller applies its default.
    S9S_VERIFY(!payload.valueByPath("/job/job_spec/job_data").toVariantMap().contains("port"));

    S9sOptions::uninit();
    return true;
}

/**
 * Adds to \p expected the login members every job carries without a login
 * option. The unit tests load no config file, so they come from the
 * environment: ssh_user from $USER (absent when it is unset) and ssh_keyfile
 * from $HOME.
 */
static void
addOsCredentials(
        S9sVariantMap &expected)
{
    S9sOptions *options = S9sOptions::instance();

    if (!options->osUser().empty())
        expected["ssh_user"] = options->osUser();

    if (!options->osKeyFile().empty())
        expected["ssh_keyfile"] = options->osKeyFile();
}

/**
 * The job_data of a plain "s9s backup --restore", pinned whole so that new
 * restore options can not change the request of a restore that does not use
 * them.
 */
bool
UtS9sRpcClient::testRestoreBackupPlain()
{
    const char *argv[] = { "/bin/s9s", "backup", "--restore",
                           "--cluster-id=1", "--backup-id=5", nullptr };
    int         argc   = sizeof(argv) / sizeof(char *) - 1;

    S9sOptions::uninit();
    S9S_VERIFY(S9sOptions::instance()->readOptions(&argc, (char **)argv));

    S9sRpcClientTester client;
    S9S_VERIFY(client.restoreBackup());

    S9sVariantMap payload = client.lastPayload();
    S9sVariantMap jobData =
        payload.valueByPath("/job/job_spec/job_data").toVariantMap();
    S9sVariantMap expected;

    expected["backupid"]                      = 5;
    expected["bootstrap"]                     = true;
    expected["backup_datadir_before_restore"] = false;
    addOsCredentials(expected);

    S9S_COMPARE(client.uri(0), "/v2/jobs/");
    S9S_COMPARE(
            payload.valueByPath("/job/job_spec/command").toString(),
            "restore_backup");
    S9S_COMPARE(jobData.toString(), expected.toString());
    S9S_COMPARE((int) jobData.size(), (int) expected.size());

    S9sOptions::uninit();
    return true;
}

/**
 * The job_data of "s9s backup --restore --force", pinned whole: --force adds
 * "force": true to a restore that uses no Elasticsearch option and changes
 * nothing else.
 */
bool
UtS9sRpcClient::testRestoreBackupPlainForce()
{
    const char *argv[] = { "/bin/s9s", "backup", "--restore",
                           "--cluster-id=1", "--backup-id=5", "--force",
                           nullptr };
    int         argc   = sizeof(argv) / sizeof(char *) - 1;

    S9sOptions::uninit();
    S9S_VERIFY(S9sOptions::instance()->readOptions(&argc, (char **)argv));

    S9sRpcClientTester client;
    S9S_VERIFY(client.restoreBackup());

    S9sVariantMap payload = client.lastPayload();
    S9sVariantMap jobData =
        payload.valueByPath("/job/job_spec/job_data").toVariantMap();
    S9sVariantMap expected;

    expected["backupid"]                      = 5;
    expected["bootstrap"]                     = true;
    expected["backup_datadir_before_restore"] = false;
    expected["force"]                         = true;
    addOsCredentials(expected);

    S9S_COMPARE(
            payload.valueByPath("/job/job_spec/command").toString(),
            "restore_backup");
    S9S_COMPARE(jobData.toString(), expected.toString());
    S9S_COMPARE((int) jobData.size(), (int) expected.size());

    S9sOptions::uninit();
    return true;
}

/**
 * The options selecting what an Elasticsearch or OpenSearch restore brings
 * back each set one job_data field, and only when given.
 */
bool
UtS9sRpcClient::testRestoreBackupElastic()
{
    const char *argv1[] = {
        "/bin/s9s", "backup", "--restore", "--cluster-id=1", "--backup-id=5",
        "--elastic-restore-indices=logs-*, metrics",
        "--elastic-restore-rename-pattern=(.+)",
        "--elastic-restore-rename-replacement=restored_$1",
        "--elastic-restore-cluster-state",
        "--elastic-restore-feature-states=security,kibana",
        "--force",
        nullptr };
    int argc1 = sizeof(argv1) / sizeof(char *) - 1;

    S9sOptions::uninit();
    S9S_VERIFY(S9sOptions::instance()->readOptions(&argc1, (char **)argv1));

    {
        S9sRpcClientTester client;
        setControllerVersion(client, "cmon/2.5.2.1");
        S9S_VERIFY(client.restoreBackup());

        S9sVariantMap  payload  = client.lastPayload();
        S9sVariantList indices  =
            payload.valueByPath(JOB_DATA "elastic_restore_indices")
                .toVariantList();
        S9sVariantList features =
            payload.valueByPath(JOB_DATA "elastic_restore_feature_states")
                .toVariantList();

        S9S_VERIFY(payload.valueByPath(JOB_DATA "elastic_restore_indices")
                .isVariantList());
        S9S_COMPARE(indices.size(), 2);
        S9S_COMPARE(indices[0].toString(), "logs-*");
        S9S_COMPARE(indices[1].toString(), "metrics");
        S9S_COMPARE(
                payload.valueByPath(JOB_DATA "elastic_restore_rename_pattern")
                    .toString(),
                "(.+)");
        S9S_COMPARE(
                payload.valueByPath(
                    JOB_DATA "elastic_restore_rename_replacement").toString(),
                "restored_$1");
        S9S_VERIFY(payload.valueByPath(JOB_DATA "elastic_restore_cluster_state")
                .isBoolean());
        S9S_VERIFY(payload.valueByPath(JOB_DATA "elastic_restore_cluster_state")
                .toBoolean());
        S9S_VERIFY(payload.valueByPath(JOB_DATA "elastic_restore_feature_states")
                .isVariantList());
        S9S_COMPARE(features.size(), 2);
        S9S_COMPARE(features[0].toString(), "security");
        S9S_COMPARE(features[1].toString(), "kibana");
        S9S_VERIFY(!payload.valueByPath(JOB_DATA "elastic_restore_full_cluster")
                .toBoolean());
        S9S_VERIFY(payload.valueByPath(JOB_DATA "elastic_restore_full_cluster")
                .isInvalid());
    }

    const char *argv2[] = {
        "/bin/s9s", "backup", "--restore", "--cluster-id=1", "--backup-id=5",
        "--elastic-restore-full-cluster", "--force",
        nullptr };
    int argc2 = sizeof(argv2) / sizeof(char *) - 1;

    S9sOptions::uninit();
    S9S_VERIFY(S9sOptions::instance()->readOptions(&argc2, (char **)argv2));

    {
        S9sRpcClientTester client;
        setControllerVersion(client, "cmon/2.5.2.1");
        S9S_VERIFY(client.restoreBackup());

        S9sVariantMap payload = client.lastPayload();
        S9sVariantMap jobData =
            payload.valueByPath("/job/job_spec/job_data").toVariantMap();

        S9S_VERIFY(jobData.at("elastic_restore_full_cluster").isBoolean());
        S9S_VERIFY(jobData.at("elastic_restore_full_cluster").toBoolean());
        S9S_VERIFY(!jobData.contains("elastic_restore_cluster_state"));
        S9S_VERIFY(!jobData.contains("elastic_restore_indices"));
        S9S_VERIFY(!jobData.contains("elastic_restore_rename_pattern"));
        S9S_VERIFY(!jobData.contains("elastic_restore_rename_replacement"));
        S9S_VERIFY(!jobData.contains("elastic_restore_feature_states"));
    }

    S9sOptions::uninit();
    return true;
}

/**
 * The job's force option comes from --force alone, as in every other job.
 * Restoring the cluster state or the full cluster replaces or deletes data on
 * the target cluster and the controller refuses either without the force
 * option; the client refuses them without --force (see ut_s9soptions), so the
 * user gives the consent, not the client. A rename restore needs --force while
 * the cluster has a closed index. Without --force no restore carries a "force"
 * member.
 */
bool
UtS9sRpcClient::testRestoreBackupElasticForce()
{
    // The options after "s9s backup --restore --cluster-id=1 --backup-id=5"
    // and what the job_data must say about "force".
    struct Case
    {
        const char *options[4];
        const char *force;
    };

    const Case cases[] = {
        { { "--elastic-restore-cluster-state", "--force" }, "true" },
        { { "--elastic-restore-full-cluster", "--force" }, "true" },
        { { "--elastic-restore-full-cluster",
            "--elastic-restore-cluster-state", "--force" }, "true" },
        { { nullptr }, "absent" },
        { { "--elastic-restore-indices=logs-*" }, "absent" },
        { { "--elastic-restore-indices=logs-*",
            "--elastic-restore-rename-pattern=(.+)",
            "--elastic-restore-rename-replacement=r_$1" }, "absent" },
        { { "--elastic-restore-rename-pattern=(.+)",
            "--elastic-restore-rename-replacement=r_$1" }, "absent" },
        // The --force option keeps working on a restore as it always did.
        { { "--force" }, "true" },
        // The --force given for the cluster state is also what lets the
        // rename replace a closed index.
        { { "--elastic-restore-cluster-state",
            "--elastic-restore-rename-pattern=(.+)",
            "--elastic-restore-rename-replacement=r_$1", "--force" },
          "true" },
        { { "--elastic-restore-rename-pattern=(.+)",
            "--elastic-restore-rename-replacement=r_$1", "--force" }, "true" },
        { { "--elastic-restore-indices=logs-*",
            "--elastic-restore-rename-pattern=(.+)",
            "--elastic-restore-rename-replacement=r_$1", "--force" }, "true" },
    };

    for (const Case &testCase : cases)
    {
        const char *argv[] = {
            "/bin/s9s", "backup", "--restore", "--cluster-id=1",
            "--backup-id=5", nullptr, nullptr, nullptr, nullptr, nullptr };
        int         argc = 5;
        S9sString   name = "restore";

        for (const char *option : testCase.options)
        {
            if (option == nullptr)
                continue;

            argv[argc++] = option;
            name += S9sString(" ") + option;
        }

        S9sOptions::uninit();
        S9S_VERIFY(S9sOptions::instance()->readOptions(&argc, (char **)argv));

        S9sRpcClientTester client;
        setControllerVersion(client, "cmon/2.5.2.1");
        S9S_VERIFY(client.restoreBackup());

        S9sVariantMap payload = client.lastPayload();
        S9sVariantMap jobData =
            payload.valueByPath("/job/job_spec/job_data").toVariantMap();
        S9sString     force   = "absent";

        if (jobData.contains("force"))
        {
            force = jobData.at("force").isBoolean() ?
                jobData.at("force").toString() : "not a boolean";
        }

        S9S_COMPARE(name + ": force " + force,
                name + ": force " + testCase.force);
    }

    /*
     * The client sets no force of its own. The option check refuses these
     * without --force, so the request is built here from the options it
     * refused: it must not carry "force".
     */
    const struct { const char *option; const char *key; } refused[] = {
        { "--elastic-restore-cluster-state", "elastic_restore_cluster_state" },
        { "--elastic-restore-full-cluster", "elastic_restore_full_cluster" },
    };

    for (const auto &entry : refused)
    {
        const char *option = entry.option;
        const char *argv[] = {
            "/bin/s9s", "backup", "--restore", "--cluster-id=1",
            "--backup-id=5", option, nullptr };
        int         argc = sizeof(argv) / sizeof(char *) - 1;

        S9sOptions::uninit();
        S9S_VERIFY(!S9sOptions::instance()->readOptions(&argc, (char **)argv));
        S9S_VERIFY(S9sOptions::instance()->getBool(entry.key));

        S9sRpcClientTester client;
        setControllerVersion(client, "cmon/2.5.2.1");
        S9S_VERIFY(client.restoreBackup());

        S9sVariantMap jobData = client.lastPayload()
            .valueByPath("/job/job_spec/job_data").toVariantMap();

        S9S_COMPARE(S9sString(option) + ": force " +
                (jobData.contains("force") ? "present" : "absent"),
                S9sString(option) + ": force absent");
    }

    S9sOptions::uninit();
    return true;
}

/**
 * The minutes a restore waits go to the controller as a JSON integer, which
 * it requires, with or without the full cluster option; without the option no
 * member is sent and the controller keeps its default.
 */
bool
UtS9sRpcClient::testRestoreBackupElasticTimeout()
{
    const auto restoreJobData = [](const char *timeout) -> S9sVariantMap
    {
        const char *argv[] = {
            "/bin/s9s", "backup", "--restore", "--cluster-id=1",
            "--backup-id=5", "--elastic-restore-full-cluster", "--force",
            timeout, nullptr };
        int argc = timeout == nullptr ? 7 : 8;

        S9sOptions::uninit();
        if (!S9sOptions::instance()->readOptions(&argc, (char **)argv))
            return S9sVariantMap();

        S9sRpcClientTester client;
        setControllerVersion(client, "cmon/2.5.2.1");
        if (!client.restoreBackup())
            return S9sVariantMap();

        return client.lastPayload()
            .valueByPath("/job/job_spec/job_data").toVariantMap();
    };

    S9sVariantMap without = restoreJobData(nullptr);
    S9sVariantMap with    =
        restoreJobData("--elastic-restore-timeout-minutes=90");

    S9S_VERIFY(without.contains("elastic_restore_full_cluster"));
    S9S_VERIFY(!without.contains("elastic_restore_timeout_minutes"));

    S9S_VERIFY(with.contains("elastic_restore_timeout_minutes"));
    S9S_VERIFY(with.at("elastic_restore_timeout_minutes").isInt());
    S9S_COMPARE(with.at("elastic_restore_timeout_minutes").toInt(), 90);

    // Decimal, as the client checked it: a leading zero is not octal.
    S9S_COMPARE(
            restoreJobData("--elastic-restore-timeout-minutes=010")
                .at("elastic_restore_timeout_minutes").toInt(),
            10);

    // The option adds that one member and changes nothing else.
    with.erase("elastic_restore_timeout_minutes");
    S9S_COMPARE(with.toString(), without.toString());

    /*
     * A restore without the full cluster option sends the minutes too, and
     * neither the full cluster member nor a force member it did not ask for.
     */
    {
        const char *argv[] = {
            "/bin/s9s", "backup", "--restore", "--cluster-id=1",
            "--backup-id=5", "--elastic-restore-timeout-minutes=45", nullptr };
        int argc = 6;
        S9sRpcClientTester client;
        setControllerVersion(client, "cmon/2.5.2.1");
        S9sVariantMap      plain;

        S9sOptions::uninit();
        S9S_VERIFY(S9sOptions::instance()->readOptions(&argc, (char **)argv));
        S9S_VERIFY(client.restoreBackup());

        plain = client.lastPayload()
            .valueByPath("/job/job_spec/job_data").toVariantMap();
        S9S_VERIFY(plain.at("elastic_restore_timeout_minutes").isInt());
        S9S_COMPARE(plain.at("elastic_restore_timeout_minutes").toInt(), 45);
        S9S_VERIFY(!plain.contains("elastic_restore_full_cluster"));
        S9S_VERIFY(!plain.contains("force"));
    }

    S9sOptions::uninit();
    return true;
}

/**
 * Sets the controller version the client read from the "Server" header of
 * the last reply, as cmon sends it: "cmon/<major>.<minor>.<patch>.<build>".
 */
void
UtS9sRpcClient::setControllerVersion(
        S9sRpcClient    &client,
        const S9sString &serverHeader)
{
    client.m_priv->m_serverHeader = serverHeader;
}

/**
 * A controller before 2.5.2 reads only the backup id of a restore job and
 * ignores the Elasticsearch and OpenSearch restore options, so a subset or
 * rename restore would silently restore the whole snapshot. The client sends
 * these options only to a controller of 2.5.2 or later; for an older
 * controller, or one whose version is not known, it sends nothing. A restore
 * without them is sent to any controller, as before.
 */
bool
UtS9sRpcClient::testRestoreBackupElasticControllerVersion()
{
    const char *elastic[] = {
        "/bin/s9s", "backup", "--restore", "--cluster-id=1", "--backup-id=5",
        "--elastic-restore-indices=logs-*",
        "--elastic-restore-timeout-minutes=45", nullptr };
    const char *plain[] = {
        "/bin/s9s", "backup", "--restore", "--cluster-id=1", "--backup-id=5",
        nullptr };
    const S9sString needs =
        "The --elastic-restore-indices, --elastic-restore-timeout-minutes "
        "options "
        "need ClusterControl controller 2.5.2 or later; ";

    const struct { const char *header; const char *message; } refused[] = {
        { "cmon/2.5.1.12345", "this controller is 2.5.1.12345." },
        { "cmon/2.4.9.1",     "this controller is 2.4.9.1." },
        { "cmon/1.9.9.1",     "this controller is 1.9.9.1." },
        { "cmon/2.5",         "this controller is 2.5." },
        { "cmon/2.5.x.1",     "this controller is 2.5.x.1." },
        { "",                 "this controller's version is not known." },
    };

    for (const auto &entry : refused)
    {
        int argc = sizeof(elastic) / sizeof(char *) - 1;

        S9sOptions::uninit();
        S9S_VERIFY(S9sOptions::instance()->readOptions(&argc, (char **)elastic));

        S9sRpcClientTester client;
        setControllerVersion(client, entry.header);

        S9S_COMPARE(
                S9sString(entry.header) + ": " +
                    (client.restoreBackup() ? "sent" : "refused"),
                S9sString(entry.header) + ": refused");

        // A known version is decided without a request; an unknown one is
        // asked for once, and nothing else is sent.
        S9S_COMPARE(client.uri(0), *entry.header ? "" : "/v2/auth");
        S9S_COMPARE(client.uri(1), "");
        S9S_COMPARE(S9sOptions::instance()->exitStatus(),
                S9sOptions::BadOptions);
        S9S_COMPARE(client.errorString(),
                needs + entry.message + " Nothing was sent.");
    }

    const char *accepted[] = {
        "cmon/2.5.2.1", "cmon/2.5.2.12345", "cmon/2.5.10.1", "cmon/2.6.0.1",
        "cmon/2.10.0.1", "cmon/3.0.0.1" };

    for (const char *header : accepted)
    {
        int argc = sizeof(elastic) / sizeof(char *) - 1;

        S9sOptions::uninit();
        S9S_VERIFY(S9sOptions::instance()->readOptions(&argc, (char **)elastic));

        S9sRpcClientTester client;
        setControllerVersion(client, header);

        S9S_COMPARE(
                S9sString(header) + ": " +
                    (client.restoreBackup() ? "sent" : "refused"),
                S9sString(header) + ": sent");
        S9S_COMPARE(client.uri(0), "/v2/jobs/");
        S9S_COMPARE(client.lastPayload()
                .valueByPath(JOB_DATA "elastic_restore_timeout_minutes")
                .toInt(), 45);
        S9S_COMPARE(S9sOptions::instance()->exitStatus(),
                S9sOptions::ExitOk);
    }

    /*
     * When the client could not log in before the command, no reply has been
     * read and the version is not known yet: it is asked for with one request
     * and the decision is made on its answer.
     */
    const struct { const char *answer; bool sent; const char *message; }
    detected[] = {
        { "cmon/2.5.2.1",     true,  "" },
        { "cmon/2.5.1.12345", false, "this controller is 2.5.1.12345." },
        { "",                 false, "this controller's version is not known." },
    };

    for (const auto &entry : detected)
    {
        int argc = sizeof(elastic) / sizeof(char *) - 1;

        S9sOptions::uninit();
        S9S_VERIFY(S9sOptions::instance()->readOptions(&argc, (char **)elastic));

        S9sRpcClientTester client;
        S9sString          answer = entry.answer;

        setControllerVersion(client, "");
        client.setOnRequest(
                [&client, answer](const S9sString &uri)
                {
                    if (uri == "/v2/auth")
                        setControllerVersion(client, answer);
                });

        S9S_COMPARE(
                answer + ": " +
                    (client.restoreBackup() ? "sent" : "refused"),
                answer + ": " + (entry.sent ? "sent" : "refused"));
        S9S_COMPARE(client.uri(0), "/v2/auth");

        if (entry.sent)
        {
            S9S_COMPARE(client.uri(1), "/v2/jobs/");
            S9S_COMPARE(client.uri(2), "");
            S9S_COMPARE(client.lastPayload()
                    .valueByPath(JOB_DATA "elastic_restore_timeout_minutes")
                    .toInt(), 45);
            S9S_COMPARE(S9sOptions::instance()->exitStatus(),
                    S9sOptions::ExitOk);
        } else {
            S9S_COMPARE(client.uri(1), "");
            S9S_COMPARE(S9sOptions::instance()->exitStatus(),
                    S9sOptions::BadOptions);
            S9S_COMPARE(client.errorString(),
                    needs + entry.message + " Nothing was sent.");
        }
    }

    // One option is named alone.
    {
        const char *argv[] = {
            "/bin/s9s", "backup", "--restore", "--cluster-id=1",
            "--backup-id=5", "--elastic-restore-full-cluster", "--force",
            nullptr };
        int argc = sizeof(argv) / sizeof(char *) - 1;

        S9sOptions::uninit();
        S9S_VERIFY(S9sOptions::instance()->readOptions(&argc, (char **)argv));

        S9sRpcClientTester client;
        setControllerVersion(client, "cmon/2.5.1.1");

        S9S_VERIFY(!client.restoreBackup());
        S9S_COMPARE(client.uri(0), "");
        S9S_COMPARE(client.errorString(),
                "The --elastic-restore-full-cluster option needs "
                "ClusterControl controller 2.5.2 or later; this controller "
                "is 2.5.1.1. Nothing was sent.");
    }

    // A restore without the new options goes to an older controller as before.
    for (const char *header : { "cmon/2.5.1.12345", "" })
    {
        int argc = sizeof(plain) / sizeof(char *) - 1;

        S9sOptions::uninit();
        S9S_VERIFY(S9sOptions::instance()->readOptions(&argc, (char **)plain));

        S9sRpcClientTester client;
        setControllerVersion(client, header);

        S9S_VERIFY(client.restoreBackup());
        S9S_COMPARE(client.uri(0), "/v2/jobs/");
        S9S_COMPARE(
                client.lastPayload()
                    .valueByPath(JOB_DATA "backupid").toInt(), 5);
        S9S_COMPARE(S9sOptions::instance()->exitStatus(),
                S9sOptions::ExitOk);
    }

    S9sOptions::uninit();
    return true;
}

S9S_UNIT_TEST_MAIN(UtS9sRpcClient)

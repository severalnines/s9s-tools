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
 * Foobar is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with Foobar. If not, see <http://www.gnu.org/licenses/>.
 */
#include "s9sunittest.h"

#include <s9srpcclient.h>

#include <functional>

class UtS9sRpcClient : public S9sUnitTest
{
    public:
        UtS9sRpcClient();
        virtual ~UtS9sRpcClient();
        virtual bool runTest(const char *testName = 0);
   
        virtual bool prepareToRunTestCase();
        virtual bool finalizeRunTestCase();

    protected:
        bool testCreate();
        bool testComposeRequest();
        bool testComposeJob();
        bool testGetNextMaintenance();
        bool testGetSqlProcesses();
        bool testGetTopQueries();
        bool testGetDatabases();
        bool testGetTree();
        bool testGetClusterConfig();
        bool testPingController();
        bool testConnectFallbackPort();
        bool testConnectFailoverSkipsFailedHost();
        bool testGetCpuInfo();
        bool testGetCpuStats();
        bool testGetSqlStats();
        bool testGetMemStats();
        bool testGetMemoryStats();
        bool testGetRunningProcesses();
        bool testGetJobInstances();
        bool testKillJobInstance();
        bool testCloneJobInstance();

        bool testGetDbGrowth();

        bool testCreateContainer();
        bool testDeleteContainer();
        bool testStartContainer();
        bool testStopContainer();

        bool testCreateCluster01();
        bool testCreateCluster02();
        bool testCreateCluster03();
        bool testCreateCluster04();
        bool testCreateCluster05();
        bool testCreateCluster06();
        bool testRegisterClickHouse();
        bool testCreateElasticsearchVendor();
        bool testRegisterElasticsearchVendor();
        bool testRegisterElasticsearchMessages();
        bool testElasticVendorPrecheck();
        bool testAddShardClickHouse();
        bool testRemoveShard();
        bool testDropCluster();
        bool testDropClusterUninstallFirst();
        bool testDropClusterUninstallRefused();
        bool testDropClusterPlainUnchanged();
        bool testDropClusterUninstallOutcome();
        bool testDropClusterUninstallTimeout();
        bool testDropClusterUninstallUnreadableEnd();
        bool testEditShard();
        bool testGetAlarmHistory();
        bool testAddShardRejectsNonClickHouseNodes();
        bool testAddNodeClickHouseShardId();
        bool testAddNodeClickHouseShardIdProperty();
        bool testClickHouseLeadingZeroProperties();
        void setClickHouseCreateOptions(const char *nodes);
        bool createRefused(const char *nodes);
        bool testCreateClickHouseFlatUnchanged();
        bool testCreateClickHouseShards();
        bool testCreateClickHouseShardsRefused();
        bool testCreateClickHouseKeeperShardProperties();
        bool testAddShardClickHouseWeight();
        bool testAddShardClickHouseWeightRefused();

        bool testGetAllClusterInfo();
        bool testGetCluster();
        bool testGetClusterShards();
        bool testPing();
        bool testGetMateTypes();
        bool testGetMetaTypeProps();
        bool testGetJobInstance();
        bool testGetJobLog();
        bool testGetAlarm();
        bool testGetAlarmStatistics();
        bool testCreateFailJob();
        bool testCreateSuccessJob();
        bool testDeleteJobInstance();
        bool testRollingRestart();
        bool testRegisterServers();
        bool testUnregisterServers();
        bool testCreateServer();
        bool testSetHost();
        bool testCreateGalera();
        bool testDeployAgentsDefault();
        bool testDeployAgentsNoAgent();
        bool testDeployAgentsAutoAgent();
        bool testCreateReplication();
        bool testCreateNdbCluster();
        bool testAddNode();
        bool testRemoveNode();
        bool testCreateHaproxy();
        bool testComposeBackupJob();
        bool testBackup();
        bool testBackupSchedule();
        bool testSetUserPreferences();
        bool testGetUserPreferences();
        bool testDeleteUserPreferences();

        bool testDatetimeRegex();

        bool testAddPublication();
        bool testModifyPublication();
        bool testDropPublication();
        bool testListPublications();
        bool testAddSubscription();
        bool testModifySubscription();
        bool testDropSubscription();
        bool testListSubscriptions();

        bool testConfigureWal();
        bool testAddController();
        bool testAddDb();
        bool testUpdateCmon();
        bool testDeleteDb();
        bool testListDb();
        bool testAddServicesBundle();
        bool testDeleteServicesBundle();
        bool testServicesBundleControllerId();
        bool testGetServicesBundles();
        bool testAddControllerSite();
        bool testInstallOpenBao();
        bool testListConfigStorage();
        bool testListOpenBaoVersions();
        bool testBootstrapDb();
        bool testGetPoolModeReadiness();
        bool testSetPoolModePrerequisites();
        bool testPoolModeSetupCommands();
        bool testPoolModeReadinessMccPackage();
        bool testRemoveOpenBao();
        bool testStopStartOpenBao();
        bool testRestoreBackupPlain();
        bool testRestoreBackupPlainForce();
        bool testRestoreBackupElastic();
        bool testRestoreBackupElasticForce();
        bool testRestoreBackupElasticTimeout();
        bool testRestoreBackupElasticControllerVersion();

    private:
        static void setControllerVersion(
                S9sRpcClient &client, const S9sString &serverHeader);
        static void setDropUninstallOptions(S9sOptions *options);
};

class S9sRpcClientTester : public S9sRpcClient
{
    public:
        S9sString uri(const uint index) const;
        S9sString payload(const uint index) const;
        S9sVariantMap &lastPayload();
        void setReplyFor(
                const S9sString     &operation,
                const S9sVariantMap &reply);

        void
        setCannedReply(const S9sString &operation, const S9sVariantMap &reply);

        void setCannedFailure(
                const S9sString &operation, const S9sString &errorString);

        int           nRequests(const S9sString &operation) const;
        S9sVariantMap request(const S9sString &operation) const;
        S9sVariantList requests() const;

        void setOnRequest(std::function<void(const S9sString &uri)> hook);

    protected:
       virtual bool 
            doExecuteRequest(
                const S9sString &uri,
                S9sVariantMap &payload,
                S9s::Redirect redirect);

    private:
        S9sVariantList    m_urls;
        S9sVariantList    m_payloads;
        S9sVariantMap     m_lastPayload;
        S9sVariantMap     m_repliesByOperation;
        S9sVariantList    m_requests;
        S9sVariantMap     m_replies;
        S9sVariantMap     m_failures;
        std::function<void(const S9sString &uri)> m_onRequest;
};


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

class UtS9sOptions : public S9sUnitTest
{
    public:
        UtS9sOptions();
        virtual ~UtS9sOptions();
        virtual bool runTest(const char *testName = 0);
    
    protected:
        bool testCreate();
        bool testConfigFile01();
        bool testConfigFile02();
        bool testController();
        bool testDefaultControllerPort();
        bool testRpcTlsAllModes();
        bool testElasticSecurity();
        bool testElasticUpgrade();
        bool testClusterAll();
        bool testElasticConfig();
        bool testElasticDiagnostics();
        bool testReadOptions01();
        bool testAlarmListHistory();
        bool testReadOptions02();
        bool testReadOptions03();
        bool testReadOptions04();
        bool testReadOptions05();
        bool testReadOptions06();
        bool testReadOptions07();
        bool testJobStuck();
        bool testSetNodes();
        bool testPerconaProCluster();
        bool testPostgreSqlReplication();
        bool testPostgreSqlBackupOptions();
        bool testAuditLogEventData();
        bool testExternalBackup();
        bool testConfigureWalOptions();
        bool testAddController();
        bool testAddDb();
        bool testUpdateCmon();
        bool testDeleteDb();
        bool testListDb();
        bool testAddServicesBundle();
        bool testDeleteServicesBundle();
        bool testListServicesBundles();
        bool testServicesBundleOptionErrors();
        bool testAddControllerSite();
        bool testAddOpenBao();
        bool testRemoveOpenBao();
        bool testStopStartOpenBao();
        bool testListOpenBaoOperations();
        bool testPoolModePrerequisites();
        bool testVirtualRouterId();
        bool testRestoreClusterInfoOptions();
        bool testLockAccount();
        bool testUnlockAccount();
        bool testLockUnlockMutualExclusion();
        bool testLockAccountMissingAccount();
        bool testUpdateAccount();
        bool testUpdateAccountMissingAccount();
        bool testUpdateAccountMissingPassword();
        bool testUpdateCreateMutualExclusion();
        bool testAddShard();
        bool testRemoveShard();
        bool testShardId();
        bool testIncludeShardsInfo();
        bool testEditShard();
        bool testElasticRestoreOptions();
        bool testElasticRestoreLists();
        bool testElasticRestoreTimeoutMinutes();
        bool testSnapshotRepositoryRestartNodes();
        bool testUpgradeBackupRepository();
};

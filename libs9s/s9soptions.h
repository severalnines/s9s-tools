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
#pragma once

#define EXPERIMENTAL_CODE


#include "s9sstring.h"
#include "s9svariant.h"
#include "s9svariantmap.h"
#include "s9sconfigfile.h"

class S9sDateTime;
class S9sSshCredentials;

#define PRINT_VERBOSE(...) \
    S9sOptions::printVerbose(__VA_ARGS__)

#define PRINT_ERROR(...) \
    S9sOptions::printError(__VA_ARGS__)

/**
 * Singleton class to handle s9s command line options and settings.
 */
class S9sOptions
{
    public:
        static S9sOptions *instance();
        static void uninit();

        /**
         * An enum for the main modes. When one writes for example 
         * s9s user --list --long
         * the "user" is the main mode.
         */
        enum OperationMode 
        {
            NoMode  = 0,
            Account,
            Backup,
            Cluster,
            Container,
            Job,
            Log,
            Maintenance,
            MetaType,
            Node,
            Process,
            Script,
            Sheet,
            Server,
            Controller,
            Tree,
            User,
            Group,
            Event,
            Alarm,
            Report,
            Replication,
            DbSchema,
            DbVersions,
            CloudCredentials,
            Watchlists,
            Controllers,
        };

        static const int MaxClickHouseShardWeight = 1000;

        enum ExitCodes
        {
            ExitOk          = 0,
            JobFailed       = 1,
            Failed          = 2,
            // Authentication failed.
            AccessDenied    = 3,
            NotFound        = 4,
            // Error communicating with the server.
            ConnectionError = 5,
            // Bad command line options or config file values.
            BadOptions      = 6,
            UnverifiedWrite     = 7,
            IncompleteInventory = 8,
        };

        /**
         * The controller port used when none is configured, and the port
         * older (pre 2.5.1) controllers serve the TLS RPC on, which the client
         * falls back to when the default port does not answer.
         */
        static const int DefaultControllerPort    = 9500;
        static const int DeprecatedControllerPort = 9501;

        bool readOptions(int *argc, char *argv[]);
        bool readElasticOptions(int argc, char *argv[]);
        bool isElasticOperation() const
        {
            return m_options.contains("elastic");
        }
        const S9sVariantMap &elasticOptions() const
        {
            return m_options.at("elastic").toVariantMap();
        }
        const S9sString &commandLine() const;

        bool executeInfoRequest();
        void createConfigFiles();
        bool loadConfigFiles();

        void setController(const S9sString &url);
        S9sString controllerHostName();
        int controllerPort();
        bool isControllerPortDefault();
        S9sString controllerProtocol();
        S9sString controllerPath();

        S9sString controllerUrl(bool withDefaultPort = true);


        S9sString configFile() const;
       
        
        void enableEventType(const S9sString &eventTypeName);
        bool eventTypeEnabled(const S9sString &eventTypeName);
        void enableEventName(const S9sString &eventName);
        void disableEventName(const S9sString &eventName);
        bool eventNameEnabled(const S9sString &eventName);

        bool onlyAscii() const;
        int clientConnectionTimeout() const;
        
        bool density() const;
        bool setPropertiesOption(const S9sString &assignments);
        S9sVariantMap propertiesOption() const;

        bool setNodes(const S9sString &value);
        S9sVariantList nodes() const;

        bool hasProxySql() const;
        bool hasAdminUser() const;
        S9sVariant adminUser() {return m_options.at("admin_user");};
        S9sVariant adminPassword() {return m_options.at("admin_password");};
        bool hasAdminPassword() const;

        bool hasMaxscaleMysqlUser() const;
        S9sVariant maxscaleMysqlUser() {return m_options.at("maxscale_mysql_user");};
        S9sVariant maxscaleMysqlPassword() {return m_options.at("maxscale_mysql_password");};
        bool hasMaxscaleMysqlPassword() const;

        bool hasJobOptions() const;

        bool setSlave(const S9sString &value);
        S9sVariant slave() const;
        bool hasSlave() const;
        
        bool setMaster(const S9sString &value);
        S9sVariant master() const;
        bool hasMaster() const;

        
        bool setServers(const S9sString &value);
        S9sVariantList servers() const;

        bool setContainers(const S9sString &value);
        bool hasContainers() const;
        S9sVariantList containers() const;

        S9sString inputFile() const;
        S9sString outputFile() const;
        S9sString logFile() const;

        S9sString briefJobLogFormat() const;
        S9sString briefLogFormat() const;
        S9sString longLogFormat() const;

        S9sString longJobLogFormat() const;
        S9sString longClusterFormat() const;
        S9sString longNodeFormat() const;
        S9sString shortNodeFormat() const;

        S9sString longBackupFormat() const;
        S9sString longUserFormat() const;
        
        S9sString vendor() const;
        S9sString enterpriseToken() const;
        bool hasEnterpriseToken() const;

        bool hasPerconaProToken() const;
        bool hasPerconaClientId() const;

        S9sString perconaProToken() const;
        S9sString perconaClientId() const;

        bool hasProviderVersion() const;
        S9sString providerVersion(const S9sString &defaultValue = "") const;

        bool hasMinutes() const;
        int minutes() const;
        
        S9sString osSudoPassword() const;
        S9sString osSudoUser() const;
        S9sString osElevation() const;
        bool hasOsElevation() const;

        S9sString accessCheckCmd() const;
        bool      hasAccessCheckCmd() const;

        bool hasSshCredentials();
        S9sSshCredentials
            sshCredentials(
                    const S9sString &categoryName = "",
                    const S9sString &hostName = "");

        S9sString osUser() const;
        S9sString osKeyFile() const;
        S9sString osPassword() const;

        S9sString dbAdminUserName(const S9sString &defaultValue = "") const;
        S9sString dbAdminPassword();
        S9sString replicationUser(const S9sString &defaultValue = "replica-user") const;
        S9sString replicationPassword();
        S9sString sentinelPassword();
        int redisShardedPort() const;
        int redisShardedBusPort() const;
        int redisOrValkeyNodeTimeoutMs() const;
        int redisOrValkeyReplicaValidityFactor() const;
        int valkeyShardedPort() const;
        int valkeyShardedBusPort() const;
        S9sString clusterType() const;
        S9sString formatDateTime(S9sDateTime value) const;
        S9s::AddressType addressType() const;

        S9sString sslCaFile() const;
        S9sString sslCaPass() const;
        S9sString moveCertsDir() const;
        S9sString sslCertFile() const;
        S9sString sslKeyFile() const;

        bool fullUuid() const;

        S9sString schedule() const;
        S9sString recurrence() const;
        
        int timeout() const;
        bool hasTimeout() const;

        int limit() const;
        int offset() const;
        
        int clusterId() const;
        bool hasClusterIdOption() const;
        bool hasClusterIdArgument() const;

        int remoteClusterId() const;
        bool hasRemoteClusterIdOption() const;

        int dbClusterId() const;
        bool hasDbClusterIdOption() const;

        bool removeBackups() const;
        bool hasRemoveBackupsOption() const;
        bool removeCertificates() const;
        bool hasRemoveCertificatesOption() const;

        bool forceOption() const;
        bool hasForceOption() const;

        bool bootstrapOption() const;
        bool hasBootstrapOption() const;

        bool initialStartOption() const;
        bool hasInitialStartOption() const;

        int alarmId() const;
        bool hasAlarmIdOption() const;

        bool hasCredentialIdOption() const;
        bool           hasRestartNodesOption() const;
        S9sVariantList restartNodes() const;
        bool           allowDowntime() const;
        int credentialId() const;
        // pgBackRest multi-repository.
        bool addRepo() const;
        S9sString dropRepo() const;
        S9sString backupRepo() const;
        S9sString repoPath() const;

        bool hasCredentialNameOption() const;
        S9sString credentialName() const;

        bool hasWatchlistIdOption() const;
        int watchlistId() const;

        bool hasWatchlistNameOption() const;
        S9sString watchlistName() const;

        bool hasControllerIdOption() const;
        int controllerId() const;

        bool hasNodeOption() const;
        S9sString node() const;

        bool hasBackupId() const;
        int backupId() const;

        bool hasBackupIdList() const;
        S9sString backupIdList();

        S9sString backupUser() const;
        S9sString backupPassword() const;

        bool setBackupRetention(const S9sString &value);
        bool hasBackupRetention() const;
        int backupRetention() const;

        bool setVirtualRouterId(const S9sString &value);

        bool setCloudRetention(const S9sString &value);
        bool hasCloudRetention() const;
        int cloudRetention() const;

        bool setSafetyCopies(const S9sString &value);
        bool hasSafetyCopies() const;
        int safetyCopies() const;

        bool encryptBackup() const;
        int updateFreq() const;
        S9sString type() const;
        int reportId() const;

        S9sString clusterName() const;
        bool hasClusterNameOption();

        S9sString clusters() const;
        bool hasClustersOption();

        S9sString topics() const;
        bool hasTopicsOption();

        bool hasClusterTypeOption() const;
        bool hasVendorOption() const;

        bool hasJobId() const;
        int jobId() const;
        
        bool hasMessageId() const;
        int messageId() const;

        bool hasLogFormat() const;
        S9sString logFormat() const;
        
        bool hasLogFormatFile() const;
        S9sString logFormatFile() const;
        
        bool hasClusterFormat() const;
        S9sString clusterFormat() const;

        bool hasNodeFormat() const;
        S9sString nodeFormat() const;

        bool hasBackupFormat() const;
        S9sString backupFormat() const;

        bool hasMemory() const;
        S9sString memory() const;

        bool hasContainerFormat() const;
        S9sString containerFormat() const;
        
        bool hasLinkFormat() const;
        S9sString linkFormat() const;
        
        bool hasUserFormat() const;
        S9sString userFormat() const;
        
        bool hasJSonFormat() const;
        S9sString jsonFormat() const;

        S9sString graph() const;

        S9sString userName( const bool tryLocalUserToo = false) const;
        bool hasPassword() const;
        S9sString password() const;

        bool hasOldPassword() const;
        S9sString oldPassword() const;
        
        bool hasNewPassword() const;
        S9sString newPassword() const;

        S9sString privateKeyPath() const;
        S9sString publicKeyPath() const;
        S9sString publicKeyName() const;

        S9sAccount account() const;
        bool setAccount(const S9sString &value);
        S9sString accountName() const;

        bool withDatabase() const;
        bool withTimescaleDb() const;
        S9sString upgradeMethod() const;
        S9sString upgradeToVersion() const;
        bool deleteOldNode() const;
        int upgradeTmpPort() const;
        int ucsPort() const;
        bool preserveConfiguration() const;

        S9sString dbName() const;
        S9sString dbOwner() const;
        S9sString dbTables() const;
        S9sString privileges() const;
        
        S9sString optGroup() const;
        S9sString optName() const;
        S9sString optValue() const;
        S9sString outputDir() const;
        bool noAgent() const;
        bool autoAgent() const;
        bool maskPasswords() const;
        S9sString donor() const;
        S9sString templateName() const;
        S9sString configTemplate(const S9sString &protocol = "") const;
        S9sString token() const;
        bool noInstall() const;
        bool noTerminate() const;
        S9sString masterDelay() const;
        int shardId() const;
        
        S9sString cloudName() const;
        S9sString subnetId() const;
        S9sString vpcId() const;
        S9sString imageName() const;
        S9sString imageOsUser() const;
        S9sVariantList volumes() const;
        bool appendVolumes(const S9sString &stringRep);

        bool force() const;
        bool dry() const;
        bool extended() const;

        bool useInternalRepos() const;
        bool useLocalRepo() const;
        S9sString localRepoName() const;
        bool createLocalRepo() const;
        bool keepFirewall() const;
        S9sString extensions() const;
        S9sString pgHbaPreset() const;
        bool saveAsHbaPreset() const;
        S9sString hbaPresetName() const;
        S9sVariantList pgHbaRules() const;
        bool appendPgHbaRules(const S9sString &stringRep);

        bool uninstall() const;
        bool unregisterOnly() const;

        S9sString tempDirPath() const;
        bool keepTempDir() const;
        
        S9sString subDirectory() const;
        S9sString backupDir() const;
        bool      hasSnapshotRepositoryNameOption() const;
        S9sString snapshotRepositoryName() const;
        bool      hasSnapshotRepositoryTypeOption() const;
        S9sString snapshotRepositoryType() const;
        S9sString snapshotLocation() const;
        bool      hasS3bucketOption() const;
        S9sString s3bucket() const;
        bool      hasS3regionOption() const;
        S9sString s3region() const;
        bool      hasS3AccessKeyIdOption() const;
        S9sString s3AccessKeyId() const;
        bool      hasS3SecretKeyOption() const;
        S9sString s3SecretKey() const;
        bool      hasEndpointOption() const;
        S9sString endpoint() const;
        bool      hasCommentOption() const;
        S9sString comment() const;
        bool      hasUseSsl() const;
        bool      useSsl() const;
        bool      hasInsecureSsl() const;
        bool      insecureSsl() const;
        bool      cloudOnly() const;
        bool      deleteAfterUpload() const;
        bool      hasCloudProviderOption() const;
        S9sString cloudProvider() const;
        S9sString storageHost() const;
        S9sString pitrStopTime() const;
        S9sVariantMap elasticRestoreOptions() const;
        int      clusterDecryptionKey() const;
        S9sString backupMethod() const;
        S9sString backupPath() const;
        S9sString backupSourceAddress() const;
        int compressionLevel() const;
        bool noCompression() const;
        bool pitrCompatible() const;
        bool usePigz() const;
        bool onNode() const;
        bool onController() const;
        S9sString databases() const;
        S9sString excludeTables() const;
        S9sString includeTables() const;
        S9sString schemas() const;
        S9sString excludeSchemas() const;
        bool schemaOnly() const;
        bool dataOnly() const;
        bool noOwner() const;
        bool noPrivileges() const;
      
        bool hasFirewalls() const;
        S9sString firewalls() const;

        S9sString region() const;
        S9sString shellCommand() const;
        
        bool hasJobTags() const;
        S9sVariantList jobTags() const;
        bool setJobTags(const S9sString &value);

        S9sVariantList withTags() const;
        bool setWithTags(const S9sString &value);
        S9sVariantList withoutTags() const;
        bool setWithoutTags(const S9sString &value);

        bool setParallellism(const S9sString &value);
        bool hasParallellism() const;
        int parallellism() const;

        bool setCompressionThreads(const S9sString &value);
        bool hasCompressionThreads() const;
        int compressionThreads() const;

        bool setRetention(const S9sString &value);
        bool hasRetention() const;
        int retention() const;

        bool fullPathRequested() const;
        bool toIndividualFiles() const;
        bool backupDatadir() const;
        S9sString dataDir();

        bool useTls();

        bool isNodeOperation() const;
        bool isLogOperation() const;
        bool isEventOperation() const;
        bool isAlarmOperation() const;
        bool isScriptOperation() const;
        bool isSheetOperation() const;
        bool isServerOperation() const;
        bool isControllerOperation() const;
        bool isTreeOperation() const;
        bool isClusterOperation() const;
        bool isContainerOperation() const;
        bool isJobOperation() const;
        bool isBackupOperation() const;
        bool isProcessOperation() const;
        bool isUserOperation() const;
        bool isGroupOperation() const;
        bool isAccountOperation() const;
        bool isMaintenanceOperation() const;
        bool isMetaTypeOperation() const;
        bool isReportOperation() const;
        bool isReplicationOperation() const;
        bool isDbSchemaOperation() const;
        bool isDbVersionsOperation() const;
        bool isCloudCredentialsOperation() const;
        bool isWatchlistsOperation() const;
        bool isPoolControllersOperation() const;
        bool isListControllers() const;
        bool isPrintDeploymentInfoRequested() const;
        bool isAssignedController() const;
        bool isSetPoolModeRequested() const;
        bool isUnsetPoolModeRequested() const;
        bool isPoolReadiness() const;
        bool noRequireDbCluster() const;
        bool isAddController() const;
        bool isAddDb() const;
        bool isDeleteDb() const;
        bool isListDb() const;
        bool isAddServicesBundle() const;
        bool isDeleteServicesBundle() const;
        bool isListServicesBundles() const;
        S9sString site() const;
        bool isBootstrapDb() const;
        bool isStartController() const;
        bool isStopController() const;
        bool isRemoveController() const;
        bool isUpdateCmon() const;
        bool isNoServicesBundle() const;
        bool isSetMaxClustersCapacityRequested() const;
        int  getMaxClustersCapacity() const;
        bool isAddOpenBao() const;
        bool isRemoveOpenBao() const;
        bool isStopOpenBao() const;
        bool isStartOpenBao() const;
        bool purge() const;
        bool orphanOnly() const;
        bool isListConfigStorage() const;
        bool isListOpenBaoVersions() const;
        bool hasOpenBaoOption() const;
        S9sString openBaoMount() const;
        S9sString openBaoNamespace() const;
        S9sString openBaoPackagePath() const;
        S9sString openBaoPackage() const;
        bool openBaoForceReinit() const;

        bool isGenerateKeyRequested() const;
        S9sString group() const;
        bool createGroup() const;
        bool forcePasswordUpdate() const;
        S9sString lastName() const;
        S9sString firstName() const;
        S9sString title() const;
        S9sString jobTitle() const;
        S9sString testServer() const;
        S9sString backupFailoverHost() const;
        S9sString backupMysqldumpType() const;
        bool extendedInsert() const;

        S9sString emailAddress() const;

        S9sString userPreferencesToSet() const;
        S9sString userPreferencesToDelete() const;
        S9sString confStorage() const;
        S9sString grantedNetworkMask() const;

        bool isHelpRequested() const;
        bool isListRequested() const;
        bool isListQueriesRequested() const;
        bool isTopQueriesRequested() const;
        bool isListDigestsRequested() const;
        bool isTopDigestsRequested() const;
        bool isCurrentRequested() const;
        bool isNextRequested() const;
        bool isEnableCmonHaRequested() const;
        bool isCreateSnapshotRequested() const;
        bool isListPartitionsRequested() const;
        bool isListImagesRequested() const;
        bool isListRegionsRequested() const;
        bool isListSubnetsRequested() const;
        bool isListTemplatesRequested() const;
        bool isListMemoryRequested() const;
        bool isListSchedulesRequested() const;
        bool isDeleteSchedulesRequested() const;
        bool isCreateScheduleRequested() const;
        bool isListSnapshotRepositoryRequested() const;
        bool isCreateSnapshotRepositoryRequested() const;
        bool isDeleteSnapshotRepositoryRequested() const;
        bool isListPgBackRestRepositoriesRequested() const;
        bool isGetAclRequested() const;
        bool isCatRequested() const;
        bool isAccessRequested() const;

        bool isAddAclRequested() const;
        bool isRemoveAclRequested() const;
        bool isAddTagRequested() const;
        bool isRemoveTagRequested() const;

        bool isDbGrowthRequested() const;
        bool isCalculateDbGrowthRequested() const;
        bool isListDbVersionsRequested() const;
        bool isListDb3dVersionsRequested() const;
        bool isUseVendorApiRequested() const;
        bool isGetClusterTypes() const;
        bool isGetVendors() const;
        bool hasDbSchemaDate() const;
        bool hasDbSchemaName() const;
        S9sString dBSchemaDate() const;
        S9sString dBSchemaName() const;

        bool isChOwnRequested() const;
        bool isMkdirRequested() const;
        bool isRmdirRequested() const;
        bool isMkfileRequested() const;
        bool isSaveRequested() const;

        S9sString acl() const;

        bool hasOwner() const;
        S9sString ownerUserName() const;
        S9sString ownerGroupName() const;

        bool isListCloudCredentials() const;
        bool isCreateCloudCredential() const;
        bool isDeleteCloudCredential() const;

        bool isListWatchlists() const;
        bool isCreateWatchlist() const;
        bool isUpdateWatchlist() const;
        bool isDeleteWatchlist() const;

        bool isAddPublicationRequested() const;
        bool isModifyPublicationRequested() const;
        bool isDropPublicationRequested() const;
        bool isListPublicationsRequested() const;
        bool isAddSubscriptionRequested() const;
        bool isDropSubscriptionRequested() const;
        bool isModifySubscriptionRequested() const;
        bool isListSubscriptionsRequested() const;
        int subClusterId() const;
        S9sString subClusterName() const;
        S9sString publicationName() const;
        S9sString publicationDbName() const;
        S9sString subscriptionName() const;
        S9sString subscriptionDbName() const;
        S9sString origin() const;
        bool hasOrigin() const;
        bool isCopyData() const;
        bool hasCopyData() const;
        bool includeAllTables() const;
        bool hasNewPublicationName() const;
        S9sString newPublicationName() const;
        bool hasNewSubscriptionName() const;
        S9sString newSubscriptionName() const;

        bool isListProcessorsRequested() const;
        bool isListNicsRequested() const;
        bool isListDisksRequested() const;
        bool isListGroupsRequested() const;
        bool isListHistoryRequested() const;
        bool isStatRequested() const;
        bool isWatchRequested() const;
        bool isEditRequested() const;
        bool isGetLdapConfigRequested() const;
        bool isSetLdapConfigRequested() const;
        bool isGetClusterInfoCacheStatisticsRequested() const;
        bool isListConfigRequested() const;
        bool isChangeConfigRequested() const;
        bool isUnsetConfigRequested() const;
        bool isPullConfigRequested() const;
        bool isPushConfigRequested() const;
        bool isListPropertiesRequested() const;
        bool isListClusterTypesRequested() const;
        bool isListContainersRequested() const;
        bool isWhoAmIRequested() const;
        bool isListKeysRequested() const;
        bool isAddKeyRequested() const;
        bool isSetRequested() const;
        bool isSetReadOnlyRequested() const;
        bool isSetReadWriteRequested() const;
        bool isChangePasswordRequested() const;

        bool isCreateRequested() const;
        bool isUpdateRequested() const;
        bool isCreateWithJobRequested() const;
        bool isStageRequested() const;
        bool isSynchronous() const;
        bool hasSynchronous() const;
        bool hasFailStopSlave() const;
        bool isSemiSync() const;
        bool hasSemiSync() const;
        bool isToggleSyncRequested() const;
        bool isRegisterRequested() const;
        bool isRefreshRequested() const;
        bool isAllRequested() const;
        bool isAllPoolRequested() const;
        bool excludeHostsInfo() const;
        void setExcludeHostsInfo(bool value);
        bool excludeSheetInfo() const;
        void setExcludeSheetInfo(bool value);
        bool includeContainerInfo() const;
        void setIncludeContainerInfo(bool value);
        bool includeDatabasesInfo() const;
        void setIncludeDatabasesInfo(bool value);
        bool includeShardsInfo() const;
        void setIncludeShardsInfo(bool value);
        bool isRecursiveRequested() const;
        bool isDirectoryRequested() const;
        bool isUnregisterRequested() const;
        bool isInspectRequested() const;
        bool isMoveRequested() const;
        bool isDeleteRequested() const;
        bool isLockRequested() const;
        bool isUnlockRequested() const;
        bool isCloneRequested() const;
        bool isFailRequested() const;
        bool isSuccessRequested() const;
        bool isStuckRequested() const;
        bool isEnableRequested() const;
        bool isSetGroupRequested() const;
        bool isAddToGroupRequested() const;
        bool isRemoveFromGroupRequested() const;
        bool isPasswordResetRequested() const;
        bool setUserPreferencesRequested() const;
        bool getUserPreferencesRequested() const;
        bool deleteUserPreferencesRequested() const;
        bool isDisableRequested() const;
        bool isPingRequested() const;
        bool isPromoteSlaveRequested() const;
        bool isDemoteNodeRequested() const;
        bool isRestoreRequested() const;
        bool isSaveClusterRequested() const;
        bool isRestoreClusterRequested() const;
        bool isSaveControllerRequested() const;
        bool isRestoreControllerRequested() const;
        bool isVerifyRequested() const;
        bool isDeleteOldRequested() const;
        bool isDeleteAllRequested() const;
        bool isRollingRestartRequested() const;
        bool isDisableRecoveryRequested() const;
        bool isEnableRecoveryRequested() const;
        bool isImportConfigRequested() const;
        bool isCollectLogsRequested() const;
        bool isEnableSslRequested() const;
        bool isEnableBinaryLogging() const;
        bool isConfigureWal() const;
        S9sString archiveMode() const;
        S9sString summarizeWal() const;
        bool isDisableSslRequested() const;
        bool isSetupAuditLoggingRequested() const;
        S9sString auditLogEventData() const;
        bool isSetupLogRotateRequested() const;
        bool isCreateReportRequested() const;
        bool isDeployAgentsRequested() const;
        bool isDeployCmonAgentsRequested() const;
        bool isUninstallCmonAgentsRequested() const;
        bool isAddNodeRequested() const;
        bool isAddShardRequested() const;
        bool isRemoveShardRequested() const;
        bool isEditShardRequested() const;
        bool hasShardWeight() const;
        int shardWeight() const;
        bool isDropRowsRequested() const;
        bool isReinstallNodeRequested() const;
        bool isReconfigureNodeRequested() const;
        bool isRemoveNodeRequested() const;
        bool isStopRequested() const;
        bool isUsr1Requested() const;
        bool isStartRequested() const;
        bool isFailoverRequested() const;
        bool isRestartRequested() const;
        bool isRebootRequested() const;
        bool isResetRequested() const;
        bool isCreateAccountRequested() const; 
        bool isGrantRequested() const;
        bool isRevokeRequested() const;
        bool isCheckHostsRequested() const;
        bool isDeleteAccountRequested() const; 
        bool isCreateDatabaseRequested() const; 
        bool isDeleteDatabaseRequested() const; 
        bool isAvailableUpgradesRequested() const; 
        bool isUpgradeClusterRequested() const; 
        bool isCheckPkgUpgradesRequested() const; 
        bool isRenewCertRequested() const;
        bool isListDatabasesRequested() const;
        bool isListFilesRequested() const;
        bool isListBinlogBackupsRequested() const;
        bool isDropRequested() const;
        bool isExecuteRequested() const;
        bool isRunRequested() const;
        bool isKillRequested() const;
        bool isSystemRequested() const;
        bool isTreeRequested() const;
        bool isSyncRequested() const;

        bool isLongRequested() const;
        bool isJsonRequested() const;
        bool isJsonRequestRequested() const;
        bool isTopRequested() const;
        bool isWaitRequested() const;
        bool isBatchRequested() const;
        bool isNoHeaderRequested() const;
        bool isLogRequested() const;
        bool isFollowRequested() const;

        bool isStringMatchExtraArguments(const S9sString &theString) const;
        bool isStringMatchToServerOption(const S9sString &theString) const;
        bool isStringMatchToClientOption(const S9sString &theString) const;

        void addExtraArgument(const S9sString &argument);
        uint nExtraArguments() const;
        S9sVariantList extraArguments() const;
        S9sString extraArgument(uint idx);

        bool useSyntaxHighlight() const;
        bool truncate();
        bool noWrap() const;
        bool humanReadable() const;
        void setHumanReadable(const bool value = true);

        S9sString timeStyle() const;

        bool hasStart() const;
        S9sString start() const;
        
        S9sString begin() const;
        bool hasBegin() const;
        
        S9sString beginRelative() const;
        bool hasBeginRelative() const;

        bool hasEnd() const;
        S9sString end() const;

        S9sString reason() const;
        S9sString uuid() const;

        S9sString from() const;
        S9sString until() const;

        static bool isTerminal();
        static int terminalWidth();
        static int terminalHeight();
        S9sString binaryName() const;
        S9sString errorString() const;
        
        int exitStatus() const;
        void setExitStatus(const S9sOptions::ExitCodes exitStatus);

        bool isVerbose() const;
        void setVerbose(bool value);

        bool isDebug() const;
        bool isWarning() const;

        static void printVerbose(const char *formatString, ...);
        static void printError(const char *formatString, ...);

        void printHelp();
        
        bool getBool(const char *key) const;

        S9sString 
            getString(
                const char *key, 
                const char *defaultValue = "") const;

        int getInt(const char *key) const;        
        S9sVariantMap getVariantMap(const char *key) const;

        S9sString defaultUserConfigFileName() const;
        S9sString defaultSystemConfigFileName() const;

        S9sString userStateFilename() const;
        bool loadStateFile();
        bool writeStateFile();

        bool setState(
                const S9sString    &key,
                const S9sVariant   &value);
        
        S9sVariant getState(const S9sString    &key);
        S9sString license() const;    
     
    private:
        void checkController();
        S9sString controllerSetting(const char *key) const;
        int configuredControllerPort();
        void printHelpGeneric();
        void printHelpCluster();
        void printHelpContainer();
        void printHelpNode();
        void printHelpUser();
        void printHelpGroup();
        void printHelpAccount();
        void printHelpJob();
        void printHelpLog();
        void printHelpEvent();
        void printHelpAlarm();
        void printHelpReport();
        void printHelpReplication();
        void printHelpDbSchema();
        void printHelpDbVersions();
        void printHelpCloudCredentials();
        void printHelpWatchlists();
        void printHelpControllers();
        void printHelpProcess();
        void printHelpBackup();
        void printHelpMaintenance();
        void printHelpMetaType();
        void printHelpScript();
        void printHelpSheet();
        void printHelpServer();
        void printHelpController();
        void printHelpTree();

        bool readOptionsNoMode(int argc, char *argv[]);
        
        bool readOptionsNode(int argc, char *argv[]);
        bool checkOptionsNode();

        bool readOptionsBackup(int argc, char *argv[]);
        bool checkOptionsBackup();

        bool readOptionsCluster(int argc, char *argv[]);
        bool checkOptionsCluster();
        
        bool readOptionsContainer(int argc, char *argv[]);
        bool checkOptionsContainer();

        bool readOptionsJob(int argc, char *argv[]);
        bool checkOptionsJob();

        bool readOptionsProcess(int argc, char  *argv[]);
        bool checkOptionsProcess();
        
        bool readOptionsUser(int argc, char *argv[]);
        bool checkOptionsUser();
        
        bool readOptionsGroup(int argc, char *argv[]);
        bool checkOptionsGroup();
        
        bool readOptionsAccount(int argc, char *argv[]);
        bool checkOptionsAccount();

        bool readOptionsMaintenance(int argc, char *argv[]);
        bool checkOptionsMaintenance();

        bool readOptionsScript(int argc, char *argv[]);
        bool checkOptionsScript();
        
        bool readOptionsSheet(int argc, char *argv[]);
        bool checkOptionsSheet();
        
        bool readOptionsServer(int argc, char *argv[]);
        bool checkOptionsServer();
        
        bool readOptionsController(int argc, char *argv[]);
        bool checkOptionsController();
        
        bool readOptionsTree(int argc, char *argv[]);
        bool checkOptionsTree();

        bool readOptionsMetaType(int argc, char *argv[]);
        bool checkOptionsMetaType();
        
        bool readOptionsLog(int argc, char *argv[]);
        bool checkOptionsLog();
        
        bool readOptionsEvent(int argc, char *argv[]);
        bool checkOptionsEvent();
        
        bool readOptionsAlarm(int argc, char *argv[]);
        bool checkOptionsAlarm();
        
        bool readOptionsReport(int argc, char *argv[]);
        bool checkOptionsReport();
        
        bool readOptionsReplication(int argc, char *argv[]);
        bool checkOptionsReplication();

        bool readOptionsDbSchema(int argc, char *argv[]);
        bool checkOptionsDbSchema();

        bool readOptionsDbVersions(int argc, char *argv[]);
        bool checkOptionsDbVersions();

        bool readOptionsCloudCredentials(int argc, char *argv[]);
        bool checkOptionsCloudCredentials();

        bool readOptionsWatchlists(int argc, char *argv[]);
        bool checkOptionsWatchlists();

        bool readOptionsControllers(int argc, char *argv[]);
        bool checkOptionsControllers();

        bool setMode(const S9sString &modeName);

        S9sOptions();
        ~S9sOptions();

        static S9sString   sm_defaultUserConfigFileName;
        static S9sString   sm_defaultSystemConfigFileName;
        static S9sOptions *sm_instance;

    private:
        S9sMap<S9sString, OperationMode> m_modes;
        S9sFileName          m_myName;
        OperationMode        m_operationMode;
        int                  m_exitStatus;
        S9sString            m_errorMessage;
        S9sVariantMap        m_options;
        S9sConfigFile        m_userConfig;
        S9sConfigFile        m_systemConfig;
        S9sVariantList       m_extraArguments;
        S9sVariantMap        m_state;
        /* Reconstructed command line for debugging purposes. */
        S9sString            m_allOptions;

    friend class UtS9sOptions;
    friend class UtS9sRpcClient;
    friend class UtS9sRpcReply;
};

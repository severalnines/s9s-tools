/*
 * Severalnines Tools
 * Copyright (C) 2018-present Severalnines AB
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
#include "s9soptions.h"

#include "config.h"
#include "s9snode.h"
#include "s9saccount.h"
#include "s9sfile.h"
#include "s9sregexp.h"
#include "s9sdir.h"
#include "s9srsakey.h"
#include "s9sdatetime.h"
#include "s9scontainer.h"
#include "s9ssshcredentials.h"

#include <sys/ioctl.h>
#include <stdio.h>
#include <cstdlib>
#include <cerrno>
#include <vector>
#include <climits>
#include <set>
#include <getopt.h>
#include <stdarg.h>
#include <unistd.h>
#include <cctype>
#include <fnmatch.h>

// for build/version info
#include "../config.h"

//#define DEBUG
//#define WARNING
#include "s9sdebug.h"

S9sOptions *S9sOptions::sm_instance = 0;
S9sString   S9sOptions::sm_defaultUserConfigFileName;
S9sString   S9sOptions::sm_defaultSystemConfigFileName;

enum S9sOptionType
{
    OptionRpcTls = 1000,
    OptionPrintJson,
    OptionPrintRequest,
    OptionColor,
    OptionConfigFile,
    OptionTop,
    OptionUpdateFreq,
    OptionBatch,
    OptionNoHeader,
    OptionNodes,
    OptionClusters,
    OptionSlave,
    OptionFailStopSlave,
    OptionMaster,
    OptionServers,
    OptionContainers,
    OptionAddNode,
    OptionAddShard,
    OptionRemoveShard,
    OptionEditShard,
    OptionShardWeight,
    OptionDropRows,
    OptionReinstallNode,
    OptionReconfigureNode,
    OptionRemoveNode,
    OptionJobId,
    OptionSet,
    OptionChangePassword,
    OptionDrop,
    OptionOsUser,
    OptionOsKeyFile,
    OptionOsPassword,
    OptionOsSudoPassword,
    OptionOsSudoUser,
    OptionOsElevation,
    OptionAccessCheckCmd,
    OptionProviderVersion,
    OptionProperties,
    OptionVendor,
    OptionEnterpriseToken,
    OptionPerconaProToken,
    OptionPerconaClientId,
    OptionCreate,
    OptionCreateWithJob,
    OptionSync,
    OptionStage,
    OptionSynchronous,
    OptionSemiSync,
    OptionToggleSync,
    OptionDelete,
    OptionUpdateAccount,
    OptionClone,
    OptionEnable,
    OptionDisable,
    OptionSetGroup,
    OptionAddToGroup,
    OptionRemoveFromGroup,
    OptionPasswordReset,
    OptionDbAdmin,
    OptionDbAdminPassword,
    OptionReplUser,
    OptionReplPassword,
    OptionSentinelPassword,
    OptionRedisShardedPort,
    OptionRedisShardedBusPort,
    OptionRedisOrValkeyNodeTimeoutMs,
    OptionRedisOrValkeyReplicaValidityFactor,
    OptionValkeyShardedPort,
    OptionValkeyShardedBusPort,
    OptionClusterType,
    OptionStop,
    OptionPromoteSlave,
    OptionReset,
    OptionDemoteNode,
    OptionHelp,
    OptionTimeStyle,
    OptionWait,
    OptionSaveCluster,
    OptionRestoreCluster,
    OptionSaveController,
    OptionRestoreController,
    OptionRestore,
    OptionVerify,
    OptionDeleteOld,
    OptionDeleteAll,
    OptionDbClusterId,
    OptionBackupId,
    OptionBackupIdList,
    OptionBackupMethod,
    OptionBackupPath,
    OptionBackupSourceAddress,
    OptionBackupDirectory,
    OptionIncludeSchemas,
    OptionExcludeSchemas,
    OptionSchemaOnly,
    OptionDataOnly,
    OptionNoOwner,
    OptionNoPrivileges,
    OptionPitrStopTime,
    OptionClusterDecryptionKey,
    OptionElasticUpgradeBackup,
    OptionElasticRestoreIndices,
    OptionElasticRestoreRenamePattern,
    OptionElasticRestoreRenameReplacement,
    OptionElasticRestoreClusterState,
    OptionElasticRestoreFeatureStates,
    OptionElasticRestoreFullCluster,
    OptionElasticRestoreTimeoutMinutes,
    OptionKeepTempDir,
    OptionTempDirPath,
    OptionSnapshotRepo,
    OptionSnapshotRepoType,
    OptionSnapshotLocation,
    OptionAddRepo,
    OptionDropRepo,
    OptionBackupRepo,
    OptionRepoPath,
    OptionS3Bucket,
    OptionS3Region,
    OptionS3AccessKeyId,
    OptionS3SecretKey,
    OptionEndpoint,
    OptionUseSsl,
    OptionInsecureSsl,
    OptionComment,
    OptionOnlyCloud,
    OptionDeleteAfterUpload,
    OptionCloudProvider,
    OptionStorageHost,
    OptionSubDirectory,
    OptionBackupEncryption,
    OptionBackupUser,
    OptionBackupPassword,
    OptionSchedule,
    OptionRecurrence,
    OptionTimeout,
    OptionSubclusterId,
    OptionSubclusterName,
    OptionPublicationName,
    OptionPublicationDbName,
    OptionSubscriptionName,
    OptionSubscriptionDbName,
    OptionAddPublication,
    OptionModifyPublication,
    OptionDropPublication,
    OptionListPublications,
    OptionAddSubscription,
    OptionModifySubscription,
    OptionDropSubscription,
    OptionListSubscriptions,
    OptionIncludeAllTables,
    OptionNewPublicationName,
    OptionNewSubscriptionName,
    OptionSubscriptionOrigin,
    OptionSubscriptionCopyData,
    OptionPing,
    OptionGroup,
    OptionCreateGroup,
    OptionForcePasswordUpdate,
    OptionFirstName,
    OptionEmailAddress,
    OptionLastName,
    OptionPreferences,
    OptionPreferencesToSet,
    OptionGetPreferences,
    OptionPreferencesToDelete,
    OptionTitle,
    OptionJobTitle,
    OptionStart,
    OptionFailover,
    OptionRestart,
    OptionReboot,
    OptionEnd,
    OptionReason,
    OptionUninstall,
    OptionUnregisterOnly,
    OptionRemoveBackups,
    OptionRemoveCertificates,
    OptionUuid,
    OptionDateFormat,
    OptionFullUuid,
    OptionWhoAmI,
    OptionListProperties,
    OptionListClusterTypes,
    OptionListContainers,
    OptionType,
    OptionCompressionLevel,
    OptionNoCompression,
    OptionPitrCompatible,
    OptionUsePigz,
    OptionOnNode,
    OptionOnController,
    OptionDatabases,
    OptionExcludeTables,
    OptionIncludeTables,
    OptionParallellism,
    OptionCompressionThreads,
    OptionBackupRetention,
    OptionCloudRetention,
    OptionSafetyCopies,
    OptionKeep,
    OptionFullPath,
    OptionMemory,
    OptionStat,
    OptionWatch,
    OptionEdit,
    OptionCreateAccount,
    OptionGrant,
    OptionRevoke,
    OptionLock,
    OptionUnlock,
    OptionCheckHosts,
    OptionDeleteAccount,
    OptionCreateDatabase,
    OptionDeleteDatabase,
    OptionAvailableUpgrades,
    OptionUpgradeCluster,
    OptionElasticUpgradeMode,
    OptionElasticTargetVersion,
    OptionAllowDowntime,
    OptionCheckPkgUpgrades,
    OptionListDatabases,
    OptionListFiles,
    OptionListBinlogBackups,
    OptionAccount,
    OptionWithDatabase,
    OptionObjects,
    OptionPrivileges,
    OptionDbName,
    OptionDbOwner,
    OptionDbTables,
    OptionOptGroup,
    OptionOptName,
    OptionOptValue,
    OptionListConfig,
    OptionGetLdapConfig,
    OptionGetClusterInfoCacheStatistics,
    OptionSetLdapConfig,
    OptionChangeConfig,
    OptionUnsetConfig,
    OptionPullConfig,
    OptionPushConfig,
    OptionExecute,
    OptionRun,
    OptionKill,
    OptionSystem,
    OptionTree,
    OptionOutputDir,
    OptionLogFormat,
    OptionLogFormatFile,
    OptionFrom,
    OptionUntil,
    OptionForce,
    OptionBootstrap,
    OptionInitialStart,
    OptionExtended,
    OptionDry,
    OptionDebug,
    OptionWarning,
    OptionClusterFormat,
    OptionNodeFormat,
    OptionBackupFormat,
    OptionUserFormat,
    OptionJSonFormat,
    OptionContainerFormat,
    OptionLinkFormat,
    OptionGraph,
    OptionBegin,
    OptionBeginRelative,
    OptionMinutes,
    OptionOnlyAscii,
    OptionDensity,
    OptionRollingRestart,
    OptionDisableRecovery,
    OptionEnableRecovery,
    OptionCollectLogs,
    OptionImportConfig,
    OptionEnableSsl,
    OptionDisableSsl,
    OptionCreateReport,
    OptionNoAgent,
    OptionAutoAgent,
    OptionMaskPasswords,
    OptionDeployAgents,
    OptionDeployCmonAgents,
    OptionUninstallCmonAgents,
    OptionLimit,
    OptionOffset,
    OptionRegister,
    OptionUnregister,
    OptionInspect,
    OptionMove,
    OptionOldPassword,
    OptionNewPassword,
    OptionListKeys,
    OptionAddKey,
    OptionPublicKeyFile,
    OptionPublicKeyName,
    OptionPrivateKeyFile,
    OptionKeyName,
    OptionListGroups,
    OptionListPartitions,
    OptionListProcessors,
    OptionListMemory,
    OptionListSchedules,
    OptionDeleteSchedules,
    OptionCreateSchedule,
    OptionGetAcl,
    OptionCat,
    OptionAddAcl,
    OptionRemoveAcl,
    OptionAddTag,
    OptionTag,
    OptionRemoveTag,
    OptionChOwn,
    OptionMkdir,
    OptionRmdir,
    OptionMkfile,
    OptionSave,
    OptionCreateSnapshot,
    OptionEnableCmonHa,
    OptionAcl,
    OptionOwner,
    OptionListNics,
    OptionListDisks,
    OptionDonor,
    OptionRefresh,
    OptionAll,
    OptionAllPool,
    OptionExcludeHostsInfo,
    OptionExcludeSheetInfo,
    OptionIncludeContainerInfo,
    OptionIncludeDatabasesInfo,
    OptionIncludeShardsInfo,
    OptionFail,
    OptionSuccess,
    OptionStuck,
    OptionAccess,
    OptionTemplate,
    OptionSubnetId,
    OptionVpcId,
    OptionVolumes,
    OptionCloud,
    OptionImage,
    OptionImageOsUser,
    OptionIndividualFiles,
    OptionTestServer,
    OptionDataDir,
    OptionBackupDatadir,

    OptionListImages,
    OptionListRegions,
    OptionListSubnets,
    OptionListTemplates,

    OptionSetupAudit,
    OptionAuditLogEventData,

    OptionEventCluster,
    OptionEventJob,
    OptionEventHost,
    OptionEventMaintenance,
    OptionEventAlarm,
    OptionEventFile,
    OptionEventDebug,
    OptionEventLog,

    OptionWithNoName,
    OptionWithCreated,
    OptionWithDestroyed,
    OptionWithChanged,
    OptionWithStarted,
    OptionWithEnded,
    OptionWithStateChanged,
    OptionWithUserMessage,
    OptionWithLogMessage,
    OptionWithMeasurements,

    OptionNoNoName,
    OptionNoCreated,
    OptionNoDestroyed,
    OptionNoChanged,
    OptionNoStarted,
    OptionNoEnded,
    OptionNoStateChanged,
    OptionNoUserMessage,
    OptionNoLogMessage,
    OptionNoMeasurements,

    OptionUseInternalRepos,
    OptionCreateLocalRepo,
    OptionLocalRepoName,
    OptionKeepFirewall,
    OptionWithSsl,
    OptionWithoutSsl,

    OptionJobTags,
    OptionWithTags,
    OptionWithoutTags,

    OptionShowDefined,
    OptionShowRunning,
    OptionShowScheduled,
    OptionShowAborted,
    OptionShowFinished,
    OptionShowFailed,
    OptionFirewalls,
    OptionSortByMemory,
    OptionSortByTime,
    OptionOutputFile,
    OptionInputFile,
    OptionRegion,
    OptionShellCommand,

    OptionAlarmId,
    OptionLogFile,
    OptionCredentialId,
    OptionCredentialName,
    OptionCreateSnaphotRepository,
    OptionRestartNodes,
    OptionListSnaphotRepository,
    OptionDeleteSnaphotRepository,
    OptionListPgBackRestRepositories,

    OptionConfigTemplate,
    OptionHaProxyConfigTemplate,
    OptionNoInstall,
    OptionMasterDelay,
    OptionShardId,
    OptionNoTerminate,
    OptionNdbDataMemoryRatio,
    OptionWithTimescaleDb,
    OptionUpgradeToVersion,
    OptionUpgradeMethod,
    OptionDeleteOldNode,
    OptionUpgradeTmpPort,
    OptionUCSPort,
    OptionToken,
    OptionNoWrap,
    OptionRemoteClusterId,
    OptionPreserveConfiguration,

    OptionReportId,
    OptionMessageId,
    OptionSetReadOnly,
    OptionSetReadWrite,

    OptionEnableBinaryLogging,
    OptionConfigureWal,
    OptionArchiveMode,
    OptionSummarizeWal,
    OptionUsr1,
    OptionNext,
    OptionCurrent,

    OptionListQueries,
    OptionTopQueries,
    OptionServer,
    OptionClient,
    OptionListDigests,
    OptionTopDigests,

    OptionPrivate,
    OptionAdminUser,
    OptionAdminPassword,
    OptionMonitorUser,
    OptionMonitorPassword,
    OptionDontImportAccounts,
    OptionMaxscaleMysqlUser,
    OptionMaxscaleMysqlPassword,

    OptionSslCertFile,
    OptionSslKeyFile,
    OptionSslCaFile,
    OptionSslCaPass,
    OptionMoveCertsDir,

    OptionVirtualIp,
    OptionEthInterface,
    OptionVirtualRouterId,
    OptionLicense,
    OptionRenewCert,

    OptionDbSchemaCalculateDbGrowth,
    OptionDbSchemaDbGrowth,
    OptionDbSchemaDate,
    OptionDbSchemaName,
    OptionSetupLogRotate,
    OptionDbVersionsList,
    OptionDb3dVersionsList,
    OptionUseVendorApi,
    OptionClusterTypes,
    OptionVendors,
    OptionCloudCredentialsList,
    OptionCloudCredentialsCreate,
    OptionCloudCredentialsDelete,

    OptionWatchlistsList,
    OptionWatchlistCreate,
    OptionWatchlistUpdate,
    OptionWatchlistDelete,
    OptionWatchlistId,
    OptionWatchlistName,
    OptionWatchlistTopics,
    OptionWatchlistClusters,
    OptionWatchlistPageBy,
    OptionWatchlistGrid,
    OptionWatchlistOwnerId,
    OptionWatchlistProperties,

    OptionAddController,
    OptionAddDb,
    OptionDeleteDb,
    OptionListDb,
    OptionAddServicesBundle,
    OptionDeleteServicesBundle,
    OptionListServicesBundles,
    OptionSite,
    OptionBootstrapDb,
    OptionPoolReadiness,
    OptionNoRequireDbCluster,
    OptionNode,
    OptionControllersList,
    OptionPrintDeploymentInfo,
    OptionAssignedController,
    OptionControllerId,
    OptionSetPoolMode,
    OptionUnsetPoolMode,
    OptionConfStorage,
    OptionGrantedNetworkMask,
    OptionStartController,
    OptionStopController,
    OptionRemoveController,
    OptionUpdateCmon,
    OptionNoServicesBundle,
    OptionSetMaxClustersCapacity,
    OptionAddOpenBao,
    OptionRemoveOpenBao,
    OptionStopOpenBao,
    OptionStartOpenBao,
    OptionPurge,
    OptionOrphanOnly,
    OptionListConfigStorage,
    OptionListOpenBaoVersions,
    OptionOpenBaoMount,
    OptionOpenBaoNamespace,
    OptionOpenBaoPackagePath,
    OptionOpenBaoPackage,
    OptionOpenBaoForceReinit,
    OptionListHistory,

    OptionExtensions,
    OptionPgHbaRules,
    OptionPgHbaPreset,
    OptionSaveAsHbaPreset,
    OptionHbaPresetName
};

/**
 * The default constructor, nothing to see here.
 */
S9sOptions::S9sOptions() :
    m_operationMode(NoMode),
    m_exitStatus(EXIT_SUCCESS)
{
    S9sString   theString;
    const char *tmp;

    sm_instance = this;

    /*
     * Setting up some internals that we use later.
     */
    m_modes["backup"]       = Backup;
    m_modes["cluster"]      = Cluster;
    m_modes["container"]    = Container;
    m_modes["job"]          = Job;
    m_modes["log"]          = Log;
    m_modes["maintenance"]  = Maintenance;
    m_modes["metatype"]     = MetaType;
    m_modes["node"]         = Node;
    m_modes["process"]      = Process;
    m_modes["script"]       = Script;
    m_modes["sheet"]        = Sheet;
    m_modes["server"]       = Server;
    m_modes["controller"]   = Controller;
    m_modes["tree"]         = Tree;
    m_modes["user"]         = User;
    m_modes["group"]        = Group;
    m_modes["account"]      = Account;
    m_modes["event"]        = Event;
    m_modes["alarm"]        = Alarm;
    m_modes["report"]       = Report;
    m_modes["replication"]  = Replication;
    m_modes["dbschema"]     = DbSchema;
    
    // This helps to fix some typos I always had in the command line.
    m_modes["backups"]      = Backup;
    m_modes["clusters"]     = Cluster;
    m_modes["containers"]   = Container;
    m_modes["jobs"]         = Job;
    m_modes["logs"]         = Log;
    m_modes["maintenances"] = Maintenance;
    m_modes["maint"]        = Maintenance;
    m_modes["metatypes"]    = MetaType;
    m_modes["nodes"]        = Node;
    m_modes["processes"]    = Process;
    m_modes["scripts"]      = Script;
    m_modes["sheets"]       = Sheet;
    m_modes["servers"]      = Server;
    m_modes["controllers"]  = Server;
    m_modes["users"]        = User;
    m_modes["groups"]       = Group;
    m_modes["accounts"]     = Account;
    m_modes["events"]       = Event;
    m_modes["alarms"]       = Alarm;
    m_modes["reports"]      = Report;
    m_modes["replications"] = Replication;
    m_modes["dbversions"]   = DbVersions;
    m_modes["cloud-credentials"] = CloudCredentials;
    m_modes["watchlists"]   = Watchlists;
    m_modes["pool-controllers"] = Controllers;

    /*
     * Reading environment variables and storing them as settings.
     */
    tmp = getenv("CMON_CONTROLLER");
    if (tmp)
    {
        setController(tmp);
    }

    theString = getenv("CMON_CLUSTER_ID");
    if (!theString.empty())
    {
        m_options["cluster_id"] = theString.toInt();
    }
}

/**
 * The destructor of the singleton.
 */
S9sOptions::~S9sOptions()
{
    sm_instance = NULL;
}

/**
 * The usual instance() function or the singleton.
 */
S9sOptions *
S9sOptions::instance()
{
    if (!sm_instance)
        sm_instance = new S9sOptions;

    return sm_instance;
}

/**
 * This method should be called before exiting the application to destroy the
 * singleton instance.
 */
void 
S9sOptions::uninit()
{
    if (sm_instance)
    {
        delete sm_instance;
        sm_instance = 0;
    }
}

/**
 * The idea is that we create a configuration file template if the config file
 * does not exists. The template then can be used to create a config file.
 */
void
S9sOptions::createConfigFiles()
{
    S9sFile  userFile(defaultUserConfigFileName());
    S9sDir   userDir(S9sFile::dirname(userFile.path()));

    if (!userDir.exists())
        userDir.mkdir();

    if (!userDir.exists())
        return;

    if (!configFile().empty() || userFile.exists())
        return;

    userFile.fprintf("[global]\n");
    userFile.fprintf("# controller=https://localhost:9500\n");
    userFile.fprintf("\n");

    userFile.fprintf("#\n");
    userFile.fprintf("# Information about the user for the controller to \n");
    userFile.fprintf("# access the nodes.\n");
    userFile.fprintf("#\n");
    userFile.fprintf("# os_user          = some_user\n");
    userFile.fprintf("# os_sudo_password = some_password\n");
    userFile.fprintf("# os_key_file      = /home/some_user/.ssh/id_rsa\n");
    userFile.fprintf("\n");
}

S9sString
S9sOptions::defaultUserConfigFileName() const
{
    // This is for testing.
    if (!sm_defaultUserConfigFileName.empty())
        return sm_defaultUserConfigFileName;

    if (getenv("S9S_USER_CONFIG") != NULL)
        return S9sString(getenv("S9S_USER_CONFIG"));

    return S9sString("~/.s9s/s9s.conf");
}

S9sString
S9sOptions::defaultSystemConfigFileName() const
{
    // This is for testing.
    if (!sm_defaultSystemConfigFileName.empty())
        return sm_defaultSystemConfigFileName;

    if (getenv("S9S_SYSTEM_CONFIG") != NULL)
        return S9sString(getenv("S9S_SYSTEM_CONFIG"));

    return S9sString("/etc/s9s.conf");
}

S9sString
S9sOptions::userStateFilename() const
{
    return S9sString("~/.s9s/s9s.state");
}

bool
S9sOptions::loadStateFile()
{
    S9sString fileName = userStateFilename();
    S9sFile   file(fileName);
    S9sString content;

    if (!file.exists())
        return false;

    PRINT_LOG("Loading state file '%s'.", STR(fileName));
    if (!file.readTxtFile(content))
    {
        PRINT_LOG("%s.", STR(file.errorString()));
        return false;
    }

    PRINT_LOG("State file: %s", STR(content));
    if (!m_state.parse(STR(content)))
    {
        PRINT_LOG("Error parsing state file.");
        return false;
    }

    return true;
}

bool
S9sOptions::writeStateFile()
{
    S9sString fileName = userStateFilename();
    S9sFile   file(fileName);
    S9sString content = m_state.toString();
    bool      success;

    PRINT_LOG("Writing state file '%s'.", STR(fileName));
    success = file.writeTxtFile(content);
    if (!success)
    {
        PRINT_LOG("ERROR: %s", STR(file.errorString()));
    }

    return success;
}

bool
S9sOptions::setState(
        const S9sString    &key,
        const S9sVariant   &value)
{
    m_state[key] = value;
    return writeStateFile();
}

S9sVariant
S9sOptions::getState(
        const S9sString    &key)
{
    if (m_state.contains(key))
        return m_state.at(key);

    return S9sVariant();
}

/**
 * \returns false if there was any error with the configuration file(s), true if
 *   everything went well (even if there are no configuration files).
 */
bool
S9sOptions::loadConfigFiles()
{
    S9sFile userConfig(defaultUserConfigFileName());
    S9sFile systemConfig(defaultSystemConfigFileName());
    bool    success;

    m_userConfig   = S9sConfigFile();
    m_systemConfig = S9sConfigFile();

    const auto validController = [this]()
    {
        if (getString("elastic_upgrade_mode").empty()
            || m_options.contains("controller"))
            return true;
        for (auto *config : { &m_userConfig, &m_systemConfig })
        {
            const auto url  = config->variableValue("controller").toLower();
            const auto host = config->variableValue("controller_host_name");
            if (url.empty() && host.empty())
                continue;
            if (url.empty() || host.empty())
                return true;
            // User creation also saves controllerUrl(false).
            auto       scheme = controllerSetting("controller_protocol");
            const auto tls    = controllerSetting("rpc_tls");
            if (scheme.empty())
                scheme = tls.empty() || tls.toBoolean() ? "https" : "http";
            // Match configuredControllerPort() before the saved URL is parsed.
            auto port = m_userConfig.variableValue("controller_port");
            if (port.empty())
                port = m_systemConfig.variableValue("controller_port");
            if (port.empty())
                port = std::to_string(DefaultControllerPort);
            const auto base = S9sString(scheme + "://" + host).toLower();
            if (url == base || url == base + ":" + port)
                return true;
            PRINT_ERROR("Conflicting controller and controller_host_name.");
            return false;
        }
        return true;
    };

    /*
     * If the user specified a config file name in the command line we load that
     * config file and nothing else.
     */
    if (!configFile().empty())
    {
        S9sString content;

        userConfig = S9sFile(configFile());

        if (!userConfig.exists())
        {
            PRINT_ERROR(
                    "The file '%s' does not exists.", 
                    STR(userConfig.path()));

            return false;
        }

        if (!userConfig.readTxtFile(content))
        {
            PRINT_ERROR(
                    "Error reading configuration file: %s",
                    STR(userConfig.errorString()));
            return false;
        }

        S9S_DEBUG("1: Parsing '%s'.", STR(userConfig.path()));
        success = m_userConfig.parse(STR(content));
        if (!success)
        {
            PRINT_ERROR(
                    "Error parsing configuration file '%s': %s",
                    STR(configFile()), STR(m_userConfig.errorString()));

            return false;
        }

        return validController();
    }

    /*
     * Loading the user's own config file if it exists.
     */
    if (userConfig.exists())
    {
        S9sString content;

        S9S_DEBUG("2: Parsing '%s'.", STR(userConfig.path()));
        success = userConfig.readTxtFile(content);
        if (!success)
        {
            PRINT_ERROR(
                    "Error reading user configuration file: %s",
                    STR(userConfig.errorString()));

            return false;
        }

        success = m_userConfig.parse(STR(content));
        if (!success)
        {
            printError(
                    "Error parsing user configuration file: %s",
                    STR(m_userConfig.errorString()));

            return false;
        }
    }
    
    /*
     * The system configuration.
     */
    if (systemConfig.exists())
    {
        S9sString content;

        S9S_DEBUG("3: Parsing '%s'.", STR(systemConfig.path()));
        success = systemConfig.readTxtFile(content);
        if (success)
        {
            // If we don't have the rights to read the configuration file we
            // simply ignore it. If we have parse error(s) we complain.
            success = m_systemConfig.parse(STR(content));
            if (!success)
            {
                PRINT_ERROR(
                        "Error parsing system configuration file: %s",
                        STR(m_systemConfig.errorString()));

                return false;
            }
        }
    }

    return validController();
}

/**
 * \param url the Cmon Controller host or host:port or protocol://host:port.
 *
 * Sets the controller host name. If the passed string has the format
 * HOSTNAME:PORT sets the controller port too.
 */
void
S9sOptions::setController(
        const S9sString &url)
{
    S9sString myUrl = url;
    S9sRegExp regexp;

    /*
     * to work around an old bug (config has: controller=http://)
     */
    if (myUrl == "http://" || myUrl == "https://")
        return;

    S9S_DEBUG("              myUrl  : '%s'", STR(myUrl));
    regexp = "([a-zA-Z]+):\\/\\/(.+)";
    if (regexp == myUrl)
    {
        /*
        S9S_DEBUG("    MATCH1 '%s', '%s'", 
                STR(regexp[1]), 
                STR(regexp[2]));
                */

        m_options["controller_protocol"] = regexp[1].toLower();
        myUrl = regexp[2];
    }
 
    regexp = "(.+):([0-9]+)(\\/.*)?";
    if (regexp == myUrl)
    {
        m_options["controller"]      = regexp[1];
        m_options["controller_port"] = regexp[2].toInt();
        m_options["controller_path"] = regexp[3];
    } else {
        m_options["controller"] = myUrl;
    }
    
    S9S_DEBUG("  controller_protocol : '%s'", 
            STR(m_options["controller_protocol"].toString()));

    S9S_DEBUG("           controller : '%s'", 
            STR(m_options["controller"].toString()));

    S9S_DEBUG("      controller_port : '%s'", 
            STR(m_options["controller_port"].toString()));
    
    S9S_DEBUG("      controller_path : '%s'", 
            STR(m_options["controller_path"].toString()));
}

// Resolve split settings before a saved controller URL can mask them.
S9sString
S9sOptions::controllerSetting(const char *key) const
{
    if (m_options.contains(key))
        return getString(key);
    const auto value = m_userConfig.variableValue(key);
    return value.empty() ? m_systemConfig.variableValue(key) : value;
}

void
S9sOptions::checkController()
{
    if (m_options.contains("controller"))
        return;

    S9sString tmp;

    tmp = m_userConfig.variableValue("controller");
    if (tmp.empty()
        && m_userConfig.variableValue("controller_host_name").empty())
        tmp = m_systemConfig.variableValue("controller");

    // The built-in default has no port, so controllerPort() can tell the
    // default port apart from a configured one.
    if (!tmp.empty())
        setController(tmp);
    else if (
            m_userConfig.variableValue("controller_host_name").empty()
            && m_systemConfig.variableValue("controller_host_name").empty())
        setController("https://localhost");
    else if (
            m_userConfig.variableValue("controller_protocol").empty()
            && m_systemConfig.variableValue("controller_protocol").empty()
            && m_userConfig.variableValue("rpc_tls").empty()
            && m_systemConfig.variableValue("rpc_tls").empty())
        m_options["controller_protocol"] = "https";
}

/**
 * \returns the controller hostname.
 */
S9sString
S9sOptions::controllerHostName()
{
    S9sString  retval;

    checkController();
    if (m_options.contains("controller"))
    {
        retval = m_options.at("controller").toString();
    } else {
        retval = m_userConfig.variableValue("controller_host_name");

        if (retval.empty())
            retval = m_systemConfig.variableValue("controller_host_name");
    }

    if (retval.empty())
        retval = "localhost";

    return retval;
}

/**
 * \returns The protocol part of the url passed as command line option argument
 *   for the --controller command line option.
 */
S9sString
S9sOptions::controllerProtocol()
{
    checkController();
    return controllerSetting("controller_protocol").toLower();
}

/**
 * \returns the controller port given in the --controller URL or in the
 *   configuration files, 0 if no port was given.
 */
int
S9sOptions::configuredControllerPort()
{
    int retval = 0;

    checkController();
    if (m_options.contains("controller_port"))
    {
        retval = m_options.at("controller_port").toInt();
    } else {
        retval = m_userConfig.variableValue("controller_port").toInt();

        if (retval == 0)
            retval = m_systemConfig.variableValue("controller_port").toInt();
    }

    return retval < 1 ? 0 : retval;
}

/**
 * \returns the controller port.
 */
int
S9sOptions::controllerPort()
{
    int retval = configuredControllerPort();

    return retval < 1 ? DefaultControllerPort : retval;
}

/**
 * \returns true if no port was given on the command line or in the
 *   configuration files, so controllerPort() returns the built-in default.
 */
bool
S9sOptions::isControllerPortDefault()
{
    return configuredControllerPort() < 1;
}

S9sString
S9sOptions::controllerPath()
{
    checkController();
    return getString("controller_path");
}

/**
 * \param withDefaultPort if false and the port is the built-in default the
 *   port is left out of the URL, so a URL saved in a configuration file keeps
 *   following the default.
 */
S9sString
S9sOptions::controllerUrl(
        bool withDefaultPort)
{
    S9sString retval;
    S9sString protocol;

    /*
     * The protocol.
     */
    protocol = controllerProtocol();
    if (!protocol.empty())
    {
        retval = protocol;

        if (!retval.endsWith("://"))
            retval += "://";
    } else {
        retval = "https://";
    }

    /*
     * The hostname.
     */
    retval += controllerHostName();

    /*
     * The port.
     */
    if (withDefaultPort || !isControllerPortDefault())
        retval.sprintf("%s:%d", STR(retval), controllerPort());

    return retval;
}

/**
 * \returns The value of the --config-file command line option or the empty
 *   string if
 */
S9sString
S9sOptions::configFile() const
{
    return m_options.contains("config_file") ? getString("config_file")
                                             : getString("config-file");
}

/**
 * \return True if the --only-ascii command line option was provided or the
 *   only_ascii configuration value set to true.
 */
bool
S9sOptions::onlyAscii() const
{
    char *variable;
    const char *key = "only_ascii";
    S9sString   retval;

    variable = getenv("S9S_ONLY_ASCII");
    if (variable != NULL)
    {
        S9sString theString = variable;
        if (theString.toInt() > 0)
            return true;
    }
    
    if (m_options.contains(key))
    {
        retval = m_options.at(key).toString();
    } else {
        retval = m_userConfig.variableValue(key);

        if (retval.empty())
            retval = m_systemConfig.variableValue(key);
    }

    return retval.toBoolean();
}

void
S9sOptions::enableEventType(
        const S9sString &eventTypeName)
{
    S9sVariantMap theMap = getVariantMap("enabled_event_types");

    theMap[eventTypeName] = true;
    m_options["enabled_event_types"] = theMap;
}

/**
 * \returns True if the set event filter says the event type should be
 *   processed.
 */
bool
S9sOptions::eventTypeEnabled(
        const S9sString &eventTypeName)
{
    S9sVariantMap theMap = getVariantMap("enabled_event_types");

    if (!theMap.empty())
        return theMap[eventTypeName].toBoolean();

    return true;
}

/**
 * This method can be used to set the names of the events that will be
 * processed. See the documentation of eventNameEnabled() for further 
 * details.
 */
void
S9sOptions::enableEventName(
        const S9sString &eventName)
{
    S9sVariantMap theMap = getVariantMap("enabled_event_names");

    theMap[eventName] = true;
    m_options["enabled_event_names"] = theMap;
}

/**
 * This method can be used to set the names of the events that will not be
 * processed. See the documentation of eventNameEnabled() for further 
 * details.
 */
void
S9sOptions::disableEventName(
        const S9sString &eventName)
{
    S9sVariantMap theMap = getVariantMap("disabled_event_names");

    theMap[eventName] = true;
    m_options["disabled_event_names"] = theMap;
}

/**
 * Currently the controller supports the following event names: NoSubClass, 
 * Created, Destroyed, Changed, Started, Ended, StateChanged, UserMessage,
 * LogMessage, Measurements.
 */
bool
S9sOptions::eventNameEnabled(
        const S9sString &eventName)
{
    S9sVariantMap enabledMap  = getVariantMap("enabled_event_names");
    S9sVariantMap disabledMap = getVariantMap("disabled_event_names");
    bool          retval = true;

    if (!enabledMap.empty())
        retval = enabledMap[eventName].toBoolean();

    if (disabledMap[eventName].toBoolean())
        retval = false;

    return retval;
}

/**
 * \returns True if the --density command line option was provided.
 */
bool
S9sOptions::density() const
{
    return getBool("density");
}

int
S9sOptions::clientConnectionTimeout() const
{
    S9sString  key = "client_connection_timeout";
    S9sString  stringVal;
    int        intVal = 30;

    // Finding a string value.
    stringVal = getenv("S9S_CONNECTION_TIMEOUT");
    if (stringVal.empty())
        stringVal = m_userConfig.variableValue(key);

    if (stringVal.empty())
        stringVal = m_systemConfig.variableValue(key);

    // Converting to integer.
    if (!stringVal.empty())
        intVal = stringVal.toInt();

    // Lower limit.
    if (intVal < 1)
        intVal = 1;

    return intVal;
}

/**
 * \returns The value for the "brief_log_format" config variable that
 *   controls the format of the log lines printed when the --long option is not
 *   provided.
 */
S9sString 
S9sOptions::briefLogFormat() const
{
    const char *key = "brief_log_format";
    S9sString   retval;

    if (m_options.contains("log_format"))
    {
        retval = m_options.at("log_format").toString();
    } else {
        retval = m_userConfig.variableValue(key);

        if (retval.empty())
            retval = m_systemConfig.variableValue(key);
    }

    return retval;
}

S9sString 
S9sOptions::longLogFormat() const
{
    const char *key = "long_log_format";
    S9sString   retval;

    if (m_options.contains("log_format"))
    {
        retval = m_options.at("log_format").toString();
    } else {
        retval = m_userConfig.variableValue(key);

        if (retval.empty())
            retval = m_systemConfig.variableValue(key);
    }

    return retval;
}

/**
 * \returns The value for the "brief_job_log_format" config variable that
 *   controls the format of the job log lines printed when the --long option is
 *   not provided and the --log-format option is not used either.
 */
S9sString 
S9sOptions::briefJobLogFormat() const
{
    const char *key = "brief_job_log_format";
    S9sString   retval;

    if (m_options.contains(key))
    {
        retval = m_options.at(key).toString();
    } else {
        retval = m_userConfig.variableValue(key);

        if (retval.empty())
            retval = m_systemConfig.variableValue(key);
    }

    return retval;
}


/**
 * \returns The value for the "long_job_log_format" config variable that
 *   controls the format of the job log lines printed when the --long option is
 *   provided and the --log-format option is not used.
 */
S9sString 
S9sOptions::longJobLogFormat() const
{
    const char *key = "long_job_log_format";
    S9sString   retval;

    if (m_options.contains(key))
    {
        retval = m_options.at(key).toString();
    } else {
        retval = m_userConfig.variableValue(key);

        if (retval.empty())
            retval = m_systemConfig.variableValue(key);
    }

    return retval;
}

/**
 * \returns The value for the "long_cluster_format" config variable that
 *   controls the format of the cluster lines printed when the --long option is
 *   provided and the --cluster-format option is not used.
 */
S9sString 
S9sOptions::longClusterFormat() const
{
    const char *key = "long_cluster_format";
    S9sString   retval;

    if (m_options.contains(key))
    {
        retval = m_options.at(key).toString();
    } else {
        retval = m_userConfig.variableValue(key);

        if (retval.empty())
            retval = m_systemConfig.variableValue(key);
    }

    return retval;
}

/**
 * \returns The value for the "long_node_format" config variable that
 *   controls the format of the node lines printed when the --long option is
 *   provided and the --node-format option is not used.
 */
S9sString 
S9sOptions::longNodeFormat() const
{
    const char *key = "long_node_format";
    S9sString   retval;

    if (m_options.contains(key))
    {
        retval = m_options.at(key).toString();
    } else {
        retval = m_userConfig.variableValue(key);

        if (retval.empty())
            retval = m_systemConfig.variableValue(key);
    }

    return retval;
}

/**
 * \returns The value for the "short_node_format" config variable that
 *   controls the format of the node lines printed when the --long option is
 *   not provided and the --node-format option is not used.
 */
S9sString 
S9sOptions::shortNodeFormat() const
{
    const char *key = "short_node_format";
    S9sString   retval;

    if (m_options.contains(key))
    {
        retval = m_options.at(key).toString();
    } else {
        retval = m_userConfig.variableValue(key);

        if (retval.empty())
            retval = m_systemConfig.variableValue(key);
    }

    return retval;
}

/**
 * \returns The value for the "long_backup_format" config variable that
 *   controls the format of the backup lines printed when the --long option is
 *   provided and the --backup-format option is not used.
 */
S9sString 
S9sOptions::longBackupFormat() const
{
    const char *key = "long_backup_format";
    S9sString   retval;

    if (m_options.contains(key))
    {
        retval = m_options.at(key).toString();
    } else {
        retval = m_userConfig.variableValue(key);

        if (retval.empty())
            retval = m_systemConfig.variableValue(key);
    }

    return retval;
}

/**
 * \returns The value for the "long_user_format" config variable that controls
 *  the format of the user info lines printed when the --long option is provided
 *  and the --user-format option is not used.
 */
S9sString 
S9sOptions::longUserFormat() const
{
    const char *key = "long_user_format";
    S9sString   retval;

    if (m_options.contains(key))
    {
        retval = m_options.at(key).toString();
    } else {
        retval = m_userConfig.variableValue(key);

        if (retval.empty())
            retval = m_systemConfig.variableValue(key);
    }

    return retval;
}

/**
 * \param assignments The argument of the --properties command line option.
 * \returns true if the format of the optarg is valid.
 *
 * This method is for registering the values received as the argument of the 
 * --properties command line option (e.g. --properties=PROPERTIES). 
 */
bool
S9sOptions::setPropertiesOption(
        const S9sString &assignments)
{
    S9sVariantMap  theMap;
    bool           success;

    success = theMap.parseAssignments(assignments);
    if (!success)
        m_errorMessage.sprintf("failed to parse '%s'.", STR(assignments));
    else
        m_options["properties"] = theMap;

    return success;
}

/**
 * \returns The values from the --properties command line option in a map.
 */
S9sVariantMap
S9sOptions::propertiesOption() const
{
    if (m_options.contains("properties"))
        return m_options.at("properties").toVariantMap();

    return S9sVariantMap();
}

/**
 * \param value the node list as a string using field separators that the
 *   S9sString::split() function can interpret.
 *
 * The node list is usually set in the command line using the --nodes option.
 */
bool
S9sOptions::setNodes(
        const S9sString &value)
{
    S9sVariantList nodeStrings = value.split(";,");
    S9sVariantList nodes;

    for (uint idx = 0; idx < nodeStrings.size(); ++idx)
    {
        S9sString nodeString = nodeStrings[idx].toString();
        S9sNode   node(nodeString.trim());

        if (node.hasError())
        {
            PRINT_ERROR("%s", STR(node.fullErrorString()));
            m_exitStatus = BadOptions;
            return false;
        }

        nodes << node;
    }

    m_options["nodes"] = nodes;
    return true;
}

/**
 * \param value The agument for the --slave (or --replication-slave) command
 *   line option.
 * \returns True if the value is valid/acceptable.
 */
bool
S9sOptions::setSlave(
        const S9sString &value)
{
    S9sNode slave = value;
        
    if (slave.hasError())
    {
        PRINT_ERROR("%s", STR(slave.fullErrorString()));
        m_exitStatus = BadOptions;
        return false;
    }

    m_options["slave"] = slave;
    return true;
}

bool
S9sOptions::hasJobOptions() const
{
    return 
        m_options.contains("job_tags") ||
        m_options.contains("log") ||
        m_options.contains("follow") ||
        m_options.contains("recurrence") ||
        m_options.contains("schedule") ||
        m_options.contains("timeout") ||
        m_options.contains("wait");

}

/**
 * \returns True if the --slave (or --replication-slave) command line option was
 *   provided.
 */
bool
S9sOptions::hasSlave() const
{
    return m_options.contains("slave");
}

/**
 * \returns The S9sNode variant that holds the argument for the --slave (or
 *   --replication-slave) command line option.
 */
S9sVariant
S9sOptions::slave() const
{
    S9sVariant retval;
    if (m_options.contains("slave"))
        retval = m_options.at("slave");

    return retval;
}

/**
 * \param value The agument for the --master (or --replication-master) command
 *   line option.
 * \returns True if the value is valid/acceptable.
 */
bool
S9sOptions::setMaster(
        const S9sString &value)
{
    S9sNode master = value;
        
    if (master.hasError())
    {
        PRINT_ERROR("%s", STR(master.fullErrorString()));
        m_exitStatus = BadOptions;
        return false;
    }

    m_options["master"] = master;
    return true;
}

/**
 * \returns True if the --master (or --replication-master) command line option
 * was provided.
 */
bool
S9sOptions::hasMaster() const
{
    return m_options.contains("master");
}

/**
 * \returns The S9sNode variant that holds the argument for the --master (or
 *   --replication-master) command line option.
 */
S9sVariant
S9sOptions::master() const
{
    S9sVariant retval;
    if (m_options.contains("master"))
        retval = m_options.at("master");

    return retval;
}

/**
 * \returns the node list, one host name in every list item
 */
S9sVariantList
S9sOptions::nodes() const
{
    if (m_options.contains("nodes"))
        return m_options.at("nodes").toVariantList();

    return S9sVariantList();
}

/**
 * \returns True if the --nodes option holds at least one node with proxySql://
 *   protocol.
 */
bool 
S9sOptions::hasProxySql() const
{
    S9sVariantList hosts;
    
    hosts = nodes();
    for (uint idx = 0u; idx < hosts.size(); ++idx)
    {
        S9sString protocol = hosts[idx].toNode().protocol().toLower();

        if (protocol == "proxysql")
            return true;
    }

    return false;
}

/**
 * \returns True if the --admin-user option was specified
 */
bool 
S9sOptions::hasAdminUser() const
{
    return m_options.contains("admin_user");
}


/**
 * \returns True if the --admin-password option was specified
 */
bool 
S9sOptions::hasAdminPassword() const
{
    return m_options.contains("admin_password");
}

/**
 * \returns True if the --maxscale-mysql-user option was specified
 */
bool 
S9sOptions::hasMaxscaleMysqlUser() const
{
    return m_options.contains("maxscale_mysql_user");
}

/**
 * \returns True if the --maxscale-mysql-password option was specified
 */
bool 
S9sOptions::hasMaxscaleMysqlPassword() const
{
    return m_options.contains("maxscale_mysql_password");
}
 

/**
 * \returns The argument of the comman line option --input-file if provided,
 *   the empty string if not.
 */
S9sString
S9sOptions::inputFile() const
{
    return getString("input_file");
}

/**
 * \returns The argument of the comman line option --output-file if provided,
 *   the empty string if not.
 */
S9sString
S9sOptions::outputFile() const
{
    return getString("output_file");
}

/**
 * \returns The argument for the command line option --log-file.
 */
S9sString
S9sOptions::logFile() const 
{
    S9sString retval;

    if (m_options.contains("log_file"))
    {
        retval = m_options.at("log_file").toString();
    } else {
        retval = m_userConfig.variableValue("log_file");

        if (retval.empty())
            retval = m_systemConfig.variableValue("log_file");
    }

    return retval;
}

/**
 * \param value the node list as a string using field separators that the
 *   S9sString::split() function can interpret.
 *
 * The node list is usually set in the command line using the --servers option.
 */
bool
S9sOptions::setServers(
        const S9sString &value)
{
    S9sVariantList serverStrings = value.split(";,");
    S9sVariantList servers;

    for (uint idx = 0; idx < serverStrings.size(); ++idx)
    {
        S9sString serverString = serverStrings[idx].toString();
        S9sNode   node(serverString.trim());

        if (node.hasError())
        {
            PRINT_ERROR("%s", STR(node.fullErrorString()));
            m_exitStatus = BadOptions;
            return false;
        }

        servers << node;
    }

    m_options["servers"] = servers;
    return true;
}

/**
 * \returns a list of S9sNode objects that are passed as a command line option
 *   argument for the --servers command line option.
 */
S9sVariantList
S9sOptions::servers() const
{
    if (m_options.contains("servers"))
        return m_options.at("servers").toVariantList();

    return S9sVariantList();
}

bool
S9sOptions::setContainers(
        const S9sString &value)
{
    S9sVariantList containerStrings = value.split(";,");
    S9sVariantList containers;

    for (uint idx = 0; idx < containerStrings.size(); ++idx)
    {
        S9sString     containerString = containerStrings[idx].toString();
        S9sContainer  container(containerString.trim());

        #if 0
        if (container.hasError())
        {
            PRINT_ERROR("%s", STR(node.fullErrorString()));
            m_exitStatus = BadOptions;
            return false;
        }
        #endif

        containers << container;
    }

    m_options["containers"] = containers;
    return true;
}

bool
S9sOptions::hasContainers() const
{
    return m_options.contains("containers");
}

S9sVariantList
S9sOptions::containers() const
{
    if (m_options.contains("containers"))
        return m_options.at("containers").toVariantList();

    return S9sVariantList();
}

/**
 * \returns the vendor name as it is set by the --vendor command line option.
 */
S9sString
S9sOptions::vendor() const
{
    S9sString retval;

    if (m_options.contains("vendor"))
    {
        retval = m_options.at("vendor").toString();
    } else {
        retval = m_userConfig.variableValue("vendor");

        if (retval.empty())
            retval = m_systemConfig.variableValue("vendor");
    }

    return retval;
}

/**
 * \returns the Repo/Download Token as it is set by the --enterprise-token command line option.
 *          e.g. Repo Token for EDB-AS or CUSTOMER_DOWNLOAD_TOKEN for MariaDB Enterprise Server.
 */
S9sString
S9sOptions::enterpriseToken() const
{
    return getString("enterprise_token");
}

bool
S9sOptions::hasEnterpriseToken() const
{
    return m_options.contains("enterprise_token");
}

bool
S9sOptions::hasPerconaClientId() const
{
    return m_options.contains("percona_client_id");
}

bool
S9sOptions::hasPerconaProToken() const
{
    return m_options.contains("percona_pro_token");
}

S9sString
S9sOptions::perconaProToken() const
{
    return getString("percona_pro_token");
}

S9sString
S9sOptions::perconaClientId() const
{
    return getString("percona_client_id");
}

/**
 * \returns True if the --start command line option was provided.
 *
 * We use this option for example to set the start date&time for a maintenance
 * period.
 */
bool
S9sOptions::hasStart() const
{
    return m_options.contains("start");
}

/**
 * \returns The option argument passed to the --start command line option.
 *
 * We used the --start option to pass start time for maintenance and possible
 * for other things. This is a mistake, the --start should be a main option and
 * the --begin should be used for timestamps.
 */
S9sString
S9sOptions::start() const
{
    return getString("start");
}

bool
S9sOptions::hasBegin() const
{
    return m_options.contains("begin");
}

/**
 * \returns The option argument passed to the --begin command line option.
 */
S9sString
S9sOptions::begin() const
{
    return getString("begin");
}

bool
S9sOptions::hasBeginRelative() const
{
    return m_options.contains("begin_relative");
}

/**
 * \returns The option argument passed to the --begin-relative command line
 *   option.
 */
S9sString
S9sOptions::beginRelative() const
{
    return getString("begin_relative");
}

/**
 * \returns The option argument passed to the --end command line option.
 */
S9sString
S9sOptions::end() const
{
    return getString("end");
}

bool
S9sOptions::hasEnd() const
{
    return m_options.contains("end");
}

/**
 * \returns The option argument passed to the --from command line option.
 */
S9sString
S9sOptions::from() const
{
    return getString("from");
}

/**
 * \returns The option argument passed to the --until command line option.
 */
S9sString
S9sOptions::until() const
{
    return getString("until");
}

/**
 * \returns The command line option argument for the --reason option.
 */
S9sString
S9sOptions::reason() const
{
    return getString("reason");
}

S9sString
S9sOptions::uuid() const
{
    return getString("uuid");
}

bool
S9sOptions::hasProviderVersion() const
{
    return m_options.contains("provider_version");
}

/**
 * \returns the provider version string as it is set by the --provider-version
 *   command line option.
 */
S9sString
S9sOptions::providerVersion(
        const S9sString &defaultValue) const
{
    S9sString retval = defaultValue;

    if (m_options.contains("provider_version"))
    {
        retval = m_options.at("provider_version").toString();
    } else {
        retval = m_userConfig.variableValue("provider_version");

        if (retval.empty())
            retval = m_systemConfig.variableValue("provider_version");
    }

    return retval;
}

/**
 * \returns True if the --minutes option is provided.
 */
bool
S9sOptions::hasMinutes() const
{
    return m_options.contains("minutes");    
}

/**
 * \returns The option argument for the --minutes option.
 */
int
S9sOptions::minutes() const
{
    return getInt("minutes");
}


/**
 * \returns the value of the --os-sudo-password command line option or the 
 *   "os_sudo_password" configuration value.
 *
 * The --os-sudo-password is used for executing certain commands with root
 * os privileges.
 */
S9sString
S9sOptions::osSudoPassword() const
{
    S9sString retval;

    if (m_options.contains("os_sudo_password"))
    {
        retval = m_options.at("os_sudo_password").toString();
    } else {
        retval = m_userConfig.variableValue("os_sudo_password");

        if (retval.empty())
            retval = m_systemConfig.variableValue("os_sudo_password");
    }

    return retval;
}

/**
 * \returns the value of the --os-sudo-user command line option or the 
 *   "os_sudo_user" configuration value.
 *
 * The --os-sudo-user is used for executing certain commands with root
 * os privileges.
 */
S9sString
S9sOptions::osSudoUser() const
{
    S9sString retval;

    if (m_options.contains("os_sudo_user"))
    {
        retval = m_options.at("os_sudo_user").toString();
    } else {
        retval = m_userConfig.variableValue("os_sudo_user");

        if (retval.empty())
            retval = m_systemConfig.variableValue("os_sudo_user");
    }

    return retval;
}

/**
 * \returns the value of the --os-elevation command line option.
 *
 * The --os-elevation specifies what should be used to execute certain
 * commands with root os privileges.
 */
S9sString
S9sOptions::osElevation() const
{
    return getString("os_elevation").toLower();
}

bool
S9sOptions::hasOsElevation() const
{
    return m_options.contains("os_elevation");
}

/**
 * \returns the value of the --access-check-cmd command line option.
 *
 * The --access-check-cmd specifies what command should be used to
 * verify that commands can be executed on hosts.
 */
S9sString
S9sOptions::accessCheckCmd() const
{
    return getString("access_check_cmd").toLower();
}

bool
S9sOptions::hasAccessCheckCmd() const
{
    return m_options.contains("access_check_cmd");
}

bool
S9sOptions::hasSshCredentials() 
{
    if (m_options.contains("os_user") ||
        m_userConfig.hasVariable("", "os_user") ||
        m_systemConfig.hasVariable("", "os_user"))
    {
        return true;
    }
    
    if (m_options.contains("os_password") ||
        m_userConfig.hasVariable("", "os_password") ||
        m_systemConfig.hasVariable("", "os_password"))
    {
        return true;
    }

    if (m_options.contains("os_key_file") ||
        m_userConfig.hasVariable("", "os_key_file") ||
        m_systemConfig.hasVariable("", "os_key_file"))
    {
        return true;
    }
    return false;
}

/**
 * Related command line options are --os-user=, --os-key-file=, --os-password=.
 */
S9sSshCredentials
S9sOptions::sshCredentials(
        const S9sString &categoryName,
        const S9sString &hostName)
{
    S9sSshCredentials retval;
    
    retval.setUserName(osUser());
    retval.setPassword(osPassword());
    retval.setPublicKeyFilePath(osKeyFile());

    return retval;
}

/**
 * \returns the value of the --os-user command line option or the user name as
 *   default.
 *
 * The --os-user controls what user name will be used when authenticating on the
 * nodes. This option defaults to the username, that is the username on the
 * localhost running the application.
 *
 * This value can also be set in the configuration file using the "us_user" 
 * key.
 */
S9sString
S9sOptions::osUser() const
{
    S9sString retval;

    if (m_options.contains("os_user"))
    {
        retval = m_options.at("os_user").toString();
    } else {
        retval = m_userConfig.variableValue("os_user");

        if (retval.empty())
            retval = m_systemConfig.variableValue("os_user");
    }

    if (retval.empty())
        retval = getenv("USER");

    return retval;
}

S9sString
S9sOptions::osPassword() const
{
    S9sString retval;

    if (m_options.contains("os_password"))
    {
        retval = m_options.at("os_password").toString();
    } else {
        retval = m_userConfig.variableValue("os_password");

        if (retval.empty())
            retval = m_systemConfig.variableValue("os_password");
    }

    return retval;
}

/**
 * \returns The file (on the controller) that will be used as SSH key while
 *   authenticating on the nodes with SSH.
 *
 * This value can be set in the configuration file using the "os_key_file"
 * coonfiguration key.
 */
S9sString
S9sOptions::osKeyFile() const
{
    S9sString retval;

    if (m_options.contains("os_key_file"))
    {
        retval = m_options.at("os_key_file").toString();
    } else {
        retval = m_userConfig.variableValue("os_key_file");

        if (retval.empty())
            retval = m_systemConfig.variableValue("os_key_file");

        if (retval.empty())
        {
            retval = getenv("HOME");
            retval += "/.ssh/id_rsa";
        }
    }

    return retval;
}

/**
 * \returns The database administrator user name used when installing new
 *   clusters.
 */
S9sString 
S9sOptions::dbAdminUserName(
        const S9sString &defaultValue) const
{
    S9sString retval;

    if (m_options.contains("db_admin_user_name"))
    {
        retval = m_options.at("db_admin_user_name").toString();
    } else {
        retval = m_userConfig.variableValue("db_admin_user_name");

        if (retval.empty())
            retval = m_systemConfig.variableValue("db_admin_user_name");
    }

    if (retval.empty())
        retval = defaultValue;

    return retval;
}

/**
 * \returns The database administrator password used when installing new
 *   clusters.
 */
S9sString 
S9sOptions::dbAdminPassword()
{
    S9sString retval;

    if (m_options.contains("db_admin_password"))
    {
        retval = m_options.at("db_admin_password").toString();
    } else {
        retval = m_userConfig.variableValue("db_admin_password");

        if (retval.empty())
            retval = m_systemConfig.variableValue("db_admin_password");
    }
    
    return retval;
}

/**
 * \returns The database replication user name used when importing cluster
 */
S9sString
S9sOptions::replicationUser(
        const S9sString &defaultValue) const
{
    std::vector<std::string> possibleValues {
        m_options.at("replication_user").toString(),
        m_userConfig.variableValue("replication_user"),
        m_systemConfig.variableValue("replication_user"),
        defaultValue
    };
    
    return *std::find_if(std::begin(possibleValues), std::end(possibleValues), [](const std::string & val) {
        return !val.empty();
    });
}

/**
 * \returns The replication user's password used when importing cluster
 */
S9sString
S9sOptions::replicationPassword()
{
    if (m_options.contains("replication_password"))
        return m_options.at("replication_password").toString();
    return {};
}

/**
 * \returns The redis sentinel password used when importing redis cluster
 */
S9sString
S9sOptions::sentinelPassword()
{
    if (m_options.contains("sentinel_password"))
        return m_options.at("sentinel_password").toString();
    return {};
}

/**
 * \returns The default redis sharded port to use on redis sharded hosts
 */
int
S9sOptions::redisShardedPort() const
{
    if (m_options.contains("redis_sharded_port"))
        return m_options.at("redis_sharded_port").toInt();
    return 0;
}

/**
 * \returns The default redis bus port to use on redis sharded hosts
 */
int
S9sOptions::redisShardedBusPort() const
{
    if (m_options.contains("redis_sharded_bus_port"))
        return m_options.at("redis_sharded_bus_port").toInt();
    return 0;
}

/**
 * \returns The value of the 'cluster-node-timeout- to use on configuration
 */
int
S9sOptions::redisOrValkeyNodeTimeoutMs() const
{
    if (m_options.contains("node_timeout_ms"))
        return m_options.at("node_timeout_ms").toInt();
    return 0;
}

/**
 * \returns The value of the 'cluster-replica-validity-factor- to use on configuration
 */
int
S9sOptions::redisOrValkeyReplicaValidityFactor() const
{
    if (m_options.contains("cluster_replica_validity_factor"))
        return m_options.at("cluster_replica_validity_factor").toInt();
    return -1;
}


/**
 * \returns The default valkey sharded port to use on valkey sharded hosts
 */
int
S9sOptions::valkeyShardedPort() const
{
    if (m_options.contains("valkey_sharded_port"))
        return m_options.at("valkey_sharded_port").toInt();
    return 0;
}

/**
 * \returns The default valkey bus port to use on valkey sharded hosts
 */
int
S9sOptions::valkeyShardedBusPort() const
{
    if (m_options.contains("valkey_sharded_bus_port"))
        return m_options.at("valkey_sharded_bus_port").toInt();
    return 0;
}


/**
 * \returns the cluster type string that is provided by the --cluster-type
 *   command line option
 *
 * This function will convert the cluster type string to lowercase for
 * convenience.
 */
S9sString
S9sOptions::clusterType() const
{
    return getString("cluster_type").toLower();
}



/**
 * \param value The date and time to convert to a string.
 * \returns The string version of the argument.
 *
 * This function will convert a date&time value to a string. The format of the
 * string can be controlled through command line options and configuration
 * settings.
 */
S9sString
S9sOptions::formatDateTime(
        S9sDateTime value) const
{
    S9sString formatString;

    if (m_options.contains("date_format"))
        return value.toString(m_options.at("date_format").toString());

    formatString = m_userConfig.variableValue("date_format");
    if (formatString.empty())
        formatString = m_systemConfig.variableValue("date_format");

    if (!formatString.empty())
        return value.toString(formatString);

    // The default date&time format.
    return value.toString(S9sDateTime::CompactFormat);
}

S9s::AddressType
S9sOptions::addressType() const
{
    return S9s::AnyIpv4Address;
    //return S9s::PrivateIpv4Address;
}

bool
S9sOptions::fullUuid() const
{
    return getBool("full_uuid");
}

/**
 * \returns The option argument for the --schedule command line option.
 */
S9sString
S9sOptions::schedule() const
{
    return getString("schedule");
}

/**
 * \returns The option argument for the --recurrence command line option.
 */

S9sString
S9sOptions::recurrence() const
{
    return getString("recurrence");
}

int
S9sOptions::timeout() const
{
    if (m_options.contains("timeout"))
        return m_options.at("timeout").toInt();

    return 0;
}

bool
S9sOptions::hasTimeout() const
{
    return m_options.contains("timeout");
}

/**
 * \returns The numerical value of the command line option argument for --limit
 *   or -1 if the option was not provided.
 */
int
S9sOptions::limit() const
{
    int retval = -1;

    if (m_options.contains("limit"))
        retval = m_options.at("limit").toInt();

    return retval;
}

/**
 * \returns The numerical value of the command line option argument for --offset
 *   or -1 if the option was not provided.
 */
int
S9sOptions::offset() const
{
    int retval = -1;

    if (m_options.contains("offset"))
        retval = m_options.at("offset").toInt();

    return retval;
}

/**
 * \returns the cluster ID from the command line or the configuration or
 *   environment 0 if the cluster id is not provided in either of these.
 */
int
S9sOptions::clusterId() const
{
    int retval = S9S_INVALID_CLUSTER_ID;

    if (m_options.contains("cluster_id"))
    {
        retval = m_options.at("cluster_id").toInt(S9S_INVALID_CLUSTER_ID);
    } else {
        S9sString stringVal = m_userConfig.variableValue("default_cluster_id");

        if (stringVal.empty())
            stringVal = m_systemConfig.variableValue("default_cluster_id");

        if (!stringVal.empty())
            retval = stringVal.toInt(S9S_INVALID_CLUSTER_ID);
    }

    return retval;
}

/**
 * \returns true if the --cluster-id command line option was provided.
 */
bool
S9sOptions::hasClusterIdOption() const
{
    return m_options.contains("cluster_id");
}

// True if the backup command line gave --cluster-id, not the environment.
bool
S9sOptions::hasClusterIdArgument() const
{
    return m_options.contains("cluster_id_argument");
}

bool
S9sOptions::hasRemoteClusterIdOption() const
{
    return m_options.contains("remote_cluster_id");
}

int
S9sOptions::remoteClusterId() const
{
    return getInt("remote_cluster_id");
}

int
S9sOptions::dbClusterId() const
{
    return getInt("db_cluster_id");
}

/**
 * \returns true if the --db-cluster-id command line option was provided.
 */
bool
S9sOptions::hasDbClusterIdOption() const
{
    return m_options.contains("db_cluster_id");
}

/**
 * \returns true if the --remove-backups command line option was provided.
 */
bool
S9sOptions::hasRemoveBackupsOption() const
{
    return m_options.contains("remove_backups");
}

/**
 * \returns true if the --remove-certificates command line option was
 *   provided.
 */
bool
S9sOptions::hasRemoveCertificatesOption() const
{
    return m_options.contains("remove_certificates");
}

bool
S9sOptions::removeCertificates() const
{
    return getBool("remove_certificates");
}

bool
S9sOptions::removeBackups() const
{
    return getBool("remove_backups");
}


/**
 * \returns True if the --force option is defined.
 */
bool
S9sOptions::forceOption() const
{
    if (m_options.contains("force"))
        return m_options.at("force").toBoolean();

    return false;
}

bool
S9sOptions::hasForceOption() const
{
    return m_options.contains("force");
}

/**
 * \return True if the --bootstrap command line option is provided.
 */
bool
S9sOptions::bootstrapOption() const
{
    if (m_options.contains("bootstrap"))
        return m_options.at("bootstrap").toBoolean();

    return false;
}

bool
S9sOptions::hasBootstrapOption() const
{
    return m_options.contains("bootstrap");
}

/**
 * \return True if the --initial-start command line option is provided.
 */
bool
S9sOptions::initialStartOption() const
{
    if (m_options.contains("initial_start"))
        return m_options.at("initial_start").toBoolean();

    return false;
}

bool
S9sOptions::hasInitialStartOption() const
{
    return m_options.contains("initial_start");
}

bool
S9sOptions::extended() const
{
    return getBool("extended");
}

bool
S9sOptions::hasAlarmIdOption() const
{
    return m_options.contains("alarm_id");
}

int
S9sOptions::alarmId() const
{
    return getInt("alarm_id");
}

bool
S9sOptions::hasCredentialIdOption() const
{
    return m_options.contains("credential_id");
}

int
S9sOptions::credentialId() const
{
    return getInt("credential_id");
}

bool
S9sOptions::hasRestartNodesOption() const
{
    return m_options.contains("restart_nodes");
}

S9sVariantList
S9sOptions::restartNodes() const
{
    return m_options.valueByPath("restart_nodes").toVariantList();
}

bool
S9sOptions::allowDowntime() const
{
    return getBool("allow_downtime");
}

bool
S9sOptions::addRepo() const
{
    return getBool("add_repo");
}

S9sString
S9sOptions::dropRepo() const
{
    return getString("drop_repo");
}

S9sString
S9sOptions::backupRepo() const
{
    return getString("backup_repo");
}

S9sString
S9sOptions::repoPath() const
{
    return getString("repo_path");
}

bool
S9sOptions::hasCredentialNameOption() const
{
    return m_options.contains("credential_name");
}

S9sString
S9sOptions::credentialName() const
{
    return getString("credential_name");
}

bool
S9sOptions::hasWatchlistIdOption() const
{
    return m_options.contains("watchlist_id");
}

int
S9sOptions::watchlistId() const
{
    if(m_options.contains("watchlist_id"))
        return getInt("watchlist_id");
    return -1;
}

bool
S9sOptions::hasWatchlistNameOption() const
{
    return m_options.contains("watchlist_name");
}

S9sString
S9sOptions::watchlistName() const
{
    return getString("watchlist_name");
}


bool
S9sOptions::hasControllerIdOption() const
{
    return m_options.contains("controller_id");
}

int
S9sOptions::controllerId() const
{
    if(!hasControllerIdOption())
        return 0;
    return m_options.at("controller_id").toInt();
}


/**
 * \returns True if the --node command line option was provided.
 */
bool
S9sOptions::hasNodeOption() const
{
    return m_options.contains("node");
}

/**
 * \returns The hostname/IP (from --node) of the pool's cmon DB HA InnoDB
 * Cluster node --delete-db should target, or an empty string if --node
 * wasn't given - an alternative to --nodes (hostname[:port]) that skips
 * having to also specify the port.
 */
S9sString
S9sOptions::node() const
{
    if (!hasNodeOption())
        return S9sString();
    return m_options.at("node").toString();
}



/**
 * \returns True if the --backup-id command line option was provided.
 */
bool
S9sOptions::hasBackupId() const
{
    return m_options.contains("backup_id");
}

/**
 * \returns The command line option argument of the --backup-id option or 0 if
 *   the option is not provided.
 */
int
S9sOptions::backupId() const
{
    int retval = 0;

    if (m_options.contains("backup_id"))
        retval = m_options.at("backup_id").toInt();

    return retval;
}

/**
 * \returns True if the --backup-id-list command line option was provided.
 */
bool
S9sOptions::hasBackupIdList() const
{
    return m_options.contains("backup_id_list");
}

/**
 * \returns The command line option argument of the --backup-id-list option or
 *  empty list if the option is not provided.
 */
S9sString
S9sOptions::backupIdList()
{
    S9sString retval;
    if (m_options.contains("backup_id_list"))
        retval = m_options["backup_id_list"].toString();
    return retval;
}


/**
 * \returns The option argument for the --backup-user option or the empty string
 *   if the option was not provided.
 */
S9sString
S9sOptions::backupUser() const
{
    return getString("backup_user");
}

/**
 * \returns The option argument for the --backup-password option or the empty
 *   string if the option was not provided.
 */
S9sString
S9sOptions::backupPassword() const
{
    return getString("backup_password");
}

/**
 * \returns The value provided using the --type command line option.
 */
S9sString
S9sOptions::type() const
{
    return getString("type");
}

/**
 * \returns The value provided using the --report-id option.
 */
int
S9sOptions::reportId() const
{
    return getInt("report_id");
}

int
S9sOptions::updateFreq() const
{
    S9sString retval;

    if (m_options.contains("update_freq"))
    {
        retval = m_options.at("update_freq").toString();
    } else {
        retval = m_userConfig.variableValue("update_freq");

        if (retval.empty())
            retval = m_systemConfig.variableValue("update_freq");
    }

    if (retval.empty())
        return 10;

    //S9S_DEBUG("-> %d", retval.toInt());
    return retval.toInt();
}

/**
 * \returns the value set by the --cluster-name command line option.
 */
S9sString
S9sOptions::clusterName() const
{
    return getString("cluster_name");
}

bool
S9sOptions::hasClusterNameOption()
{
    return m_options.contains("cluster_name");
}

/**
 * \returns the value set by the --clusters command line option.
 */
S9sString
S9sOptions::clusters() const
{
    return getString("clusters");
}

bool
S9sOptions::hasClustersOption()
{
    return m_options.contains("clusters");
}

/**
 * \returns the value set by the --topics command line option.
 */
S9sString
S9sOptions::topics() const
{
    return getString("topics");
}


bool
S9sOptions::hasTopicsOption()
{
    return m_options.contains("topics");
}


bool
S9sOptions::hasClusterTypeOption() const
{
    return m_options.contains("cluster_type");
}

bool
S9sOptions::hasVendorOption() const
{
    return m_options.contains("vendor");
}


/**
 * \returns True if the --job-id command line option was provided.
 */
bool
S9sOptions::hasJobId() const
{
    return m_options.contains("job_id");
}

/**
 * \returns The job ID as it is set by the --job-id command line option.
 */
int
S9sOptions::jobId() const
{
    if (m_options.contains("job_id"))
        return m_options.at("job_id").toInt();

    return -1;
}


/**
 * \returns True if the --message-id command line option was provided.
 */
bool
S9sOptions::hasMessageId() const
{
    return m_options.contains("message_id");
}

/**
 * \returns The message ID as it is set by the --message-id command line option.
 */
int
S9sOptions::messageId() const
{
    if (m_options.contains("message_id"))
        return m_options.at("message_id").toInt();

    return -1;
}


/**
 * \returns True if the --log-format command line option is provided.
 */
bool
S9sOptions::hasLogFormat() const
{
    return m_options.contains("log_format");
}

/**
 * \returns The "--log-format" command line option argument if the option was
 *   used, the empty string if it was not.
 */
S9sString
S9sOptions::logFormat() const
{
    return getString("log_format");
}

bool
S9sOptions::hasLogFormatFile() const
{
    return m_options.contains("log_format_file");
}

S9sString
S9sOptions::logFormatFile() const
{
    return getString("log_format_file");
}

/**
 * \returns True if the --cluster-format command line option was provided.
 */
bool
S9sOptions::hasClusterFormat() const
{
    return m_options.contains("cluster_format");
}

/**
 * \returns The command line option argument for the --cluster-format option or
 *   the empty string if the option was not used.
 */
S9sString
S9sOptions::clusterFormat() const
{
    return getString("cluster_format");
}

/**
 * \returns True if the --node-format command line option was provided.
 */
bool
S9sOptions::hasNodeFormat() const
{
    return m_options.contains("node_format");
}

/**
 * \returns The command line option argument for the --node-format option or
 *   the empty string if the option was not used.
 */
S9sString
S9sOptions::nodeFormat() const
{
    return getString("node_format");
}

/**
 * \returns True if the --backup-format command line option was provided.
 */
bool
S9sOptions::hasBackupFormat() const
{
    return m_options.contains("backup_format");
}

/**
 * \returns The command line option argument for the --backup-format option or
 *   the empty string if the option was not used.
 */
S9sString
S9sOptions::backupFormat() const
{
    return getString("backup_format");
}

/**
 * \returns True if the --memory= command line option was provided.
 */
bool
S9sOptions::hasMemory() const
{
    return m_options.contains("memory");
}

/**
 * \returns The argument of the command line option --memory=
 */
S9sString
S9sOptions::memory() const
{
    return getString("memory");
}

/**
 * \returns True if the --container-format command line option was provided.
 */
bool
S9sOptions::hasContainerFormat() const
{
    return m_options.contains("container_format");
}

/**
 * \returns The command line option argument for the --container-format option
 *   or the empty string if the option was not used.
 */
S9sString
S9sOptions::containerFormat() const
{
    return getString("container_format");
}

/**
 * \returns True if the --link-format command line option was provided.
 */
bool
S9sOptions::hasLinkFormat() const
{
    return m_options.contains("link_format");
}

/**
 * \returns The command line option argument for the --link-format option or
 *   the empty string if the option was not used.
 */
S9sString
S9sOptions::linkFormat() const
{
    return getString("link_format");
}

/**
 * \returns True if the --user-format command line option was provided.
 */
bool
S9sOptions::hasUserFormat() const
{
    return m_options.contains("user_format");
}

/**
 * \returns The command line option argument for the --user-format option or
 *   the empty string if the option was not used.
 */
S9sString
S9sOptions::userFormat() const
{
    return getString("user_format");
}

/**
 * \returns True if the --json-format command line option was provided.
 */
bool
S9sOptions::hasJSonFormat() const
{
    return m_options.contains("json_format");
}

/**
 * \returns The command line option argument for the --json-format option or
 *   the empty string if the option was not used.
 */
S9sString
S9sOptions::jsonFormat() const
{
    return getString("json_format");
}

/**
 * \returns The command line option argument for the --graph option.
 */
S9sString
S9sOptions::graph() const
{
    return getString("graph");
}

/**
 * \param tryLocalUserToo if the user name could not be determined use the local
 *   OS user (getenv("USER")) instead.
 * \returns The Cmon user name used to authenticate the user on the Cmon system.
 *
 * This method returns the username on the Cmon backend (the Cmon user) that
 * will be used to authenticate the user on the Cmon system and identify
 * everything the user does (like job owner, cluster owner and so on).
 *
 * The command line option that belongs to this property is the --user.
 */
S9sString 
S9sOptions::userName(
        const bool tryLocalUserToo) const
{
    S9sString retval;

    if (m_options.contains("cmon_user"))
    {
        retval = m_options.at("cmon_user").toString();
    } else {
        retval = m_userConfig.variableValue("cmon_user");

        if (retval.empty())
            retval = m_systemConfig.variableValue("cmon_user");
    }

    if (retval.empty() && tryLocalUserToo)
        retval = getenv("USER");

    return retval;
}

/**
 * \returns The command line option argument for the --password option.
 */
S9sString
S9sOptions::password() const
{
    S9sString retval;

    if (m_options.contains("password"))
    {
        retval = m_options.at("password").toString();
    } else if (!m_userConfig.variableValue("cmon_user").empty())
    {
        /*
         * A username is defined in user config the we must
         * use the password from the user config
         */
        retval = m_userConfig.variableValue("cmon_password");
    } else {
        /*
         * Username is not defined in the user config, so
         * we can safely return the system's config password here
         */
        retval = m_systemConfig.variableValue("cmon_password");
    }

    return retval;
}

/**
 * \returns True if the --password command line option was provided.
 */
bool
S9sOptions::hasPassword() const
{
    return m_options.contains("password");
}

/**
 * \returns True if the --old-password command line option was provided.
 */
bool 
S9sOptions::hasOldPassword() const
{
    return m_options.contains("old_password");
}

/**
 * \returns The command line option argument for the --old-password option.
 */
S9sString
S9sOptions::oldPassword() const
{
    return getString("old_password");
}

/**
 * \returns True if the --new-password command line option was provided.
 */
bool 
S9sOptions::hasNewPassword() const
{
    return m_options.contains("new_password");
}

/**
 * \returns The command line option argument for the --new-password option.
 */
S9sString
S9sOptions::newPassword() const
{
    return getString("new_password");
}

/**
 * \returns the account that was provided using the --account command line
 *   options.
 */
S9sAccount
S9sOptions::account() const
{
    S9sAccount retval;

    if (m_options.contains("account"))
        retval = m_options.at("account").toAccount();

    if (getBool("private"))
        retval.setPrivate();
    
    return retval;
}

/**
 * \returns the username property of the account that was presented by the
 *   --account command line option or the empty string if the account was not
 *   provided.
 */
S9sString
S9sOptions::accountName() const
{
    S9sString retval = m_options.at("account").toAccount().userName();

    return retval;

}

/**
 * \returns True if the account description was successfully parsed and the 
 *   account was stored, false if the string is mallformed.
 */
bool
S9sOptions::setAccount(
        const S9sString &value)
{
    S9sAccount account(value);

    m_options["account"] = account;
    return !account.hasError();
}

/**
 * \returns the command line option argument for the --privileges option.
 */
S9sString
S9sOptions::privileges() const
{
    return getString("privileges");
}

/**
 * \returns the argument for the command line option --opt-group.
 */
S9sString
S9sOptions::optGroup() const
{
    return getString("opt_group");
}

/**
 * \returns the argument for the command line option --opt-name.
 */
S9sString
S9sOptions::optName() const
{
    return getString("opt_name");
}

/**
 * \returns the argument for the command line option --opt-value.
 */
S9sString
S9sOptions::optValue() const
{
    return getString("opt_value");
}

/**
 * \returns the argument for the command line option --output-dir.
 */
S9sString
S9sOptions::outputDir() const
{
    return getString("output_dir");
}


/**
 * \returns true if the --no-agent command line option was provided.
 */
bool
S9sOptions::noAgent() const
{
    return getBool("no_agent");
}

/**
 * \returns true if the --auto-agent command line option was provided.
 */
bool
S9sOptions::autoAgent() const
{
    return getBool("auto_agent");
}

/**
 * \returns the presence of the command line option --mask-passwords.
 */
bool
S9sOptions::maskPasswords() const
{
    char *variable;
    const char *key = "mask_passwords";
    S9sString   retval;

    variable = getenv("S9S_MASK_PASSWORDS");
    if (variable != NULL)
    {
        S9sString theString = variable;
        if (theString.toInt() > 0)
            return true;
    }

    /*
     * Return true if any of the config files
     * or command line defines mask_passwords
     */
    if (getBool(key))
        return true;

    if (m_userConfig.variableValue(key).toBoolean())
        return true;

    if (m_systemConfig.variableValue(key).toBoolean())
        return true;

    return false;
}

/**
 * \returns The argument for the --donor= command line option.
 */
S9sString
S9sOptions::donor() const
{
    return getString("donor");
}

/**
 * \returns The value for the --template= command line option.
 */
S9sString
S9sOptions::templateName() const
{
    return getString("template");
}

/**
 * \param protocol The protocol for which the config template should be
 *   returned, defaults to the empty string which will return the value for the
 *   --config-template= option.
 *
 * "haproxy": Returns the value for --haproxy-config-template.
 */
S9sString
S9sOptions::configTemplate(
        const S9sString &protocol) const
{
    if (protocol.toLower() == "haproxy")
        return getString("haproxy_config_template");

    return getString("config_template");
}


S9sString
S9sOptions::token() const
{
    return getString("token");
}


S9sString
S9sOptions::masterDelay() const
{
    if(m_options.contains("master_delay"))
        return getString("master_delay");
    return {};
}

int
S9sOptions::shardId() const
{
    return getInt("shard_id");
}


bool
S9sOptions::noInstall() const
{
    return getBool("no_install");
}

bool
S9sOptions::noTerminate() const
{
    return getBool("no_terminate");
}


/**
 * \returns The value for the --cloud= command line option.
 */
S9sString
S9sOptions::cloudName() const
{
    return getString("cloud");
}

S9sString
S9sOptions::subnetId() const
{
    return getString("subnet_id");
}

S9sString
S9sOptions::vpcId() const
{
    return getString("vpc_id");
}

/**
 * \returns The value for the --image= command line option.
 */
S9sString
S9sOptions::imageName() const
{
    return getString("image");
}

/**
 * \returns The value for the --image-os-user= command line option.
 */
S9sString
S9sOptions::imageOsUser() const
{
    return getString("image_os_user");
}

/**
 * \returns The value for the --extensions= command line option.
 */
S9sString
S9sOptions::extensions() const
{
    return getString("extensions");
}

/**
 * \returns The value for the --pghba-preset= command line option.
 */
S9sString
S9sOptions::pgHbaPreset() const
{
    return getString("pghba_preset");
}

/**
 * \returns True if the --save-as-hba-preset flag was provided.
 */
bool
S9sOptions::saveAsHbaPreset() const
{
    return getBool("save_as_hba_preset");
}

/**
 * \returns The value for the --hba-preset-name= command line option.
 */
S9sString
S9sOptions::hbaPresetName() const
{
    return getString("hba_preset_name");
}

S9sVariantList
S9sOptions::pgHbaRules() const
{
    if (m_options.contains("pghba_rules"))
        return m_options.at("pghba_rules").toVariantList();
    return S9sVariantList();
}

/**
 * Parses --pghba-rules entries using pg_hba.conf native space-separated format.
 * Multiple rules are semicolon-separated.
 * local rules:      "local database user method"             (4 tokens, no address)
 * all other types:  "type database user address method"      (5 tokens)
 * Example: "host all viafirma 192.168.201.0/24 md5;local all all trust"
 */
bool
S9sOptions::appendPgHbaRules(
        const S9sString &stringRep)
{
    S9sVariantList entries    = stringRep.split(";");
    S9sVariantList rulesToSet = pgHbaRules();

    for (uint idx = 0u; idx < entries.size(); ++idx)
    {
        S9sString      entryString = entries[idx].toString().trim();
        S9sVariantList parts       = entryString.split(" \t");
        S9sVariantMap  rule;

        if (parts.size() == 4)
        {
            if (parts[0].toString().toLower() != "local")
                return false;

            rule["type"]     = parts[0].toString().toLower();
            rule["database"] = parts[1].toString();
            rule["user"]     = parts[2].toString();
            rule["address"]  = "";
            rule["method"]   = parts[3].toString();
        } else if (parts.size() == 5)
        {
            // local connections never carry an address field
            if (parts[0].toString().toLower() == "local")
                return false;

            rule["type"]     = parts[0].toString().toLower();
            rule["database"] = parts[1].toString();
            rule["user"]     = parts[2].toString();
            rule["address"]  = parts[3].toString();
            rule["method"]   = parts[4].toString();
        } else {
            return false;
        }

        rulesToSet << rule;
    }

    m_options["pghba_rules"] = rulesToSet;
    return true;
}

/**
 *
 * \code{.js}
 * "volumes": [ 
 * {
 *     "name": "volume-1",
 *     "size": 10,
 *     "type": "hdd"
 * } ],
 * \endcode
 */
S9sVariantList
S9sOptions::volumes() const
{
    S9sVariantList retval;

    if (m_options.contains("volumes"))
        retval =  m_options.at("volumes").toVariantList();

    return retval;
}

/**
 * Example:
 * --volumes="vol1:5:hdd;vol2:10:hdd"
 */
bool
S9sOptions::appendVolumes(
        const S9sString &stringRep)
{
    S9sVariantList volumeStrings = stringRep.split(";");
    S9sVariantList volumesToSet  = volumes();

    for (uint idx = 0u; idx < volumeStrings.size(); ++idx)
    {
        S9sString volumeString = volumeStrings[idx].toString();
        S9sVariantList parts = volumeString.split(":");
        S9sVariantMap  volume;
        S9sString      name;
        S9sString      size;
        S9sString      type;

        if (parts.size() == 1)
        {
            name.sprintf("volume-%u", volumesToSet.size());
            type = "hdd";
            size = parts[0].toString();
        } else if (parts.size() == 2)
        {
            name.sprintf("volume-%u", volumesToSet.size());
            type = parts[1].toString();
            size = parts[0].toString();
        } else if (parts.size() == 3)
        {
            name = parts[0].toString();
            type = parts[2].toString();
            size = parts[1].toString();
        } else {
            return false;
        }

        if (size.toInt() <= 0)
            return false;

        volume["name"] = name;
        volume["type"] = type;
        volume["size"] = size.toInt();

        volumesToSet << volume;
    }

    m_options["volumes"] = volumesToSet;

    return true;
}

/**
 * \return True if the --force command line option is provided.
 */
bool
S9sOptions::force() const
{
    return getBool("force");
}

bool
S9sOptions::dry() const
{
    return getBool("dry");
}

bool
S9sOptions::useInternalRepos() const
{
    bool retval = false;

    if (m_options.contains("use_internal_repos"))
    {
        retval = m_options.at("use_internal_repos").toBoolean();
    } else {
        retval = m_userConfig.variableValue("use_internal_repos").toBoolean();
        if (!retval)
        {
            retval = m_systemConfig.variableValue(
                    "use_internal_repos").toBoolean();
        }
    }

    return retval;
}

bool
S9sOptions::useLocalRepo() const
{
    return !localRepoName().empty();
}

bool
S9sOptions::createLocalRepo() const
{
    if (m_options.contains("create_local_repository"))
        return m_options.at("create_local_repository").toBoolean();

    return false;
}

S9sString
S9sOptions::localRepoName() const
{
    if (m_options.contains("local_repository"))
        return m_options.at("local_repository").toString();

    return S9sString();
}

bool
S9sOptions::keepFirewall() const
{
    bool retval = false;

    if (m_options.contains("keep_firewall"))
    {
        retval = m_options.at("keep_firewall").toBoolean();
    } else {
        retval = m_userConfig.variableValue("keep_firewall").toBoolean();
        if (!retval)
        {
            retval = m_systemConfig.variableValue(
                    "keep_firewall").toBoolean();
        }
    }

    return retval;
}

/**
 * \returns true if the --uninstall command line option was provided.
 */
bool
S9sOptions::uninstall() const
{
    return getBool("uninstall");
}

/**
 * \returns true if the --unregister-only command line option was provided.
 */
bool
S9sOptions::unregisterOnly() const
{
    return getBool("unregister_only");
}

/**
 * \returns true if the --with-database command line option was provided.
 */
bool
S9sOptions::withDatabase() const
{
    return getBool("with_database");
}

/**
 * \returns true if the --with-timescaledb command line option was provided.
 */
bool
S9sOptions::withTimescaleDb() const
{
    return getBool("with_timescaledb");
}

S9sString
S9sOptions::upgradeToVersion() const
{
    return getString("upgrade_to_version");
}

S9sString
S9sOptions::upgradeMethod() const
{
    return getString("upgrade_method");
}

/**
 * \returns  true if the old node data after major upgrade should be deleted.
 */
bool
S9sOptions::deleteOldNode() const
{
    return getBool("delete_old_node");
}

int
S9sOptions::upgradeTmpPort() const
{
    return getString("upgrade_tmp_port").toInt();
}

int
S9sOptions::ucsPort() const
{
    return getString("ucs_port").toInt();
}

bool
S9sOptions::preserveConfiguration() const
{
    return getBool("preserve_configuration");
}


S9sString
S9sOptions::dbName() const
{
    return getString("db_name");
}


S9sString
S9sOptions::dbOwner() const
{
    return getString("db_owner");
}

S9sString
S9sOptions::dbTables() const
{
    return getString("db_tables");
}

/**
 * \returns The argument for the --backup-directory option or the
 *   backup_directory config value.
 */
S9sString
S9sOptions::backupDir() const
{
    S9sString  retval;

    if (m_options.contains("backup_directory"))
    {
        retval = m_options.at("backup_directory").toString();
    } else {
        retval = m_userConfig.variableValue("backup_directory");
        if (retval.empty())
            retval = m_systemConfig.variableValue("backup_directory");
    }

    return retval;
}

bool
S9sOptions::hasSnapshotRepositoryNameOption() const
{
    return m_options.contains("snapshot_repository");
}


/**
 * \returns The argument for the --snapshot-repository option or the
 *   snapshot_repository config value.
 */
S9sString
S9sOptions::snapshotRepositoryName() const
{
    S9sString  retval;

    if (m_options.contains("snapshot_repository"))
    {
        retval = m_options.at("snapshot_repository").toString();
    } else {
        retval = m_userConfig.variableValue("snapshot_repository");
        if (retval.empty())
            retval = m_systemConfig.variableValue("snapshot_repository");
    }

    return retval;
}

bool
S9sOptions::hasSnapshotRepositoryTypeOption() const
{
    return m_options.contains("snapshot_repository_type");
}


/**
 * \returns The argument for the --snapshot-repotype option or the
 *   snapshot_repository_type config value.
 */
S9sString
S9sOptions::snapshotRepositoryType() const
{
    S9sString  retval;

    if (m_options.contains("snapshot_repository_type"))
    {
        retval = m_options.at("snapshot_repository_type").toString();
    } else {
        retval = m_userConfig.variableValue("snapshot_repository_type");
        if (retval.empty())
            retval = m_systemConfig.variableValue("snapshot_repository_type");
    }

    return retval;
}

bool
S9sOptions::hasS3bucketOption() const
{
    return m_options.contains("s3_bucket");
}

/**
 * \returns The argument for the --s3-bucket option or the
 *   s3_bucket value.
 */
S9sString
S9sOptions::s3bucket() const
{
    S9sString  retval;

    if (m_options.contains("s3_bucket"))
    {
        retval = m_options.at("s3_bucket").toString();
    } else {
        retval = m_userConfig.variableValue("s3_bucket");
        if (retval.empty())
            retval = m_systemConfig.variableValue("s3_bucket");
    }

    return retval;
}

bool
S9sOptions::hasS3regionOption() const
{
    return m_options.contains("s3_region");
}

/**
 * \returns The argument for the --s3-region option or the
 *   s3_region value.
 */
S9sString
S9sOptions::s3region() const
{
    S9sString  retval;

    if (m_options.contains("s3_region"))
    {
        retval = m_options.at("s3_region").toString();
    } else {
        retval = m_userConfig.variableValue("s3_region");
        if (retval.empty())
            retval = m_systemConfig.variableValue("s3_region");
    }

    return retval;
}

bool
S9sOptions::hasS3AccessKeyIdOption() const
{
    return m_options.contains("s3_access_key_id");
}

/**
 * \returns The argument for the --s3-access-key-id option
 */
S9sString
S9sOptions::s3AccessKeyId() const
{
    S9sString  retval;

    if (m_options.contains("s3_access_key_id"))
    {
        retval = m_options.at("s3_access_key_id").toString();
    } else {
        retval = m_userConfig.variableValue("s3_access_key_id");
        if (retval.empty())
            retval = m_systemConfig.variableValue("s3_access_key_id");
    }

    return retval;
}

bool
S9sOptions::hasS3SecretKeyOption() const
{
    return m_options.contains("s3_secret_key");
}

/**
 * \returns The argument for the --s3-secrete-key option
 */
S9sString
S9sOptions::s3SecretKey() const
{
    S9sString  retval;

    if (m_options.contains("s3_secret_key"))
    {
        retval = m_options.at("s3_secret_key").toString();
    } else {
        retval = m_userConfig.variableValue("s3_secret_key");
        if (retval.empty())
            retval = m_systemConfig.variableValue("s3_secret_key");
    }

    return retval;
}

bool
S9sOptions::hasEndpointOption() const
{
    return m_options.contains("endpoint");
}

/**
 * \returns The argument for the --endpoint option
 */
S9sString
S9sOptions::endpoint() const
{
    S9sString  retval;

    if (m_options.contains("endpoint"))
    {
        retval = m_options.at("endpoint").toString();
    } else {
        retval = m_userConfig.variableValue("endpoint");
        if (retval.empty())
            retval = m_systemConfig.variableValue("endpoint");
    }

    return retval;
}

bool
S9sOptions::hasCommentOption() const
{
    return m_options.contains("comment");
}

/**
 * \returns The argument for the --comment option
 */
S9sString
S9sOptions::comment() const
{
    S9sString  retval;
    if (m_options.contains("comment"))
        retval = m_options.at("comment").toString();

    return retval;
}

/**
 * \returns true if the --use-ssl option was given, with or without a value.
 *
 * The property is left out of the request when it was not given, so the
 * controller applies its own default, which is the same true.
 */
bool
S9sOptions::hasUseSsl() const
{
    return m_options.contains("use_ssl");
}

/**
 * \returns The value of the --use-ssl option, true when it carried no value.
 */
bool
S9sOptions::useSsl() const
{
    if (m_options.contains("use_ssl"))
        return m_options.at("use_ssl").toBoolean();

    return true;
}

/**
 * \returns true if the --insecure-ssl option was given, with or without a value.
 *
 * The property is left out of the request when it was not given, so the
 * controller applies its own default, which is the same false.
 */
bool
S9sOptions::hasInsecureSsl() const
{
    return m_options.contains("insecure_ssl");
}

/**
 * \returns The value of the --insecure-ssl option, false when it carried no
 *   value. Skipping certificate verification must always be spelled out as
 *   --insecure-ssl=true.
 */
bool
S9sOptions::insecureSsl() const
{
    if (m_options.contains("insecure_ssl"))
        return m_options.at("insecure_ssl").toBoolean();

    return false;
}

/**
 * \returns The argument for the --cloud-only option
 */
bool
S9sOptions::cloudOnly() const
{
    return m_options.contains("cloud_only");
}


/**
 * \returns The argument for the --delete-after-upload option
 */
bool
S9sOptions::deleteAfterUpload() const
{
    return m_options.contains("delete_after_upload");
}


bool
S9sOptions::hasCloudProviderOption() const
{
    return m_options.contains("cloud_provider");
}

/**
 * \returns The argument for the --cloud-provider option 
 */
S9sString
S9sOptions::cloudProvider() const
{
    S9sString  retval;

    if (m_options.contains("cloud_provider"))
    {
        retval = m_options.at("cloud_provider").toString();
    } else {
        retval = m_userConfig.variableValue("cloud_provider");
        if (retval.empty())
            retval = m_systemConfig.variableValue("cloud_provider");
    }

    return retval;
}


/**
 * \returns The argument for the --snapshot-location option or the
 *   snapshot_location config value.
 */
S9sString
S9sOptions::snapshotLocation() const
{
    S9sString  retval;

    if (m_options.contains("snapshot_location"))
    {
        retval = m_options.at("snapshot_location").toString();
    } else {
        retval = m_userConfig.variableValue("snapshot_location");
        if (retval.empty())
            retval = m_systemConfig.variableValue("snapshot_location");
    }

    return retval;
}

/**
 * \returns The argument for the --storage-host option or the
 *   storage_host config value.
 */
S9sString
S9sOptions::storageHost() const
{
    S9sString  retval;

    if (m_options.contains("storage_host"))
    {
        retval = m_options.at("storage_host").toString();
    } else {
        retval = m_userConfig.variableValue("storage_host");
        if (retval.empty())
            retval = m_systemConfig.variableValue("storage_host");
    }

    return retval;
}


/**
 * \returns The argument for the --pitr-stop-time option.
 */
S9sString
S9sOptions::pitrStopTime() const
{
    S9sString  retval;

    if (m_options.contains("pitr_stop_time"))
    {
        retval = m_options.at("pitr_stop_time").toString();
    }

    return retval;
}

/**
 * The options selecting what an Elasticsearch or OpenSearch restore brings
 * back, stored under the names of the job_data fields they set.
 */
static const char *const elasticRestoreKeys[] = {
    "elastic_restore_indices", "elastic_restore_rename_pattern",
    "elastic_restore_rename_replacement", "elastic_restore_cluster_state",
    "elastic_restore_feature_states", "elastic_restore_full_cluster",
    "elastic_restore_timeout_minutes" };

enum ElasticRestoreMinutes { MinutesOk, MinutesNotWhole, MinutesOutOfRange };

/**
 * Reads the text of --elastic-restore-timeout-minutes as the controller takes
 * the value: decimal digits only (a leading zero is not octal), from 1 to
 * 43200. The digits are read one at a time and the reading stops above the
 * range, so no text, however long, overflows a number.
 */
static ElasticRestoreMinutes
readElasticRestoreMinutes(
        const S9sString &text,
        int             &minutes)
{
    bool   negative = !text.empty() && text[0] == '-';
    size_t first    = negative ? 1 : 0;
    int    value    = 0;

    if (text.size() == first)
        return MinutesNotWhole;

    for (size_t idx = first; idx < text.size(); ++idx)
    {
        if (!isdigit(static_cast<unsigned char>(text[idx])))
            return MinutesNotWhole;
    }

    if (negative)
        return MinutesOutOfRange;

    for (size_t idx = first; idx < text.size(); ++idx)
    {
        value = value * 10 + (text[idx] - '0');
        if (value > 43200)
            return MinutesOutOfRange;
    }

    if (value < 1)
        return MinutesOutOfRange;

    minutes = value;
    return MinutesOk;
}

/**
 * \returns The job_data fields set by the --elastic-restore-* options, only
 *   those of the options that were given.
 */
S9sVariantMap
S9sOptions::elasticRestoreOptions() const
{
    S9sVariantMap retval;

    for (const char *key : elasticRestoreKeys)
    {
        if (m_options.contains(key))
            retval[key] = m_options.at(key);
    }

    /*
     * The controller takes the minutes as a JSON integer, not as text. Only a
     * value checkOptionsBackup() accepts is converted; refused text stays
     * text.
     */
    if (retval.contains("elastic_restore_timeout_minutes"))
    {
        int minutes = 0;

        if (readElasticRestoreMinutes(
                    retval.at("elastic_restore_timeout_minutes").toString(),
                    minutes) == MinutesOk)
        {
            retval["elastic_restore_timeout_minutes"] = minutes;
        }
    }

    return retval;
}

/**
 * \returns The argument for the --cluster-decryption-key option.
 */
int
S9sOptions::clusterDecryptionKey() const
{
    uint retval = 0;

    if (m_options.contains("cluster_decryption_key"))
    {
        retval = m_options.at("cluster_decryption_key").toInt();
    }

    return retval;
}


S9sString
S9sOptions::subDirectory() const
{
    return getString("subdirectory");
}

S9sString
S9sOptions::tempDirPath() const
{
    return getString("temp_dir_path");
}

bool
S9sOptions::keepTempDir() const
{
    return getBool("keep_temp_dir");
}

/**
 * \returns true if the --encrypt-backup command line option was provided.
 */
bool
S9sOptions::encryptBackup() const
{
    return getBool("encrypt_backup");
}

/**
 * \returns true if the --compression command line option was provided.
 */
bool
S9sOptions::noCompression() const
{
    return getBool("no_compression");
}

/**
 * \returns value of specified --compression-lelvel option if provided. Default value otherwise -1
 */
int
S9sOptions::compressionLevel() const
{
    if(m_options.contains("compression_level"))
        return m_options.at("compression_level").toInt();
    return -1;
}


bool
S9sOptions::pitrCompatible() const
{
    return getBool("pitr_compatible");
}

/**
 * \returns true if the --use-pigz command line option was provided.
 */
bool
S9sOptions::usePigz() const
{
    return getBool("use_pigz");
}

/**
 * \returns true if the --on-node command line option was provided.
 */
bool
S9sOptions::onNode() const
{
    return getBool("on_node");
}

/**
 * \returns true if the --on-controller command line option was provided.
 */
bool
S9sOptions::onController() const
{
    return getBool("on_controller");
}


/**
 * \returns the value provided with --backup-method or the backup_method
 *   configuration file value or the empty string if none of those are 
 *   provided.
 *
 * The controller currently supports 'ndb', 'mysqldump', 'mariadb-dump',
 * 'xtrabackupfull', 'xtrabackupincr', 'mariabackupfull', 'mariabackupincr',
 * 'mongodump', 'percona-backup-mongodb', 'pgdump', 'pgdumpall',
 * 'pg_basebackup', 'pgbackrestfull', 'pgbackrestincr', 'pgbackrestdiff',
 * 'clickhouse-native' and 'clickhouse-native-incr'.
 * Now that mariadb 11.4 has only 'mariadb-dump' binary backup method name is valid
 * but will be programatically treated as 'mysqldump' and this is the value on property.
 */
S9sString
S9sOptions::backupMethod() const
{
    S9sString  retval;

    if (m_options.contains("backup_method"))
    {
        retval = m_options.at("backup_method").toString();
    } else {
        retval = m_userConfig.variableValue("backup_method");
        if (retval.empty())
            retval = m_systemConfig.variableValue("backup_method");
    }

    return retval;
}

/**
 * \returns the value provided with --backup-path or the backup_path
 *   configuration file value or the empty string if none of those are 
 *   provided.
 */
S9sString
S9sOptions::backupPath() const
{
    S9sString  retval;

    if (m_options.contains("backup_path"))
    {
        retval = m_options.at("backup_path").toString();
    } else {
        retval = m_userConfig.variableValue("backup_path");
        if (retval.empty())
            retval = m_systemConfig.variableValue("backup_path");
    }

    return retval;
}

/**
 * \returns the value provided with --backup-source-address
 *   or the empty string if not defined
 */
S9sString
S9sOptions::backupSourceAddress() const
{
    S9sString  retval;
    if (m_options.contains("backup_source_address"))
        retval = m_options.at("backup_source_address").toString();
    return retval;
}



/**
 * \returns the value received for the --databases command line option.
 */
S9sString
S9sOptions::databases() const
{
    return getString("databases");
}

/**
 * \returns the value received for the --exclude-tables command line option.
 */
S9sString
S9sOptions::excludeTables() const
{
    return getString("exclude_tables");
}


/**
 * \returns the value received for the --include-tables command line option.
 */
S9sString
S9sOptions::includeTables() const
{
    return getString("include_tables");
}

/**
 * \returns the value received for the --schemas command line option.
 */
S9sString
S9sOptions::schemas() const
{
    return getString("include_schemas");
}

/**
 * \returns the value received for the --exclude-schemas command line option.
 */
S9sString
S9sOptions::excludeSchemas() const
{
    return getString("exclude_schemas");
}

/**
 * \returns true if the --schema-only command line option was provided.
 */
bool
S9sOptions::schemaOnly() const
{
    return getBool("schema_only");
}

/**
 * \returns true if the --data-only command line option was provided.
 */
bool
S9sOptions::dataOnly() const
{
    return getBool("data_only");
}

/**
 * \returns true if the --no-owner command line option was provided.
 */
bool
S9sOptions::noOwner() const
{
    return getBool("no_owner");
}

/**
 * \returns true if the --no-privileges command line option was provided.
 */
bool
S9sOptions::noPrivileges() const
{
    return getBool("no_privileges");
}

bool
S9sOptions::setParallellism(
        const S9sString &value)
{
    int integerValue = value.toInt();
    
    if (integerValue < 1)
    {
        m_errorMessage.sprintf(
                "The value '%s' is invalid for parallellism.",
                STR(value));

        m_exitStatus = BadOptions;
        return false;        
    }

    m_options["parallellism"] = integerValue;
    return true;
}

bool
S9sOptions::hasFirewalls() const
{
    return m_options.contains("firewalls");
}

S9sString
S9sOptions::firewalls() const
{
    return getString("firewalls");
}

/**
 * \returns The option argument for the --region option.
 */
S9sString
S9sOptions::region() const
{
    return getString("region");
}

/**
 * \returns The option argument for the --shell-command option.
 */
S9sString
S9sOptions::shellCommand() const
{
    return getString("shell_command");
}

bool 
S9sOptions::hasJobTags() const
{
    return m_options.contains("job_tags");
}

/**
 * \returns The list of tags passed as the argument for the --job-tags command
 *   line option.
 */
S9sVariantList
S9sOptions::jobTags() const
{
    S9sVariantList retval;

    if (m_options.contains("job_tags"))
        retval = m_options.at("job_tags").toVariantList();

    return retval;
}

/**
 * \param value The argument, a list of strings with , or ; as field separator.
 *
 * This is where we store the argument of the command line option --job-tags. 
 */
bool
S9sOptions::setJobTags(
        const S9sString &value)
{
    S9sVariantList tags = value.split(";,");

    m_options["job_tags"] = tags;
    return true;
}

/**
 * \returns The list of tags passed as the argument for the --with-tags command
 *   line option.
 */
S9sVariantList
S9sOptions::withTags() const
{
    S9sVariantList retval;

    if (m_options.contains("with_tags"))
        retval = m_options.at("with_tags").toVariantList();

    return retval;
}

/**
 * \param value The argument, a list of strings with , or ; as field separator.
 *
 * This is where we store the argument of the command line option --with-tags. 
 */
bool
S9sOptions::setWithTags(
        const S9sString &value)
{
    S9sVariantList tags = value.split(";,");

    m_options["with_tags"] = tags;
    return true;
}

/**
 * \returns The list of tags passed as the argument for the --without-tags 
 *   command line option.
 */
S9sVariantList
S9sOptions::withoutTags() const
{
    S9sVariantList retval;

    if (m_options.contains("without_tags"))
        retval = m_options.at("without_tags").toVariantList();

    return retval;
}

/**
 * \param value The argument, a list of strings with , or ; as field separator.
 *
 * This is where we store the argument of the command line option 
 * --without-tags. 
 */
bool
S9sOptions::setWithoutTags(
        const S9sString &value)
{
    S9sVariantList tags = value.split(";,");

    m_options["without_tags"] = tags;
    return true;
}


bool
S9sOptions::hasParallellism() const
{
    return m_options.contains("parallellism");
}

/**
 * \returns the integer value of the command line option argument for
 * --parallellism.
 */
int
S9sOptions::parallellism() const
{
    int retval = 1;

    if (m_options.contains("parallellism"))
        retval = m_options.at("parallellism").toInt();

    return retval;
}

/**
 * \param value The command line option argument of --compression-threads.
 * \returns True if the value is a positive integer and so it was stored.
 *
 * The number of compression threads the backup should use: pigz processes, or
 * xtrabackup's --compress-threads with its built-in compression. When it is not
 * set the controller calculates the pigz number (for xtrabackup/mariabackup
 * from the node's cores, capped by --parallellism); when set it overrides that
 * calculation.
 */
bool
S9sOptions::setCompressionThreads(
        const S9sString &value)
{
    int integerValue = value.toInt();

    if (integerValue < 1)
    {
        m_errorMessage.sprintf(
                "The value '%s' is invalid for compression threads.",
                STR(value));

        m_exitStatus = BadOptions;
        return false;
    }

    m_options["compression_threads"] = integerValue;
    return true;
}

bool
S9sOptions::hasCompressionThreads() const
{
    return m_options.contains("compression_threads");
}

/**
 * \returns the integer value of the command line option argument for
 * --compression-threads, 0 if it was not provided.
 */
int
S9sOptions::compressionThreads() const
{
    int retval = 0;

    if (m_options.contains("compression_threads"))
        retval = m_options.at("compression_threads").toInt();

    return retval;
}

bool
S9sOptions::setBackupRetention(
        const S9sString &value)
{
    if (!value.looksInteger())
    {
        m_errorMessage.sprintf(
                "The value '%s' is invalid for retention.",
                STR(value));

        m_exitStatus = BadOptions;
        return false;
    }

    m_options["backup_retention"] = value.toInt();
    return true;
}

bool
S9sOptions::hasBackupRetention() const
{
    return m_options.contains("backup_retention");
}

int
S9sOptions::backupRetention() const
{
    return getInt("backup_retention");
}

bool
S9sOptions::setVirtualRouterId(
        const S9sString &value)
{
    if (!value.looksInteger())
    {
        m_errorMessage.sprintf(
                "The value '%s' is not a valid integer for "
                "--virtual-router-id.",
                STR(value));

        m_exitStatus = BadOptions;
        return false;
    }

    int id = value.toInt();
    if (id < 1 || id > 255)
    {
        m_errorMessage.sprintf(
                "The value %d is out of range for "
                "--virtual-router-id (must be 1-255).",
                id);

        m_exitStatus = BadOptions;
        return false;
    }

    m_options["virtual_router_id"] = id;
    return true;
}

bool
S9sOptions::setCloudRetention(
        const S9sString &value)
{
    if (!value.looksInteger())
    {
        m_errorMessage.sprintf(
                "The value '%s' is invalid for cloud retention.",
                STR(value));

        m_exitStatus = BadOptions;
        return false;
    }

    m_options["cloud_retention"] = value.toInt();
    return true;
}

bool
S9sOptions::hasCloudRetention() const
{
    return m_options.contains("cloud_retention");
}

int
S9sOptions::cloudRetention() const
{
    return getInt("cloud_retention");
}

bool
S9sOptions::setSafetyCopies(
        const S9sString &value)
{
    if (!value.looksInteger())
    {
        m_errorMessage.sprintf(
                "The value '%s' is invalid for safety copies.",
                STR(value));

        m_exitStatus = BadOptions;
        return false;
    }

    m_options["safety_copies"] = value.toInt();
    return true;
}

bool
S9sOptions::hasSafetyCopies() const
{
    return m_options.contains("safety_copies");
}

int
S9sOptions::safetyCopies() const
{
    return getInt("safety_copies");
}


/**
 * \returns true if the --full-path command line option was provided.
 */
bool
S9sOptions::fullPathRequested() const
{
    return getBool("full_path");
}

/**
 * \returns True if the --to-individual-files command line option was provided.
 */
bool
S9sOptions::toIndividualFiles() const
{
    return getBool("to_individual_files");
}

/**
 * \returns True if the --backup-datadir command line option was provided.
 */
bool
S9sOptions::backupDatadir() const
{
    return getBool("backup_datadir");
}

/**
 * \returns The value for the --datadir command line option.
 */
S9sString
S9sOptions::dataDir()
{
    return getString("datadir");
}


/**
 * \returns true if the main operation is "node".
 */
bool
S9sOptions::isNodeOperation() const
{
    return m_operationMode == Node;
}

/**
 * \returns true if the main operation is "log".
 */
bool
S9sOptions::isLogOperation() const
{
    return m_operationMode == Log;
}

/**
 * \returns true if the main operation is "event".
 */
bool
S9sOptions::isEventOperation() const
{
    return m_operationMode == Event;
}

/**
 * \returns true if the main operation is "alarm".
 */
bool
S9sOptions::isAlarmOperation() const
{
    return m_operationMode == Alarm;
}

/**
 * \returns true if the main operation is "script".
 */
bool
S9sOptions::isScriptOperation() const
{
    return m_operationMode == Script;
}

bool
S9sOptions::isSheetOperation() const
{
    return m_operationMode == Sheet;
}

/**
 * \returns true if the main operation is "server".
 */
bool
S9sOptions::isControllerOperation() const
{
    return m_operationMode == Controller;
}

/**
 * \returns true if the main operation is "server".
 */
bool
S9sOptions::isServerOperation() const
{
    return m_operationMode == Server;
}

/**
 * \returns true if the main operation is "tree".
 */
bool
S9sOptions::isTreeOperation() const
{
    return m_operationMode == Tree;
}

/**
 * \returns true if the main operation is "cluster".
 */
bool
S9sOptions::isClusterOperation() const
{
    return m_operationMode == Cluster;
}

/**
 * \returns true if the main operation is "container".
 */
bool
S9sOptions::isContainerOperation() const
{
    return m_operationMode == Container;
}

/**
 * \returns true if the main operation is "job".
 */
bool
S9sOptions::isJobOperation() const
{
    return m_operationMode == Job;
}

/**
 * \returns true if the main operation is "backup".
 */
bool
S9sOptions::isBackupOperation() const
{
    return m_operationMode == Backup;
}

/**
 * \returns true if the main operation is "process".
 */
bool
S9sOptions::isProcessOperation() const
{
    return m_operationMode == Process;
}

/**
 * \returns true if the main operation is "user".
 */
bool
S9sOptions::isUserOperation() const
{
    return m_operationMode == User;
}

/**
 * \returns true if the main operation is "group".
 */
bool
S9sOptions::isGroupOperation() const
{
    return m_operationMode == Group;
}


/**
 * \returns true if the main operation is "account".
 */
bool
S9sOptions::isAccountOperation() const
{
    return m_operationMode == Account;
}

/**
 * \returns true if the main operation is "maintenance".
 */
bool
S9sOptions::isMaintenanceOperation() const
{
    return m_operationMode == Maintenance;
}

/**
 * \returns true if the main operation is "metatype".
 */
bool
S9sOptions::isMetaTypeOperation() const
{
    return m_operationMode == MetaType;
}

/**
 * \returns true if the main operation is "report".
 */
bool
S9sOptions::isReportOperation() const
{
    return m_operationMode == Report;
}

/**
 * \returns true if the main operation is "replication".
 */
bool
S9sOptions::isReplicationOperation() const
{
    return m_operationMode == Replication;
}

/**
 * \returns true if the main operation is "dbschema".
 */
bool
S9sOptions::isDbSchemaOperation() const
{
    return m_operationMode == DbSchema;
}

/**
 * \returns true if the main operation is "dbversions".
 */
bool
S9sOptions::isDbVersionsOperation() const
{
    return m_operationMode == DbVersions;
}

/**
 * \returns true if the main operation is "cloud-credentials".
 */
bool
S9sOptions::isCloudCredentialsOperation() const
{
    return m_operationMode == CloudCredentials;
}

/**
 * \returns true if the main operation is "watchlists".
 */
bool
S9sOptions::isWatchlistsOperation() const
{
    return m_operationMode == Watchlists;
}

/**
 * \returns true if the main operation is "watchlists".
 */
bool
S9sOptions::isPoolControllersOperation() const
{
    return m_operationMode == Controllers;
}




/**
 * \returns True if the --help command line option was provided.
 */
bool
S9sOptions::isHelpRequested() const
{
    return getBool("help");
}

/**
 * \returns true if the "list" function is requested by providing the --list
 *   command line option.
 */
bool
S9sOptions::isListRequested() const
{
    return getBool("list");
}

/**
 * \returns true if the "list-queries" function is requested by providing the 
 *   --list-queries command line option.
 */
bool
S9sOptions::isListQueriesRequested() const
{
    return getBool("list_queries");
}

/**
 * \returns true if the "top-queries" function is requested by providing the 
 *   --top-queries command line option.
 */
bool
S9sOptions::isTopQueriesRequested() const
{
    return getBool("top_queries");
}

bool
S9sOptions::isListDigestsRequested() const
{
    return getBool("list_digests");
}

bool
S9sOptions::isTopDigestsRequested() const
{
    return getBool("top_digests");
}

/**
 * \returns true if the --current option was provided.
 */
bool
S9sOptions::isCurrentRequested() const
{
    return getBool("current");
}

/**
 * \returns true if the --next option was provided.
 */
bool
S9sOptions::isNextRequested() const
{
    return getBool("next");
}


bool
S9sOptions::isEnableCmonHaRequested() const
{
    return getBool("enable_cmon_ha");
}

/**
 * \returns True if the --list-partitions command line option is provided.
 */
bool
S9sOptions::isListPartitionsRequested() const
{
    return getBool("list_partitions");
}

/**
 * \returns True if the --list-images command line option is provided.
 */
bool
S9sOptions::isListImagesRequested() const
{
    return getBool("list_images");
}

/**
 * \returns True if the --list-regions command line option is provided.
 */
bool
S9sOptions::isListRegionsRequested() const
{
    return getBool("list_regions");
}

/**
 * \returns True if the --list-subnets command line option is provided.
 */
bool
S9sOptions::isListSubnetsRequested() const
{
    return getBool("list_subnets");
}

/**
 * \returns True if the --list-templates command line option is provided.
 */
bool
S9sOptions::isListTemplatesRequested() const
{
    return getBool("list_templates");
}

/**
 * \returns True if the --list-memory command line option is provided.
 */
bool
S9sOptions::isListMemoryRequested() const
{
    return getBool("list_memory");
}

/**
 * \returns True if the --list-schedules command line option is provided.
 */
bool
S9sOptions::isListSchedulesRequested() const
{
    return getBool("list_schedules");
}

/**
 * \returns True if the --delete-schedules command line option is provided.
 */
bool
S9sOptions::isDeleteSchedulesRequested() const
{
    return getBool("delete_schedules");
}


/**
 * \returns True if the --create-schedule command line option is provided.
 */
bool
S9sOptions::isCreateScheduleRequested() const
{
    return getBool("create_schedule");
}

/**
 * \returns True if the --list-snapshot-repositories command line option is provided.
 */
bool
S9sOptions::isListSnapshotRepositoryRequested() const
{
    return getBool("list_snapshot_repositories");
}

/**
 * \returns True if the --delete-snapshot-repository command line option is provided.
 */
bool
S9sOptions::isDeleteSnapshotRepositoryRequested() const
{
    return getBool("delete_snapshot_repository");
}


/**
 * \returns True if the --create-snapshot-repository command line option is provided.
 */
bool
S9sOptions::isCreateSnapshotRepositoryRequested() const
{
    return getBool("create_snapshot_repository");
}

/**
 * \returns True if the --list-pgbackrest-repositories command line option
 *   is provided.
 */
bool
S9sOptions::isListPgBackRestRepositoriesRequested() const
{
    return getBool("list_pgbackrest_repositories");
}


/**
 * \returns True if the --get-acl command line option is provided.
 */
bool
S9sOptions::isGetAclRequested() const
{
    return getBool("get_acl");
}

bool
S9sOptions::isCatRequested() const
{
    return getBool("cat");
}

/**
 * \returns True if the --chown command line option is provided.
 */
bool
S9sOptions::isChOwnRequested() const
{
    return getBool("chown");
}

/**
 * \returns True if the --mkdir command line option is provided.
 */
bool
S9sOptions::isMkdirRequested() const
{
    return getBool("mkdir");
}

/**
 * \returns True if the --save command line option is provided.
 */
bool
S9sOptions::isSaveRequested() const
{
    return getBool("save");
}


/**
 * \returns True if the --touch command line option is provided.
 */
bool
S9sOptions::isMkfileRequested() const
{
    return getBool("mkfile");
}

/**
 * \returns True if the --rmdir command line option is provided.
 */
bool
S9sOptions::isRmdirRequested() const
{
    return getBool("rmdir");
}

/**
 * \returns True if the --access command line option is provided.
 */
bool
S9sOptions::isAccessRequested() const
{
    return getBool("access");
}

/**
 * \returns True if the --add-acl command line option is provided.
 */
bool
S9sOptions::isAddAclRequested() const
{
    return getBool("add_acl");
}

/**
 * \returns True if the --remove-acl command line option is provided.
 */
bool
S9sOptions::isRemoveAclRequested() const
{
    return getBool("remove_acl");
}

/**
 * \returns True if the --add-tag command line option is provided.
 */
bool
S9sOptions::isAddTagRequested() const
{
    return getBool("add_tag");
}

/**
 * \returns True if the --remove-tag command line option is provided.
 */
bool
S9sOptions::isRemoveTagRequested() const
{
    return getBool("remove_tag");
}


/**
 * \returns true if the "dbgrowth" function is requested by providing the --calculate-dbgrowth
 *   command line option.
 */
bool
S9sOptions::isCalculateDbGrowthRequested() const
{
    return getBool("calculate_dbgrowth");
}

/**
 * \returns true if the "dbgrowth" function is requested by providing the --dbgrowth
 *   command line option.
 */
bool
S9sOptions::isDbGrowthRequested() const
{
    return getBool("dbgrowth");
}

/**
 * \returns true if the "list_versions" function is requested by providing the --list-versions
 *   command line option.
 */
bool
S9sOptions::isListDbVersionsRequested() const
{
    return getBool("list_versions");
}

/**
 * \returns true if the "list_3d_versions" function is requested by providing the --list-3d-versions
 *   command line option.
 */
bool
S9sOptions::isListDb3dVersionsRequested() const
{
    return getBool("list_3d_versions");
}

/**
 * \returns true if the "use_vendor_api" function is requested by providing the --use-vendor-api
 *   command line option.
 */
bool
S9sOptions::isUseVendorApiRequested() const
{
    return getBool("use_vendor_api");
}


/**
 * \returns true if the "cluster_types" function is requested by providing the --cluster-types
 *   command line option.
 */
bool
S9sOptions::isGetClusterTypes() const
{
    return getBool("cluster_types");
}

/**
 * \returns true if the "vendors" function is requested by providing the --vendors
 *   command line option.
 */
bool
S9sOptions::isGetVendors() const
{
    return getBool("vendors");
}



/**
 * \returns true if the "date" function is presented by providing the --date
 *   command line option.
 */
bool
S9sOptions::hasDbSchemaDate() const
{
    return m_options.contains("date");
}

/**
 * \returns true if the "name" function is presented by providing the --name
 *   command line option.
 */
bool
S9sOptions::hasDbSchemaName() const
{
    return m_options.contains("name");
}

/**
 * \returns The option argument for the --date option.
 */
S9sString
S9sOptions::dBSchemaDate() const
{
    return getString("date");
}

/**
 * \returns The option argument for the --name option.
 */
S9sString
S9sOptions::dBSchemaName() const
{
    return getString("name");
}

/**
 * \returns The command line option argument for the --acl option or the empty
 *   string if the option was not provided.
 */
S9sString
S9sOptions::acl() const
{
    return getString("acl");
}

bool
S9sOptions::hasOwner() const
{
    return m_options.contains("owner");
}

S9sString
S9sOptions::ownerUserName() const
{
    S9sString retval = getString("owner");

    if (retval.contains(":"))
    {
        S9sVariantList parts = retval.split(":");
        retval = parts[0].toString();
    } 

    return retval;
}

S9sString
S9sOptions::ownerGroupName() const
{
    S9sString retval = getString("owner");

    if (retval.contains(":"))
    {
        S9sVariantList parts = retval.split(":");
        retval = parts[1].toString();
    } 

    return retval;
}


/**
 * \returns true if the "list_cloud_credentials" function is requested by providing the --list
 *   command line option.
 */
bool
S9sOptions::isListCloudCredentials() const
{
    return getBool("list_cloud_credentials");
}

/**
 * \returns true if the "create_cloud_credential" function is requested by providing the --create
 *   command line option.
 */
bool
S9sOptions::isCreateCloudCredential() const
{
    return getBool("create_cloud_credential");
}

/**
 * \returns true if the "delete_cloud_credential" function is requested by providing the --delete
 *   command line option.
 */
bool
S9sOptions::isDeleteCloudCredential() const
{
    return getBool("delete_cloud_credential");
}


/**
 * \returns true if the "list_watchlists" function is requested by providing the --list
 *   command line option.
 */
bool
S9sOptions::isListWatchlists() const
{
    return getBool("list_watchlists");
}

/**
 * \returns true if the "create_watchlist" function is requested by providing the --create
 *   command line option.
 */
bool
S9sOptions::isCreateWatchlist() const
{
    return getBool("create_watchlist");
}

/**
 * \returns true if the "update_watchlist" function is requested by providing the --update
 *   command line option.
 */
bool
S9sOptions::isUpdateWatchlist() const
{
    return getBool("update_watchlist");
}


/**
 * \returns true if the "delete_watchlist" function is requested by providing the --delete
 *   command line option.
 */
bool
S9sOptions::isDeleteWatchlist() const
{
    return getBool("delete_watchlist");
}

/**
 * \returns true if the "list_controllers" function is requested by providing the --list
 *   command line option.
 */
bool
S9sOptions::isListControllers() const
{
    return getBool("list_controllers");
}

/**
 * \returns true if the --print-deployment-info option was provided for controllers listing.
 */
bool
S9sOptions::isPrintDeploymentInfoRequested() const
{
    return getBool("print_deployment_info");
}

/**
 * \returns true if the "assignedController" operation is requested by providing the --assignment
 *   command line option on the "pool-controllers" subcommand.
 */
bool
S9sOptions::isAssignedController() const
{
    return getBool("assigned_controller");
}

bool
S9sOptions::isSetPoolModeRequested() const
{
    return getBool("set_pool_mode");
}

bool
S9sOptions::isUnsetPoolModeRequested() const
{
    return getBool("unset_pool_mode");
}

/**
 * \returns true if the --pool-readiness command line option was provided
 *   (asks the controller which pool mode prerequisites are still missing via
 *   the read-only getPoolModeReadiness RPC call).
 */
bool
S9sOptions::isPoolReadiness() const
{
    return getBool("pool_readiness");
}

/**
 * \returns true if the --no-require-db-cluster command line option was
 *   provided: --set-pool-mode then sends require_cmon_db_cluster=false, for a
 *   caller that manages the CC DB cluster itself.
 */
bool
S9sOptions::noRequireDbCluster() const
{
    return getBool("no_require_db_cluster");
}

/**
 * \returns true if the "add-controller" function is requested by providing
 * the --add-controller command line option.
 */
bool
S9sOptions::isAddController() const
{
    return getBool("add_controller");
}

/**
 * \returns true if the "add-db" function is requested by providing the
 * --add-db command line option (joins the given node into the pool's
 * cmon DB HA InnoDB Cluster as a SECONDARY, via the addCmonDbInstance job).
 */
bool
S9sOptions::isAddDb() const
{
    return getBool("add_db");
}

/**
 * \returns true if the "delete-db" function is requested by providing the
 * --delete-db command line option (removes a cmon DB instance from the
 * pool's cmon DB HA InnoDB Cluster via the deleteCmonDbInstance job).
 */
bool
S9sOptions::isDeleteDb() const
{
    return getBool("delete_db");
}

/**
 * \returns true if the "list-db" function is requested by providing the
 * --list-db command line option (lists the pool's cmon DB HA InnoDB
 * Cluster nodes via the read-only getCmonDbClusterNodes RPC call - not a
 * job, unlike --add-db/--delete-db).
 */
bool
S9sOptions::isListDb() const
{
    return getBool("list_db");
}

/**
 * \returns true if the "add-services-bundle" function is requested by
 * providing the --add-services-bundle command line option (installs a services
 * bundle on a pool controller host via the addServicesBundle job).
 */
bool
S9sOptions::isAddServicesBundle() const
{
    return getBool("add_services_bundle");
}

/**
 * \returns true if the "delete-services-bundle" function is requested by
 * providing the --delete-services-bundle command line option (removes the
 * services bundle of a pool controller host via the deleteServicesBundle job).
 */
bool
S9sOptions::isDeleteServicesBundle() const
{
    return getBool("delete_services_bundle");
}

/**
 * \returns true if the "list-services-bundles" function is requested by
 * providing the --list-services-bundles command line option (lists the pool's
 * services bundles via the read-only getServicesBundles RPC call).
 */
bool
S9sOptions::isListServicesBundles() const
{
    return getBool("list_services_bundles");
}

/**
 * \returns the site given by the --site command line option (for
 * --add-services-bundle, --add-controller, --add-db and --add-openbao),
 * empty when not given.
 */
S9sString
S9sOptions::site() const
{
    return getString("site");
}

/**
 * \returns true if the "bootstrap-db" function is requested by providing the
 * --bootstrap-db command line option (turns the main controller's own cmon DB
 * into the seed PRIMARY of the pool's cmon DB HA InnoDB Cluster via the
 * bootstrap_cmondb_cluster job).
 */
bool
S9sOptions::isBootstrapDb() const
{
    return getBool("bootstrap_db");
}

/**
 * \returns true if the --start command line option was provided for controllers
 */
bool
S9sOptions::isStartController() const
{
    return getBool("start_controller");
}

/**
 * \returns true if the --stop command line option was provided for controllers
 */
bool
S9sOptions::isStopController() const
{
    return getBool("stop_controller");
}

/**
 * \returns true if the --remove-controller command line option was provided for controllers
 */
bool
S9sOptions::isRemoveController() const
{
    return getBool("remove_controller");
}

/*
 * \returns true if the --update-cmon command line option was provided for controllers
 */
bool
S9sOptions::isUpdateCmon() const
{
    return getBool("update_cmon");
}

/*
 * \returns true if the --no-services-bundle command line option was provided
 *   (with --update-cmon: upgrade cmon only, not the services bundle).
 */
bool
S9sOptions::isNoServicesBundle() const
{
    return getBool("no_services_bundle");
}

bool
S9sOptions::isSetMaxClustersCapacityRequested() const
{
    return m_options.contains("max_clusters_capacity");
}

int
S9sOptions::getMaxClustersCapacity() const
{
    if (!m_options.contains("max_clusters_capacity"))
        return -1;
    return m_options.at("max_clusters_capacity").toInt();
}

/**
 * \returns true if the "installOpenBao" job is requested by providing the
 *   --add-openbao command line option on the "pool-controllers" subcommand.
 */
bool
S9sOptions::isAddOpenBao() const
{
    return getBool("add_openbao");
}

/**
 * \returns true if the "remove_openbao" job is requested by providing the
 *   --remove-openbao command line option on the "pool-controllers" subcommand.
 */
bool
S9sOptions::isRemoveOpenBao() const
{
    return getBool("remove_openbao");
}

/**
 * \returns true if the "stop_openbao" job is requested by providing the
 *   --stop-openbao command line option on the "pool-controllers" subcommand.
 */
bool
S9sOptions::isStopOpenBao() const
{
    return getBool("stop_openbao");
}

/**
 * \returns true if the "start_openbao" job is requested by providing the
 *   --start-openbao command line option on the "pool-controllers" subcommand.
 */
bool
S9sOptions::isStartOpenBao() const
{
    return getBool("start_openbao");
}

/**
 * \returns true if the --purge command line option was provided: the removed
 *   OpenBao node's configuration and data are deleted from its host.
 */
bool
S9sOptions::purge() const
{
    return getBool("purge");
}

/**
 * \returns true if the --orphan-only command line option was provided: the
 *   deleteServicesBundle job deletes an orphaned services bundle only.
 */
bool
S9sOptions::orphanOnly() const
{
    return getBool("orphan_only");
}

/**
 * \returns true if the --list-config-storage command line option was provided.
 */
bool
S9sOptions::isListConfigStorage() const
{
    return getBool("list_config_storage");
}

/**
 * \returns true if the --list-openbao-versions command line option was provided.
 */
bool
S9sOptions::isListOpenBaoVersions() const
{
    return getBool("list_openbao_versions");
}

/**
 * \returns true if any of the --openbao-* command line options was provided.
 *
 * Used by the option check to reject the parameters of the OpenBao installation
 * when no OpenBao installation was requested at all.
 */
bool
S9sOptions::hasOpenBaoOption() const
{
    return m_options.contains("openbao_mount")
        || m_options.contains("openbao_namespace")
        || m_options.contains("openbao_package_path")
        || m_options.contains("openbao_package")
        || m_options.contains("openbao_force_reinit");
}

/**
 * \returns The value of the --openbao-mount command line option or the empty
 *   string if no such an option is used.
 */
S9sString
S9sOptions::openBaoMount() const
{
    return getString("openbao_mount");
}

/**
 * \returns The value of the --openbao-namespace command line option or the empty
 *   string if no such an option is used.
 */
S9sString
S9sOptions::openBaoNamespace() const
{
    return getString("openbao_namespace");
}

/**
 * \returns The value of the --openbao-package-path command line option or the
 *   empty string if no such an option is used.
 */
S9sString
S9sOptions::openBaoPackagePath() const
{
    return getString("openbao_package_path");
}



/**
 * \returns The value of the --openbao-package command line option or the empty
 *   string if no such an option is used.
 */
S9sString
S9sOptions::openBaoPackage() const
{
    return getString("openbao_package");
}

/**
 * \returns true if the --openbao-force-reinit command line option was provided.
 */
bool
S9sOptions::openBaoForceReinit() const
{
    return getBool("openbao_force_reinit");
}

/**
 * \returns true if the --add-publication command line option was provided.
 */
bool
S9sOptions::isAddPublicationRequested() const
{
    return getBool("add_publication");
}

/**
 * \returns true if the --modify-publication command line option was provided.
 */
bool
S9sOptions::isModifyPublicationRequested() const
{
    return m_options.contains("modify_publication");
}

/**
 * \returns true if the --drop-publication command line option was provided.
 */
bool
S9sOptions::isDropPublicationRequested() const
{
    return getBool("drop_publication");
}

/**
 * \returns true if the --list-publications command line option was provided.
 */
bool
S9sOptions::isListPublicationsRequested() const
{
    return getBool("list_publications");
}

/**
 * \returns true if the --add-subscription command line option was provided.
 */
bool
S9sOptions::isAddSubscriptionRequested() const
{
    return getBool("add_subscription");
}

/**
 * \returns true if the --modify-subscription command line option was provided.
 */
bool
S9sOptions::isModifySubscriptionRequested() const
{
    return m_options.contains("modify_subscription");
}

/**
 * \returns true if the --drop-subscription command line option was provided.
 */
bool
S9sOptions::isDropSubscriptionRequested() const
{
    return getBool("drop_subscription");
}

/**
 * \returns true if the --list-subscriptions command line option was provided.
 */
bool
S9sOptions::isListSubscriptionsRequested() const
{
    return getBool("list_subscriptions");
}

/**
 * \returns The command line option argument for the --pub-name option.
 */
S9sString
S9sOptions::publicationName() const
{
    return getString("pub_name");
}

/**
 * \returns The command line option argument for the --pub-db-name option.
 */
S9sString
S9sOptions::publicationDbName() const
{
    return getString("pub_db_name");
}

/**
 * \returns The command line option argument for the --sub-name option.
 */
S9sString
S9sOptions::subscriptionName() const
{
    return getString("sub_name");
}

/**
 * \returns The command line option argument for the --sub-db-name option.
 */
S9sString
S9sOptions::subscriptionDbName() const
{
    return getString("sub_db_name");
}

/**
 * \returns The command line option argument for the --origin option.
 */
S9sString
S9sOptions::origin() const
{
    if (!hasOrigin())
        return "any";
    if (hasOrigin() && getString("origin").empty())
        return "any";

    return getString("origin");
}

/**
 * \returns if CLI has the --origin command line option
 */
bool
S9sOptions::hasOrigin() const
{
    return m_options.contains("origin");
}

/**
 * \returns The command line option argument for the --copy-data option.
 */
bool
S9sOptions::isCopyData() const
{
    if (!hasCopyData())
        return true;
    if (hasCopyData() && getString("copy_data").empty())
        return true;

    return getBool("copy_data");
}

/**
 * \returns if CLI has the --copy-data command line option
 */
bool
S9sOptions::hasCopyData() const
{
    return m_options.contains("copy_data");
}

/**
 * \returns The command line option argument for the --subcluster-id option.
 */
int
S9sOptions::subClusterId() const
{
    int retval = S9S_INVALID_CLUSTER_ID;
    if (m_options.contains("subcluster_id"))
    {
        retval = m_options.at("subcluster_id").toInt(S9S_INVALID_CLUSTER_ID);
    }
    return retval;
}

/**
 * \returns The command line option argument for the --subcluster-name option.
 */
S9sString
S9sOptions::subClusterName() const
{
    return getString("subcluster_name");
}

/**
 * \returns The command line option argument for the --include-all-tables option.
 */
bool
S9sOptions::includeAllTables() const
{
    return getBool("include_all_tables");
}

bool
S9sOptions::hasNewPublicationName() const
{
    return m_options.contains("new_pub_name");
}

S9sString
S9sOptions::newPublicationName() const
{
    return getString("new_pub_name");
}

bool
S9sOptions::hasNewSubscriptionName() const
{
    return m_options.contains("new_sub_name");
}

S9sString
S9sOptions::newSubscriptionName() const
{
    return getString("new_sub_name");
}


/**
 * \returns True if the --list-processors command line option is provided.
 */
bool
S9sOptions::isListProcessorsRequested() const
{
    return getBool("list_processors");
}

/**
 * \returns True if the --list-nics command line option is provided.
 */
bool
S9sOptions::isListNicsRequested() const
{
    return getBool("list_nics");
}

/**
 * \returns True if the --list-disks command line option is provided.
 */
bool
S9sOptions::isListDisksRequested() const
{
    return getBool("list_disks");
}

bool
S9sOptions::isListGroupsRequested() const
{
    return getBool("list-groups");
}

/**
 * \returns true if the --list-history command line option was provided
 *
 * Distinct from --list: that shows the alarms standing right now, this one
 * shows what the controller has recorded of alarms that already ended, which
 * it keeps for its own retention window.
 */
bool
S9sOptions::isListHistoryRequested() const
{
    return getBool("list_history");
}

/**
 * \returns true if the --stat command line option was provided to get a
 *   detailed list of something
 */
bool
S9sOptions::isStatRequested() const
{
    return getBool("stat");
}

bool
S9sOptions::isWatchRequested() const
{
    return getBool("watch");
}

bool
S9sOptions::isEditRequested() const
{
    return getBool("edit");
}

/**
 * \returns true if the "list-config" function is requested by providing the
 *     --list command line option.
 */
bool
S9sOptions::isListConfigRequested() const
{
    return getBool("list_config");
}

bool
S9sOptions::isGetLdapConfigRequested() const
{
    return getBool("get_ldap_config");
}

bool
S9sOptions::isGetClusterInfoCacheStatisticsRequested() const
{
    return getBool("get_cluster_info_cache_statistics");
}

bool
S9sOptions::isSetLdapConfigRequested() const
{
    return getBool("set_ldap_config");
}

/**
 * \returns true if the "change-config" function is requested by providing the
 *     --change-config command line option.
 */
bool
S9sOptions::isChangeConfigRequested() const
{
    return getBool("change_config");
}

/**
 * \returns true if the "disable-config" function is requested by providing the
 *     --unset-config command line option.
 */
bool
S9sOptions::isUnsetConfigRequested() const
{
    return getBool("unset_config");
}

/**
 * \returns true if the "pull-config" function is requested by providing the
 *     --pull-config command line option.
 */
bool
S9sOptions::isPullConfigRequested() const
{
    return getBool("pull_config");
}

/**
 * \returns true if the "push-config" function is requested by providing the
 *     --push-config command line option.
 */
bool
S9sOptions::isPushConfigRequested() const
{
    return getBool("push_config");
}

/**
 * \returns true if the --list-properties main option was provided.
 */
bool
S9sOptions::isListPropertiesRequested() const
{
    return getBool("list_properties");
}

/**
 * \returns true if the --list-cluster-types main option was provided.
 */
bool
S9sOptions::isListClusterTypesRequested() const
{
    return getBool("list_cluster_types");
}


/**
 * \returns true if the --list-containers main option was provided.
 */
bool
S9sOptions::isListContainersRequested() const
{
    return getBool("list_containers");
}

/**
 * \returns true if the "whoami" function is requested by providing the 
 * --whoami command line option.
 */
bool
S9sOptions::isWhoAmIRequested() const
{
    return getBool("whoami");
}

/**
 * \returns true if the "list-keys" function is requested by providing the 
 * --list-keys command line option.
 */
bool
S9sOptions::isListKeysRequested() const
{
    return getBool("list_keys");
}

/**
 * \returns true if the "add-key" function is requested by providing the 
 * --add-key command line option.
 */
bool
S9sOptions::isAddKeyRequested() const
{
    return getBool("add_key");
}

/**
 * \returns true if the "set" function is requested using the --set command line
 *   option.
 */
bool
S9sOptions::isSetRequested() const
{
    return getBool("set");
}

/**
 * \returns True if the --set-read-only command line option was provided.
 */
bool
S9sOptions::isSetReadOnlyRequested() const
{
    return getBool("set_read_only");
}

/**
 * \returns True if the --set-read-write option was provided.
 */
bool
S9sOptions::isSetReadWriteRequested() const
{
    return getBool("set_read_write");
}

/**
 * \returns true if the "change password" function is requested using the 
 *   --change-password command line option.
 */
bool
S9sOptions::isChangePasswordRequested() const
{
    return getBool("change_password");
}


/**
 * \returns true if the --log command line option was provided when the program
 *   was started.
 */
bool
S9sOptions::isLogRequested() const
{
    return getBool("log");
}

/**
 * \returns true if the --follow command line option was provided when the program
 *   was started.
 */
bool
S9sOptions::isFollowRequested() const
{
    return getBool("follow");
}

/**
 * \returns true if the --create command line option was provided when the
 *   program was started.
 */
bool
S9sOptions::isCreateRequested() const
{
    return getBool("create");
}

/**
 * \returns true if the --update command line option was provided when the
 *   program was started.
 */
bool
S9sOptions::isUpdateRequested() const
{
    return getBool("update");
}

/**
 * \returns true if the --sync command line option was provided when the
 *   program was started.
 */
bool
S9sOptions::isSyncRequested() const
{
    return getBool("sync");
}


/**
 * \returns true if the --create-with-job command line option was provided when
 *   the program was started.
 */
bool
S9sOptions::isCreateWithJobRequested() const
{
    return getBool("create_with_job");
}

/**
 * \returns true if the --stage command line option was provided when the
 *   program was started.
 */
bool
S9sOptions::isStageRequested() const
{
    return getBool("stage");
}

/**
 * \returns the value of the --synchronous=BOOL command line option
 */
bool
S9sOptions::isSynchronous() const
{
    if (hasSynchronous() && getString("synchronous").empty())
        return true;

    return getBool("synchronous");
}

/**
 * \returns if CLI has the --synchronous command line option
 */
bool
S9sOptions::hasSynchronous() const
{
    return m_options.contains("synchronous");
}

/**
 * \returns if CLI has the --fail-stop-slave command line option
 */
bool
S9sOptions::hasFailStopSlave() const
{
    return m_options.contains("fail_stop_slave");
}


/**
 * \returns the value of the --semi-sync=BOOL command line option
 */
bool
S9sOptions::isSemiSync() const
{
    if (hasSemiSync() && getString("semi-sync").empty())
        return true;

    return getBool("semi-sync");
}

/**
 * \returns if CLI has the --semi-sync command line option
 */
bool
S9sOptions::hasSemiSync() const
{
    return m_options.contains("semi-sync");
}

/**
 * \returns if --toggle-sync option was requested
 */
bool
S9sOptions::isToggleSyncRequested() const
{
    return getBool("toggle-sync");
}

/**
 * \returns true if the --register command line option was provided when the
 *   program was started.
 */
bool
S9sOptions::isRegisterRequested() const
{
    return getBool("register");
}

/**
 * \returns True if the --refresh command line option was provided.
 */
bool
S9sOptions::isRefreshRequested() const
{
    return getBool("refresh");
}

/**
 * \returns True if the --all command line option was provided.
 */
bool
S9sOptions::isAllRequested() const
{
    return getBool("all");
}

/**
 * \returns True if the --all-pool command line option was provided.
 */
bool
S9sOptions::isAllPoolRequested() const
{
    return getBool("all_pool");
}

/**
 * \returns True if the --exclude-hosts-info command line option was provided.
 */
bool
S9sOptions::excludeHostsInfo() const
{
    return getBool("exclude_hosts_info");
}

/**
 * Sets the exclude hosts info option programmatically.
 */
void
S9sOptions::setExcludeHostsInfo(bool value)
{
    m_options["exclude_hosts_info"] = value;
}

/**
 * \returns True if the --exclude-sheet-info command line option was provided.
 */
bool
S9sOptions::excludeSheetInfo() const
{
    return getBool("exclude_sheet_info");
}

/**
 * Sets the exclude sheet info option programmatically.
 */
void
S9sOptions::setExcludeSheetInfo(bool value)
{
    m_options["exclude_sheet_info"] = value;
}

/**
 * \returns True if the --include-container-info command line option was provided.
 */
bool
S9sOptions::includeContainerInfo() const
{
    return getBool("include_container_info");
}

/**
 * Sets the include container info option programmatically.
 */
void
S9sOptions::setIncludeContainerInfo(bool value)
{
    m_options["include_container_info"] = value;
}

/**
 * \returns True if the --include-databases-info command line option was provided.
 */
bool
S9sOptions::includeDatabasesInfo() const
{
    return getBool("include_databases_info");
}

/**
 * Sets the include databases info option programmatically.
 */
void
S9sOptions::setIncludeDatabasesInfo(bool value)
{
    m_options["include_databases_info"] = value;
}

bool
S9sOptions::includeShardsInfo() const
{
    return getBool("include_shards_info");
}

void
S9sOptions::setIncludeShardsInfo(bool value)
{
    m_options["include_shards_info"] = value;
}

/**
 * \returns True if the --recursive command line option was provided.
 */
bool
S9sOptions::isRecursiveRequested() const
{
    return getBool("recursive");
}

bool
S9sOptions::isDirectoryRequested() const
{
    return getBool("directory");
}

/**
 * \returns true if the --unregister command line option was provided when the
 *   program was started.
 */
bool
S9sOptions::isUnregisterRequested() const
{
    return getBool("unregister");
}

/**
 * \returns true if the --inspect command line option was provided when the
 *   program was started.
 */
bool
S9sOptions::isInspectRequested() const
{
    return getBool("inspect");
}


/**
 * \returns true if the --move command line option was provided when the
 *   program was started.
 */
bool
S9sOptions::isMoveRequested() const
{
    return getBool("move");
}

/**
 * \returns true if the --execute command line option was provided when the
 *   program was started.
 */
bool
S9sOptions::isExecuteRequested() const
{
    return getBool("execute");
}

/**
 * \returns true if the --run command line option was provided when the
 *   program was started.
 */
bool
S9sOptions::isRunRequested() const
{
    return getBool("run");
}

/**
 * \returns true if the --kill command line option was provided when the
 *   program was started.
 */
bool
S9sOptions::isKillRequested() const
{
    return getBool("kill");
}

/**
 * \returns true if the --system command line option was provided when the
 *   program was started.
 */
bool
S9sOptions::isSystemRequested() const
{
    return getBool("system");
}

/**
 * \returns true if the --tree command line option was provided when the
 *   program was started.
 */
bool
S9sOptions::isTreeRequested() const
{
    return getBool("tree");
}

/**
 * \returns True if the --delete command line option was provided when the
 *   program was started.
 */
bool
S9sOptions::isDeleteRequested() const
{
    return getBool("delete");
}

/**
 * \returns True if the --lock command line option was provided when the
 *   program was started (e.g. "s9s account --lock").
 */
bool
S9sOptions::isLockRequested() const
{
    return getBool("lock");
}

/**
 * \returns True if the --unlock command line option was provided when the
 *   program was started (e.g. "s9s account --unlock").
 */
bool
S9sOptions::isUnlockRequested() const
{
    return getBool("unlock");
}

/**
 * \returns True if the --clone command line option was provided when the
 *   program was started.
 */
bool
S9sOptions::isCloneRequested() const
{
    return getBool("clone");
}

/**
 * \returns True if the --fail command line option was provided.
 */
bool
S9sOptions::isFailRequested() const
{
    return getBool("fail");
}

/**
 * \returns True if the --success command line option was provided.
 */
bool
S9sOptions::isSuccessRequested() const
{
    return getBool("success");
}

/**
 * \returns True if the --stuck command line option was provided.
 */
bool
S9sOptions::isStuckRequested() const
{
    return getBool("stuck");
}

/**
 * \returns True if the --enable command line option was provided.
 */
bool
S9sOptions::isEnableRequested() const
{
    return getBool("enable");
}

/**
 * \returns True if the --set-group command line option is provided at startup.
 */
bool
S9sOptions::isSetGroupRequested() const
{
    return getBool("set_group");
}

/**
 * \returns True if the --add-to-group command line option is provided at 
 *   startup.
 */
bool
S9sOptions::isAddToGroupRequested() const
{
    return getBool("add_to_group");
}

/**
 * \returns True if the --remove-from-group command line option is provided at 
 *   startup.
 */
bool
S9sOptions::isRemoveFromGroupRequested() const
{
    return getBool("remove_from_group");
}

/**
 * \returns True if the --password-reset command line option is provided at 
 *   startup.
 */
bool
S9sOptions::isPasswordResetRequested() const
{
    return getBool("password_reset");
}

/**
 * \returns True if the --preferences & --preferences-to-set="..."
 *          command line options are provided
 */
bool
S9sOptions::setUserPreferencesRequested() const
{
    return (getBool("preferences") && !userPreferencesToSet().empty());
}

/**
 * \returns True if the --get-preferences command line option
 *               is provided at startup.
 */
bool
S9sOptions::getUserPreferencesRequested() const
{
    return getBool("get_preferences");
}

/**
 * \returns True if the --preferences & --preferences-to-delete="..."
 *          command line options are provided.
 */
bool
S9sOptions::deleteUserPreferencesRequested() const
{
    return (getBool("preferences") && !userPreferencesToDelete().empty());
}

/**
 * \returns True if the --disable command line option was provided.
 */
bool
S9sOptions::isDisableRequested() const
{
    return getBool("disable");
}

/**
 * \returns True if the --ping main option was used.
 */
bool
S9sOptions::isPingRequested() const
{
    return getBool("ping");
}

/**
 * \returns True if the --promote-slave main option was used.
 */
bool
S9sOptions::isPromoteSlaveRequested() const
{
    return getBool("promote_slave");
}

/**
 * \returns True if the --demote-node main option was used.
 */
bool
S9sOptions::isDemoteNodeRequested() const
{
    return getBool("demote_node");
}

/**
 * \returns true if the --restore command line option was provided when the
 *   program was started.
 */
bool
S9sOptions::isRestoreRequested() const
{
    return getBool("restore");
}

/**
 * \returns true if the --save-cluster-info command line option was provided
 *    when the program was started.
 */
bool
S9sOptions::isSaveClusterRequested() const
{
    return getBool("save_cluster");
}

/**
 * \returns true if the --restore-cluster-info command line option was provided
 *   when the program was started.
 */
bool
S9sOptions::isRestoreClusterRequested() const
{
    return getBool("restore_cluster");
}

/**
 * \returns true if the --save-controller command line option was provided
 *    when the program was started.
 */
bool
S9sOptions::isSaveControllerRequested() const
{
    return getBool("save_controller");
}

/**
 * \returns true if the --restore-controller command line option was provided
 *   when the program was started.
 */
bool
S9sOptions::isRestoreControllerRequested() const
{
    return getBool("restore_controller");
}

/**
 * \returns true if the --verify command line option was provided when the
 *   program was started.
 */
bool
S9sOptions::isVerifyRequested() const
{
    return getBool("verify");
}

/**
 * \returns true if the --delete-old command line option was provided when the
 *   program was started.
 */
bool
S9sOptions::isDeleteOldRequested() const
{
    return getBool("delete_old");
}

/**
 * \returns true if the --delete-all command line option was provided when the
 *   program was started.
 */
bool
S9sOptions::isDeleteAllRequested() const
{
    return getBool("delete_all_backups");
}


/**
 * \returns true if the --rolling-restart command line option was provided when
 *   the program was started.
 */
bool
S9sOptions::isRollingRestartRequested() const
{
    return getBool("rolling_restart");
}

/**
 * \returns true if the --disable-recovery command line option was provided when
 *   the program was started.
 */
bool
S9sOptions::isDisableRecoveryRequested() const
{
    return getBool("disable_recovery");
}

/**
 * \returns true if the --enable-recovery command line option was provided when
 *   the program was started.
 */
bool
S9sOptions::isEnableRecoveryRequested() const
{
    return getBool("enable_recovery");
}


/**
 * \returns true if the --collect-logs command line option was provided when
 *   the program was started.
 */
bool
S9sOptions::isCollectLogsRequested() const
{
    return getBool("collect_logs");
}

/**
 * \returns true if the --import-config command line option was provided when
 *   the program was started.
 */
bool
S9sOptions::isImportConfigRequested() const
{
    return getBool("import_config");
}

/**
 * \returns True if the --enable-ssl command line option was provided.
 */
bool
S9sOptions::isEnableSslRequested() const
{
    return getBool("enable_ssl");
}

/**
 * \returns True if the --enable-binary-logging command line option was
 * provided.
 */
bool
S9sOptions::isEnableBinaryLogging() const
{
    return getBool("enable_binary_logging");
}

/**
 * \returns True if the --configure-wal command line option was provided.
 */
bool
S9sOptions::isConfigureWal() const
{
    return getBool("configure_wal");
}

S9sString
S9sOptions::archiveMode() const
{
    if (m_options.contains("archive_mode"))
        return m_options.at("archive_mode").toString();

    return "";
}

S9sString
S9sOptions::summarizeWal() const
{
    if (m_options.contains("summarize_wal"))
        return m_options.at("summarize_wal").toString();

    return "";
}

bool
S9sOptions::isDisableSslRequested() const
{
    return getBool("disable_ssl");
}

/**
 * \returns true if the --setup-audit-logging command line option provided.
 */
bool
S9sOptions::isSetupAuditLoggingRequested() const
{
    return getBool("setup_audit_logging");
}

/**
 * \returns the value of the --audit-log-events-data command line option.
 */
S9sString
S9sOptions::auditLogEventData() const
{
    return getString("audit_log_events_data");
}

/**
 * \returns true if the --create-report command line option was provided when
 *   the program was started.
 */
bool
S9sOptions::isCreateReportRequested() const
{
    return getBool("create_report");
}

/**
 * \returns true if the --deploy-agents command line option was provided
 * when the program was started.
 */
bool
S9sOptions::isDeployAgentsRequested() const
{
    return getBool("deploy_agents");
}


/**
 * \returns true if the --setup-logrotate command line option was provided
 * when the program was started.
 */
bool
S9sOptions::isSetupLogRotateRequested() const
{
    return getBool("setup_logrotate");
}

/**
 * \returns true if the --deploy-cmonagents command line option was provided
 * when the program was started.
 */
bool
S9sOptions::isDeployCmonAgentsRequested() const
{
    return getBool("deploy_cmonagents");
}

/**
 * \returns true if the --uninstall-cmonagents command line option was provided
 * when the program was started.
 */
bool
S9sOptions::isUninstallCmonAgentsRequested() const
{
    return getBool("uninstall_cmonagents");
}



/**
 * \returns true if the add node operation was requested using the "--add-node"
 *   command line option.
 */
bool
S9sOptions::isAddNodeRequested() const
{
    return getBool("add_node");
}

bool
S9sOptions::isAddShardRequested() const
{
    return getBool("add_shard");
}

bool
S9sOptions::isRemoveShardRequested() const
{
    return getBool("remove_shard");
}

bool
S9sOptions::isDropRowsRequested() const
{
    return getBool("drop_rows");
}

bool
S9sOptions::isEditShardRequested() const
{
    return getBool("edit_shard");
}

bool
S9sOptions::hasShardWeight() const
{
    return m_options.contains("shard_weight");
}

int
S9sOptions::shardWeight() const
{
    return getInt("shard_weight");
}

/**
 * \returns true if the reinstall operation was requested using the "--reinstall-node"
 *   command line option.
 */
bool
S9sOptions::isReinstallNodeRequested() const
{
    return getBool("reinstall_node");
}

/**
 * \returns true if the reconfiguration operation was requested using the "--reconfigure-node"
 *   command line option.
 */
bool
S9sOptions::isReconfigureNodeRequested() const
{
    return getBool("reconfigure_node");
}

/**
 * \returns true if the remove node oparation was requested using the
 *   "--remove-node" command line option.
 */
bool
S9sOptions::isRemoveNodeRequested() const
{
    return getBool("remove_node");
}

/**
 * \returns true if the --drop command line option was provided when the program
 *   was started.
 */
bool
S9sOptions::isDropRequested() const
{
    return getBool("drop");
}

bool
S9sOptions::isCreateSnapshotRequested() const
{
    return getBool("create_snapshot");
}

/**
 * \returns true if the --stop command line option was provided when the program
 *   was started.
 */
bool
S9sOptions::isStopRequested() const
{
    return getBool("stop");
}


/**
 * \returns true if the --stop command line option was provided when the program
 *   was started.
 */
bool
S9sOptions::isResetRequested() const
{
    return getBool("reset");
}

bool
S9sOptions::isUsr1Requested() const
{
    return getBool("usr1");
}

/**
 * \returns true if the --start command line option was provided when the
 * program was started.
 */
bool
S9sOptions::isStartRequested() const
{
    return getBool("start");
}

/**
 * \returns True if the --failover command line option is provided.
 */
bool
S9sOptions::isFailoverRequested() const
{
    return getBool("failover");
}

/**
 * \returns true if the --restart command line option was provided when the
 * program was started.
 */
bool
S9sOptions::isRestartRequested() const
{
    return getBool("restart");
}

/**
 * \returns true if the --reboot command line option was provided when the
 * program was started.
 */
bool
S9sOptions::isRebootRequested() const
{
    return getBool("reboot");
}

/**
 * \returns true if the --create-account command line option was provided when
 *   the program was started.
 */
bool
S9sOptions::isCreateAccountRequested() const
{
    return getBool("create_account");
}

/**
 * \returns true if the --grant command line option was provided when
 *   the program was started.
 */
bool
S9sOptions::isGrantRequested() const
{
    return getBool("grant");
}

/**
 * \returns true if the --revoke command line option was provided when
 *   the program was started.
 */
bool
S9sOptions::isRevokeRequested() const
{
    return getBool("revoke");
}

/**
 * \returns true if the --check-hosts command line option was provided when
 *   the program was started.
 */
bool
S9sOptions::isCheckHostsRequested() const
{
    return getBool("check_hosts");
}


/**
 * \returns true if the --delete-account command line option was provided when
 *   the program was started.
 */
bool
S9sOptions::isDeleteAccountRequested() const
{
    return getBool("delete_account");
}

/**
 * \returns true if the --create-database command line option was provided when
 *   the program was started.
 */
bool
S9sOptions::isCreateDatabaseRequested() const
{
    return getBool("create_database");
}

/**
 * \returns true if the --delete-database command line option was provided when
 *   the program was started.
 */
bool
S9sOptions::isDeleteDatabaseRequested() const
{
    return getBool("delete_database");
}

/**
 * \returns true if the --available_upgrades command line option was provided when
 *   the program was started.
 */
bool
S9sOptions::isAvailableUpgradesRequested() const
{
    return getBool("available_upgrades");
}

/**
 * \returns true if the --upgrade-cluster command line option was provided when
 *   the program was started.
 */
bool
S9sOptions::isUpgradeClusterRequested() const
{
    return getBool("upgrade_cluster");
}

/**
 * \returns true if the --check-pkg-upgrades command line option was provided when
 *   the program was started.
 */
bool
S9sOptions::isCheckPkgUpgradesRequested() const
{
    return getBool("check_pkg_upgrades");
}

/**
 * \returns true if the --renew-cert command line option was provided
 * when the program was started.
 */
bool
S9sOptions::isRenewCertRequested() const
{
    return getBool("renew_cert");
}

/**
 * \returns true if the --list-databases command line option was provided when
 *   the program was started.
 */
bool
S9sOptions::isListDatabasesRequested() const
{
    return getBool("list_databases");
}

bool
S9sOptions::isListFilesRequested() const
{
    return getBool("list_files");
}

bool
S9sOptions::isListBinlogBackupsRequested() const
{
    return getBool("list_binlog_backups");
}

/**
 * \returns true if the --long command line option was provided.
 */
bool
S9sOptions::isLongRequested() const
{
    return getBool("long");
}

/**
 * \returns true if the --print-json command line option was provided when the
 *   program was started.
 */
bool
S9sOptions::isJsonRequested() const
{
    return getBool("print_json");
}

/**
 * \returns true if the --print-request command line option was provided when the
 *   program was started.
 */
bool
S9sOptions::isJsonRequestRequested() const
{
    return getBool("print_request");
}

/**
 * \returns true if the --top command line option was provided when starting the
 *   program.
 */
bool
S9sOptions::isTopRequested() const
{
    return getBool("top");
}

/**
 * \returns true if the --wait command line option was used.
 */
bool
S9sOptions::isWaitRequested() const
{
    return getBool("wait");
}

/**
 * \returns true if the --batch command line option was used.
 */
bool
S9sOptions::isBatchRequested() const
{
    return getBool("batch");
}

/**
 * \returns true if the --no-header or --batch command line options are
 *   provided.
 */
bool
S9sOptions::isNoHeaderRequested() const
{
    if (isBatchRequested())
        return true;
    
    return getBool("no_header");
}

/**
 * \returns true if the passed string matches the extra command line arguments
 *   (the command line arguments found after the last command line options).
 *   Also returns true if the program did not receive extra arguments. 
 */
bool
S9sOptions::isStringMatchExtraArguments(
        const S9sString &theString) const
{
    if (m_extraArguments.empty())
        return true;

    for (uint idx = 0u; idx < m_extraArguments.size(); ++idx)
    {
        const S9sString &pattern = m_extraArguments[idx].toString();

        if (fnmatch(STR(pattern), STR(theString), FNM_EXTMATCH) == 0)
            return true;
    }

    return false;
}

bool
S9sOptions::isStringMatchToServerOption(
        const S9sString &theString) const
{
    S9sString pattern = getString("server");

    if (pattern.empty())
        return true;

    if (fnmatch(STR(pattern), STR(theString), FNM_EXTMATCH) == 0)
        return true;

    return false;
}

bool
S9sOptions::isStringMatchToClientOption(
        const S9sString &theString) const
{
    S9sString pattern = getString("client");

    if (pattern.empty())
        return true;

    if (fnmatch(STR(pattern), STR(theString), FNM_EXTMATCH) == 0)
        return true;

    return false;
}

void
S9sOptions::addExtraArgument(
        const S9sString &argument)
{
    m_extraArguments << argument;
}

/**
 * \returns The number of extra arguments, arguments that are not commands (e.g.
 *   'cluster' or 'user'), not command line options and not command line option
 *   arguments.
 */
uint
S9sOptions::nExtraArguments() const
{
    return m_extraArguments.size();
}

S9sVariantList
S9sOptions::extraArguments() const
{
    return m_extraArguments;
}

/**
 * \returns One extra argument by its index.
 *
 * Extra arguments that are not commands (e.g.  'cluster' or 'user'), not
 * command line options and not command line option arguments.
 */
S9sString
S9sOptions::extraArgument(
        uint idx)
{
    if (idx < m_extraArguments.size())
        return m_extraArguments[idx].toString();

    return S9sString();
}

/**
 * \returns true if the program should use syntax highlighting in its output.
 */
bool
S9sOptions::useSyntaxHighlight() const
{
    S9sString configValue;

    if (isBatchRequested())
        return false;

    if (m_options.contains("color"))
    {
        configValue = m_options.at("color").toString();
    } else {
        configValue = m_userConfig.variableValue("color");

        if (configValue.empty())
            configValue = m_systemConfig.variableValue("color");
    }

    if (configValue.empty())
        configValue = "auto";

    if (configValue.toLower() == "auto")
    {
        if (isBatchRequested())
            return false;

        return isatty(fileno(stdout)) ? true : false;
    } else if (configValue.toLower() == "always")
    {
        return true;
    }

    return false;
}

bool
S9sOptions::noWrap() const
{
    return getBool("no_wrap");
}

bool
S9sOptions::truncate()
{
    S9sString configValue;

    if (m_options.contains("truncate"))
    {
        configValue = m_options.at("truncate").toString();
    } else {
        configValue = m_userConfig.variableValue("truncate");

        if (configValue.empty())
            configValue = m_systemConfig.variableValue("truncate");
    }

    if (configValue.empty())
        configValue = "auto";

    if (configValue.toLower() == "auto")
    {
        if (isBatchRequested())
            return false;

        return isatty(fileno(stdout)) ? true : false;
    } else if (configValue.toLower() == "always")
    {
        return true;
    }

    return false;
}

/**
 * \returns true if the --human-readable or -h option was provided and so the
 *   values should be printed with prefixes (like "1.1GB").
 */
bool
S9sOptions::humanReadable() const
{
    return getBool("human_readable");
}

void
S9sOptions::setHumanReadable(
        const bool value)
{
    m_options["human_readable"] = value;
}

S9sString 
S9sOptions::timeStyle() const
{
    return getString("time_style");
}

/**
 * \returns True if the standard output is connected to a terminal.
 */
bool
S9sOptions::isTerminal() 
{
    return isatty(fileno(stdout));
}

/**
 * \returns How many characters the terminal can show in one line.
 */
int 
S9sOptions::terminalWidth() 
{
    S9sString      theString;
    struct winsize win;
    int            retcode;

    retcode = ioctl(STDOUT_FILENO, TIOCGWINSZ, &win);

    if (retcode == 0)
        return win.ws_col;

    theString = getenv("COLUMNS");
    if (!theString.empty())
        return theString.toInt();

    return 80;
}

/**
 * \returns How many lines the terminal can show in one screen.
 */
int 
S9sOptions::terminalHeight() 
{
    struct winsize win;
    int            retcode;

    retcode = ioctl(STDOUT_FILENO, TIOCGWINSZ, &win);
    if (retcode == 0)
        return win.ws_row;

    return 25;
}


/**
 * \returns the binary program name of the running application.
 */
S9sString
S9sOptions::binaryName() const
{
    return m_myName;
}

/**
 * \returns the current exit status of the running application.
 *
 * The application should return this integer when exiting.
 */
int 
S9sOptions::exitStatus() const 
{ 
    return m_exitStatus; 
}

/**
 * \param exitStatus the exit status of the program that will be stored in the
 *   object and shall be returned when the application exits.
 */
void
S9sOptions::setExitStatus(
        const S9sOptions::ExitCodes exitStatus)
{
    m_exitStatus = exitStatus;
}

/**
 * \returns true if the application is in verbose mode (for e.g. the --verbose
 *   command line option is provided when the program was started)
 */
bool
S9sOptions::isVerbose() const
{
    if (isElasticOperation())
        return false;

    char *variable;
    
    variable = getenv("S9S_VERBOSE");
    if (variable != NULL)
    {
        S9sString theString = variable;
        if (theString.toInt() > 0)
            return true;
    }

    return getBool("verbose");
}

void
S9sOptions::setVerbose(
        bool value)
{
    m_options["verbose"] = value;
}

/**
 * \returns True if the --debug option was provided.
 */
bool
S9sOptions::isDebug() const
{
    return getBool("debug");
}

bool
S9sOptions::isWarning() const
{
    return getBool("warning");
}

/**
 * \returns true if client must use TLS for controller RPC connections
 */
bool
S9sOptions::useTls()
{
    return controllerProtocol() == "https"
            || controllerSetting("rpc_tls").toBoolean();
}
/**
 * \returns a human readable error description stored inside the object.
 */
S9sString 
S9sOptions::errorString() const
{
    return m_errorMessage;
}

/**
 * \param formatString Standard printf() style format string.
 */
void
S9sOptions::printVerbose(
        const char *formatString,
        ...)
{
    S9sOptions *options = S9sOptions::instance();

    if (!options->isVerbose())
        return;

    S9sString  theString;
    va_list     arguments;
    
    va_start(arguments, formatString);
    theString.vsprintf (formatString, arguments);
    va_end(arguments);

    printf("%s\n", STR(theString));
}

/**
 * \param formatString Standard printf() style format string.
 */
void
S9sOptions::printError(
        const char *formatString,
        ...)
{
    S9sString  theString;
    va_list     arguments;
    
    va_start(arguments, formatString);
    theString.vsprintf(formatString, arguments);
    va_end(arguments);

    fprintf(stderr, "%s\n", STR(theString));
    fflush(stderr);
}

/**
 * \returns The command line for debugging.
 *
 */
const S9sString &
S9sOptions::commandLine() const
{
    return m_allOptions;
}


/**
 * \returns true if everything was ok, false if there was some errors with the
 *   command line options.
 *
 * This is where we actually read and interpret the command line options.
 */
bool
S9sOptions::readOptions(
        int   *argc,
        char  *argv[])
{
    bool retval = true;

    if (*argc > 1 && S9sString(argv[1]) == "elastic")
        return readElasticOptions(*argc, argv);

    // Diagnostic logs must never include raw credentials or reset tokens.
    m_allOptions = S9sFile::basename(argv[0]);

    if (*argc < 2)
    {
        m_errorMessage = "Missing command line options.";
        m_exitStatus   = BadOptions;
        return false;
    }

    m_myName = S9sFile::basename(argv[0]);
    if (*argc < 2)
    {
        m_errorMessage = "Missing command line options.";
        m_exitStatus   = BadOptions;
        return false;
    }

    /*
     * A heuristics to find the mode name. Should be the first, but anyway, we
     * try fo find it anyway.
     */
    for (int n = 1; n < *argc; ++n)
    {
        if (argv[n] == NULL)
            break;

        const S9sString arg = argv[n];
        if (arg == "--password" || arg == "--new-password" || arg == "--token"
            || arg == "--old-password" || arg == "--controller"
            || arg == "--cmon-user" || arg == "--config-file"
            || arg == "--private-key-file" || arg == "--log-file"
            || arg == "--cluster-id" || arg == "--elastic-upgrade-mode"
            || arg == "--elastic-target-version")
        {
            ++n;
            continue;
        }
        if (argv[n][0] == '-')
            continue;
        
        if (argv[n][0] == '/')
            continue;

        retval = setMode(argv[n]);
        if (!retval)
            return retval;

        m_allOptions += S9sString(" ") + argv[n];
        break;
    }
    switch (m_operationMode)
    {
        case NoMode:
            retval = readOptionsNoMode(*argc, argv);
            break;

        case Cluster:
            retval = readOptionsCluster(*argc, argv);
            
            if (retval)
                retval = checkOptionsCluster();

            break;
        
        case Container:
            retval = readOptionsContainer(*argc, argv);
            
            if (retval)
                retval = checkOptionsContainer();

            break;
        
        case Job:
            retval = readOptionsJob(*argc, argv);
            
            if (retval)
                retval = checkOptionsJob();

            break;

        case Node:
            retval = readOptionsNode(*argc, argv);
            
            if (retval)
                retval = checkOptionsNode();

            break;

        case Backup:
            retval = readOptionsBackup(*argc, argv);
            
            if (retval)
                retval = checkOptionsBackup();

            break;
 
        case Process:
            retval = readOptionsProcess(*argc, argv);
            
            if (retval)
                retval = checkOptionsProcess();

            break;

        case User:
            retval = readOptionsUser(*argc, argv);
            
            if (retval)
                retval = checkOptionsUser();

            break;
        
        case Group:
            retval = readOptionsGroup(*argc, argv);
            
            if (retval)
                retval = checkOptionsGroup();

            break;
        
        case Account:
            retval = readOptionsAccount(*argc, argv);
            
            if (retval)
                retval = checkOptionsAccount();

            break;
        
        case Maintenance:
            retval = readOptionsMaintenance(*argc, argv);
            
            if (retval)
                retval = checkOptionsMaintenance();

            break;
        
        case MetaType:
            retval = readOptionsMetaType(*argc, argv);

            if (retval)
                retval = checkOptionsMetaType();

            break;
        
        case Script:
            retval = readOptionsScript(*argc, argv);
            
            if (retval)
                retval = checkOptionsScript();

            break;
        
        case Sheet:
            retval = readOptionsSheet(*argc, argv);
            
            if (retval)
                retval = checkOptionsSheet();

            break;
        
        case Server:
            retval = readOptionsServer(*argc, argv);
            
            if (retval)
                retval = checkOptionsServer();

            break;
        
        case Controller:
            retval = readOptionsController(*argc, argv);
            
            if (retval)
                retval = checkOptionsController();

            break;
        
        case Tree:
            retval = readOptionsTree(*argc, argv);
            
            if (retval)
                retval = checkOptionsTree();

            break;

        case Log:
            retval = readOptionsLog(*argc, argv);
            
            if (retval)
                retval = checkOptionsLog();

            break;

        case Event:
            retval = readOptionsEvent(*argc, argv);
            
            if (retval)
                retval = checkOptionsEvent();

            break;

        case Alarm:
            retval = readOptionsAlarm(*argc, argv);
            
            if (retval)
                retval = checkOptionsAlarm();

            break;
        
        case Report:
            retval = readOptionsReport(*argc, argv);
            
            if (retval)
                retval = checkOptionsReport();

            break;
        
        case Replication:
            retval = readOptionsReplication(*argc, argv);
            
            if (retval)
                retval = checkOptionsReplication();

            break;

        case DbSchema:
            retval = readOptionsDbSchema(*argc, argv);

            if (retval)
                retval = checkOptionsDbSchema();

            break;
        case DbVersions:
            retval = readOptionsDbVersions(*argc, argv);

            if (retval)
                retval = checkOptionsDbVersions();

            break;
        case CloudCredentials:
            retval = readOptionsCloudCredentials(*argc, argv);

            if (retval)
                retval = checkOptionsCloudCredentials();

            break;
        case Watchlists:
            retval = readOptionsWatchlists(*argc, argv);

            if (retval)
                retval = checkOptionsWatchlists();

            break;

        case Controllers:
            retval = readOptionsControllers(*argc, argv);

            if (retval)
                retval = checkOptionsControllers();

            break;
    }

    return retval;
}

/**
 * \returns true if the operation requested by the command line options is
 *   performed and so the application can exit gracefuly.
 *
 * This method is for executing simple info requests like "--version" or
 * "--help". If the user request an operation like these the S9sOptions can
 * execute them and then the application can exit without further ado.
 */
bool
S9sOptions::executeInfoRequest()
{
    S9S_DEBUG("");

    if (m_options["print-version"].toBoolean())
    {
        printf("      ___            _              _     \n"
               " ___ / _ \\ ___      | |_ ___   ___ | |___ \n"
               "/ __| (_) / __|_____| __/ _ \\ / _ \\| / __|\n"
               "\\__ \\\\__, \\__ \\_____| || (_) | (_) | \\__ \\\n"
               "|___/  /_/|___/      \\__\\___/ \\___/|_|___/\n");
        printf("\n");

        printf("%s version %s (Sweden)\n",
            PACKAGE_NAME, BUILD_VERSION);

        /*
         * Older installer scripts (install-s9s-tools.sh) are grepping
         * for uppercase 'BUILD', so lets keep it like that for a while
         */
        printf("BUILD (%s-%s) %s\n",
            BUILD_VERSION, GIT_VERSION, BUILD_DATE);

        printf("Copyright (C) 2016-%s Severalnines AB\n", BUILD_YEAR);
        printf("\n");
        //printf("Written by ...\n");
        return true;
    } else if (m_options.contains("help") && m_options["help"].toBoolean())
    {
        printHelp();
        return true;
    }

    return false;
}

bool 
S9sOptions::setMode(
        const S9sString &modeName)
{
    bool retval = true;
   
    if (m_modes.contains(modeName))
    {
        m_operationMode = m_modes.at(modeName);
    } else if (modeName.startsWith("-"))
    {
        // Ignored.
        // FIXME: maybe not the best way to do this.
    } else if (!modeName.empty())
    {
        // There is a mode, but it is not supported or invalid.
        m_errorMessage = "Invalid command mode.";
        m_exitStatus = BadOptions;
        retval = false;
    } else {
        m_errorMessage = "The first command line option must be the mode.";
        m_exitStatus = BadOptions;
        retval = false;
    }

    return retval;
}

void 
S9sOptions::printHelp()
{
    switch (m_operationMode)
    {
        case NoMode:
            printHelpGeneric();
            break;

        case Cluster:
            printHelpCluster();
            break;
        
        case Container:
            printHelpContainer();
            break;

        case Node:
            printHelpNode();
            break;

        case Job:
            printHelpJob();
            break;

        case Process:
            printHelpProcess();
            break;

        case Backup:
            printHelpBackup();
            break;

        case Maintenance:
            printHelpMaintenance();
            break;
        
        case MetaType:
            printHelpMetaType();
            break;

        case User:
            printHelpUser();
            break;
        
        case Group:
            printHelpGroup();
            break;
        
        case Account:
            printHelpAccount();
            break;
        
        case Script:
            printHelpScript();
            break;
        
        case Sheet:
            printHelpSheet();
            break;
        
        case Server:
            printHelpServer();
            break;
        
        case Controller:
            printHelpController();
            break;
        
        case Tree:
            printHelpTree();
            break;

        case Log:
            printHelpLog();
            break;
        
        case Event:
            printHelpEvent();
            break;
        
        case Alarm:
            printHelpAlarm();
            break;
        
        case Report:
            printHelpReport();
            break;
        
        case Replication:
            printHelpReplication();
            break;

        case DbSchema:
            printHelpDbSchema();
            break;

        case DbVersions:
            printHelpDbVersions();
            break;

        case CloudCredentials:
            printHelpCloudCredentials();
            break;

        case Watchlists:
            printHelpWatchlists();
            break;

        case Controllers:
            printHelpControllers();
            break;
    }
}

void 
S9sOptions::printHelpGeneric()
{
    printf(
"Usage:\n"
"  %s COMMAND [OPTION...]\n"
"\n"
"Where COMMAND is:\n"
"    elastic - manage users, roles and OpenSearch administrator certificates.\n"
"    account - to manage accounts on clusters.\n"
"      alarm - to manage alarms.\n"
"     backup - to view, create and restore database backups.\n"
"    cluster - to list and manipulate clusters.\n"
" controller - to manage Cmon controllers.\n"
"        job - to view jobs.\n"
"maintenance - to view and manipulate maintenance periods.\n"
"   metatype - to print metatype information.\n"
"       node - to handle nodes.\n"
"    process - to view processes running on nodes.\n"
"pool-controllers - to manage controllers pool.\n"
"replication - to monitor and control data replication.\n"
"   dbschema - to view database schemas.\n"
"     report - to manage reports.\n"
"     script - to manage and execute scripts.\n"
"     server - to manage hardware resources.\n"
"      sheet - to manage spreadsheets.\n"
"       user - to manage users.\n"
"\n"
"Generic options:\n"
"  -c, --controller=URL       The URL where the controller is found.\n"
"  --config-file=PATH         Specify the configuration file for the program.\n"
"  --help                     Show help message and exit.\n" 
"  -p, --password=PASSWORD    The password for the Cmon user.\n"
"  --private-key-file=FILE    The name of the file for authentication.\n"
"  --rpc-tls                  Use TLS encryption to controller.\n"
"  -u, --cmon-user=USERNAME   The username on the Cmon system.\n"
"  -v, --verbose              Print more messages than normally.\n"
"  -V, --version              Print version information and exit.\n"
"\n"
"Formatting:\n"
"  --batch                    No colors, no human readable, pure data.\n"
"  --color=always|auto|never  Sets if colors should be used in the output.\n"
"  --date-format=FORMAT       The format of the dates printed.\n"
"  -l, --long                 Print the detailed list.\n"
"  --log-file=PATH            The path where the s9s client puts its logs.\n"
"  --no-header                Do not print headers.\n"
"  --only-ascii               Do not use UTF8 characters.\n"
"  --print-json               Print the sent/received JSon messages.\n"
"  --print-request            Print the sent JSon request message.\n"
"\n"
"Job related options:\n"
"  --job-tags=LIST            Set job tags when creating a new job.\n"
"  --log                      Wait and monitor job messages.\n"
"  --recurrence=CRONTABSTRING Timing information for recurring jobs.\n"
"  --refresh                  Do not use cached data, collect fresh information.\n"
"  --schedule=DATE&TIME       Run the job at the specified time.\n"
"  --timeout=SECONDS          Timeout value for the entire job.\n"
"  --wait                     Wait until the job ends.\n"
"\n", STR(m_myName));
}

void
S9sOptions::printHelpJob()
{
    printHelpGeneric();

    printf(
"Options for the \"job\" command:\n"
"  --clone                    Clone and re-run a job.\n"
"  --delete                   Delete the job referenced by the job ID.\n"
"  --fail                     Create a job that does nothing and fails.\n"
"  --kill                     Send a signal to the job.\n"
"  --list                     List the jobs.\n"
"  --log                      Print the job log messages.\n"
"  --success                  Create a job that does nothing and succeeds.\n"
"  --stuck                    List jobs running longer than their stuck-job threshold.\n"
"  --wait                     Wait for the job referenced by the job ID.\n"
"  --disable                  Disable or pause a recurring/scheduled job instance.\n"
"  --enable                   Enable/resume a recurring/scheduled job instance.\n"
"\n"
"  --cluster-id=ID            The ID of the cluster.\n"
"  --cluster-name=NAME        Name of the cluster.\n"
"\n"
"  --from=DATE&TIME           The start of the interval to be printed.\n"
"  --job-id=ID                The ID of the job.\n"
"  --limit=NUMBER             Controls how many jobs are printed max.\n"
"  --offset=NUMBER            Controls the index of the first item printed.\n"
"  --until=DATE&TIME          The end of the interval to be printed.\n"
"\n"
"  --show-aborted             Show aborted jobs while printing job list.\n"
"  --show-defined             Show defined jobs while printing job list.\n"
"  --show-failed              Show failed jobs while printing job list.\n"
"  --show-finished            Show finished jobs while printing job list.\n"
"  --show-running             Show running jobs while printing job list.\n"
"  --show-scheduled           Show scheduled jobs while printing job list.\n"
"  --with-tags=LIST           Show only the jobs that has the tags.\n"
"  --without-tags=LIST        Show only the jobs that does not have the tags.\n"
"\n"
    );
}

void
S9sOptions::printHelpProcess()
{
    printHelpGeneric();

    printf(
"Options for the \"process\" command:\n"
"  --list-digests             Print statement patters/statement digests.\n"
"  --list                     List the processes.\n"
"  --list-queries             List the database processes.\n"
"  --top                      Continuosly print top processes.\n"
"  --top-queries              Continuously print the database processes.\n"
"\n"
"  --client=PATTERN           Show only the processes from matching clients.\n"
"  --cluster-id=ID            The ID of the cluster to show.\n"
"  --limit=N                  Limit the number of processes shown.\n"
"  --server=PATTERN           Show only the processes from matching servers.\n"
"  --sort-by-memory           Sort by resident size instead of CPU usage.\n"
"  --sort-by-time             Sort by process runtime.\n"
"  --update-freq=SECS         The screen update frequency for top.\n"
"\n"
    );
}

/**
 * Prints the help text for the "backup" mode. Accessible like this:
 * s9s backup --help
 *
 */
void
S9sOptions::printHelpBackup()
{
    printHelpGeneric();

    // clang-format off
    printf(
"Options for the \"backup\" command:\n"
"  --create                       Create a new backup.\n"
"  --create-schedule              Crate a backup schedule.\n"
"  --delete                       Delete a previously created backup.\n"
"  --delete-old                   Delete old backups.\n"
"  --list-databases               List the backups in database format.\n"
"  --list-files                   List the backups in backup file format.\n"
"  --list-binlog-backups          List binlog backups.\n"
"  --list                         List the backups.\n"
"  --list-schedules               List the backup schedules.\n"
"  --delete-schedules             Delete the job-id of the backup schedule.\n"
"  --restore-cluster-info         Restores a saved cluster object.\n"
"  --restore-controller           Restores the controller from a file.\n"
"  --restore                      Restore an existing backup.\n"
"  --force                        Overwrite conflicting files left behind by a\n"
"                                  previous restore (with --restore-controller).\n"
"                                  With --restore it is copied into the job data;\n"
"                                  --elastic-restore-cluster-state and\n"
"                                  --elastic-restore-full-cluster need it, and an\n"
"                                  Elasticsearch rename needs it while the\n"
"                                  cluster has a closed index.\n"
"  --save-cluster-info            Saves the information about one cluster.\n"
"  --save-controller              Saves the entire controller into a file.\n"
"  --verify                       Verify an existing backup on a test server.\n"
"  --create-snapshot-repository   Create a snapshot repository on elastisearch cluster.\n"
"  --list-snapshot-repository     List the snapshot repositories on elastisearch cluster.\n"
"  --delete-snapshot-repository   Deletes a snapshot repository on elastisearch cluster.\n"
"  --list-pgbackrest-repositories List the pgBackRest repositories (repo1/repo2)\n"
"                                 configured on a PostgreSQL cluster.\n"
"\n"
"  --backup-id=ID             The ID of the backup.\n"
"  --backup-list=\"ID1, ID2\"   The list of IDs of the backups.\n"
"  --backup-source-address=ADDRESS    The address of host where external backup is stored.\n"
"  --backup-path=STRING       The path where external backup is stored.\n"
"  --cluster-id=ID            The ID of the cluster.\n"
"  --nodes=NODELIST           The list of nodes involved in the backup.\n"
"  --job-id=ID                The ID of the job of the backup schedule to delete.\n"
"\n"
"  --backup-datadir           Backup the SQL data directory before restoring.\n"
"  --backup-directory=DIR     The directory where the backup is placed.\n"
"  --temp-dir-path=DIR        The directory where the temporary backup is placed (default goes to /var/tmp/cmon-%%).\n"
"  --keep-temp-dir            If this option is specified, the temporary backup directory is retained and not deleted after the backup.\n"
"  --datadir=DIRECTORY        Data directory to be used on a new backup verification node.\n"
"  --backup-format=STRING     The format string used while printing backups.\n"
"  --backup-method=METHOD     Defines the backup program to be used.\n"
"                             See s9s-backup(1) for supported values.\n"
"  --backup-password=PASSWD   The password for the backup user.\n"
"  --backup-repo=REPO         (PgBackRest only, optional) Target repository for\n"
"                             the backup: 'repo1' (default) or 'repo2'. Has no\n"
"                             meaning for other backup methods for now.\n"
"  --backup-retention=DAYS    How many days before the backup is removed.\n"
"  --backup-user=USERNAME     The SQL account name creates the backup.\n"
"  --cloud-retention=DAYS     Retention used when the backup is on a cloud.\n"
"  --databases=LIST           Comma separated list of databases to archive.\n"
"  --schemas=LIST             Include specific schemas (PostgreSQL only).\n"
"  --exclude-schemas=LIST     Exclude specific schemas (PostgreSQL only).\n"
"  --schema-only              Backup structure only, no data (PostgreSQL).\n"
"  --data-only                Backup data only, no structure (PostgreSQL).\n"
"  --no-owner                 Skip ownership information (PostgreSQL).\n"
"  --no-privileges            Skip privilege information (PostgreSQL).\n"
"  --encrypt-backup           Encrypt the files using AES-256 encryption.\n"
"  --full-path                Print the full path of the files.\n"
"  --compression-level        Backup compress level value to use (between 1 and 9).\n"
"  --compression-threads      Number of compression threads.\n"
"  --no-compression           Do not compress the backup.\n"
"  --on-controller            Stream the backup to the controller host.\n"
"  --on-node                  Store the archive file on the node itself.\n"
"  --parallellism=N           Number of threads used while creating backup.\n"
"  --pitr-compatible          Create backup compatible with PITR.\n"
"  --pitr-stop-time           Do point in time recovery with specified time.\n"
"  --elastic-restore-indices=LIST\n"
"                             Comma separated indices to restore\n"
"                             (Elasticsearch and OpenSearch).\n"
"                             Needs controller 2.5.2 or later.\n"
"  --elastic-restore-rename-pattern=REGEX\n"
"                             Rename the restored indices matching REGEX, a\n"
"                             Java regular expression (Elasticsearch and\n"
"                             OpenSearch). Needs\n"
"                             --elastic-restore-rename-replacement; must not\n"
"                             be empty. A new name already taken by an open\n"
"                             index, an alias or a data stream makes the\n"
"                             restore fail before anything is restored. While\n"
"                             the cluster has a closed index a rename needs\n"
"                             --force, because a renamed index that lands on a\n"
"                             closed index replaces it.\n"
"                             Needs controller 2.5.2 or later.\n"
"  --elastic-restore-rename-replacement=STRING\n"
"                             The new name of the indices the rename pattern\n"
"                             matches (Elasticsearch and OpenSearch). Needs\n"
"                             --elastic-restore-rename-pattern.\n"
"                             Needs controller 2.5.2 or later.\n"
"  --elastic-restore-cluster-state\n"
"                             Restore persistent settings, templates and ingest\n"
"                             pipelines, plus ILM policies on Elasticsearch.\n"
"                             Needs --force. No rename on OpenSearch. On\n"
"                             Elasticsearch --force also permits a renamed\n"
"                             index to replace a closed index.\n"
"  --elastic-restore-feature-states=LIST\n"
"                             Comma-separated feature states. Requires\n"
"                             --elastic-restore-cluster-state. On OpenSearch\n"
"                             choose ism, alerting, dashboards or security.\n"
"                             security replaces users, roles and mappings.\n"
"  --elastic-restore-full-cluster\n"
"                             Stop clients first. Deletes all indices and data\n"
"                             streams before restore. Requires --force. Cannot\n"
"                             combine with indices, rename or feature states.\n"
"                             On OpenSearch the target keeps its security\n"
"                             configuration. See s9s-backup(1).\n"
"  The three options above require controller 2.5.2 or later. OpenSearch\n"
"  also needs the administrator certificate. Check acceptance on every node\n"
"  before restore. To enable it and allow rolling restarts, run\n"
"    s9s elastic --vendor=opensearch --admin-cert=enable --force --wait \\\n"
"      --cluster-id=ID --controller=https://HOST:PORT --user=USER \\\n"
"      --key-file=PATH --controller-cert-sha256=HEX\n"
"  Other actions are check, renew and remove. Use --force for changes.\n"
"  Enable and renew accept --expire-days=7..3650. See s9s elastic --help.\n"
"  --elastic-restore-timeout-minutes=N\n"
"                             Minutes the job waits for the restore to end in\n"
"                             the cluster, 1 to 43200, default 1440\n"
"                             (Elasticsearch and OpenSearch). A full cluster\n"
"                             restore waits this long for the primary shards\n"
"                             of the snapshot to start; any other restore\n"
"                             waits only when its restore request got no\n"
"                             answer in time.\n"
"                             Needs controller 2.5.2 or later.\n"
"  --safety-copies=N          How many copies kept even when they are old.\n"
"  --subdirectory=PATTERN     The subdirectory that holds the new backup.\n"
"  --snapshot-repository=NAME Snapshot repository for Elasticsearch or OpenSearch.\n"
"  --snapshot-repo-type=TYPE  The type of the snapshot repository to create (fs, fs-nfs, s3).\n"
"  --credential-id=ID         The required cloud credential ID to use on snapshot repository.\n"
"  --s3-bucket=NAME           The name of the s3 bucket to use on the snapshot repository\n"
"  --s3-region=STRING         The name of the region storing s3 bucket. (example: eu-west-3)\n"
"  --cloud-only               Flag to indicate that backup will be directly streamed to cloud (no files generated)\n"
"  --cloud-provider=STRING    Identifier of the cloud storage provider to be used\n"
"  --restart-nodes=LIST       Create the snapshot repository in a job that installs\n"
"                             repository-s3 on these nodes and restarts them.\n"
"  --allow-downtime           With --restart-nodes: restart a one-node cluster.\n"
"  --delete-after-upload      Delete backup from local storage after uploading to cloud.\n"
"  --test-server=HOSTNAME     Verify the backup by restoring on this server.\n"
"  --title=STRING             Title for the backup.\n"
"  --to-individual-files      Archive every database into individual files.\n"
"  --use-pigz                 Use the pigz program to compress archive.\n"
"\n"
    );
    // clang-format on
    printf("  --elastic-upgrade-backup   With --create, take an immediate "
           "OpenSearch snapshot.\n"
           "                             Requires one node and a snapshot "
           "repository.\n"
           "                             %s\n",
           upgradeBackupWarning());
}

void
S9sOptions::printHelpMaintenance()
{
    printHelpGeneric();

    printf(
"Options for the \"maintenance\" command:\n"
"  --create                   Create a new maintenance period.\n"
"  --current                  Print information about the active maintenance.\n"
"  --delete                   Delete a maintenance period.\n"
"  --list                     List the maintenance periods.\n"
"  --next                     Print Information about the next maintenance.\n"
"\n"
"  --begin=DATE&TIME          The start time of the maintenance period.\n"
"  --begin-relative=DURATION  ISO8601 duration string specifying the start.\n"
"  --cluster-id=ID            The cluster for cluster maintenances.\n"
"  --end=DATE&TIME            The end of the maintenance period.\n"
"  --full-uuid                Print the full UUID.\n"
"  --nodes=NODELIST           The nodes for the node maintenances.\n"
"  --reason=STRING            The reason for the maintenance.\n"
"  --start=DATE&TIME          Deprecated, same as the --begin option.\n"
"  --uuid=UUID                The UUID to identify the maintenance period.\n"
"\n"
    );
}

void
S9sOptions::printHelpMetaType()
{
    printHelpGeneric();

    printf(
"Options for the \"metatype\" command:\n"
"  --list                     List all the metatypes.\n"
"  --list-cluster-types       Lists the supported cluster types.\n"
"  --list-properties          List the properties of a certain type.\n"
"\n"
"  --type=NAME                The name of the type.\n"
"\n"
    );
}

/**
 * Prints the help text for the 'user' mode. This is called like this:
 *
 * s9s user --help
 */
void
S9sOptions::printHelpUser()
{
    printHelpGeneric();

    printf(
"Options for the \"user\" command:\n"
"  --add-key                  Register a new public key for a user.\n"
"  --add-to-group             Add the user to a group.\n"
"  --change-password          Change the password for an existing user.\n"
"  --create                   Create a new Cmon user.\n"
"  --delete                   Delete existing user.\n"
"  --disable                  Preventing users to log in.\n"
"  --enable                   Enable disabled/suspended users.\n"
"  --list-groups              List user groups.\n"
"  --list-keys                List the public keys of a user.\n"
"  --list                     List the users.\n"
"  --password-reset           Sends a 'forgot' password email to the user.\n"
"  --remove-from-group        Remove the user from a group.\n"
"  --set                      Change the properties of a user.\n"
"  --set-group                Set the primary group for an existing user.\n"
"  --stat                     Print the details of a user.\n"
"  --whoami                   List the current user only.\n"
"\n"
"  --create-group             Create the group if it doesn't exist.\n"
"  --email-address=ADDRESS    The email address for the user.\n"
"  --first-name=NAME          The first name of the user.\n"
"  -g, --generate-key         Generate an RSA keypair for the user.\n"
"  --group=GROUP_NAME         The primary group for the new user.\n"
"  --last-name=NAME           The last name of the user.\n"
"  --new-password=PASSWORD    The new password to set.\n"
"  --public-key-file=FILE     The name of the file where the public key is.\n"
"  --public-key-name=NAME     The name of the public key.\n"
"  --title=TITLE              The prefix title for the user.\n"
"  --token=TOKEN              Password reset token as received in email.\n"
"  --user-format=FORMAT       The format string used to print users.\n"
"  --without-tags=LIST        Limit the list of printed users by tags.\n"
"  --with-tags=LIST           Limit the list of printed users by tags.\n"
"\n"
"  --preferences              To add/set or delete preferences for a given user name.\n"
"                             Is used with input options like --preferences-to-set or --preferences-to-delete.\n"
"  --preferences-to-set=LIST  List of 'key=value' pairs separated by semicolon.\n"
"                             The preferences to add/set for a given user name.\n"
"  --preferences-to-delete=LIST List of keys separated by semicolon.\n"
"                               The preferences to delete for a given user name.\n"
"  --preferences-get          To get preferences for given user name.\n"
"\n");
}

/**
 * Prints the help text for the 'group' mode. This is called like this:
 *
 * s9s group --help
 */
void
S9sOptions::printHelpGroup()
{
    printHelpGeneric();

    printf(
"Options for the \"group\" command:\n"
"  --create                   Create a new Cmon user.\n"
"  --delete                   Delete existing user.\n"
"  --list                     List the users.\n"
"\n");
}

/**
 * Prints the help text for the 'account' mode. This is called like this:
 *
 * s9s account --help
 */
void
S9sOptions::printHelpAccount()
{
    printHelpGeneric();

    printf(
"Options for the \"account\" command:\n"
"  --create                   Create a new account on the cluster.\n"
"  --delete                   Remove the account from the cluster.\n"
"  --grant                    Grant privileges for the account.\n"
"  --list                     List the accounts on the cluster.\n"
"  --lock                     Lock the account (ACCOUNT LOCK).\n"
"  --revoke                   Revoke privileges of the account.\n"
"  --unlock                   Unlock the account (ACCOUNT UNLOCK).\n"
"  --update                   Change the password of the account.\n"
"\n"
"  --account=ACCOUNT          The account itself.\n"
"  --force                    Force the delete even if the account owns objects.\n"
"  --private                  Create a secured, more private account.\n"
"  --privileges=PRIVILEGES    The privileges for the account.\n"
"  --with-database            Create a database for the user.\n"
"\n");
}

void 
S9sOptions::printHelpCluster()
{
    printHelpGeneric();

    printf(
"Options for the \"cluster\" command:\n"
"  --add-node                 Add a new node to the cluster.\n"
"  --add-shard                Add a new shard built from --nodes to the cluster.\n"
"  --change-config            Changes the configuration for the cluster.\n"
"  --check-hosts              Check the hosts before installing a cluster.\n"
"  --collect-logs             Collects logs from the nodes.\n"
"  --create-account           Create a user account on the cluster.\n"
"  --create                   Create and install a new cluster.\n"
"  --create-database          Create a database on the cluster.\n"
"  --create-report            Starts a job that will create an error report.\n"
"  --delete-account           Delete a user account on the cluster.\n"
"  --delete-database          Creating a job that will delete a database.\n"
"  --demote-node              Demote a node to slave.\n"
"  --deploy-agents            Starts a job to deploy agents to the nodes.\n"
"  --deploy-cmonagents        Starts a job to deploy Cmon Agents (TopQuery Monitoring) to the nodes.\n"
"  --disable-recovery         Disable automatic recovery from a job.\n"
"  --disable-ssl              Disable SSL connections on the nodes.\n"
"  --drop                     Drop cluster from the controller.\n"
"  --remove                   Alias for --drop.\n"
"  --enable-recovery          Enable automatic recovery from a job.\n"
"  --enable-ssl               Enable SSL connections on the nodes.\n"
"  --import-config            Collects configuration files from the nodes.\n"
"  --list-config              Prints the configuration values of the cluster.\n"
"  --list-databases           List the databases found on the cluster.\n"
"  --list                     List the clusters.\n"
"  --ping                     Check the connection to the controller.\n"
"  --promote-slave            Promote a slave to become a master.\n"
"  --reconfigure-node         Reconfigures specified nodes of the cluster.\n"
"  --register                 Register a pre-existing cluster.\n"
"  --reinstall-node           Reinstalls software and also reconfigures it on nodes.\n"
"  --remove-node              Remove a node from the cluster.\n"
"  --remove-shard             Remove the shard given by --shard-id from a\n"
"                             ClickHouse cluster.\n"
"  --edit-shard               Change the weight (--weight) of the shard given\n"
"                             by --shard-id of a ClickHouse cluster.\n"
"  --rolling-restart          Restart the nodes without stopping the cluster.\n"
"  --set-read-only            Set the entire cluster into read-only mode.\n"
"  --set-read-write           Set the entire cluster into read-write mode.\n"
"  --setup-audit-logging      Set up the audit logging on the nodes.\n"
"  --audit-log-events-data=STR Set the audit events data for PostgreSQL audit logging.\n"
"  --setup-logrotate          Starts a job to setup logrotate on the nodes.\n"
"  --start                    Start the cluster.\n"
"  --stat                     Print the details of a cluster.\n"
"  --stop                     Stop the cluster.\n"
"  --sync                     Synchronize cluster list with UI Frontend.\n"
"  --uninstall-cmonagents     Starts a job to remove Cmon Agents (TopQuery Monitoring) from the nodes.\n"
"  --upgrade-cluster          Upgrade database software on the cluster.\n"
"  --elastic-upgrade-mode=plan|apply   Preview or run an "
           "Elasticsearch or\n"
           "                                      OpenSearch upgrade by "
           "cluster ID.\n"
           "  --elastic-target-version=X.Y.Z      Pin an exact package "
           "release.\n"
           "  --allow-downtime                    Accept downtime for this "
           "upgrade.\n"


"\n"
"  --account=NAME[:PASSWD][@HOST] Account to be created on the cluster.\n"
"  --cloud=PROVIDER           The name of the cloud provider.\n"
"  --cluster-format=FORMAT    The format string used to print clusters.\n"
"  --cluster-id=ID            The ID of the cluster to manipulate.\n"
"  --cluster-name=NAME        Name of the cluster to manipulate or create.\n"
"  --cluster-type=TYPE        The type of the cluster to install. Currently\n"
"  --all-pool                 Include all pool cluster information.\n"
"  --exclude-hosts-info[=BOOL] Exclude host information from cluster list.\n"
"  --exclude-sheet-info[=BOOL] Exclude sheet information from cluster list.\n"
"  --include-container-info[=BOOL] Include container information in cluster list.\n"
"  --include-databases-info[=BOOL] Include database information in cluster list.\n"
"  --include-shards-info[=BOOL] Include the rows and size of every ClickHouse\n"
"                             shard in the cluster list and --stat.\n"
"  --config-template=FILE     Use the given file as configuration template.\n"
"  --containers=LIST          List of containers to be created.\n"
"  --credential-id=ID         The optional cloud credential ID.\n"
"  --add-repo                 pgBackRest: add a second repository on --reconfigure-node\n"
"                             (S3 via --credential-id + --s3-bucket, or local via --repo-path).\n"
"  --drop-repo=repo1|repo2    pgBackRest: drop the named repository on --reconfigure-node.\n"
"  --repo-path=PATH           pgBackRest: local repository path for --add-repo.\n"
"  --s3-bucket=NAME           The S3 bucket for a pgBackRest S3 repository.\n"
"  --datadir=DIRECTORY        The directory on the node that holds the data.\n"
"  --db-admin-passwd=PASSWD   The password for the database admin.\n"
"  --db-admin=USERNAME        The database admin user name.\n"
"  --repl-user=USERNAME       The user name for the cluster's replication user.\n"
"  --repl-passwd=PASSWD       The password for the cluster's replication user.\n"
"  --redis-port=INT           The port for the Redis sharded cluster.\n"
"  --db-name=NAME             The name of the database.\n"
"  --db-owner=NAME            The owner of the database. PostgreSQL only.\n"
"  --donor=ADDRESS            The address of the donor node when starting.\n"
"  --extensions=LIST          PostgresSQL extensions (postgis, pgvector).\n"
"  --pghba-rules=LIST         Custom pg_hba.conf entries (PostgreSQL deployment).\n"
"                             Format: \"type database user address method\"\n"
"                             Local connections: \"local database user method\"\n"
"                             Semicolon-separated for multiple rules.\n"
"                             Example: \"host all myuser 192.168.1.0/24 md5\"\n"
"  --pghba-preset=FILENAME    pg_hba.conf preset file to apply at deployment.\n"
"                             File must exist in /etc/cmon/templates/ or\n"
"                             /usr/share/cmon/templates/ on the controller.\n"
"  --save-as-hba-preset       Save --pghba-rules as a reusable preset file.\n"
"  --hba-preset-name=NAME     Filename stem for the saved preset (requires\n"
"                             --save-as-hba-preset and --pghba-rules).\n"
"  --firewalls=LIST           ID of the firewalls of the new container.\n"
"  --generate-key             Generate an SSH key when creating containers.\n"
"  --image=NAME               The name of the image for the container.\n"
"  --image-os-user=NAME       The name of the initial user on image.\n"
"  --job-tags=LIST            Tags for the job if a job is created.\n"
"  --nodes=NODE_LIST          List of nodes to work with.\n"
"  --no-install               Do not install the cluster software.\n"
"  --opt-group=NAME           The option group for configuration.\n"
"  --opt-name=NAME            The name of the configuration item.\n"
"  --opt-value=VALUE          The value for the configuration item.\n"
"  --os-key-file=PATH         The key file to register on the container.\n"
"  --os-password=PASSWORD     The password to set on the container.\n"
"  --os-user=USERNAME         The name of the user for the SSH commands.\n"
"  --os-elevation=NAME        The method for authorizing superuser access (options: sudo, doas, pbrun).\n"
"  --access-check-cmd=NAME    The command that will be called to verify that commands can be executed on hosts.\n"
"  --output-dir=DIR           The directory where the files are created.\n"
"  --provider-version=VER     The version of the software.\n" 
"  --remote-cluster-id=ID     Remote cluster ID for the c2c replication.\n"
"  --db-cluster-id=ID         cluster ID when there is no cluster, only data on db.\n"
"  --subnet-id=ID             The ID of the subnet for the new container(s).\n"
"  --template=NAME            The name of the template for new container(s).\n"
"  --use-internal-repos       Use local repos when installing software.\n"
"  --create-local-repository  Create local (APT/YUM) software repository during deploy.\n"
"  --local-repository=NAME    Use a previously created local mirror for deploy.\n"
"  --keep-firewall            Keep existing firewall settings.\n"
"  --vendor=VENDOR            The name of the software vendor.\n"
"  --enterprise-token=TOKEN   The customer's Repo/Download Token for an Enterprise Database.\n"
"  --percona-client-id=CLIENTID The client ID for Percona Pro Repository\n"
"  --percona-pro-token=TOKEN  The token for Percona Pro Repository\n"
"  --bootstrap                Bootstrap the cluster while starting it.\n"
"  --initial-start            Resynch joining nodes during rolling restart,\n"
"                             or galera cluster startup.\n"

"  --volumes=LIST             List the volumes for the new container(s).\n"
"  --vpc-id=ID                The ID of the virtual private cloud.\n"
"  --with-database            Create a database for the user too.\n"
"  --without-ssl              Do not set up ssl while installing cluster.\n"
"  --without-tags=LIST        Limit the list of printed clusters by tags.\n"
"  --with-ssl                 Set up ssl while installing cluster.\n"
"  --with-tags=LIST           Limit the list of printed clusters by tags.\n"
"  --with-timescaledb         Enable TimescaleDb when the cluster is created.\n"
"  --ndb-data-memory-ratio=RATIO\n"
"                             For NDB cluster --create: fraction of host\n"
"                             system memory used as auto DataMemory.\n"
"                             Default 0.5. Persists into the cluster's\n"
"                             cmon_N.cnf.\n"
"  --uninstall                Uninstall software when removing a node. With\n"
"                             --remove-shard, delete the packages, configuration\n"
"                             and data of the shard's reachable replicas.\n"

"\n"
" Options for cluster creation\n"
"  --no-agent                 Do not install prometheus agents during create cluster.\n"
"  --auto-agent               Let the prometheus agent deployment be decided automatically.\n"
"\n"
"Add replication node related options\n"
"  --master-delay             Delay in seconds to be set on replica node\n"
"\n"
"ClickHouse shard related options\n"
"  --shard-id=ID              The shard the node added by --add-node becomes a\n"
"                             replica of, the shard --remove-shard removes, or\n"
"                             the shard --edit-shard changes.\n"
"  --weight=INT               The new weight, from 0 to 1000, that --edit-shard\n"
"                             gives to the shard. With 0 it gets no new rows.\n"
"  --drop-rows                Confirm that --remove-shard drops the rows the\n"
"                             shard holds.\n"
"\n"
"Major upgrade related options\n"
"  --upgrade-to-version       Trigger major upgrade against minor to the\n"
"                             specified new version if implemented.\n"
"  --upgrade-method           Strategy for doing major upgrade (copy, link).\n"
"  --delete-old-node          After major upgrade delete old node data.\n"
"  --upgrade-tmp-port=INT     During upgrade use this port to avoid client\n"
"                             connections.\n"
"  --ucs-port=INT             During upgrade, use this port for upgrade\n"
"                             candidate server nodes with new version.\n"
"  --preserve-configuration   During upgrade, migrate configuration settings (SSL,\n"
"                             memory, performance) from old to new PostgreSQL version.\n"
"\n"
"Load balancer related options\n"
"  --admin-password=USERNAME  Admin password for ProxySql, Maxscale or PgBouncer.\n"
"  --admin-user=USERNAME      Admin user for ProxySql, Maxscale or PgBouncer.\n"
"  --dont-import-accounts     Do not import users into loadbalancer.\n"
"  --haproxy-config-template=FILENAME Config template for HaProxy install.\n"
"  --monitor-password=STRING  Monitor password for proxysql.\n"
"  --monitor-user=STRING      Monitor user for ProxySql.\n"
"  --maxscale-mysql-user=USERNAME mysql user for Maxscale.\n"
"  --maxscale-mysql-password=PASSWD mysql user password for Maxscale.\n"
"  --virtual-router-id=ID     VRRP virtual router ID for keepalived (1-255).\n"
"                             If omitted, CMON auto-assigns a deterministic\n"
"                             default from the cluster ID.\n"
"\n"
"SSL related options (for create and enable-ssl)\n"
"  --ssl-ca=STRING            The SSL CA file path on controller.\n"
"  --ssl-pass=STRING          Password for pre existing CA private key\n"
"  --ssl-cert=STRING          The SSL certificate file path on controller.\n"
"  --ssl-key=STRING           The SSL key file path on controller.\n"
"  --move-certs-dir=PATH      Path to certificates directory to be moved on imported cluster\n"
"\n"
"PostgreSQL Logical Replication related options\n"
"  --add-publication          Create a new publication for logical replication.\n"
"  --drop-publication         Remove an existing publication.\n"
"  --list-publications        List all publications in the cluster.\n"
"  --add-subscription         Create a new subscription to a publication.\n"
"  --drop-subscription        Remove an existing subscription.\n"
"  --list-subscriptions       List all subscriptions in the cluster.\n"
"  --subcluster-id=ID         The ID of the subcluster for logical replication.\n"
"  --subcluster-name=NAME     The name of the subcluster for logical replication.\n"
"  --pub-name=NAME    The name of the publication to create or manage.\n"
"  --sub-name=NAME   The name of the subscription to create or manage.\n"
"\n"
"Microsoft SQL Server related options\n"
"  --license=STRING           The license (Evaluation, Developer, etc).\n"
"  --renew-cert               Renew cluster certificate.\n"
"Elasticsearch related options\n"
"  --vendor=VENDOR            The distribution, elasticsearch or opensearch.\n"
"  --snapshot-repository=NAME The name of the default snapshot repository to create.\n"
"  --snapshot-repo-type=TYPE  The type of the snapshot repository to create (fs or fs-nfs).\n"
"  --snapshot-location=PATH   The path of the default snapshot repository to create.\n"
"  --storage-host=NAME        The host storaging the default snapshot repository to create.\n"
"\n");
}

void 
S9sOptions::printHelpContainer()
{
    printHelpGeneric();

    printf(
"Options for the \"container\" command:\n"
"  --create                   Create and start a new container.\n"
"  --delete                   Stop and delete the container.\n"
"  --list                     List the containers.\n"
"  --start                    Start an existing container.\n"
"  --stat                     Print the details of a container.\n"
"  --stop                     Stop the container.\n"
"\n"
"  --cloud=PROVIDER           The name of the cloud provider.\n"
"  --container-format=FORMAT  Format string to print containers.\n"
"  --containers=LIST          List of containers to be created.\n"
"  --credential-id=ID         The optional cloud credential ID.\n"
"  --firewalls=LIST           ID of the firewalls of the new container.\n"
"  --generate-key             Generate an SSH key when creating containers.\n"
"  --image=NAME               The name of the image for the container.\n"
"  --image-os-user=NAME       The name of the initial user on image.\n"
"  --os-key-file=PATH         The key file to register on the container.\n"
"  --os-password=PASSWORD     The password to set on the container.\n"
"  --os-user=USERNAME         The username to create on the container.\n"
"  --region=NAME              The regionin which the container is created.\n"
"  --servers=LIST             A list of servers to work with.\n"
"  --subnet-id=ID             The ID of the subnet.\n"
"  --template=NAME            The name of the container template.\n"
"  --volumes=LIST             List the volumes for the new container.\n"
"  --vpc-id=ID                The ID of the virtual private cloud.\n"
"\n");
}

void 
S9sOptions::printHelpNode()
{
    printHelpGeneric();

    printf(
"Options for the \"node\" command:\n"
"  --change-config            Change the configuration for a node.\n"
"  --enable-binary-logging    Enables binary logs on a node.\n"
"  --configure-wal            Configure WAL archiving on a PostgreSQL node.\n"
"    --archive-mode=MODE      Set archive mode (off, on, always).\n"
"    --summarize-wal=VALUE    Enable/disable WAL summarization (on|off).\n"
"                             Requires PostgreSQL 17+.\n"
"  --list-config              Print the configuration for a node.\n"
"  --list                     List the jobs found on the controller.\n"
"  --pull-config              Copy configuration files from a node.\n"
"  --push-config              Copy configuration files to a node.\n"
"  --register                 Start managing an already installed node.\n"
"  --restart                  Stop, then start the node.\n"
"  --reboot                   Reboot the host.\n"
"  --set                      Change the properties of a node.\n"
"  --set-read-only            Set the node to read-only mode.\n"
"  --set-read-write           Set the node to read-write mode.\n"
"  --start                    Start the node.\n"
"  --stat                     Print detailed node information.\n"
"  --stop                     Stop the node.\n"
"  --unregister               Drop and stop managing the node.\n"
"  --unset-config             Unset the configuration for a node.\n"
"\n"
"  --cluster-id=ID            The ID of the cluster in which the node is.\n"
"  --cluster-name=NAME        Name of the cluster to list.\n"
"  --nodes=NODE_LIST          The nodes to list or manipulate.\n"
"\n"
"  --begin=TIMESTAMP          The start of the graph interval.\n"
"  --end=TIMESTAMP            The end of the graph interval.\n"
"  --force                    Force to execute dangerous operations.\n"
"  --bootstrap                Bootstrap starting (first) node in cluster.\n"
"  --initial-start            Resynch node while starting or restarting it.\n"
"  --graph=NAME               The name of the graph to show.\n"
"  --node-format=FORMAT       The format string used to print nodes.\n"
"  --opt-group=GROUP          The configuration option group.\n"
"  --opt-name=NAME            The name of the configuration option.\n"
"  --opt-value=VALUE          The value of the configuration option.\n"
"  --output-dir=DIR           The directory where the files are created.\n"
"  --properties=ASSIGNMENTS   Names and values of the properties to change.\n"
"\n"
"Load balancer related options\n"
"  --admin-password=USERNAME  Admin password for ProxySql or PgBouncer.\n"
"  --admin-user=USERNAME      Admin user for ProxySql or PgBouncer.\n"
"  --dont-import-accounts     Do not import users into loadbalancer.\n"
"  --monitor-password=STRING  Monitor password for proxysql.\n"
"  --monitor-user=STRING      Monitor user for ProxySql.\n"
"  --virtual-router-id=ID     VRRP virtual router ID for keepalived (1-255).\n"
"                             If omitted, CMON auto-assigns a deterministic\n"
"                             default from the cluster ID.\n"
"\n");
}

void
S9sOptions::printHelpScript()
{
    printHelpGeneric();

    printf(
"Options for the \"script\" command:\n"
"  --execute                  Execute a CJS imparetive program.\n"
"  --run                      Run a CDT entry as a job.\n"
"  --system                   Execute commands on nodes.\n"
"  --tree                     Print the available programs on the controller.\n"
"\n"
"  --cluster-id=ID            The cluster ID.\n"
"\n"
    );
}

void
S9sOptions::printHelpSheet()
{
    printHelpGeneric();

    printf(
"Options for the \"sheet\" command:\n"
"  --create                   Create a new spreadsheet.\n"
"  --edit                     Edit a spreadsheet.\n"
"  --list                     List the spreadsheets on the controller.\n"
"  --stat                     Print the details of a spreadsheet.\n"
"\n"
"  --cluster-id=ID            The cluster ID.\n"
"\n"
    );
}

void
S9sOptions::printHelpServer()
{
    printHelpGeneric();

    printf(
"Options for the \"server\" command:\n"
"  --add-acl                  Adds a new ACL entry to the object.\n"
"  --create                   Creates a new server.\n"
"  --get-acl                  List the ACL of an object.\n"
"  --list-disks               List disks from multiple servers.\n"
"  --list-images              List the supported images.\n"
"  --list                     List the registered servers.\n"
"  --list-memory              List memory modules from multiple servers.\n"
"  --list-nics                List network controllers from multiple servers.\n"
"  --list-partitions          List partitions from multiple servers.\n"
"  --list-processors          List processors from multiple servers.\n"
"  --list-regions             List the regions the server(s) support.\n"
"  --list-subnets             List the supported subnets.\n"
"  --list-templates           List the supported templates.\n"
"  --register                 Register an existint container server.\n"
"  --start                    Boot up a server.\n"
"  --stat                     List details about the server.\n"
"  --stop                     Shut down and power off a server.\n"
"  --unregister               Unregister a container server.\n"
"\n"
"  --acl=ACLSTRING            The ACL entry to set.\n"
"  --os-key-file=PATH         The key file to authenticate on the server.\n"
"  --os-password=PASSWORD     The password to authenticate on the server.\n"
"  --os-user=USERNAME         The username to authenticate on the server.\n"
"  --refresh                  Do not use cached data, collect information.\n"
"  --servers=LIST             List of servers.\n"
"\n"
    );
}

void
S9sOptions::printHelpController()
{
    printHelpGeneric();

    printf(
"Options for the \"controller\" command:\n"
"  --create-snapshot          Creates a controller to controller snapshot.\n"
"  --enable-cmon-ha           Enables the Cmon HA mode.\n"
"  --get-cluster-info-cache-statistics\n"
"                             Gets cluster info cache statistics.\n"
"  --get-ldap-config          Gets the LDAP configuration of the controller.\n"
"  --list                     List the registered controllers.\n"
"  --ping                     Pings the controller, prints status.\n"
"  --stat                     Prints details about the controllers.\n"
"\n"
    );
}

void
S9sOptions::printHelpTree()
{
    printHelpGeneric();

    printf(
"Options for the \"tree\" command:\n"
"  --access                   Check access rights for a CDT entry.\n"
"  --add-acl                  Adds a new ACL entry to the object.\n"
"  --add-tag                  Add a new tag to the specified entry.\n"
"  --cat                      Print the content of a CDT file.\n"
"  --chown                    Change the ownership of an object.\n"
"  --delete                   Remove a CDT entry.\n"
"  --get-acl                  List the ACL of an object.\n"
"  --list                     Print the Cmon Directory Tree in list format.\n"
"  --mkdir                    Create a directory in the Cmon Directory Tree.\n"
"  --move                     Move an object inside the tree.\n"
"  --remove-acl               Removes an ACL entry from the object.\n"
"  --remove-tag               Remove a tag from the tag list of the entry.\n"
"  --rmdir                    Removes a directory in the Cmon Directory Tree.\n"
"  --save                     Save a file in the CDT with content.\n"
"  --touch                    Create a file in the Cmon Directory Tree.\n"
"  --tree                     Print the object tree.\n"
"  --watch                    Opens an interactive UI.\n"
"\n"
"  --acl=ACL                  One ACL entry to be added or removed.\n"
"  --all                      Print also the hidden entries.\n"
"  --owner=USER[:GROUP]       Owner and group of the CDT entry.\n"
"  --recursive                Print/process also the tree sub-entries.\n"
"  --refresh                  Recollect the data.\n"
"  --tag=STRING               Specify the tag to add or to remove.\n"
"\n"
    );
}

/**
 * This is where we print the help info specific to the "log" mode.
 */
void
S9sOptions::printHelpLog()
{
    printHelpGeneric();

    printf(
"Options for the \"log\" command:\n"
"  --list                     List the log messages, print the log.\n"
"\n"
"  --debug                    Print the debug messages too.\n"
"  --from=DATE&TIME           The start of the interval to be printed.\n"
"  --limit=NUMBER             Controls how many jobs are printed max.\n"
"  --log-format-file=STRING   Load the format from the specified file(s).\n"
"  --log-format=FORMATSTRING  The format of log messages printed.\n"
"  --message-id=ID            The ID of the log message.\n"
"  --offset=NUMBER            Controls the index of the first item printed.\n"
"  --until=DATE&TIME          The end of the interval to be printed.\n"
"  --warning                  Print warning and more severe messages.\n"
"\n"
    );
}

void
S9sOptions::printHelpEvent()
{
    printHelpGeneric();

    printf(
"Options for the \"event\" command:\n"
"  --list                     List the events as they are detected.\n"
"  --watch                    Open an interactive UI to monitor events.\n"
"\n"
"  --output-file=FILENAME     Save the events into the output file.\n"
"\n"
"  --with-event-alarm         Process alarm events.\n"
"  --with-event-cluster       Process cluster events.\n"
"  --with-event-debug         Process debug events.\n"
"  --with-event-file          Process file events.\n"
"  --with-event-host          Process host events.\n"
"  --with-event-job           Process job events.\n"
"  --with-event-log           Process log events.\n"
"  --with-event-maintenance   Process maintenance events.\n"
"\n"
"  --with-no-name-events      Process event with no event name.\n"
"  --with-created-events      Process events about creation of objects.\n"
"  --with-destroyed-events    Process events about destructing objects.\n"
"  --with-changed-events      Process events about changes in objects.\n"
"  --with-started-events      Process events about things started.\n"
"  --with-ended-events        Process events about things ended.\n"
"  --with-state-changed-events Process events about state changes.\n"
"  --with-user-message-events Process events about user messages.\n"
"  --with-log-message-events  Process events about log messages.\n"
"  --with-measurements-events Process events about measurements.\n"
"\n"
"  --no-no-name-events        Do not process event with no event name.\n"
"  --no-created-events        Do not process events about object creation.\n"
"  --no-destroyed-events      Do not process events destructing objects.\n"
"  --no-changed-events        Do not process events about changes.\n"
"  --no-started-events        Do not process events about things started.\n"
"  --no-ended-events          Do not process events about things ended.\n"
"  --no-state-changed-events  Do not process events about state changes.\n"
"  --no-user-message-events   Do not process events about user messages.\n"
"  --no-log-message-events    Do not process events about log messages.\n"
"  --no-measurements-events   Do not process events about measurements.\n"
"\n"
    );
}

void
S9sOptions::printHelpAlarm()
{
    printHelpGeneric();

    printf(
"Options for the \"alarm\" command:\n"
"  --delete                   Set the alarm to be ignored.\n"
"  --list                     List the alarms.\n"
"  --list-history             List alarms that have ended, and those still\n"
"                             open, within the history retention window.\n"
"  --stat                     Prints a short list about the number of alarms.\n"
"  --cluster-id=ID            List alarms related to specified cluster\n"
"  --limit=NUMBER             The number of history entries to return.\n"
"  --offset=NUMBER            The index of the first history entry returned.\n"
"\n"
    );
}

/**
 * The function that prints the extra help lines for the report mode.
 */
void
S9sOptions::printHelpReport()
{
    printHelpGeneric();

    printf(
"Options for the \"report\" command:\n"
"  --cat                      Prints the report test of one report.\n"
"  --create                   Creates a new report.\n"
"  --delete                   Deletes one specific report.\n"
"  --list                     List the reports.\n"
"  --list-templates           Prints the available report templates.\n"
"\n"
"  --cluster-id=ID            The ID of the cluster.\n"
"  --cluster-name=NAME        The name of the cluster (instead the ID).\n"
"  --report-id=ID             The unique numerical ID of the report.\n"
"  --type=TYPENAME            The type of the report, AKA 'report-template'.\n"
"\n"
    );
}

void
S9sOptions::printHelpReplication()
{
    printHelpGeneric();

    printf(
"Options for the \"replication\" command:\n"
"  --failover                 Take the role of master from a failed master.\n"
"  --list                     List the replication links.\n"
"  --promote                  Make a slave to become a master.\n"
"  --stage                    Stage/rebuild a replication slave.\n"
"  --start                    Make the slave start replicating.\n"
"  --stop                     Make the slave stop replicating.\n"
"  --reset                    Reset the slave functionality.\n"
"  --toggle-sync              Toggle PostgreSQL synchronous replication.\n" 
"\n"
"  --link-format=FORMATSTRING Sets the format of the printed lines.\n"
"  --master=NODE              The replication master.\n"
"  --backup-id=ID             The ID of the backup to be used for replica rebuild.\n"
"  --refresh                  Force bypass cluster info cache and get live data.\n"
"  --remote-cluster-id=ID     Remote cluster ID for the c2c replication.\n"
"  --replication-master=NODE  The same as --master.\n"
"  --replication-slave=NODE   The same as --slave.\n"
"  --slave=NODE               The replication slave.\n"
"  --synchronous=BOOL         Option for stage/rebuild for PostgreSQL.\n"
"\n"
    );
}

void
S9sOptions::printHelpDbSchema()
{
    printHelpGeneric();

    printf(
"Options for the \"dbschema\" command:\n"
"  --calculate-dbgrowth       Job to collect data growth stats from the cluster.\n"
"  --dbgrowth                 Tells to retrieve the cached database growth stats.\n"
"  --cluster-id=ID            The ID of the cluster.\n"
"  --date=DATE                The date of getting the database information.\n"
"  --name=STRING              The name of a database.\n"
"\n"
    );
}

void
S9sOptions::printHelpDbVersions()
{
    printHelpGeneric();

    printf(
"Options for the \"dbversions\" command:\n"
"  --cluster-types            To retrieve the list of available cluster types.\n"
"  --vendors                  To retrieve the list of available vendors on all supported clusters.\n"
"  --list-versions            To retrieve the list of available versions.\n"
"  --list-3d                  To retrieve the list of available 3 digits versions.\n"
"  --use-vendor-api           To retrieve the list of available 3 digits versions using vendor's api.\n"
"  --cluster-type=TYPE        The TYPE of the cluster (i.e. \"galera\").\n"
"  --vendor=VENDOR            The vendor of the packages to use (i.e. \"percona\").\n"
"\n"
    );
}

void
S9sOptions::printHelpCloudCredentials()
{
    printHelpGeneric();

    printf(
"Options for the \"cloud-credentials\" command:\n"
"  --list                     To retrieve the list of stored cloud credentials.\n"
"  --create                   To create cloud credential and store on CC.\n"
"  --delete                   To delete cloud credential stored on CC.\n"
"  --provider                 To specify the cloud provider of credential create.\n"
"  --credential-id            To specify the cloud credential ID to delete.\n"
"  --s3-region                To specify the region (as in cloud provider) of credential to create.\n"
"  --s3-access-key-id         To specify the access key id (as in cloud provider) of credential to create.\n"
"  --s3-secret-key            To specify the secret key (as in cloud provider) of credential to create.\n"
"  --endpoint                 To specify the endpoint on s3 compatible provider of credential to create.\n"
"  --comment                  To specify the command associated to credential to create.\n"
"\n"
    );
}

void
S9sOptions::printHelpWatchlists()
{
    printHelpGeneric();

    printf(
"Options for the \"watchlists\" command:\n"
"  --list                     To retrieve the list of stored watchlists.\n"
"  --create                   To create watchlist and store on CC's DB.\n"
"  --delete                   To delete watchlist stored on CC's DB.\n"
"  --name                     To specify the name of the watchlist to create.\n"
"  --topics                   To specify the topics to be used.\n"
"  --clusters                 List of clusters (comma separated) to be visualized on watchlist.\n"
"  --grid                     Grid value to specify watchlist layout.\n"
"  --page-by                 Type og paging to be used ('topics' or 'clusters').\n"
"  --owner-id                 To specify the cmon user ID owner of the watchlist.\n"
"  --comment                  To specify the command associated to credential to create.\n"
"\n"
    );
}

void
S9sOptions::printHelpControllers()
{
    printHelpGeneric();

    printf(
"Options for the \"pool-controllers\" command:\n"
"\n"
"Pool mode:\n"
"  --pool-readiness           To check which pool mode prerequisites (CC DB cluster,\n"
"                             CC configuration storage, clustercontrol-mcc installed)\n"
"                             are still missing and how to set them up. Supports\n"
"                             --print-json like --list.\n"
"  --set-pool-mode            To enable pool mode on this controller (cmon restarts).\n"
"                             Needs the clustercontrol-mcc package, not a services\n"
"                             bundle. This controller's services bundle is registered\n"
"                             (not on k8s pools) when its cmon-proxy, with\n"
"                             clustercontrol-mcc, is 2.5.1 or later; this does not\n"
"                             block pool mode. If none is registered, restarting cmon\n"
"                             after an upgrade registers it.\n"
"  --unset-pool-mode          To disable pool mode on this controller (cmon restarts).\n"
"  --no-require-db-cluster    With --set-pool-mode: do not require the CC DB cluster\n"
"                             (--bootstrap-db), for a DB cluster managed elsewhere.\n"
"\n"
"Controllers:\n"
"  --list                     To retrieve the list of stored controllers.\n"
"  --print-deployment-info    Print all controllers, including static deployment info.\n"
"  --assignment               To retrieve the controller assigned to specific cluster (requires --cluster-id).\n"
"  --add-controller           To create a new controller instance on specified host.\n"
"  --remove-controller        To remove a controller (requires --controller-id). A\n"
"                             controller hosting a services bundle is refused unless\n"
"                             --delete-services-bundle ran first or --force is given.\n"
"                             The last controller of the pool, and the one hosting\n"
"                             the last services bundle, are refused even with --force.\n"
"  --start                    To start a controller (requires --controller-id).\n"
"  --stop                     To stop a controller (requires --controller-id).\n"
"  --update-cmon              Upgrade a controller's ClusterControl packages (clustercontrol-controller,\n"
"                             s9s-tools and the colocated services bundle) to the latest available\n"
"                             versions (requires --controller-id).\n"
"  --no-services-bundle       With --update-cmon: keep the colocated services bundle at its current version.\n"
"  --set-max-clusters-capacity=N  Set how many clusters this controller can own. Sentinels:\n"
"                             -2 = auto (RAM-based), -1 = unlimited, 0 = inactive (own no\n"
"                             clusters: abandon all, acquire none), >0 = explicit cap. Takes\n"
"                             effect immediately but is NOT persisted: on cmon restart the\n"
"                             configured controllers_pool_max_clusters wins. For a persistent\n"
"                             value set that key in cmon.cnf. Requires admin privileges.\n"
"  --controller-id            To specify the controller ID to retrieve info from.\n"
"  --cluster-id               To specify the cluster ID to retrieve info from.\n"
"  --site=SITE                The site of the new controller (--add-controller),\n"
"                             services bundle (--add-services-bundle), cmon DB\n"
"                             instance (--add-db) or OpenBao node (--add-openbao).\n"
"                             Without it --add-db and --add-openbao keep the site an\n"
"                             instance already has, else record the site of the\n"
"                             controller on the same host, else cc-default-site.\n"
"                             With --add-controller it needs a\n"
"                             controller with CLUS-8519 or newer, with --add-db and\n"
"                             --add-openbao one with CLUS-9352; an older one ignores it.\n"
"  --uninstall                Uninstall software when removing controller.\n"
"\n"
"CC DB instances:\n"
"  --list-db                  To retrieve the list of the pool's cmon DB HA InnoDB\n"
"                             Cluster nodes (read-only, no job is created). Supports\n"
"                             --print-json like --list.\n"
"  --bootstrap-db             To turn this (main) controller's own cmon DB into the\n"
"                             pool's cmon DB HA InnoDB Cluster PRIMARY behind a local\n"
"                             MySQL Router (a job, cmon is not restarted). cmon's DB\n"
"                             must be MySQL 8.4: migrate a MariaDB one manually, see\n"
"                             https://docs.severalnines.com/clustercontrol/latest/admin-guide/scalable-controllers-pool/\n"
"  --add-db                   To join a host into the pool's cmon DB HA InnoDB Cluster\n"
"                             as a SECONDARY (requires --nodes with exactly one node).\n"
"  --delete-db                To remove a cmon DB instance from the pool's cmon DB HA\n"
"                             InnoDB Cluster (requires --nodes with exactly one node, or\n"
"                             --node instead). The last ONLINE cmon DB instance is\n"
"                             refused, even with --force.\n"
"  --node=HOSTNAME            To specify a pool cmon DB HA node by hostname/IP (--delete-db\n"
"                             only, alternative to --nodes - no port needed).\n"
"\n"
"Services bundles:\n"
"  --list-services-bundles    To retrieve the list of the pool's services bundles and\n"
"                             their health (read-only). Supports --long and\n"
"                             --print-json.\n"
"  --add-services-bundle      To install a services bundle (cmon-proxy, UI, cmon-ssh,\n"
"                             cmon-events, cmon-cloud) on a pool controller host\n"
"                             (requires --nodes=HOST[:WEB_PORT] with exactly one node).\n"
"                             Takes the SSH connection settings from the controller's\n"
"                             stored credentials; sudo/elevation settings are still\n"
"                             sent. The main controller is a target like any other.\n"
"                             Importing existing services bundles is not supported.\n"
"                             --site sets its site.\n"
"  --delete-services-bundle   To remove the services bundle of a pool controller host\n"
"                             (requires --nodes with exactly one node). The main\n"
"                             controller's services bundle is deleted like any other\n"
"                             one. The last services bundle of the pool is refused,\n"
"                             even with --force. The job deletes nothing if another\n"
"                             services bundle replaced the one listed on the host\n"
"                             when it was sent.\n"
"                             An orphaned services bundle (registered for a controller\n"
"                             that is no longer in the pool; the main controller\n"
"                             raises an alarm for it) is deleted without --force and\n"
"                             only unregistered: nothing is changed on its host.\n"
"  --orphan-only              With --delete-services-bundle: delete the host's\n"
"                             services bundle only if it is orphaned (its controller\n"
"                             was removed from the pool).\n"
"\n"
"Configuration instances (OpenBao):\n"
"  --list-config-storage      List the configuration/secret storage instances the\n"
"                             controller knows about, one line per OpenBao node with\n"
"                             its raft role (leader, standby, ...) and storage. The\n"
"                             role is the live one when the nodes can be asked, else\n"
"                             the recorded one (role_source in --print-json).\n"
"  --list-openbao-versions    List the available OpenBao versions.\n"
"  --add-openbao              To install an OpenBao instance on the host given by --nodes.\n"
"                             The first OpenBao node bootstraps a raft cluster; a\n"
"                             second or later one joins it after a connectivity\n"
"                             check to the leader's API and cluster ports. The\n"
"                             host's firewall is disabled unless --keep-firewall\n"
"                             is given; with it the OpenBao ports (8200/8201) are\n"
"                             opened instead.\n"
"  --remove-openbao           To remove the OpenBao node given by --nodes from the\n"
"                             raft cluster; OpenBao is stopped and disabled on its\n"
"                             host. --force skips the cluster health check when the\n"
"                             OpenBao node is unreachable. Without --purge its\n"
"                             /opt/openbao/data and /etc/openbao/init.json are\n"
"                             renamed *.discarded.<timestamp> (they can be deleted\n"
"                             later); --purge deletes them together with what\n"
"                             ClusterControl wrote under /etc/openbao. If OpenBao\n"
"                             could not be stopped nothing is moved or deleted. Any\n"
"                             OpenBao node can go, the one the cluster was\n"
"                             bootstrapped on too. The last one is refused, even with\n"
"                             --force, while the controllers read their configuration\n"
"                             from it (revert them with config_storage_revert.sh\n"
"                             first). Requires super admin privileges.\n"
"  --start-openbao            To start the OpenBao service of the registered OpenBao\n"
"                             node given by --nodes (HOST[:PORT]) if stopped, unseal\n"
"                             it and wait until it is a raft standby again. Nothing\n"
"                             to do for a running, unsealed node. Also works while\n"
"                             the secret store cannot be read (e.g. the raft cluster\n"
"                             lost its quorum). Requires super admin privileges.\n"
"  --stop-openbao             To stop the OpenBao service of the registered OpenBao\n"
"                             node given by --nodes (HOST[:PORT]). Refused for the\n"
"                             only OpenBao node, when the raft cluster has no leader\n"
"                             or when it would lose the raft quorum. Requires super\n"
"                             admin privileges.\n"
"  --openbao-mount=MOUNT      The KV v2 mount to create (default: clustercontrol).\n"
"  --openbao-namespace=NAME   The OpenBao namespace to create (default: none).\n"
"  --openbao-package=SPEC     With --use-internal-repos, the exact package spec to\n"
"                             install (e.g. openbao=2.5.4-1). Default: openbao.\n"
"  --openbao-package-path=PATH\n"
"                             Install a package already staged on the target host\n"
"                             instead of downloading one.\n"
"  --openbao-force-reinit     Discard any existing OpenBao storage on the host and\n"
"                             initialise a fresh instance. The previous data\n"
"                             directory is renamed, not deleted, but its secrets\n"
"                             become unreachable. Use only on a scratch instance.\n"
"  --keep-firewall            With --add-openbao: keep the host's firewall and open\n"
"                             the OpenBao ports in it (default: keep_firewall in\n"
"                             s9s.conf, else disable the firewall).\n"
"  --purge                    With --remove-openbao: delete the OpenBao data and\n"
"                             configuration instead of renaming them.\n"
"\n"
"General:\n"
"  --nodes=NODELIST           The nodes for the controller operation.\n"
"  --no-install               Do not install the openbao package; it must already\n"
"                             be present on the host. With --add-services-bundle:\n"
"                             do not install its packages either.\n"
"  --use-internal-repos       Use local repos when installing software.\n"
"  --comment                  To specify the command associated to credential to create.\n"
"  --force                    With --set-max-clusters-capacity: allow a value that drops\n"
"                             currently-owned clusters (a cap below the owned count, or 0 to\n"
"                             go inactive); the pool thread abandons the affected clusters on\n"
"                             its next cycle.\n"
"                             With --remove-controller: also unregister the services\n"
"                             bundle the controller hosts.\n"
"                             With --add-db: proceed even if an existing,\n"
"                             unrelated MySQL installation is detected on the target host\n"
"                             (its data will be overwritten by the join). With --delete-db:\n"
"                             remove the instance from the cluster's metadata even if it\n"
"                             cannot be reached (mirrors mysqlsh's remove_instance(force)).\n"
"                             With --add-services-bundle: Force: reinstall and\n"
"                             reconfigure existing services (cmon-proxy, cmon-ssh,\n"
"                             cmon-events, cmon-cloud). Without it a host that already runs\n"
"                             cmon-proxy is refused, and an existing cmon-ssh,\n"
"                             cmon-events or cmon-cloud is skipped but still\n"
"                             configured. It also accepts a busy or inactive target\n"
"                             and installs the latest packages when the pool's\n"
"                             versions are not available.\n"
"                             With --delete-services-bundle: delete one whose host\n"
"                             cannot be reached (never the last one).\n"
"                             With --remove-openbao: skip the cluster health check\n"
"                             when the OpenBao node is unreachable.\n"
"\n"
"Job related options:\n"
"  --log                      Wait and monitor job messages.\n"
"  --wait                     Wait for job completion.\n"
"\n"
    );
}



/**
 * Reads the command line options in "node" mode.
 */
bool
S9sOptions::readOptionsNode(
        int    argc,
        char  *argv[])
{
    int           c;
    struct option long_options[] =
    {
        // Generic Options
        { "help",             no_argument,       0, OptionHelp            },
        { "debug",            no_argument,       0, OptionDebug           },
        { "verbose",          no_argument,       0, 'v'                   },
        { "version",          no_argument,       0, 'V'                   },
        { "cmon-user",        required_argument, 0, 'u'                   }, 
        { "password",         required_argument, 0, 'p'                   }, 
        { "private-key-file", required_argument, 0, OptionPrivateKeyFile  }, 
        { "controller",       required_argument, 0, 'c'                   },
        { "rpc-tls",          no_argument,       0, OptionRpcTls          },
        { "long",             no_argument,       0, 'l'                   },
        { "print-json",       no_argument,       0, OptionPrintJson       },
        { "print-request",    no_argument,       0, OptionPrintRequest    },
        { "color",            optional_argument, 0, OptionColor           },
        { "config-file",      required_argument, 0,  4                    },
        { "no-header",        no_argument,       0, OptionNoHeader        },
        { "only-ascii",       no_argument,       0, OptionOnlyAscii       },
        { "density",          no_argument,       0, OptionDensity         },
        { "no-header",        no_argument,       0, OptionNoHeader        },

        /*
         * Main Option
         */
        { "change-config",    no_argument,       0, OptionChangeConfig    },
        { "unset-config",     no_argument,       0, OptionUnsetConfig     },
        { "list-config",      no_argument,       0, OptionListConfig      },
        { "list",             no_argument,       0, 'L'                   },
        { "pull-config",      no_argument,       0, OptionPullConfig      },
        { "push-config",      no_argument,       0, OptionPushConfig      },
        { "enable-binary-logging", no_argument,  0, OptionEnableBinaryLogging },
        { "configure-wal",    no_argument,       0, OptionConfigureWal    },
        { "archive-mode",     required_argument, 0, OptionArchiveMode     },
        { "summarize-wal",    required_argument, 0, OptionSummarizeWal    },
        { "inspect",          no_argument,       0, OptionInspect         },
        { "register",         no_argument,       0, OptionRegister        },
        { "restart",          no_argument,       0, OptionRestart         },
        { "reboot",           no_argument,       0, OptionReboot          },
        { "set",              no_argument,       0, OptionSet             },
        { "set-read-only",    no_argument,       0, OptionSetReadOnly     },
        { "set-read-write",   no_argument,       0, OptionSetReadWrite    },
        { "start",            no_argument,       0, OptionStart           },
        { "stat",             no_argument,       0, OptionStat            },
        { "stop",             no_argument,       0, OptionStop            },
        { "unregister",       no_argument,       0, OptionUnregister      },

        // Cluster information
        { "cluster-id",       required_argument, 0, 'i'                   },
        { "cluster-name",     required_argument, 0, 'n'                   },
        { "nodes",            required_argument, 0, OptionNodes           },
        { "batch",            no_argument,       0, OptionBatch           },
        
        // Job Related Options
        { "job-tags",         required_argument, 0, OptionJobTags         },
        { "log",              no_argument,       0, 'G'                   },
        { "recurrence",       required_argument, 0, OptionRecurrence      },
        { "refresh",          no_argument,       0, OptionRefresh         },
        { "schedule",         required_argument, 0, OptionSchedule        },
        { "timeout",          required_argument, 0, OptionTimeout         },
        { "wait",             no_argument,       0, OptionWait            },

        // Special job options.
        { "force",            no_argument,       0, OptionForce           },
        { "bootstrap",        no_argument,       0, OptionBootstrap       },
        { "initial-start",    no_argument,       0, OptionInitialStart    },

        // Node options. 
        { "properties",       required_argument, 0, OptionProperties      },
        { "opt-group",        required_argument, 0, OptionOptGroup        },
        { "opt-name",         required_argument, 0, OptionOptName         },
        { "opt-value",        required_argument, 0, OptionOptValue        }, 
        { "output-dir",       required_argument, 0, OptionOutputDir       },
        { "node-format",      required_argument, 0, OptionNodeFormat      }, 

        // Options for ProxySql.
        { "admin-user",       required_argument, 0, OptionAdminUser       },
        { "admin-password",   required_argument, 0, OptionAdminPassword   },
        { "monitor-user",     required_argument, 0, OptionMonitorUser     },
        { "monitor-password", required_argument, 0, OptionMonitorPassword },
        { "dont-import-accounts", no_argument,   0, OptionDontImportAccounts },

        // Graphs...
        { "graph",            required_argument, 0, OptionGraph           }, 
        { "begin",            required_argument, 0, OptionBegin           },
        { "end",              required_argument, 0, OptionEnd             },
        
        { "master-delay",     required_argument, 0, OptionMasterDelay     },
        { "virtual-ip",          required_argument, 0, OptionVirtualIp     },
        { "eth-interface",       required_argument, 0, OptionEthInterface  },
        { "virtual-router-id",   required_argument, 0, OptionVirtualRouterId },

        { 0, 0, 0, 0 }
    };

    optind = 0;
    //opterr = 0;
    for (;;)
    {
        int option_index = 0;
        c = getopt_long(
                argc, argv, "hvc:t:V", 
                long_options, &option_index);

        if (c == -1)
            break;

        switch (c)
        {
            case OptionHelp:
                // --help
                m_options["help"] = true;
                break;
            
            case OptionDebug:
                // --debug
                m_options["debug"] = true;
                break;

            case 'v':
                // -v, --verbose
                m_options["verbose"] = true;
                break;
            
            case 'V':
                // -V, --version
                m_options["print-version"] = true;
                break;
            
            case 'u':
                // --cmon-user=USERNAME
                m_options["cmon_user"] = optarg;
                break;
            
            case 'p':
                // --password=PASSWORD
                m_options["password"] = optarg;
                break;
            
            case OptionPrivateKeyFile:
                // --private-key-file=FILE
                m_options["private_key_file"] = optarg;
                break;

            case 'c':
                // -c, --controller
                setController(optarg);
                break;

            case 'l':
                // -l, --long
                m_options["long"] = true;
                break;

            case 'L': 
                // --list
                m_options["list"] = true;
                break;

            case OptionStat:
                // --stat
                m_options["stat"] = true;
                break;

            case OptionSet:
                // --set
                m_options["set"]  = true;
                break;

            case OptionSetReadOnly:
                // --set-read-only
                m_options["set_read_only"] = true;
                break;
            
            case OptionSetReadWrite:
                // --set-read-write
                m_options["set_read_write"] = true;
                break;

            case OptionStart:
                // --start
                m_options["start"] = true;
                break;

            case OptionStop:
                // --stop
                m_options["stop"] = true;
                break;

            case OptionRestart:
                // --restart
                m_options["restart"] = true;
                break;

            case OptionReboot:
                // --reboot
                m_options["reboot"] = true;
                break;

            case OptionListConfig:
                // --list-config
                m_options["list_config"] = true;
                break;

            case OptionChangeConfig:
                // --change-config
                m_options["change_config"] = true;
                break;

            case OptionUnsetConfig:
                // --unset-config
                m_options["unset_config"] = true;
                break;

            case OptionEnableBinaryLogging:
                // --enable-binary-logging
                m_options["enable_binary_logging"] = true;
                break;

            case OptionConfigureWal:
                // --configure-wal
                m_options["configure_wal"] = true;
                break;

            case OptionArchiveMode:
                // --archive-mode=MODE
                m_options["archive_mode"] = optarg;
                break;

            case OptionSummarizeWal:
                // --summarize-wal=on|off
                if (S9sString(optarg).toLower() != "on" &&
                    S9sString(optarg).toLower() != "off")
                {
                    PRINT_ERROR(
                            "Invalid value '%s' for --summarize-wal. "
                            "Use 'on' or 'off'.",
                            optarg);
                    m_exitStatus = BadOptions;
                    return false;
                }
                m_options["summarize_wal"] = optarg;
                break;

            case OptionInspect:
                // --inspect
                m_options["inspect"] = true;
                break;

            case OptionPullConfig:
                // --pull-config
                m_options["pull_config"] = true;
                break;

            case OptionPushConfig:
                // --push-config
                m_options["push_config"] = true;
                break;
            
            case OptionRegister:
                // --register
                m_options["register"] = true;
                break;
            
            case OptionUnregister:
                // --unregister
                m_options["unregister"] = true;
                break;

            case 4:
                // --config-file=FILE
                m_options["config-file"] = optarg;
                break;
            
            case OptionWait:
                // --wait
                m_options["wait"] = true;
                break;

            case 'G':
                // -G, --log
                m_options["log"] = true;
                break;
            
            case OptionBatch:
                // --batch
                m_options["batch"] = true;
                break;
            
            case OptionNoHeader:
                // --no-header
                m_options["no_header"] = true;
                break;
            
            case OptionOnlyAscii:
                // --only-ascii
                m_options["only_ascii"] = true;
                break;
            
            case OptionDensity:
                // --density
                m_options["density"] = true;
                break;
           
            case OptionSchedule:
                // --schedule=DATETIME
                m_options["schedule"] = optarg;
                break;
            
            case OptionRecurrence:
                // --recurrence=CRONTABSTRING
                m_options["recurrence"] = optarg;
                break;
            
            case OptionRefresh:
                // --refresh
                m_options["refresh"] = true;
                break;
            
            case OptionJobTags:
                // --job-tags=LIST
                setJobTags(optarg);
                break;

            case OptionTimeout:
                // --timeout=SECONDS
                m_options["timeout"] = optarg;
                break;
            
            case OptionColor:
                // --color=COLOR
                if (optarg)
                    m_options["color"] = optarg;
                else
                    m_options["color"] = "always";
                break;

            case OptionPrintJson:
                // --print-json
                m_options["print_json"] = true;
                break;

            case OptionPrintRequest:
                // --print-request
                m_options["print_request"] = true;
                break;

            case OptionRpcTls:
                // --rpc-tls
                m_options["rpc_tls"] = true;
                break;
            
            case 'i':
                // -i, --cluster-id=ID
                m_options["cluster_id"] = atoi(optarg);
                break;
            
            case 'n':
                // -n, --cluster-name=NAME
                m_options["cluster_name"] = optarg;
                break;

            case OptionProperties:
                // --properties=STRING
                setPropertiesOption(optarg);
                break;
            
            case OptionNodes:
                // --nodes=LIST
                if (!setNodes(optarg))
                    return false;
                break;
            
            case OptionOptGroup:
                // --opt-group=NAME
                m_options["opt_group"] = optarg;
                break;

            case OptionOptName:
                // --opt-name=NAME
                m_options["opt_name"] = optarg;
                break;

            case OptionOptValue:
                // --opt-value=VALUE
                m_options["opt_value"] = optarg;
                break;
           
            case OptionOutputDir:
                // --output-dir=DIRECTORY
                m_options["output_dir"] = optarg;
                break;

            case OptionForce:
                // --force
                m_options["force"] = true;
                break;

            case OptionBootstrap:
                // --bootstrap
                m_options["bootstrap"] = true;
                break;

            case OptionInitialStart:
                // --initial-start
                m_options["initial_start"] = true;
                break;
            
            case OptionNodeFormat:
                // --node-format=VALUE
                m_options["node_format"] = optarg;
                break;

            case OptionGraph:
                // --graph=GRAPH
                m_options["graph"] = optarg;
                break;
            
            case OptionBegin:
                // --begin=DATE
                m_options["begin"] = optarg;
                break;
            
            case OptionEnd:
                // --end=DATE
                m_options["end"] = optarg;
                break;
            
            case OptionVirtualIp:
                // --virtual-ip=IP
                m_options["virtual_ip"] = optarg;
                break;
            
            case OptionEthInterface:
                // --eth-interface=INTERFACE
                m_options["eth_interface"] = optarg;
                break;

            case OptionVirtualRouterId:
                // --virtual-router-id=ID
                if (!setVirtualRouterId(optarg))
                    return false;
                break;

            /*
             * Options for ProxySql / Maxscale
             */
            case OptionAdminUser:
                // --admin-user=USERNAME
                m_options["admin_user"] = optarg;
                break;

            case OptionAdminPassword:
                // --admin-password=USERNAME
                m_options["admin_password"] = optarg;
                break;

            /*
             * Options for ProxySql.
             */
            case OptionMonitorUser:
                // --monitor-user=STRING
                m_options["monitor_user"] = optarg;
                break;

            case OptionMonitorPassword:
                // --monitor-password=STRING
                m_options["monitor_password"] = optarg;
                break;

            /*
             * Options for Maxscale
             */
            case OptionMaxscaleMysqlUser:
                // --maxscale-mysql-user=USERNAME
                m_options["maxscale_mysql_user"] = optarg;
                break;

            case OptionMaxscaleMysqlPassword:
                // --maxscale-mysql-user=USERNAME
                m_options["maxscale_mysql_password"] = optarg;
                break;

            case OptionDontImportAccounts:
                // --dont-import-accounts
                m_options["dont_import_accounts"] = true;
                break;

            case OptionMasterDelay:
                // --master-delay=SECONDS
                m_options["master_delay"] = optarg;
                break;
 

            case '?':
            default:
                S9S_WARNING("Unrecognized command line option.");
                {
                    if (isascii(c)) {
                        m_errorMessage.sprintf("Unknown option '%c'.", c);
                    } else {
                        m_errorMessage.sprintf("Unkown option %d.", c);
                    }
                }
                m_exitStatus = BadOptions;
                return false;
        }
    }
    
    // 
    // The first extra argument is 'node', so we leave that out. We are
    // interested in the others.
    //
    for (int idx = optind + 1; idx < argc; ++idx)
    {
        m_extraArguments << argv[idx];
    }

    return true;
}

/**
 * Reads the command line options in "node" mode.
 */
bool
S9sOptions::readOptionsBackup(
        int    argc,
        char  *argv[])
{
    int           c;
    // clang-format off
    struct option long_options[] =
    {
        // Generic Options
        { "cmon-user",        required_argument, 0, 'u'                   }, 
        { "color",            optional_argument, 0, OptionColor           },
        { "config-file",      required_argument, 0, OptionConfigFile      },
        { "controller",       required_argument, 0, 'c'                   },
        { "date-format",      required_argument, 0, OptionDateFormat      },
        { "debug",            no_argument,       0, OptionDebug           },
        { "dry",              no_argument,       0, OptionDry             },
        { "help",             no_argument,       0, OptionHelp            },
        { "human-readable",   no_argument,       0, 'h'                   },
        { "long",             no_argument,       0, 'l'                   },
        { "password",         required_argument, 0, 'p'                   }, 
        { "print-json",       no_argument,       0, OptionPrintJson       },
        { "print-request",    no_argument,       0, OptionPrintRequest    },
        { "private-key-file", required_argument, 0, OptionPrivateKeyFile  }, 
        { "rpc-tls",          no_argument,       0, OptionRpcTls          },
        { "time-style",       required_argument, 0, OptionTimeStyle       },
        { "verbose",          no_argument,       0, 'v'                   },
        { "version",          no_argument,       0, 'V'                   },

        // Main Option
        { "create",           no_argument,       0, OptionCreate          },
        { "create-schedule",  no_argument,       0, OptionCreateSchedule  },
        { "delete",           no_argument,       0, OptionDelete          },
        { "delete-old",       no_argument,       0, OptionDeleteOld       },
        { "delete-all",       no_argument,       0, OptionDeleteAll       },
        { "db-cluster-id",    required_argument, 0, OptionDbClusterId     },
        { "force",            no_argument,       0, OptionForce           },
        { "forced",           no_argument,       0, OptionForce           },
        { "list-databases",   no_argument,       0, OptionListDatabases   },
        { "list-files",       no_argument,       0, OptionListFiles       },
        { "list-binlog-backups", no_argument,    0, OptionListBinlogBackups },
        { "list",             no_argument,       0, 'L'                   },
        { "list-schedules",   no_argument,       0, OptionListSchedules   },
        { "delete-schedules", no_argument,       0, OptionDeleteSchedules },
        { "restore-cluster-info", no_argument,   0, OptionRestoreCluster  },
        { "restore-controller", no_argument,     0, OptionRestoreController },
        { "restore",          no_argument,       0, OptionRestore         },
        { "save-cluster-info", no_argument,      0, OptionSaveCluster     },
        { "save-controller",  no_argument,       0, OptionSaveController  },
        { "verify",           no_argument,       0, OptionVerify          },
        { "create-snapshot-repository", no_argument, 0, OptionCreateSnaphotRepository},
        { "list-snapshot-repository",   no_argument, 0, OptionListSnaphotRepository},
        { "delete-snapshot-repository", no_argument, 0, OptionDeleteSnaphotRepository},
        { "list-pgbackrest-repositories", no_argument, 0, OptionListPgBackRestRepositories},

        // Job Related Options
        { "wait",             no_argument,       0, OptionWait            },
        { "log",              no_argument,       0, 'G'                   },
        { "batch",            no_argument,       0, OptionBatch           },
        { "no-header",        no_argument,       0, OptionNoHeader        },
        { "job-tags",         required_argument, 0, OptionJobTags         },
        { "job-id",           required_argument, 0, OptionJobId           },

        // Cluster information
        { "cluster-id",       required_argument, 0, 'i'                   },
        { "cluster-name",     required_argument, 0, 'n'                   },
        { "backup-id",        required_argument, 0, OptionBackupId        },
        { "backup-list",      required_argument, 0, OptionBackupIdList    },
        { "nodes",            required_argument, 0, OptionNodes           },
        { "schedule",         required_argument, 0, OptionSchedule        },
        { "recurrence",       required_argument, 0, OptionRecurrence      },
        { "timeout",          required_argument, 0, OptionTimeout         },

        // Backup info
        { "backup-datadir",   no_argument,       0, OptionBackupDatadir   },
        { "backup-directory", required_argument, 0, OptionBackupDirectory },
        { "backup-format",    required_argument, 0, OptionBackupFormat    }, 
        { "backup-method",    required_argument, 0, OptionBackupMethod    },
        { "backup-path",      required_argument, 0, OptionBackupPath      },
        { "backup-password",  required_argument, 0, OptionBackupPassword  },
        { "backup-repo",      required_argument, 0, OptionBackupRepo      },
        { "backup-retention", required_argument, 0, OptionBackupRetention },
        { "backup-source-address", required_argument, 0, OptionBackupSourceAddress},
        { "backup-user",      required_argument, 0, OptionBackupUser      },
        { "cloud-retention",  required_argument, 0, OptionCloudRetention  },
        { "databases",        required_argument, 0, OptionDatabases       },
        { "exclude-tables",   required_argument, 0, OptionExcludeTables   },
        { "include-tables",   required_argument, 0, OptionIncludeTables   },
        { "schemas",          required_argument, 0, OptionIncludeSchemas  },
        { "exclude-schemas",  required_argument, 0, OptionExcludeSchemas  },
        { "schema-only",      no_argument,       0, OptionSchemaOnly      },
        { "data-only",        no_argument,       0, OptionDataOnly        },
        { "no-owner",         no_argument,       0, OptionNoOwner         },
        { "no-privileges",    no_argument,       0, OptionNoPrivileges    },
        { "encrypt-backup",   no_argument,       0, OptionBackupEncryption },
        { "full-path",        no_argument,       0, OptionFullPath        },
        { "memory",           required_argument, 0, OptionMemory          },
        { "compression-level",required_argument, 0, OptionCompressionLevel},
        { "no-compression",   no_argument,       0, OptionNoCompression   },
        { "on-controller",    no_argument,       0, OptionOnController    },
        { "on-node",          no_argument,       0, OptionOnNode          },
        { "parallellism",     required_argument, 0, OptionParallellism    },
        { "compression-threads", required_argument, 0, OptionCompressionThreads },
        { "pitr-compatible",  no_argument,       0, OptionPitrCompatible  },
        { "safety-copies",    required_argument, 0, OptionSafetyCopies    },
        { "temp-dir-path",    required_argument, 0, OptionTempDirPath     },
        { "keep-temp-dir",    no_argument,       0, OptionKeepTempDir     },
        { "datadir",          required_argument, 0, OptionDataDir         },
        { "subdirectory",     required_argument, 0, OptionSubDirectory    },
        { "snapshot-repository", required_argument, 0, OptionSnapshotRepo },
        { "snapshot-repo-type",required_argument,0, OptionSnapshotRepoType},
        { "snapshot-location",required_argument, 0, OptionSnapshotLocation},
        { "storage-host",     required_argument, 0, OptionStorageHost     },
        { "credential-id",    required_argument, 0, OptionCredentialId    },
        { "s3-bucket",        required_argument, 0, OptionS3Bucket        },
        { "s3-region",        required_argument, 0, OptionS3Region        },
        { "cloud-only",       no_argument,       0, OptionOnlyCloud       },
        { "delete-after-upload", no_argument,    0, OptionDeleteAfterUpload},
        { "cloud-provider",   required_argument, 0, OptionCloudProvider   },
        { "restart-nodes",    optional_argument, 0, OptionRestartNodes    },
        { "allow-downtime",   no_argument,       0, OptionAllowDowntime   },
        { "test-server",      required_argument, 0, OptionTestServer      },
        { "title",            required_argument, 0, OptionTitle           },
        { "to-individual-files", no_argument,    0, OptionIndividualFiles },
        { "use-pigz",         no_argument,       0, OptionUsePigz         },
        { "no-install",       no_argument,       0, OptionNoInstall       },
        { "no-terminate",     no_argument,       0, OptionNoTerminate     },
        { "pitr-stop-time",   required_argument, 0, OptionPitrStopTime    },
        { "elastic-upgrade-backup", no_argument, 0, OptionElasticUpgradeBackup },
        { "elastic-restore-indices", required_argument, 0, OptionElasticRestoreIndices },
        { "elastic-restore-rename-pattern", required_argument, 0, OptionElasticRestoreRenamePattern },
        { "elastic-restore-rename-replacement", required_argument, 0, OptionElasticRestoreRenameReplacement },
        { "elastic-restore-cluster-state", no_argument, 0, OptionElasticRestoreClusterState },
        { "elastic-restore-feature-states", required_argument, 0, OptionElasticRestoreFeatureStates },
        { "elastic-restore-full-cluster", no_argument, 0, OptionElasticRestoreFullCluster },
        { "elastic-restore-timeout-minutes", required_argument, 0, OptionElasticRestoreTimeoutMinutes },
        { "cluster-decryption-key", required_argument, 0, OptionClusterDecryptionKey},
        { "db-admin-passwd",  required_argument, 0, OptionDbAdminPassword },
        { "db-admin",         required_argument, 0, OptionDbAdmin         },

        // For save cluster and restore cluster...
        { "output-file",      required_argument, 0, OptionOutputFile      },
        { "input-file",       required_argument, 0, OptionInputFile       },
        
        { 0, 0, 0, 0 }
    };
    // clang-format on

    optind = 0;
    //opterr = 0;
    for (;;)
    {
        int option_index = 0;
        c = getopt_long(
                argc, argv, "hvc:t:V", 
                long_options, &option_index);

        if (c == -1)
            break;

        switch (c)
        {
            case OptionHelp:
                // --help
                m_options["help"] = true;
                break;
            
            case OptionDebug:
                // --debug
                m_options["debug"] = true;
                break;
            
            case OptionDry:
                // --dry
                m_options["dry"] = true;
                break;

            case 'v':
                // -v, --verbose
                m_options["verbose"] = true;
                break;
            
            case 'V':
                // -V, --version
                m_options["print-version"] = true;
                break;
            
            case 'u':
                // --cmon-user=USERNAME
                m_options["cmon_user"] = optarg;
                break;
            
            case 'p':
                // --password=PASSWORD
                m_options["password"] = optarg;
                break;
            
            case OptionPrivateKeyFile:
                // --private-key-file=FILE
                m_options["private_key_file"] = optarg;
                break;

            case 'c':
                // -c, --controller
                setController(optarg);
                break;

            case 'l':
                // -l, --long
                m_options["long"] = true;
                break;

            case 'L': 
                // --list
                m_options["list"] = true;
                break;

            case OptionListFiles:
                // --list-files
                m_options["list_files"] = true;
                break;

            case OptionListBinlogBackups:
                // --list-binlog-backups
                m_options["list_binlog_backups"] = true;
                break;

            case OptionListSchedules:
                // --list-schedules
                m_options["list_schedules"] = true;
                break;

            case OptionDeleteSchedules:
                // --delete-schedules
                m_options["delete_schedules"] = true;
                break;

            case OptionJobId:
                // --job-id=ID
                m_options["job_id"] = atoi(optarg);
                break;
            
            case OptionListDatabases:
                // --list-databases
                m_options["list_databases"] = true;
                break;
            
            case OptionWait:
                // --wait
                m_options["wait"] = true;
                break;

            case OptionJobTags:
                // --job-tags=LIST
                setJobTags(optarg);
                break;

            case 'G':
                // -G, --log
                m_options["log"] = true;
                break;
            
            case OptionBatch:
                // --batch
                m_options["batch"] = true;
                break;
            
            case OptionNoHeader:
                // --no-header
                m_options["no_header"] = true;
                break;
            
            case OptionCreate:
                // --create
                m_options["create"] = true;
                break;

            case OptionCreateSchedule:
                // --create-schedule
                m_options["create_schedule"] = true;
                break;
 
            case OptionRestoreCluster:
                // --restore-cluster-info
                m_options["restore_cluster"] = true;
                break;
            
            case OptionRestoreController:
                // --restore-controller
                m_options["restore_controller"] = true;
                break;

            case OptionRestore:
                // --restore
                m_options["restore"] = true;
                break;
            
            case OptionSaveCluster:
                // --save-cluster-info
                m_options["save_cluster"] = true;
                break;
            
            case OptionSaveController:
                // --save-controller
                m_options["save_controller"] = true;
                break;
            
            case OptionVerify:
                // --verify
                m_options["verify"] = true;
                break;
            
            case OptionDelete:
                // --delete
                m_options["delete"] = true;
                break;
            
            case OptionDeleteOld:
                // --delete-old
                m_options["delete_old"] = true;
                break;

            case OptionDeleteAll:
                // --delete-all
                m_options["delete_all_backups"] = true;
                break;

            case OptionDbClusterId:
                // --db-cluster-id=ID
                m_options["db_cluster_id"] = optarg;
                break;

            case OptionForce:
                // --force
                m_options["force"] = true;
                break;


            case OptionConfigFile:
                // --config-file=FILE
                m_options["config-file"] = optarg;
                break;
            
            case OptionDateFormat:
                // --date-format=FORMAT
                m_options["date_format"] = optarg;
                break;
            
            case OptionColor:
                // --color=COLOR
                if (optarg)
                    m_options["color"] = optarg;
                else
                    m_options["color"] = "always";
                break;

            case 'h':
                // -h, --human-readable
                m_options["human_readable"] = true;
                break;

            case OptionTimeStyle:
                m_options["time_style"] = optarg;
                break;

            case OptionPrintJson:
                // --print-json
                m_options["print_json"] = true;
                break;

            case OptionPrintRequest:
                // --print-request
                m_options["print_request"] = true;
                break;

            case OptionRpcTls:
                // --rpc-tls
                m_options["rpc_tls"] = true;
                break;
            
            case 'i':
                // -i, --cluster-id=ID
                m_options["cluster_id"] = atoi(optarg);
                m_options["cluster_id_argument"] = optarg;
                break;
            
            case 'n':
                // -n, --cluster-name=NAME
                m_options["cluster_name"] = optarg;
                break;
 
            case OptionNodes:
                // --nodes=LIST
                if (!setNodes(optarg))
                    return false;
                break;

            case OptionSchedule:
                // --schedule=DATETIME
                m_options["schedule"] = optarg;
                break;
            
            case OptionRecurrence:
                // --recurrence=CRONTABSTRING
                m_options["recurrence"] = optarg;
                break;
            
            case OptionTimeout:
                // --timeout=SECONDS
                m_options["timeout"] = optarg;
                break;

            case OptionBackupId:
                // --backup-id=BACKUPID
                m_options["backup_id"] = atoi(optarg);
                break;
           
            case OptionBackupIdList:
                // --backup-list="ID1, ID2, ID3"
                m_options["backup_id_list"] = optarg;
                break;

            case OptionBackupDatadir:
                // --backup-datadir
                m_options["backup_datadir"] = true;
                break;

            case OptionBackupMethod:
                // --backup-method=METHOD
                m_options["backup_method"] = optarg;
                break;

            case OptionBackupPath:
                // --backup-path=PATH
                m_options["backup_path"] = optarg;
                break;

            case OptionBackupSourceAddress:
                // --backup-source-address=192.168.1.12
                m_options["backup_source_address"] = optarg;
                break;


            case OptionBackupDirectory:
                // --backup-directory=DIRECTORY
                m_options["backup_directory"] = optarg;
                break;

            case OptionBackupRetention:
                // --backup-retention=DAYS
                setBackupRetention(optarg);
                break;

            case OptionBackupRepo:
                // --backup-repo=N  (pgBackRest target repository index)
                m_options["backup_repo"] = optarg;
                break;

            case OptionCloudRetention:
                // --cloud-retention=DAYS
                setCloudRetention(optarg);
                break;

            case OptionSafetyCopies:
                // --safety-copies=N
                setSafetyCopies(optarg);
                break;

            case OptionBackupUser:
                // --backup-user=USERNAME
                m_options["backup_user"] = optarg;
                break;

            case OptionBackupPassword:
                // --backup-password=PASSWD
                m_options["backup_password"] = optarg;
                break;

            case OptionBackupEncryption:
                // --encrypt-backup
                m_options["encrypt_backup"] = true;
                break;
                
            case OptionNoCompression:
                // --no-compression
                m_options["no_compression"] = true;
                break;

            case OptionCompressionLevel:
                // --compression-level
                m_options["compression_level"] = optarg;
                break;


            case OptionUsePigz:
                // --use-pigz
                m_options["use_pigz"] = true;
                break;
            
            case OptionNoInstall:
                // --no-install
                m_options["no_install"] = true;
                break;
            
            case OptionNoTerminate:
                // --no-terminate
                m_options["no_terminate"] = true;
                break;

            case OptionOnNode:
                // --on-node
                m_options["on_node"] = true;
                break;

            case OptionOnController:
                // --on-controller
                m_options["on_controller"] = true;
                break;

            case OptionDatabases:
                // --databases=LIST
                m_options["databases"] = optarg;
                break;

            case OptionExcludeTables:
                // --exclude-tables=TABLES_LIST
                m_options["exclude_tables"] = optarg;
                break;

            case OptionIncludeTables:
                // --include-tables=TABLES_LIST
                m_options["include_tables"] = optarg;
                break;

            case OptionIncludeSchemas:
                // --schemas=LIST
                m_options["include_schemas"] = optarg;
                break;

            case OptionExcludeSchemas:
                // --exclude-schemas=LIST
                m_options["exclude_schemas"] = optarg;
                break;

            case OptionSchemaOnly:
                // --schema-only
                m_options["schema_only"] = true;
                break;

            case OptionDataOnly:
                // --data-only
                m_options["data_only"] = true;
                break;

            case OptionNoOwner:
                // --no-owner
                m_options["no_owner"] = true;
                break;

            case OptionNoPrivileges:
                // --no-privileges
                m_options["no_privileges"] = true;
                break;

            case OptionParallellism:
                // --parallellism=N
                if (!setParallellism(optarg))
                    return false;

                break;

            case OptionCompressionThreads:
                // --compression-threads
                if (!setCompressionThreads(optarg))
                    return false;

                break;

            case OptionPitrCompatible:
                // --pitr-compatible
                m_options["pitr_compatible"] = true;
                break;

            case OptionKeepTempDir:
                // --keep-temp-dir
                m_options["keep_temp_dir"] = true;
                break;

            case OptionTempDirPath:
                // --temp-dir-path
                m_options["temp_dir_path"] = optarg;
                break;

            case OptionDataDir:
                // --datadir=DIRECTORY
                m_options["datadir"] = optarg;
                break;

            case OptionSnapshotRepo:
                // --snapshot-repository=NAME
                m_options["snapshot_repository"] = optarg;
                break;

            case OptionSnapshotRepoType:
                // --snapshot-repo-type=TYPE
                m_options["snapshot_repository_type"] = optarg;
                break;

            case OptionSnapshotLocation:
                // --snapshot-location=PATH
                m_options["snapshot_location"] = optarg;
                break;

            case OptionStorageHost:
                // --storage-host=NAME
                m_options["storage_host"] = optarg;
                break;


            case OptionCreateSnaphotRepository:
                // --create-snapshot-repository
                m_options["create_snapshot_repository"] = true;
                break;

            case OptionListSnaphotRepository:
                // --list-snapshot-repository
                m_options["list_snapshot_repositories"] = true;
                break;

            case OptionDeleteSnaphotRepository:
                // --delete-snapshot-repository
                m_options["delete_snapshot_repository"] = true;
                break;

            case OptionListPgBackRestRepositories:
                // --list-pgbackrest-repositories
                m_options["list_pgbackrest_repositories"] = true;
                break;

            case OptionCredentialId:
                // --credential-id=ID
                m_options["credential_id"] = optarg;
                break;

            case OptionCredentialName:
                // --credential-name=CREDENTIAL_NAME
                m_options["credential_name"] = optarg;
                break;

            case OptionS3Bucket:
                // --s3-bucket=NAME
                m_options["s3_bucket"] = optarg;
                break;

            case OptionS3Region:
                // --s3-region=STRING
                m_options["s3_region"] = optarg;
                break;

            case OptionOnlyCloud:
                // --cloud-only
                m_options["cloud_only"] = true;
                break;

            case OptionDeleteAfterUpload:
                // --delete-after-upload
                m_options["delete_after_upload"] = true;
                break;


            case OptionCloudProvider:
                // --cloud-provider
                m_options["cloud_provider"] = optarg;
                break;

            case OptionRestartNodes:
                // --restart-nodes=host1,host2
                m_options["restart_nodes"]
                        = S9sString(optarg ? optarg : "").split(", ");
                break;

            case OptionAllowDowntime:
                // --allow-downtime
                m_options["allow_downtime"] = true;
                break;

            case OptionSubDirectory:
                // --subdirectory=PATTERN
                m_options["subdirectory"] = optarg;
                break;

            case OptionFullPath:
                // --full-path
                m_options["full_path"] = true;
                break;

            case OptionMemory:
                // --memory=1024
                m_options["memory"] = optarg;
                break;

            case OptionBackupFormat:
                // --backup-format=VALUE
                m_options["backup_format"] = optarg;
                break;
            
            case OptionTitle:
                // --title=TITLE
                m_options["title"] = optarg;
                break;

            case OptionIndividualFiles:
                // --to-individual-files
                m_options["to_individual_files"] = true;
                break;

            case OptionTestServer:
                // --test-server=HOSTNAME
                m_options["test_server"] = optarg;
                break;
            
            case OptionOutputFile:
                // --output-file=FILE
                m_options["output_file"] = optarg;
                break;
            
            case OptionInputFile:
                // --input-file=FILE
                m_options["input_file"] = optarg;
                break;

            case OptionPitrStopTime:
                // --pitr-stop-time="2020-07-14T14:27:04"
                m_options["pitr_stop_time"] = optarg;
                break;

            case OptionElasticUpgradeBackup:
                if (S9sString(argv[optind - 1]) != "--elastic-upgrade-backup")
                {
                    m_errorMessage
                            = "Use the full --elastic-upgrade-backup option.";
                    m_exitStatus = BadOptions;
                    return false;
                }
                m_options["elastic_upgrade_backup"] = true;
                break;

            case OptionElasticRestoreIndices:
                // --elastic-restore-indices="logs-*,metrics"
                // Index names hold no comma or space, both separate them.
                m_options["elastic_restore_indices"] =
                    S9sString(optarg).split(", ");
                break;

            case OptionElasticRestoreRenamePattern:
                // --elastic-restore-rename-pattern="(.+)"
                m_options["elastic_restore_rename_pattern"] = optarg;
                break;

            case OptionElasticRestoreRenameReplacement:
                // --elastic-restore-rename-replacement="restored_$1"
                m_options["elastic_restore_rename_replacement"] = optarg;
                break;

            case OptionElasticRestoreClusterState:
                // --elastic-restore-cluster-state
                m_options["elastic_restore_cluster_state"] = true;
                break;

            case OptionElasticRestoreFeatureStates:
                // --elastic-restore-feature-states="security,kibana"
                m_options["elastic_restore_feature_states"] =
                    S9sString(optarg).split(", ");
                break;

            case OptionElasticRestoreFullCluster:
                // --elastic-restore-full-cluster
                m_options["elastic_restore_full_cluster"] = true;
                break;

            case OptionElasticRestoreTimeoutMinutes:
                // --elastic-restore-timeout-minutes=1440
                m_options["elastic_restore_timeout_minutes"] = optarg;
                break;

            case OptionClusterDecryptionKey:
                // --cluster-decryption-key=12
                m_options["cluster_decryption_key"] = atoi(optarg);
                break;

            case OptionDbAdmin:
                // --db-admin=USERNAME
                m_options["db_admin_user_name"] = optarg;
                break;

            case OptionDbAdminPassword:
                // --db-admin-passwd=PASSWD
                m_options["db_admin_password"] = optarg;
                break;

            case '?':
            default:
                S9S_WARNING("Unrecognized command line option.");
                {
                    if (isascii(c)) {
                        m_errorMessage.sprintf("Unknown option '%c'.", c);
                    } else {
                        m_errorMessage.sprintf("Unkown option %d.", c);
                    }
                }
                m_exitStatus = BadOptions;
                return false;
        }
    }
    
    // 
    // The first extra argument is 'backup', so we leave that out.
    //
    for (int idx = optind + 1; idx < argc; ++idx)
    {
        //S9S_WARNING("argv[%3d] = %s", idx, argv[idx]);
        m_extraArguments << argv[idx];
    }

    return true;

}

/**
 * \returns True if the command line options seem to be ok.
 */
bool
S9sOptions::checkOptionsLog()
{
    int countOptions = 0;

    if (isHelpRequested())
        return true;

    /*
     * Checking if multiple operations are requested.
     */
    if (isListRequested())
        countOptions++;
    
    if (isCreateRequested())
        countOptions++;

    if (countOptions > 1)
    {
        m_errorMessage = 
            "The --list and --create "
            "options are mutually exclusive.";

        m_exitStatus = BadOptions;

        return false;
    } else if (countOptions == 0)
    {
        m_errorMessage = 
            "One of the --list and --create options is mandatory.";

        m_exitStatus = BadOptions;

        return false;
    }

    return true;
}

/**
 * \returns True if the command line options seem to be ok.
 */
bool
S9sOptions::checkOptionsEvent()
{
    int countOptions = 0;

    if (isHelpRequested())
        return true;

    /*
     * Checking if multiple operations are requested.
     */
    if (isListRequested())
        countOptions++;
    
    if (isWatchRequested())
        countOptions++;
    
    if (countOptions > 1)
    {
        m_errorMessage = 
            "The --list and --create "
            "options are mutually exclusive.";

        m_exitStatus = BadOptions;

        return false;
    } else if (countOptions == 0)
    {
        m_errorMessage = 
            "One of the --list and --create options is mandatory.";

        m_exitStatus = BadOptions;

        return false;
    }

    return true;
}

/**
 * \returns True if the command line options seem to be ok.
 */
bool
S9sOptions::checkOptionsAlarm()
{
    int countOptions = 0;

    if (isHelpRequested())
        return true;

    /*
     * Checking if multiple operations are requested.
     */
    if (isListRequested())
        countOptions++;

    if (isListHistoryRequested())
        countOptions++;

    if (isDeleteRequested())
        countOptions++;
    
    if (isStatRequested())
        countOptions++;
    
    if (countOptions > 1)
    {
        m_errorMessage = "The main options are mutually exclusive.";
        m_exitStatus = BadOptions;
        return false;
    } else if (countOptions == 0)
    {
        m_errorMessage = "One of the main options is mandatory.";
        m_exitStatus = BadOptions;
        return false;
    }

    /*
     * Only the history pages. The other operations answer with everything the
     * controller has, so accepting --limit there and ignoring it reads as a
     * page that happens to hold the lot.
     */
    if (!isListHistoryRequested() &&
        (m_options.contains("limit") || m_options.contains("offset")))
    {
        m_errorMessage =
            "The --limit and --offset options are only supported together "
            "with --list-history.";
        m_exitStatus = BadOptions;
        return false;
    }

    return true;
}

/**
 * \returns True if the command line options seem to be ok.
 */
bool
S9sOptions::checkOptionsReport()
{
    int countOptions = 0;

    if (isHelpRequested())
        return true;

    /*
     * Checking if multiple operations are requested.
     */
    if (isListRequested())
        countOptions++;
    
    if (isDeleteRequested())
        countOptions++;
    
    if (isCreateRequested())
        countOptions++;
    
    if (isCatRequested())
        countOptions++;
    
    if (isListTemplatesRequested())
        countOptions++;
    
    if (countOptions > 1)
    {
        m_errorMessage = "The main options are mutually exclusive.";
        m_exitStatus = BadOptions;
        return false;
    } else if (countOptions == 0)
    {
        m_errorMessage = "One of the main options is mandatory.";
        m_exitStatus = BadOptions;
        return false;
    }

    return true;
}

/**
 * \returns True if the command line options seem to be ok.
 */
bool
S9sOptions::checkOptionsReplication()
{
    int countOptions = 0;

    if (isHelpRequested())
        return true;

    /*
     * Checking if multiple operations are requested.
     */
    if (isListRequested())
        countOptions++;
    
    if (isPromoteSlaveRequested())
        countOptions++;
    
    if (isStageRequested())
        countOptions++;

    if (isToggleSyncRequested())
        countOptions++;
    
    if (isStartRequested())
        countOptions++;
    
    if (isStopRequested())
        countOptions++;
    
    if (isFailoverRequested())
        countOptions++;

    if (isResetRequested())
        countOptions++;
    
    if (countOptions > 1)
    {
        m_errorMessage = "The main options are mutually exclusive.";
        m_exitStatus = BadOptions;
        return false;
    } else if (countOptions == 0)
    {
        m_errorMessage = "One of the main options is mandatory.";
        m_exitStatus = BadOptions;
        return false;
    }

    return true;
}

/**
 * Reads the command line options in "log" mode.
 */
bool
S9sOptions::readOptionsLog(
        int    argc,
        char  *argv[])
{
    int           c;
    struct option long_options[] =
    {
        // Generic Options
        { "help",             no_argument,       0, OptionHelp            },
        { "debug",            no_argument,       0, OptionDebug           },
        { "warning",          no_argument,       0, OptionWarning         },
        { "verbose",          no_argument,       0, 'v'                   },
        { "version",          no_argument,       0, 'V'                   },
        { "cmon-user",        required_argument, 0, 'u'                   }, 
        { "password",         required_argument, 0, 'p'                   }, 
        { "private-key-file", required_argument, 0, OptionPrivateKeyFile  }, 
        { "controller",       required_argument, 0, 'c'                   },
        { "rpc-tls",          no_argument,       0, OptionRpcTls          },
        { "long",             no_argument,       0, 'l'                   },
        { "print-json",       no_argument,       0, OptionPrintJson       },
        { "print-request",    no_argument,       0, OptionPrintRequest    },
        { "color",            optional_argument, 0, OptionColor           },
        { "config-file",      required_argument, 0,  4                    },
        { "no-header",        no_argument,       0, OptionNoHeader        },

        // Main Option
        { "list",             no_argument,       0, 'L'                   },

        // Cluster information
        { "cluster-id",       required_argument, 0, 'i'                   },
        { "cluster-name",     required_argument, 0, 'n'                   },
        { "nodes",            required_argument, 0, OptionNodes           },
        
        // Job Related Options
        { "wait",             no_argument,       0, OptionWait            },
        { "log",              no_argument,       0, 'G'                   },
        { "batch",            no_argument,       0, OptionBatch           },
        { "no-header",        no_argument,       0, OptionNoHeader        },

        // Log Options 
        { "from",             required_argument, 0, OptionFrom            },
        { "limit",            required_argument, 0, OptionLimit           },
        { "log-format-file",  required_argument, 0, OptionLogFormatFile   },
        { "log-format",       required_argument, 0, OptionLogFormat       },
        { "message-id",       required_argument, 0, OptionMessageId       },
        { "offset",           required_argument, 0, OptionOffset          },
        { "until",            required_argument, 0, OptionUntil           },

        { 0, 0, 0, 0 }
    };

    optind = 0;
    //opterr = 0;
    for (;;)
    {
        int option_index = 0;
        c = getopt_long(
                argc, argv, "hvc:t:V", 
                long_options, &option_index);

        if (c == -1)
            break;

        switch (c)
        {
            case OptionHelp:
                // --help
                m_options["help"] = true;
                break;
            
            case OptionDebug:
                // --debug
                m_options["debug"] = true;
                break;
            
            case OptionWarning:
                // --warning
                m_options["warning"] = true;
                break;

            case 'v':
                // -v, --verbose
                m_options["verbose"] = true;
                break;
            
            case 'V':
                // -V, --version
                m_options["print-version"] = true;
                break;
            
            case 'u':
                // --cmon-user=USERNAME
                m_options["cmon_user"] = optarg;
                break;
            
            case 'p':
                // --password=PASSWORD
                m_options["password"] = optarg;
                break;
            
            case OptionPrivateKeyFile:
                // --private-key-file=FILE
                m_options["private_key_file"] = optarg;
                break;

            case 'c':
                // -c, --controller
                setController(optarg);
                break;

            case 'l':
                // -l, --long
                m_options["long"] = true;
                break;

            case 'L': 
                // --list
                m_options["list"] = true;
                break;

            case 4:
                // --config-file=FILE
                m_options["config-file"] = optarg;
                break;
            
            case OptionWait:
                // --wait
                m_options["wait"] = true;
                break;

            case OptionBatch:
                // --batch
                m_options["batch"] = true;
                break;
            
            case OptionNoHeader:
                // --no-header
                m_options["no_header"] = true;
                break;
           
            case OptionColor:
                // --color=COLOR
                if (optarg)
                    m_options["color"] = optarg;
                else
                    m_options["color"] = "always";
                break;

            case OptionPrintJson:
                // --print-json
                m_options["print_json"] = true;
                break;

            case OptionPrintRequest:
                // --print-request
                m_options["print_request"] = true;
                break;

            case OptionRpcTls:
                // --rpc-tls
                m_options["rpc_tls"] = true;
                break;
            
            case 'i':
                // -i, --cluster-id=ID
                m_options["cluster_id"] = atoi(optarg);
                break;
            
            case 'n':
                // -n, --cluster-name=NAME
                m_options["cluster_name"] = optarg;
                break;

            case OptionFrom:
                // --from=DATE&TIME
                m_options["from"] = optarg;
                break;
            
            case OptionUntil:
                // --until=DATE&TIME
                m_options["until"] = optarg;
                break;
            
            case OptionLimit:
                // --limit=NUMBER
                m_options["limit"] = optarg;
                break;
            
            case OptionOffset:
                // --offset=NUMBER
                m_options["offset"] = optarg;
                break;
            
            case OptionLogFormatFile:
                // --log-format-file=FORMAT
                m_options["log_format_file"] = optarg;
                break;
            
            case OptionLogFormat:
                // --log-format=FORMAT
                m_options["log_format"] = optarg;
                break;
            
            case OptionMessageId:
                // --message-id=ID
                m_options["message_id"] = optarg;
                break;
            
            case '?':
            default:
                S9S_WARNING("Unrecognized command line option.");
                {
                    if (isascii(c)) {
                        m_errorMessage.sprintf("Unknown option '%c'.", c);
                    } else {
                        m_errorMessage.sprintf("Unkown option %d.", c);
                    }
                }
                m_exitStatus = BadOptions;
                return false;
        }
    }
    
    // 
    // The first extra argument is 'node', so we leave that out. We are
    // interested in the others.
    //
    for (int idx = optind + 1; idx < argc; ++idx)
    {
        m_extraArguments << argv[idx];
    }

    return true;
}

/**
 * Reads the command line options in "event" mode.
 */
bool
S9sOptions::readOptionsEvent(
        int    argc,
        char  *argv[])
{
    int           c;
    struct option long_options[] =
    {
        // Generic Options
        { "help",             no_argument,       0, OptionHelp            },
        { "debug",            no_argument,       0, OptionDebug           },
        { "verbose",          no_argument,       0, 'v'                   },
        { "version",          no_argument,       0, 'V'                   },
        { "cmon-user",        required_argument, 0, 'u'                   }, 
        { "password",         required_argument, 0, 'p'                   }, 
        { "private-key-file", required_argument, 0, OptionPrivateKeyFile  }, 
        { "controller",       required_argument, 0, 'c'                   },
        { "rpc-tls",          no_argument,       0, OptionRpcTls          },
        { "long",             no_argument,       0, 'l'                   },
        { "print-json",       no_argument,       0, OptionPrintJson       },
        { "print-request",    no_argument,       0, OptionPrintRequest    },
        { "color",            optional_argument, 0, OptionColor           },
        { "config-file",      required_argument, 0,  4                    },
        { "no-header",        no_argument,       0, OptionNoHeader        },
        { "human-readable",   no_argument,       0, 'h'                   },

        // Main Option
        { "list",             no_argument,       0, 'L'                   },
        { "watch",            no_argument,       0, OptionWatch           },

        // Cluster information
        { "cluster-id",       required_argument, 0, 'i'                   },
        { "cluster-name",     required_argument, 0, 'n'                   },
        { "nodes",            required_argument, 0, OptionNodes           },
        { "output-file",      required_argument, 0, OptionOutputFile      },
        { "input-file",       required_argument, 0, OptionInputFile       },
        
        { "batch",            no_argument,       0, OptionBatch           },
        { "no-header",        no_argument,       0, OptionNoHeader        },

        { "with-event-cluster",  no_argument,    0, OptionEventCluster     },
        { "with-event-job",   no_argument,       0, OptionEventJob         },
        { "with-event-host",  no_argument,       0, OptionEventHost        },
        { "with-event-maintenance",  no_argument,0, OptionEventMaintenance },
        { "with-event-alarm", no_argument,       0, OptionEventAlarm       },
        { "with-event-file",  no_argument,       0, OptionEventFile        },
        { "with-event-debug", no_argument,       0, OptionEventDebug       },
        { "with-event-log",   no_argument,       0, OptionEventLog         },
        
        { "with-no-name-events", no_argument,     0, OptionWithNoName       },
        { "with-created-events", no_argument,    0, OptionWithCreated      },
        { "with-destroyed-events", no_argument,  0, OptionWithDestroyed    },
        { "with-changed-events", no_argument,    0, OptionWithChanged      },
        { "with-started-events", no_argument,    0, OptionWithStarted      },
        { "with-ended-events", no_argument,      0, OptionWithEnded        },
        { "with-state-changed-events", no_argument, 0, OptionWithStateChanged },
        { "with-user-message-events", no_argument, 0, OptionWithUserMessage },
        { "with-log-message-events", no_argument, 0, OptionWithLogMessage   },
        { "with-measurements-events", no_argument, 0, OptionWithMeasurements },
        
        { "no-no-name-events", no_argument,      0, OptionNoNoName          },
        { "no-created-events", no_argument,      0, OptionNoCreated         },
        { "no-destroyed-events", no_argument,    0, OptionNoDestroyed       },
        { "no-changed-events", no_argument,      0, OptionNoChanged         },
        { "no-started-events", no_argument,      0, OptionNoStarted         },
        { "no-ended-events", no_argument,        0, OptionNoEnded           },
        { "no-state-changed-events", no_argument, 0, OptionNoStateChanged   },
        { "no-user-message-events", no_argument, 0, OptionNoUserMessage     },
        { "no-log-message-events", no_argument,  0, OptionNoLogMessage      },
        { "no-measurements-events", no_argument, 0, OptionNoMeasurements    },

        { 0, 0, 0, 0 }
    };

    optind = 0;
    //opterr = 0;
    for (;;)
    {
        int option_index = 0;
        c = getopt_long(
                argc, argv, "hvc:t:V", 
                long_options, &option_index);

        if (c == -1)
            break;

        switch (c)
        {
            case OptionHelp:
                // --help
                m_options["help"] = true;
                break;
            
            case OptionDebug:
                // --debug
                m_options["debug"] = true;
                break;

            case 'v':
                // -v, --verbose
                m_options["verbose"] = true;
                break;
            
            case 'V':
                // -V, --version
                m_options["print-version"] = true;
                break;
            
            case 'u':
                // --cmon-user=USERNAME
                m_options["cmon_user"] = optarg;
                break;
            
            case 'p':
                // --password=PASSWORD
                m_options["password"] = optarg;
                break;
            
            case OptionPrivateKeyFile:
                // --private-key-file=FILE
                m_options["private_key_file"] = optarg;
                break;

            case 'c':
                // -c, --controller
                setController(optarg);
                break;

            case 'l':
                // -l, --long
                m_options["long"] = true;
                break;

            case 'L': 
                // --list
                m_options["list"] = true;
                break;
            
            case OptionWatch:
                // --watch
                m_options["watch"] = true;
                break;

            case 4:
                // --config-file=FILE
                m_options["config-file"] = optarg;
                break;
            
            case OptionOutputFile:
                // --output-file=FILE
                m_options["output_file"] = optarg;
                break;
            
            case OptionInputFile:
                // --input-file=FILE
                m_options["input_file"] = optarg;
                break;

            case OptionBatch:
                // --batch
                m_options["batch"] = true;
                break;
            
            case OptionNoHeader:
                // --no-header
                m_options["no_header"] = true;
                break;
           
            case OptionColor:
                // --color=COLOR
                if (optarg)
                    m_options["color"] = optarg;
                else
                    m_options["color"] = "always";
                break;
            
            case 'h':
                // -h, --human-readable
                m_options["human_readable"] = true;
                break;

            case OptionPrintJson:
                // --print-json
                m_options["print_json"] = true;
                break;

            case OptionPrintRequest:
                // --print-request
                m_options["print_request"] = true;
                break;

            case OptionRpcTls:
                // --rpc-tls
                m_options["rpc_tls"] = true;
                break;
            
            case 'i':
                // -i, --cluster-id=ID
                m_options["cluster_id"] = atoi(optarg);
                break;
            
            case 'n':
                // -n, --cluster-name=NAME
                m_options["cluster_name"] = optarg;
                break;
            
            case OptionEventCluster:
                // --with-event-cluster
                enableEventType("EventCluster");
                break;
            
            case OptionEventJob:
                // --with-event-job
                enableEventType("EventJob");
                break;

            case OptionEventHost:
                // --with-event-host
                enableEventType("EventHost");
                break;
            
            case OptionEventMaintenance:
                // --with-event-maintenance
                enableEventType("EventMaintenance");
                break;
            
            case OptionEventAlarm:
                // --with-event-alarm
                enableEventType("EventAlarm");
                break;
            
            case OptionEventFile:
                // --with-event-file
                enableEventType("EventFile");
                break;
            
            case OptionEventDebug:
                // --with-event-debug
                enableEventType("EventDebug");
                break;
            
            case OptionEventLog:
                // --with-event-log
                enableEventType("EventLog");
                break;
    
            case OptionWithNoName:
                // --with-no-name-events
                enableEventName("NoSubClass");
                break;

            case OptionWithCreated:
                // --with-created-events
                enableEventName("Created");
                break;
                
            case OptionWithDestroyed:
                // --with-destroyed-events
                enableEventName("Destroyed");
                break;

            case OptionWithChanged:
                // --with-changed-events
                enableEventName("Changed");
                break;

            case OptionWithStarted:
                // --with-started-events
                enableEventName("Started");
                break;

            case OptionWithEnded:
                // --with-ended-events
                enableEventName("Ended");
                break;

            case OptionWithStateChanged:
                // --with-state-changed-events
                enableEventName("StateChanged");
                break;

            case OptionWithUserMessage:
                // --with-user-message-events
                enableEventName("UserMessage");
                break;

            case OptionWithLogMessage:
                // --with-log-message-events
                enableEventName("LogMessage");
                break;

            case OptionWithMeasurements:
                // --with-measurements-events
                enableEventName("Measurements");
                break;
            
            case OptionNoNoName:
                // --no-no-name-events
                disableEventName("NoSubClass");
                break;

            case OptionNoCreated:
                // --no-created-events
                disableEventName("Created");
                break;
                
            case OptionNoDestroyed:
                // --no-destroyed-events
                disableEventName("Destroyed");
                break;

            case OptionNoChanged:
                // --no-changed-events
                disableEventName("Changed");
                break;

            case OptionNoStarted:
                // --no-started-events
                disableEventName("Started");
                break;

            case OptionNoEnded:
                // --no-ended-events
                disableEventName("Ended");
                break;

            case OptionNoStateChanged:
                // --no-state-changed-events
                disableEventName("StateChanged");
                break;

            case OptionNoUserMessage:
                // --no-user-message-events
                disableEventName("UserMessage");
                break;

            case OptionNoLogMessage:
                // --no-log-message-events
                disableEventName("LogMessage");
                break;

            case OptionNoMeasurements:
                // --no-measurements-events
                disableEventName("Measurements");
                break;

            case '?':
            default:
                S9S_WARNING("Unrecognized command line option.");
                {
                    if (isascii(c)) {
                        m_errorMessage.sprintf("Unknown option '%c'.", c);
                    } else {
                        m_errorMessage.sprintf("Unkown option %d.", c);
                    }
                }
                m_exitStatus = BadOptions;
                return false;
        }
    }
    
    // 
    // The first extra argument is 'node', so we leave that out. We are
    // interested in the others.
    //
    for (int idx = optind + 1; idx < argc; ++idx)
    {
        m_extraArguments << argv[idx];
    }

    return true;
}

/**
 * Reads the command line options in "alarm" mode.
 */
bool
S9sOptions::readOptionsAlarm(
        int    argc,
        char  *argv[])
{
    int           c;
    struct option long_options[] =
    {
        // Generic Options
        { "batch",            no_argument,       0, OptionBatch           },
        { "cmon-user",        required_argument, 0, 'u'                   }, 
        { "color",            optional_argument, 0, OptionColor           },
        { "config-file",      required_argument, 0,  4                    },
        { "controller",       required_argument, 0, 'c'                   },
        { "debug",            no_argument,       0, OptionDebug           },
        { "help",             no_argument,       0, OptionHelp            },
        { "human-readable",   no_argument,       0, 'h'                   },
        { "long",             no_argument,       0, 'l'                   },
        { "no-header",        no_argument,       0, OptionNoHeader        },
        { "password",         required_argument, 0, 'p'                   }, 
        { "print-json",       no_argument,       0, OptionPrintJson       },
        { "print-request",    no_argument,       0, OptionPrintRequest    },
        { "private-key-file", required_argument, 0, OptionPrivateKeyFile  }, 
        { "rpc-tls",          no_argument,       0, OptionRpcTls          },
        { "verbose",          no_argument,       0, 'v'                   },
        { "version",          no_argument,       0, 'V'                   },

        // Main Option
        { "delete",           no_argument,       0, OptionDelete          },
        { "list",             no_argument,       0, 'L'                   },
        { "list-history",     no_argument,       0, OptionListHistory     },
        { "stat",             no_argument,       0, OptionStat            },
        
        // Alarm related options.
        { "alarm-id",         required_argument, 0, OptionAlarmId         },

        // Paging, for --list-history: the history covers the controller's
        // whole retention window, so without these the only way to ask for it
        // is to ask for all of it.
        { "limit",            required_argument, 0, OptionLimit           },
        { "offset",           required_argument, 0, OptionOffset          },

        // Cluster information
        { "cluster-id",       required_argument, 0, 'i'                   },
        { "cluster-name",     required_argument, 0, 'n'                   },
        { "nodes",            required_argument, 0, OptionNodes           },
        { "output-file",      required_argument, 0, OptionOutputFile      },
        { "input-file",       required_argument, 0, OptionInputFile       },

        { 0, 0, 0, 0 }
    };

    optind = 0;
    //opterr = 0;
    for (;;)
    {
        int option_index = 0;
        c = getopt_long(
                argc, argv, "hvc:t:V", 
                long_options, &option_index);

        if (c == -1)
            break;

        switch (c)
        {
            case OptionHelp:
                // --help
                m_options["help"] = true;
                break;
            
            case OptionDebug:
                // --debug
                m_options["debug"] = true;
                break;

            case 'v':
                // -v, --verbose
                m_options["verbose"] = true;
                break;
            
            case 'V':
                // -V, --version
                m_options["print-version"] = true;
                break;
            
            case 'u':
                // --cmon-user=USERNAME
                m_options["cmon_user"] = optarg;
                break;
            
            case 'p':
                // --password=PASSWORD
                m_options["password"] = optarg;
                break;
            
            case OptionPrivateKeyFile:
                // --private-key-file=FILE
                m_options["private_key_file"] = optarg;
                break;

            case 'c':
                // -c, --controller
                setController(optarg);
                break;

            case 'l':
                // -l, --long
                m_options["long"] = true;
                break;

            case 4:
                // --config-file=FILE
                m_options["config-file"] = optarg;
                break;
            
            case OptionBatch:
                // --batch
                m_options["batch"] = true;
                break;
            
            case OptionNoHeader:
                // --no-header
                m_options["no_header"] = true;
                break;
           
            case OptionColor:
                // --color=COLOR
                if (optarg)
                    m_options["color"] = optarg;
                else
                    m_options["color"] = "always";
                break;
            
            case 'h':
                // -h, --human-readable
                m_options["human_readable"] = true;
                break;

            case OptionPrintJson:
                // --print-json
                m_options["print_json"] = true;
                break;

            case OptionPrintRequest:
                // --print-request
                m_options["print_request"] = true;
                break;

            case OptionRpcTls:
                // --rpc-tls
                m_options["rpc_tls"] = true;
                break;
            
            case 'i':
                // -i, --cluster-id=ID
                m_options["cluster_id"] = atoi(optarg);
                break;
            
            case 'n':
                // -n, --cluster-name=NAME
                m_options["cluster_name"] = optarg;
                break;

            /*
             * Main options.
             */
            case 'L': 
                // --list
                m_options["list"] = true;
                break;
            
            case OptionDelete:
                // --delete
                m_options["delete"] = true;
                break;

            case OptionLimit:
                // --limit=NUMBER
                m_options["limit"] = optarg;
                break;

            case OptionOffset:
                // --offset=NUMBER
                m_options["offset"] = optarg;
                break;

            case OptionListHistory:
                // --list-history
                m_options["list_history"] = true;
                break;

            case OptionStat:
                // --stat
                m_options["stat"] = true;
                break;
           
            /*
             * Options related to alarms.
             */
            case OptionAlarmId:
                // --alarm-id=ID
                m_options["alarm_id"] = atoi(optarg);
                break;

            case '?':
            default:
                S9S_WARNING("Unrecognized command line option.");
                {
                    if (isascii(c)) {
                        m_errorMessage.sprintf("Unknown option '%c'.", c);
                    } else {
                        m_errorMessage.sprintf("Unkown option %d.", c);
                    }
                }
                m_exitStatus = BadOptions;
                return false;
        }
    }
    
    // 
    // The first extra argument is 'node', so we leave that out. We are
    // interested in the others.
    //
    for (int idx = optind + 1; idx < argc; ++idx)
    {
        m_extraArguments << argv[idx];
    }

    return true;
}

/**
 * The function that reads the command line options for the "report" mode.
 */
bool
S9sOptions::readOptionsReport(
        int    argc,
        char  *argv[])
{
    int           c;
    struct option long_options[] =
    {
        // Generic Options
        { "help",             no_argument,       0, OptionHelp            },
        { "debug",            no_argument,       0, OptionDebug           },
        { "verbose",          no_argument,       0, 'v'                   },
        { "version",          no_argument,       0, 'V'                   },
        { "cmon-user",        required_argument, 0, 'u'                   }, 
        { "password",         required_argument, 0, 'p'                   }, 
        { "private-key-file", required_argument, 0, OptionPrivateKeyFile  }, 
        { "controller",       required_argument, 0, 'c'                   },
        { "rpc-tls",          no_argument,       0, OptionRpcTls          },
        { "long",             no_argument,       0, 'l'                   },
        { "print-json",       no_argument,       0, OptionPrintJson       },
        { "print-request",    no_argument,       0, OptionPrintRequest    },
        { "color",            optional_argument, 0, OptionColor           },
        { "config-file",      required_argument, 0,  4                    },
        { "no-header",        no_argument,       0, OptionNoHeader        },
        { "human-readable",   no_argument,       0, 'h'                   },
        { "batch",            no_argument,       0, OptionBatch           },
        { "no-header",        no_argument,       0, OptionNoHeader        },

        // Main Option
        { "cat",              no_argument,       0, OptionCat             },
        { "create",           no_argument,       0, OptionCreate          },
        { "delete",           no_argument,       0, OptionDelete          },
        { "list",             no_argument,       0, 'L'                   },
        { "list-templates",   no_argument,       0, OptionListTemplates   },
        
        // Cluster information
        { "cluster-id",       required_argument, 0, 'i'                   },
        { "cluster-name",     required_argument, 0, 'n'                   },
        { "report-id",        required_argument, 0, OptionReportId        },
        { "type",             required_argument, 0, OptionType            },
        

        { 0, 0, 0, 0 }
    };

    optind = 0;
    //opterr = 0;
    for (;;)
    {
        int option_index = 0;
        c = getopt_long(
                argc, argv, "hvc:t:V", 
                long_options, &option_index);

        if (c == -1)
            break;

        switch (c)
        {
            case OptionHelp:
                // --help
                m_options["help"] = true;
                break;
            
            case OptionDebug:
                // --debug
                m_options["debug"] = true;
                break;

            case 'v':
                // -v, --verbose
                m_options["verbose"] = true;
                break;
            
            case 'V':
                // -V, --version
                m_options["print-version"] = true;
                break;
            
            case 'u':
                // --cmon-user=USERNAME
                m_options["cmon_user"] = optarg;
                break;
            
            case 'p':
                // --password=PASSWORD
                m_options["password"] = optarg;
                break;
            
            case OptionPrivateKeyFile:
                // --private-key-file=FILE
                m_options["private_key_file"] = optarg;
                break;

            case 'c':
                // -c, --controller
                setController(optarg);
                break;

            case 'l':
                // -l, --long
                m_options["long"] = true;
                break;

            case 4:
                // --config-file=FILE
                m_options["config-file"] = optarg;
                break;
            
            case OptionBatch:
                // --batch
                m_options["batch"] = true;
                break;
            
            case OptionNoHeader:
                // --no-header
                m_options["no_header"] = true;
                break;
           
            case OptionColor:
                // --color=COLOR
                if (optarg)
                    m_options["color"] = optarg;
                else
                    m_options["color"] = "always";
                break;
            
            case 'h':
                // -h, --human-readable
                m_options["human_readable"] = true;
                break;

            case OptionPrintJson:
                // --print-json
                m_options["print_json"] = true;
                break;

            case OptionPrintRequest:
                // --print-request
                m_options["print_request"] = true;
                break;

            case OptionRpcTls:
                // --rpc-tls
                m_options["rpc_tls"] = true;
                break;
            
            case 'i':
                // -i, --cluster-id=ID
                m_options["cluster_id"] = atoi(optarg);
                break;
            
            case 'n':
                // -n, --cluster-name=NAME
                m_options["cluster_name"] = optarg;
                break;

            case OptionReportId:
                // --report-id=ID
                m_options["report_id"] = optarg;
                break;

            /*
             * Main options.
             */
            case OptionCat:
                // --cat
                m_options["cat"] = true;
                break;
                
            case OptionCreate:
                // --create
                m_options["create"] = true;
                break;
            
            case OptionDelete:
                // --delete
                m_options["delete"] = true;
                break;

            case 'L': 
                // --list
                m_options["list"] = true;
                break;
            
            case OptionListTemplates:
                // --list-templates
                m_options["list_templates"] = true;
                break;
           
            /*
             * Other options.
             */
            case OptionType:
                // --type=NAME
                m_options["type"] = optarg;
                break;

            case '?':
            default:
                S9S_WARNING("Unrecognized command line option.");
                {
                    if (isascii(c)) {
                        m_errorMessage.sprintf("Unknown option '%c'.", c);
                    } else {
                        m_errorMessage.sprintf("Unkown option %d.", c);
                    }
                }
                m_exitStatus = BadOptions;
                return false;
        }
    }
    
    // 
    // The first extra argument is 'node', so we leave that out. We are
    // interested in the others.
    //
    for (int idx = optind + 1; idx < argc; ++idx)
    {
        m_extraArguments << argv[idx];
    }

    return true;
}

bool
S9sOptions::readOptionsReplication(
        int    argc,
        char  *argv[])
{
    int           c;
    struct option long_options[] =
    {
        // Generic Options
        { "help",             no_argument,       0, OptionHelp            },
        { "debug",            no_argument,       0, OptionDebug           },
        { "verbose",          no_argument,       0, 'v'                   },
        { "version",          no_argument,       0, 'V'                   },
        { "cmon-user",        required_argument, 0, 'u'                   }, 
        { "password",         required_argument, 0, 'p'                   }, 
        { "private-key-file", required_argument, 0, OptionPrivateKeyFile  }, 
        { "controller",       required_argument, 0, 'c'                   },
        { "rpc-tls",          no_argument,       0, OptionRpcTls          },
        { "long",             no_argument,       0, 'l'                   },
        { "print-json",       no_argument,       0, OptionPrintJson       },
        { "print-request",    no_argument,       0, OptionPrintRequest    },
        { "color",            optional_argument, 0, OptionColor           },
        { "config-file",      required_argument, 0,  4                    },
        { "no-header",        no_argument,       0, OptionNoHeader        },
        { "human-readable",   no_argument,       0, 'h'                   },
        { "batch",            no_argument,       0, OptionBatch           },
        { "no-header",        no_argument,       0, OptionNoHeader        },

        // Job related options.
        { "force",            no_argument,       0, OptionForce           },
        { "job-tags",         required_argument, 0, OptionJobTags         },
        { "log",              no_argument,       0, 'G'                   },
        { "recurrence",       required_argument, 0, OptionRecurrence      },
        { "refresh",          no_argument,       0, OptionRefresh         },
        { "schedule",         required_argument, 0, OptionSchedule        },
        { "timeout",          required_argument, 0, OptionTimeout         },
        { "wait",             no_argument,       0, OptionWait            },

        // Main Option
        { "failover",         no_argument,       0, OptionFailover        },
        { "list",             no_argument,       0, 'L'                   },
        { "promote",          no_argument,       0, OptionPromoteSlave    },
        { "reset",            no_argument,       0, OptionReset           },
        { "stage",            no_argument,       0, OptionStage           },
        { "synchronous",      required_argument, 0, OptionSynchronous     },
        { "start",            no_argument,       0, OptionStart           },
        { "stop",             no_argument,       0, OptionStop            },
        { "toggle-sync",      no_argument,       0, OptionToggleSync      },
        
        // Cluster information
        { "cluster-id",       required_argument, 0, 'i'                   },
        { "cluster-name",     required_argument, 0, 'n'                   },
        { "remote-cluster-id",required_argument, 0, OptionRemoteClusterId },
        { "backup-id",        required_argument, 0, OptionBackupId        },

        { "link-format",      required_argument, 0, OptionLinkFormat      },
        { "master",           required_argument, 0, OptionMaster          },
        { "replication-master",required_argument, 0, OptionMaster         },
        { "replication-slave",required_argument, 0, OptionSlave           },
        { "slave",            required_argument, 0, OptionSlave           },
        { "fail-stop-slave",  no_argument,       0, OptionFailStopSlave   },

        { 0, 0, 0, 0 }
    };

    optind = 0;
    //opterr = 0;
    for (;;)
    {
        int option_index = 0;
        c = getopt_long(
                argc, argv, "hvc:t:V", 
                long_options, &option_index);

        if (c == -1)
            break;

        switch (c)
        {
            case OptionHelp:
                // --help
                m_options["help"] = true;
                break;
            
            case OptionDebug:
                // --debug
                m_options["debug"] = true;
                break;

            case 'v':
                // -v, --verbose
                m_options["verbose"] = true;
                break;
            
            case 'V':
                // -V, --version
                m_options["print-version"] = true;
                break;
            
            case 'u':
                // --cmon-user=USERNAME
                m_options["cmon_user"] = optarg;
                break;
            
            case 'p':
                // --password=PASSWORD
                m_options["password"] = optarg;
                break;
            
            case OptionPrivateKeyFile:
                // --private-key-file=FILE
                m_options["private_key_file"] = optarg;
                break;

            case 'c':
                // -c, --controller
                setController(optarg);
                break;

            case 'l':
                // -l, --long
                m_options["long"] = true;
                break;

            case 4:
                // --config-file=FILE
                m_options["config-file"] = optarg;
                break;
            
            case OptionBatch:
                // --batch
                m_options["batch"] = true;
                break;
            
            case OptionNoHeader:
                // --no-header
                m_options["no_header"] = true;
                break;
           
            case OptionColor:
                // --color=COLOR
                if (optarg)
                    m_options["color"] = optarg;
                else
                    m_options["color"] = "always";
                break;
            
            case 'h':
                // -h, --human-readable
                m_options["human_readable"] = true;
                break;

            case OptionPrintJson:
                // --print-json
                m_options["print_json"] = true;
                break;

            case OptionPrintRequest:
                // --print-request
                m_options["print_request"] = true;
                break;

            case OptionRpcTls:
                // --rpc-tls
                m_options["rpc_tls"] = true;
                break;
            
            case 'i':
                // -i, --cluster-id=ID
                m_options["cluster_id"] = atoi(optarg);
                break;
            
            case 'n':
                // -n, --cluster-name=NAME
                m_options["cluster_name"] = optarg;
                break;
            
            case OptionRemoteClusterId:
                // --remote-cluster-id=ID
                m_options["remote_cluster_id"] = optarg;
                break;

            case OptionBackupId:
                // --backup-id=ID
                m_options["backup_id"] = optarg;
                break;

            case OptionReportId:
                // --report-id=ID
                m_options["report_id"] = optarg;
                break;

            /*
             * Main options.
             */
            case OptionFailover:
                // --failover
                m_options["failover"] = true;
                break;

            case 'L': 
                // --list
                m_options["list"] = true;
                break;
            
            case OptionPromoteSlave:
                // --promote
                m_options["promote_slave"] = true;
                break;

             case OptionReset:
                // --reset
                m_options["reset"] = true;
                break;
            
            case OptionStage:
                // --stage
                m_options["stage"] = true;
                break;

            case OptionSynchronous:
            {
                // --synchronous[=BOOL]
                S9sString arg(optarg);
                m_options["synchronous"] = arg.toBoolean();
                break;
            }

            case OptionToggleSync:
                // --toggle-sync
                m_options["toggle-sync"] = true;
                break;
            
            case OptionStart:
                // --start
                m_options["start"] = true;
                break;

            case OptionStop:
                // --stop
                m_options["stop"] = true;
                break;

            /*
             * Job related options.
             */
            case OptionForce:
                // --force
                m_options["force"] = true;
                break;

            case OptionJobTags:
                // --job-tags=LIST
                setJobTags(optarg);
                break;
            
            case 'G':
                // -G, --log
                m_options["log"] = true;
                break;
            
            case OptionRecurrence:
                // --recurrence=CRONTABSTRING
                m_options["recurrence"] = optarg;
                break;
            
            case OptionRefresh:
                // --refresh
                m_options["refresh"] = true;
                break;
            
            case OptionSchedule:
                // --schedule=DATETIME
                m_options["schedule"] = optarg;
                break;
            
            case OptionTimeout:
                // --timeout=SECONDS
                m_options["timeout"] = optarg;
                break;
            
            case OptionWait:
                // --wait
                m_options["wait"] = true;
                break;
            
            /*
             * Other options.
             */
            case OptionLinkFormat:
                // --link-format
                m_options["link_format"] = optarg;
                break;

            case OptionMaster:
                // --master=STRING
                if (!setMaster(optarg))
                    return false;
                break;

            case OptionSlave:
                // --slave=STRING
                if (!setSlave(optarg))
                    return false;
                break;

            case OptionFailStopSlave:
                // --fail-stop-slave
                m_options["fail_stop_slave"] = true;
                break;

            case '?':
            default:
                S9S_WARNING("Unrecognized command line option.");
                {
                    if (isascii(c)) {
                        m_errorMessage.sprintf("Unknown option '%c'.", c);
                    } else {
                        m_errorMessage.sprintf("Unkown option %d.", c);
                    }
                }
                m_exitStatus = BadOptions;
                return false;
        }
    }
    
    // 
    // The first extra argument is 'node', so we leave that out. We are
    // interested in the others.
    //
    for (int idx = optind + 1; idx < argc; ++idx)
    {
        m_extraArguments << argv[idx];
    }

    return true;
}

/**
 * Reads the command line options in "dbschema" mode.
 */
bool
S9sOptions::readOptionsDbSchema(
        int argc,
        char *argv[])
{
    int c;
    struct option long_options[] =
            {
                    // Generic Options
                    {"batch",            no_argument,       0, OptionBatch},
                    {"cmon-user",        required_argument, 0, 'u'},
                    {"color",            optional_argument, 0, OptionColor},
                    {"config-file",      required_argument, 0, 4},
                    {"controller",       required_argument, 0, 'c'},
                    {"debug",            no_argument,       0, OptionDebug},
                    {"help",             no_argument,       0, OptionHelp},
                    {"human-readable",   no_argument,       0, 'h'},
                    {"long",             no_argument,       0, 'l'},
                    {"no-header",        no_argument,       0, OptionNoHeader},
                    {"password",         required_argument, 0, 'p'},
                    {"print-json",       no_argument,       0, OptionPrintJson},
                    {"print-request",    no_argument,       0, OptionPrintRequest},
                    {"private-key-file", required_argument, 0, OptionPrivateKeyFile},
                    {"rpc-tls",          no_argument,       0, OptionRpcTls},
                    {"verbose",          no_argument,       0, 'v'},
                    {"version",          no_argument,       0, 'V'},

                    // Job related options.
                    { "force",            no_argument,       0, OptionForce           },
                    { "job-tags",         required_argument, 0, OptionJobTags         },
                    { "log",              no_argument,       0, 'G'                   },
                    { "recurrence",       required_argument, 0, OptionRecurrence      },
                    { "schedule",         required_argument, 0, OptionSchedule        },
                    { "timeout",          required_argument, 0, OptionTimeout         },
                    { "wait",             no_argument,       0, OptionWait            },

                    // Main Options
                    {"calculate-dbgrowth", no_argument,     0, OptionDbSchemaCalculateDbGrowth},
                    {"dbgrowth",         no_argument,       0, OptionDbSchemaDbGrowth},
                    {"cluster-id",       required_argument, 0, 'i'},

                    // Date related options.
                    {"date",             required_argument, 0, OptionDbSchemaDate},

                    // Database attributes related options.
                    {"name",             required_argument, 0, OptionDbSchemaName},

                    {0, 0,                                  0, 0}
            };

    optind = 0;
    //opterr = 0;
    for (;;)
    {
        int option_index = 0;
        c = getopt_long(
                argc, argv, "hvc:t:V",
                long_options, &option_index);

        if (c == -1)
            break;

        switch (c)
        {
            case OptionHelp:
                // --help
                m_options["help"] = true;
                break;

            case OptionDebug:
                // --debug
                m_options["debug"] = true;
                break;

            case 'v':
                // -v, --verbose
                m_options["verbose"] = true;
                break;

            case 'V':
                // -V, --version
                m_options["print-version"] = true;
                break;

            case 'u':
                // --cmon-user=USERNAME
                m_options["cmon_user"] = optarg;
                break;

            case 'p':
                // --password=PASSWORD
                m_options["password"] = optarg;
                break;

            case OptionPrivateKeyFile:
                // --private-key-file=FILE
                m_options["private_key_file"] = optarg;
                break;

            case 'c':
                // -c, --controller
                setController(optarg);
                break;

            case 'l':
                // -l, --long
                m_options["long"] = true;
                break;

            case 4:
                // --config-file=FILE
                m_options["config-file"] = optarg;
                break;

            case OptionBatch:
                // --batch
                m_options["batch"] = true;
                break;

            case OptionNoHeader:
                // --no-header
                m_options["no_header"] = true;
                break;

            case OptionColor:
                // --color=COLOR
                if (optarg)
                    m_options["color"] = optarg;
                else
                    m_options["color"] = "always";
                break;

            case 'h':
                // -h, --human-readable
                m_options["human_readable"] = true;
                break;

            case OptionPrintJson:
                // --print-json
                m_options["print_json"] = true;
                break;

            case OptionPrintRequest:
                // --print-request
                m_options["print_request"] = true;
                break;

            case OptionRpcTls:
                // --rpc-tls
                m_options["rpc_tls"] = true;
                break;

            case 'i':
                // -i, --cluster-id=ID
                m_options["cluster_id"] = atoi(optarg);
                break;

            case 'n':
                // -n, --cluster-name=NAME
                m_options["cluster_name"] = optarg;
                break;

            /*
             * Job related options.
             */
            case OptionForce:
                // --force
                m_options["force"] = true;
                break;

            case OptionJobTags:
                // --job-tags=LIST
                setJobTags(optarg);
                break;
            
            case 'G':
                // -G, --log
                m_options["log"] = true;
                break;
            
            case OptionRecurrence:
                // --recurrence=CRONTABSTRING
                m_options["recurrence"] = optarg;
                break;
            
            case OptionSchedule:
                // --schedule=DATETIME
                m_options["schedule"] = optarg;
                break;
            
            case OptionTimeout:
                // --timeout=SECONDS
                m_options["timeout"] = optarg;
                break;
            
            case OptionWait:
                // --wait
                m_options["wait"] = true;
                break;

            /*
             * Options related to dbgrowth.
             */
            case OptionDbSchemaCalculateDbGrowth:
                // --calculate-dbgrowth
                m_options["calculate_dbgrowth"] = true;
                break;

            case OptionDbSchemaDbGrowth:
                // --dbgrowth
                m_options["dbgrowth"] = true;
                break;

            case OptionDbSchemaDate:
                // --date=DATE
                m_options["date"] = optarg;
                break;

            case OptionDbSchemaName:
                // --name=NAME
                m_options["name"] = optarg;
                break;

            case '?':
            default:
            S9S_WARNING("Unrecognized command line option.");
                {
                    if (isascii(c))
                    {
                        m_errorMessage.sprintf("Unknown option '%c'.", c);
                    } else
                    {
                        m_errorMessage.sprintf("Unkown option %d.", c);
                    }
                }
                m_exitStatus = BadOptions;
                return false;
        }
    }

    //
    // The first extra argument is 'node', so we leave that out. We are
    // interested in the others.
    //
    for (int idx = optind + 1; idx < argc; ++idx)
    {
        m_extraArguments << argv[idx];
    }

    return true;
}

/**
 * \returns True if the command line options seem to be ok.
 */
bool
S9sOptions::checkOptionsDbSchema()
{
    int countOptions = 0;

    if (isHelpRequested())
        return true;

    /*
     * Checking if multiple operations are requested.
     */
    if (isCalculateDbGrowthRequested())
        countOptions++;
    if (isDbGrowthRequested())
        countOptions++;

    if (countOptions > 1)
    {
        m_errorMessage = "The main options are mutually exclusive.";
        m_exitStatus = BadOptions;
        return false;
    }
    else if (countOptions == 0)
    {
        m_errorMessage = "One of the main options is mandatory.";
        m_exitStatus = BadOptions;
        return false;
    }

    /*
     * The --cluster-id option is required.
     */
    if(!hasClusterIdOption())
    {
        m_errorMessage =
                "The --cluster-id option should be used when getting data for the dbschema operation.";

        m_exitStatus = BadOptions;
        return false;
    }

    return true;
}

/**
 * Reads the command line options in "dbschema" mode.
 */
bool
S9sOptions::readOptionsDbVersions(
        int argc,
        char *argv[])
{
    int c;
    struct option long_options[] =
            {
                    // Generic Options
                    {"batch",            no_argument,       0, OptionBatch},
                    {"cmon-user",        required_argument, 0, 'u'}, 
                    {"password",         required_argument, 0, 'p'}, 
                    {"color",            optional_argument, 0, OptionColor},
                    {"debug",            no_argument,       0, OptionDebug},
                    {"help",             no_argument,       0, OptionHelp},
                    {"human-readable",   no_argument,       0, 'h'},
                    {"long",             no_argument,       0, 'l'},
                    {"no-header",        no_argument,       0, OptionNoHeader},
                    {"controller",       required_argument, 0, 'c'},
                    {"print-json",       no_argument,       0, OptionPrintJson},
                    {"print-request",    no_argument,       0, OptionPrintRequest},
                    {"rpc-tls",          no_argument,       0, OptionRpcTls},
                    {"verbose",          no_argument,       0, 'v'},
                    {"version",          no_argument,       0, 'V'},

                    // Main Options
                    {"list-versions",    no_argument, 0,       OptionDbVersionsList},
                    {"list-3d",          no_argument, 0,       OptionDb3dVersionsList},
                    {"use-vendor-api",   no_argument, 0,       OptionUseVendorApi},
                    {"cluster-types",    no_argument, 0,       OptionClusterTypes},
                    {"vendors",          no_argument, 0,       OptionVendors},
                    // Arguments on get versions operations
                    {"cluster-type",     required_argument, 0, OptionClusterType},
                    {"vendor",           required_argument, 0, OptionVendor},

                    {0, 0,                                  0, 0}
            };

    optind = 0;
    for (;;)
    {
        int option_index = 0;
        c = getopt_long(
                argc, argv, "hvc:t:V",
                long_options, &option_index);

        if (c == -1)
            break;

        switch (c)
        {
            case OptionHelp:
                // --help
                m_options["help"] = true;
                break;

            case OptionDebug:
                // --debug
                m_options["debug"] = true;
                break;

            case 'v':
                // -v, --verbose
                m_options["verbose"] = true;
                break;

            case 'V':
                // -V, --version
                m_options["print-version"] = true;
                break;

            case 'u':
                // --cmon-user=USERNAME
                m_options["cmon_user"] = optarg;
                break;
            
            case 'p':
                // --password=PASSWORD
                m_options["password"] = optarg;
                break;

            case 'c':
                // -c, --controller
                setController(optarg);
                break;

            case 'l':
                // -l, --long
                m_options["long"] = true;
                break;

            case OptionBatch:
                // --batch
                m_options["batch"] = true;
                break;

            case OptionNoHeader:
                // --no-header
                m_options["no_header"] = true;
                break;

            case OptionColor:
                // --color=COLOR
                if (optarg)
                    m_options["color"] = optarg;
                else
                    m_options["color"] = "always";
                break;

            case 'h':
                // -h, --human-readable
                m_options["human_readable"] = true;
                break;

            case OptionPrintJson:
                // --print-json
                m_options["print_json"] = true;
                break;

            case OptionPrintRequest:
                // --print-request
                m_options["print_request"] = true;
                break;

            case OptionRpcTls:
                // --rpc-tls
                m_options["rpc_tls"] = true;
                break;


            /*
             * Options related to dbversions
             */
            case OptionDbVersionsList:
                // --list-versions
                m_options["list_versions"] = true;
                break;

            case OptionDb3dVersionsList:
                // --list-3d
                m_options["list_3d_versions"] = true;
                break;

            case OptionUseVendorApi:
                // --use-vendor-api
                m_options["use_vendor_api"] = true;
                break;


            case OptionClusterTypes:
                // --cluster-types
                m_options["cluster_types"] = true;
                break;

            case OptionVendors:
                // --vendors
                m_options["vendors"] = true;
                break;


            case OptionClusterType:
                // --cluster-type=TYPE
                m_options["cluster_type"] = optarg;
                break;

            case OptionVendor:
                // --vendor=VENDOR
                m_options["vendor"] = optarg;
                break;

            case '?':
            default:
            S9S_WARNING("Unrecognized command line option.");
                {
                    if (isascii(c))
                    {
                        m_errorMessage.sprintf("Unknown option '%c'.", c);
                    } else
                    {
                        m_errorMessage.sprintf("Unkown option %d.", c);
                    }
                }
                m_exitStatus = BadOptions;
                return false;
        }
    }

    return true;
}

/**
 * \returns True if the command line options seem to be ok.
 */
bool
S9sOptions::checkOptionsDbVersions()
{
    int countOptions = 0;

    if (isHelpRequested())
        return true;

    /*
     * Checking if multiple operations are requested.
     */
    if (isListDbVersionsRequested())
        countOptions++;
    if (isGetClusterTypes())
        countOptions++;
    if (isGetVendors())
        countOptions++;

    if (countOptions == 0)
    {
        m_errorMessage = "One of the main options is mandatory.";
        m_exitStatus = BadOptions;
        return false;
    }
    if (countOptions > 1)
    {
        m_errorMessage = "Please provide only one of the main options.";
        m_exitStatus = BadOptions;
        return false;
    }

    if(isListDbVersionsRequested())
    {
        /*
         * The --cluster-type option is required.
         */
        if(!hasClusterTypeOption())
        {
            m_errorMessage =
                    "The --cluster-type option must be used when getting versions for the dbversions operation.";

            m_exitStatus = BadOptions;
            return false;
        }

        /*
         * The --vendor option is required.
         */
        if(!hasVendorOption())
        {
            m_errorMessage =
                    "The --vendor option must be used when getting versions for the dbversions operation.";

            m_exitStatus = BadOptions;
            return false;
        }
    }

    return true;
}

const char *
S9sOptions::upgradeBackupWarning()
{
    return "OpenSearch upgrade only. Includes hidden indices and omits global "
           "state. Only .opendistro_security is excluded. Do not use with a "
           "custom Security index name because its data may be included. "
           "Export Security separately. Recovery requires vendor-native tools.";
}

// Called at argument validation and again after configuration is loaded.
S9sString
S9sOptions::upgradeBackupError()
{
    if (!isCreateRequested() || nExtraArguments() != 0)
        return "--elastic-upgrade-backup requires --create and no extra "
               "arguments.";

    if (hasClusterIdArgument() == hasClusterNameOption()
        || (hasClusterNameOption() && clusterName().trim().empty())
        || (hasClusterIdArgument() && clusterId() < 1)
        || (hasClusterIdArgument()
            && S9sVariant(clusterId()).toString()
                    != getString("cluster_id_argument")))
        return "--elastic-upgrade-backup requires one cluster ID or name.";

    if (nodes().size() != 1 || nodes()[0].toNode().hostName().empty()
        || !hasSnapshotRepositoryNameOption()
        || snapshotRepositoryName().trim().empty())
        return "--elastic-upgrade-backup requires one --nodes host and "
               "--snapshot-repository.";

    if (((m_options.contains("backup_method") || !backupMethod().empty())
         && backupMethod() != "elasticsearch-snapshot")
        || !backupRepo().empty() || cloudOnly() || !cloudProvider().empty()
        || !s3bucket().empty() || deleteAfterUpload())
        return "Use --elastic-upgrade-backup without --backup-method, "
               "--backup-repo or a separate cloud upload.";

    for (const char *key : { "schedule", "recurrence", "test_server" })
        if (m_options.contains(key) || !controllerSetting(key).empty())
            return "--elastic-upgrade-backup needs an immediate backup "
                   "without scheduling or restore verification.";

    for (const char *key : { "databases",
                             "include_tables",
                             "exclude_tables",
                             "include_schemas",
                             "exclude_schemas" })
        if (!controllerSetting(key).empty())
            return "--elastic-upgrade-backup requires all open indices.";

    if (controllerSetting("schema_only").toBoolean()
        || controllerSetting("data_only").toBoolean() || toIndividualFiles()
        || controllerSetting("elastic_exclude_security").toBoolean())
        return "--elastic-upgrade-backup cannot be combined with partial "
               "selection or a separate Security exclusion.";

    return "";
}

/**
 * \returns True if the command line options seem to be ok.
 */
bool
S9sOptions::checkOptionsCloudCredentials()
{
    int countOptions = 0;

    if (isHelpRequested())
        return true;

    /*
     * Checking if multiple operations are requested.
     */
    if (isListCloudCredentials())
        countOptions++;
    if (isDeleteCloudCredential())
        countOptions++;
    if (isCreateCloudCredential())
        countOptions++;

    if (countOptions == 0)
    {
        m_errorMessage = "One of the main options is mandatory.";
        m_exitStatus = BadOptions;
        return false;
    }
    if (countOptions > 1)
    {
        m_errorMessage = "Please provide only one of the main options.";
        m_exitStatus = BadOptions;
        return false;
    }

    if(isDeleteCloudCredential())
    {
        /*
         * The --cloud-id option is required
         */
        if(!hasCredentialIdOption())
        {
            m_errorMessage = "The --cloud-id option must be used when deleting cloud credential operation.";
            m_exitStatus = BadOptions;
            return false;
        }
        /*
         * The --cloud-provider option is required
         */
        if(!hasCloudProviderOption())
        {
            m_errorMessage = "The --clould-provider option must be used when deleting cloud credential operation.";
            m_exitStatus = BadOptions;
            return false;
        }
    }

    if(isCreateCloudCredential())
    {
        /*
         * The -name option is required
         */
        if(!hasCredentialNameOption())
        {
            m_errorMessage = "The --credential-name option must be used when creating cloud credential operation.";
            m_exitStatus = BadOptions;
            return false;
        }
        /*
         * The --cloud-provider option is required
         */
        if(!hasCloudProviderOption())
        {
            m_errorMessage = "The --clould-provider option must be used when creating cloud credential operation.";
            m_exitStatus = BadOptions;
            return false;
        }
        S9sString cprovider = cloudProvider();

        if(cprovider.toLower() == "s3" || cprovider.toLower() == "aws")
        {
            S9sString errMessageAwsAndS3 = "option must be used when creating 's3' or 'aws' cloud credential operation.";
            // common mandatory options for s3 and aws
            if(!hasS3AccessKeyIdOption())
            {
                m_errorMessage = "The --s3-access-key-id " + errMessageAwsAndS3;
                m_exitStatus = BadOptions;
                return false;
            }
            if(!hasS3SecretKeyOption())
            {
                m_errorMessage = "The --s3-secret-key " + errMessageAwsAndS3;
                m_exitStatus = BadOptions;
                return false;
            }
            if(!hasS3regionOption())
            {
                m_errorMessage = "The --s3-region " + errMessageAwsAndS3;
                m_exitStatus = BadOptions;
                return false;
            }

            // mandatory for s3
            if (cprovider.toLower() == "s3")
            {
                /*
                 * The --endpoint option is required.
                 */
                if(!hasEndpointOption())
                {
                    m_errorMessage = "The --endpoint option must be used when creating s3 cloud credential operation.";
                    m_exitStatus = BadOptions;
                    return false;
                }
            }
        }
        else
        {
            m_errorMessage = "The --clould-provider option provided is not valid. Supported values are 's3' and 'aws'.";
            m_exitStatus = BadOptions;
            return false;
        }
    }

    return true;
}


bool
S9sOptions::checkOptionsBackup()
{
    int countOptions = 0;
    
    if (isHelpRequested())
        return true;

    /*
     * Checking if multiple operations are requested.
     */
    if (isListRequested())
        countOptions++;
    
    if (isListDatabasesRequested())
        countOptions++;
    
    if (isListFilesRequested())
        countOptions++;

    if (isListBinlogBackupsRequested())
        countOptions++;

    if (isCreateRequested())
        countOptions++;

    if (isRestoreRequested())
        countOptions++;
    
    if (isVerifyRequested())
        countOptions++;
    
    if (isDeleteOldRequested())
        countOptions++;

    if (isDeleteAllRequested())
        countOptions++;
    
    if (isDeleteRequested())
        countOptions++;
    
    if (isSaveClusterRequested())
        countOptions++;
    
    if (isRestoreClusterRequested())
        countOptions++;
    
    if (isSaveControllerRequested())
        countOptions++;
    
    if (isRestoreControllerRequested())
        countOptions++;

    if (isListSchedulesRequested())
        countOptions++;

    if (isDeleteSchedulesRequested())
        countOptions++;
    
    if (isCreateScheduleRequested())
        countOptions++;

    if (isCreateSnapshotRepositoryRequested())
        countOptions++;

    if (isListSnapshotRepositoryRequested())
        countOptions++;

    if (isDeleteSnapshotRepositoryRequested())
        countOptions++;

    if (isListPgBackRestRepositoriesRequested())
        countOptions++;

    if (countOptions > 1)
    {
        m_errorMessage = "The main options are mutually exclusive.";
        m_exitStatus = BadOptions;
        return false;
    } else if (countOptions == 0)
    {
        m_errorMessage = "One of the main options is mandatory.";
        m_exitStatus = BadOptions;
        return false;
    }

    if (getBool("elastic_upgrade_backup"))
    {
        m_errorMessage = upgradeBackupError();
        if (!m_errorMessage.empty())
        {
            m_exitStatus = BadOptions;
            return false;
        }
    }

    /*
     * The combinations of the --elastic-restore-* options the controller
     * refuses, refused here before any request is sent.
     */
    bool hasElasticRestore = false;

    for (const char *key : elasticRestoreKeys)
        hasElasticRestore = hasElasticRestore || m_options.contains(key);

    if (hasElasticRestore)
    {
        S9sString error;
        bool hasPattern     =
            m_options.contains("elastic_restore_rename_pattern");
        bool hasReplacement =
            m_options.contains("elastic_restore_rename_replacement");
        bool hasIndices     = m_options.contains("elastic_restore_indices");
        bool hasFeatures    =
            m_options.contains("elastic_restore_feature_states");

        if (!isRestoreRequested())
        {
            error =
                "The --elastic-restore-* options can only be used with "
                "--restore.";
        } else if (hasPattern != hasReplacement)
        {
            error =
                "The --elastic-restore-rename-pattern and "
                "--elastic-restore-rename-replacement options must be given "
                "together.";
        } else if (hasPattern &&
                m_options.at("elastic_restore_rename_pattern")
                    .toString().empty())
        {
            error =
                "The --elastic-restore-rename-pattern option is empty: it "
                "matches between every two characters and renames every "
                "item. Leave out both rename options to restore the "
                "original names.";
        } else if (hasFeatures && !getBool("elastic_restore_cluster_state"))
        {
            error =
                "The --elastic-restore-feature-states option needs "
                "--elastic-restore-cluster-state.";
        } else if (getBool("elastic_restore_full_cluster") &&
                (hasIndices || hasPattern || hasReplacement || hasFeatures))
        {
            error =
                "The --elastic-restore-full-cluster option restores every "
                "index, it can not be used with --elastic-restore-indices, "
                "--elastic-restore-rename-pattern, "
                "--elastic-restore-rename-replacement or "
                "--elastic-restore-feature-states.";
        } else if (hasIndices &&
                m_options.at("elastic_restore_indices").toVariantList().empty())
        {
            error =
                "The --elastic-restore-indices option needs a comma separated "
                "list of names.";
        } else if (hasFeatures &&
                m_options.at("elastic_restore_feature_states")
                    .toVariantList().empty())
        {
            error =
                "The --elastic-restore-feature-states option needs a comma "
                "separated list of names.";
        } else if (m_options.contains("elastic_restore_timeout_minutes"))
        {
            int                   minutes = 0;
            ElasticRestoreMinutes read    = readElasticRestoreMinutes(
                    m_options.at("elastic_restore_timeout_minutes").toString(),
                    minutes);

            if (read == MinutesNotWhole)
                error =
                    "The --elastic-restore-timeout-minutes option needs a "
                    "whole number of minutes.";
            else if (read == MinutesOutOfRange)
                error =
                    "The --elastic-restore-timeout-minutes option must be "
                    "between 1 and 43200.";
        }

        /*
         * The controller runs these two only with the job's force option, as
         * the user's consent to what they replace or delete; --force is the
         * only thing that sets it.
         */
        if (error.empty() && !force())
        {
            if (getBool("elastic_restore_full_cluster"))
                error =
                    "The --elastic-restore-full-cluster option deletes every "
                    "index and data stream of the target cluster before the "
                    "restore. Add --force to restore the full cluster.";
            else if (getBool("elastic_restore_cluster_state"))
                error =
                    "The --elastic-restore-cluster-state option replaces the "
                    "persistent settings, index templates, ingest pipelines "
                    "and ILM policies of the target cluster. Add --force to "
                    "restore the cluster state.";
        }

        if (!error.empty())
        {
            m_errorMessage = error;
            m_exitStatus = BadOptions;
            return false;
        }
    }

    S9sString restartError;

    if (hasRestartNodesOption() && !isCreateSnapshotRepositoryRequested())
        restartError
                = "The --restart-nodes option needs "
                  "--create-snapshot-repository.";
    else if (hasRestartNodesOption() && restartNodes().empty())
        restartError
                = "The --restart-nodes option needs the nodes to "
                  "restart, e.g. --restart-nodes=host1,host2. Run the command "
                  "without it to see the nodes that lack the repository-s3 "
                  "plugin.";
    else if (allowDowntime() && !hasRestartNodesOption())
        restartError = "The --allow-downtime option needs --restart-nodes.";

    if (!restartError.empty())
    {
        m_errorMessage = restartError;
        m_exitStatus   = BadOptions;
        return false;
    }

    /*
     * The --cluster-id is misleading with --restore-cluster-info: the
     * cluster ID is stored in the archive itself, and passing --cluster-id
     * either targets a cluster that is not registered yet (so the controller
     * rejects it before even reading the archive) or a cluster that is
     * already registered (so the restore fails trying to re-add hosts that
     * are "already part of some other cluster"). There is no state in which
     * the option has a valid effect.
     */
    if (isRestoreClusterRequested() && hasClusterIdOption())
    {
        m_errorMessage =
            "The --cluster-id option can not be used with "
            "--restore-cluster-info, the cluster ID is read from the "
            "archive given in --input-file.";

        m_exitStatus = BadOptions;
        return false;
    }

    /*
     * Using the --databases is missleading when not creating new backup: the
     * user might think it is possible to restore one database of an archive.
     */
    if (!databases().empty())
    {
        if (isListRequested() && isRestoreRequested())
        {
            m_errorMessage = 
                "The --databases option can only be used while creating "
                "backups.";
        
            m_exitStatus = BadOptions;
            return false;
        }
    }

    /*
     * The --memory= should has an integer argument other than 0.
     */
    if (hasMemory())
    {
        if (memory().toInt() <= 0)
        {
            m_errorMessage = 
                "The argument for the --memory option should be "
                "a positive integer.";

            m_exitStatus = BadOptions;
            return false;
        }
    }

    return true;
}

/**
 * \returns True if the command line options seem to be ok.
 */
bool
S9sOptions::checkOptionsJob()
{
    int countOptions = 0;

    if (isHelpRequested())
        return true;

    /*
     * Checking if multiple operations are requested.
     */
    if (isListRequested())
        countOptions++;

    if (isStuckRequested())
        countOptions++;

    if (isKillRequested())
        countOptions++;

    if (isEnableRequested())
        countOptions++;

    if (isDisableRequested())
        countOptions++;

    if (isFailRequested())
    {
        countOptions++;
    } else if (isSuccessRequested())
    {
        countOptions++;
    } else if (isCloneRequested())
    {
        if (!hasJobId())
        {
            PRINT_ERROR("The --clone option requires the --job-id=ID option.");
            return false;
        }

        countOptions++;
    } else { 
        if (isLogRequested())
            countOptions++;

        if (isWaitRequested())
            countOptions++;

        if (isFollowRequested())
            countOptions++;
    }

    if (isDeleteRequested())
    {
        if (!hasJobId())
        {
            PRINT_ERROR("The --delete option requires the --job-id=ID option.");
            return false;
        }

        countOptions++;
    }

    if (countOptions > 1)
    {
        m_errorMessage = "The main options are mutually exclusive.";
        m_exitStatus = BadOptions;
        return false;
    } else if (countOptions == 0)
    {
        m_errorMessage = "One of the main options is mandatory.";
        m_exitStatus = BadOptions;
        return false;
    }

    return true;
}

/**
 * \returns True if the command line options seem to be ok for "cluster" mode.
 */
bool
S9sOptions::checkOptionsCluster()
{
    int countOptions = 0;

    if (isHelpRequested())
        return true;

    /*
     * Checking if multiple operations are requested.
     */
    if (isListRequested())
        countOptions++;
    
    if (isStatRequested())
        countOptions++;

    if (isCreateRequested())
        countOptions++;

    if (isSyncRequested())
        countOptions++;

    if (isPingRequested())
        countOptions++;
    
    if (isPromoteSlaveRequested())
        countOptions++;
    
    if (isDemoteNodeRequested())
        countOptions++;

    if (isRollingRestartRequested())
        countOptions++;
    
    if (isCollectLogsRequested())
        countOptions++;
    
    if (isImportConfigRequested())
        countOptions++;
    
    if (isEnableSslRequested())
        countOptions++;
    
    if (isDisableSslRequested())
        countOptions++;
    
    if (isSetupAuditLoggingRequested())
        countOptions++;
    
    if (isCreateReportRequested())
        countOptions++;

    if (isDeployAgentsRequested())
        countOptions++;

    if (isSetupLogRotateRequested())
        countOptions++;

    if (isAddNodeRequested())
        countOptions++;

    if (isAddShardRequested())
        countOptions++;

    if (isReinstallNodeRequested())
        countOptions++;

    if (isReconfigureNodeRequested())
        countOptions++;
    
    if (isChangeConfigRequested())
        countOptions++;

    if (isRemoveNodeRequested())
        countOptions++;

    if (isRemoveShardRequested())
        countOptions++;

    if (isEditShardRequested())
    {
        countOptions++;
    }

    if (isDropRequested())
        countOptions++;

    if (isStopRequested())
        countOptions++;

    if (isStartRequested())
        countOptions++;

    if (isCreateAccountRequested())
        countOptions++;
    
    if (isGrantRequested())
        countOptions++;

    if (isCheckHostsRequested())
        countOptions++;

    if (isDeleteAccountRequested())
        countOptions++;

    if (isCreateDatabaseRequested())
        countOptions++;
    
    if (isDeleteDatabaseRequested())
        countOptions++;

    if (isAvailableUpgradesRequested())
        countOptions++;

    if (isUpgradeClusterRequested())
        countOptions++;

    if (isCheckPkgUpgradesRequested())
        countOptions++;
    
    if (isListDatabasesRequested())
        countOptions++;
    
    if (isListConfigRequested())
        countOptions++;
    
    if (isRegisterRequested())
        countOptions++;
    
    if (isSetReadOnlyRequested())
        countOptions++;
    
    if (isSetReadWriteRequested())
        countOptions++;
    
    if (isEnableRecoveryRequested())
        countOptions++;
    
    if (isDisableRecoveryRequested())
        countOptions++;
    
    if (isUsr1Requested())
        countOptions++;

    if (isDeployCmonAgentsRequested())
        countOptions++;

    if (isUninstallCmonAgentsRequested())
        countOptions++;

    if (isAddPublicationRequested())
        countOptions++;

    if (isModifyPublicationRequested())
        countOptions++;

    if (isDropPublicationRequested())
        countOptions++;

    if (isListPublicationsRequested())
        countOptions++;

    if (isAddSubscriptionRequested())
        countOptions++;

    if (isModifySubscriptionRequested())
        countOptions++;

    if (isDropSubscriptionRequested())
        countOptions++;

    if (isListSubscriptionsRequested())
        countOptions++;

    if(isRenewCertRequested())
        countOptions++;

    if (countOptions > 1)
    {
        m_errorMessage = "The main options are mutually exclusive.";
        m_exitStatus = BadOptions;
        return false;
    } else if (countOptions == 0)
    {
        m_errorMessage = "One of the main options is mandatory.";
        m_exitStatus = BadOptions;
        return false;
    }

    /*
     * Using the --databases is missleading when not creating new backup: the
     * user might think it is possible to restore one database of an archive.
     */
    if (!databases().empty())
    {
        if (isListRequested() && isRestoreRequested())
        {
            m_errorMessage = 
                "The --databases option can only be used while creating "
                "backups.";
        
            m_exitStatus = BadOptions;
            return false;
        }
    }

    if (hasOsElevation())
    {
        const auto elevation = osElevation();
        if (!elevation.empty() && elevation != "sudo" && elevation != "doas"
            && elevation != "pbrun")
        {
            m_errorMessage.sprintf(
                    "Unrecognized elevation option \"%s\". Valid "
                    "--os-elevation options are: sudo, doas, pbrun.",
                    STR(elevation));
            m_exitStatus = BadOptions;
            return false;
        }
    }

    if (shardId() > 0 && !isAddNodeRequested() && !isRemoveShardRequested() &&
            !isEditShardRequested())
    {
        m_errorMessage =
            "The --shard-id option can only be used with --add-node, "
            "--remove-shard or --edit-shard.";

        m_exitStatus = BadOptions;
        return false;
    }

    if (isRemoveShardRequested() && shardId() <= 0)
    {
        m_errorMessage =
            "The --remove-shard option needs --shard-id to name the shard "
            "to remove.";

        m_exitStatus = BadOptions;
        return false;
    }

    if (isEditShardRequested() && shardId() <= 0)
    {
        m_errorMessage =
            "The --edit-shard option needs --shard-id to name the shard "
            "to change.";

        m_exitStatus = BadOptions;
        return false;
    }

    if (isEditShardRequested() && !hasShardWeight())
    {
        m_errorMessage =
            "The --edit-shard option needs --weight to give the new weight "
            "of the shard.";

        m_exitStatus = BadOptions;
        return false;
    }

    if (hasShardWeight() && !isEditShardRequested())
    {
        m_errorMessage =
            "The --weight option can only be used with --edit-shard.";

        m_exitStatus = BadOptions;
        return false;
    }

    if (isRemoveShardRequested() && unregisterOnly())
    {
        m_errorMessage =
            "The --unregister-only option can not be used with "
            "--remove-shard.";

        m_exitStatus = BadOptions;
        return false;
    }

    if (isDropRowsRequested() && !isRemoveShardRequested())
    {
        m_errorMessage =
            "The --drop-rows option can only be used with --remove-shard.";

        m_exitStatus = BadOptions;
        return false;
    }

    return true;
}

/**
 * \returns True if the command line options seem to be ok for "cluster" mode.
 */
bool
S9sOptions::checkOptionsContainer()
{
    int countOptions = 0;

    if (isHelpRequested())
        return true;

    /*
     * Checking if multiple operations are requested.
     */
    if (isListRequested())
        countOptions++;
    
    if (isStatRequested())
        countOptions++;

    if (isCreateRequested())
        countOptions++;

    if (isDeleteRequested())
        countOptions++;

    if (isStopRequested())
        countOptions++;

    if (isStartRequested())
        countOptions++;

    if (countOptions > 1)
    {
        m_errorMessage = "The main options are mutually exclusive.";
        m_exitStatus = BadOptions;
        return false;
    } else if (countOptions == 0)
    {
        m_errorMessage = "One of the main options is mandatory.";
        m_exitStatus = BadOptions;
        return false;
    }

    /*
     * Using the --databases is missleading when not creating new backup: the
     * user might think it is possible to restore one database of an archive.
     */
    if (!databases().empty())
    {
        if (isListRequested() && isRestoreRequested())
        {
            m_errorMessage = 
                "The --databases option can only be used while creating "
                "backups.";
        
            m_exitStatus = BadOptions;
            return false;
        }
    }

    return true;
}
/**
 * \returns True if the command line options seem to be ok.
 */
bool
S9sOptions::checkOptionsNode()
{
    int countOptions = 0;

    if (isHelpRequested())
        return true;

    /*
     * Checking if multiple operations are requested.
     */
    if (isListRequested())
        countOptions++;
    
    if (isPullConfigRequested())
        countOptions++;
    
    if (isPushConfigRequested())
        countOptions++;
    
    if (isSetRequested())
        countOptions++;
    
    if (isStatRequested())
        countOptions++;
    
    if (isWatchRequested())
        countOptions++;

    if (isListConfigRequested())
        countOptions++;
    
    if (isChangeConfigRequested())
        countOptions++;
    
    if (isUnsetConfigRequested())
        countOptions++;
    
    if (isStartRequested())
        countOptions++;
    
    if (isStopRequested())
        countOptions++;
    
    if (isRestartRequested())
        countOptions++;

    if (isRebootRequested())
        countOptions++;

    if (isUnregisterRequested())
        countOptions++;
    
    if (isInspectRequested())
        countOptions++;
    
    if (isRegisterRequested())
        countOptions++;
    
    if (isSetReadOnlyRequested())
        countOptions++;
    
    if (isSetReadWriteRequested())
        countOptions++;
    
    if (isEnableBinaryLogging())
        countOptions++;

    if (isConfigureWal())
        countOptions++;

    if (countOptions > 1)
    {
        m_errorMessage = "Main command line options are mutually exclusive.";
        m_exitStatus = BadOptions;

        return false;
    } else if (countOptions == 0)
    {
        m_errorMessage = "One main option is required.";
        m_exitStatus = BadOptions;

        return false;
    }

    /*
     * Checking mandatory and optional arguments for --configure-wal.
     */
    if (isConfigureWal())
    {
        if (!hasClusterIdOption())
        {
            m_errorMessage =
                    "The --cluster-id option is required for "
                    "--configure-wal.";

            m_exitStatus = BadOptions;
            return false;
        }

        if (nodes().empty())
        {
            m_errorMessage =
                    "The --nodes option is required for "
                    "--configure-wal.";

            m_exitStatus = BadOptions;
            return false;
        }

        if (summarizeWal().empty() && archiveMode().empty())
        {
            m_errorMessage =
                    "At least one of --summarize-wal or --archive-mode "
                    "is required for --configure-wal.";

            m_exitStatus = BadOptions;
            return false;
        }
    }

    return true;
}

/**
 * \returns True if the command line options seem to be ok.
 */
bool
S9sOptions::checkOptionsMaintenance()
{
    int countOptions = 0;

    if (isHelpRequested())
        return true;

    /*
     * Checking if multiple operations are requested.
     */
    if (isListRequested())
        countOptions++;
    
    if (isCurrentRequested())
        countOptions++;
    
    if (isNextRequested())
        countOptions++;
    
    if (isCreateRequested())
        countOptions++;
    
    if (isDeleteRequested())
        countOptions++;
    
    if (isCreateWithJobRequested())
        countOptions++;

    if (countOptions > 1)
    {
        m_errorMessage = 
            "The --list, --create and --delete options are mutually"
            " exclusive.";

        m_exitStatus = BadOptions;

        return false;
    } else if (countOptions == 0)
    {
        m_errorMessage = 
            "One of the --list, --create and --delete options is mandatory.";

        m_exitStatus = BadOptions;

        return false;
    }

    return true;
}

/**
 * \returns True if the command line options seem to be ok.
 */
bool
S9sOptions::checkOptionsUser()
{
    int countOptions = 0;

    if (isHelpRequested())
        return true;

    /*
     * Checking if multiple operations are requested.
     */
    if (isListRequested())
        countOptions++;
    
    if (isListGroupsRequested())
        countOptions++;
    
    if (isCreateRequested())
        countOptions++;
    
    if (isDeleteRequested())
        countOptions++;
    
    if (isSetRequested())
        countOptions++;
    
    if (isChangePasswordRequested())
        countOptions++;
    
    if (isWhoAmIRequested())
        countOptions++;

    if (isListKeysRequested())
        countOptions++;
    
    if (isAddKeyRequested())
        countOptions++;
    
    if (isStatRequested())
        countOptions++;
    
    if (isEnableRequested())
        countOptions++;
    
    if (isSetGroupRequested())
        countOptions++;
    
    if (isAddToGroupRequested())
        countOptions++;
    
    if (isRemoveFromGroupRequested())
        countOptions++;
    
    if (isPasswordResetRequested())
        countOptions++;

    if (setUserPreferencesRequested())
        countOptions++;

    if (getUserPreferencesRequested())
        countOptions++;

    if (deleteUserPreferencesRequested())
        countOptions++;

    if (isDisableRequested())
        countOptions++;

    if (countOptions > 1)
    {
        m_errorMessage = "The main options are mutually exclusive.";
        m_exitStatus = BadOptions;
        return false;
    } else if (countOptions == 0)
    {
        m_errorMessage = "One of the main options is mandatory.";
        m_exitStatus = BadOptions;
        return false;
    }

    return true;
}

/**
 * \returns True if the command line options seem to be ok.
 */
bool
S9sOptions::checkOptionsGroup()
{
    int countOptions = 0;

    if (isHelpRequested())
        return true;

    /*
     * Checking if multiple operations are requested.
     */
    if (isListRequested())
        countOptions++;
    
    if (isCreateRequested())
        countOptions++;
    
    if (isDeleteRequested())
        countOptions++;

    if (countOptions > 1)
    {
        m_errorMessage = "The main options are mutually exclusive.";
        m_exitStatus = BadOptions;
        return false;
    } else if (countOptions == 0)
    {
        m_errorMessage = "One of the main options is mandatory.";
        m_exitStatus = BadOptions;
        return false;
    }

    return true;
}

/**
 * \returns True if the command line options seem to be ok.
 */
bool
S9sOptions::checkOptionsAccount()
{
    int countOptions = 0;

    if (isHelpRequested())
        return true;

    /*
     * Checking if multiple operations are requested.
     */
    if (isListRequested())
        countOptions++;
    
    if (isListGroupsRequested())
        countOptions++;
    
    if (isCreateRequested())
        countOptions++;
    
    if (isGrantRequested())
        countOptions++;
    
    if (isRevokeRequested())
        countOptions++;
    
    if (isUpdateRequested())
        countOptions++;

    if (isDeleteRequested())
        countOptions++;

    if (isLockRequested())
        countOptions++;

    if (isUnlockRequested())
        countOptions++;

    if (isSetRequested())
        countOptions++;

    if (isChangePasswordRequested())
        countOptions++;

    if (isWhoAmIRequested())
        countOptions++;

    if (isListKeysRequested())
        countOptions++;

    if (isAddKeyRequested())
        countOptions++;

    if (countOptions > 1)
    {
        m_errorMessage = "The main options are mutually exclusive.";
        m_exitStatus = BadOptions;

        return false;
    } else if (countOptions == 0)
    {
        m_errorMessage = "One of the main options is mandatory.";
        m_exitStatus = BadOptions;

        return false;
    }

    if ((isLockRequested() || isUnlockRequested() || isUpdateRequested()) &&
            account().userName().empty())
    {
        m_errorMessage = "Account name is not provided.";
        m_exitStatus = BadOptions;

        return false;
    }

    if (isUpdateRequested() && account().password().empty())
    {
        m_errorMessage = "The new password is not provided (--account=USER:PASSWORD).";
        m_exitStatus = BadOptions;

        return false;
    }

    return true;
}

/**
 * \returns True if the command line options seem to be ok.
 */
bool
S9sOptions::checkOptionsProcess()
{
    int countOptions = 0;

    if (isHelpRequested())
        return true;

    /*
     * Checking if multiple operations are requested.
     */
    if (isListRequested())
        countOptions++;
    
    if (isTopRequested())
        countOptions++;

    if (isListQueriesRequested())
        countOptions++;

    if (isTopQueriesRequested())
        countOptions++;
    
    if (isListDigestsRequested())
        countOptions++;

    if (isTopDigestsRequested())
        countOptions++;

    if (countOptions > 1)
    {
        m_errorMessage = 
            "The --list and --top options are mutually"
            " exclusive.";

        m_exitStatus = BadOptions;

        return false;
    } else if (countOptions == 0)
    {
        m_errorMessage = 
            "One of the --list and --top options is mandatory.";

        m_exitStatus = BadOptions;

        return false;
    }

    return true;
}

/**
 * Reads the command line options in the "process" mode.
 */
bool
S9sOptions::readOptionsProcess(
        int    argc,
        char  *argv[])
{
    int           c;
    struct option long_options[] =
    {
        // Generic Options
        { "batch",            no_argument,       0, OptionBatch           },
        { "cmon-user",        required_argument, 0, 'u'                   }, 
        { "color",            optional_argument, 0,  OptionColor          },
        { "config-file",      required_argument, 0,  OptionConfigFile     },
        { "controller",       required_argument, 0, 'c'                   },
        { "debug",            no_argument,       0, OptionDebug           },
        { "help",             no_argument,       0, OptionHelp            },
        { "human-readable",   no_argument,       0, 'h'                   },
        { "limit",            required_argument, 0, OptionLimit           },
        { "long",             no_argument,       0, 'l'                   },
        { "no-header",        no_argument,       0, OptionNoHeader        },
        { "offset",           required_argument, 0, OptionOffset          },
        { "password",         required_argument, 0, 'p'                   }, 
        { "print-json",       no_argument,       0,  OptionPrintJson      },
        { "print-request",    no_argument,       0, OptionPrintRequest    },
        { "private-key-file", required_argument, 0, OptionPrivateKeyFile  }, 
        { "rpc-tls",          no_argument,       0, OptionRpcTls          },
        { "sort-by-memory",   no_argument,       0, OptionSortByMemory    },
        { "sort-by-time",     no_argument,       0, OptionSortByTime      },
        { "verbose",          no_argument,       0, 'v'                   },
        { "version",          no_argument,       0, 'V'                   },

        // Main Option
        { "list-digests",     no_argument,       0,  OptionListDigests    },
        { "list",             no_argument,       0, 'L'                   },
        { "list-queries",     no_argument,       0,  OptionListQueries    },
        { "top-digests",      no_argument,       0,  OptionTopDigests     },
        { "top",              no_argument,       0,  OptionTop            },
        { "top-queries",      no_argument,       0,  OptionTopQueries     },

        // Cluster information
        { "client",           required_argument, 0,  OptionClient         },
        { "cluster-id",       required_argument, 0, 'i'                   },
        { "server",           required_argument, 0,  OptionServer         },
        { "update-freq",      required_argument, 0,  OptionUpdateFreq     },

        { 0, 0, 0, 0 }
    };

    optind = 0;
    //opterr = 0;
    for (;;)
    {
        int option_index = 0;
        c = getopt_long(
                argc, argv, "hvc:t:V", 
                long_options, &option_index);

        if (c == -1)
            break;

        switch (c)
        {
            case OptionHelp:
                // --help
                m_options["help"] = true;
                break;
            
            case OptionDebug:
                // --debug
                m_options["debug"] = true;
                break;

            case 'v':
                // -v, --verbose
                m_options["verbose"] = true;
                break;
            
            case 'V':
                // -V, --version
                m_options["print-version"] = true;
                break;
            
            case 'u':
                // --cmon-user=USERNAME
                m_options["cmon_user"] = optarg;
                break;

            case 'p':
                // --password=PASSWORD
                m_options["password"] = optarg;
                break;
            
            case OptionOffset:
                // --offset=NUMBER
                m_options["offset"] = optarg;
                break;
            
            case OptionPrivateKeyFile:
                // --private-key-file=FILE
                m_options["private_key_file"] = optarg;
                break;

            case 'c':
                // -c, --controller=URL
                setController(optarg);
                break;

            case 'l':
                // -l, --long
                m_options["long"] = true;
                break;

            /*
             * Main options...
             */
            case OptionListDigests:
                // --list-digests
                m_options["list_digests"] = true;
                break;

            case 'L': 
                // --list
                m_options["list"] = true;
                break;
            
            case OptionListQueries:
                // --list-queries
                m_options["list_queries"] = true;
                break;
            
            case OptionTopDigests:
                // --top-digests
                m_options["top_digests"] = true;
                break;

            case OptionTopQueries:
                // --top-queries
                m_options["top_queries"] = true;
                break;

            case 'h':
                // -h, --human-readable
                m_options["human_readable"] = true;
                break;

            case OptionSortByMemory:
                // --sort-by-memory
                m_options["sort_by_memory"] = true;
                break;
            
            case OptionSortByTime:
                // --sort-by-time
                m_options["sort_by_time"] = true;
                break;

            case OptionConfigFile:
                // --config-file=CONFIG
                m_options["config-file"] = optarg;
                break;
            
            case OptionColor:
                // --color=COLOR
                if (optarg)
                    m_options["color"] = optarg;
                else
                    m_options["color"] = "always";
                break;

            case OptionPrintJson:
                // --print-json
                m_options["print_json"] = true;
                break;

            case OptionPrintRequest:
                // --print-request
                m_options["print_request"] = true;
                break;
            
            case OptionTop:
                // --top
                m_options["top"] = true;
                break;

            case OptionRpcTls:
                // --rpc-tls
                m_options["rpc_tls"] = true;
                break;
            
            case OptionClient:
                // --client=PATTERN
                m_options["client"] = optarg;
                break;

            case 'i':
                // -i, --cluster-id=ID
                m_options["cluster_id"] = atoi(optarg);
                break;

            case OptionServer:
                // --server=PATTERN
                m_options["server"] = optarg;
                break;

            case OptionUpdateFreq:
                // --update-freq
                m_options["update_freq"] = atoi(optarg);
                if (m_options["update_freq"].toInt() < 1)
                {
                    m_errorMessage = 
                        "Invalid value for the --update-freq option.";
                
                    m_exitStatus = BadOptions;
                    return false;
                }
                break;
            
            case OptionBatch:
                // --batch
                m_options["batch"] = true;
                break;
            
            case OptionNoHeader:
                // --no-header
                m_options["no_header"] = true;
                break;

            case OptionLimit:
                // --limit=NUMBER
                m_options["limit"] = optarg;
                break;

            case '?':
            default:
                S9S_WARNING("Unrecognized command line option.");
                {
                    if (isascii(c)) {
                        m_errorMessage.sprintf("Unknown option '%c'.", c);
                    } else {
                        m_errorMessage.sprintf("Unkown option %d.", c);
                    }
                }
                m_exitStatus = BadOptions;
                return false;
        }
    }
    
    // 
    // The first extra argument is 'process', so we leave that out.
    //
    for (int idx = optind + 1; idx < argc; ++idx)
    {
        //S9S_WARNING("argv[%3d] = %s", idx, argv[idx]);
        m_extraArguments << argv[idx];
    }

    return true;
}

/**
 * Reads the command line options in the "user" mode.
 */
bool
S9sOptions::readOptionsUser(
        int    argc,
        char  *argv[])
{
    int           c;
    struct option long_options[] =
    {
        // Generic Options
        { "help",             no_argument,       0, OptionHelp            },
        { "debug",            no_argument,       0, OptionDebug           },
        { "verbose",          no_argument,       0, 'v'                   },
        { "version",          no_argument,       0, 'V'                   },
        { "controller",       required_argument, 0, 'c'                   },
        { "password",         required_argument, 0, 'p'                   }, 
        { "private-key-file", required_argument, 0, OptionPrivateKeyFile  }, 
        { "rpc-tls",          no_argument,       0, OptionRpcTls          },
        { "long",             no_argument,       0, 'l'                   },
        { "print-json",       no_argument,       0, OptionPrintJson       },
        { "print-request",    no_argument,       0, OptionPrintRequest    },
        { "color",            optional_argument, 0, OptionColor           },
        { "config-file",      required_argument, 0, OptionConfigFile      },
        { "batch",            no_argument,       0, OptionBatch           },
        { "no-header",        no_argument,       0, OptionNoHeader        },
        { "cmon-user",        required_argument, 0, 'u'                   }, 

        // Main Options
        { "add-key",          no_argument,       0, OptionAddKey          },
        { "add-to-group",     no_argument,       0, OptionAddToGroup      },
        { "change-password",  no_argument,       0, OptionChangePassword  },
        { "create",           no_argument,       0, OptionCreate          },
        { "delete",           no_argument,       0, OptionDelete          },
        { "disable",          no_argument,       0, OptionDisable         },
        { "enable",           no_argument,       0, OptionEnable          },
        { "list-groups",      no_argument,       0, OptionListGroups      },
        { "list-keys",        no_argument,       0, OptionListKeys        },
        { "list",             no_argument,       0, 'L'                   },
        { "password-reset",   no_argument,       0, OptionPasswordReset   },
        { "remove-from-group", no_argument,      0, OptionRemoveFromGroup },
        { "set-group",        no_argument,       0, OptionSetGroup        },
        { "set",              no_argument,       0, OptionSet             },
        { "stat",             no_argument,       0, OptionStat            },
        { "whoami",           no_argument,       0, OptionWhoAmI          },
       
        // Options about the user.
        { "create-group",     no_argument,       0, OptionCreateGroup     },
        { "force-password-update", no_argument,  0, OptionForcePasswordUpdate },
        { "email-address",    required_argument, 0, OptionEmailAddress    },
        { "preferences",      no_argument,       0, OptionPreferences     },
        { "preferences-to-set",   required_argument, 0, OptionPreferencesToSet   },
        { "preferences-to-delete",required_argument, 0, OptionPreferencesToDelete},
        { "get-preferences",  no_argument,       0, OptionGetPreferences  },
        { "first-name",       required_argument, 0, OptionFirstName       },
        { "generate-key",     no_argument,       0, 'g'                   }, 
        { "group",            required_argument, 0, OptionGroup           },
        { "last-name",        required_argument, 0, OptionLastName        },
        { "new-password",     required_argument, 0, OptionNewPassword     }, 
        { "old-password",     required_argument, 0, OptionOldPassword     }, 
        { "public-key-file",  required_argument, 0, OptionPublicKeyFile   }, 
        { "public-key-name",  required_argument, 0, OptionPublicKeyName   }, 
        { "title",            required_argument, 0, OptionTitle           },
        { "token",            required_argument, 0, OptionToken           }, 
        { "user-format",      required_argument, 0, OptionUserFormat      }, 
        { "without-tags",     required_argument, 0, OptionWithoutTags     },
        { "with-tags",        required_argument, 0, OptionWithTags        },

        { 0, 0, 0, 0 }
    };

    optind = 0;
    //opterr = 0;
    for (;;)
    {
        int option_index = 0;
        c = getopt_long(
                argc, argv, "hvc:t:Vgu:", 
                long_options, &option_index);

        if (c == -1)
            break;

        switch (c)
        {
            case OptionHelp:
                // --help
                m_options["help"] = true;
                break;
            
            case OptionDebug:
                // --debug
                m_options["debug"] = true;
                break;

            case 'v':
                // -v, --verbose
                m_options["verbose"] = true;
                break;
            
            case 'V':
                // -V, --version
                m_options["print-version"] = true;
                break;

            case 'c':
                // -c, --controller=URL
                setController(optarg);
                break;

            case 'l':
                // -l, --long
                m_options["long"] = true;
                break;

            case OptionConfigFile:
                // --config-file=CONFIG
                m_options["config-file"] = optarg;
                break;
            
            case OptionBatch:
                // --batch
                m_options["batch"] = true;
                break;
            
            case OptionNoHeader:
                // --no-header
                m_options["no_header"] = true;
                break;
            
            case OptionColor:
                // --color=COLOR
                if (optarg)
                    m_options["color"] = optarg;
                else
                    m_options["color"] = "always";
                break;

            case OptionPrintJson:
                // --print-json
                m_options["print_json"] = true;
                break;

            case OptionPrintRequest:
                // --print-request
                m_options["print_request"] = true;
                break;
            
            case OptionRpcTls:
                // --rpc-tls
                m_options["rpc_tls"] = true;
                break;

            case 'u':
                // --cmon-user=USERNAME
                m_options["cmon_user"] = optarg;
                break;
            
            case 'p':
                // --password=PASSWORD
                m_options["password"] = optarg;
                break;
            
            case OptionPrivateKeyFile:
                // --private-key-file=FILE
                m_options["private_key_file"] = optarg;
                break;

            case 'g':
                // --generate-key
                m_options["generate_key"] = true;
                break;

            case OptionCreate:
                // --create
                m_options["create"] = true;
                break;
            
            case OptionDelete:
                // --delete
                m_options["delete"] = true;
                break;
 
            case 'L': 
                // --list
                m_options["list"] = true;
                break;

            case OptionListGroups:
                // --list-groups
                m_options["list-groups"] = true;
                break;

            case OptionListKeys:
                // --list-keys
                m_options["list_keys"] = true;
                break;
            
            case OptionAddKey:
                // --add-keys
                m_options["add_key"] = true;
                break;
            
            case OptionAddToGroup:
                // --add-to-group
                m_options["add_to_group"] = true;
                break;

            case OptionWhoAmI:
                // --whoami
                m_options["whoami"] = true;
                break;
            
            case OptionStat:
                // --stat
                m_options["stat"] = true;
                break;
            
            case OptionEnable:
                // --enable
                m_options["enable"] = true;
                break;
            
            case OptionDisable:
                // --disable
                m_options["disable"] = true;
                break;

            case OptionSet:
                // --set
                m_options["set"]  = true;
                break;
            
            case OptionSetGroup:
                // --set-group
                m_options["set_group"]  = true;
                break;
           
            case OptionChangePassword:
                // --change-password
                m_options["change_password"] = true;
                break;
           
            case OptionPasswordReset:
                // --password-reset
                m_options["password_reset"] = true;
                break;

            case OptionRemoveFromGroup:
                // --remove-from-group
                m_options["remove_from_group"] = true;
                break;

            case OptionPreferences:
                // --preferences
                m_options["preferences"] = true;
                break;

            case OptionPreferencesToSet:
                // --preferences-to-set="key1=value1;key2=value2"
                m_options["preferences_to_set"] = optarg;
                break;

            case OptionGetPreferences:
                // --get-preferences
                m_options["get_preferences"] = true;
                break;

            case OptionPreferencesToDelete:
                // --preferences-to-delete="key1;key2"
                m_options["preferences_to_delete"] = optarg;
                break;

            /*
             * Other options.
             */
            case OptionGroup:
                // --group=GROUPNAME
                m_options["group"] = optarg;
                break;
            
            case OptionCreateGroup:
                // --create-group
                m_options["create_group"] = true;
                break;

            case OptionForcePasswordUpdate:
                // --force-password-update
                m_options["force_password_update"] = true;
                break;
            
            case OptionFirstName:
                // --first-name=FIRSTNAME
                m_options["first_name"] = optarg;
                break;
            
            case OptionLastName:
                // --last-name=FIRSTNAME
                m_options["last_name"] = optarg;
                break;
            
            case OptionTitle:
                // --title=TITLE
                m_options["title"] = optarg;
                break;
            
            case OptionToken:
                // --token=TOKEN
                m_options["token"] = optarg;
                break;
            
            case OptionEmailAddress:
                // --email-address=ADDRESSS
                m_options["email_address"] = optarg;
                break;

            case OptionUserFormat:
                // --user-format=VALUE
                m_options["user_format"] = optarg;
                break;
           
            case OptionOldPassword:
                // --old-password=PASSWORD
                m_options["old_password"] = optarg;
                break;
            
            case OptionNewPassword:
                // --new-password=PASSWORD
                m_options["new_password"] = optarg;
                break;

            case OptionPublicKeyFile:
                // --public-key-file=FILE
                m_options["public_key_file"] = optarg;
                break;
            
            case OptionPublicKeyName:
                // --public-key-name=FILE
                m_options["public_key_name"] = optarg;
                break;
            
            case OptionWithTags:
                // --with-tags=one;two
                setWithTags(optarg);
                break;
            
            case OptionWithoutTags:
                // --without-tags=one;two
                setWithoutTags(optarg);
                break;
            
            case '?':
            default:
                S9S_WARNING("Unrecognized command line option.");
                {
                    if (isascii(c)) {
                        m_errorMessage.sprintf("Unknown option '%c'.", c);
                    } else {
                        m_errorMessage.sprintf("Unkown option %d.", c);
                    }
                }
                m_exitStatus = BadOptions;
                return false;
        }
    }

    // 
    // The first extra argument is 'user', so we leave that out.
    //
    for (int idx = optind + 1; idx < argc; ++idx)
    {
        //S9S_WARNING("argv[%3d] = %s", idx, argv[idx]);
        m_extraArguments << argv[idx];
    }

    return true;
}

/**
 * Reads the command line options in the "group" mode.
 */
bool
S9sOptions::readOptionsGroup(
        int    argc,
        char  *argv[])
{
    int           c;
    struct option long_options[] =
    {
        // Generic Options
        { "help",             no_argument,       0, OptionHelp            },
        { "debug",            no_argument,       0, OptionDebug           },
        { "verbose",          no_argument,       0, 'v'                   },
        { "version",          no_argument,       0, 'V'                   },
        { "controller",       required_argument, 0, 'c'                   },
        { "password",         required_argument, 0, 'p'                   }, 
        { "private-key-file", required_argument, 0, OptionPrivateKeyFile  }, 
        { "rpc-tls",          no_argument,       0, OptionRpcTls          },
        { "long",             no_argument,       0, 'l'                   },
        { "print-json",       no_argument,       0, OptionPrintJson       },
        { "print-request",    no_argument,       0, OptionPrintRequest    },
        { "color",            optional_argument, 0, OptionColor           },
        { "config-file",      required_argument, 0, OptionConfigFile      },
        { "batch",            no_argument,       0, OptionBatch           },
        { "no-header",        no_argument,       0, OptionNoHeader        },
        { "cmon-user",        required_argument, 0, 'u'                   }, 

        // Main Options
        { "create",           no_argument,       0, OptionCreate          },
        { "delete",           no_argument,       0, OptionDelete          },
        { "list",             no_argument,       0, 'L'                   },

        { 0, 0, 0, 0 }
    };

    optind = 0;
    //opterr = 0;
    for (;;)
    {
        int option_index = 0;
        c = getopt_long(
                argc, argv, "hvc:t:Vgu:", 
                long_options, &option_index);

        if (c == -1)
            break;

        switch (c)
        {
            case OptionHelp:
                // --help
                m_options["help"] = true;
                break;
            
            case OptionDebug:
                // --debug
                m_options["debug"] = true;
                break;

            case 'v':
                // -v, --verbose
                m_options["verbose"] = true;
                break;
            
            case 'V':
                // -V, --version
                m_options["print-version"] = true;
                break;

            case 'c':
                // -c, --controller=URL
                setController(optarg);
                break;

            case 'l':
                // -l, --long
                m_options["long"] = true;
                break;

            case OptionConfigFile:
                // --config-file=CONFIG
                m_options["config-file"] = optarg;
                break;
            
            case OptionBatch:
                // --batch
                m_options["batch"] = true;
                break;
            
            case OptionNoHeader:
                // --no-header
                m_options["no_header"] = true;
                break;
            
            case OptionColor:
                // --color=COLOR
                if (optarg)
                    m_options["color"] = optarg;
                else
                    m_options["color"] = "always";
                break;

            case OptionPrintJson:
                // --print-json
                m_options["print_json"] = true;
                break;

            case OptionPrintRequest:
                // --print-request
                m_options["print_request"] = true;
                break;
            
            case OptionRpcTls:
                // --rpc-tls
                m_options["rpc_tls"] = true;
                break;

            case 'u':
                // --cmon-user=USERNAME
                m_options["cmon_user"] = optarg;
                break;
            
            case 'p':
                // --password=PASSWORD
                m_options["password"] = optarg;
                break;
            
            case OptionPrivateKeyFile:
                // --private-key-file=FILE
                m_options["private_key_file"] = optarg;
                break;

            /*
             * Main options.
             */
            case OptionCreate:
                // --create
                m_options["create"] = true;
                break;
            
            case OptionDelete:
                // --delete
                m_options["delete"] = true;
                break;
 
            case 'L': 
                // --list
                m_options["list"] = true;
                break;

            /*
             * Other options.
             */ 
            case '?':
            default:
                S9S_WARNING("Unrecognized command line option.");
                {
                    if (isascii(c)) {
                        m_errorMessage.sprintf("Unknown option '%c'.", c);
                    } else {
                        m_errorMessage.sprintf("Unkown option %d.", c);
                    }
                }
                m_exitStatus = BadOptions;
                return false;
        }
    }

    // 
    // The first extra argument is 'user', so we leave that out.
    //
    for (int idx = optind + 1; idx < argc; ++idx)
    {
        //S9S_WARNING("argv[%3d] = %s", idx, argv[idx]);
        m_extraArguments << argv[idx];
    }

    return true;
}

/**
 * Reads the command line options in the "user" mode.
 */
bool
S9sOptions::readOptionsAccount(
        int    argc,
        char  *argv[])
{
    int           c;
    struct option long_options[] =
    {
        // Generic Options
        { "help",             no_argument,       0, OptionHelp            },
        { "debug",            no_argument,       0, OptionDebug           },
        { "verbose",          no_argument,       0, 'v'                   },
        { "version",          no_argument,       0, 'V'                   },
        { "controller",       required_argument, 0, 'c'                   },
        { "password",         required_argument, 0, 'p'                   }, 
        { "private-key-file", required_argument, 0, OptionPrivateKeyFile  }, 
        { "rpc-tls",          no_argument,       0, OptionRpcTls          },
        { "long",             no_argument,       0, 'l'                   },
        { "print-json",       no_argument,       0, OptionPrintJson       },
        { "print-request",    no_argument,       0, OptionPrintRequest    },
        { "color",            optional_argument, 0, OptionColor           },
        { "config-file",      required_argument, 0, OptionConfigFile      },
        { "batch",            no_argument,       0, OptionBatch           },
        { "no-header",        no_argument,       0, OptionNoHeader        },
        { "cmon-user",        required_argument, 0, 'u'                   }, 

        // Main Option
        { "create",           no_argument,       0, OptionCreate          },
        { "delete",           no_argument,       0, OptionDelete          },
        { "grant",            no_argument,       0, OptionGrant           },
        { "list",             no_argument,       0, 'L'                   },
        { "revoke",           no_argument,       0, OptionRevoke          },
        { "lock",             no_argument,       0, OptionLock            },
        { "unlock",           no_argument,       0, OptionUnlock          },
        { "update",           no_argument,       0, OptionUpdateAccount   },

        // Cluster information
        { "cluster-id",       required_argument, 0, 'i'                   },
        { "cluster-name",     required_argument, 0, 'n'                   },
       
        // Options about the user.
        { "account",          required_argument, 0, OptionAccount,        },
        { "private",          no_argument,       0, OptionPrivate         },
        { "privileges",       required_argument, 0, OptionPrivileges      },
        { "with-database",    no_argument,       0, OptionWithDatabase    },
        { "limit",            required_argument, 0, OptionLimit           },
        { "offset",           required_argument, 0, OptionOffset          },
        { "force",            no_argument,       0, OptionForce           },

        { 0, 0, 0, 0 }
    };

    optind = 0;
    //opterr = 0;
    for (;;)
    {
        int option_index = 0;
        c = getopt_long(
                argc, argv, "hvc:t:Vgu:", 
                long_options, &option_index);

        if (c == -1)
            break;

        switch (c)
        {
            case OptionHelp:
                // --help
                m_options["help"] = true;
                break;
            
            case OptionDebug:
                // --debug
                m_options["debug"] = true;
                break;

            case 'v':
                // -v, --verbose
                m_options["verbose"] = true;
                break;
            
            case 'V':
                // -V, --version
                m_options["print-version"] = true;
                break;

            case 'c':
                // -c, --controller=URL
                setController(optarg);
                break;

            case 'l':
                // -l, --long
                m_options["long"] = true;
                break;

            case OptionConfigFile:
                // --config-file=CONFIG
                m_options["config-file"] = optarg;
                break;
            
            case OptionBatch:
                // --batch
                m_options["batch"] = true;
                break;
            
            case OptionNoHeader:
                // --no-header
                m_options["no_header"] = true;
                break;
            
            case OptionColor:
                // --color=COLOR
                if (optarg)
                    m_options["color"] = optarg;
                else
                    m_options["color"] = "always";
                break;

            case OptionPrintJson:
                // --print-json
                m_options["print_json"] = true;
                break;

            case OptionPrintRequest:
                // --print-request
                m_options["print_request"] = true;
                break;
            
            case OptionRpcTls:
                // --rpc-tls
                m_options["rpc_tls"] = true;
                break;

            case 'u':
                // --cmon-user=USERNAME
                m_options["cmon_user"] = optarg;
                break;
            
            case 'p':
                // --password=PASSWORD
                m_options["password"] = optarg;
                break;
            
            case OptionPrivateKeyFile:
                // --private-key-file=FILE
                m_options["private_key_file"] = optarg;
                break;
            
            case 'i':
                // -i, --cluster-id=ID
                m_options["cluster_id"] = atoi(optarg);
                break;
            
            case 'n':
                // -n, --cluster-name=NAME
                m_options["cluster_name"] = optarg;
                break;

            case OptionCreate:
                // --create
                m_options["create"] = true;
                break;
 
            case 'L': 
                // --list
                m_options["list"] = true;
                break;

            case OptionListKeys:
                // --list-keys
                m_options["list_keys"] = true;
                break;
            
            case OptionAddKey:
                // --list-keys
                m_options["add_key"] = true;
                break;
            
            case OptionGrant:
                // --grant
                m_options["grant"] = true;
                break;
            
            case OptionRevoke:
                // --revoke
                m_options["revoke"] = true;
                break;

            case OptionUpdateAccount:
                // --update
                m_options["update"] = true;
                break;

            case OptionDelete:
                // --delete
                m_options["delete"] = true;
                break;

            case OptionLock:
                // --lock
                m_options["lock"] = true;
                break;

            case OptionUnlock:
                // --unlock
                m_options["unlock"] = true;
                break;

            case OptionSet:
                // --set
                m_options["set"]  = true;
                break;

            case OptionChangePassword:
                // --change-password
                m_options["change_password"] = true;
                break;

            case OptionUserFormat:
                // --user-format=VALUE
                m_options["user_format"] = optarg;
                break;
           
            case OptionOldPassword:
                // --old-password=PASSWORD
                m_options["old_password"] = optarg;
                break;
            
            case OptionNewPassword:
                // --new-password=PASSWORD
                m_options["new_password"] = optarg;
                break;

            case OptionPublicKeyFile:
                // --public-key-file=FILE
                m_options["public_key_file"] = optarg;
                break;
            
            case OptionPublicKeyName:
                // --public-key-name=FILE
                m_options["public_key_name"] = optarg;
                break;
           
            /*
             * Options about the account.
             */
            case OptionAccount:
                // --account=USERNAME
                if (!setAccount(optarg))
                    return false;
                break;

            case OptionPrivate:
                // --private
                m_options["private"] = true;
                break;

            case OptionWithDatabase:
                // --with-database
                m_options["with_database"] = true;
                break;
 
            case OptionPrivileges:
                // --privileges=PRIVILEGES
                m_options["privileges"] = optarg;
                break;
            
            case OptionLimit:
                // --limit=NUMBER
                m_options["limit"] = optarg;
                break;
            
            case OptionOffset:
                // --offset=NUMBER
                m_options["offset"] = optarg;
                break;

            case OptionForce:
                // --force
                m_options["force"] = true;
                break;

            case '?':
            default:
                S9S_WARNING("Unrecognized command line option.");
                {
                    if (isascii(c)) {
                        m_errorMessage.sprintf("Unknown option '%c'.", c);
                    } else {
                        m_errorMessage.sprintf("Unkown option %d.", c);
                    }
                }
                m_exitStatus = BadOptions;
                return false;
        }
    }

    // 
    // The first extra argument is 'user', so we leave that out.
    //
    for (int idx = optind + 1; idx < argc; ++idx)
    {
        //S9S_WARNING("argv[%3d] = %s", idx, argv[idx]);
        m_extraArguments << argv[idx];
    }

    return true;
}

/**
 * Reads the command line options for the maintenance mode.
 */
bool
S9sOptions::readOptionsMaintenance(
        int    argc,
        char  *argv[])
{
    int           c;
    struct option long_options[] =
    {
        // Generic Options
        { "help",             no_argument,       0, OptionHelp            },
        { "debug",            no_argument,       0, OptionDebug           },
        { "verbose",          no_argument,       0, 'v'                   },
        { "version",          no_argument,       0, 'V'                   },
        { "cmon-user",        required_argument, 0, 'u'                   }, 
        { "password",         required_argument, 0, 'p'                   }, 
        { "private-key-file", required_argument, 0, OptionPrivateKeyFile  }, 
        { "controller",       required_argument, 0, 'c'                   },
        { "rpc-tls",          no_argument,       0, OptionRpcTls          },
        { "long",             no_argument,       0, 'l'                   },
        { "print-json",       no_argument,       0, OptionPrintJson       },
        { "print-request",    no_argument,       0, OptionPrintRequest    },
        { "color",            optional_argument, 0, OptionColor           },
        { "config-file",      required_argument, 0, OptionConfigFile      },
        { "batch",            no_argument,       0, OptionBatch           },
        { "no-header",        no_argument,       0, OptionNoHeader        },
        { "date-format",      required_argument, 0, OptionDateFormat      },
        { "full-uuid",        no_argument,       0, OptionFullUuid        },

        // Main Option
        { "create",           no_argument,       0, OptionCreate          },
        { "create-with-job",  no_argument,       0, OptionCreateWithJob   },
        { "current",          no_argument,       0, OptionCurrent         },
        { "delete",           no_argument,       0, OptionDelete          },
        { "list",             no_argument,       0, 'L'                   },
        { "next",             no_argument,       0, OptionNext            },
       
        // Options about the maintenance period.
        { "begin-relative",   required_argument, 0, OptionBeginRelative   },
        { "begin",            required_argument, 0, OptionBegin           },
        { "cluster-id",       required_argument, 0, 'i'                   },
        { "end",              required_argument, 0, OptionEnd             },
        { "minutes",          required_argument, 0, OptionMinutes         },
        { "nodes",            required_argument, 0, OptionNodes           },
        { "reason",           required_argument, 0, OptionReason          },
        { "start",            required_argument, 0, OptionStart           },
        { "uuid",             required_argument, 0, OptionUuid            }, 
        
        { "job-tags",         required_argument, 0, OptionJobTags         },
        { "log",              no_argument,       0, 'G'                   },
        { "recurrence",       required_argument, 0, OptionRecurrence      },
        { "schedule",         required_argument, 0, OptionSchedule        },
        { "timeout",          required_argument, 0, OptionTimeout         },
        { "wait",             no_argument,       0, OptionWait            },

        { 0, 0, 0, 0 }
    };

    optind = 0;
    //opterr = 0;
    for (;;)
    {
        int option_index = 0;
        c = getopt_long(
                argc, argv, "hvc:t:VgGu:", 
                long_options, &option_index);

        if (c == -1)
            break;

        switch (c)
        {
            case OptionHelp:
                // --help
                m_options["help"] = true;
                break;
            
            case OptionDebug:
                // --debug
                m_options["debug"] = true;
                break;

            case 'v':
                // -v, --verbose
                m_options["verbose"] = true;
                break;
            
            case 'V':
                // -V, --version
                m_options["print-version"] = true;
                break;
            
            case 'u':
                // --cmon-user=USERNAME
                m_options["cmon_user"] = optarg;
                break;
            
            case 'p':
                // --password=PASSWORD
                m_options["password"] = optarg;
                break;
            
            case OptionPrivateKeyFile:
                // --private-key-file=FILE
                m_options["private_key_file"] = optarg;
                break;

            case 'c':
                // -c, --controller=URL
                setController(optarg);
                break;

            case OptionRpcTls:
                // --rpc-tls
                m_options["rpc_tls"] = true;
                break;

            case 'l':
                // -l, --long
                m_options["long"] = true;
                break;
            
            case OptionConfigFile:
                // --config-file=CONFIG
                m_options["config-file"] = optarg;
                break;
            
            case OptionBatch:
                // --batch
                m_options["batch"] = true;
                break;
            
            case OptionNoHeader:
                // --no-header
                m_options["no_header"] = true;
                break;

            case OptionDateFormat:
                // --date-format=FORMAT
                m_options["date_format"] = optarg;
                break;

            case OptionFullUuid:
                // --full-uuid
                m_options["full_uuid"] = true;
                break;
            
            case OptionColor:
                // --color=COLOR
                if (optarg)
                    m_options["color"] = optarg;
                else
                    m_options["color"] = "always";
                break;

            case OptionPrintJson:
                // --print-json
                m_options["print_json"] = true;
                break;

            case OptionPrintRequest:
                // --print-request
                m_options["print_request"] = true;
                break;
            
            case OptionCreate:
                // --create
                m_options["create"] = true;
                break;
            
            case OptionCreateWithJob:
                // --create-with-job
                m_options["create_with_job"] = true;
                break;

            case OptionCurrent:
                // --current
                m_options["current"] = true;
                break;

            case OptionDelete:
                // --delete
                m_options["delete"] = true;
                break;
            
            case 'L': 
                // --list
                m_options["list"] = true;
                break;
            
            case OptionNext:
                // --next
                m_options["next"] = true;
                break;
            
            /*
             *
             */
            case OptionNodes:
                // --nodes=LIST
                if (!setNodes(optarg))
                    return false;
                break;
            
            case 'i':
                // -i, --cluster-id=ID
                m_options["cluster_id"] = atoi(optarg);
                break;
            
            case OptionBeginRelative:
                // --begin-relative=ISO8601_DURATION
                m_options["begin_relative"] = optarg;
                break;

            case OptionBegin:
                // --begin=DATE
                m_options["begin"] = optarg;
                break;

            case OptionStart:
                // This is deprecated, use the --begin instead.
                // --start=DATE
                m_options["start"] = optarg;
                break;

            case OptionEnd:
                // --end=DATE
                m_options["end"] = optarg;
                break;

            case OptionMinutes:
                // --minutes=INTEGER
                m_options["minutes"] = optarg;
                break;
            
            case OptionReason:
                // --reason=STRING
                m_options["reason"] = optarg;
                break;

            case OptionUuid:
                // --uuid=UUID
                m_options["uuid"] = optarg;
                break;
           
            /*
             * Job related options.
             */
            case OptionJobTags:
                // --job-tags=LIST
                setJobTags(optarg);
                break;
 
            case 'G':
                // -G, --log
                m_options["log"] = true;
                break;
            
            case OptionRecurrence:
                // --recurrence=CRONTABSTRING
                m_options["recurrence"] = optarg;
                break;
            
            case OptionSchedule:
                // --schedule=DATETIME
                m_options["schedule"] = optarg;
                break;
            
            case OptionTimeout:
                // --timeout=SECONDS
                m_options["timeout"] = optarg;
                break;
                
            case OptionWait:
                // --wait
                m_options["wait"] = true;
                break;

            case '?':
            default:
                S9S_WARNING("Unrecognized command line option.");
                {
                    if (isascii(c)) {
                        m_errorMessage.sprintf("Unknown option '%c'.", c);
                    } else {
                        m_errorMessage.sprintf("Unkown option %d.", c);
                    }
                }
                m_exitStatus = BadOptions;
                return false;
        }
    }

    return true;
}

bool
S9sOptions::readOptionsMetaType(
        int    argc,
        char  *argv[])
{
    int           c;
    struct option long_options[] =
    {
        // Main Option
        { "help",             no_argument,       0, OptionHelp            },
        { "list-cluster-types", no_argument,     0, OptionListClusterTypes },
        { "list",             no_argument,       0, 'L'                   },
        { "list-properties",  no_argument,       0, OptionListProperties  },

        // Generic Options
        { "debug",            no_argument,       0, OptionDebug           },
        { "verbose",          no_argument,       0, 'v'                   },
        { "version",          no_argument,       0, 'V'                   },
        { "controller",       required_argument, 0, 'c'                   },
        { "password",         required_argument, 0, 'p'                   }, 
        { "private-key-file", required_argument, 0, OptionPrivateKeyFile  }, 
        { "rpc-tls",          no_argument,       0, OptionRpcTls          },
        { "long",             no_argument,       0, 'l'                   },
        { "print-json",       no_argument,       0, OptionPrintJson       },
        { "print-request",    no_argument,       0, OptionPrintRequest    },
        { "color",            optional_argument, 0, OptionColor           },
        { "config-file",      required_argument, 0, OptionConfigFile      },
        { "batch",            no_argument,       0, OptionBatch           },
        { "no-header",        no_argument,       0, OptionNoHeader        },
        { "date-format",      required_argument, 0, OptionDateFormat      },
        { "full-uuid",        no_argument,       0, OptionFullUuid        },
        { "cmon-user",        required_argument, 0, 'u'                   }, 
        
        // Type/property related options
        { "type",             required_argument, 0, OptionType            },

        { 0, 0, 0, 0 }
    };

    optind = 0;
    //opterr = 0;
    for (;;)
    {
        int option_index = 0;
        c = getopt_long(
                argc, argv, "hvc:t:VgGu:", 
                long_options, &option_index);

        if (c == -1)
            break;

        switch (c)
        {
            case OptionHelp:
                // --help
                m_options["help"] = true;
                break;
            
            case OptionDebug:
                // --debug
                m_options["debug"] = true;
                break;

            case 'v':
                // -v, --verbose
                m_options["verbose"] = true;
                break;
            
            case 'V':
                // -V, --version
                m_options["print-version"] = true;
                break;
            
            case 'u':
                // --cmon-user=USERNAME
                m_options["cmon_user"] = optarg;
                break;

            case 'c':
                // -c, --controller=URL
                setController(optarg);
                break;

            case OptionRpcTls:
                // --rpc-tls
                m_options["rpc_tls"] = true;
                break;

            case 'p':
                // --password=PASSWORD
                m_options["password"] = optarg;
                break;
            
            case OptionPrivateKeyFile:
                // --private-key-file=FILE
                m_options["private_key_file"] = optarg;
                break;
            
            case 'l':
                // -l, --long
                m_options["long"] = true;
                break;
            
            case OptionConfigFile:
                // --config-file=CONFIG
                m_options["config-file"] = optarg;
                break;
            
            case OptionBatch:
                // --batch
                m_options["batch"] = true;
                break;
            
            case OptionNoHeader:
                // --no-header
                m_options["no_header"] = true;
                break;

            case OptionDateFormat:
                // --date-format=FORMAT
                m_options["date_format"] = optarg;
                break;

            case OptionFullUuid:
                // --full-uuid
                m_options["full_uuid"] = true;
                break;
            
            case OptionColor:
                // --color=COLOR
                if (optarg)
                    m_options["color"] = optarg;
                else
                    m_options["color"] = "always";
                break;

            case OptionPrintJson:
                // --print-json
                m_options["print_json"] = true;
                break;

            case OptionPrintRequest:
                // --print-request
                m_options["print_request"] = true;
                break;
            
            case 'L': 
                // --list
                m_options["list"] = true;
                break;
           
            case OptionListProperties:
                // --list-properties
                m_options["list_properties"] = true;
                break;

            case OptionListClusterTypes:
                // --list-cluster-types
                m_options["list_cluster_types"] = true;
                break;

            case OptionType:
                // --type=NAME
                m_options["type"] = optarg;
                break;

            case '?':
            default:
                S9S_WARNING("Unrecognized command line option.");
                {
                    if (isascii(c)) {
                        m_errorMessage.sprintf("Unknown option '%c'.", c);
                    } else {
                        m_errorMessage.sprintf("Unkown option %d.", c);
                    }
                }
                m_exitStatus = BadOptions;
                return false;
        }
    }
    
    // 
    // The first extra argument is 'metatype', so we leave that out.
    //
    for (int idx = optind + 1; idx < argc; ++idx)
    {
        m_extraArguments << argv[idx];
    }

    return true;
}

/**
 * \returns True if the command line options seem to be ok.
 */
bool
S9sOptions::checkOptionsMetaType()
{
    int countOptions = 0;

    if (isHelpRequested())
        return true;

    /*
     * Checking if multiple operations are requested.
     */
    if (isListRequested())
        countOptions++;
    
    if (isListPropertiesRequested())
        countOptions++;
    
    if (isListClusterTypesRequested())
        countOptions++;
    
    if (countOptions > 1)
    {
        m_errorMessage = 
            "The --list and --list-properties options are mutually"
            " exclusive.";

        m_exitStatus = BadOptions;

        return false;
    } else if (countOptions == 0)
    {
        m_errorMessage = 
            "One of the --list, and --list-properties options is mandatory.";

        m_exitStatus = BadOptions;

        return false;
    }

    return true;
}

// Match the controller's three unsigned decimal components, with a positive
// major version and no leading zeros or package suffixes.
static bool
validElasticTarget(const S9sString &target)
{
    size_t pos = 0;
    for (int part = 0; part < 3; ++part)
    {
        if (part)
        {
            if (pos == target.size() || target[pos] != '.')
                return false;
            ++pos;
        }

        const size_t start = pos;
        unsigned     value = 0;
        while (pos < target.size() && target[pos] >= '0' && target[pos] <= '9')
        {
            const unsigned digit = target[pos++] - '0';
            if (value > (UINT_MAX - digit) / 10)
                return false;

            value = value * 10 + digit;
        }

        if (pos == start || (!part && !value)
            || (pos - start > 1 && target[start] == '0'))
            return false;
    }

    return pos == target.size();
}

/**
 * Reads the command line options in "cluster" mode.
 */
bool
S9sOptions::readOptionsCluster(
        int    argc,
        char  *argv[])
{
    int           c;
    struct option long_options[] =
    {
        // Generic Options
        { "help",             no_argument,       0, OptionHelp            },
        { "debug",            no_argument,       0, OptionDebug           },
        { "verbose",          no_argument,       0, 'v'                   },
        { "version",          no_argument,       0, 'V'                   },
        { "cmon-user",        required_argument, 0, 'u'                   }, 
        { "password",         required_argument, 0, 'p'                   }, 
        { "private-key-file", required_argument, 0, OptionPrivateKeyFile  }, 
        { "controller",       required_argument, 0, 'c'                   },
        { "rpc-tls",          no_argument,       0,  OptionRpcTls         },
        { "long",             no_argument,       0, 'l'                   },
        { "print-json",       no_argument,       0, OptionPrintJson       },
        { "print-request",    no_argument,       0, OptionPrintRequest    },
        { "color",            optional_argument, 0, OptionColor           },
        { "human-readable",   no_argument,       0, 'h'                   },
        { "config-file",      required_argument, 0, OptionConfigFile      },
        { "force",            no_argument,       0, OptionForce           },
        { "extended",         no_argument,       0, OptionExtended        },
        { "log-file",         required_argument, 0, OptionLogFile         },

        // Other options
        { "all", no_argument, 0, OptionAllPool },
        { "all-pool",         no_argument,       0, OptionAllPool         },
        { "exclude-hosts-info", optional_argument, 0, OptionExcludeHostsInfo },
        { "exclude-sheet-info", optional_argument, 0, OptionExcludeSheetInfo },
        { "include-container-info", optional_argument, 0, OptionIncludeContainerInfo },
        { "include-databases-info", optional_argument, 0, OptionIncludeDatabasesInfo },
        { "include-shards-info", optional_argument, 0, OptionIncludeShardsInfo },

        // Main Option
        { "add-node",         no_argument,       0, OptionAddNode         },
        { "add-shard",        no_argument,       0, OptionAddShard        },
        { "remove-shard",     no_argument,       0, OptionRemoveShard     },
        { "edit-shard",       no_argument,       0, OptionEditShard       },
        { "drop-rows",        no_argument,       0, OptionDropRows        },
        { "reinstall-node",   no_argument,       0, OptionReinstallNode   },
        { "reconfigure-node", no_argument,       0, OptionReconfigureNode },
        { "change-config",    no_argument,       0, OptionChangeConfig    },
        { "check-hosts",      no_argument,       0, OptionCheckHosts      },
        { "collect-logs",     no_argument,       0, OptionCollectLogs     },
        { "create-account",   no_argument,       0, OptionCreateAccount   },
        { "create-database",  no_argument,       0, OptionCreateDatabase  },
        { "delete-database",  no_argument,       0, OptionDeleteDatabase  },
        { "available-upgrades",  no_argument,    0, OptionAvailableUpgrades  },
        { "upgrade-cluster",  no_argument,       0, OptionUpgradeCluster  },
        { "elastic-upgrade-mode",
          required_argument,
          0,
          OptionElasticUpgradeMode },
        { "elastic-target-version",
          required_argument,
          0,
          OptionElasticTargetVersion },
        { "allow-downtime", no_argument, 0, OptionAllowDowntime },
        { "check-pkg-upgrades",  no_argument,    0, OptionCheckPkgUpgrades  },
        { "create",           no_argument,       0, OptionCreate          },
        { "create-report",    no_argument,       0, OptionCreateReport    },
        { "sync",             no_argument,       0, OptionSync            },
        { "delete-account",   no_argument,       0, OptionDeleteAccount   },
        { "demote-node",      no_argument,       0, OptionDemoteNode      },
        { "deploy-agents",    no_argument,       0, OptionDeployAgents    },
        { "deploy-cmonagents",no_argument,       0, OptionDeployCmonAgents},
        { "uninstall-cmonagents",no_argument,    0, OptionUninstallCmonAgents},
        { "disable-ssl",      no_argument,       0, OptionDisableSsl      },
        { "drop",             no_argument,       0, OptionDrop            },
        { "remove",           no_argument,       0, OptionDrop            },
        { "enable-ssl",       no_argument,       0, OptionEnableSsl       },
        { "grant",            no_argument,       0, OptionGrant           },
        { "revoke",           no_argument,       0, OptionRevoke          },
        { "import-config",    no_argument,       0, OptionImportConfig    },
        { "list-config",      no_argument,       0, OptionListConfig      },
        { "list-databases",   no_argument,       0, OptionListDatabases   },
        { "list",             no_argument,       0, 'L'                   },
        { "ping",             no_argument,       0, OptionPing            },
        { "promote-slave",    no_argument,       0, OptionPromoteSlave    },
        { "register",         no_argument,       0, OptionRegister        },
        { "remove-node",      no_argument,       0, OptionRemoveNode      },
        { "rolling-restart",  no_argument,       0, OptionRollingRestart  },
        { "set-read-only",    no_argument,       0, OptionSetReadOnly     },
        { "set-read-write",   no_argument,       0, OptionSetReadWrite    },
        { "setup-audit-logging", no_argument,    0, OptionSetupAudit      },
        { "audit-log-events-data", required_argument, 0, OptionAuditLogEventData },
        { "start",            no_argument,       0, OptionStart           },
        { "stat",             no_argument,       0, OptionStat            },
        { "stop",             no_argument,       0, OptionStop            },
        { "usr1",             no_argument,       0, OptionUsr1            },
        { "enable-recovery",  no_argument,       0, OptionEnableRecovery  },
        { "disable-recovery", no_argument,       0, OptionDisableRecovery },
        { "semi-sync",        required_argument, 0, OptionSemiSync        },
        { "setup-logrotate",  no_argument,       0, OptionSetupLogRotate  },

        // Options for cluster creation
        { "no-agent",         no_argument,    0, OptionNoAgent            },
        { "auto-agent",       no_argument,    0, OptionAutoAgent          },

        // Option(s) for error-report generation
        { "mask-passwords",   no_argument,       0, OptionMaskPasswords   },
        { "output-dir",       required_argument, 0, OptionOutputDir       },

        // Job Related Options
        { "batch",            no_argument,       0, OptionBatch           },
        { "job-tags",         required_argument, 0, OptionJobTags         },
        { "job-title",        required_argument, 0, OptionJobTitle        },
        { "log",              no_argument,       0, 'G'                   },
        { "no-header",        no_argument,       0, OptionNoHeader        },
        { "recurrence",       required_argument, 0, OptionRecurrence      },
        { "refresh",          no_argument,       0, OptionRefresh         },
        { "schedule",         required_argument, 0, OptionSchedule        },
        { "timeout",          required_argument, 0, OptionTimeout         },
        { "wait",             no_argument,       0, OptionWait            },

        // Special job options.
        { "backup-id",        required_argument, 0, OptionBackupId        },
        { "force",            no_argument,       0, OptionForce           },
        { "bootstrap",        no_argument,       0, OptionBootstrap       },
        { "initial-start",    no_argument,       0, OptionInitialStart    },

        // Cluster information.
        // http://52.58.107.236/cmon-docs/current/cmonjobs.html#mysql
        // https://docs.google.com/document/d/1hvPtdWJqLeu1bAk-ZiWsILtj5dLXSLmXUyJBiP7wKjk/edit#heading=h.xsnzbjxs2gss
        { "account",          required_argument, 0, OptionAccount,        },
        { "cluster-format",   required_argument, 0, OptionClusterFormat   }, 
        { "cluster-id",       required_argument, 0, 'i'                   },
        { "cluster-name",     required_argument, 0, 'n'                   },
        { "cluster-type",     required_argument, 0, OptionClusterType     },
        { "config-template",  required_argument, 0, OptionConfigTemplate  },
        { "haproxy-config-template", required_argument, 0, OptionHaProxyConfigTemplate  },
        { "datadir",          required_argument, 0, OptionDataDir         },
        { "db-admin-passwd",  required_argument, 0, OptionDbAdminPassword },
        { "db-admin",         required_argument, 0, OptionDbAdmin         },
        { "repl-user",        required_argument, 0, OptionReplUser        },
        { "repl-passwd",      required_argument, 0, OptionReplPassword    },
        { "sentinel-passwd",  required_argument, 0, OptionSentinelPassword},
        { "redis-port",       required_argument, 0, OptionRedisShardedPort},
        { "redis-bus-port",   required_argument, 0, OptionRedisShardedBusPort},
        { "valkey-port",      required_argument, 0, OptionValkeyShardedPort},
        { "valkey-bus-port",  required_argument, 0, OptionValkeyShardedBusPort},
        { "node-timeout-ms",  required_argument, 0, OptionRedisOrValkeyNodeTimeoutMs},
        { "replica-validity-factor", required_argument, 0, OptionRedisOrValkeyReplicaValidityFactor},
        { "db-name",          required_argument, 0, OptionDbName          },
        { "db-owner",         required_argument, 0, OptionDbOwner         },
        { "db-tables",        required_argument, 0, OptionDbTables         },
        { "donor",            required_argument, 0, OptionDonor           },
        { "nodes",            required_argument, 0, OptionNodes           },
        { "clusters",         required_argument, 0, OptionClusters        },
        { "no-install",       no_argument,       0, OptionNoInstall       },
        { "no-terminate",     no_argument,       0, OptionNoTerminate     },
        { "objects",          required_argument, 0, OptionObjects         },
        { "opt-group",        required_argument, 0, OptionOptGroup        },
        { "opt-name",         required_argument, 0, OptionOptName         },
        { "opt-value",        required_argument, 0, OptionOptValue        }, 
        { "os-sudo-password", required_argument, 0, OptionOsSudoPassword  },
        { "os-sudo-user",     required_argument, 0, OptionOsSudoUser      },
        { "os-elevation",     required_argument, 0, OptionOsElevation     },
        { "access-check-cmd", required_argument, 0, OptionAccessCheckCmd  },
        { "os-user",          required_argument, 0, OptionOsUser          },
        { "privileges",       required_argument, 0, OptionPrivileges      },
        { "provider-version", required_argument, 0, OptionProviderVersion },
        { "remote-cluster-id",required_argument, 0, OptionRemoteClusterId },
        { "vendor",           required_argument, 0, OptionVendor          },
        { "enterprise-token", required_argument, 0, OptionEnterpriseToken },
        { "percona-client-id", required_argument, 0, OptionPerconaClientId },
        { "percona-pro-token", required_argument, 0, OptionPerconaProToken },
        { "with-database",    no_argument,       0, OptionWithDatabase    },
        { "with-timescaledb", no_argument,       0, OptionWithTimescaleDb },
        { "ndb-data-memory-ratio",
                              required_argument, 0, OptionNdbDataMemoryRatio },
        { "upgrade-to-version",required_argument, 0, OptionUpgradeToVersion },
        { "upgrade-method",   required_argument, 0, OptionUpgradeMethod   },
        { "delete-old-node",  no_argument,       0, OptionDeleteOldNode   },
        { "upgrade-tmp-port", required_argument, 0, OptionUpgradeTmpPort  },
        { "ucs-port",         required_argument, 0, OptionUCSPort },
        { "preserve-configuration", no_argument, 0, OptionPreserveConfiguration },
        { "without-tags",     required_argument, 0, OptionWithoutTags     },
        { "with-tags",        required_argument, 0, OptionWithTags        },

        // Options for ProxySql or Maxscale
        { "admin-user",       required_argument, 0, OptionAdminUser       },
        { "admin-password",   required_argument, 0, OptionAdminPassword   },
        // Options for ProxySql
        { "monitor-user",     required_argument, 0, OptionMonitorUser     },
        { "monitor-password", required_argument, 0, OptionMonitorPassword },
        { "dont-import-accounts", no_argument,   0, OptionDontImportAccounts },
        // Options for Maxscale
        { "maxscale-mysql-user", required_argument, 0, OptionMaxscaleMysqlUser},
        { "maxscale-mysql-password", required_argument, 0, OptionMaxscaleMysqlPassword},

       
        // Options for containers.
        { "cloud",            required_argument, 0, OptionCloud           },
        { "containers",       required_argument, 0, OptionContainers      },
        { "credential-id",    required_argument, 0, OptionCredentialId    },
        { "s3-bucket",        required_argument, 0, OptionS3Bucket        },
        { "add-repo",         no_argument,       0, OptionAddRepo         },
        { "drop-repo",        required_argument, 0, OptionDropRepo        },
        { "repo-path",        required_argument, 0, OptionRepoPath        },
        { "firewalls",        required_argument, 0, OptionFirewalls       },
        { "generate-key",     no_argument,       0, 'g'                   },
        { "image",            required_argument, 0, OptionImage           },
        { "image-os-user",    required_argument, 0, OptionImageOsUser     },
           { "os-sudo-password", required_argument, 0, OptionOsSudoPassword  },
        { "os-sudo-user",     required_argument, 0, OptionOsSudoUser      },
        { "os-elevation",     required_argument, 0, OptionOsElevation     },
        { "access-check-cmd", required_argument, 0, OptionAccessCheckCmd  },
        { "os-user",          required_argument, 0, OptionOsUser          },
        { "os-key-file",      required_argument, 0, OptionOsKeyFile        },
        { "os-password",      required_argument, 0, OptionOsPassword       },
        { "os-user",          required_argument, 0, OptionOsUser           },
        { "region",           required_argument, 0, OptionRegion           },
        { "servers",          required_argument, 0, OptionServers          },
        { "subnet-id",        required_argument, 0, OptionSubnetId         },
        { "use-internal-repos", no_argument,     0, OptionUseInternalRepos },
        { "create-local-repository", no_argument,0, OptionCreateLocalRepo },
        { "local-repository", required_argument, 0, OptionLocalRepoName },

        { "keep-firewall",    no_argument,       0, OptionKeepFirewall     },
        { "volumes",          required_argument, 0, OptionVolumes          },
        { "extensions",       required_argument, 0, OptionExtensions       },
        { "pghba-rules",        required_argument, 0, OptionPgHbaRules      },
        { "pghba-preset",       required_argument, 0, OptionPgHbaPreset     },
        { "save-as-hba-preset", no_argument,       0, OptionSaveAsHbaPreset },
        { "hba-preset-name",    required_argument, 0, OptionHbaPresetName   },
        { "vpc-id",             required_argument, 0, OptionVpcId           },
        { "template",         required_argument, 0, OptionTemplate         },
        
        { "with-ssl",         no_argument,       0, OptionWithSsl          },
        { "without-ssl",      no_argument,       0, OptionWithoutSsl       },
        
        // Options for maintenance
        { "maintenance-minutes", required_argument, 0, OptionMinutes       },
        { "reason",              required_argument, 0, OptionReason        },

        // options for creation
        { "ssl-ca",              required_argument, 0, OptionSslCaFile     },
        { "ssl-pass",            required_argument, 0, OptionSslCaPass     },
        { "move-certs-dir",      required_argument, 0, OptionMoveCertsDir},
        { "ssl-cert",            required_argument, 0, OptionSslCertFile   },
        { "ssl-key",             required_argument, 0, OptionSslKeyFile    },
        
        { "virtual-ip",          required_argument, 0, OptionVirtualIp     },
        { "eth-interface",       required_argument, 0, OptionEthInterface  },
        { "virtual-router-id",   required_argument, 0, OptionVirtualRouterId },

        // Options for add cluster/node.
        { "master-delay",        required_argument, 0,  OptionMasterDelay  },
        { "shard-id",            required_argument, 0,  OptionShardId      },
        { "weight",              required_argument, 0,  OptionShardWeight  },

        // Options for remove cluster/node.
        { "uninstall",           no_argument,       0,  OptionUninstall     },
        { "unregister-only",     no_argument,       0,  OptionUnregisterOnly },
        { "remove-backups",      required_argument, 0,  OptionRemoveBackups },
        { "remove-certificates", no_argument,       0,  OptionRemoveCertificates },

        // Options for mssql
        { "license",     required_argument, 0, OptionLicense     },
        { "renew-cert",  no_argument, 0, OptionRenewCert     },


        // Opttions for elasticsearch
        { "snapshot-repository", required_argument, 0, OptionSnapshotRepo },
        { "snapshot-repo-type",  required_argument, 0, OptionSnapshotRepoType },
        { "snapshot-location",required_argument, 0, OptionSnapshotLocation},
        { "storage-host",     required_argument, 0, OptionStorageHost     },

        // Options for logical replication
        { "add-publication",    no_argument,       0, OptionAddPublication },
        { "modify-publication", no_argument,       0, OptionModifyPublication },
        { "drop-publication",   no_argument,       0, OptionDropPublication },
        { "list-publications",  no_argument,       0, OptionListPublications },
        { "add-subscription",   no_argument,       0, OptionAddSubscription },
        { "modify-subscription",no_argument,       0, OptionModifySubscription},
        { "drop-subscription",  no_argument,       0, OptionDropSubscription },
        { "list-subscriptions", no_argument,       0, OptionListSubscriptions },
        { "include-all-tables", no_argument,       0, OptionIncludeAllTables },
        { "pub-name",           required_argument, 0, OptionPublicationName },
        { "pub-db-name",        required_argument, 0, OptionPublicationDbName },
        { "new-pub-name",       required_argument, 0, OptionNewPublicationName},
        { "sub-name",           required_argument, 0, OptionSubscriptionName },
        { "sub-db-name",        required_argument, 0, OptionSubscriptionDbName },
        { "new-sub-name",       required_argument, 0, OptionNewSubscriptionName},
        { "origin",             required_argument, 0, OptionSubscriptionOrigin},
        { "copy-data",          required_argument, 0, OptionSubscriptionCopyData},
        { "subcluster-id",      required_argument, 0, OptionSubclusterId },
        { "subcluster-name",    required_argument, 0, OptionSubclusterName },
        { "disable",            no_argument,       0, OptionDisable         },
        { "enable",             no_argument,       0, OptionEnable          },

        { 0, 0, 0, 0 }
    };

    std::set<int> seen;
    struct Argument
    {
            int         code;
            const char *name;
            char       *value;
    };
    std::vector<Argument> arguments;
    bool          repeated = false;
    S9sString     idText;
    optind = 0;
    //opterr = 0;
    for (;;)
    {
        int option_index = -1;
        c = getopt_long(
                argc, argv, "hvc:t:VLli:", 
                long_options, &option_index);

        if (c == -1)
            break;

        arguments.push_back(
                { c,
                  option_index < 0 ? nullptr : long_options[option_index].name,
                  optarg });
        if (!seen.insert(c).second)
            repeated = true;
    }

    // Check eligibility before invoking a command-specific value parser,
    // even if the upgrade mode comes after the unsupported option.
    const bool elastic = seen.count(OptionElasticUpgradeMode)
            || seen.count(OptionElasticTargetVersion)
            || seen.count(OptionAllowDowntime);
    for (const auto &argument : arguments)
    {
        // Only connection, display and job metadata may accompany these flags.
        static const std::set<int> allowed = { OptionUpgradeCluster,
                                               OptionElasticUpgradeMode,
                                               OptionElasticTargetVersion,
                                               OptionAllowDowntime,
                                               'i',
                                               'c',
                                               'u',
                                               'p',
                                               'G',
                                               'h',
                                               'l',
                                               'v',
                                               OptionDebug,
                                               OptionPrivateKeyFile,
                                               OptionRpcTls,
                                               OptionPrintJson,
                                               OptionPrintRequest,
                                               OptionColor,
                                               OptionConfigFile,
                                               OptionLogFile,
                                               OptionBatch,
                                               OptionWait,
                                               OptionJobTitle,
                                               OptionJobTags };
        c                                  = argument.code;
        if (elastic && !allowed.count(c))
        {
            if (argument.name)
                m_errorMessage.sprintf(
                        "Unsupported elastic upgrade option --%s.",
                        argument.name);
            else
                m_errorMessage = "Unsupported elastic upgrade option.";
            m_exitStatus = BadOptions;
            return false;
        }
        char *optarg = argument.value;
        switch (c)
        {
            case OptionHelp:
                // --help
                m_options["help"] = true;
                break;
            
            case OptionDebug:
                // --debug
                m_options["debug"] = true;
                break;

            case 'v':
                // -v, --verbose
                m_options["verbose"] = true;
                break;
            
            case 'V':
                // -V, --version
                m_options["print-version"] = true;
                break;
            
            case 'u':
                // --cmon-user=USERNAME
                m_options["cmon_user"] = optarg;
                break;
            
            case 'p':
                // --password=PASSWORD
                m_options["password"] = optarg;
                break;

            case OptionPrivateKeyFile:
                // --private-key-file=FILE
                m_options["private_key_file"] = optarg;
                break;
            
            case 'c':
                // -c, --controller=URL
                setController(optarg);
                break;

            case 'l':
                // -l, --long
                m_options["long"] = true;
                break;

            case 'L': 
                // -L, --list
                m_options["list"] = true;
                break;
            
            case OptionStat:
                // --stat
                m_options["stat"] = true;
                break;
            
            case OptionRollingRestart:
                // --rolling-restart
                m_options["rolling_restart"] = true;
                break;

            case OptionImportConfig:
                // --import-config
                m_options["import_config"] = true;
                break;
            
            case OptionCollectLogs:
                // --collect-logs
                m_options["collect_logs"] = true;
                break;
            
            case OptionEnableSsl:
                // --enable-ssl
                m_options["enable_ssl"] = true;
                break;
            
            case OptionDisableSsl:
                // --disable-ssl
                m_options["disable_ssl"] = true;
                break;
            
            case OptionSetReadOnly:
                // --set-read-only
                m_options["set_read_only"] = true;
                break;
            
            case OptionSetReadWrite:
                // --set-read-write
                m_options["set_read_write"] = true;
                break;
            
            case OptionSetupAudit:
                // --setup-audit-logging
                m_options["setup_audit_logging"] = true;
                break;

            case OptionAuditLogEventData:
                // --audit-log-events-data
                m_options["audit_log_events_data"] = optarg;
                break;

            case OptionSetupLogRotate:
                // --setup-logrotate
                m_options["setup_logrotate"] = true;
                break;
            
            case OptionCreateReport:
                // --create-report
                m_options["create_report"] = true;
                break;

            case OptionNoAgent:
                // --no-agent
                m_options["no_agent"] = true;
                break;

            case OptionAutoAgent:
                // --auto-agent
                m_options["auto_agent"] = true;
                break;

            case OptionMaskPasswords:
                // --mask-passwords
                m_options["mask_passwords"] = true;
                break;

            case OptionDeployAgents:
                // --deploy-agents
                m_options["deploy_agents"] = true;
                break;
            
            case OptionDeployCmonAgents:
                // --deploy-cmonagents
                m_options["deploy_cmonagents"] = true;
                break;

            case OptionUninstallCmonAgents:
                // --uninstall-cmonagents
                m_options["uninstall_cmonagents"] = true;
                break;

            case OptionAddNode:
                // --add-node
                m_options["add_node"] = true;
                break;

            case OptionAddShard:
                m_options["add_shard"] = true;
                break;

            case OptionRemoveShard:
                m_options["remove_shard"] = true;
                break;

            case OptionEditShard:
                m_options["edit_shard"] = true;
                break;

            case OptionDropRows:
                m_options["drop_rows"] = true;
                break;

            case OptionReinstallNode:
                // --reinstall-node
                m_options["reinstall_node"] = true;
                break;

            case OptionReconfigureNode:
                // --reconfigure-node
                m_options["reconfigure_node"] = true;
                break;
            
            case OptionChangeConfig:
                // --change-config
                m_options["change_config"] = true;
                break;
            
            case OptionRemoveNode:
                // --remove-node
                m_options["remove_node"] = true;
                break;

            case OptionDrop:
                // --drop, --remove
                m_options["drop"] = true;
                break;
            
            case OptionStop:
                // --stop
                m_options["stop"] = true;
                break;
            
            case OptionUsr1:
                // --usr1
                m_options["usr1"] = true;
                break;
            
            case OptionEnableRecovery:
                // --enable-recovery
                m_options["enable_recovery"] = true;
                break;
            
            case OptionDisableRecovery:
                // --disable-recovery
                m_options["disable_recovery"] = true;
                break;

            case OptionSemiSync:
            {
                // --semi-sync[=BOOL]
                S9sString arg(optarg);
                m_options["semi-sync"] = arg.toBoolean();
                break;
            }

            case OptionStart:
                // --start
                m_options["start"] = true;
                break;
            
            case OptionCreateAccount:
                // --create-account
                m_options["create_account"] = true;
                break;
            
            case OptionDeleteAccount:
                // --delete-account
                m_options["delete_account"] = true;
                break;
            
            case OptionCreateDatabase:
                // --create-database
                m_options["create_database"] = true;
                break;
            
            case OptionDeleteDatabase:
                // --delete-database
                m_options["delete_database"] = true;
                break;

            case OptionAvailableUpgrades:
                // --available-upgrades
                m_options["available_upgrades"] = true;
                break;

            case OptionElasticUpgradeMode:
                m_options["elastic_upgrade_mode"] = optarg;
                break;

            case OptionElasticTargetVersion:
                m_options["elastic_target_version"] = optarg;
                break;

            case OptionAllowDowntime:
                m_options["allow_downtime"] = true;
                break;

            case OptionUpgradeCluster:
                // --upgrade-cluster
                m_options["upgrade_cluster"] = true;
                break;

            case OptionCheckPkgUpgrades:
                // --check-pkg-upgrades
                m_options["check_pkg_upgrades"] = true;
                break;
            
            case OptionListDatabases:
                // --list-databases
                m_options["list_databases"] = true;
                break;
            
            case OptionListConfig:
                // --list-config
                m_options["list_config"] = true;
                break;
            
            case OptionGrant:
                // --grant
                m_options["grant"] = true;
                break;
            
            case OptionRevoke:
                // --revoke
                m_options["revoke"] = true;
                break;
            
            case OptionCheckHosts:
                // --check-hosts
                m_options["check_hosts"] = true;
                break;

            case 'h':
                // -h, --human-readable
                m_options["human_readable"] = true;
                break;

            case OptionConfigFile:
                // --config-file=FILE
                m_options["config_file"] = optarg;
                break;

            case OptionBackupId:
                // --backup-id=NUMBER
                m_options["backup_id"] = optarg;
                break;

            case OptionForce:
                // --force
                m_options["force"] = true;
                break;

            case OptionBootstrap:
                // --bootstrap
                m_options["bootstrap"] = true;
                break;

            case OptionInitialStart:
                // --initial-start
                m_options["initial_start"] = true;
                break;

            case OptionColor:
                // --color=COLOR
                if (optarg)
                    m_options["color"] = optarg;
                else
                    m_options["color"] = "always";
                break;

            case OptionPrintJson:
                // --print-json
                m_options["print_json"] = true;
                break;

            case OptionPrintRequest:
                // --print-request
                m_options["print_request"] = true;
                break;
            
            case OptionWait:
                // --wait
                m_options["wait"] = true;
                break;

            case 'G':
                // -G, --log
                m_options["log"] = true;
                break;
            
            case OptionBatch:
                // --batch
                m_options["batch"] = true;
                break;
            
            case OptionJobTags:
                // --job-tags=LIST
                setJobTags(optarg);
                break;
            
            case OptionJobTitle:
                // --job-title=TITLE
                m_options["job_title"] = optarg;
                break;
            
            case OptionNoHeader:
                // --no-header
                m_options["no_header"] = true;
                break;
           
            case OptionSchedule:
                // --schedule=DATETIME
                m_options["schedule"] = optarg;
                break;
            
            case OptionRecurrence:
                // --recurrence=CRONTABSTRING
                m_options["recurrence"] = optarg;
                break;
            
            case OptionTimeout:
                // --timeout=SECONDS
                m_options["timeout"] = optarg;
                break;

            case OptionRefresh:
                // --refresh
                m_options["refresh"] = true;
                break;

            case OptionPing:
                // --ping
                m_options["ping"] = true;
                break;
            
            case OptionPromoteSlave:
                // --promote-slave
                m_options["promote_slave"] = true;
                break;
            
            case OptionDemoteNode:
                // --demote-node
                m_options["demote_node"] = true;
                break;
            
            case OptionCreate:
                // --create
                m_options["create"] = true;
                break;

            case OptionSync:
                // --sync
                m_options["sync"] = true;
                break;

            case OptionRegister:
                // --register
                m_options["register"] = true;
                break;

            case 'i':
                // -i, --cluster-id=ID
                idText = optarg;
                break;
            
            case 'n':
                // -n, --cluster-name=NAME
                m_options["cluster_name"] = optarg;
                break;

            case OptionAllPool:
                // --all-pool
                m_options["all_pool"] = true;
                break;

            case OptionExcludeHostsInfo:
                // --exclude-hosts-info[=BOOLEAN]
                setExcludeHostsInfo(optarg ? S9sString(optarg).toBoolean() : true);
                break;

            case OptionExcludeSheetInfo:
                // --exclude-sheet-info[=BOOLEAN]
                setExcludeSheetInfo(optarg ? S9sString(optarg).toBoolean() : true);
                break;

            case OptionIncludeContainerInfo:
                // --include-container-info[=BOOLEAN]
                setIncludeContainerInfo(optarg ? S9sString(optarg).toBoolean() : true);
                break;

            case OptionIncludeDatabasesInfo:
                // --include-databases-info[=BOOLEAN]
                setIncludeDatabasesInfo(optarg ? S9sString(optarg).toBoolean() : true);
                break;

            case OptionIncludeShardsInfo:
                setIncludeShardsInfo(
                        optarg ? S9sString(optarg).toBoolean() : true);
                break;


            case OptionNodes:
                // --nodes=LIST
                if (!setNodes(optarg))
                    return false;
                break;

            case OptionClusters:
                // --clusters=LIST
                m_options["clusters"] = optarg;
                break;

            case OptionVendor:
                // --vendor=STRING
                m_options["vendor"] = optarg;
                break;

            case OptionEnterpriseToken:
                // --enterprise-token=STRING
                m_options["enterprise_token"] = optarg;
                break;

            case OptionPerconaClientId:
                // --percona-client-id=STRING
                m_options["percona_client_id"] = optarg;
                break;

            case OptionPerconaProToken:
                // --percona-pro-token=STRING
                m_options["percona_pro_token"] = optarg;
                break;

            case OptionProviderVersion:
                // --provider-version=STRING
                m_options["provider_version"] = optarg;
                break;

            case OptionOsSudoPassword:
                // --os-sudo-password
                m_options["os_sudo_password"] = optarg;
                break;

            case OptionOsSudoUser:
                // --os-sudo-user
                m_options["os_sudo_user"] = optarg;
                break;

            case OptionOsElevation:
                // --os-elevation
                m_options["os_elevation"] = optarg;
                break;

            case OptionAccessCheckCmd:
                // --access-check-cmd
                m_options["access_check_cmd"] = optarg;
                break;

            case OptionClusterType:
                // --cluster-type
                m_options["cluster_type"] = optarg;
                break;
                
            case OptionRpcTls:
                // --rpc-tls
                m_options["rpc_tls"] = true;
                break;

            case OptionDbAdmin:
                // --db-admin=USERNAME
                m_options["db_admin_user_name"] = optarg;
                break;

            case OptionDbAdminPassword:
                // --db-admin-passwd=PASSWD
                m_options["db_admin_password"]  = optarg;
                break;

            case OptionReplUser:
                // --repl-user=USERNAME
                m_options["replication_user"] = optarg;
                break;

            case OptionReplPassword:
                // --repl-passwd=PASSWD
                m_options["replication_password"] = optarg;
                break;

            case OptionSentinelPassword:
                // --sentinel-passwd=PASSWD
                m_options["sentinel_password"] = optarg;
                break;

            case OptionRedisShardedPort:
                // --redis-port=portNumber
                m_options["redis_sharded_port"] = atoi(optarg);
                break;

            case OptionRedisShardedBusPort:
                // --redis-bus-port=portNumber
                m_options["redis_sharded_bus_port"] = atoi(optarg);
                break;

            case OptionRedisOrValkeyNodeTimeoutMs:
                // --node-timeout-ms=milliseconds
                m_options["node_timeout_ms"] = atoi(optarg);
                break;

            case OptionRedisOrValkeyReplicaValidityFactor:
                // --replica-validity-factor=FACTOR
                m_options["cluster_replica_validity_factor"] = atoi(optarg);
                break;

            case OptionValkeyShardedPort:
                // --valkey-port=portNumber
                m_options["valkey_sharded_port"] = atoi(optarg);
                break;

            case OptionValkeyShardedBusPort:
                // --valkey-bus-port=portNumber
                m_options["valkey_sharded_bus_port"] = atoi(optarg);
                break;
           
            case OptionAccount:
                // --account=USERNAME
                if (!setAccount(optarg))
                    return false;

                break;
            
            case OptionWithDatabase:
                // --with-database
                m_options["with_database"] = true;
                break;

            case OptionWithTimescaleDb:
                // --with-timescaledb
                m_options["with_timescaledb"] = true;
                break;

            case OptionNdbDataMemoryRatio:
                // --ndb-data-memory-ratio
                m_options["ndb_data_memory_ratio"] = optarg;
                break;

            case OptionUpgradeToVersion:
                // --upgrade-to-version
                m_options["upgrade_to_version"] = optarg;
                break;

            case OptionUpgradeMethod:
                // --upgrade-method
                m_options["upgrade_method"] = optarg;
                break;

            case OptionDeleteOldNode:
                // --delete-old-node
                m_options["delete_old_node"] = true;
                break;

            case OptionUpgradeTmpPort:
                // --upgrade-tmp-port
                m_options["upgrade_tmp_port"] = optarg;
                break;

            case OptionUCSPort:
                // --ucs-port
                m_options["ucs_port"] = optarg;
                break;

            case OptionPreserveConfiguration:
                // --preserve-configuration
                m_options["preserve_configuration"] = true;
                break;

            case OptionWithoutTags:
                // --without-tags=one;two
                setWithoutTags(optarg);
                break;
            
            case OptionWithTags:
                // --with-tags=one;two
                setWithTags(optarg);
                break;

            case OptionDbName:
                // --db-name=NAME
                m_options["db_name"] = optarg;
                break;

            case OptionDbOwner:
                // --db-owner=NAME
                m_options["db_owner"] = optarg;
                break;

            case OptionDbTables:
                // --db-tables=t1;t2;t3
                m_options["db_tables"] = optarg;
                break;

            case OptionObjects:
                // --objects=OBJECTS
                m_options["objects"] = optarg;
                break;
            
            case OptionPrivileges:
                // --privileges=PRIVILEGES
                m_options["privileges"] = optarg;
                break;

            case OptionOptGroup:
                // --opt-group=NAME
                m_options["opt_group"] = optarg;
                break;

            case OptionOptName:
                // --opt-name=NAME
                m_options["opt_name"] = optarg;
                break;

            case OptionOptValue:
                // --opt-value=VALUE
                m_options["opt_value"] = optarg;
                break;
            
            case OptionClusterFormat:
                // --cluster-format=VALUE
                m_options["cluster_format"] = optarg;
                break;
            
            case OptionOutputDir:
                // --output-dir=DIRECTORY
                m_options["output_dir"] = optarg;
                break;

            case OptionDonor:
                // --donor=ADDRESS
                m_options["donor"] = optarg;
                break;

            case OptionConfigTemplate:
                // --config-template=FILE
                m_options["config_template"] = optarg;
                break;
            
            case OptionHaProxyConfigTemplate:
                // --haproxy-config-template=FILE
                m_options["haproxy_config_template"] = optarg;
                break;

            case OptionDataDir:
                // --datadir=DIRECTORY
                m_options["datadir"] = optarg;
                break;

            case OptionNoInstall:
                // --no-install
                m_options["no_install"] = true;
                break;
            
            case OptionNoTerminate:
                // --no-terminate
                m_options["no_terminate"] = true;
                break;

            case OptionRemoteClusterId:
                // --remote-cluster-id=ID
                m_options["remote_cluster_id"] = optarg;
                break;

            /*
             * Options for ProxySql and Maxscale.
             */
            case OptionAdminUser:
                // --admin-user=USERNAME
                m_options["admin_user"] = optarg;
                break;

            case OptionAdminPassword:
                // --admin-password=USERNAME
                m_options["admin_password"] = optarg;
                break;

            /*
             * Options for ProxySql
             */
            case OptionMonitorUser:
                // --monitor-user=STRING
                m_options["monitor_user"] = optarg;
                break;

            case OptionMonitorPassword:
                // --monitor-password=STRING
                m_options["monitor_password"] = optarg;
                break;

            case OptionDontImportAccounts:
                // --dont-import-accounts
                m_options["dont_import_accounts"] = true;
                break;

            /*
             * Options for Maxscale
             */
            case OptionMaxscaleMysqlUser:
                // --maxscale-mysql-user=USERNAME
                m_options["maxscale_mysql_user"] = optarg;
                break;

            case OptionMaxscaleMysqlPassword:
                // --maxscale-mysql-user=USERNAME
                m_options["maxscale_mysql_password"] = optarg;
                break;

            /*
             * Options for clouds.
             */
            case OptionCloud:
                // --cloud=NAME
                m_options["cloud"] = optarg;
                break;
                
            case OptionContainers:
                // --containers=LIST
                setContainers(optarg);
                break;

            case OptionCredentialId:
                // --credential-id=ID
                m_options["credential_id"] = optarg;
                break;

            case OptionS3Bucket:
                // --s3-bucket=NAME
                m_options["s3_bucket"] = optarg;
                break;

            case OptionAddRepo:
                // --add-repo  (pgBackRest: add a second repository)
                m_options["add_repo"] = true;
                break;

            case OptionDropRepo:
                // --drop-repo=repo1|repo2  (pgBackRest: drop a repository; the
                // repository to drop must be named explicitly)
                m_options["drop_repo"] = optarg;
                break;

            case OptionRepoPath:
                // --repo-path=PATH  (pgBackRest: local repo path for --add-repo)
                m_options["repo_path"] = optarg;
                break;

            case OptionFirewalls:
                // --firewalls=LIST
                m_options["firewalls"] = optarg;
                break;

            case 'g':
                // --generate-key
                m_options["generate_key"] = true;
                break;
            
            case OptionImage:
                // --image=image
                m_options["image"] = optarg;
                break;
            
            case OptionImageOsUser:
                // --image-os-user=user
                m_options["image_os_user"] = optarg;
                break;

            case OptionOsKeyFile:
                // --os-key-file=PATH
                m_options["os_key_file"] = optarg;
                break;
            
            case OptionOsPassword:
                // --os-password=PASSWORD
                m_options["os_password"] = optarg;
                break;
            
            case OptionOsUser:
                // --os-user=USERNAME
                m_options["os_user"] = optarg;
                break;
                
            case OptionRegion:
                // --region=REGION
                m_options["region"] = optarg;
                break;

            case OptionServers:
                // --servers=LIST
                if (!setServers(optarg))
                    return false;

                break;

            case OptionSubnetId:
                // --subnet-id=ID
                m_options["subnet_id"] = optarg;
                break;
            
            case OptionTemplate:
                // --template=NAME
                m_options["template"] = optarg;
                break;
          
            case OptionUseInternalRepos:
                // --use-internal-repos
                m_options["use_internal_repos"] = true;
                break;

            case OptionCreateLocalRepo:
                // --create-local-repository
                m_options["create_local_repository"] = true;
                break;

            case OptionLocalRepoName:
                // --local-repository
                m_options["local_repository"] = optarg;
                break;

            case OptionKeepFirewall:
                // --keep-firewall
                m_options["keep_firewall"] = true;
                break;

            case OptionWithSsl:
                // --with-ssl
                m_options["with_ssl"] = true;
                break;

            case OptionWithoutSsl:
                // --without-ssl
                m_options["without_ssl"] = true;
                break;

            case OptionVolumes:
                // --volumes=STRING
                if (!appendVolumes(optarg))
                {
                    PRINT_ERROR("Invalid argument for --volumes.");
                    return false;
                }
                break;
            case OptionExtensions:
                    // --extensions=STRING
                m_options["extensions"] = optarg;
                break;

            case OptionPgHbaRules:
                // --pghba-rules=STRING
                if (!appendPgHbaRules(optarg))
                {
                    PRINT_ERROR("Invalid argument for --pghba-rules.");
                    m_exitStatus = BadOptions;
                    return false;
                }
                break;

            case OptionPgHbaPreset:
                // --pghba-preset=FILENAME
                m_options["pghba_preset"] = optarg;
                break;

            case OptionSaveAsHbaPreset:
                // --save-as-hba-preset
                m_options["save_as_hba_preset"] = true;
                break;

            case OptionHbaPresetName:
                // --hba-preset-name=NAME
                m_options["hba_preset_name"] = optarg;
                break;

            case OptionVpcId:
                // --vpc-id=ID
                m_options["vpc_id"] = optarg;
                break;

            /*
             * Options for PostgreSQL Logical Replication.
             */
            case OptionAddPublication:
                // --add-publication
                m_options["add_publication"] = true;
                break;

            case OptionModifyPublication:
                // --modify-publication
                m_options["modify_publication"] = true;
                break;

            case OptionDropPublication:
                // --drop-publication
                m_options["drop_publication"] = true;
                break;

            case OptionListPublications:
                // --list-publications
                m_options["list_publications"] = true;
                break;

            case OptionAddSubscription:
                // --add-subscription
                m_options["add_subscription"] = true;
                break;

            case OptionModifySubscription:
                // --modify-subscription
                m_options["modify_subscription"] = true;
                break;

            case OptionDropSubscription:
                // --drop-subscription
                m_options["drop_subscription"] = true;
                break;

            case OptionListSubscriptions:
                // --list-subscriptions
                m_options["list_subscriptions"] = true;
                break;

            case OptionPublicationName:
                // --pub-name=NAME
                m_options["pub_name"] = optarg;
                break;

            case OptionPublicationDbName:
                // --pub-db-name=NAME
                m_options["pub_db_name"] = optarg;
                break;

            case OptionNewPublicationName:
                // --new-pub-name=NAME
                m_options["new_pub_name"] = optarg;
                break;

            case OptionSubscriptionName:
                // --sub-name=NAME
                m_options["sub_name"] = optarg;
                break;

            case OptionSubscriptionDbName:
                // --sub-db-name=NAME
                m_options["sub_db_name"] = optarg;
                break;

            case OptionNewSubscriptionName:
                // --new-sub-name=NAME
                m_options["new_sub_name"] = optarg;
                break;

            case OptionSubscriptionOrigin:
                {
                // --origin[=any||none]
                    m_options["origin"] = optarg;
                }
                break;

            case OptionSubscriptionCopyData:
                {
                // --copy-data[=BOOL]
                    S9sString arg(optarg);
                    m_options["copy_data"] = arg.toBoolean();
                }
                break;

            case OptionSubclusterId:
                // --subcluster-id=ID
                m_options["subcluster_id"] = optarg;
                break;

            case OptionSubclusterName:
                // --subcluster-name=NAME
                m_options["subcluster_name"] = optarg;
                break;

            case OptionIncludeAllTables:
                // --include-all-tables
                m_options["include_all_tables"] = true;
                break;

            case OptionEnable:
                // --enable
                m_options["enable"] = true;
                break;

            case OptionDisable:
                // --disable
                m_options["disable"] = true;
                break;

            /*
             * Options for maintenance.
             */
            case OptionMinutes:
                // --maintenance-minutes=INTEGER
                m_options["minutes"] = optarg;
                break;
            
            case OptionReason:
                // --reason=STRING
                m_options["reason"] = optarg;
                break;
            
            case OptionUninstall:
                // --uninstall
                m_options["uninstall"] = true;
                break;

            case OptionUnregisterOnly:
                // --unregister-only
                m_options["unregister_only"] = true;
                break;

            case OptionRemoveBackups:
                // --remove-backups
                m_options["remove_backups"] = optarg;
                break;

            case OptionRemoveCertificates:
                // --remove-certificates
                m_options["remove_certificates"] = true;
                break;


            case OptionSslCaFile:
                // --ssl-ca
                m_options["ssl_ca"] = optarg;
                break;

            case OptionSslCaPass:
                // --ssl-pass
                m_options["ssl_pass"] = optarg;
                break;

            case OptionMoveCertsDir:
                // --move-certs-dir
                m_options["move_certs_dir"] = optarg;
                break;

            case OptionSslCertFile:
                // --ssl-cert
                m_options["ssl_cert"] = optarg;
                break;

            case OptionSslKeyFile:
                // --ssl-key
                m_options["ssl_key"] = optarg;
                break;

            case OptionVirtualIp:
                // --virtual-ip=IP
                m_options["virtual_ip"] = optarg;
                break;
            
            case OptionEthInterface:
                // --eth-interface=INTERFACE
                m_options["eth_interface"] = optarg;
                break;

            case OptionVirtualRouterId:
                // --virtual-router-id=ID
                if (!setVirtualRouterId(optarg))
                    return false;
                break;

            case OptionLicense:
                // --license=STRING
                m_options["license"] = optarg;
                break;

            case OptionRenewCert:
                // --renew-cert
                m_options["renew_cert"] = true;
                break;

            case OptionSnapshotRepo:
                // --snapshot-repository=NAME
                m_options["snapshot_repository"] = optarg;
                break;

            case OptionSnapshotRepoType:
                // --snapshot-repo-type=TYPE
                m_options["snapshot_repository_type"] = optarg;
                break;

            case OptionSnapshotLocation:
                // --snapshot-location=PATH
                m_options["snapshot_location"] = optarg;
                break;

            case OptionStorageHost:
                // --storage-host=NAME
                m_options["storage_host"] = optarg;
                break;

            // main options

            case OptionLogFile:
                // --log-file=FILE
                m_options["log_file"] = optarg;
                break;

            case OptionMasterDelay:
                // --master-delay=SECONDS
                m_options["master_delay"] = optarg;
                break;

            case OptionShardId:
                // --shard-id=ID
                if (!S9sString(optarg).looksInteger() || atoi(optarg) < 1)
                {
                    m_errorMessage.sprintf(
                            "The value '%s' is invalid for --shard-id, "
                            "shards are numbered from 1.",
                            optarg);

                    m_exitStatus = BadOptions;
                    return false;
                }

                m_options["shard_id"] = atoi(optarg);
                break;

            case OptionShardWeight:
                {
                    int weight = atoi(optarg);

                    if (!S9sString(optarg).looksInteger() || weight < 0 ||
                            weight > MaxClickHouseShardWeight)
                    {
                        m_errorMessage.sprintf(
                                "The value '%s' is invalid for --weight, it "
                                "must be an integer from 0 to %d.",
                                optarg, MaxClickHouseShardWeight);

                        m_exitStatus = BadOptions;
                        return false;
                    }

                    m_options["shard_weight"] = weight;
                }
                break;

            case '?':
            default:
                S9S_WARNING("Unrecognized command line option.");
                {
                    if (isascii(c)) {
                        m_errorMessage.sprintf("Unknown option '%c'.", c);
                    } else {
                        m_errorMessage.sprintf("Unkown option %d.", c);
                    }
                }
                m_exitStatus = BadOptions;
                return false;
        }
    }
    
    // 
    // The first extra argument is 'cluster', so we leave that out. We are
    // interested in the others.
    //
    for (int idx = optind + 1; idx < argc; ++idx)
    {
        m_extraArguments << argv[idx];
    }

    if (elastic)
    {
        const S9sString            mode    = getString("elastic_upgrade_mode");
        char                      *end     = nullptr;
        errno                              = 0;
        const long id        = std::strtol(idText.c_str(), &end, 10);
        const bool invalidId = errno || *end || id <= 0 || id > INT_MAX
                || idText != std::to_string(id);
        if (!isUpgradeClusterRequested() || (mode != "plan" && mode != "apply"))
            m_errorMessage
                    = "Use --upgrade-cluster with --elastic-upgrade-mode=plan "
                      "or apply.";
        else if (invalidId)
            m_errorMessage
                    = "Elastic upgrades require a positive --cluster-id.";
        else if (
                seen.count(OptionElasticTargetVersion)
                && !validElasticTarget(getString("elastic_target_version")))
            m_errorMessage
                    = "Use an exact X.Y.Z release for "
                      "--elastic-target-version.";
        else if (repeated || !m_extraArguments.empty())
            m_errorMessage
                    = "Elastic upgrades do not accept repeated or positional "
                      "arguments.";
        else if (seen.count(OptionConfigFile) && configFile().empty())
            m_errorMessage = "Specify a nonempty --config-file path.";
        else if (seen.count(OptionConfigFile) && getenv("S9S_IGNORE_CONFIG"))
            m_errorMessage = "--config-file conflicts with S9S_IGNORE_CONFIG.";
        else
            m_options["cluster_id"] = static_cast<int>(id);

        if (!m_errorMessage.empty())
        {
            m_exitStatus = BadOptions;
            return false;
        }
    }
    else if (seen.count('i'))
        // Other cluster commands still accept a leading decimal prefix.
        m_options["cluster_id"]
                = static_cast<int>(std::strtol(idText.c_str(), nullptr, 10));

    return true;
}

/**
 * Reads the command line options in "container" mode.
 */
bool
S9sOptions::readOptionsContainer(
        int    argc,
        char  *argv[])
{
    int           c;
    struct option long_options[] =
    {
        // Generic Options
        { "help",             no_argument,       0, OptionHelp            },
        { "debug",            no_argument,       0, OptionDebug           },
        { "verbose",          no_argument,       0, 'v'                   },
        { "version",          no_argument,       0, 'V'                   },
        { "cmon-user",        required_argument, 0, 'u'                   }, 
        { "password",         required_argument, 0, 'p'                   }, 
        { "private-key-file", required_argument, 0, OptionPrivateKeyFile  }, 
        { "controller",       required_argument, 0, 'c'                   },
        { "rpc-tls",          no_argument,       0,  OptionRpcTls         },
        { "long",             no_argument,       0, 'l'                   },
        { "print-json",       no_argument,       0, OptionPrintJson       },
        { "print-request",    no_argument,       0, OptionPrintRequest    },
        { "color",            optional_argument, 0, OptionColor           },
        { "human-readable",   no_argument,       0, 'h'                   },
        { "config-file",      required_argument, 0, OptionConfigFile      },

        // Main Option
        { "create",           no_argument,       0, OptionCreate          },
        { "delete",           no_argument,       0, OptionDelete          },
        { "list",             no_argument,       0, 'L'                   },
        { "start",            no_argument,       0, OptionStart           },
        { "stat",             no_argument,       0, OptionStat            },
        { "stop",             no_argument,       0, OptionStop            },

        // Job Related Options
        { "batch",            no_argument,       0, OptionBatch           },
        { "job-tags",         required_argument, 0, OptionJobTags         },
        { "log",              no_argument,       0, 'G'                   },
        { "no-header",        no_argument,       0, OptionNoHeader        },
        { "recurrence",       required_argument, 0, OptionRecurrence      },
        { "refresh",          no_argument,       0, OptionRefresh         },
        { "schedule",         required_argument, 0, OptionSchedule        },
        { "timeout",          required_argument, 0, OptionTimeout         },
        { "wait",             no_argument,       0, OptionWait            },

        // Other options.
        { "cloud",            required_argument, 0, OptionCloud           },
        { "container-format", required_argument, 0, OptionContainerFormat }, 
        { "containers",       required_argument, 0, OptionContainers      },
        { "credential-id",    required_argument, 0, OptionCredentialId    },
        { "firewalls",        required_argument, 0, OptionFirewalls       },
        { "generate-key",     no_argument,       0, 'g'                   }, 
        { "image-os-user",    required_argument, 0, OptionImageOsUser     },
        { "image",            required_argument, 0, OptionImage           },
        { "os-key-file",      required_argument, 0, OptionOsKeyFile       },
        { "os-password",      required_argument, 0, OptionOsPassword      },
        { "os-user",          required_argument, 0, OptionOsUser          },
        { "region",           required_argument, 0, OptionRegion          },
        { "servers",          required_argument, 0, OptionServers         },
        { "subnet-id",        required_argument, 0, OptionSubnetId        },
        { "template",         required_argument, 0, OptionTemplate        },
        { "volumes",          required_argument, 0, OptionVolumes         },
        { "vpc-id",           required_argument, 0, OptionVpcId           },
         
        { 0, 0, 0, 0 }
    };

    optind = 0;
    //opterr = 0;
    for (;;)
    {
        int option_index = 0;
        c = getopt_long(
                argc, argv, "hvc:t:VLli:", 
                long_options, &option_index);

        if (c == -1)
            break;

        switch (c)
        {
            case OptionHelp:
                // --help
                m_options["help"] = true;
                break;
            
            case OptionDebug:
                // --debug
                m_options["debug"] = true;
                break;

            case 'v':
                // -v, --verbose
                m_options["verbose"] = true;
                break;
            
            case 'V':
                // -V, --version
                m_options["print-version"] = true;
                break;
            
            case 'u':
                // --cmon-user=USERNAME
                m_options["cmon_user"] = optarg;
                break;
            
            case 'p':
                // --password=PASSWORD
                m_options["password"] = optarg;
                break;

            case OptionPrivateKeyFile:
                // --private-key-file=FILE
                m_options["private_key_file"] = optarg;
                break;
            
            case 'c':
                // -c, --controller=URL
                setController(optarg);
                break;

            case OptionRpcTls:
                // --rpc-tls
                m_options["rpc_tls"] = true;
                break;

            case 'l':
                // -l, --long
                m_options["long"] = true;
                break;

            case 'h':
                // -h, --human-readable
                m_options["human_readable"] = true;
                break;

            case OptionConfigFile:
                // --config-file=FILE
                m_options["config_file"] = optarg;
                break;

            case OptionColor:
                // --color=COLOR
                if (optarg)
                    m_options["color"] = optarg;
                else
                    m_options["color"] = "always";
                break;

            case OptionPrintJson:
                // --print-json
                m_options["print_json"] = true;
                break;

            case OptionPrintRequest:
                // --print-request
                m_options["print_request"] = true;
                break;
            
            case OptionWait:
                // --wait
                m_options["wait"] = true;
                break;

            case 'G':
                // -G, --log
                m_options["log"] = true;
                break;
            
            case OptionJobTags:
                // --job-tags=LIST
                setJobTags(optarg);
                break;

            case OptionBatch:
                // --batch
                m_options["batch"] = true;
                break;
            
            case OptionNoHeader:
                // --no-header
                m_options["no_header"] = true;
                break;
           
            case OptionSchedule:
                // --schedule=DATETIME
                m_options["schedule"] = optarg;
                break;
            
            case OptionRecurrence:
                // --recurrence=CRONTABSTRING
                m_options["recurrence"] = optarg;
                break;
            
            case OptionTimeout:
                // --timeout=SECONDS
                m_options["timeout"] = optarg;
                break;

            /*
             * The main options.
             */
            case OptionCreate:
                // --create
                m_options["create"] = true;
                break;
            
            case OptionDelete:
                // --delete
                m_options["delete"]  = true;
                break;

            case 'L': 
                // -L, --list
                m_options["list"] = true;
                break;
            
            case OptionStat:
                // --stat
                m_options["stat"] = true;
                break;
            
            case OptionStop:
                // --stop
                m_options["stop"] = true;
                break;
            
            case OptionStart:
                // --start
                m_options["start"] = true;
                break;

            case OptionPing:
                // --ping
                m_options["ping"] = true;
                break;
            
            case OptionRegister:
                // --register
                m_options["register"] = true;
                break;

            /*
             * Other options.
             */
            case OptionCloud:
                // --cloud=NAME
                m_options["cloud"] = optarg;
                break;

            case OptionContainerFormat:
                // --container-format=FORMAT
                m_options["container_format"] = optarg;
                break;

            case OptionContainers:
                // --containers=LIST
                setContainers(optarg);
                break;

            case OptionCredentialId:
                // --credential-id=ID
                m_options["credential_id"] = optarg;
                break;

            case OptionFirewalls:
                // --firewalls=LIST
                m_options["firewalls"] = optarg;
                break;

            case 'g':
                // --generate-key
                m_options["generate_key"] = true;
                break;

            case OptionImage:
                // --image=image
                m_options["image"] = optarg;
                break;

            case OptionImageOsUser:
                // --image-os-user=user
                m_options["image_os_user"] = optarg;
                break;

            case OptionOsKeyFile:
                // --os-key-file=PATH
                m_options["os_key_file"] = optarg;
                break;
            
            case OptionOsPassword:
                // --os-password=PASSWORD
                m_options["os_password"] = optarg;
                break;
            
            case OptionOsUser:
                // --os-user=USERNAME
                m_options["os_user"] = optarg;
                break;

            case OptionRegion:
                // --region=REGION
                m_options["region"] = optarg;
                break;
                
            case OptionServers:
                // --servers=LIST
                if (!setServers(optarg))
                    return false;

                break;

            case OptionSubnetId:
                // --subnet-id=ID
                m_options["subnet_id"] = optarg;
                break;
            
            case OptionTemplate:
                // --template=NAME
                m_options["template"] = optarg;
                break;
            
            case OptionVolumes:
                // --volumes=STRING
                if (!appendVolumes(optarg))
                {
                    PRINT_ERROR("Invalid argument for --volumes.");
                    return false;
                }
                break;
            
            case OptionVpcId:
                // --vpc-id=ID
                m_options["vpc_id"] = optarg;
                break;

            case '?':
            default:
                S9S_WARNING("Unrecognized command line option.");
                {
                    if (isascii(c)) {
                        m_errorMessage.sprintf("Unknown option '%c'.", c);
                    } else {
                        m_errorMessage.sprintf("Unkown option %d.", c);
                    }
                }
                m_exitStatus = BadOptions;
                return false;
        }
    }
    
    // 
    // The first extra argument is 'cluster', so we leave that out. We are
    // interested in the others.
    //
    for (int idx = optind + 1; idx < argc; ++idx)
    {
        m_extraArguments << argv[idx];
    }

    return true;
}

/**
 * Reads the command line options for the "job" command.
 */
bool
S9sOptions::readOptionsJob(
        int    argc,
        char  *argv[])
{
    int           c;
    struct option long_options[] =
    {
        // Generic Options
        { "help",             no_argument,       0, OptionHelp            },
        { "debug",            no_argument,       0, OptionDebug           },
        { "verbose",          no_argument,       0, 'v'                   },
        { "version",          no_argument,       0, 'V'                   },
        { "cmon-user",        required_argument, 0, 'u'                   }, 
        { "password",         required_argument, 0, 'p'                   }, 
        { "private-key-file", required_argument, 0, OptionPrivateKeyFile  }, 
        { "controller",       required_argument, 0, 'c'                   },
        { "rpc-tls",          no_argument,       0,  6                    },
        { "long",             no_argument,       0, 'l'                   },
        { "print-json",       no_argument,       0,  OptionPrintJson      },
        { "print-request",    no_argument,       0,  OptionPrintRequest   },
        { "config-file",      required_argument, 0,  OptionConfigFile     },
        { "color",            optional_argument, 0,  OptionColor          },
        { "date-format",      required_argument, 0,  OptionDateFormat     },

        // Main Option
        { "batch",            no_argument,       0, OptionBatch           },
        { "clone",            no_argument,       0,  OptionClone          },
        { "delete",           no_argument,       0,  OptionDelete         },
        { "fail",             no_argument,       0,  OptionFail           },
        { "kill",             no_argument,       0,  OptionKill           },
        { "list",             no_argument,       0, 'L'                   },
        { "log",              no_argument,       0, 'G'                   },
        { "follow",           no_argument,       0, 'f'                   },
        { "success",          no_argument,       0,  OptionSuccess        },
        { "stuck",            no_argument,       0,  OptionStuck          },
        { "wait",             no_argument,       0,  5                    },
        { "disable",          no_argument,       0, OptionDisable         },
        { "enable",           no_argument,       0, OptionEnable          },

        // Job Related Options
        { "cluster-id",       required_argument, 0, 'i'                   },
        { "cluster-name",     required_argument, 0, 'n'                   },
        { "job-id",           required_argument, 0, OptionJobId           },
        { "job-tags",         required_argument, 0, OptionJobTags         },
        { "limit",            required_argument, 0, OptionLimit           },
        { "offset",           required_argument, 0, OptionOffset          },
        { "log-format",       required_argument, 0, OptionLogFormat       },
        { "recurrence",       required_argument, 0, OptionRecurrence      },
        { "timeout",          required_argument, 0, OptionTimeout         },
        { "schedule",         required_argument, 0, OptionSchedule        },
        
        { "no-wrap",          no_argument,       0, OptionNoWrap          },
        
        { "show-aborted",     no_argument,       0, OptionShowAborted     },
        { "show-defined",     no_argument,       0, OptionShowDefined     },
        { "show-failed",      no_argument,       0, OptionShowFailed      },
        { "show-finished",    no_argument,       0, OptionShowFinished    },
        { "show-running",     no_argument,       0, OptionShowRunning     },
        { "show-scheduled",   no_argument,       0, OptionShowScheduled   },
        { "without-tags",     required_argument, 0, OptionWithoutTags     },
        { "with-tags",        required_argument, 0, OptionWithTags        },

        { 0, 0, 0, 0 }
    };

    S9S_DEBUG("*** argc : %d", argc);
    optind = 0;
    //opterr = 0;
    for (;;)
    {
        int option_index = 0;
        c = getopt_long(
                argc, argv, "hvc:t:VLlGf", 
                long_options, &option_index);

        if (c == -1)
            break;
        
        switch (c)
        {
            case OptionHelp:
                // --help
                m_options["help"] = true;
                break;

            case OptionDebug:
                // --debug
                m_options["debug"] = true;
                break;

            case 'v':
                // -v, --verbose
                m_options["verbose"] = true;
                break;
            
            case 'V':
                // -V, --version
                m_options["print-version"] = true;
                break;
            
            case 'u':
                // --cmon-user=USERNAME
                m_options["cmon_user"] = optarg;
                break;
            
            case 'p':
                // --password=PASSWORD
                m_options["password"] = optarg;
                break;
            
            case OptionPrivateKeyFile:
                // --private-key-file=FILE
                m_options["private_key_file"] = optarg;
                break;

            case 'c':
                // -c, --controller=URL
                setController(optarg);
                break;

            case 'l':
                // -l, --long
                m_options["long"] = true;
                break;

            case 'L': 
                // -L, --list
                m_options["list"] = true;
                break;
            
            case 'G': 
                // -G, --log
                m_options["log"] = true;
                break;
            
            case 'f': 
                // -f, --follow
                m_options["follow"] = true;
                break;

            case OptionDelete: 
                // --delete
                m_options["delete"] = true;
                break;
            
            case OptionClone: 
                // --clone
                m_options["clone"] = true;
                break;

            case OptionFail:
                // --fail
                m_options["fail"] = true;
                break;
            
            case OptionKill:
                // --kill
                m_options["kill"] = true;
                break;

            case OptionEnable:
                // --enable
                m_options["enable"] = true;
                break;

            case OptionDisable:
                // --disable
                m_options["disable"] = true;
                break;

            case OptionSuccess:
                // --success
                m_options["success"] = true;
                break;

            case OptionStuck:
                // --stuck
                m_options["stuck"] = true;
                break;

            case OptionConfigFile:
                // --config-file=FILE 
                m_options["config_file"] = optarg;
                break;

            case OptionColor:
                // --color=COLOR
                if (optarg)
                    m_options["color"] = optarg;
                else
                    m_options["color"] = "always";
                break;
            
            case OptionDateFormat:
                // --date-format=FORMAT
                m_options["date_format"] = optarg;
                break;

            case OptionPrintJson:
                // --print-json
                m_options["print_json"] = true;
                break;

            case OptionPrintRequest:
                // --print-request
                m_options["print_request"] = true;
                break;
            
            case OptionBatch:
                // --batch
                m_options["batch"] = true;
                break;

            case OptionJobId:
                // --job-id=ID
                m_options["job_id"] = atoi(optarg);
                break;

            case OptionJobTags:
                // --job-tags=LIST
                setJobTags(optarg);
                break;
            
            case OptionTimeout:
                // --timeout=SECONDS
                m_options["timeout"] = optarg;
                break;

            case 5:
                // --wait
                m_options["wait"] = true;
                break;

            case 6:
                // --rpc-tls
                m_options["rpc_tls"] = true;
                break;

            case 'i':
                // --cluster-id=ID
                m_options["cluster_id"] = atoi(optarg);
                break;
            
            case 'n':
                // -n, --cluster-name=NAME
                m_options["cluster_name"] = optarg;
                break;

            case OptionLogFormat:
                // --log-format=FORMAT
                m_options["log_format"] = optarg;
                break;

            case OptionLimit:
                // --limit=NUMBER
                m_options["limit"] = optarg;
                break;
            
            case OptionOffset:
                // --offset=NUMBER
                m_options["offset"] = optarg;
                break;
            
            case OptionSchedule:
                // --schedule=DATETIME
                m_options["schedule"] = optarg;
                break;

            case OptionNoWrap:
                // --no-wrap
                m_options["no_wrap"] = true;
                break;
            
            case OptionRecurrence:
                // --recurrence=CRONTABSTRING
                m_options["recurrence"] = optarg;
                break;

            case OptionShowDefined:
                // --show-defined
                m_options["show_defined"] = true;
                break;
            
            case OptionShowRunning:
                // --show-running
                m_options["show_running"] = true;
                break;
            
            case OptionShowScheduled:
                // --show-scheduled
                m_options["show_scheduled"] = true;
                break;
            
            case OptionShowAborted:
                // --show-aborted
                m_options["show_aborted"] = true;
                break;
            
            case OptionShowFinished:
                // --show-finished
                m_options["show_finished"] = true;
                break;
            
            case OptionShowFailed:
                // --show-failed
                m_options["show_failed"] = true;
                break;
            
            case OptionWithTags:
                // --with-tags=one;two
                setWithTags(optarg);
                break;
            
            case OptionWithoutTags:
                // --without-tags=one;two
                setWithoutTags(optarg);
                break;

            case '?':
            default:
                S9S_WARNING("Unrecognized command line option.");
                {
                    if (isascii(c)) 
                    {
                        m_errorMessage.sprintf("Unknown option '%c'.", c);
                    } else {
                        m_errorMessage.sprintf("Unkown option %d.", c);
                    }
                }
                m_exitStatus = BadOptions;
                return false;
        }
    }

    return true;
}

/**
 * Reads the command line options for the "script" mode.
 */
bool
S9sOptions::readOptionsScript(
        int    argc,
        char  *argv[])
{
    int           c;
    struct option long_options[] =
    {
        // Generic Options
        { "help",             no_argument,       0, OptionHelp            },
        { "debug",            no_argument,       0, OptionDebug           },
        { "verbose",          no_argument,       0, 'v'                   },
        { "version",          no_argument,       0, 'V'                   },
        { "cmon-user",        required_argument, 0, 'u'                   }, 
        { "password",         required_argument, 0, 'p'                   }, 
        { "private-key-file", required_argument, 0, OptionPrivateKeyFile  }, 
        { "controller",       required_argument, 0, 'c'                   },
        { "rpc-tls",          no_argument,       0, OptionRpcTls          },
        { "long",             no_argument,       0, 'l'                   },
        { "print-json",       no_argument,       0, OptionPrintJson       },
        { "print-request",    no_argument,       0, OptionPrintRequest    },
        { "color",            optional_argument, 0, OptionColor           },
        { "config-file",      required_argument, 0, OptionConfigFile      },
        { "batch",            no_argument,       0, OptionBatch           },
        { "no-header",        no_argument,       0, OptionNoHeader        },
        
        // Job Related Options
        { "force",            no_argument,       0, OptionForce           },
        { "job-tags",         required_argument, 0, OptionJobTags         },
        { "log-format",       required_argument, 0, OptionLogFormat       },
        { "log",              no_argument,       0, 'G'                   },
        { "recurrence",       required_argument, 0, OptionRecurrence      },
        { "schedule",         required_argument, 0, OptionSchedule        },
        { "timeout",          required_argument, 0, OptionTimeout         },
        { "wait",             no_argument,       0, OptionWait            },

        // Main Option
        { "execute",          no_argument,       0, OptionExecute         },
        { "run",              no_argument,       0, OptionRun             },
        { "system",           no_argument,       0, OptionSystem          },
        { "tree",             no_argument,       0, OptionTree            },
       
        // 
        { "cluster-id",       required_argument, 0, 'i'                   },
        { "nodes",            required_argument, 0, OptionNodes           },
        { "shell-command",    required_argument, 0, OptionShellCommand    },

        { 0, 0, 0, 0 }
    };

    optind = 0;
    //opterr = 0;
    for (;;)
    {
        int option_index = 0;
        c = getopt_long(
                argc, argv, "hvc:t:VgGu:", 
                long_options, &option_index);

        if (c == -1)
            break;

        switch (c)
        {
            case OptionHelp:
                // --help
                m_options["help"] = true;
                break;
            
            case OptionDebug:
                // --debug
                m_options["debug"] = true;
                break;

            case 'v':
                // -v, --verbose
                m_options["verbose"] = true;
                break;
            
            case 'V':
                // -V, --version
                m_options["print-version"] = true;
                break;
            
            case 'u':
                // --cmon-user=USERNAME
                m_options["cmon_user"] = optarg;
                break;
            
            case 'p':
                // --password=PASSWORD
                m_options["password"] = optarg;
                break;
            
            case OptionPrivateKeyFile:
                // --private-key-file=FILE
                m_options["private_key_file"] = optarg;
                break;

            case 'c':
                // -c, --controller=URL
                setController(optarg);
                break;

            case OptionRpcTls:
                // --rpc-tls
                m_options["rpc_tls"] = true;
                break;

            case 'l':
                // -l, --long
                m_options["long"] = true;
                break;
            
            case OptionConfigFile:
                // --config-file=CONFIG
                m_options["config-file"] = optarg;
                break;
            
            case OptionBatch:
                // --batch
                m_options["batch"] = true;
                break;
            
            case OptionNoHeader:
                // --no-header
                m_options["no_header"] = true;
                break;

            case OptionColor:
                // --color=COLOR
                if (optarg)
                    m_options["color"] = optarg;
                else
                    m_options["color"] = "always";
                break;

            case OptionPrintJson:
                // --print-json
                m_options["print_json"] = true;
                break;

            case OptionPrintRequest:
                // --print-request
                m_options["print_request"] = true;
                break;
           
            /*
             * Options about the cluster.
             */
            case 'i':
                // -i, --cluster-id=ID
                m_options["cluster_id"] = atoi(optarg);
                break;
            
            case OptionNodes:
                // --nodes=LIST
                if (!setNodes(optarg))
                    return false;
                break;

            case OptionExtended:
                // --extended
                m_options["extended"] = true;
                break;

            /*
             * Job options.
             */
            case OptionForce:
                // --force
                m_options["force"] = true;
                break;
            
            case OptionJobTags:
                // --job-tags=LIST
                setJobTags(optarg);
                break;
            
            case OptionLogFormat:
                // --log-format=FORMAT
                m_options["log_format"] = optarg;
                break;

            case 'G':
                // -G, --log
                m_options["log"] = true;
                break;
            
            case OptionRecurrence:
                // --recurrence=CRONTABSTRING
                m_options["recurrence"] = optarg;
                break;
            
            case OptionSchedule:
                // --schedule=DATETIME
                m_options["schedule"] = optarg;
                break;
            
            case OptionTimeout:
                // --timeout=SECONDS
                m_options["timeout"] = optarg;
                break;
            
            case OptionWait:
                // --wait
                m_options["wait"] = true;
                break;
            
            /*
             * Main options.
             */
            case OptionExecute:
                // --execute
                m_options["execute"] = true;
                break;
            
            case OptionRun:
                // --run
                m_options["run"] = true;
                break;
           
            case OptionSystem:
                // --system
                m_options["system"]  = true;
                break;

            case OptionTree:
                // --tree
                m_options["tree"] = true;
                break;

            /*
             * Options about the execution.
             */
            case OptionShellCommand:
                // --shell-command=COMMAND
                m_options["shell_command"] = optarg;
                break;

            case '?':
            default:
                S9S_WARNING("Unrecognized command line option.");
                {
                    if (isascii(c)) {
                        m_errorMessage.sprintf("Unknown option '%c'.", c);
                    } else {
                        m_errorMessage.sprintf("Unkown option %d.", c);
                    }
                }
                m_exitStatus = BadOptions;
                return false;
        }
    }

    // 
    // The first extra argument is 'cluster', so we leave that out. We are
    // interested in the others.
    //
    for (int idx = optind + 1; idx < argc; ++idx)
    {
        m_extraArguments << argv[idx];
    }

    return true;
}

/**
 * Reads the command line options for the "sheet" mode.
 */
bool
S9sOptions::readOptionsSheet(
        int    argc,
        char  *argv[])
{
    int           c;
    struct option long_options[] =
    {
        // Generic Options
        { "help",             no_argument,       0, OptionHelp            },
        { "debug",            no_argument,       0, OptionDebug           },
        { "verbose",          no_argument,       0, 'v'                   },
        { "version",          no_argument,       0, 'V'                   },
        { "cmon-user",        required_argument, 0, 'u'                   }, 
        { "password",         required_argument, 0, 'p'                   }, 
        { "private-key-file", required_argument, 0, OptionPrivateKeyFile  }, 
        { "controller",       required_argument, 0, 'c'                   },
        { "rpc-tls",          no_argument,       0, OptionRpcTls          },
        { "long",             no_argument,       0, 'l'                   },
        { "print-json",       no_argument,       0, OptionPrintJson       },
        { "print-request",    no_argument,       0, OptionPrintRequest    },
        { "color",            optional_argument, 0, OptionColor           },
        { "config-file",      required_argument, 0, OptionConfigFile      },
        { "batch",            no_argument,       0, OptionBatch           },
        { "no-header",        no_argument,       0, OptionNoHeader        },
        
        // Job Related Options
        { "force",            no_argument,       0, OptionForce           },
        { "job-tags",         required_argument, 0, OptionJobTags         },
        { "log-format",       required_argument, 0, OptionLogFormat       },
        { "log",              no_argument,       0, 'G'                   },
        { "recurrence",       required_argument, 0, OptionRecurrence      },
        { "schedule",         required_argument, 0, OptionSchedule        },
        { "timeout",          required_argument, 0, OptionTimeout         },
        { "wait",             no_argument,       0, OptionWait            },

        // Main Option
        { "create",           no_argument,       0,  OptionCreate         },
        { "edit",             no_argument,       0, OptionEdit            },
        { "list",             no_argument,       0, 'L'                   },
        { "stat",             no_argument,       0, OptionStat            },
       
        // Other options.
        { "cluster-id",       required_argument, 0, 'i'                   },
        { "input-file",       required_argument, 0, OptionInputFile       },

        { 0, 0, 0, 0 }
    };

    optind = 0;
    //opterr = 0;
    for (;;)
    {
        int option_index = 0;
        c = getopt_long(
                argc, argv, "hvc:t:VgGu:", 
                long_options, &option_index);

        if (c == -1)
            break;

        switch (c)
        {
            case OptionHelp:
                // --help
                m_options["help"] = true;
                break;
            
            case OptionDebug:
                // --debug
                m_options["debug"] = true;
                break;

            case 'v':
                // -v, --verbose
                m_options["verbose"] = true;
                break;
            
            case 'V':
                // -V, --version
                m_options["print-version"] = true;
                break;
            
            case 'u':
                // --cmon-user=USERNAME
                m_options["cmon_user"] = optarg;
                break;
            
            case 'p':
                // --password=PASSWORD
                m_options["password"] = optarg;
                break;
            
            case OptionPrivateKeyFile:
                // --private-key-file=FILE
                m_options["private_key_file"] = optarg;
                break;

            case 'c':
                // -c, --controller=URL
                setController(optarg);
                break;

            case OptionRpcTls:
                // --rpc-tls
                m_options["rpc_tls"] = true;
                break;

            case 'l':
                // -l, --long
                m_options["long"] = true;
                break;
            
            case OptionConfigFile:
                // --config-file=CONFIG
                m_options["config-file"] = optarg;
                break;
            
            case OptionBatch:
                // --batch
                m_options["batch"] = true;
                break;
            
            case OptionNoHeader:
                // --no-header
                m_options["no_header"] = true;
                break;

            case OptionColor:
                // --color=COLOR
                if (optarg)
                    m_options["color"] = optarg;
                else
                    m_options["color"] = "always";
                break;

            case OptionPrintJson:
                // --print-json
                m_options["print_json"] = true;
                break;

            case OptionPrintRequest:
                // --print-request
                m_options["print_request"] = true;
                break;
           
            /*
             * Options about the cluster.
             */
            case 'i':
                // -i, --cluster-id=ID
                m_options["cluster_id"] = atoi(optarg);
                break;
            
            /*
             * Job options.
             */
            case OptionForce:
                // --force
                m_options["force"] = true;
                break;
            
            case OptionJobTags:
                // --job-tags=LIST
                setJobTags(optarg);
                break;
            
            case OptionLogFormat:
                // --log-format=FORMAT
                m_options["log_format"] = optarg;
                break;

            case 'G':
                // -G, --log
                m_options["log"] = true;
                break;
            
            case OptionRecurrence:
                // --recurrence=CRONTABSTRING
                m_options["recurrence"] = optarg;
                break;
            
            case OptionSchedule:
                // --schedule=DATETIME
                m_options["schedule"] = optarg;
                break;
            
            case OptionTimeout:
                // --timeout=SECONDS
                m_options["timeout"] = optarg;
                break;
            
            case OptionWait:
                // --wait
                m_options["wait"] = true;
                break;
            
            /*
             * Main options.
             */
            case OptionCreate:
                // --create
                m_options["create"] = true;
                break;
            
            case OptionEdit:
                // --edit
                m_options["edit"] = true;
                break;

            case 'L': 
                // --list
                m_options["list"] = true;
                break;
            
            case OptionStat:
                // --stat
                m_options["stat"] = true;
                break;

            /*
             *
             */
            case OptionInputFile:
                // --input-file=FILE
                m_options["input_file"] = optarg;
                break;

            case '?':
            default:
                S9S_WARNING("Unrecognized command line option.");
                {
                    if (isascii(c)) {
                        m_errorMessage.sprintf("Unknown option '%c'.", c);
                    } else {
                        m_errorMessage.sprintf("Unkown option %d.", c);
                    }
                }
                m_exitStatus = BadOptions;
                return false;
        }
    }

    // 
    // The first extra argument is 'cluster', so we leave that out. We are
    // interested in the others.
    //
    for (int idx = optind + 1; idx < argc; ++idx)
    {
        m_extraArguments << argv[idx];
    }

    return true;
}

/**
 * Reads the command line options for the "server" mode.
 */
bool
S9sOptions::readOptionsServer(
        int    argc,
        char  *argv[])
{
    int           c;
    struct option long_options[] =
    {
        // Generic Options
        { "help",             no_argument,       0, OptionHelp            },
        { "debug",            no_argument,       0, OptionDebug           },
        { "verbose",          no_argument,       0, 'v'                   },
        { "version",          no_argument,       0, 'V'                   },
        { "cmon-user",        required_argument, 0, 'u'                   }, 
        { "password",         required_argument, 0, 'p'                   }, 
        { "private-key-file", required_argument, 0, OptionPrivateKeyFile  }, 
        { "controller",       required_argument, 0, 'c'                   },
        { "rpc-tls",          no_argument,       0, OptionRpcTls          },
        { "long",             no_argument,       0, 'l'                   },
        { "print-json",       no_argument,       0, OptionPrintJson       },
        { "print-request",    no_argument,       0, OptionPrintRequest    },
        { "color",            optional_argument, 0, OptionColor           },
        { "human-readable",   no_argument,       0, 'h'                   },
        { "config-file",      required_argument, 0, OptionConfigFile      },
        { "batch",            no_argument,       0, OptionBatch           },
        { "only-ascii",       no_argument,       0, OptionOnlyAscii       },
        { "no-header",        no_argument,       0, OptionNoHeader        },
        
        // Job Related Options
        { "wait",             no_argument,       0, OptionWait            },
        { "job-tags",         required_argument, 0, OptionJobTags         },
        { "log",              no_argument,       0, 'G'                   },
        { "schedule",         required_argument, 0, OptionSchedule        },
        { "recurrence",       required_argument, 0, OptionRecurrence      },
        { "timeout",          required_argument, 0, OptionTimeout         },

        // Main Option
        { "add-acl",          no_argument,       0, OptionAddAcl          },
        { "create",           no_argument,       0, OptionCreate          },
        { "delete",           no_argument,       0, OptionDelete          },
        { "get-acl",          no_argument,       0, OptionGetAcl          },
        { "list-containers",  no_argument,       0, OptionListContainers  },
        { "list-disks",       no_argument,       0, OptionListDisks       },
        { "list-images",      no_argument,       0, OptionListImages      },
        { "list-regions",     no_argument,       0, OptionListRegions     },
        { "list-memory",      no_argument,       0, OptionListMemory      },
        { "list-nics",        no_argument,       0, OptionListNics        },
        { "list",             no_argument,       0, 'L'                   },
        { "list-partitions",  no_argument,       0, OptionListPartitions  },
        { "list-processors",  no_argument,       0, OptionListProcessors  },
        { "list-subnets",     no_argument,       0, OptionListSubnets     },
        { "list-templates",   no_argument,       0, OptionListTemplates   },
        { "move",             no_argument,       0, OptionMove            },
        { "register",         no_argument,       0, OptionRegister        },
        { "start",            no_argument,       0, OptionStart           },
        { "stat",             no_argument,       0, OptionStat            },
        { "stop",             no_argument,       0, OptionStop            },
        { "unregister",       no_argument,       0, OptionUnregister      },
       
        // FIXME: remove this.
        //{ "cluster-id",       required_argument, 0, 'i'                   },
        
        { "acl",              required_argument, 0, OptionAcl             },
        { "cloud",            required_argument, 0, OptionCloud           },
        { "os-key-file",      required_argument, 0, OptionOsKeyFile       },
        { "os-password",      required_argument, 0, OptionOsPassword      },
        { "os-user",          required_argument, 0, OptionOsUser          },
        { "refresh",          no_argument,       0, OptionRefresh         },
        { "region",           required_argument, 0, OptionRegion          },
        { "servers",          required_argument, 0, OptionServers         },

        { 0, 0, 0, 0 }
    };

    optind = 0;
    //opterr = 0;
    for (;;)
    {
        int option_index = 0;
        c = getopt_long(
                argc, argv, "hvc:t:VgGu:", 
                long_options, &option_index);

        if (c == -1)
            break;

        switch (c)
        {
            case OptionHelp:
                // -h, --help
                m_options["help"] = true;
                break;
            
            case OptionDebug:
                // --debug
                m_options["debug"] = true;
                break;

            case 'v':
                // -v, --verbose
                m_options["verbose"] = true;
                break;
            
            case 'V':
                // -V, --version
                m_options["print-version"] = true;
                break;
            
            case 'u':
                // --cmon-user=USERNAME
                m_options["cmon_user"] = optarg;
                break;
            
            case 'p':
                // --password=PASSWORD
                m_options["password"] = optarg;
                break;
            
            case OptionPrivateKeyFile:
                // --private-key-file=FILE
                m_options["private_key_file"] = optarg;
                break;

            case 'c':
                // -c, --controller=URL
                setController(optarg);
                break;

            case OptionRpcTls:
                // --rpc-tls
                m_options["rpc_tls"] = true;
                break;

            case 'l':
                // -l, --long
                m_options["long"] = true;
                break;
            
            case OptionConfigFile:
                // --config-file=CONFIG
                m_options["config-file"] = optarg;
                break;
            
            case OptionBatch:
                // --batch
                m_options["batch"] = true;
                break;
            
            case OptionNoHeader:
                // --no-header
                m_options["no_header"] = true;
                break;
            
            case OptionOnlyAscii:
                // --only-ascii
                m_options["only_ascii"] = true;
                break;

            case OptionColor:
                // --color=COLOR
                if (optarg)
                    m_options["color"] = optarg;
                else
                    m_options["color"] = "always";
                break;

            case 'h':
                // -h, --human-readable
                m_options["human_readable"] = true;
                break;

            case OptionPrintJson:
                // --print-json
                m_options["print_json"] = true;
                break;

            case OptionPrintRequest:
                // --print-request
                m_options["print_request"] = true;
                break;
            
            case 'i':
                // -i, --cluster-id=ID
                m_options["cluster_id"] = atoi(optarg);
                break;
            
            case OptionStat:
                // --stat
                m_options["stat"] = true;
                break;

            case OptionCreate:
                // --create
                m_options["create"] = true;
                break;
            
            case OptionMove:
                // --move
                m_options["move"] = true;
                break;
            
            case OptionRegister:
                // --register
                m_options["register"] = true;
                break;
            
            case OptionUnregister:
                // --unregister
                m_options["unregister"] = true;
                break;
            
            case 'L': 
                // --list
                m_options["list"] = true;
                break;

            case OptionListContainers:
                // --list-containers
                m_options["list_containers"] = true;
                break;
            
            case OptionListPartitions:
                // --list-partitions
                m_options["list_partitions"] = true;
                break;
            
            case OptionListImages:
                // --list-images
                m_options["list_images"] = true;
                break;
            
            case OptionListRegions:
                // --list-regions
                m_options["list_regions"] = true;
                break;
            
            case OptionListMemory:
                // --list-memory
                m_options["list_memory"] = true;
                break;
            
            case OptionGetAcl:
                // --get-acl
                m_options["get_acl"] = true;
                break;

            case OptionAddAcl:
                // --add-acl
                m_options["add_acl"] = true;
                break;
            
            case OptionListProcessors:
                // --list-processors
                m_options["list_processors"] = true;
                break;
            
            case OptionListSubnets:
                // --list-subnets
                m_options["list_subnets"] = true;
                break;
            
            case OptionListTemplates:
                // --list-templates
                m_options["list_templates"] = true;
                break;
            
            case OptionListNics:
                // --list-nics
                m_options["list_nics"] = true;
                break;
            
            case OptionListDisks:
                // --list-nics
                m_options["list_disks"] = true;
                break;
            
            case OptionDelete:
                // --delete
                m_options["delete"] = true;
                break;
            
            case OptionStart:
                // --start
                m_options["start"] = true;
                break;
            
            case OptionStop:
                // --stop
                m_options["stop"] = true;
                break;
            

            /*
             * Job related options.
             */
            case OptionWait:
                // --wait
                m_options["wait"] = true;
                break;
            
            case OptionJobTags:
                // --job-tags=LIST
                setJobTags(optarg);
                break;

            case 'G':
                // -G, --log
                m_options["log"] = true;
                break;
            
            case OptionSchedule:
                // --schedule=DATETIME
                m_options["schedule"] = optarg;
                break;
            
            case OptionRecurrence:
                // --recurrence=CRONTABSTRING
                m_options["recurrence"] = optarg;
                break;
            
            case OptionTimeout:
                // --timeout=SECONDS
                m_options["timeout"] = optarg;
                break;
            
            /*
             * Other command line options.
             */
            case OptionAcl:
                // --acl=ACLSTRING
                m_options["acl"] = optarg;
                break;
            
            case OptionOsKeyFile:
                // --os-key-file=PATH
                m_options["os_key_file"] = optarg;
                break;
            
            case OptionOsPassword:
                // --os-password=PASSWORD
                m_options["os_password"] = optarg;
                break;
            
            case OptionOsUser:
                // --os-user=USERNAME
                m_options["os_user"] = optarg;
                break;
            
            case OptionRefresh:
                // --refresh
                m_options["refresh"] = true;
                break;
            
            case OptionCloud:
                // --cloud=NAME
                m_options["cloud"] = optarg;
                break;
            
            case OptionRegion:
                // --region=REGION
                m_options["region"] = optarg;
                break;
            
            case OptionServers:
                // --servers=LIST
                if (!setServers(optarg))
                    return false;
                break;
            

            case '?':
            default:
                S9S_WARNING("Unrecognized command line option.");
                {
                    if (isascii(c)) {
                        m_errorMessage.sprintf("Unknown option '%c'.", c);
                    } else {
                        m_errorMessage.sprintf("Unkown option %d.", c);
                    }
                }
                m_exitStatus = BadOptions;
                return false;
        }
    }

    // 
    // The first extra argument is 'cluster', so we leave that out. We are
    // interested in the others.
    //
    for (int idx = optind + 1; idx < argc; ++idx)
    {
        m_extraArguments << argv[idx];
    }

    return true;
}

/**
 * Reads the command line options for the "controller" mode.
 */
bool
S9sOptions::readOptionsController(
        int    argc,
        char  *argv[])
{
    int           c;
    struct option long_options[] =
    {
        // Generic Options
        { "help",             no_argument,       0, OptionHelp            },
        { "debug",            no_argument,       0, OptionDebug           },
        { "verbose",          no_argument,       0, 'v'                   },
        { "version",          no_argument,       0, 'V'                   },
        { "cmon-user",        required_argument, 0, 'u'                   }, 
        { "password",         required_argument, 0, 'p'                   }, 
        { "private-key-file", required_argument, 0, OptionPrivateKeyFile  }, 
        { "controller",       required_argument, 0, 'c'                   },
        { "rpc-tls",          no_argument,       0, OptionRpcTls          },
        { "long",             no_argument,       0, 'l'                   },
        { "print-json",       no_argument,       0, OptionPrintJson       },
        { "print-request",    no_argument,       0, OptionPrintRequest    },
        { "color",            optional_argument, 0, OptionColor           },
        { "human-readable",   no_argument,       0, 'h'                   },
        { "config-file",      required_argument, 0, OptionConfigFile      },
        { "batch",            no_argument,       0, OptionBatch           },
        { "only-ascii",       no_argument,       0, OptionOnlyAscii       },
        { "no-header",        no_argument,       0, OptionNoHeader        },
        { "json-format",      required_argument, 0, OptionJSonFormat      },
        
        // Job Related Options
        { "wait",             no_argument,       0, OptionWait            },
        { "job-tags",         required_argument, 0, OptionJobTags         },
        { "log",              no_argument,       0, 'G'                   },
        { "schedule",         required_argument, 0, OptionSchedule        },
        { "recurrence",       required_argument, 0, OptionRecurrence      },
        { "timeout",          required_argument, 0, OptionTimeout         },

        // Main Option
        { "create-snapshot",  no_argument,       0, OptionCreateSnapshot  },
        { "enable-cmon-ha",   no_argument,       0, OptionEnableCmonHa    },
        { "get-cluster-info-cache-statistics", no_argument, 0, OptionGetClusterInfoCacheStatistics },
        { "get-ldap-config",  no_argument,       0, OptionGetLdapConfig   },
        { "list",             no_argument,       0, 'L'                   },
        { "ping",             no_argument,       0, OptionPing            },
        { "set-ldap-config",  no_argument,       0, OptionSetLdapConfig   },
        { "stat",             no_argument,       0, OptionStat            },
       
        // FIXME: remove this.
        //{ "cluster-id",       required_argument, 0, 'i'                   },
        
        { "acl",              required_argument, 0, OptionAcl             },
        { "cloud",            required_argument, 0, OptionCloud           },
        { "os-key-file",      required_argument, 0, OptionOsKeyFile       },
        { "os-password",      required_argument, 0, OptionOsPassword      },
        { "os-user",          required_argument, 0, OptionOsUser          },
        { "refresh",          no_argument,       0, OptionRefresh         },
        { "region",           required_argument, 0, OptionRegion          },
        { "servers",          required_argument, 0, OptionServers         },
        
        { "log-file",         required_argument, 0, OptionLogFile         },

        { 0, 0, 0, 0 }
    };

    optind = 0;
    //opterr = 0;
    for (;;)
    {
        int option_index = 0;
        c = getopt_long(
                argc, argv, "hvc:t:VgGu:", 
                long_options, &option_index);

        if (c == -1)
            break;

        switch (c)
        {
            case OptionHelp:
                // -h, --help
                m_options["help"] = true;
                break;
            
            case OptionDebug:
                // --debug
                m_options["debug"] = true;
                break;

            case 'v':
                // -v, --verbose
                m_options["verbose"] = true;
                break;
            
            case 'V':
                // -V, --version
                m_options["print-version"] = true;
                break;
            
            case 'u':
                // --cmon-user=USERNAME
                m_options["cmon_user"] = optarg;
                break;
            
            case 'p':
                // --password=PASSWORD
                m_options["password"] = optarg;
                break;
            
            case OptionPrivateKeyFile:
                // --private-key-file=FILE
                m_options["private_key_file"] = optarg;
                break;

            case 'c':
                // -c, --controller=URL
                setController(optarg);
                break;

            case OptionRpcTls:
                // --rpc-tls
                m_options["rpc_tls"] = true;
                break;

            case 'l':
                // -l, --long
                m_options["long"] = true;
                break;
            
            case OptionConfigFile:
                // --config-file=CONFIG
                m_options["config-file"] = optarg;
                break;
            
            case OptionBatch:
                // --batch
                m_options["batch"] = true;
                break;
            
            case OptionNoHeader:
                // --no-header
                m_options["no_header"] = true;
                break;
            
            case OptionJSonFormat:
                // --json-format=FORMATSTRING
                m_options["json_format"] = optarg;
                break;
            
            case OptionOnlyAscii:
                // --only-ascii
                m_options["only_ascii"] = true;
                break;

            case OptionColor:
                // --color=COLOR
                if (optarg)
                    m_options["color"] = optarg;
                else
                    m_options["color"] = "always";
                break;

            case 'h':
                // -h, --human-readable
                m_options["human_readable"] = true;
                break;

            case OptionPrintJson:
                // --print-json
                m_options["print_json"] = true;
                break;

            case OptionPrintRequest:
                // --print-request
                m_options["print_request"] = true;
                break;
            
            /*
             * Main options.
             */
            case OptionCreateSnaphotRepository:
                // --create-snapshot-repository
                m_options["create_snapshot_repository"] = true;
                break;

            case OptionListSnaphotRepository:
                // --list-snapshot-repository
                m_options["list_snapshot_repositories"] = true;
                break;

            case OptionDeleteSnaphotRepository:
                // --delete-snapshot-repository
                m_options["delete_snapshot_repository"] = true;
                break;

            case OptionCreateSnapshot:
                // --create-snapshot
                m_options["create_snapshot"] = true;
                break;

            case OptionEnableCmonHa:
                // --enable-cmon-ha
                m_options["enable_cmon_ha"] = true;
                break;

            case OptionGetLdapConfig:
                // --get-ldap-config
                m_options["get_ldap_config"] = true;
                break;

            case OptionGetClusterInfoCacheStatistics:
                // --get-cluster-info-cache-statistics
                m_options["get_cluster_info_cache_statistics"] = true;
                break;

            case 'L': 
                // --list
                m_options["list"] = true;
                break;
            
            case OptionPing:
                // --ping
                m_options["ping"] = true;
                break;

            case OptionSetLdapConfig:
                // --set-ldap-config
                m_options["set_ldap_config"] = true;
                break;
                
            case OptionStat:
                // --stat
                m_options["stat"] = true;
                break;

            /*
             * Job related options.
             */
            case OptionWait:
                // --wait
                m_options["wait"] = true;
                break;
            
            case OptionJobTags:
                // --job-tags=LIST
                setJobTags(optarg);
                break;

            case 'G':
                // -G, --log
                m_options["log"] = true;
                break;
            
            case OptionSchedule:
                // --schedule=DATETIME
                m_options["schedule"] = optarg;
                break;
            
            case OptionRecurrence:
                // --recurrence=CRONTABSTRING
                m_options["recurrence"] = optarg;
                break;
            
            case OptionTimeout:
                // --timeout=SECONDS
                m_options["timeout"] = optarg;
                break;
            
            /*
             * Other command line options.
             */ 
            case OptionLogFile:
                // --log-file=FILE
                m_options["log_file"] = optarg;
                break;            

            case '?':
            default:
                S9S_WARNING("Unrecognized command line option.");
                {
                    if (isascii(c)) {
                        m_errorMessage.sprintf("Unknown option '%c'.", c);
                    } else {
                        m_errorMessage.sprintf("Unkown option %d.", c);
                    }
                }
                m_exitStatus = BadOptions;
                return false;
        }
    }

    // 
    // The first extra argument is 'cluster', so we leave that out. We are
    // interested in the others.
    //
    for (int idx = optind + 1; idx < argc; ++idx)
    {
        m_extraArguments << argv[idx];
    }

    return true;
}

/**
 * Reads the command line options for the "tree" mode.
 */
bool
S9sOptions::readOptionsTree(
        int    argc,
        char  *argv[])
{
    int           c;
    struct option long_options[] =
    {
        // Generic Options
        { "help",             no_argument,       0, OptionHelp            },
        { "debug",            no_argument,       0, OptionDebug           },
        { "verbose",          no_argument,       0, 'v'                   },
        { "version",          no_argument,       0, 'V'                   },
        { "cmon-user",        required_argument, 0, 'u'                   }, 
        { "password",         required_argument, 0, 'p'                   }, 
        { "private-key-file", required_argument, 0, OptionPrivateKeyFile  }, 
        { "controller",       required_argument, 0, 'c'                   },
        { "rpc-tls",          no_argument,       0, OptionRpcTls          },
        { "long",             no_argument,       0, 'l'                   },
        { "print-json",       no_argument,       0, OptionPrintJson       },
        { "print-request",    no_argument,       0, OptionPrintRequest    },
        { "color",            optional_argument, 0, OptionColor           },
        { "human-readable",   no_argument,       0, 'h'                   },
        { "config-file",      required_argument, 0, OptionConfigFile      },
        { "batch",            no_argument,       0, OptionBatch           },
        { "only-ascii",       no_argument,       0, OptionOnlyAscii       },
        { "no-header",        no_argument,       0, OptionNoHeader        },

        // Main Option
        { "access",           no_argument,       0, OptionAccess          },
        { "add-acl",          no_argument,       0, OptionAddAcl          },
        { "add-tag",          no_argument,       0, OptionAddTag          },
        { "cat",              no_argument,       0, OptionCat             },
        { "chown",            no_argument,       0, OptionChOwn           },
        { "delete",           no_argument,       0, OptionDelete          },
        { "get-acl",          no_argument,       0, OptionGetAcl          },
        { "list",             no_argument,       0, 'L'                   },
        { "mkdir",            no_argument,       0, OptionMkdir           },
        { "move",             no_argument,       0, OptionMove            },
        { "remove-acl",       no_argument,       0, OptionRemoveAcl       },
        { "remove-tag",       no_argument,       0, OptionRemoveTag       },
        { "rmdir",            no_argument,       0, OptionRmdir           },
        { "save",             no_argument,       0, OptionSave            },
        { "stat",             no_argument,       0, OptionStat            },
        { "touch",            no_argument,       0, OptionMkfile          }, 
        { "tree",             no_argument,       0, OptionTree            },
        { "watch",            no_argument,       0, OptionWatch           },
       
        // Other options.
        { "acl",              required_argument, 0, OptionAcl             },
        { "all",              no_argument,       0, OptionAll             },
        { "directory",        no_argument,       0, 'd'                   },
        { "full-path",        no_argument,       0, OptionFullPath        },
        { "owner",            required_argument, 0, OptionOwner           },
        { "privileges",       required_argument, 0, OptionPrivileges      },
        { "recursive",        no_argument,       0, 'R'                   },
        { "refresh",          no_argument,       0, OptionRefresh         },
        { "tag",              required_argument, 0, OptionTag             },

        { "log-file",         required_argument, 0, OptionLogFile         },
        { "input-file",       required_argument, 0, OptionInputFile       },

        { 0, 0, 0, 0 }
    };

    optind = 0;
    //opterr = 0;
    for (;;)
    {
        int option_index = 0;
        c = getopt_long(
                argc, argv, "hvc:t:VgGu:Rd", 
                long_options, &option_index);

        if (c == -1)
            break;

        switch (c)
        {
            case OptionHelp:
                // -h, --help
                m_options["help"] = true;
                break;
            
            case OptionDebug:
                // --debug
                m_options["debug"] = true;
                break;

            case 'v':
                // -v, --verbose
                m_options["verbose"] = true;
                break;
            
            case 'V':
                // -V, --version
                m_options["print-version"] = true;
                break;
            
            case 'u':
                // --cmon-user=USERNAME
                m_options["cmon_user"] = optarg;
                break;
            
            case 'p':
                // --password=PASSWORD
                m_options["password"] = optarg;
                break;
            
            case OptionPrivateKeyFile:
                // --private-key-file=FILE
                m_options["private_key_file"] = optarg;
                break;

            case 'c':
                // -c, --controller=URL
                setController(optarg);
                break;

            case OptionRpcTls:
                // --rpc-tls
                m_options["rpc_tls"] = true;
                break;

            case 'l':
                // -l, --long
                m_options["long"] = true;
                break;
            
            case OptionConfigFile:
                // --config-file=CONFIG
                m_options["config-file"] = optarg;
                break;
            
            case OptionBatch:
                // --batch
                m_options["batch"] = true;
                break;
            
            case OptionNoHeader:
                // --no-header
                m_options["no_header"] = true;
                break;
            
            case OptionOnlyAscii:
                // --only-ascii
                m_options["only_ascii"] = true;
                break;

            case OptionColor:
                // --color=COLOR
                if (optarg)
                    m_options["color"] = optarg;
                else
                    m_options["color"] = "always";
                break;

            case 'h':
                // -h, --human-readable
                m_options["human_readable"] = true;
                break;

            case OptionPrintJson:
                // --print-json
                m_options["print_json"] = true;
                break;

            case OptionPrintRequest:
                // --print-request
                m_options["print_request"] = true;
                break;
            
            case 'i':
                // -i, --cluster-id=ID
                m_options["cluster_id"] = atoi(optarg);
                break;

            /*
             * Main options.
             */
            case OptionStat:
                // --stat
                m_options["stat"] = true;
                break;
            
            case OptionMkfile:
                // --touch
                m_options["mkfile"] = true;
                break;

            case OptionTree:
                // --tree
                m_options["tree"] = true;
                break;

             case OptionWatch:
                // --watch
                m_options["watch"] = true;
                break;

            case OptionMove:
                // --move
                m_options["move"] = true;
                break;
            
            case 'L': 
                // --list
                m_options["list"] = true;
                break;

            case OptionMkdir:
                // --mkdir
                m_options["mkdir"] = true;
                break;
            
            case OptionRmdir:
                // --rmdir
                m_options["rmdir"] = true;
                break;
            
            case OptionSave:
                // --save
                m_options["save"] = true;
                break;

            case OptionGetAcl:
                // --get-acl
                m_options["get_acl"] = true;
                break;
            
            case OptionCat:
                // --cat
                m_options["cat"] = true;
                break;

            case OptionAccess:
                // --access
                m_options["access"] = true;
                break;

            case OptionAddAcl:
                // --add-acl
                m_options["add_acl"] = true;
                break;
            
            case OptionAddTag:
                // --add-tag
                m_options["add_tag"] = true;
                break;

            case OptionRemoveAcl:
                // --remove-acl
                m_options["remove_acl"] = true;
                break;
            
            case OptionRemoveTag:
                // --remove-tag
                m_options["remove_tag"] = true;
                break;

            case OptionChOwn:
                // --chown
                m_options["chown"] = true;
                break;
            
            case OptionDelete:
                // --delete
                m_options["delete"]  = true;
                break;
            
            /*
             * Other command line options.
             */
            case OptionAcl:
                // --acl=ACLSTRING
                m_options["acl"] = optarg;
                break;
            
            case OptionAll:
                // --all
                m_options["all"] = true;
                break;
            
            case 'd':
                // -d, --directory
                m_options["directory"] = true;
                break;


            case OptionOwner:
                // --owner=USER | --owner=USER.GROUP
                m_options["owner"] = optarg;
                break;
            
            case OptionPrivileges:
                // --privileges=PRIVILEGES
                m_options["privileges"] = optarg;
                break;

            case 'R':
                // --recursive
                m_options["recursive"] = true;
                break;

            case OptionRefresh:
                // --refresh
                m_options["refresh"] = true;
                break;
            
            case OptionFullPath:
                // --full-path
                m_options["full_path"] = true;
                break;
            
            case OptionTag:
                // --tag
                m_options["tag"] = optarg;
                break;

            case OptionLogFile:
                // --log-file=FILE
                m_options["log_file"] = optarg;
                break;
            
            case OptionInputFile:
                // --input-file=FILE
                m_options["input_file"] = optarg;
                break;

            case '?':
            default:
                S9S_WARNING("Unrecognized command line option.");
                {
                    if (isascii(c)) {
                        m_errorMessage.sprintf("Unknown option '%c'.", c);
                    } else {
                        m_errorMessage.sprintf("Unkown option %d.", c);
                    }
                }
                m_exitStatus = BadOptions;
                return false;
        }
    }

    // 
    // The first extra argument is 'cluster', so we leave that out. We are
    // interested in the others.
    //
    for (int idx = optind + 1; idx < argc; ++idx)
    {
        m_extraArguments << argv[idx];
    }

    return true;
}

/**
 * \returns True if the command line options seem to be ok in "script" mode.
 */
bool
S9sOptions::checkOptionsScript()
{
    int countOptions = 0;

    if (isHelpRequested())
        return true;

    /*
     * Checking if multiple operations are requested.
     */
    if (isTreeRequested())
        countOptions++;
    
    if (isExecuteRequested())
        countOptions++;
    
    if (isRunRequested())
        countOptions++;
    
    if (isSystemRequested())
        countOptions++;

    if (countOptions > 1)
    {
        m_errorMessage = 
            "The main options are mutually exclusive.";

        m_exitStatus = BadOptions;

        return false;
    } else if (countOptions == 0)
    {
        m_errorMessage = "One of the main options is mandatory.";
        m_exitStatus = BadOptions;

        return false;
    }

    return true;
}

/**
 * \returns True if the command line options seem to be ok in "script" mode.
 */
bool
S9sOptions::checkOptionsSheet()
{
    int countOptions = 0;

    if (isHelpRequested())
        return true;

    /*
     * Checking if multiple operations are requested.
     */
    if (isListRequested())
        countOptions++;
    else if (isStatRequested())
        countOptions++;
    else if (isCreateRequested())
        countOptions++;
    else if (isEditRequested())
        countOptions++;
    
    if (countOptions > 1)
    {
        m_errorMessage = "The main options are mutually exclusive.";
        m_exitStatus = BadOptions;

        return false;
    } else if (countOptions == 0)
    {
        m_errorMessage = "One of the main options is mandatory.";
        m_exitStatus = BadOptions;

        return false;
    }

    return true;
}

/**
 * \returns True if the command line options seem to be ok in "server" mode.
 */
bool
S9sOptions::checkOptionsServer()
{
    int countOptions = 0;

    if (isHelpRequested())
        return true;

    /*
     * Checking if multiple operations are requested.
     */
    if (isTreeRequested())
    {
        countOptions++;
        if (nExtraArguments() > 1) 
        {
            m_errorMessage = 
                "The --tree option enables only one command line argument: "
                "the path to print.";
            m_exitStatus = BadOptions;
            return false;
        }
    }

    if (isDeleteRequested())
        countOptions++;
    
    if (isCreateRequested())
        countOptions++;
    
    if (isMoveRequested())
        countOptions++;

    if (isRegisterRequested())
        countOptions++;
    
    if (isUnregisterRequested())
        countOptions++;
    
    if (isListContainersRequested())
        countOptions++;
    
    if (isListPartitionsRequested())
        countOptions++;
    
    if (isListImagesRequested())
        countOptions++;
    
    if (isListRegionsRequested())
        countOptions++;
    
    if (isListMemoryRequested())
        countOptions++;
    
    if (isGetAclRequested())
        countOptions++;
    
    if (isAddAclRequested())
        countOptions++;
    
    if (isListProcessorsRequested())
        countOptions++;
    
    if (isListSubnetsRequested())
        countOptions++;
    
    if (isListTemplatesRequested())
        countOptions++;
    
    if (isListNicsRequested())
        countOptions++;
    
    if (isListDisksRequested())
        countOptions++;
    
    if (isListRequested())
        countOptions++;
    
    if (isStatRequested())
        countOptions++;
    
    if (isStartRequested())
        countOptions++;
    
    if (isStopRequested())
        countOptions++;

    if (countOptions > 1)
    {
        m_errorMessage = "Main options are mutually exclusive.";
        m_exitStatus = BadOptions;
        return false;
    } else if (countOptions == 0)
    {
        m_errorMessage = "Main option is required.";
        m_exitStatus = BadOptions;

        return false;
    }

    return true;
}

/**
 * \returns True if the command line options seem to be ok in "controller" mode.
 */
bool
S9sOptions::checkOptionsController()
{
    int countOptions = 0;

    if (isHelpRequested())
        return true;

    /*
     * Checking if multiple operations are requested.
     */
    if (isCreateSnapshotRequested())
        countOptions++;

    if (isEnableCmonHaRequested())
        countOptions++;

    if (isListRequested())
        countOptions++;
    
    if (isPingRequested())
        countOptions++;
    
    if (isStatRequested())
        countOptions++;
    
    if (isGetLdapConfigRequested())
        countOptions++;
    
    if (isGetClusterInfoCacheStatisticsRequested())
        countOptions++;
    
    if (isSetLdapConfigRequested())
        countOptions++;

    if (countOptions > 1)
    {
        m_errorMessage = "Main options are mutually exclusive.";
        m_exitStatus = BadOptions;
        return false;
    } else if (countOptions == 0)
    {
        m_errorMessage = "Main option is required.";
        m_exitStatus = BadOptions;

        return false;
    }

    return true;
}

/**
 * \returns True if the command line options seem to be ok in "tree" mode.
 */
bool
S9sOptions::checkOptionsTree()
{
    int countOptions = 0;

    if (isHelpRequested())
        return true;

    /*
     * Checking if multiple operations are requested.
     */
    if (isTreeRequested())
    {
        countOptions++;
        if (nExtraArguments() > 1) 
        {
            m_errorMessage = 
                "The --tree option enables only one command line argument: "
                "the path to print.";
            m_exitStatus = BadOptions;
            return false;
        }
    }

    if (isMoveRequested())
        countOptions++;

    if (isGetAclRequested())
        countOptions++;
    
    if (isCatRequested())
        countOptions++;
    
    if (isAccessRequested())
        countOptions++;

    if (isAddAclRequested())
        countOptions++;

    if (isChOwnRequested())
        countOptions++;
    
    if (isMkdirRequested())
        countOptions++;
    
    if (isMkfileRequested())
        countOptions++;
    
    if (isRmdirRequested())
        countOptions++;
    
    if (isSaveRequested())
        countOptions++;
 
    if (isRemoveAclRequested())
        countOptions++;
    
    if (isListRequested())
        countOptions++;
    
    if (isDeleteRequested())
        countOptions++;
    
    if (isWatchRequested())
        countOptions++;
    
    if (isStatRequested())
        countOptions++;
    
    if (isAddTagRequested())
        countOptions++;
    
    if (isRemoveTagRequested())
        countOptions++;
    
    if (countOptions > 1)
    {
        m_errorMessage = "Only one of the main options are allowed.";
        m_exitStatus = BadOptions;
        return false;
    } else if (countOptions == 0)
    {
        m_errorMessage = "One of the main options is mandatory.";
        m_exitStatus = BadOptions;
        return false;
    }

    return true;
}

bool
S9sOptions::readOptionsNoMode(
        int    argc,
        char  *argv[])
{
    S9S_DEBUG("");
    int           c;
    struct option long_options[] =
    {
        { "help",             no_argument,       0, OptionHelp               },
        { "verbose",          no_argument,       0, 'v'                      },
        { "version",          no_argument,       0, 'V'                      },
        
        { "color",            optional_argument, 0, OptionColor              },
        { 0, 0, 0, 0 }
    };

    for (;;)
    {
        int option_index = 0;
        c = getopt_long(argc, argv, "hvc:V", long_options, &option_index);

        if (c == -1)
            break;

        switch (c)
        {
            case OptionHelp:
                m_options["help"] = true;
                break;

            case 'v':
                m_options["verbose"] = true;
                break;
            
            case 'V':
                m_options["print-version"] = true;
                break;
            
            case OptionColor:
                // --color=COLOR
                if (optarg)
                    m_options["color"] = optarg;
                else
                    m_options["color"] = "always";
                break;

            case '?':
            default:
                S9S_WARNING("Unrecognized command line option.");
                {
                    if (isascii(c)) {
                        m_errorMessage.sprintf("Unknown option '%c'.", c);
                    } else {
                        m_errorMessage.sprintf("Unkown option %d.", c);
                    }
                }
                m_exitStatus = BadOptions;
                return false;
        }
    }

    return true;
}

/**
 * Reads the command line options in "cloud-credentials" subcommand
 */
bool
S9sOptions::readOptionsCloudCredentials(
        int argc,
        char *argv[])
{
    int c;
    struct option long_options[] =
            {
                    // Generic Options
                    {"batch",            no_argument,       0, OptionBatch},
                    {"cmon-user",        required_argument, 0, 'u'}, 
                    {"password",         required_argument, 0, 'p'}, 
                    {"color",            optional_argument, 0, OptionColor},
                    {"debug",            no_argument,       0, OptionDebug},
                    {"help",             no_argument,       0, OptionHelp},
                    {"human-readable",   no_argument,       0, 'h'},
                    {"long",             no_argument,       0, 'l'},
                    {"no-header",        no_argument,       0, OptionNoHeader},
                    {"controller",       required_argument, 0, 'c'},
                    {"print-json",       no_argument,       0, OptionPrintJson},
                    {"print-request",    no_argument,       0, OptionPrintRequest},
                    {"rpc-tls",          no_argument,       0, OptionRpcTls},
                    {"verbose",          no_argument,       0, 'v'},
                    {"version",          no_argument,       0, 'V'},

                    // Main Options
                    {"list",             no_argument, 0,       OptionCloudCredentialsList},
                    {"create",           no_argument, 0,       OptionCloudCredentialsCreate},
                    {"delete",           no_argument, 0,       OptionCloudCredentialsDelete},
                    {"cloud-provider",   required_argument, 0, OptionCloudProvider},
                    {"name",             required_argument, 0, OptionCredentialName},
                    // Arguments on aws and s3
                    {"s3-region",        required_argument, 0, OptionS3Region},
                    {"s3-access-key-id", required_argument, 0, OptionS3AccessKeyId},
                    {"s3-secret-key",    required_argument, 0, OptionS3SecretKey},
                    {"endpoint",         required_argument, 0, OptionEndpoint},
                    {"use-ssl",          optional_argument, 0, OptionUseSsl},
                    {"insecure-ssl",     optional_argument, 0, OptionInsecureSsl},
                    {"credential-id",    required_argument, 0, OptionCredentialId},
                    // optionals
                    {"comment",          required_argument, 0, OptionComment},

                    {0, 0,                                  0, 0}
            };

    optind = 0;
    for (;;)
    {
        int option_index = 0;
        c = getopt_long(
                argc, argv, "hvc:t:V",
                long_options, &option_index);

        if (c == -1)
            break;

        switch (c)
        {
            case OptionHelp:
                // --help
                m_options["help"] = true;
                break;

            case OptionDebug:
                // --debug
                m_options["debug"] = true;
                break;

            case 'v':
                // -v, --verbose
                m_options["verbose"] = true;
                break;

            case 'V':
                // -V, --version
                m_options["print-version"] = true;
                break;

            case 'u':
                // --cmon-user=USERNAME
                m_options["cmon_user"] = optarg;
                break;
            
            case 'p':
                // --password=PASSWORD
                m_options["password"] = optarg;
                break;

            case 'c':
                // -c, --controller
                setController(optarg);
                break;

            case 'l':
                // -l, --long
                m_options["long"] = true;
                break;

            case OptionBatch:
                // --batch
                m_options["batch"] = true;
                break;

            case OptionNoHeader:
                // --no-header
                m_options["no_header"] = true;
                break;

            case OptionColor:
                // --color=COLOR
                if (optarg)
                    m_options["color"] = optarg;
                else
                    m_options["color"] = "always";
                break;

            case 'h':
                // -h, --human-readable
                m_options["human_readable"] = true;
                break;

            case OptionPrintJson:
                // --print-json
                m_options["print_json"] = true;
                break;

            case OptionPrintRequest:
                // --print-request
                m_options["print_request"] = true;
                break;

            case OptionRpcTls:
                // --rpc-tls
                m_options["rpc_tls"] = true;
                break;


            /*
             * Options related to cloud credentials
             */
            case OptionCloudCredentialsList:
                // --list
                m_options["list_cloud_credentials"] = true;
                break;

            case OptionCloudCredentialsCreate:
                // --create
                m_options["create_cloud_credential"] = true;
                break;

            case OptionCloudCredentialsDelete:
                // --delete
                m_options["delete_cloud_credential"] = true;
                break;

            case OptionCloudProvider:
                // --cloud-provider
                m_options["cloud_provider"] = optarg;
                break;

            case OptionCredentialName:
                // --cloud-provider
                m_options["credential_name"] = optarg;
                break;

            case OptionS3Region:
                // --s3-region
                m_options["s3_region"] = optarg;
                break;

            case OptionS3AccessKeyId:
                // --s3-access-key-id
                m_options["s3_access_key_id"] = optarg;
                break;

            case OptionS3SecretKey:
                // --s3-secret-key
                m_options["s3_secret_key"] = optarg;
                break;

            case OptionEndpoint:
                // --endpoint
                m_options["endpoint"] = optarg;
                break;

            case OptionUseSsl:
                // --use-ssl[=BOOLEAN]
                if (optarg)
                    m_options["use_ssl"] = S9sString(optarg).toBoolean();
                else
                    m_options["use_ssl"] = true;
                break;

            case OptionInsecureSsl:
                // --insecure-ssl[=BOOLEAN]
                if (optarg)
                    m_options["insecure_ssl"] = S9sString(optarg).toBoolean();
                else
                    m_options["insecure_ssl"] = false;
                break;

            case OptionCredentialId:
                // --credential-id
                m_options["credential_id"] = optarg;
                break;

            // optional
            case OptionComment:
                // --comment
                m_options["comment"] = optarg;
                break;


            case '?':
            default:
            S9S_WARNING("Unrecognized command line option.");
                {
                    if (isascii(c))
                    {
                        m_errorMessage.sprintf("Unknown option '%c'.", c);
                    } else
                    {
                        m_errorMessage.sprintf("Unkown option %d.", c);
                    }
                }
                m_exitStatus = BadOptions;
                return false;
        }
    }

    return true;
}

/**
 * Reads the command line options in "watchlists" subcommand
 */
bool
S9sOptions::readOptionsWatchlists(
        int argc,
        char *argv[])
{
    int c;
    struct option long_options[] =
            {
                    // Generic Options
                    {"batch",            no_argument,       0, OptionBatch},
                    {"cmon-user",        required_argument, 0, 'u'},
                    {"password",         required_argument, 0, 'p'},
                    {"color",            optional_argument, 0, OptionColor},
                    {"debug",            no_argument,       0, OptionDebug},
                    {"help",             no_argument,       0, OptionHelp},
                    {"human-readable",   no_argument,       0, 'h'},
                    {"long",             no_argument,       0, 'l'},
                    {"no-header",        no_argument,       0, OptionNoHeader},
                    {"controller",       required_argument, 0, 'c'},
                    {"print-json",       no_argument,       0, OptionPrintJson},
                    {"print-request",    no_argument,       0, OptionPrintRequest},
                    {"rpc-tls",          no_argument,       0, OptionRpcTls},
                    {"verbose",          no_argument,       0, 'v'},
                    {"version",          no_argument,       0, 'V'},

                    // Main Options
                    {"list",             no_argument, 0,       OptionWatchlistsList},
                    {"create",           no_argument, 0,       OptionWatchlistCreate},
                    {"update",           no_argument, 0,       OptionWatchlistUpdate},
                    {"delete",           no_argument, 0,       OptionWatchlistDelete},
                    // Arguments when creating or updating watchlists
                    {"watchlist-id",     required_argument, 0, OptionWatchlistId},
                    {"name",             required_argument, 0, OptionWatchlistName},
                    {"topics",           required_argument, 0, OptionWatchlistTopics},
                    {"clusters",         required_argument, 0, OptionWatchlistClusters},
                    {"page-by",         required_argument, 0, OptionWatchlistPageBy},
                    {"grid",             required_argument, 0, OptionWatchlistGrid},
                    {"owner-id",         required_argument, 0, OptionWatchlistOwnerId},
                    {"properties",       required_argument, 0, OptionWatchlistProperties},

                    // optionals
                    {"comment",          required_argument, 0, OptionComment},

                    {0, 0,                                  0, 0}
            };

    optind = 0;
    for (;;)
    {
        int option_index = 0;
        c = getopt_long(
                argc, argv, "hvc:t:V",
                long_options, &option_index);

        if (c == -1)
            break;

        switch (c)
        {
            case OptionHelp:
                // --help
                m_options["help"] = true;
                break;

            case OptionDebug:
                // --debug
                m_options["debug"] = true;
                break;

            case 'v':
                // -v, --verbose
                m_options["verbose"] = true;
                break;

            case 'V':
                // -V, --version
                m_options["print-version"] = true;
                break;

            case 'u':
                // --cmon-user=USERNAME
                m_options["cmon_user"] = optarg;
                break;

            case 'p':
                // --password=PASSWORD
                m_options["password"] = optarg;
                break;

            case 'c':
                // -c, --controller
                setController(optarg);
                break;

            case 'l':
                // -l, --long
                m_options["long"] = true;
                break;

            case OptionBatch:
                // --batch
                m_options["batch"] = true;
                break;

            case OptionNoHeader:
                // --no-header
                m_options["no_header"] = true;
                break;

            case OptionColor:
                // --color=COLOR
                if (optarg)
                    m_options["color"] = optarg;
                else
                    m_options["color"] = "always";
                break;

            case 'h':
                // -h, --human-readable
                m_options["human_readable"] = true;
                break;

            case OptionPrintJson:
                // --print-json
                m_options["print_json"] = true;
                break;

            case OptionPrintRequest:
                // --print-request
                m_options["print_request"] = true;
                break;

            case OptionRpcTls:
                // --rpc-tls
                m_options["rpc_tls"] = true;
                break;


            /*
             * Options related to cloud credentials
             */
            case OptionWatchlistsList:
                // --list
                m_options["list_watchlists"] = true;
                break;

            case OptionWatchlistCreate:
                // --create
                m_options["create_watchlist"] = true;
                break;

            case OptionWatchlistUpdate:
                // --update
                m_options["update_watchlist"] = true;
                break;

            case OptionWatchlistDelete:
                // --delete
                m_options["delete_watchlist"] = true;
                break;

            case OptionWatchlistId:
                // --watchlist-id
                m_options["watchlist_id"] = optarg;
                break;

            case OptionWatchlistName:
                // --name
                m_options["watchlist_name"] = optarg;
                break;

            case OptionWatchlistTopics:
                // --topics
                m_options["topics"] = optarg;
                break;

            case OptionWatchlistClusters:
                // --clusters
                m_options["clusters"] = optarg;
                break;

            case OptionWatchlistPageBy:
                // --page-by
                m_options["page_by"] = optarg;
                break;

            case OptionWatchlistGrid:
                // --watchlist-name
                m_options["grid"] = optarg;
                break;

            case OptionWatchlistOwnerId:
                // --owner-id
                m_options["owner_id"] = optarg;
                break;

            case OptionWatchlistProperties:
                // --properties
                m_options["properties"] = optarg;
                break;

            // optional
            case OptionComment:
                // --comment
                m_options["comment"] = optarg;
                break;


            case '?':
            default:
            S9S_WARNING("Unrecognized command line option.");
                {
                    if (isascii(c))
                    {
                        m_errorMessage.sprintf("Unknown option '%c'.", c);
                    } else
                    {
                        m_errorMessage.sprintf("Unkown option %d.", c);
                    }
                }
                m_exitStatus = BadOptions;
                return false;
        }
    }

    return true;
}

/**
 * \returns True if the command line options seem to be ok.
 */
bool
S9sOptions::checkOptionsWatchlists()
{
    int countOptions = 0;

    if (isHelpRequested())
        return true;

    /*
     * Checking if multiple operations are requested.
     */
    if (isListWatchlists())
        countOptions++;
    if (isDeleteWatchlist())
        countOptions++;
    if (isCreateWatchlist())
        countOptions++;
    if (isUpdateWatchlist())
        countOptions++;

    if (countOptions == 0)
    {
        m_errorMessage = "One of the main options is mandatory.";
        m_exitStatus = BadOptions;
        return false;
    }
    if (countOptions > 1)
    {
        m_errorMessage = "Please provide only one of the main options.";
        m_exitStatus = BadOptions;
        return false;
    }

    if(isDeleteWatchlist())
    {
        /*
         * The --watchlist-id option is required
         */
        if(!hasWatchlistIdOption())
        {
            m_errorMessage = "The --watchlist-id option must be used when using delete watchlist operation.";
            m_exitStatus = BadOptions;
            return false;
        }
        if(watchlistId() < 0)
        {
            m_errorMessage = "The --watchlist-id option must be positive when using it on delete watchlist operation.";
            m_exitStatus = BadOptions;
            return false;
        }

    }

    if(isCreateWatchlist() || isUpdateWatchlist())
    {
        /*
         * The -n-ame option is required
         */
        if(!hasWatchlistNameOption())
        {
            m_errorMessage = "The --name option must be used when creating watchlist operation.";
            m_exitStatus = BadOptions;
            return false;
        }
        /*
         * The --topics option is required
         */
        if(!hasClustersOption())
        {
            m_errorMessage = "The --cluster option must be used when creating watchlist operation.";
            m_exitStatus = BadOptions;
            return false;
        }
        if(!hasTopicsOption())
        {
            m_errorMessage = "The --cluster option must be used when creating watchlist operation.";
            m_exitStatus = BadOptions;
            return false;
        }

    }

    if(isUpdateWatchlist())
    {
        /*
         * The --watchlist-id option is required
         */
        if(!hasWatchlistIdOption())
        {
            m_errorMessage = "The --watchlist-id option must be used when update watchlist operation.";
            m_exitStatus = BadOptions;
            return false;
        }

    }


    if(isListWatchlists())
    {
        /*
         * The --watchlist-id option is required
         */
        if(hasWatchlistIdOption() && watchlistId() < 0)
        {
            m_errorMessage = "The --watchlist-id option must be positive when using it on list watchlist operation.";
            m_exitStatus = BadOptions;
            return false;
        }
    }

    return true;
}



/**
 * Reads the command line options in "controllers" subcommand
 */
bool
S9sOptions::readOptionsControllers(
        int argc,
        char *argv[])
{
    int c;
    struct option long_options[] =
            {
                    // Generic Options
                    {"batch",            no_argument,       0, OptionBatch},
                    {"cmon-user",        required_argument, 0, 'u'},
                    {"password",         required_argument, 0, 'p'},
                    {"color",            optional_argument, 0, OptionColor},
                    {"debug",            no_argument,       0, OptionDebug},
                    {"help",             no_argument,       0, OptionHelp},
                    {"human-readable",   no_argument,       0, 'h'},
                    {"long",             no_argument,       0, 'l'},
                    {"no-header",        no_argument,       0, OptionNoHeader},
                    {"controller-port",  required_argument, 0, 'P'},
                    {"controller",       required_argument, 0, 'c'},
                    {"print-json",       no_argument,       0, OptionPrintJson},
                    {"print-request",    no_argument,       0, OptionPrintRequest},
                    {"rpc-tls",          no_argument,       0, OptionRpcTls},
                    {"verbose",          no_argument,       0, 'v'},
                    {"version",          no_argument,       0, 'V'},

                    { "os-sudo-password",   required_argument, 0, OptionOsSudoPassword },
                    { "os-sudo-user",       required_argument, 0, OptionOsSudoUser },
                    { "os-elevation",       required_argument, 0, OptionOsElevation },
                    { "access-check-cmd",   required_argument, 0, OptionAccessCheckCmd },
                    { "os-user",            required_argument, 0, OptionOsUser },
                    { "os-key-file",        required_argument, 0, OptionOsKeyFile },
                    { "os-password",        required_argument, 0, OptionOsPassword },
                    
                    
                    // Main Options
                    {"list",             no_argument, 0,       OptionControllersList},
                    {"print-deployment-info", no_argument, 0,  OptionPrintDeploymentInfo},
                    {"add-controller",   no_argument, 0,       OptionAddController},
                    {"add-db",           no_argument, 0,       OptionAddDb},
                    {"delete-db",        no_argument, 0,       OptionDeleteDb},
                    {"list-db",          no_argument, 0,       OptionListDb},
                    {"add-services-bundle", no_argument, 0,  OptionAddServicesBundle},
                    {"delete-services-bundle", no_argument, 0, OptionDeleteServicesBundle},
                    {"list-services-bundles", no_argument, 0, OptionListServicesBundles},
                    {"bootstrap-db",     no_argument, 0,       OptionBootstrapDb},
                    {"pool-readiness",   no_argument, 0,       OptionPoolReadiness},
                    {"assignment",       no_argument, 0,       OptionAssignedController},
                    {"set-pool-mode",   no_argument,  0,       OptionSetPoolMode},
                    {"unset-pool-mode", no_argument,  0,       OptionUnsetPoolMode},
                    {"start",            no_argument, 0,       OptionStartController},
                    {"stop",             no_argument, 0,       OptionStopController},
                    {"remove-controller", no_argument, 0,      OptionRemoveController},
                    {"update-cmon",      no_argument, 0,       OptionUpdateCmon},
                    {"no-services-bundle", no_argument, 0,     OptionNoServicesBundle},
                    {"set-max-clusters-capacity", required_argument, 0, OptionSetMaxClustersCapacity},
                    {"add-openbao",      no_argument, 0,       OptionAddOpenBao},
                    {"remove-openbao",   no_argument, 0,       OptionRemoveOpenBao},
                    {"stop-openbao",     no_argument, 0,       OptionStopOpenBao},
                    {"start-openbao",    no_argument, 0,       OptionStartOpenBao},
                    {"list-config-storage", no_argument, 0,    OptionListConfigStorage},
                    {"list-openbao-versions", no_argument, 0,  OptionListOpenBaoVersions},
                    {"force",                    no_argument,       0, OptionForce},
                    // Arguments when creating or updating controllers
                    {"controller-id",    required_argument, 0, OptionControllerId},
                    {"node",             required_argument, 0, OptionNode},
                    {"site",             required_argument, 0, OptionSite},
                    {"cluster-id",       required_argument, 0, OptionDbClusterId},
                    {"provider-version", required_argument, 0, OptionProviderVersion},
                    {"conf-storage",     required_argument, 0, OptionConfStorage},
                    {"granted-network-mask", required_argument, 0, OptionGrantedNetworkMask},
                    {"no-require-db-cluster", no_argument, 0,  OptionNoRequireDbCluster},
                    {"use-internal-repos", no_argument,     0, OptionUseInternalRepos },
                    {"uninstall",        no_argument,       0, OptionUninstall},
                    // Arguments when installing an OpenBao instance
                    {"openbao-mount",    required_argument, 0, OptionOpenBaoMount},
                    {"openbao-namespace", required_argument, 0, OptionOpenBaoNamespace},
                    {"openbao-package-path", required_argument, 0, OptionOpenBaoPackagePath},
                    {"openbao-package",  required_argument, 0, OptionOpenBaoPackage},
                    {"openbao-force-reinit", no_argument, 0, OptionOpenBaoForceReinit},
                    {"keep-firewall",    no_argument,       0, OptionKeepFirewall},
                    // Arguments when removing an OpenBao node
                    {"purge",            no_argument,       0, OptionPurge},
                    // Arguments when deleting a services bundle
                    {"orphan-only",      no_argument,       0, OptionOrphanOnly},
                    { "no-install",      no_argument,       0, OptionNoInstall },
                    
                    // Job Related Options
                    {"log",              no_argument,       0, 'G'},
                    {"wait",             no_argument,       0, OptionWait},
                    
                    // optionals
                    {"comment",          required_argument, 0, OptionComment},
                    {"nodes",            required_argument, 0, OptionNodes},

                    {0, 0,                                  0, 0}
            };

    optind = 0;
    for (;;)
    {
        int option_index = 0;
        c = getopt_long(
                argc, argv, "hvc:t:VG",
                long_options, &option_index);

        if (c == -1)
            break;

        switch (c)
        {
            case OptionHelp:
                // --help
                m_options["help"] = true;
                break;

            case OptionDebug:
                // --debug
                m_options["debug"] = true;
                break;

            case 'v':
                // -v, --verbose
                m_options["verbose"] = true;
                break;

            case 'V':
                // -V, --version
                m_options["print-version"] = true;
                break;

            case 'u':
                // --cmon-user=USERNAME
                m_options["cmon_user"] = optarg;
                break;

            case 'p':
                // --password=PASSWORD
                m_options["password"] = optarg;
                break;

            case 'c':
                // -c, --controller
                setController(optarg);
                break;

            case 'l':
                // -l, --long
                m_options["long"] = true;
                break;

            case OptionBatch:
                // --batch
                m_options["batch"] = true;
                break;

            case OptionNoHeader:
                // --no-header
                m_options["no_header"] = true;
                break;

            case OptionColor:
                // --color=COLOR
                if (optarg)
                    m_options["color"] = optarg;
                else
                    m_options["color"] = "always";
                break;

            case 'h':
                // -h, --human-readable
                m_options["human_readable"] = true;
                break;

            case OptionPrintJson:
                // --print-json
                m_options["print_json"] = true;
                break;

            case OptionPrintRequest:
                // --print-request
                m_options["print_request"] = true;
                break;

            case OptionRpcTls:
                // --rpc-tls
                m_options["rpc_tls"] = true;
                break;

            case OptionOsSudoPassword:
                // --os-sudo-password
                m_options["os_sudo_password"] = optarg;
                break;

            case OptionOsSudoUser:
                // --os-sudo-user
                m_options["os_sudo_user"] = optarg;
                break;

            case OptionOsElevation:
                // --os-elevation
                m_options["os_elevation"] = optarg;
                break;

            case OptionAccessCheckCmd:
                // --access-check-cmd
                m_options["access_check_cmd"] = optarg;
                break;

            case OptionOsKeyFile:
                // --os-key-file=PATH
                m_options["os_key_file"] = optarg;
                break;

            case OptionOsPassword:
                // --os-password=PASSWORD
                m_options["os_password"] = optarg;
                break;

            case OptionOsUser:
                // --os-user=USERNAME
                m_options["os_user"] = optarg;
                break;

            /*
             * Main options
             */
            case OptionControllersList:
                // --list
                m_options["list_controllers"] = true;
                break;

            case OptionPrintDeploymentInfo:
                // --print-deployment-info
                m_options["print_deployment_info"] = true;
                break;

            case OptionAssignedController:
                // --assignment
                m_options["assigned_controller"] = true;
                break;

            case OptionSetPoolMode:
                // --set-pool-mode
                m_options["set_pool_mode"] = true;
                break;

            case OptionUnsetPoolMode:
                // --unset-pool-mode
                m_options["unset_pool_mode"] = true;
                break;

            case OptionConfStorage:
                // --conf-storage=<vault|k8s>
                if (optarg)
                {
                    S9sString val = optarg;
                    val = val.toLower();
                    if (val == "vault" || val == "k8s")
                    {
                        m_options["conf_storage"] = val;
                    }
                    else
                    {
                        m_errorMessage = "Invalid value for --conf-storage. Allowed: 'vault' or 'k8s'.";
                        m_exitStatus = BadOptions;
                        return false;
                    }
                }
                else
                {
                    m_errorMessage = "Missing value for --conf-storage.";
                    m_exitStatus = BadOptions;
                    return false;
                }
                break;

            case OptionGrantedNetworkMask:
                // --granted-network-mask
                if (optarg)
                {
                    m_options["granted_network_mask"] = optarg;
                }
                else
                {
                    m_errorMessage = "Missing value for --granted-network-mask.";
                    m_exitStatus = BadOptions;
                    return false;
                }
                break;

            case OptionAddController:
                // --add-controller
                m_options["add_controller"] = true;
                break;

            case OptionAddDb:
                // --add-db
                m_options["add_db"] = true;
                break;

            case OptionDeleteDb:
                // --delete-db
                m_options["delete_db"] = true;
                break;

            case OptionListDb:
                // --list-db
                m_options["list_db"] = true;
                break;

            case OptionAddServicesBundle:
                // --add-services-bundle
                m_options["add_services_bundle"] = true;
                break;

            case OptionDeleteServicesBundle:
                // --delete-services-bundle
                m_options["delete_services_bundle"] = true;
                break;

            case OptionListServicesBundles:
                // --list-services-bundles
                m_options["list_services_bundles"] = true;
                break;

            case OptionSite:
                // --site=SITE
                m_options["site"] = optarg;
                break;

            case OptionBootstrapDb:
                // --bootstrap-db
                m_options["bootstrap_db"] = true;
                break;

            case OptionPoolReadiness:
                // --pool-readiness
                m_options["pool_readiness"] = true;
                break;

            case OptionNoRequireDbCluster:
                // --no-require-db-cluster
                m_options["no_require_db_cluster"] = true;
                break;

            case OptionStartController:
                // --start
                m_options["start_controller"] = true;
                break;

            case OptionStopController:
                // --stop
                m_options["stop_controller"] = true;
                break;

            case OptionRemoveController:
                // --remove-controller
                m_options["remove_controller"] = true;
                break;
            case OptionUpdateCmon:
                // --update-cmon
                m_options["update_cmon"] = true;
                break;

            case OptionNoServicesBundle:
                // --no-services-bundle
                m_options["no_services_bundle"] = true;
                break;

            case OptionAddOpenBao:
                // --add-openbao
                m_options["add_openbao"] = true;
                break;

            case OptionRemoveOpenBao:
                // --remove-openbao
                m_options["remove_openbao"] = true;
                break;

            case OptionStopOpenBao:
                // --stop-openbao
                m_options["stop_openbao"] = true;
                break;

            case OptionStartOpenBao:
                // --start-openbao
                m_options["start_openbao"] = true;
                break;

            case OptionPurge:
                // --purge
                m_options["purge"] = true;
                break;

            case OptionOrphanOnly:
                // --orphan-only
                m_options["orphan_only"] = true;
                break;

            case OptionKeepFirewall:
                // --keep-firewall
                m_options["keep_firewall"] = true;
                break;

            case OptionListConfigStorage:
                // --list-config-storage
                m_options["list_config_storage"] = true;
                break;

            case OptionListOpenBaoVersions:
                // --list-openbao-versions
                m_options["list_openbao_versions"] = true;
                break;

            case OptionSetMaxClustersCapacity:
                // --set-max-clusters-capacity=N
                if (optarg)
                {
                    m_options["max_clusters_capacity"] = optarg;
                }
                else
                {
                    m_errorMessage = "Missing value for --set-max-clusters-capacity.";
                    m_exitStatus = BadOptions;
                    return false;
                }
                break;

            case OptionForce:
                // --force
                m_options["force"] = true;
                break;

            /*
             * Other options
             */
            case OptionControllerId:
                // --controller-id
                m_options["controller_id"] = optarg;
                break;

            case OptionNode:
                // --node
                m_options["node"] = optarg;
                break;

            case OptionDbClusterId:
                // --cluster-id
                m_options["cluster_id"] = optarg;
                break;


            // optional
            case OptionComment:
                // --comment
                m_options["comment"] = optarg;
                break;

            case OptionNodes:
                // --nodes=LIST
                if (!setNodes(optarg))
                    return false;
                break;

            case OptionProviderVersion:
                // --provider-version=STRING
                m_options["provider_version"] = optarg;
                break;

            case OptionUseInternalRepos:
                // --use-internal-repos
                m_options["use_internal_repos"] = true;
                break;

            case OptionUninstall:
                // --uninstall
                m_options["uninstall"] = true;
                break;

            case OptionOpenBaoMount:
                // --openbao-mount=MOUNT
                m_options["openbao_mount"] = optarg;
                break;

            case OptionOpenBaoNamespace:
                // --openbao-namespace=NAMESPACE
                m_options["openbao_namespace"] = optarg;
                break;

                // --openbao-package-path=PATH
            case OptionOpenBaoPackagePath:
                m_options["openbao_package_path"] = optarg;
                break;

                // --openbao-package=SPEC
            case OptionOpenBaoPackage:
                m_options["openbao_package"] = optarg;
                break;

                // --openbao-force-reinit
            case OptionOpenBaoForceReinit:
                m_options["openbao_force_reinit"] = true;
                break;

            case OptionNoInstall:
                // --no-install
                m_options["no_install"] = true;
                break;

            /*
             * Job related options.
             */
            case 'G':
                // -G, --log
                m_options["log"] = true;
                break;

            case OptionWait:
                // --wait
                m_options["wait"] = true;
                break;

            case '?':
            default:
            S9S_WARNING("Unrecognized command line option.");
                {
                    if (isascii(c))
                    {
                        m_errorMessage.sprintf("Unknown option '%c'.", c);
                    } else
                    {
                        m_errorMessage.sprintf("Unkown option %d.", c);
                    }
                }
                m_exitStatus = BadOptions;
                return false;
        }
    }

    return true;
}

/**
 * \returns True if the command line options seem to be ok.
 */
bool
S9sOptions::checkOptionsControllers()
{
    int countOptions = 0;

    if (isHelpRequested())
        return true;

    /*
     * Checking if multiple operations are requested.
     */
    if (isListControllers())
        countOptions++;

    if (isAssignedController())
        countOptions++;

    if (isSetPoolModeRequested())
        countOptions++;

    if (isUnsetPoolModeRequested())
        countOptions++;

    if (isAddController())
        countOptions++;

    if (isAddDb())
        countOptions++;

    if (isDeleteDb())
        countOptions++;

    if (isListDb())
        countOptions++;

    if (isAddServicesBundle())
        countOptions++;

    if (isDeleteServicesBundle())
        countOptions++;

    if (isListServicesBundles())
        countOptions++;

    if (isBootstrapDb())
        countOptions++;

    if (isPoolReadiness())
        countOptions++;

    if (isStartController())
        countOptions++;

    if (isStopController())
        countOptions++;

    if (isRemoveController())
        countOptions++;
  
    if (isUpdateCmon())
        countOptions++;

    if (isSetMaxClustersCapacityRequested())
        countOptions++;

    if (isAddOpenBao())
        countOptions++;

    if (isRemoveOpenBao())
        countOptions++;

    if (isStopOpenBao())
        countOptions++;

    if (isStartOpenBao())
        countOptions++;

    if (isListConfigStorage())
        countOptions++;

    if (isListOpenBaoVersions())
        countOptions++;

    if (countOptions == 0)
    {
        m_errorMessage = "One of the main options is mandatory.";
        m_exitStatus = BadOptions;
        return false;
    }
    if (countOptions > 1)
    {
        m_errorMessage = "Please provide only one of the main options.";
        m_exitStatus = BadOptions;
        return false;
    }

    // Validate conf-storage only when relevant
    if (!getString("conf_storage").empty())
    {
        if (!isSetPoolModeRequested())
        {
            m_errorMessage = "--conf-storage can only be used with --set-pool-mode.";
            m_exitStatus = BadOptions;
            return false;
        }
        S9sString val = getString("conf_storage").toLower();
        if (!(val == "vault" || val == "k8s"))
        {
            m_errorMessage = "Invalid value for --conf-storage. Allowed: 'vault' or 'k8s'.";
            m_exitStatus = BadOptions;
            return false;
        }
    }

    // The prerequisite opt-out only means something to the pool mode switch.
    if (noRequireDbCluster() && !isSetPoolModeRequested())
    {
        m_errorMessage =
            "The --no-require-db-cluster option can only be used with "
            "--set-pool-mode.";
        m_exitStatus = BadOptions;
        return false;
    }

    // The services bundle opt-out only means something to --update-cmon.
    if (isNoServicesBundle() && !isUpdateCmon())
    {
        m_errorMessage =
            "The --no-services-bundle option can only be used with "
            "--update-cmon.";
        m_exitStatus = BadOptions;
        return false;
    }

    /*
     * Validate that --controller-id is provided for start/stop/remove operations
     */
    if (isStartController() || isStopController() || isRemoveController() || isUpdateCmon())
    {
        if (controllerId() <= 0)
        {
            m_errorMessage = "The --controller-id option is required for start/stop/remove operations.";
            m_exitStatus = BadOptions;
            return false;
        }
    }

    // Validate the OpenBao options only when relevant
    if (hasOpenBaoOption())
    {
        if (!isAddOpenBao())
        {
            m_errorMessage = "The --openbao-* options can only be used with --add-openbao.";
            m_exitStatus = BadOptions;
            return false;
        }
    }

    if (isAddOpenBao() && nodes().size() != 1u)
    {
        m_errorMessage = "The --nodes option must specify exactly one host for --add-openbao.";
        m_exitStatus = BadOptions;
        return false;
    }

    if (isRemoveOpenBao() && nodes().size() != 1u)
    {
        m_errorMessage = "The --nodes option must specify exactly one host for --remove-openbao.";
        m_exitStatus = BadOptions;
        return false;
    }

    if (isStopOpenBao() && nodes().size() != 1u)
    {
        m_errorMessage = "The --nodes option must specify exactly one host for --stop-openbao.";
        m_exitStatus = BadOptions;
        return false;
    }

    if (isStartOpenBao() && nodes().size() != 1u)
    {
        m_errorMessage = "The --nodes option must specify exactly one host for --start-openbao.";
        m_exitStatus = BadOptions;
        return false;
    }

    if (purge() && !isRemoveOpenBao())
    {
        m_errorMessage = "The --purge option can only be used with --remove-openbao.";
        m_exitStatus = BadOptions;
        return false;
    }

    if (orphanOnly() && !isDeleteServicesBundle())
    {
        m_errorMessage = "The --orphan-only option can only be used with --delete-services-bundle.";
        m_exitStatus = BadOptions;
        return false;
    }

    if (m_options.contains("site") && !isAddServicesBundle() && !isAddController() &&
            !isAddDb() && !isAddOpenBao())
    {
        m_errorMessage = "The --site option can only be used with --add-services-bundle, --add-controller, "
                         "--add-db or --add-openbao.";
        m_exitStatus = BadOptions;
        return false;
    }

    // The controller writes the site into shell commands and cmon.cnf.
    if (m_options.contains("site"))
    {
        const S9sString siteName = site();
        bool valid = !siteName.empty() && siteName.length() <= 64;
        for (const char c : siteName)
        {
            if (!isalnum(static_cast<unsigned char>(c)) && c != '.' && c != '_' && c != '-')
                valid = false;
        }

        if (!valid)
        {
            m_errorMessage =
                "The --site value must be 1 to 64 letters, digits, '.', '_' or '-'.";
            m_exitStatus = BadOptions;
            return false;
        }
    }

    if (isAddServicesBundle() || isDeleteServicesBundle())
    {
        if (nodes().size() != 1u)
        {
            m_errorMessage =
                "The --nodes option must specify exactly one host for "
                "--add-services-bundle and --delete-services-bundle.";
            m_exitStatus = BadOptions;
            return false;
        }

        // The jobs use the SSH credentials stored for the target controller.
        if (m_options.contains("os_user") || m_options.contains("os_key_file") ||
                m_options.contains("os_password"))
        {
            m_errorMessage =
                "The --os-user, --os-key-file and --os-password options can not be used "
                "with --add-services-bundle or --delete-services-bundle: the job uses the "
                "controller's stored credentials.";
            m_exitStatus = BadOptions;
            return false;
        }
    }

    return true;
}



/**
 * \returns The path of the private key of the user. There is a default path
 *   here, so this method will always return a non-empty string.
 *
 * Please note that this is a path based on the --auth-key or --cmon-user
 * command line options. When creating a new user this is probably not what you
 * want.
 */
S9sString
S9sOptions::privateKeyPath() const
{
    if (m_options.contains("private_key_file"))
        return m_options.at("private_key_file").toString();

    S9sString authKey;
    
    authKey = m_userConfig.variableValue("auth_key");

    if (authKey.empty())
        authKey =  m_systemConfig.variableValue("auth_key");

    if (authKey.empty() && !userName().empty())
        authKey.sprintf("~/.s9s/%s.key", STR(userName()));

    return authKey;
}

S9sString
S9sOptions::confStorage() const
{
    return getString("conf_storage");
}

S9sString
S9sOptions::grantedNetworkMask() const
{
    return getString("granted_network_mask");
}

S9sString
S9sOptions::publicKeyPath() const
{
    return getString("public_key_file");
}

S9sString
S9sOptions::publicKeyName() const
{
    return getString("public_key_name");
}

/**
 * \returns True if the --generate-key command line option was used.
 */
bool
S9sOptions::isGenerateKeyRequested() const
{
    return getBool("generate_key");
}

/**
 * \returns The value of provided by the --group command line option or the
 *   empty string if no such an option is used.
 */
S9sString
S9sOptions::group() const
{
    return getString("group");
}

/**
 * \returns True if the --create-group command line option is used.
 */
bool
S9sOptions::createGroup() const
{
    return getBool("create_group");
}

/**
 * \returns True if the --force-password-update command line option is used.
 */
bool
S9sOptions::forcePasswordUpdate() const
{
    return getBool("force_password_update");
}

/**
 * \returns The argument of the --title command line option.
 */
S9sString
S9sOptions::title() const
{
    return getString("title");
}

/**
 * \returns The argument of the --job-title command line option.
 */
S9sString
S9sOptions::jobTitle() const
{
    return getString("job_title");
}

/**
 * \returns The argument of the --test-server command line option.
 */
S9sString
S9sOptions::testServer() const
{
    return getString("test_server");
}


/**
 * \returns The argument of the --last-name command line option.
 */
S9sString
S9sOptions::lastName() const
{
    return getString("last_name");
}

/**
 * \returns The argument of the --first-name command line option.
 */
S9sString
S9sOptions::firstName() const
{
    return getString("first_name");
}

/**
 * \returns The argument of the --email-address command line option.
 */
S9sString
S9sOptions::emailAddress() const
{
    return getString("email_address");
}

/**
 * \returns The argument of the --preferences-to-set command line option.
 */
S9sString
S9sOptions::userPreferencesToSet() const
{
    return getString("preferences_to_set");
}

/**
 * \returns The argument of the --preferences-to-delete command line option.
 */
S9sString
S9sOptions::userPreferencesToDelete() const
{
    return getString("preferences_to_delete");
}

/**
 * \returns boolean interpretation of the value provided by the command line
 *          option identified by the key.
 *          Default value is false.
 */
bool 
S9sOptions::getBool(
        const char *key) const
{
    bool retval = false;

    if (m_options.contains(key))
        retval = m_options.at(key).toBoolean();

    return retval;
}

S9sString
S9sOptions::getString(
        const char *key,
        const char *defaultValue) const
{
    S9sString retval = defaultValue;

    if (m_options.contains(key))
        retval = m_options.at(key).toString();

    return retval;
}

int
S9sOptions::getInt(
        const char *key) const
{
    int retval = 0;

    if (m_options.contains(key))
        retval = m_options.at(key).toInt();

    return retval;
}

S9sVariantMap
S9sOptions::getVariantMap(
        const char *key) const
{
    S9sVariantMap retval;
        
    if (m_options.contains(key))
        retval = m_options.at(key).toVariantMap();

    return retval;
}

/**
 * \returns The user defined SSL CA file for --create & --enable-ssl options
 * (--ssl-ca)
 */
S9sString
S9sOptions::sslCaFile() const
{
    S9sString retval;

    if (m_options.contains("ssl_ca"))
        retval = m_options.at("ssl_ca").toString();

    return retval;
}

/**
 * \returns The user defined SSL CA password for --register options
 * (--ssl-pass)
 */
S9sString
S9sOptions::sslCaPass() const
{
    S9sString retval;

    if (m_options.contains("ssl_pass"))
        retval = m_options.at("ssl_pass").toString();

    return retval;
}

/**
 * \returns The certificates directory to be moved on registered cluster
 * (--move-certs-dir)
 */
S9sString
S9sOptions::moveCertsDir() const
{
    S9sString retval;

    if (m_options.contains("move_certs_dir"))
        retval = m_options.at("move_certs_dir").toString();

    return retval;
}



/**
 * \returns The user defined SSL certificate file for
 * --create & --enable-ssl options (--ssl-cert)
 */
S9sString
S9sOptions::sslCertFile() const
{
    S9sString retval;

    if (m_options.contains("ssl_cert"))
        retval = m_options.at("ssl_cert").toString();

    return retval;
}

/**
 * \returns The user defined SSL key file for
 * --create & --enable-ssl options (--ssl-key)
 */
S9sString
S9sOptions::sslKeyFile() const
{
    S9sString retval;

    if (m_options.contains("ssl_key"))
        retval = m_options.at("ssl_key").toString();

    return retval;
}

/**
 * \returns the license string that is provided by the --license
 *   command line option
 *
 */
S9sString
S9sOptions::license() const
{
    return getString("license");    
}
